/* The extraction tools' inner loops (tools/slz.py, tools/vp2_archives.py) in C: the same results as the Python ones,
   which stay as the fallback and the reference (tools/test_vp2_native.py compares them). tools/vp2s_build.py compiles
   this with the player's toolchain at the extract step. Every read and write is bounds checked: the scan tries these
   on bytes that only look like a chunk. */
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#ifdef _WIN32
#define API __declspec(dllexport)
#else
#define API __attribute__((visibility("default")))
#endif

API int vp2_native_version(void) { return 1; }

/* Types 1 and 2 (bytes). Writes until `limit` bytes or the end mark (type 1); the length, which can pass the limit by
   one copy, or -1 where the Python code raises (out of data, a distance before the start). */
static ptrdiff_t bytes_lz(int type, const uint8_t *s, size_t n, size_t limit, uint8_t *out, size_t cap)
{
    size_t i = 0, o = 0;
    unsigned bits = 0, left = 0;
    while (o < limit)
    {
        if (left == 0)
        {
            if (i >= n) return -1;
            bits = s[i++];
            left = 8;
        }
        const unsigned flag = bits & 1;
        bits >>= 1;
        --left;
        if (flag)
        {
            if (i >= n || o >= cap) return -1;
            out[o++] = s[i++];
            continue;
        }
        if (i + 1 >= n) return -1;
        const unsigned b0 = s[i], b1 = s[i + 1];
        const size_t dist = b0 | (b1 & 0xF) << 8;
        size_t count = b1 >> 4;
        if (type == 1 && dist == 0) return (ptrdiff_t)o;
        if (type == 2 && count == 0xF) /* a run of one byte */
        {
            unsigned value;
            if (dist < 0x100)
            {
                if (i + 2 >= n) return -1;
                value = s[i + 2];
                count = dist + 0x13;
                ++i;
            }
            else
            {
                value = b0;
                count = (dist >> 8) + 3;
            }
            if (count > cap - o) return -1;
            memset(out + o, (int)value, count);
            o += count;
            i += 2;
            continue;
        }
        count += 3;
        i += 2;
        if (dist > o || o == 0 || count > cap - o) return -1;
        if (dist == 0) /* type 2 only: Python's out[-0], the first byte */
        {
            memset(out + o, out[0], count);
            o += count;
            continue;
        }
        for (; count; --count, ++o) out[o] = out[o - dist];
    }
    return (ptrdiff_t)o;
}

/* Type 3 (16-bit words); limit and the result in bytes. */
static ptrdiff_t words_lz(const uint8_t *s, size_t n, size_t limit, uint8_t *out, size_t cap)
{
    size_t i = 0, o = 0;
    unsigned bits = 0, left = 0;
    n &= ~(size_t)1;
    while (o < limit)
    {
        if (left == 0)
        {
            if (i >= n) return -1;
            bits = s[i] | s[i + 1] << 8;
            i += 2;
            left = 16;
        }
        const unsigned flag = bits & 1;
        bits >>= 1;
        --left;
        if (i >= n) return -1;
        if (flag)
        {
            if (cap - o < 2) return -1;
            out[o++] = s[i++];
            out[o++] = s[i++];
            continue;
        }
        const unsigned w = s[i] | s[i + 1] << 8;
        const size_t dist = (size_t)(w & 0xFFF) * 2;
        size_t count = (size_t)((w >> 12) + 2) * 2;
        if (dist == 0) return (ptrdiff_t)o;
        i += 2;
        if (dist > o || count > cap - o) return -1;
        for (; count; --count, ++o) out[o] = out[o - dist];
    }
    return (ptrdiff_t)o;
}

API ptrdiff_t vp2_slz(int type, const uint8_t *src, size_t n, size_t limit, uint8_t *out, size_t cap)
{
    if (type == 1 || type == 2) return bytes_lz(type, src, n, limit, out, cap);
    if (type == 3) return words_lz(src, n, limit, out, cap);
    return -1;
}

/* An SLE payload (slz.decrypt_sle). */
API void vp2_sle(const uint8_t *src, size_t n, const uint8_t *key, uint8_t *out)
{
    uint8_t k = 3;
    for (size_t i = 0; i < n; ++i, k = (uint8_t)(k + 3)) out[i] = (uint8_t)(src[i] - k) ^ key[i & 15];
}

/* An archive member's words (vp2_archives.Stream.decrypt); state: A, V, P, kept between members. */
API void vp2_stream(uint32_t state[3], const uint8_t *src, size_t words, uint8_t *out)
{
    uint32_t A = state[0], V = state[1], P = state[2];
    for (size_t i = 0; i < words; ++i)
    {
        uint32_t x;
        memcpy(&x, src + 4 * i, 4);
        const uint32_t t = A << ((V >> 16) & 31);
        A += 0x718331u;
        P = (x ^ P ^ t) - (V >> 1 | (V & 0x80000000u));
        V = V * 1056777u + 0x40001u;
        memcpy(out + 4 * i, &P, 4);
    }
    state[0] = A;
    state[1] = V;
    state[2] = P;
}
