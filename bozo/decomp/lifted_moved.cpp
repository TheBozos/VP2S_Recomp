// Lifted by tools/vp2_decomp_lift.py: drafts, the generated code statement for statement.
#include "decomp/lifted.h"

using vp2s::decomp::lookUpBlock;

namespace vp2s::decomp {
void linkLiftedMoved(){}
}

namespace {
constexpr vp2s::decomp::Site kSites_399ab0[]={
    {0x399ae8,0},
    {0x399afc,0x2bedb0},
    {0x399b14,0},
    {0x399b40,0},
    {0x399b54,0x2bedb0},
    {0x399b6c,0},
    {0x399b88,0},
    {0x399ba0,0x2bedb0},
    {0x399bb8,0},
    {0x399bd0,0},
    {0x399be4,0x2bedb0},
    {0x399bfc,0},
    {0x399c18,0},
    {0x399c30,0x2bedb0},
    {0x399c48,0},
};
}
// mod003::fn_399ab0 (mod003 399ab0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x399ab0,"mod003::fn_399ab0",0x27bdffb0u,kSites_399ab0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x399ab0:break;
    case 0x399ae8:goto L_399ae8;
    case 0x399afc:goto L_399afc;
    case 0x399b14:goto L_399b14;
    case 0x399b40:goto L_399b40;
    case 0x399b54:goto L_399b54;
    case 0x399b6c:goto L_399b6c;
    case 0x399b88:goto L_399b88;
    case 0x399ba0:goto L_399ba0;
    case 0x399bb8:goto L_399bb8;
    case 0x399bd0:goto L_399bd0;
    case 0x399be4:goto L_399be4;
    case 0x399bfc:goto L_399bfc;
    case 0x399c18:goto L_399c18;
    case 0x399c30:goto L_399c30;
    case 0x399c48:goto L_399c48;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x50);
    at = 0x490000;
    sd(u32(sp) + 0x40, ra);
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    v1 = lw(0x48e048);   // the field manager
    s3 = lw(u32(v1) + 0x48);
    s0 = a0;
    if(s3 != 0){
        s3 = sx32(u32(s3) + 0x14);
    }
    s1 = lw(u32(s3) + 8);
L_399ae8:;
    s2 = s1;
    if(s3 != s1){
        s1 = lw(u32(s1) + 8);
        a0 = s2;
        if(call.guest(0x2bedb0,0x399afc))return;
    L_399afc:;
        t9 = lw(u32(s0) + 0x560);
        a1 = s2;
        a0 = sx32(u32(s0) + 0x550);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x399b14))return;
    L_399b14:;
        if(call.checkpoint(32,0x399ae8)){call.left=true;return;}
        goto L_399ae8;
    }
    at = 0x490000;
    v1 = lw(0x48e048);   // the field manager
    s3 = lw(u32(v1) + 0x3c);
    if(s3 != 0){
        s3 = sx32(u32(s3) + 0x14);
    }
    s1 = lw(u32(s3) + 8);
L_399b40:;
    s2 = s1;
    if(s3 != s1){
        s1 = lw(u32(s1) + 8);
        a0 = s2;
        if(call.guest(0x2bedb0,0x399b54))return;
    L_399b54:;
        t9 = lw(u32(s0) + 0x5d8);
        a1 = s2;
        a0 = sx32(u32(s0) + 0x5c8);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x399b6c))return;
    L_399b6c:;
        if(call.checkpoint(32,0x399b40)){call.left=true;return;}
        goto L_399b40;
    }
    at = 0x490000;
    v1 = lw(0x48e048);   // the field manager
    s3 = lw(u32(v1) + 0x44);
    s1 = lw(u32(s3) + 0x1c);
L_399b88:;
    v1 = sx32(u32(s3) + 0x14);
    s2 = s1;
    if(v1 != s1){
        s1 = lw(u32(s1) + 8);
        a0 = s2;
        if(call.guest(0x2bedb0,0x399ba0))return;
    L_399ba0:;
        t9 = lw(u32(s0) + 0x650);
        a1 = s2;
        a0 = sx32(u32(s0) + 0x640);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x399bb8))return;
    L_399bb8:;
        if(call.checkpoint(32,0x399b88)){call.left=true;return;}
        goto L_399b88;
    }
    at = 0x490000;
    v1 = lw(0x48e048);   // the field manager
    s3 = lw(u32(v1) + 0x2c);
    s1 = lw(u32(s3) + 8);
L_399bd0:;
    s2 = s1;
    if(s3 != s1){
        s1 = lw(u32(s1) + 8);
        a0 = s2;
        if(call.guest(0x2bedb0,0x399be4))return;
    L_399be4:;
        t9 = lw(u32(s0) + 0x6c8);
        a1 = s2;
        a0 = sx32(u32(s0) + 0x6b8);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x399bfc))return;
    L_399bfc:;
        if(call.checkpoint(32,0x399bd0)){call.left=true;return;}
        goto L_399bd0;
    }
    at = 0x490000;
    v1 = lw(0x48e048);   // the field manager
    s3 = lw(u32(v1) + 0x24);
    s1 = lw(u32(s3) + 0x1c);
L_399c18:;
    v1 = sx32(u32(s3) + 0x14);
    s2 = s1;
    if(v1 != s1){
        s1 = lw(u32(s1) + 8);
        a0 = s2;
        if(call.guest(0x2bedb0,0x399c30))return;
    L_399c30:;
        t9 = lw(u32(s0) + 0x830);
        a1 = s2;
        a0 = sx32(u32(s0) + 0x820);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x399c48))return;
    L_399c48:;
        if(call.checkpoint(32,0x399c18)){call.left=true;return;}
        goto L_399c18;
    }
    ra = ld(u32(sp) + 0x40);
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x50);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_2bfce0[]={
    {0x2bfd28,0},
    {0x2bfd5c,0x2c00a0},
};
}
// mod001::fn_2bfce0 (mod001 2bfce0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x2bfce0,"mod001::fn_2bfce0",0x27bdffd0u,kSites_2bfce0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x2bfce0:break;
    case 0x2bfd28:goto L_2bfd28;
    case 0x2bfd5c:goto L_2bfd5c;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    at = s64(a2) < 17ll ? 1u : 0u;
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    s1 = a0;
    s0 = a1;
    if(at != 0){
        v1 = lw(u32(s0) + 0x10);
        if(v1 != 0) goto L_2bfd60;
        v0 = -1;
        sw(u32(s0) + 0x10, u32(s1));
        if(a2 == v0){
            t9 = lw(u32(s0));
            t9 = lw(u32(t9) + 0xc);
            a0 = s0;
            if(call.guest(u32(t9),0x2bfd28))return;
        L_2bfd28:;
            a2 = v0 << 48;
            a2 = static_cast<uint64_t>(s64(a2) >> 48);
        }
        v0 = sx32(u32(a2) << 2);
        sh(u32(s0) + 0xc, u32(a2));
        v1 = sx32(u32(v0) + u32(s1));
        a0 = s1;
        v0 = 1;
        a1 = s0;
        sb(u32(s0) + 0xe, u32(v0));
        v0 = lw(u32(v1) + 0x14);
        v0 = sx32(u32(v0) + 1);
        sw(u32(v1) + 0x14, u32(v0));
        if(call.guest(0x2c00a0,0x2bfd5c))return;
    L_2bfd5c:;
    }
L_2bfd60:;
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

// mod001::fn_2c00a0 (mod001 2c00a0): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x2c00a0,"mod001::fn_2c00a0",leaf,v0,0x8c830004u)
{
    VP2S_LIFTED_NAMES;
    v1 = lw(u32(a0) + 4);
    sw(u32(a1) + 4, u32(v1));
    sw(u32(a1) + 8, u32(a0));
    sw(u32(a0) + 4, u32(a1));
    sw(u32(v1) + 8, u32(a1));
    v1 = lw(u32(a0) + 0xc);
    v1 = sx32(u32(v1) + 1);
    sw(u32(a0) + 0xc, u32(v1));
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_362e00[]={
    {0x362e3c,0x100ab0},
    {0x362e4c,0x118cb0},
    {0x362e60,0x100ab0},
    {0x362e70,0x118cb0},
    {0x362e84,0x100af0},
    {0x362f00,0x100af0},
    {0x362f14,0x132e40},
    {0x362f38,0},
    {0x362f48,0},
    {0x362f80,0},
    {0x362fe0,0},
    {0x363040,0},
    {0x363180,0x100af0},
    {0x363194,0x132e40},
    {0x363250,0},
    {0x3632b0,0},
    {0x3633a0,0x11f650},
    {0x3633a8,0x10c740},
    {0x363478,0x100af0},
    {0x3634d8,0},
    {0x363538,0},
    {0x363658,0x100be0},
    {0x363680,0},
    {0x363688,0x100be0},
    {0x3636d0,0},
    {0x3636f4,0x118760},
    {0x363710,0x118910},
    {0x363740,0x100c90},
    {0x3637c0,0},
    {0x3637d0,0x100be0},
    {0x3637d8,0x100be0},
};
}
// mod027::fn_362e00 (mod027 362e00): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x362e00,"mod027::fn_362e00",0x27bdfef0u,kSites_362e00)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x362e00:break;
    case 0x362e3c:goto L_362e3c;
    case 0x362e4c:goto L_362e4c;
    case 0x362e60:goto L_362e60;
    case 0x362e70:goto L_362e70;
    case 0x362e84:goto L_362e84;
    case 0x362f00:goto L_362f00;
    case 0x362f14:goto L_362f14;
    case 0x362f38:goto L_362f38;
    case 0x362f48:goto L_362f48;
    case 0x362f80:goto L_362f80;
    case 0x362fe0:goto L_362fe0;
    case 0x363040:goto L_363040;
    case 0x363180:goto L_363180;
    case 0x363194:goto L_363194;
    case 0x363250:goto L_363250;
    case 0x3632b0:goto L_3632b0;
    case 0x3633a0:goto L_3633a0;
    case 0x3633a8:goto L_3633a8;
    case 0x363478:goto L_363478;
    case 0x3634d8:goto L_3634d8;
    case 0x363538:goto L_363538;
    case 0x363658:goto L_363658;
    case 0x363680:goto L_363680;
    case 0x363688:goto L_363688;
    case 0x3636d0:goto L_3636d0;
    case 0x3636f4:goto L_3636f4;
    case 0x363710:goto L_363710;
    case 0x363740:goto L_363740;
    case 0x3637c0:goto L_3637c0;
    case 0x3637d0:goto L_3637d0;
    case 0x3637d8:goto L_3637d8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x110);
    a1 = 0;
    sd(u32(sp) + 0x90, ra);
    call.save128(u32(sp) + 0x80, 30);
    call.save128(u32(sp) + 0x70, 23);
    fp = a0;
    call.save128(u32(sp) + 0x60, 22);
    a0 = 0x58;
    call.save128(u32(sp) + 0x50, 21);
    call.save128(u32(sp) + 0x40, 20);
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    if(call.guest(0x100ab0,0x362e3c))return;   // operator new
L_362e3c:;
    a0 = v0;
    if(v0 != 0){
        if(call.guest(0x118cb0,0x362e4c))return;
    L_362e4c:;
    }
    sw(u32(fp) + 0x7c, u32(v0));
    a0 = 0x58;
    a1 = 0;
    if(call.guest(0x100ab0,0x362e60))return;   // operator new
L_362e60:;
    a0 = v0;
    if(v0 != 0){
        if(call.guest(0x118cb0,0x362e70))return;
    }
L_362e70:;
    sw(u32(fp) + 0x80, u32(v0));
    v0 = 0x20000;
    a1 = 0;
    a0 = 0x20a5d;
    if(call.guest(0x100af0,0x362e84))return;   // operator new (list)
L_362e84:;
    sb(u32(v0), 0);
    at = 0x360000;
    sw(u32(sp) + 0xdc, u32(v0));
    a1 = 0;
    sb(u32(v0) + 1, 0);
    a0 = lwu(0x35da00);   // the random seed
    v0 = 0x3c6e0000;
    v0 = 0x3c6ef35f;
    v1 = a0 << 6;
    at = 0x360000;
    v1 = v1 + a0;
    v1 = v1 << 6;
    v1 = v1 + a0;
    v1 = v1 << 2;
    v1 = v1 + a0;
    v1 = v1 << 2;
    a0 = v1 + a0;
    v1 = a0 << 2;
    a0 = a0 + v1;
    v1 = a0 << 2;
    v1 = a0 + v1;
    v0 = v1 + v0;
    v0 = v0 << 32;
    v0 = static_cast<uint64_t>(s64(v0) >> 32);
    sw(0x35da00, u32(v0));   // the random seed
    v1 = v0 & 0x7f;
    v0 = sx32(u32(v1) << 1);
    v0 = sx32(u32(v0) + u32(v1));
    v0 = sx32(u32(v0) << 3);
    a0 = sx32(u32(v0) + 0x40);
    if(call.guest(0x100af0,0x362f00))return;   // operator new (list)
L_362f00:;
    sw(u32(sp) + 0xd8, u32(v0));
    a1 = 0;
    a0 = lw(u32(sp) + 0xd8);
    a2 = 0x40;
    if(call.guest(0x132e40,0x362f14))return;   // memset
L_362f14:;
    v0 = lw(u32(sp) + 0xd8);
    v1 = 0x38;
    s5 = 0;
    sb(u32(v0), u32(v1));
    v0 = 0x370000;
    sb(u32(sp) + 0xc0, 0);
    v0 = 0x36d6f0;
    sw(u32(sp) + 0xb0, 0);
    sw(u32(sp) + 0xa0, u32(v0));
    for(;;){
    L_362f38:;
        a1 = 0;
        a0 = sx32(u32(sp) + 0x100);
        v1 = sx32(u32(sp) + 0xf0);
        for(;;){
        L_362f48:;
            sw(u32(a0), 0);
            a1 = sx32(u32(a1) + 1);
            sw(u32(v1), 0);
            v0 = a1 < 4 ? 1 : 0;
            a0 = sx32(u32(a0) + 4);
            v1 = sx32(u32(v1) + 4);
            if(v0 == 0)break;
            if(call.checkpoint(32,0x362f48)){call.left=true;return;}
        }
        s3 = sx32(u32(sp) + 0x100);
        s6 = 0;
        s4 = 0;
        s2 = sx32(u32(sp) + 0xe0);
        s1 = s3;
        s0 = sx32(u32(sp) + 0xf0);
    L_362f80:;
        v0 = lw(u32(sp) + 0xa0);
        s7 = sx32(u32(v0) + u32(s4));
        v0 = lbu(u32(s7));
        at = 0x310000;
        if(v0 != 0){
            v0 = lw(0x3147a0);
            v0 = sx32(u32(v0) - 1);
            at = 0x310000;
            sw(0x3147a0, u32(v0));
            at = 0x310000;
            v0 = lw(0x3147a0);
            {const bool c=v0 != 0; v0 = 0x270; if(c){goto L_3630d0;}}
            at = 0x310000;
            sw(0x3147a0, u32(v0));
            v1 = 0x360000;
            v0 = 0xe4;
            v1 = 0x35e180;
            at = 0x360000;
            v0 = 0xe3;
            sw(0x35eb88, u32(v1));
            if(v0 != 0){
                t1 = 0xffffffff80000000ull;
                a2 = 0xffffffff99080000ull;
                for(;;){
                L_362fe0:;
                    a3 = lw(u32(v1) + 4);
                    t2 = lw(u32(v1));
                    a1 = a2 | 0xb0df;
                    a0 = lw(u32(v1) + 0x634);
                    v0 = sx32(u32(v0) - 1);
                    t0 = a3 << 33;
                    a3 = a3 & 1;
                    t0 = t0 >> 33;
                    if (a3 == 0) a1 = 0;
                    a3 = t2 & t1;
                    a3 = a3 | t0;
                    a3 = sx32(u32(a3) >> 1);
                    a1 = a3 ^ a1;
                    a0 = a0 ^ a1;
                    sw(u32(v1), u32(a0));
                    v1 = sx32(u32(v1) + 4);
                    if(v0 == 0)break;
                    if(call.checkpoint(32,0x362fe0)){call.left=true;return;}
                }
            }
            v0 = 0x18d;
            v0 = 0x18c;
            t1 = 0xffffffff80000000ull;
            if(v0 != 0){
                a2 = 0xffffffff99080000ull;
                for(;;){
                L_363040:;
                    a3 = lw(u32(v1) + 4);
                    t2 = lw(u32(v1));
                    a1 = a2 | 0xb0df;
                    a0 = lw(u32(v1) - 0x38c);
                    v0 = sx32(u32(v0) - 1);
                    t0 = a3 << 33;
                    a3 = a3 & 1;
                    t0 = t0 >> 33;
                    if (a3 == 0) a1 = 0;
                    a3 = t2 & t1;
                    a3 = a3 | t0;
                    a3 = sx32(u32(a3) >> 1);
                    a1 = a3 ^ a1;
                    a0 = a0 ^ a1;
                    sw(u32(v1), u32(a0));
                    v1 = sx32(u32(v1) + 4);
                    if(v0 == 0)break;
                    if(call.checkpoint(32,0x363040)){call.left=true;return;}
                }
            }
            at = 0x360000;
            a1 = lw(0x35e180);
            a0 = 0xffffffff99080000ull;
            t0 = lw(u32(v1));
            a3 = 0xffffffff80000000ull;
            v0 = lw(u32(v1) - 0x38c);
            a0 = 0xffffffff9908b0dfull;
            a2 = a1 << 33;
            a1 = a1 & 1;
            a2 = a2 >> 33;
            a3 = t0 & a3;
            if (a1 == 0) a0 = 0;
            a1 = a3 | a2;
            a1 = sx32(u32(a1) >> 1);
            a0 = a1 ^ a0;
            v0 = v0 ^ a0;
            sw(u32(v1), u32(v0));
        L_3630d0:;
            at = 0x360000;
            a1 = lw(0x35eb88);
            v0 = 0xffffffff9d2c0000ull;
            a0 = 0xffffffff9d2c5680ull;
            v1 = 0xffffffffefc60000ull;
            v0 = 0x2f800000;
            fu[1] = u32(v0);
            a2 = lw(u32(a1));
            v0 = sx32(u32(a1) + 4);
            at = 0x360000;
            sw(0x35eb88, u32(v0));
            v0 = sx32(u32(a2) >> 11);
            a2 = a2 ^ v0;
            v0 = sx32(u32(a2) << 7);
            v0 = v0 & a0;
            a2 = a2 ^ v0;
            v0 = sx32(u32(a2) << 15);
            v0 = v0 & v1;
            a2 = a2 ^ v0;
            v0 = sx32(u32(a2) >> 18);
            a2 = a2 ^ v0;
            v1 = sx32(u32(a2) >> 1);
            if(s64(a2) >= 0){
                fu[0] = u32(a2);
                fu[0] = bozo::ps2f::fromInt(fu[0]);
            }else{
                v0 = a2 & 1;
                v1 = v1 | v0;
                fu[0] = u32(v1);
                fu[0] = bozo::ps2f::fromInt(fu[0]);
                fu[0] = bozo::fadd(ctx, fu[0], fu[0]);
            }
            fu[1] = bozo::fmul(ctx, fu[1], fu[0]);
            v0 = 0x3ea70000;
            v0 = 0x3ea7ef9e;
            fu[0] = u32(v0);
            bozo::fcompare(ctx, bozo::ps2f::le(fu[1], fu[0]));
            if(!(!bozo::fcond(ctx))){
                a0 = 0x174;
                if(s5 != 0) goto L_363198;
                a1 = 0;
                if(call.guest(0x100af0,0x363180))return;   // operator new (list)
            L_363180:;
                s5 = v0;
                a1 = 0;
                a0 = s5;
                a2 = 0x174;
                if(call.guest(0x132e40,0x363194))return;   // memset
            L_363194:;
            }
        L_363198:;
            v0 = lbu(u32(s7));
            v0 = sx32(u32(v0) << 20);
            sw(u32(s2), u32(v0));
            if(s4 == 0){
                at = 0x370000;
                a0 = lw(u32(s2));
                a1 = lw(0x36d880);   // the battle system
                v1 = 0xe0000;
                v0 = 0x2f;
                v1 = sx32(u32(a0) + u32(v1));
                a1 = lw(u32(a1) + 0x68);
                a0 = lw(u32(a1) + 0x14c);
                a0 = lw(u32(a0) + 0x188);
                a0 = lhu(u32(a0) + 0x70);
                sw(u32(s2), u32(v1));
                v1 = a0 << 48;
                v1 = v1 >> 54;
                {const bool c=v1 == v0; v0 = 0x30;
                    if(!c){
                        if(v1 != v0) goto L_363200;
                    }
                }
                v1 = lw(u32(s2));
                v0 = 0xc0000;
                v0 = sx32(u32(v1) + u32(v0));
                sw(u32(s2), u32(v0));
            }
        L_363200:;
            at = 0x310000;
            v0 = lw(0x3147a0);
            v0 = sx32(u32(v0) - 1);
            at = 0x310000;
            sw(0x3147a0, u32(v0));
            at = 0x310000;
            v0 = lw(0x3147a0);
            v1 = 0x270;
            if(v0 == 0){
                at = 0x310000;
                v0 = 0x360000;
                sw(0x3147a0, u32(v1));
                t2 = 0xe4;
                v0 = 0x35e180;
                at = 0x360000;
                t2 = 0xe3;
                sw(0x35eb88, u32(v0));
                if(t2 != 0){
                    t0 = 0xffffffff80000000ull;
                    a1 = 0xffffffff99080000ull;
                    for(;;){
                    L_363250:;
                        a2 = lw(u32(v0) + 4);
                        t1 = lw(u32(v0));
                        a0 = a1 | 0xb0df;
                        v1 = lw(u32(v0) + 0x634);
                        t2 = sx32(u32(t2) - 1);
                        a3 = a2 << 33;
                        a2 = a2 & 1;
                        a3 = a3 >> 33;
                        if (a2 == 0) a0 = 0;
                        a2 = t1 & t0;
                        a2 = a2 | a3;
                        a2 = sx32(u32(a2) >> 1);
                        a0 = a2 ^ a0;
                        v1 = v1 ^ a0;
                        sw(u32(v0), u32(v1));
                        v0 = sx32(u32(v0) + 4);
                        if(t2 == 0)break;
                        if(call.checkpoint(32,0x363250)){call.left=true;return;}
                    }
                }
                t2 = 0x18d;
                t2 = 0x18c;
                t0 = 0xffffffff80000000ull;
                if(t2 != 0){
                    a1 = 0xffffffff99080000ull;
                    for(;;){
                    L_3632b0:;
                        a2 = lw(u32(v0) + 4);
                        t1 = lw(u32(v0));
                        a0 = a1 | 0xb0df;
                        v1 = lw(u32(v0) - 0x38c);
                        t2 = sx32(u32(t2) - 1);
                        a3 = a2 << 33;
                        a2 = a2 & 1;
                        a3 = a3 >> 33;
                        if (a2 == 0) a0 = 0;
                        a2 = t1 & t0;
                        a2 = a2 | a3;
                        a2 = sx32(u32(a2) >> 1);
                        a0 = a2 ^ a0;
                        v1 = v1 ^ a0;
                        sw(u32(v0), u32(v1));
                        v0 = sx32(u32(v0) + 4);
                        if(t2 == 0)break;
                        if(call.checkpoint(32,0x3632b0)){call.left=true;return;}
                    }
                }
                at = 0x360000;
                a1 = lw(0x35e180);
                a0 = 0xffffffff99080000ull;
                t0 = lw(u32(v0));
                a3 = 0xffffffff80000000ull;
                v1 = lw(u32(v0) - 0x38c);
                a0 = 0xffffffff9908b0dfull;
                a2 = a1 << 33;
                a1 = a1 & 1;
                a2 = a2 >> 33;
                a3 = t0 & a3;
                if (a1 == 0) a0 = 0;
                a1 = a3 | a2;
                a1 = sx32(u32(a1) >> 1);
                a0 = a1 ^ a0;
                v1 = v1 ^ a0;
                sw(u32(v0), u32(v1));
            }
            at = 0x360000;
            a0 = lw(0x35eb88);
            v1 = 0xffffffff9d2c0000ull;
            v1 = 0xffffffff9d2c5680ull;
            v0 = 0xffffffffefc60000ull;
            a1 = lw(u32(a0));
            at = 0x360000;
            a0 = sx32(u32(a0) + 4);
            sw(0x35eb88, u32(a0));
            a0 = sx32(u32(a1) >> 11);
            a1 = a1 ^ a0;
            a0 = sx32(u32(a1) << 7);
            v1 = a0 & v1;
            a1 = a1 ^ v1;
            v1 = sx32(u32(a1) << 15);
            v0 = v1 & v0;
            a1 = a1 ^ v0;
            v0 = sx32(u32(a1) >> 18);
            a1 = a1 ^ v0;
            v0 = a1 & 1;
            at = 0x360000;
            if(v0 != 0){
                a0 = lw(0x35dda0);   // the frame object
                if(call.guest(0x11f650,0x3633a0))return;
            L_3633a0:;
                s7 = v0;
                if(call.guest(0x10c740,0x3633a8))return;   // operator new (record)
            L_3633a8:;
                v1 = sx32(u32(s7) + u32(v0));
                v0 = 0x78;
                bozo::divu(ctx->hi, ctx->lo, u32(v1), u32(v0));
                v0 = lw(u32(s2));
                a0 = ctx->hi;
                v1 = sx32(u32(a0) << 4);
                v1 = sx32(u32(v1) + u32(a0));
                v1 = sx32(u32(v1) << 2);
                v0 = sx32(u32(v0) + 0x830);
                v0 = sx32(u32(v0) + u32(v1));
                a0 = sx32(u32(v0) + 0x80);
            }else{
                at = 0x360000;
                a1 = lwu(0x35da00);   // the random seed
                v0 = 0x3c6e0000;
                v0 = 0x3c6ef35f;
                v1 = 0x81;
                a0 = a1 << 6;
                at = 0x360000;
                a0 = a0 + a1;
                a0 = a0 << 6;
                a0 = a0 + a1;
                a0 = a0 << 2;
                a0 = a0 + a1;
                a0 = a0 << 2;
                a1 = a0 + a1;
                a0 = a1 << 2;
                a1 = a1 + a0;
                a0 = a1 << 2;
                a0 = a1 + a0;
                v0 = a0 + v0;
                a1 = v0 << 32;
                a1 = static_cast<uint64_t>(s64(a1) >> 32);
                sw(0x35da00, u32(a1));   // the random seed
                at = 0x10000000;
                v0 = lw(u32(s2));
                if (!call.native(0x363440)) { a0 = lw(0x10000000); }
                v0 = sx32(u32(v0) + 0x830);
                a0 = sx32(u32(a0) + u32(a1));
                bozo::divu(ctx->hi, ctx->lo, u32(a0), u32(v1));
                a0 = ctx->hi;
                v1 = sx32(u32(a0) << 5);
                v1 = sx32(u32(v1) + u32(a0));
                v1 = sx32(u32(v1) << 1);
                v0 = sx32(u32(v0) + u32(v1));
                a0 = sx32(u32(v0) + 0x80);
            }
            a1 = 0;
            if(call.guest(0x100af0,0x363478))return;   // operator new (list)
        L_363478:;
            if(v0 != 0){
                sw(u32(s1), u32(v0));
                at = 0x310000;
                v1 = lw(0x3147a0);
                v1 = sx32(u32(v1) - 1);
                at = 0x310000;
                sw(0x3147a0, u32(v1));
                at = 0x310000;
                v1 = lw(0x3147a0);
                {const bool c=v1 != 0; v1 = 0x270; if(c){goto L_3635c8;}}
                at = 0x310000;
                sw(0x3147a0, u32(v1));
                a0 = 0x360000;
                v1 = 0xe4;
                a0 = 0x35e180;
                at = 0x360000;
                v1 = 0xe3;
                sw(0x35eb88, u32(a0));
                if(v1 != 0){
                    t2 = 0xffffffff80000000ull;
                    a3 = 0xffffffff99080000ull;
                    for(;;){
                    L_3634d8:;
                        t0 = lw(u32(a0) + 4);
                        t3 = lw(u32(a0));
                        a2 = a3 | 0xb0df;
                        a1 = lw(u32(a0) + 0x634);
                        v1 = sx32(u32(v1) - 1);
                        t1 = t0 << 33;
                        t0 = t0 & 1;
                        t1 = t1 >> 33;
                        if (t0 == 0) a2 = 0;
                        t0 = t3 & t2;
                        t0 = t0 | t1;
                        t0 = sx32(u32(t0) >> 1);
                        a2 = t0 ^ a2;
                        a1 = a1 ^ a2;
                        sw(u32(a0), u32(a1));
                        a0 = sx32(u32(a0) + 4);
                        if(v1 == 0)break;
                        if(call.checkpoint(32,0x3634d8)){call.left=true;return;}
                    }
                }
                v1 = 0x18d;
                v1 = 0x18c;
                t2 = 0xffffffff80000000ull;
                if(v1 != 0){
                    a3 = 0xffffffff99080000ull;
                    for(;;){
                    L_363538:;
                        t0 = lw(u32(a0) + 4);
                        t3 = lw(u32(a0));
                        a2 = a3 | 0xb0df;
                        a1 = lw(u32(a0) - 0x38c);
                        v1 = sx32(u32(v1) - 1);
                        t1 = t0 << 33;
                        t0 = t0 & 1;
                        t1 = t1 >> 33;
                        if (t0 == 0) a2 = 0;
                        t0 = t3 & t2;
                        t0 = t0 | t1;
                        t0 = sx32(u32(t0) >> 1);
                        a2 = t0 ^ a2;
                        a1 = a1 ^ a2;
                        sw(u32(a0), u32(a1));
                        a0 = sx32(u32(a0) + 4);
                        if(v1 == 0)break;
                        if(call.checkpoint(32,0x363538)){call.left=true;return;}
                    }
                }
                at = 0x360000;
                a2 = lw(0x35e180);
                a1 = 0xffffffff99080000ull;
                t1 = lw(u32(a0));
                t0 = 0xffffffff80000000ull;
                v1 = lw(u32(a0) - 0x38c);
                a1 = 0xffffffff9908b0dfull;
                a3 = a2 << 33;
                a2 = a2 & 1;
                a3 = a3 >> 33;
                t0 = t1 & t0;
                if (a2 == 0) a1 = 0;
                a2 = t0 | a3;
                a2 = sx32(u32(a2) >> 1);
                a1 = a2 ^ a1;
                v1 = v1 ^ a1;
                sw(u32(a0), u32(v1));
            L_3635c8:;
                at = 0x360000;
                a2 = lw(0x35eb88);
                v1 = 0xffffffff9d2c0000ull;
                a1 = 0xffffffff9d2c5680ull;
                a0 = 0xffffffffefc60000ull;
                v1 = -16;
                a3 = lw(u32(a2));
                at = 0x360000;
                a2 = sx32(u32(a2) + 4);
                sw(0x35eb88, u32(a2));
                a2 = sx32(u32(a3) >> 11);
                a3 = a3 ^ a2;
                a2 = sx32(u32(a3) << 7);
                a1 = a2 & a1;
                a3 = a3 ^ a1;
                a1 = sx32(u32(a3) << 15);
                a0 = a1 & a0;
                a3 = a3 ^ a0;
                a0 = sx32(u32(a3) >> 18);
                a3 = a3 ^ a0;
                a0 = a3 & 0x3f;
                a0 = sx32(u32(a0) << 5);
                v0 = sx32(u32(v0) + u32(a0));
                sw(u32(s0), u32(v0));
                v0 = lw(u32(s0));
                v0 = sx32(u32(v0) + 0x20);
                v0 = sx32(u32(v0) + 0xf);
                v0 = v0 & v1;
                v0 = sx32(u32(v0) - 0x20);
                sw(u32(s0), u32(v0));
            }else{
                s6 = 1;
                goto L_363678;
            }
            a0 = s5;
            if(call.guest(0x100be0,0x363658))return;
        L_363658:;
            s4 = sx32(u32(s4) + 1);
            s5 = 0;
            v0 = s4 < 4 ? 1 : 0;
            s2 = sx32(u32(s2) + 4);
            s1 = sx32(u32(s1) + 4);
            s0 = sx32(u32(s0) + 4);
            if(v0 != 0){if(call.checkpoint(32,0x362f80)){call.left=true;return;} goto L_362f80;}
        }
    L_363678:;
        s0 = 0;
        if(s6 != 0){
            for(;;){
            L_363680:;
                a0 = lw(u32(s3));
                if(call.guest(0x100be0,0x363688))return;
            L_363688:;
                s0 = sx32(u32(s0) + 1);
                sw(u32(s3), 0);
                v0 = s0 < 4 ? 1 : 0;
                s3 = sx32(u32(s3) + 4);
                if(v0 == 0)break;
                if(call.checkpoint(32,0x363680)){call.left=true;return;}
            }
        }else{
            at = 0x370000;
            v0 = lw(0x36d880);   // the battle system
            s5 = 0;
            s4 = 3;
            s3 = sx32(u32(sp) + 0x10c);
            s2 = sx32(u32(sp) + 0xec);
            s1 = sx32(u32(sp) + 0xfc);
            s6 = lw(u32(v0) + 0x68);
            s0 = sx32(u32(s6) + 0xc);
            for(;;){
            L_3636d0:;
                v0 = lw(u32(s3));
                if(v0 != 0){
                    if(s5 == 0){
                        a0 = lw(u32(fp) + 0x7c);
                        a1 = lw(u32(s1));
                        a2 = lw(u32(s2));
                        if(call.guest(0x118760,0x3636f4))return;
                    L_3636f4:;
                    }else{
                        a0 = lw(u32(fp) + 0x7c);
                        a1 = lw(u32(s1));
                        a2 = lw(u32(s2));
                        if(call.guest(0x118910,0x363710))return;
                    }
                L_363710:;
                    v0 = lw(u32(s3));
                    s5 = sx32(u32(s5) + 1);
                    sw(u32(s0) + 0xbc, u32(v0));
                }
                s4 = sx32(u32(s4) - 1);
                s3 = sx32(u32(s3) - 4);
                s2 = sx32(u32(s2) - 4);
                s1 = sx32(u32(s1) - 4);
                s0 = sx32(u32(s0) - 4);
                if(s64(s4) < 0)break;
                if(call.checkpoint(32,0x3636d0)){call.left=true;return;}
            }
            a0 = lw(u32(fp) + 0x7c);
            if(call.guest(0x100c90,0x363740))return;
        L_363740:;
            v1 = lw(u32(fp) + 0x7c);
            v0 = 1;
            at = 0x360000;
            sw(0x35db30, u32(v1));
            sb(u32(sp) + 0xc0, u32(v0));
            at = 0x360000;
            v0 = lw(u32(fp) + 0x7c);
            sw(0x35dc20, u32(v0));
            v0 = lw(u32(fp) + 0x7c);
            sw(u32(s6) + 0xa8, u32(v0));
            goto L_363798;
        }
        v0 = lw(u32(sp) + 0xa0);
        v0 = sx32(u32(v0) + 4);
        sw(u32(sp) + 0xa0, u32(v0));
        v0 = lw(u32(sp) + 0xb0);
        v0 = sx32(u32(v0) + 1);
        sw(u32(sp) + 0xb0, u32(v0));
        v0 = lw(u32(sp) + 0xb0);
        v0 = v0 < 3 ? 1 : 0;
        if(v0 == 0)break;
        if(call.checkpoint(32,0x362f38)){call.left=true;return;}
    }
L_363798:;
    v0 = lbu(u32(sp) + 0xc0);
    if(v0 == 0){
        a0 = lw(u32(fp) + 0x7c);
        if(a0 != 0){
            t9 = lw(u32(a0) + 0x54);
            t9 = lw(u32(t9) + 8);
            a1 = 1;
            if(call.guest(u32(t9),0x3637c0))return;
        }
    L_3637c0:;
        sw(u32(fp) + 0x7c, 0);
    }
    a0 = lw(u32(sp) + 0xd8);
    if(call.guest(0x100be0,0x3637d0))return;
L_3637d0:;
    a0 = lw(u32(sp) + 0xdc);
    if(call.guest(0x100be0,0x3637d8))return;
L_3637d8:;
    ra = ld(u32(sp) + 0x90);
    call.load128(u32(sp) + 0x80, 30);
    call.load128(u32(sp) + 0x70, 23);
    call.load128(u32(sp) + 0x60, 22);
    call.load128(u32(sp) + 0x50, 21);
    call.load128(u32(sp) + 0x40, 20);
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x110);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3abfe0[]={
    {0x3ac178,0x397d60,true},
    {0x3ac1c8,0},
    {0x3ac404,0x37b800,true},
    {0x3ac440,0},
    {0x3ac450,0x214a10},
    {0x3ac45c,0x12e2d8},
    {0x3ac4a8,0x37d940,true},
    {0x3ac590,0x3d47e0,true},
    {0x3ac5a8,0x47ded0,true},
    {0x3ac5b8,0},
    {0x3ac5e0,0x3d47e0,true},
    {0x3ac5f8,0x47ade0,true},
    {0x3ac63c,0x4f60e0,true},
    {0x3ac678,0},
    {0x3ac684,0x391ce0,true},
    {0x3ac6a8,0x4e90c0,true},
    {0x3ac6c0,0x4e9540,true},
    {0x3ac6f4,0x10fe70},
    {0x3ac71c,0x10fe70},
    {0x3ac76c,0x514630},
    {0x3ac78c,0},
    {0x3ac7e0,0x35eff0},
    {0x3ac80c,0x505a10,true},
    {0x3ac82c,0x10fa70},
    {0x3ac844,0x100ab0},
    {0x3ac858,0x4f6c30},
    {0x3ac880,0x366990},
    {0x3ac890,0x366990},
    {0x3ac8a0,0x4f69e0,true},
    {0x3ac8bc,0},
    {0x3ac8c4,0x4f60f0,true},
    {0x3ac8ec,0x11f650},
    {0x3ac978,0x35eff0},
    {0x3ac998,0x4f60e0,true},
    {0x3ac9d4,0x11f640},
    {0x3ac9f4,0x10fa70},
    {0x3aca18,0},
    {0x3acb38,0},
    {0x3acc8c,0x3ab7b0,true},
    {0x3acc98,0x3946f0,true},
    {0x3acca0,0x394550,true},
    {0x3acca8,0x3951d0,true},
    {0x3accb0,0x394df0,true},
    {0x3acd50,0x394190,true},
    {0x3acd98,0},
    {0x3acda4,0x35f040},
    {0x3acdc8,0x35eff0},
    {0x3ace00,0},
    {0x3ace0c,0x35f040},
    {0x3ace28,0x35eff0},
    {0x3ace50,0},
    {0x3ace60,0},
    {0x3ace6c,0x35f040},
    {0x3acf00,0x35f040},
    {0x3acf10,0x35f040},
    {0x3acf20,0x399520,true},
    {0x3acf78,0x10e5d0},
    {0x3acf88,0x10fc00},
    {0x3acfa0,0x10e030},
    {0x3acfdc,0},
    {0x3acffc,0x100b30},
    {0x3ad040,0x1118e0},
    {0x3ad054,0x10e820},
    {0x3ad060,0x10e290},
    {0x3ad0b0,0},
    {0x3ad0d0,0},
    {0x3ad124,0x1118e0},
    {0x3ad138,0x10e820},
    {0x3ad144,0x10e290},
    {0x3ad1b0,0},
    {0x3ad2a8,0},
    {0x3ad30c,0x10c740},
    {0x3ad350,0},
    {0x3ad448,0},
    {0x3ad488,0x1118e0},
    {0x3ad49c,0x10e820},
    {0x3ad4a8,0x10e290},
    {0x3ad560,0},
    {0x3ad580,0},
    {0x3ad5d4,0x1118e0},
    {0x3ad5e8,0x10e820},
    {0x3ad5f4,0x10e290},
    {0x3ad658,0x1118e0},
    {0x3ad66c,0x10e820},
    {0x3ad678,0x10e290},
    {0x3ad680,0x2bedb0},
    {0x3ad690,0},
    {0x3ad794,0x4ddb90,true},
    {0x3ad7e0,0x2bedb0},
    {0x3ad7f4,0},
};
}
// mod028::fn_3abfe0 (mod028 3abfe0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3abfe0,"mod028::fn_3abfe0",0x27bdfee0u,kSites_3abfe0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3abfe0:break;
    case 0x3ac178:goto L_3ac178;
    case 0x3ac1c8:goto L_3ac1c8;
    case 0x3ac404:goto L_3ac404;
    case 0x3ac440:goto L_3ac440;
    case 0x3ac450:goto L_3ac450;
    case 0x3ac45c:goto L_3ac45c;
    case 0x3ac4a8:goto L_3ac4a8;
    case 0x3ac590:goto L_3ac590;
    case 0x3ac5a8:goto L_3ac5a8;
    case 0x3ac5b8:goto L_3ac5b8;
    case 0x3ac5e0:goto L_3ac5e0;
    case 0x3ac5f8:goto L_3ac5f8;
    case 0x3ac63c:goto L_3ac63c;
    case 0x3ac678:goto L_3ac678;
    case 0x3ac684:goto L_3ac684;
    case 0x3ac6a8:goto L_3ac6a8;
    case 0x3ac6c0:goto L_3ac6c0;
    case 0x3ac6f4:goto L_3ac6f4;
    case 0x3ac71c:goto L_3ac71c;
    case 0x3ac76c:goto L_3ac76c;
    case 0x3ac78c:goto L_3ac78c;
    case 0x3ac7e0:goto L_3ac7e0;
    case 0x3ac80c:goto L_3ac80c;
    case 0x3ac82c:goto L_3ac82c;
    case 0x3ac844:goto L_3ac844;
    case 0x3ac858:goto L_3ac858;
    case 0x3ac880:goto L_3ac880;
    case 0x3ac890:goto L_3ac890;
    case 0x3ac8a0:goto L_3ac8a0;
    case 0x3ac8bc:goto L_3ac8bc;
    case 0x3ac8c4:goto L_3ac8c4;
    case 0x3ac8ec:goto L_3ac8ec;
    case 0x3ac978:goto L_3ac978;
    case 0x3ac998:goto L_3ac998;
    case 0x3ac9d4:goto L_3ac9d4;
    case 0x3ac9f4:goto L_3ac9f4;
    case 0x3aca18:goto L_3aca18;
    case 0x3acb38:goto L_3acb38;
    case 0x3acc8c:goto L_3acc8c;
    case 0x3acc98:goto L_3acc98;
    case 0x3acca0:goto L_3acca0;
    case 0x3acca8:goto L_3acca8;
    case 0x3accb0:goto L_3accb0;
    case 0x3acd50:goto L_3acd50;
    case 0x3acd98:goto L_3acd98;
    case 0x3acda4:goto L_3acda4;
    case 0x3acdc8:goto L_3acdc8;
    case 0x3ace00:goto L_3ace00;
    case 0x3ace0c:goto L_3ace0c;
    case 0x3ace28:goto L_3ace28;
    case 0x3ace50:goto L_3ace50;
    case 0x3ace60:goto L_3ace60;
    case 0x3ace6c:goto L_3ace6c;
    case 0x3acf00:goto L_3acf00;
    case 0x3acf10:goto L_3acf10;
    case 0x3acf20:goto L_3acf20;
    case 0x3acf78:goto L_3acf78;
    case 0x3acf88:goto L_3acf88;
    case 0x3acfa0:goto L_3acfa0;
    case 0x3acfdc:goto L_3acfdc;
    case 0x3acffc:goto L_3acffc;
    case 0x3ad040:goto L_3ad040;
    case 0x3ad054:goto L_3ad054;
    case 0x3ad060:goto L_3ad060;
    case 0x3ad0b0:goto L_3ad0b0;
    case 0x3ad0d0:goto L_3ad0d0;
    case 0x3ad124:goto L_3ad124;
    case 0x3ad138:goto L_3ad138;
    case 0x3ad144:goto L_3ad144;
    case 0x3ad1b0:goto L_3ad1b0;
    case 0x3ad2a8:goto L_3ad2a8;
    case 0x3ad30c:goto L_3ad30c;
    case 0x3ad350:goto L_3ad350;
    case 0x3ad448:goto L_3ad448;
    case 0x3ad488:goto L_3ad488;
    case 0x3ad49c:goto L_3ad49c;
    case 0x3ad4a8:goto L_3ad4a8;
    case 0x3ad560:goto L_3ad560;
    case 0x3ad580:goto L_3ad580;
    case 0x3ad5d4:goto L_3ad5d4;
    case 0x3ad5e8:goto L_3ad5e8;
    case 0x3ad5f4:goto L_3ad5f4;
    case 0x3ad658:goto L_3ad658;
    case 0x3ad66c:goto L_3ad66c;
    case 0x3ad678:goto L_3ad678;
    case 0x3ad680:goto L_3ad680;
    case 0x3ad690:goto L_3ad690;
    case 0x3ad794:goto L_3ad794;
    case 0x3ad7e0:goto L_3ad7e0;
    case 0x3ad7f4:goto L_3ad7f4;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x120);
    at = 0x370000;
    sd(u32(sp) + 0x80, ra);
    call.save128(u32(sp) + 0x70, 23);
    call.save128(u32(sp) + 0x60, 22);
    call.save128(u32(sp) + 0x50, 21);
    call.save128(u32(sp) + 0x40, 20);
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    v1 = lw(0x36d880);   // the battle system
    s0 = a0;
    a0 = lw(u32(v1) + 0x68);
    a0 = lbu(u32(a0) + 0x4d);
    a0 = a0 & 8;
    if(a0 == 0){
        a0 = lb(u32(v1) + 0x52);
        at = s64(a0) < -13ll ? 1u : 0u;
        if(a0 != 0){
            if(at != 0) goto L_3ac100;
            at = 0x360000;
            a0 = 0x3c6e0000;
            a3 = lwu(0x35da00);   // the random seed
            a2 = 0x3c6ef35f;
            a0 = 0x3e540000;
            a1 = 0x3f800000;
            a0 = 0x3e54fdf4;
            fu[0] = u32(a0);
            fu[1] = u32(a1);
            a0 = a3 << 6;
            at = 0x360000;
            a0 = a0 + a3;
            a0 = a0 << 6;
            a0 = a0 + a3;
            a0 = a0 << 2;
            a0 = a0 + a3;
            a0 = a0 << 2;
            a3 = a0 + a3;
            a0 = a3 << 2;
            a3 = a3 + a0;
            a0 = a3 << 2;
            a0 = a3 + a0;
            a0 = a0 + a2;
            a0 = a0 << 32;
            a0 = static_cast<uint64_t>(s64(a0) >> 32);
            sw(0x35da00, u32(a0));   // the random seed
            at = 0x360000;
            a0 = lw(0x35da00);   // the random seed
            a0 = a0 << 41;
            a0 = a0 >> 41;
            a0 = a0 | a1;
            sw(u32(sp) + 0x11c, u32(a0));
            fu[2] = lwu(u32(sp) + 0x11c);
            fu[1] = bozo::fsub(ctx, fu[2], fu[1]);
            bozo::fcompare(ctx, bozo::ps2f::lt(fu[1], fu[0]));
            if(!bozo::fcond(ctx)) goto L_3ac100;
            a0 = lb(u32(v1) + 0x52);
            at = 0x370000;
            a0 = sx32(u32(a0) - 1);
            sb(u32(v1) + 0x52, u32(a0));
            v1 = lw(0x36d880);   // the battle system
            a0 = sx32(u32(v1) + 0x52);
            v1 = lb(u32(v1) + 0x52);
            if(s64(v1) > 0) goto L_3ac100;
            v1 = -12;
            sb(u32(a0), u32(v1));
        }
    L_3ac100:;
        at = 0x370000;
        v1 = lw(0x36d880);   // the battle system
        fu[1] = lwu(u32(s0) + 0x1cc);
        fu[0] = 0;
        bozo::fcompare(ctx, bozo::ps2f::le(fu[1], fu[0]));
        fu[2] = lwu(u32(v1) + 0x30);
        if(!(bozo::fcond(ctx))){
            fu[0] = bozo::fsub(ctx, fu[1], fu[2]);
            sw(u32(s0) + 0x1cc, fu[0]);
        }
        fu[1] = lwu(u32(s0) + 0x1d0);
        fu[0] = 0;
        bozo::fcompare(ctx, bozo::ps2f::le(fu[1], fu[0]));
        fu[0] = bozo::fsub(ctx, fu[1], fu[2]);
        if(!(bozo::fcond(ctx))){
            sw(u32(s0) + 0x1d0, fu[0]);
        }
        v1 = lw(u32(s0) + 0x14);
        at = v1 < 6 ? 1 : 0;
        a0 = 0x510000;
        if(at != 0){
            v1 = sx32(u32(v1) << 2);
            a0 = 0x510150;
            v1 = sx32(u32(v1) + u32(a0));
            v1 = lw(u32(v1));
            { const uint32_t target = u32(v1); switch (target) { case 0x3ac170: goto L_3ac170; case 0x3ac1a0: goto L_3ac1a0; case 0x3ac4d0: goto L_3ac4d0; case 0x3acf18: goto L_3acf18; case 0x3acf28: goto L_3acf28; case 0x3acfb8: goto L_3acfb8; default: break; } bozo_call_indirect(rdram, ctx, rt, target); return; }
        L_3ac170:;
            a0 = s0;
            if(call.direct(0x397d60,0x3ac178))return;
        L_3ac178:;
            at = 0x370000;
            a0 = 3;
            v1 = lw(0x36d880);   // the battle system
            v1 = lw(u32(v1) + 0x68);
            sb(u32(v1) + 0x4c, u32(a0));
            v1 = lw(u32(s0) + 0x14);
            v1 = sx32(u32(v1) + 1);
            sw(u32(s0) + 0x14, u32(v1));
            goto L_3ad6b8;
        L_3ac1a0:;
            v1 = lw(u32(s0) + 0x18);
            at = 0x370000;
            if(v1 == 0){
                v1 = lw(0x36d880);   // the battle system
                v1 = lw(u32(v1) + 0x68);
                a0 = lw(u32(v1) + 0xe8);
                a2 = 0;
                if(a0 != 0){
                    a1 = 0;
                    for(;;){
                    L_3ac1c8:;
                        v1 = lw(u32(a0) + 0x44);
                        if(v1 != 0){
                            a3 = 1;
                            if(v1 != 0){
                                a3 = lw(u32(v1) + 0x818);
                                if(a3 == 0){
                                    a3 = 1;
                                    goto L_3ac250;
                                }
                                t3 = lhu(u32(a3) + 0x62);
                                t0 = lw(u32(a3) + 0x30);
                                t2 = lw(u32(a3) + 0x14);
                                t1 = lw(u32(a3) + 4);
                                t0 = sx32(u32(t3) + u32(t0));
                                a3 = lw(u32(a3) + 0x1c);
                                t0 = t1 ^ t0;
                                a3 = a3 ^ t0;
                                if(t2 != a3){
                                    a3 = 0x120;
                                }else{
                                    a3 = t3 ^ 0xa9c3;
                                }
                                a3 = a3 & 0x20;
                                if(a3 != 0){
                                    a3 = 1;
                                    goto L_3ac250;
                                }
                                a3 = 0;
                            }
                        L_3ac250:;
                            if(a3 != 0) goto L_3ac2f8;
                            a3 = 0;
                            if(v1 != 0){
                                a3 = lbu(u32(v1) + 0x1008);
                                a3 = a3 << 62;
                                a3 = a3 >> 63;
                            }
                            a3 = a3 & 0xff;
                            if(a3 == 0) goto L_3ac2f8;
                            a3 = 1;
                            if(v1 != 0){
                                a3 = lbu(u32(v1) + 0x1006);
                                a3 = a3 << 62;
                                a3 = a3 >> 63;
                            }
                            if(a3 != 0) goto L_3ac2f8;
                            a3 = lw(u32(v1) + 0x818);
                            if(a3 == 0) goto L_3ac2f8;
                            t3 = lhu(u32(a3) + 0x62);
                            t0 = lw(u32(a3) + 0x30);
                            t2 = lw(u32(a3) + 0x14);
                            t1 = lw(u32(a3) + 4);
                            t0 = sx32(u32(t3) + u32(t0));
                            a3 = lw(u32(a3) + 0x1c);
                            t0 = t1 ^ t0;
                            a3 = a3 ^ t0;
                            if(t2 != a3){
                                a3 = 0x120;
                            }else{
                                a3 = t3 ^ 0xa9c3;
                            }
                            a3 = a3 & 0xb62;
                            if(a3 != 0) goto L_3ac2f8;
                            a3 = lw(u32(v1) + 0x588);
                            if(a3 == 0) goto L_3ac2f8;
                            v1 = lbu(u32(v1) + 0xb6);
                            if(v1 == 0) goto L_3ac308;
                        }
                    L_3ac2f8:;
                        a1 = sx32(u32(a1) + 1);
                        v1 = s64(a1) < 8ll ? 1u : 0u;
                        a0 = sx32(u32(a0) + 4);
                        if(v1 == 0)break;
                        if(call.checkpoint(32,0x3ac1c8)){call.left=true;return;}
                    }
                L_3ac308:;
                    v1 = s64(a1) < 8ll ? 1u : 0u;
                    if(v1 != 0) goto L_3ac318;
                    a2 = 1;
                }
            L_3ac318:;
                if(a2 == 0) goto L_3ad6b8;
                v1 = lw(u32(s0) + 0x18);
                v1 = sx32(u32(v1) + 1);
                sw(u32(s0) + 0x18, u32(v1));
                goto L_3ad6b8;
            }
            at = 0x370000;
            a0 = lw(0x36d880);   // the battle system
            v1 = 0;
            v0 = -65;
            v1 = 0;
            a1 = lw(u32(a0) + 0x68);
            at = 0x370000;
            a0 = lbu(u32(a1) + 0x19f);
            v0 = a0 & v0;
            v0 = v0 | v1;
            sb(u32(a1) + 0x19f, u32(v0));
            v1 = lw(0x36d880);   // the battle system
            v0 = lw(u32(s0) + 0x218);
            v1 = lw(u32(v1) + 0x68);
            at = 0x370000;
            v0 = lw(u32(v0) + 0x2f8);
            s1 = lw(u32(v1) + 0xb0);
            sw(u32(s1) + 0x88, u32(v0));
            v0 = lw(0x36d880);   // the battle system
            v0 = lw(u32(v0) + 0x8c);
            v0 = lbu(u32(v0) + 0xe8);
            v0 = v0 << 56;
            v0 = v0 >> 57;
            v1 = sx32(u32(v0) >> 1);
            if(s64(v0) >= 0){
                fu[0] = u32(v0);
                fu[2] = bozo::ps2f::fromInt(fu[0]);
            }else{
                v0 = v0 & 1;
                v1 = v1 | v0;
                fu[0] = u32(v1);
                fu[2] = bozo::ps2f::fromInt(fu[0]);
                fu[2] = bozo::fadd(ctx, fu[2], fu[2]);
            }
            v1 = 0x3c010000;
            v0 = 0x41870000;
            a0 = 0x3c0101f3;
            a2 = 0;
            fu[1] = u32(a0);
            v1 = 0x41873333;
            v0 = 0x41090000;
            fu[1] = bozo::fmul(ctx, fu[1], fu[2]);
            v0 = 0x4109999a;
            fu[0] = u32(v1);
            fu[1] = bozo::fmul(ctx, fu[0], fu[1]);
            fu[0] = u32(v0);
            fu[0] = bozo::fadd(ctx, fu[0], fu[1]);
            sw(u32(s1) + 0x130, fu[0]);
            a1 = lw(u32(s0) + 0x160);
            a0 = s1;
            if(call.direct(0x37b800,0x3ac404))return;
        L_3ac404:;
            v1 = lbu(u32(s1) + 0x75);
            v0 = 1;
            if(v1 != v0){
                sb(u32(s1) + 0x75, u32(v0));
                v1 = lw(u32(s1) + 0x54);
                v0 = 2;
                if(v1 != v0) goto L_3ac440;
                v0 = lw(u32(s1) + 0x44);
                sb(u32(v0) + 0x97, 0);
                t9 = lw(u32(s1));
                t9 = lw(u32(t9) + 0x20);
                a0 = s1;
                if(call.guest(u32(t9),0x3ac440))return;
            }
        L_3ac440:;
            v0 = lw(u32(s0) + 0x218);
            a1 = sx32(u32(sp) + 0x100);
            a0 = sx32(u32(v0) + 0x110);
            if(call.guest(0x214a10,0x3ac450))return;
        L_3ac450:;
            fu[13] = lwu(u32(sp) + 0x100);
            fu[12] = lwu(u32(sp) + 0x108);
            if(call.guest(0x12e2d8,0x3ac45c))return;
        L_3ac45c:;
            v1 = 0x43340000;
            v0 = 0x40490000;
            fu[2] = u32(v1);
            v0 = 0x40490fdb;
            fu[1] = u32(v0);
            a0 = s1;
            fu[0] = bozo::fmul(ctx, fu[2], fu[0]);
            v0 = 0x42b40000;
            fu[1] = bozo::fdiv(ctx, fu[0], fu[1]);
            fu[0] = u32(v0);
            fu[0] = bozo::fsub(ctx, fu[1], fu[0]);
            sw(u32(s1) + 0x12c, fu[0]);
            sw(u32(s1) + 0x184, 0);
            sw(u32(s1) + 0x188, 0);
            sw(u32(s1) + 0x18c, 0);
            sw(u32(s1) + 0x190, 0);
            sw(u32(s1) + 0x194, 0);
            if(call.direct(0x37d940,0x3ac4a8))return;
        L_3ac4a8:;
            call.load128(u32(s1) + 0x1f0, 3);
            call.save128(u32(s1) + 0x20, 3);
            call.load128(u32(s1) + 0x200, 3);
            call.save128(u32(s1) + 0x30, 3);
            sw(u32(s0) + 0x18, 0);
            v1 = lw(u32(s0) + 0x14);
            v1 = sx32(u32(v1) + 1);
            sw(u32(s0) + 0x14, u32(v1));
            goto L_3ad6b8;
        L_3ac4d0:;
            at = 0x370000;
            v1 = lw(0x36d880);   // the battle system
            v0 = lbu(u32(v1) + 0x53);
            v0 = v0 << 60;
            v0 = v0 >> 63;
            if(v0 != 0){
                v0 = lw(u32(v1) + 0x68);
                v1 = 4;
                sb(u32(v0) + 0x4c, u32(v1));
            }
            at = 0x370000;
            a0 = lw(0x36d880);   // the battle system
            v0 = lw(u32(a0) + 0x68);
            v0 = lbu(u32(v0) + 0x4d);
            v0 = v0 & 0xb;
            if(v0 == 0){
                fu[1] = lwu(u32(a0) + 0x30);
                v0 = 0x425c0000;
                fu[0] = u32(v0);
                v0 = lw(u32(a0) + 0x44);
                fu[0] = bozo::fmul(ctx, fu[0], fu[1]);
                fu[0] = bozo::ps2f::toInt(fu[0]);
                v1 = sx32(fu[0]);
                v0 = sx32(u32(v0) + u32(v1));
                sw(u32(a0) + 0x44, u32(v0));
            }
            at = 0x370000;
            v1 = lw(0x36d880);   // the battle system
            a0 = lw(u32(v1) + 0x68);
            v0 = lbu(u32(a0) + 0x4c);
            v0 = s64(v0) < 4ll ? 1u : 0u;
            if(v0 == 0){
                v0 = lw(u32(v1) + 0x68);
                v1 = 4;
                sb(u32(v0) + 0x4c, u32(v1));
                v0 = lw(u32(s0) + 0xf4);
                at = 0x370000;
                if(v0 != 0){
                    v0 = lw(0x36d880);   // the battle system
                    a2 = lw(u32(s0) + 0x180);
                    a3 = lw(u32(s0) + 0x184);
                    v0 = lw(u32(v0) + 0x68);
                    a0 = lw(u32(v0) + 0xe4);
                    a1 = lw(u32(s0) + 0x17c);
                    if(call.direct(0x3d47e0,0x3ac590))return;
                L_3ac590:;
                    v0 = v0 & 0xff;
                    if(v0 != 0){
                        a0 = lw(u32(s0) + 0xf4);
                        a1 = 1;
                        if(call.direct(0x47ded0,0x3ac5a8))return;
                    }
                L_3ac5a8:;
                    sw(u32(s0) + 0xf4, 0);
                }
                s2 = 0;
                s1 = s0;
                for(;;){
                L_3ac5b8:;
                    v0 = lw(u32(s1) + 0xf8);
                    at = 0x370000;
                    if(v0 != 0){
                        v0 = lw(0x36d880);   // the battle system
                        a2 = lw(u32(s1) + 0x3f0);
                        a3 = lw(u32(s1) + 0x400);
                        v0 = lw(u32(v0) + 0x68);
                        a0 = lw(u32(v0) + 0xe4);
                        a1 = lw(u32(s1) + 0x3e0);
                        if(call.direct(0x3d47e0,0x3ac5e0))return;
                    L_3ac5e0:;
                        v0 = v0 & 0xff;
                        if(v0 != 0){
                            a0 = lw(u32(s1) + 0xf8);
                            a1 = 1;
                            if(call.direct(0x47ade0,0x3ac5f8))return;
                        }
                    L_3ac5f8:;
                        sw(u32(s1) + 0xf8, 0);
                    }
                    s2 = sx32(u32(s2) + 1);
                    v0 = s64(s2) < 4ll ? 1u : 0u;
                    s1 = sx32(u32(s1) + 4);
                    if(v0 == 0)break;
                    if(call.checkpoint(32,0x3ac5b8)){call.left=true;return;}
                }
                at = 0x370000;
                v0 = lw(0x36d880);   // the battle system
                v1 = lw(u32(v0) + 0x68);
                v0 = lbu(u32(v1) + 0x4e);
                v0 = v0 & 0xe8;
                sb(u32(v1) + 0x4e, u32(v0));
                a0 = lw(u32(s0) + 0x2bc);
                a1 = 1;
                if(a0 != 0){
                    if(call.direct(0x4f60e0,0x3ac63c))return;
                L_3ac63c:;
                    sw(u32(s0) + 0x2bc, 0);
                }
                at = 0x370000;
                v1 = lw(0x36d880);   // the battle system
                a0 = 0x3f800000;
                v0 = 1;
                s1 = 0;
                v1 = lw(u32(v1) + 0x68);
                at = 0x370000;
                sw(u32(v1) + 0x60, u32(a0));
                v1 = lw(0x36d880);   // the battle system
                v1 = lw(u32(v1) + 0x68);
                s3 = lw(u32(v1) + 0x148);
                sb(u32(s3) + 0x438, u32(v0));
                s2 = s3;
                for(;;){
                L_3ac678:;
                    a1 = lw(u32(s2) + 0x18);
                    a0 = s3;
                    if(call.direct(0x391ce0,0x3ac684))return;
                L_3ac684:;
                    s1 = sx32(u32(s1) + 1);
                    v0 = s64(s1) < 4ll ? 1u : 0u;
                    s2 = sx32(u32(s2) + 0x108);
                    if(v0 == 0)break;
                    if(call.checkpoint(32,0x3ac678)){call.left=true;return;}
                }
                at = 0x370000;
                v0 = lw(0x36d880);   // the battle system
                v0 = lw(u32(v0) + 0x68);
                a0 = lw(u32(v0) + 0x164);
                if(call.direct(0x4e90c0,0x3ac6a8))return;
            L_3ac6a8:;
                at = 0x370000;
                v0 = lw(0x36d880);   // the battle system
                v0 = lw(u32(v0) + 0x68);
                a0 = lw(u32(v0) + 0x168);
                a1 = 1;
                if(call.direct(0x4e9540,0x3ac6c0))return;
            L_3ac6c0:;
                a0 = lw(u32(s0) + 0x140);
                if(a0 != 0){
                    sb(u32(a0) + 0x104, 0);
                    v1 = 4;
                    sb(u32(a0) + 0x105, u32(v1));
                }
                a1 = lw(u32(s0) + 0x350);
                v1 = -1;
                at = 0x360000;
                if(a1 != v1){
                    a0 = lw(0x35ddb0);   // the sound player
                    a2 = 0;
                    if(call.guest(0x10fe70,0x3ac6f4))return;
                L_3ac6f4:;
                    v1 = -1;
                    sw(u32(s0) + 0x350, u32(v1));
                }
                a1 = lw(u32(s0) + 0x360);
                v1 = -1;
                at = 0x360000;
                if(a1 != v1){
                    a0 = lw(0x35ddb0);   // the sound player
                    a2 = 0;
                    if(call.guest(0x10fe70,0x3ac71c))return;
                L_3ac71c:;
                    v1 = -1;
                    sw(u32(s0) + 0x360, u32(v1));
                }
                v1 = lw(u32(s0) + 0x14);
                v1 = sx32(u32(v1) + 1);
                sw(u32(s0) + 0x14, u32(v1));
                sw(u32(s0) + 0x18, 0);
                sw(u32(s0) + 0x1c, 0);
                sw(u32(s0) + 0x20, 0);
                goto L_3ad6b8;
            }
            v0 = lbu(u32(a0) + 0x19f);
            v0 = v0 & 1;
            s6 = lw(u32(v1) + 0x7c);
            if(v0 != 0){
                a0 = lw(u32(v1) + 0x78);
                if(a0 == 0) goto L_3ac7c0;
                if(call.guest(0x514630,0x3ac76c))return;
            L_3ac76c:;
                at = 0x370000;
                if(v0 == 0) goto L_3ac7c0;
                v0 = lw(0x36d880);   // the battle system
                a0 = lw(u32(v0) + 0x78);
                t9 = lw(u32(a0));
                t9 = lw(u32(t9) + 0x10);
                if(call.guest(u32(t9),0x3ac78c))return;
            L_3ac78c:;
                at = 0x370000;
                v0 = -2;
                a0 = lw(0x36d880);   // the battle system
                v1 = 0;
                sw(u32(a0) + 0x78, 0);
                at = 0x370000;
                a0 = lw(0x36d880);   // the battle system
                a1 = lw(u32(a0) + 0x68);
                a0 = lbu(u32(a1) + 0x19f);
                v0 = a0 & v0;
                v0 = v0 | v1;
                sb(u32(a1) + 0x19f, u32(v0));
            }
        L_3ac7c0:;
            v1 = lw(u32(s0) + 0x2c0);
            if(v1 == 0){
                v0 = lbu(u32(s0) + 0x43d);
                a0 = s6;
                if(v0 == 0) goto L_3acc58;
                a1 = 0;
                if(call.guest(0x35eff0,0x3ac7e0))return;
            L_3ac7e0:;
                v0 = v0 & 8;
                at = 0x370000;
                if(v0 == 0) goto L_3acc58;
                a1 = 0x1c;
                a0 = lw(0x36d880);   // the battle system
                a2 = 0;
                a3 = 0;
                t0 = 0x7f;
                t1 = 0x40;
                t2 = 0;
                if(call.direct(0x505a10,0x3ac80c))return;
            L_3ac80c:;
                a1 = lw(u32(s0) + 0x350);
                at = 0x360000;
                if(s64(a1) > 0){
                    a2 = 0x1b;
                    a0 = lw(0x35ddb0);   // the sound player
                    a3 = 0x11;
                    t0 = 0;
                    if(call.guest(0x10fa70,0x3ac82c))return;
                L_3ac82c:;
                }
                v0 = lw(u32(s0) + 0x2bc);
                a0 = 0x190;
                if(v0 == 0){
                    a1 = 0;
                    if(call.guest(0x100ab0,0x3ac844))return;   // operator new
                L_3ac844:;
                    s2 = v0;
                    a0 = s2;
                    if(s2 != 0){
                        if(call.guest(0x4f6c30,0x3ac858))return;
                    L_3ac858:;
                        s2 = v0;
                    }
                    at = 0x370000;
                    if(s2 == 0) goto L_3ac8c8;
                    a1 = 0x17;
                    v0 = lw(0x36d880);   // the battle system
                    v0 = lw(u32(v0) + 0x68);
                    s1 = lw(u32(v0) + 0x144);
                    a0 = s1;
                    if(call.guest(0x366990,0x3ac880))return;
                L_3ac880:;
                    a0 = s1;
                    a1 = 0x39;
                    s1 = v0;
                    if(call.guest(0x366990,0x3ac890))return;
                L_3ac890:;
                    a1 = s1;
                    a2 = v0;
                    a0 = s2;
                    if(call.direct(0x4f69e0,0x3ac8a0))return;
                L_3ac8a0:;
                    at = 0x360000;
                    a1 = s2;
                    a0 = lw(0x35ddf8);   // the scene
                    t9 = lw(u32(a0) + 0x10);
                    t9 = lw(u32(t9) + 0x24);
                    a2 = -1;
                    if(call.guest(u32(t9),0x3ac8bc))return;
                L_3ac8bc:;
                    a0 = s2;
                    if(call.direct(0x4f60f0,0x3ac8c4))return;
                L_3ac8c4:;
                    sw(u32(s0) + 0x2bc, u32(s2));
                }
            L_3ac8c8:;
                at = 0x370000;
                v0 = lw(0x36d880);   // the battle system
                v1 = lw(u32(v0) + 0x68);
                at = 0x360000;
                v0 = lbu(u32(v1) + 0x4e);
                v0 = v0 | 1;
                sb(u32(v1) + 0x4e, u32(v0));
                a0 = lw(0x35dda0);   // the frame object
                if(call.guest(0x11f650,0x3ac8ec))return;
            L_3ac8ec:;
                v1 = 0x10e40000;
                v1 = 0x10e4b76d;
                v0 = v0 ^ v1;
                sw(u32(s0) + 0x200, u32(v0));
                v0 = lw(u32(s0) + 0x2c0);
                v0 = sx32(u32(v0) + 1);
                sw(u32(s0) + 0x2c0, u32(v0));
            }else{
                v0 = 1;
                at = 0x370000;
                if(v1 == v0){
                    v0 = 0x40a00000;
                    v1 = lw(0x36d880);   // the battle system
                    fu[1] = lwu(u32(s0) + 0x2c4);
                    fu[0] = u32(v0);
                    fu[2] = lwu(u32(v1) + 0x30);
                    fu[1] = bozo::fadd(ctx, fu[1], fu[2]);
                    bozo::fcompare(ctx, bozo::ps2f::le(fu[1], fu[0]));
                    sw(u32(s0) + 0x2c4, fu[1]);
                    if(bozo::fcond(ctx)) goto L_3acc58;
                    sw(u32(s0) + 0x2c4, 0);
                    v0 = lw(u32(s0) + 0x2c0);
                    v0 = sx32(u32(v0) + 1);
                    sw(u32(s0) + 0x2c0, u32(v0));
                    goto L_3acc58;
                }
                v0 = 2;
                if(v1 == v0){
                    v0 = lbu(u32(s0) + 0x43d);
                    a0 = s6;
                    if(v0 == 0) goto L_3acc58;
                    a1 = 0;
                    if(call.guest(0x35eff0,0x3ac978))return;
                L_3ac978:;
                    v0 = v0 & 8;
                    if(v0 == 0) goto L_3acc58;
                    a0 = lw(u32(s0) + 0x2bc);
                    a1 = 1;
                    if(a0 != 0){
                        if(call.direct(0x4f60e0,0x3ac998))return;
                    L_3ac998:;
                        sw(u32(s0) + 0x2bc, 0);
                    }
                    at = 0x370000;
                    v1 = lw(0x36d880);   // the battle system
                    v0 = 0x10e40000;
                    v0 = 0x10e4b76d;
                    a0 = lw(u32(v1) + 0x68);
                    at = 0x360000;
                    v1 = lbu(u32(a0) + 0x4e);
                    v1 = v1 & 0xfe;
                    sb(u32(a0) + 0x4e, u32(v1));
                    v1 = lw(u32(s0) + 0x200);
                    a0 = lw(0x35dda0);   // the frame object
                    a1 = v1 ^ v0;
                    if(call.guest(0x11f640,0x3ac9d4))return;
                L_3ac9d4:;
                    a1 = lw(u32(s0) + 0x350);
                    at = 0x360000;
                    if(s64(a1) > 0){
                        a2 = 0x7f;
                        a0 = lw(0x35ddb0);   // the sound player
                        a3 = 0x11;
                        t0 = 0;
                        if(call.guest(0x10fa70,0x3ac9f4))return;
                    L_3ac9f4:;
                    }
                    at = 0x370000;
                    a0 = lw(0x36d880);   // the battle system
                    t0 = 0;
                    a1 = lw(u32(a0) + 0x68);
                    v0 = lw(u32(a0) + 0x70);
                    a3 = lw(u32(a1) + 0xe8);
                    a2 = a3;
                    for(;;){
                    L_3aca18:;
                        v1 = lw(u32(a2) + 0x34);
                        if(v1 != 0){
                            v1 = lw(u32(v1) + 0x2f8);
                            if(v0 != v1) goto L_3aca40;
                            v0 = sx32(u32(t0) << 2);
                            v0 = sx32(u32(v0) + u32(a3));
                            a0 = lw(u32(v0) + 0x34);
                            goto L_3acae8;
                        }
                    L_3aca40:;
                        t0 = sx32(u32(t0) + 1);
                        v1 = s64(t0) < 12ll ? 1u : 0u;
                        a2 = sx32(u32(a2) + 4);
                        if(v1 == 0)break;
                        if(call.checkpoint(32,0x3aca18)){call.left=true;return;}
                    }
                    v1 = 0x7fff0000;
                    v1 = 0x7ffffff8;
                    v1 = s64(v0) < s64(v1) ? 1u : 0u;
                    a2 = 0;
                    if(v1 == 0){
                        a2 = 1;
                    }
                    if(a2 != 0){
                        a1 = lw(u32(a1) + 0xf0);
                        v1 = 0x7fff0000;
                        if(a1 == 0) goto L_3acae0;
                        v1 = 0x7ffffff8;
                        v1 = s64(v0) < s64(v1) ? 1u : 0u;
                        a2 = 0;
                        if(v1 == 0){
                            a2 = 1;
                        }
                        if(a2 == 0){
                            a0 = 0;
                        }else{
                            v1 = lbu(u32(a0) + 0x53);
                            v1 = v1 << 56;
                            v1 = v1 >> 63;
                            if(v1 == 0){
                                a0 = 0;
                                goto L_3acad8;
                            }
                            v1 = sx32(u32(v0) << 3);
                            v0 = sx32(u32(v1) - u32(v0));
                            v0 = sx32(u32(v0) << 4);
                            v0 = sx32(u32(v0) + u32(a1));
                            a0 = lw(u32(v0) + 0x5d4);
                        }
                    L_3acad8:;
                        goto L_3acae8;
                    }
                L_3acae0:;
                    a0 = 0;
                L_3acae8:;
                    if(a0 != 0){
                        v1 = lbu(u32(a0) + 0xb9);
                        v0 = 3;
                        if(v1 != v0) goto L_3acb08;
                        call.load128(u32(s0) + 0xd0, 2);
                        call.save128(u32(a0) + 0x170, 2);
                    }
                L_3acb08:;
                    v0 = lw(u32(s0) + 0x2c0);
                    v0 = sx32(u32(v0) + 1);
                    sw(u32(s0) + 0x2c0, u32(v0));
                    goto L_3acc58;
                }
                at = 0x370000;
                a0 = lw(0x36d880);   // the battle system
                t0 = 0;
                a1 = lw(u32(a0) + 0x68);
                v0 = lw(u32(a0) + 0x70);
                a3 = lw(u32(a1) + 0xe8);
                a2 = a3;
                for(;;){
                L_3acb38:;
                    v1 = lw(u32(a2) + 0x34);
                    if(v1 != 0){
                        v1 = lw(u32(v1) + 0x2f8);
                        if(v0 != v1) goto L_3acb60;
                        v0 = sx32(u32(t0) << 2);
                        v0 = sx32(u32(v0) + u32(a3));
                        a0 = lw(u32(v0) + 0x34);
                        goto L_3acc08;
                    }
                L_3acb60:;
                    t0 = sx32(u32(t0) + 1);
                    v1 = s64(t0) < 12ll ? 1u : 0u;
                    a2 = sx32(u32(a2) + 4);
                    if(v1 == 0)break;
                    if(call.checkpoint(32,0x3acb38)){call.left=true;return;}
                }
                v1 = 0x7fff0000;
                v1 = 0x7ffffff8;
                v1 = s64(v0) < s64(v1) ? 1u : 0u;
                a2 = 0;
                if(v1 == 0){
                    a2 = 1;
                }
                if(a2 != 0){
                    a1 = lw(u32(a1) + 0xf0);
                    v1 = 0x7fff0000;
                    if(a1 == 0) goto L_3acc00;
                    v1 = 0x7ffffff8;
                    v1 = s64(v0) < s64(v1) ? 1u : 0u;
                    a2 = 0;
                    if(v1 == 0){
                        a2 = 1;
                    }
                    if(a2 == 0){
                        a0 = 0;
                    }else{
                        v1 = lbu(u32(a0) + 0x53);
                        v1 = v1 << 56;
                        v1 = v1 >> 63;
                        if(v1 == 0){
                            a0 = 0;
                            goto L_3acbf8;
                        }
                        v1 = sx32(u32(v0) << 3);
                        v0 = sx32(u32(v1) - u32(v0));
                        v0 = sx32(u32(v0) << 4);
                        v0 = sx32(u32(v0) + u32(a1));
                        a0 = lw(u32(v0) + 0x5d4);
                    }
                L_3acbf8:;
                    goto L_3acc08;
                }
            L_3acc00:;
                a0 = 0;
            L_3acc08:;
                if(a0 != 0){
                    v1 = lbu(u32(a0) + 0xb9);
                    v0 = 3;
                    if(v1 != v0) goto L_3acc28;
                    call.load128(u32(s0) + 0xd0, 2);
                    call.save128(u32(a0) + 0x170, 2);
                }
            L_3acc28:;
                at = 0x370000;
                v1 = lw(0x36d880);   // the battle system
                v0 = 0x40a00000;
                fu[1] = lwu(u32(s0) + 0x2c4);
                fu[0] = u32(v0);
                fu[2] = lwu(u32(v1) + 0x30);
                fu[1] = bozo::fadd(ctx, fu[1], fu[2]);
                bozo::fcompare(ctx, bozo::ps2f::le(fu[1], fu[0]));
                sw(u32(s0) + 0x2c4, fu[1]);
                if(bozo::fcond(ctx)) goto L_3acc58;
                sw(u32(s0) + 0x2c4, 0);
                sw(u32(s0) + 0x2c0, 0);
            }
        L_3acc58:;
            v0 = lw(u32(s0) + 0x2c0);
            at = 0x370000;
            if(v0 == 0){
                v0 = lw(0x36d880);   // the battle system
                v0 = lw(u32(v0) + 0x68);
                v1 = lbu(u32(v0) + 0x4d);
                v0 = v1 & 1;
                {const bool c=v0 != 0; v0 = v1 & 4; if(c){goto L_3accb0;}}
                a0 = s0;
                if(v0 == 0){
                    if(call.direct(0x3ab7b0,0x3acc8c))return;
                L_3acc8c:;
                }
                a0 = s0;
                if(call.direct(0x3946f0,0x3acc98))return;
            L_3acc98:;
                a0 = s0;
                if(call.direct(0x394550,0x3acca0))return;
            L_3acca0:;
                a0 = s0;
                if(call.direct(0x3951d0,0x3acca8))return;
            L_3acca8:;
                a0 = s0;
                if(call.direct(0x394df0,0x3accb0))return;
            }
        L_3accb0:;
            at = 0x370000;
            v0 = lw(0x36d880);   // the battle system
            fu[1] = 0;
            v1 = lw(u32(v0) + 0x68);
            fu[2] = lwu(u32(v1) + 0x5c);
            bozo::fcompare(ctx, bozo::ps2f::le(fu[2], fu[1]));
            s1 = 0;
            if(!(bozo::fcond(ctx))){
                fu[0] = lwu(u32(v0) + 0x30);
                fu[2] = bozo::fsub(ctx, fu[2], fu[0]);
                bozo::fcompare(ctx, bozo::ps2f::le(fu[2], fu[1]));
                if(!(!bozo::fcond(ctx))){
                    v0 = lbu(u32(v1) + 0x4e);
                    v0 = v0 & 0xef;
                    sb(u32(v1) + 0x4e, u32(v0));
                }
                at = 0x370000;
                v0 = lw(0x36d880);   // the battle system
                s1 = 1;
                v0 = lw(u32(v0) + 0x68);
                sw(u32(v0) + 0x5c, fu[2]);
            }
            at = 0x370000;
            v0 = lw(0x36d880);   // the battle system
            v1 = lw(u32(v0) + 0x68);
            v0 = lbu(u32(v1) + 0x4d);
            v0 = v0 & 0x1f;
            if(v0 == 0){
                v1 = lbu(u32(v1) + 0xf8);
                v0 = 2;
                v1 = v1 << 56;
                v1 = v1 >> 61;
                {const bool c=v1 == v0; v0 = 1;
                    if(!c){
                        if(v1 != v0) goto L_3acd50;
                    }
                }
                a0 = s0;
                if(call.direct(0x394190,0x3acd50))return;
            }
        L_3acd50:;
            v0 = lbu(u32(s0) + 0x42f);
            if(v0 == 0){
                if(s1 != 0) goto L_3acd70;
                v0 = lbu(u32(s0) + 0x43a);
                if(v0 == 0) goto L_3acd78;
            }
        L_3acd70:;
            v0 = 2;
            sw(u32(s0) + 0x34c, u32(v0));
        L_3acd78:;
            v0 = lw(u32(s0) + 0x34c);
            if(s64(v0) > 0){
                v0 = sx32(u32(v0) - 1);
                s2 = 0;
                sw(u32(s0) + 0x34c, u32(v0));
                s1 = 0;
                for(;;){
                L_3acd98:;
                    a0 = s6;
                    a1 = s2;
                    if(call.guest(0x35f040,0x3acda4))return;
                L_3acda4:;
                    at = 0x370000;
                    a0 = s6;
                    v1 = lw(0x36d880);   // the battle system
                    a1 = s2;
                    a2 = sx32(u32(v1) + u32(s1));
                    v1 = lw(u32(a2) + 0xac);
                    v0 = v1 | v0;
                    sw(u32(a2) + 0xac, u32(v0));
                    if(call.guest(0x35eff0,0x3acdc8))return;
                L_3acdc8:;
                    at = 0x370000;
                    s2 = sx32(u32(s2) + 1);
                    a0 = lw(0x36d880);   // the battle system
                    v1 = s64(s2) < 2ll ? 1u : 0u;
                    a1 = sx32(u32(a0) + u32(s1));
                    a0 = lw(u32(a1) + 0xb4);
                    s1 = sx32(u32(s1) + 4);
                    v0 = a0 | v0;
                    sw(u32(a1) + 0xb4, u32(v0));
                    if(v1 == 0)break;
                    if(call.checkpoint(32,0x3acd98)){call.left=true;return;}
                }
            }else{
                s2 = 0;
                s1 = 0;
                for(;;){
                L_3ace00:;
                    a0 = s6;
                    a1 = s2;
                    if(call.guest(0x35f040,0x3ace0c))return;
                L_3ace0c:;
                    at = 0x370000;
                    a0 = s6;
                    v1 = lw(0x36d880);   // the battle system
                    a1 = s2;
                    v1 = sx32(u32(v1) + u32(s1));
                    sw(u32(v1) + 0xac, u32(v0));
                    if(call.guest(0x35eff0,0x3ace28))return;
                L_3ace28:;
                    at = 0x370000;
                    s2 = sx32(u32(s2) + 1);
                    a0 = lw(0x36d880);   // the battle system
                    v1 = s64(s2) < 2ll ? 1u : 0u;
                    a0 = sx32(u32(a0) + u32(s1));
                    sw(u32(a0) + 0xb4, u32(v0));
                    s1 = sx32(u32(s1) + 4);
                    if(v1 == 0)break;
                    if(call.checkpoint(32,0x3ace00)){call.left=true;return;}
                }
            }
            s5 = 0;
            s3 = 0;
            for(;;){
            L_3ace50:;
                s2 = 0x510000;
                s4 = 0;
                s2 = 0x50fc70;
                s1 = 0;
                for(;;){
                L_3ace60:;
                    a0 = s6;
                    a1 = s5;
                    if(call.guest(0x35f040,0x3ace6c))return;
                L_3ace6c:;
                    v1 = lw(u32(s2));
                    v0 = v1 & v0;
                    at = 0x370000;
                    if(v0 != 0){
                        v0 = 0x41d00000;
                        v1 = lw(0x36d880);   // the battle system
                        fu[1] = u32(v0);
                        v0 = sx32(u32(s3) + u32(v1));
                        v0 = sx32(u32(v0) + u32(s1));
                        fu[0] = lwu(u32(v0) + 0xbc);
                        fu[2] = lwu(u32(v1) + 0x30);
                        fu[0] = bozo::ps2f::fromInt(fu[0]);
                        fu[1] = bozo::fmul(ctx, fu[1], fu[2]);
                        fu[0] = bozo::fadd(ctx, fu[0], fu[1]);
                        fu[0] = bozo::ps2f::toInt(fu[0]);
                        v1 = sx32(fu[0]);
                        sw(u32(v0) + 0xbc, u32(v1));
                    }else{
                        at = 0x370000;
                        v0 = lw(0x36d880);   // the battle system
                        v0 = sx32(u32(s3) + u32(v0));
                        v0 = sx32(u32(v0) + u32(s1));
                        sw(u32(v0) + 0xbc, 0);
                    }
                    s4 = sx32(u32(s4) + 1);
                    v0 = s64(s4) < 4ll ? 1u : 0u;
                    s2 = sx32(u32(s2) + 4);
                    s1 = sx32(u32(s1) + 4);
                    if(v0 == 0)break;
                    if(call.checkpoint(32,0x3ace60)){call.left=true;return;}
                }
                s5 = sx32(u32(s5) + 1);
                v0 = s64(s5) < 2ll ? 1u : 0u;
                s3 = sx32(u32(s3) + 0x10);
                if(v0 == 0)break;
                if(call.checkpoint(32,0x3ace50)){call.left=true;return;}
            }
            a0 = s6;
            a1 = 0;
            if(call.guest(0x35f040,0x3acf00))return;
        L_3acf00:;
            a0 = s6;
            sw(u32(s0) + 0x210, u32(v0));
            a1 = 1;
            if(call.guest(0x35f040,0x3acf10))return;
        L_3acf10:;
            sw(u32(s0) + 0x214, u32(v0));
            goto L_3ad6b8;
        L_3acf18:;
            a0 = s0;
            if(call.direct(0x399520,0x3acf20))return;
        L_3acf20:;
            goto L_3ad6b8;
        L_3acf28:;
            v1 = lw(u32(s0) + 0x18);
            v1 = sx32(u32(v1) + 1);
            sw(u32(s0) + 0x18, u32(v1));
            v1 = lw(u32(s0) + 0x18);
            v1 = s64(v1) < 4ll ? 1u : 0u;
            at = 0x370000;
            if(v1 != 0) goto L_3ad6b8;
            v0 = lw(0x36d880);   // the battle system
            v0 = lw(u32(v0) + 0x68);
            v0 = lw(u32(v0) + 0x14c);
            v0 = lw(u32(v0) + 0x188);
            v0 = lw(u32(v0) + 0x68);
            v0 = v0 & 4;
            if(v0 == 0){
                at = 0x360000;
                a1 = 0;
                a0 = lw(0x35ddb0);   // the sound player
                a2 = -1;
                if(call.guest(0x10e5d0,0x3acf78))return;
            }
        L_3acf78:;
            at = 0x360000;
            a0 = lw(0x35ddb0);   // the sound player
            a1 = 0;
            if(call.guest(0x10fc00,0x3acf88))return;
        L_3acf88:;
            at = 0x360000;
            a1 = 0;
            a0 = lw(0x35ddb0);   // the sound player
            fu[12] = 0;
            fu[13] = fu[12];
            if(call.guest(0x10e030,0x3acfa0))return;
        L_3acfa0:;
            sw(u32(s0) + 0x18, 0);
            v1 = lw(u32(s0) + 0x14);
            v1 = sx32(u32(v1) + 1);
            sw(u32(s0) + 0x14, u32(v1));
            goto L_3ad6b8;
        L_3acfb8:;
            at = 0x370000;
            v0 = lw(0x36d880);   // the battle system
            a0 = lw(u32(v0) + 0xe4);
            if(a0 != 0){
                t9 = lw(u32(a0) + 0x54);
                t9 = lw(u32(t9) + 8);
                a1 = 1;
                if(call.guest(u32(t9),0x3acfdc))return;
            L_3acfdc:;
            }
            at = 0x370000;
            v0 = lw(0x36d880);   // the battle system
            sw(u32(v0) + 0xe4, 0);
            at = 0x370000;
            v0 = lw(0x36d880);   // the battle system
            a0 = lw(u32(v0) + 0xdc);
            if(call.guest(0x100b30,0x3acffc))return;
        L_3acffc:;
            at = 0x370000;
            v1 = lw(0x36d880);   // the battle system
            sw(u32(v1) + 0xdc, 0);
            v1 = lw(u32(s0) + 0x14);
            v1 = sx32(u32(v1) + 1);
            sw(u32(s0) + 0x14, u32(v1));
        }else{
            at = 0x370000;
            v1 = lw(0x36d880);   // the battle system
            v1 = lw(u32(v1) + 0x68);
            v1 = lw(u32(v1) + 0xb4);
            v1 = lbu(u32(v1) + 0x84);
            at = 0x360000;
            if(v1 == 0) goto L_3ad6b8;
            a0 = lw(0x35ddb0);   // the sound player
            a1 = -1;
            if(call.guest(0x1118e0,0x3ad040))return;
        L_3ad040:;
            at = 0x360000;
            if(v0 != 0){
                a0 = lw(0x35ddb0);   // the sound player
                a1 = 1;
                if(call.guest(0x10e820,0x3ad054))return;
            L_3ad054:;
                at = 0x360000;
                a0 = lw(0x35ddb0);   // the sound player
                if(call.guest(0x10e290,0x3ad060))return;
            }
        L_3ad060:;
            at = 0x370000;
            a0 = lw(0x36d880);   // the battle system
            v0 = 0xe80000;
            v1 = 0xe873c9;
            s6 = -1;
            a1 = 0;
            at = 0x360000;
            a0 = lw(u32(a0) + 0xe0);
            v0 = lw(0x35eba0);
            s1 = a0 ^ v1;
            s3 = lw(u32(v0) + 8);
            at = 0x1600000;
            s4 = lw(u32(s1) + 8);
            at = 0x160fa40;
            v0 = lw(u32(s1) + 4);
            s5 = sx32(u32(v0) + u32(at));
            at = 0ll < s64(s4) ? 1u : 0u;
            s2 = 0;
            if(at != 0){
                for(;;){
                L_3ad0b0:;
                    at = 0xfffffffffe9f0000ull;
                    at = sx32(u32(s5) + u32(at));
                    a0 = 0;
                    v0 = lbu(u32(at) + 0x5c0);
                    v0 = sx32(u32(v0) << 24);
                    s6 = s6 ^ v0;
                    v1 = 0xffffffff80000000ull;
                    for(;;){
                    L_3ad0d0:;
                        v0 = s6 & v1;
                        if(v0 == 0){
                            s6 = sx32(u32(s6) << 1);
                        }else{
                            v0 = sx32(u32(s6) << 1);
                            s6 = v0 ^ s3;
                        }
                        a0 = sx32(u32(a0) + 1);
                        v0 = s64(a0) < 8ll ? 1u : 0u;
                        at = 0x10000;
                        if(v0 == 0)break;
                        if(call.checkpoint(32,0x3ad0d0)){call.left=true;return;}
                    }
                    a1 = sx32(u32(a1) + 1);
                    at = 0x12001;
                    at = s64(a1) < s64(at) ? 1u : 0u;
                    if(at == 0){
                        at = 0x360000;
                        a0 = lw(0x35ddb0);   // the sound player
                        a1 = -1;
                        if(call.guest(0x1118e0,0x3ad124))return;
                    L_3ad124:;
                        at = 0x360000;
                        if(v0 != 0){
                            a0 = lw(0x35ddb0);   // the sound player
                            a1 = 1;
                            if(call.guest(0x10e820,0x3ad138))return;
                        L_3ad138:;
                            at = 0x360000;
                            a0 = lw(0x35ddb0);   // the sound player
                            if(call.guest(0x10e290,0x3ad144))return;
                        L_3ad144:;
                        }
                        a1 = 0;
                    }
                    s2 = sx32(u32(s2) + 1);
                    v0 = s64(s2) < s64(s4) ? 1u : 0u;
                    s5 = sx32(u32(s5) + 1);
                    if(v0 == 0)break;
                    if(call.checkpoint(32,0x3ad0b0)){call.left=true;return;}
                }
            }
            v0 = lw(u32(s1) + 0x18);
            v1 = ~(s6 | 0);
            at = 0x370000;
            if(v1 != v0){
                v0 = lw(0x36d880);   // the battle system
                s1 = lw(u32(v0) + 0x8c);
                t1 = lw(u32(s1) + 4);
                a2 = sx32(u32(s1) + 0x24);
                v0 = sx32(u32(s1) + 0xd6);
                s2 = sx32(u32(v0) - u32(a2));
                at = 0ll < s64(s2) ? 1u : 0u;
                a1 = 0;
                if(at != 0){
                    at = s64(s2) < 9ll ? 1u : 0u;
                    a0 = sx32(u32(s2) - 8);
                    if(at == 0){
                        v1 = 0x30000;
                        v0 = 0x260000;
                        v1 = 0x343fd;
                        v0 = 0x269ec3;
                        for(;;){
                        L_3ad1b0:;
                            t2 = lbu(u32(a2));
                            t1 = bozo::mult(ctx->hi, ctx->lo, u32(t1), u32(v1));
                            t0 = lbu(u32(a2) + 1);
                            a1 = sx32(u32(a1) + 8);
                            a3 = s64(a1) < s64(a0) ? 1u : 0u;
                            t1 = sx32(u32(t1) + u32(v0));
                            t2 = sx32(u32(t2) << 8);
                            t1 = sx32(u32(t1) >> 1);
                            t1 = sx32(u32(t2) + u32(t1));
                            t3 = sx32(u32(t0) << 8);
                            t2 = bozo::mult(ctx->hi, ctx->lo, u32(t1), u32(v1));
                            a2 = sx32(u32(a2) + 2);
                            t0 = lbu(u32(a2) + 1);
                            t2 = sx32(u32(t2) + u32(v0));
                            t1 = lbu(u32(a2));
                            t2 = sx32(u32(t2) >> 1);
                            t2 = sx32(u32(t3) + u32(t2));
                            t2 = bozo::mult(ctx->hi, ctx->lo, u32(t2), u32(v1));
                            t4 = sx32(u32(t0) << 8);
                            a2 = sx32(u32(a2) + 2);
                            t3 = sx32(u32(t1) << 8);
                            t2 = sx32(u32(t2) + u32(v0));
                            t1 = lbu(u32(a2));
                            t0 = lbu(u32(a2) + 1);
                            t2 = sx32(u32(t2) >> 1);
                            t2 = sx32(u32(t3) + u32(t2));
                            t2 = bozo::mult(ctx->hi, ctx->lo, u32(t2), u32(v1));
                            t5 = sx32(u32(t1) << 8);
                            a2 = sx32(u32(a2) + 2);
                            t2 = sx32(u32(t2) + u32(v0));
                            t3 = sx32(u32(t0) << 8);
                            t2 = sx32(u32(t2) >> 1);
                            t2 = sx32(u32(t4) + u32(t2));
                            t1 = lbu(u32(a2));
                            t0 = lbu(u32(a2) + 1);
                            t4 = bozo::mult(ctx->hi, ctx->lo, u32(t2), u32(v1));
                            t2 = sx32(u32(t1) << 8);
                            t1 = sx32(u32(t0) << 8);
                            a2 = sx32(u32(a2) + 2);
                            t0 = sx32(u32(t4) + u32(v0));
                            t0 = sx32(u32(t0) >> 1);
                            t0 = sx32(u32(t5) + u32(t0));
                            t0 = bozo::mult(ctx->hi, ctx->lo, u32(t0), u32(v1));
                            t0 = sx32(u32(t0) + u32(v0));
                            t0 = sx32(u32(t0) >> 1);
                            t0 = sx32(u32(t3) + u32(t0));
                            t0 = bozo::mult(ctx->hi, ctx->lo, u32(t0), u32(v1));
                            t0 = sx32(u32(t0) + u32(v0));
                            t0 = sx32(u32(t0) >> 1);
                            t0 = sx32(u32(t2) + u32(t0));
                            t0 = bozo::mult(ctx->hi, ctx->lo, u32(t0), u32(v1));
                            t0 = sx32(u32(t0) + u32(v0));
                            t0 = sx32(u32(t0) >> 1);
                            t1 = sx32(u32(t1) + u32(t0));
                            if(a3 == 0)break;
                            if(call.checkpoint(32,0x3ad1b0)){call.left=true;return;}
                        }
                    }
                    at = s64(a1) < s64(s2) ? 1u : 0u;
                    v1 = 0x30000;
                    if(at == 0) goto L_3ad2d0;
                    v0 = 0x260000;
                    a3 = 0x343fd;
                    a0 = 0x269ec3;
                    for(;;){
                    L_3ad2a8:;
                        t0 = lbu(u32(a2));
                        v1 = bozo::mult(ctx->hi, ctx->lo, u32(t1), u32(a3));
                        a1 = sx32(u32(a1) + 1);
                        v0 = s64(a1) < s64(s2) ? 1u : 0u;
                        v1 = sx32(u32(v1) + u32(a0));
                        t0 = sx32(u32(t0) << 8);
                        v1 = sx32(u32(v1) >> 1);
                        t1 = sx32(u32(t0) + u32(v1));
                        a2 = sx32(u32(a2) + 1);
                        if(v0 == 0)break;
                        if(call.checkpoint(32,0x3ad2a8)){call.left=true;return;}
                    }
                }
            L_3ad2d0:;
                v0 = lw(u32(s1) + 0x18);
                if(t1 != v0) goto L_3ad478;
                a0 = lw(u32(s1) + 0x74);
                v0 = 0x6d7e0000;
                a1 = 0x6d7e3cf5;
                v0 = 0xfffffffffffd0000ull;
                v1 = 0xfffffffffffdffffull;
                v0 = 0x20000;
                a0 = a0 ^ a1;
                v1 = a0 & v1;
                v0 = v1 | v0;
                v0 = v0 ^ a1;
                sw(u32(s1) + 0x74, u32(v0));
                if(call.guest(0x10c740,0x3ad30c))return;   // operator new (record)
            L_3ad30c:;
                v0 = sx32(u32(v0) - 0x3b1);
                at = 0ll < s64(s2) ? 1u : 0u;
                sw(u32(s1) + 4, u32(v0));
                a2 = sx32(u32(s1) + 0x24);
                v0 = lw(u32(s1) + 4);
                v0 = v0 & 0x6e;
                sb(u32(s1) + 0x24, u32(v0));
                t1 = lw(u32(s1) + 4);
                a1 = 0;
                if(at != 0){
                    at = s64(s2) < 9ll ? 1u : 0u;
                    a0 = sx32(u32(s2) - 8);
                    if(at == 0){
                        v1 = 0x30000;
                        v0 = 0x260000;
                        v1 = 0x343fd;
                        v0 = 0x269ec3;
                        for(;;){
                        L_3ad350:;
                            t2 = lbu(u32(a2));
                            t1 = bozo::mult(ctx->hi, ctx->lo, u32(t1), u32(v1));
                            t0 = lbu(u32(a2) + 1);
                            a1 = sx32(u32(a1) + 8);
                            a3 = s64(a1) < s64(a0) ? 1u : 0u;
                            t1 = sx32(u32(t1) + u32(v0));
                            t2 = sx32(u32(t2) << 8);
                            t1 = sx32(u32(t1) >> 1);
                            t1 = sx32(u32(t2) + u32(t1));
                            t3 = sx32(u32(t0) << 8);
                            t2 = bozo::mult(ctx->hi, ctx->lo, u32(t1), u32(v1));
                            a2 = sx32(u32(a2) + 2);
                            t0 = lbu(u32(a2) + 1);
                            t2 = sx32(u32(t2) + u32(v0));
                            t1 = lbu(u32(a2));
                            t2 = sx32(u32(t2) >> 1);
                            t2 = sx32(u32(t3) + u32(t2));
                            t2 = bozo::mult(ctx->hi, ctx->lo, u32(t2), u32(v1));
                            t4 = sx32(u32(t0) << 8);
                            a2 = sx32(u32(a2) + 2);
                            t3 = sx32(u32(t1) << 8);
                            t2 = sx32(u32(t2) + u32(v0));
                            t1 = lbu(u32(a2));
                            t0 = lbu(u32(a2) + 1);
                            t2 = sx32(u32(t2) >> 1);
                            t2 = sx32(u32(t3) + u32(t2));
                            t2 = bozo::mult(ctx->hi, ctx->lo, u32(t2), u32(v1));
                            t5 = sx32(u32(t1) << 8);
                            a2 = sx32(u32(a2) + 2);
                            t2 = sx32(u32(t2) + u32(v0));
                            t3 = sx32(u32(t0) << 8);
                            t2 = sx32(u32(t2) >> 1);
                            t2 = sx32(u32(t4) + u32(t2));
                            t1 = lbu(u32(a2));
                            t0 = lbu(u32(a2) + 1);
                            t4 = bozo::mult(ctx->hi, ctx->lo, u32(t2), u32(v1));
                            t2 = sx32(u32(t1) << 8);
                            t1 = sx32(u32(t0) << 8);
                            a2 = sx32(u32(a2) + 2);
                            t0 = sx32(u32(t4) + u32(v0));
                            t0 = sx32(u32(t0) >> 1);
                            t0 = sx32(u32(t5) + u32(t0));
                            t0 = bozo::mult(ctx->hi, ctx->lo, u32(t0), u32(v1));
                            t0 = sx32(u32(t0) + u32(v0));
                            t0 = sx32(u32(t0) >> 1);
                            t0 = sx32(u32(t3) + u32(t0));
                            t0 = bozo::mult(ctx->hi, ctx->lo, u32(t0), u32(v1));
                            t0 = sx32(u32(t0) + u32(v0));
                            t0 = sx32(u32(t0) >> 1);
                            t0 = sx32(u32(t2) + u32(t0));
                            t0 = bozo::mult(ctx->hi, ctx->lo, u32(t0), u32(v1));
                            t0 = sx32(u32(t0) + u32(v0));
                            t0 = sx32(u32(t0) >> 1);
                            t1 = sx32(u32(t1) + u32(t0));
                            if(a3 == 0)break;
                            if(call.checkpoint(32,0x3ad350)){call.left=true;return;}
                        }
                    }
                    at = s64(a1) < s64(s2) ? 1u : 0u;
                    v1 = 0x30000;
                    if(at == 0) goto L_3ad470;
                    v0 = 0x260000;
                    a3 = 0x343fd;
                    a0 = 0x269ec3;
                    for(;;){
                    L_3ad448:;
                        t0 = lbu(u32(a2));
                        v1 = bozo::mult(ctx->hi, ctx->lo, u32(t1), u32(a3));
                        a1 = sx32(u32(a1) + 1);
                        v0 = s64(a1) < s64(s2) ? 1u : 0u;
                        v1 = sx32(u32(v1) + u32(a0));
                        t0 = sx32(u32(t0) << 8);
                        v1 = sx32(u32(v1) >> 1);
                        t1 = sx32(u32(t0) + u32(v1));
                        a2 = sx32(u32(a2) + 1);
                        if(v0 == 0)break;
                        if(call.checkpoint(32,0x3ad448)){call.left=true;return;}
                    }
                }
            L_3ad470:;
                sw(u32(s1) + 0x18, u32(t1));
            }
        L_3ad478:;
            at = 0x360000;
            a0 = lw(0x35ddb0);   // the sound player
            a1 = -1;
            if(call.guest(0x1118e0,0x3ad488))return;
        L_3ad488:;
            at = 0x360000;
            if(v0 != 0){
                a0 = lw(0x35ddb0);   // the sound player
                a1 = 1;
                if(call.guest(0x10e820,0x3ad49c))return;
            L_3ad49c:;
                at = 0x360000;
                a0 = lw(0x35ddb0);   // the sound player
                if(call.guest(0x10e290,0x3ad4a8))return;
            }
        L_3ad4a8:;
            at = 0x370000;
            a2 = lw(0x36d880);   // the battle system
            v0 = 0x15c0000;
            t0 = 0x15c97b1;
            a0 = 3;
            v0 = 0x3c6e0000;
            s6 = -1;
            a1 = 0x3c6ef35f;
            s2 = 0;
            at = 0x360000;
            t1 = lw(u32(a2) + 0x88);
            a3 = lwu(0x35da00);   // the random seed
            s1 = t1 ^ t0;
            a2 = a3 << 6;
            at = 0x360000;
            a2 = a2 + a3;
            v1 = lw(0x35eba0);
            a2 = a2 << 6;
            a2 = a2 + a3;
            a2 = a2 << 2;
            a2 = a2 + a3;
            a2 = a2 << 2;
            a3 = a2 + a3;
            at = 0x360000;
            a2 = a3 << 2;
            a3 = a3 + a2;
            a2 = a3 << 2;
            a2 = a3 + a2;
            a1 = a2 + a1;
            a1 = a1 << 32;
            a1 = static_cast<uint64_t>(s64(a1) >> 32);
            bozo::divu(ctx->hi, ctx->lo, u32(a1), u32(a0));
            sw(0x35da00, u32(a1));   // the random seed
            at = 0x1600000;
            s4 = lw(u32(s1) + 8);
            at = 0x160fa40;
            a0 = lw(u32(s1) + 4);
            s5 = sx32(u32(a0) + u32(at));
            a0 = ctx->hi;
            at = 0ll < s64(s4) ? 1u : 0u;
            s7 = sx32(u32(a0) << 2);
            v1 = sx32(u32(v1) + u32(s7));
            s3 = lw(u32(v1));
            v0 = 0;
            if(at != 0){
                for(;;){
                L_3ad560:;
                    if (!call.native(0x3ad560)) { at = 0xfffffffffe9f0000ull; }
                    at = sx32(u32(s5) + u32(at));
                    a1 = 0;
                    v1 = lbu(u32(at) + 0x5c0);
                    v1 = sx32(u32(v1) << 24);
                    s6 = s6 ^ v1;
                    a0 = 0xffffffff80000000ull;
                    for(;;){
                    L_3ad580:;
                        v1 = s6 & a0;
                        if(v1 == 0){
                            s6 = sx32(u32(s6) << 1);
                        }else{
                            v1 = sx32(u32(s6) << 1);
                            s6 = v1 ^ s3;
                        }
                        a1 = sx32(u32(a1) + 1);
                        v1 = s64(a1) < 8ll ? 1u : 0u;
                        at = 0x10000;
                        if(v1 == 0)break;
                        if(call.checkpoint(32,0x3ad580)){call.left=true;return;}
                    }
                    v0 = sx32(u32(v0) + 1);
                    at = 0x12001;
                    at = s64(v0) < s64(at) ? 1u : 0u;
                    if(at == 0){
                        at = 0x360000;
                        a0 = lw(0x35ddb0);   // the sound player
                        a1 = -1;
                        if(call.guest(0x1118e0,0x3ad5d4))return;
                    L_3ad5d4:;
                        at = 0x360000;
                        if(v0 != 0){
                            a0 = lw(0x35ddb0);   // the sound player
                            a1 = 1;
                            if(call.guest(0x10e820,0x3ad5e8))return;
                        L_3ad5e8:;
                            at = 0x360000;
                            a0 = lw(0x35ddb0);   // the sound player
                            if(call.guest(0x10e290,0x3ad5f4))return;
                        L_3ad5f4:;
                        }
                        v0 = 0;
                    }
                    s2 = sx32(u32(s2) + 1);
                    v1 = s64(s2) < s64(s4) ? 1u : 0u;
                    s5 = sx32(u32(s5) + 1);
                    if(v1 == 0)break;
                    if(call.checkpoint(32,0x3ad560)){call.left=true;return;}
                }
            }
            v0 = sx32(u32(s7) + u32(s1));
            v0 = lw(u32(v0) + 0x10);
            v1 = ~(s6 | 0);
            at = 0x370000;
            if(v1 != v0){
                v0 = -3;
                a0 = lw(0x36d880);   // the battle system
                v1 = 2;
                a1 = lw(u32(a0) + 0x8c);
                a0 = lbu(u32(a1) + 8);
                v0 = a0 & v0;
                v0 = v0 | v1;
                if (!call.native(0x3ad640)) { sb(u32(a1) + 8, u32(v0)); }
            }
            at = 0x360000;
            a0 = lw(0x35ddb0);   // the sound player
            a1 = -1;
            if(call.guest(0x1118e0,0x3ad658))return;
        L_3ad658:;
            at = 0x360000;
            if(v0 != 0){
                a0 = lw(0x35ddb0);   // the sound player
                a1 = 1;
                if(call.guest(0x10e820,0x3ad66c))return;
            L_3ad66c:;
                at = 0x360000;
                a0 = lw(0x35ddb0);   // the sound player
                if(call.guest(0x10e290,0x3ad678))return;
            }
        L_3ad678:;
            a0 = s0;
            if(call.guest(0x2bedb0,0x3ad680))return;
        L_3ad680:;
            t9 = lw(u32(s0));
            t9 = lw(u32(t9) + 0x10);
            a0 = s0;
            if(call.guest(u32(t9),0x3ad690))return;
        L_3ad690:;
            at = 0x370000;
            a0 = 8;
            v1 = lw(0x36d880);   // the battle system
            v1 = lw(u32(v1) + 0x68);
            at = 0x370000;
            sw(u32(v1) + 0x150, 0);
            v1 = lw(0x36d880);   // the battle system
            v1 = lw(u32(v1) + 0x68);
            sb(u32(v1) + 0x4c, u32(a0));
            goto L_3ad7f8;
        }
    L_3ad6b8:;
        v1 = lw(u32(s0) + 0x14);
        v1 = s64(v1) < 2ll ? 1u : 0u;
        if(v1 != 0) goto L_3ad7f8;
        v1 = lw(u32(s0) + 0x334);
        at = 0x370000;
        if(v1 == 0) goto L_3ad7f8;
        v1 = lw(0x36d880);   // the battle system
        v1 = lw(u32(v1) + 0x68);
        v1 = lbu(u32(v1) + 0x4d);
        v1 = v1 & 0xd;
        if(v1 != 0) goto L_3ad7f8;
        v0 = 0x4b7f0000;
        v1 = 0x3f800000;
        v0 = 0x4b7fffff;
        sw(u32(sp) + 0xb0, 0);
        sw(u32(sp) + 0xb8, u32(v0));
        a0 = sx32(u32(sp) + 0xe0);
        v0 = 0x4f000000;
        sw(u32(sp) + 0xb4, 0);
        sw(u32(sp) + 0xbc, u32(v1));
        fu[0] = u32(v0);
        sw(u32(sp) + 0x90, u32(v1));
        sw(u32(sp) + 0x94, u32(v1));
        call.load128(u32(sp) + 0xb0, 3);
        sw(u32(sp) + 0x98, 0);
        sw(u32(sp) + 0x9c, 0);
        call.load128(u32(sp) + 0x90, 2);
        call.save128(u32(sp) + 0xd0, 3);
        call.save128(u32(sp) + 0xc0, 3);
        call.save128(u32(a0), 2);
        call.save128(u32(sp) + 0xa0, 2);
        fu[1] = lwu(u32(s0) + 0x338);
        bozo::fcompare(ctx, bozo::ps2f::le(fu[0], fu[1]));
        if(!(bozo::fcond(ctx))){
            fu[1] = bozo::ps2f::toInt(fu[1]);
            v1 = sx32(fu[1]);
            v0 = 0x800000;
        }else{
            fu[1] = bozo::fsub(ctx, fu[1], fu[0]);
            v0 = 0xffffffff80000000ull;
            fu[1] = bozo::ps2f::toInt(fu[1]);
            v1 = sx32(fu[1]);
            v1 = v1 | v0;
            v0 = 0x800000;
        }
        v1 = sx32(u32(v1) << 24);
        v0 = 0x808080;
        v0 = v1 | v0;
        sw(u32(sp) + 0xf0, u32(v0));
        a0 = lw(u32(s0) + 0x334);
        a1 = sx32(u32(sp) + 0xd0);
        if(call.direct(0x4ddb90,0x3ad794))return;
    L_3ad794:;
        at = 0x370000;
        v1 = 0x40350000;
        a0 = lw(0x36d880);   // the battle system
        v1 = 0x40351eb8;
        fu[2] = u32(v1);
        fu[1] = lwu(u32(s0) + 0x338);
        fu[0] = 0;
        fu[3] = lwu(u32(a0) + 0x30);
        fu[2] = bozo::fmul(ctx, fu[2], fu[3]);
        fu[1] = bozo::fsub(ctx, fu[1], fu[2]);
        bozo::fcompare(ctx, bozo::ps2f::lt(fu[1], fu[0]));
        sw(u32(s0) + 0x338, fu[1]);
        if(!bozo::fcond(ctx)) goto L_3ad7f8;
        sw(u32(s0) + 0x338, fu[0]);
        a0 = lw(u32(s0) + 0x334);
        if(a0 == 0) goto L_3ad7f8;
        if(call.guest(0x2bedb0,0x3ad7e0))return;
    L_3ad7e0:;
        a0 = lw(u32(s0) + 0x334);
        t9 = lw(u32(a0));
        t9 = lw(u32(t9) + 0x10);
        if(call.guest(u32(t9),0x3ad7f4))return;
    L_3ad7f4:;
        sw(u32(s0) + 0x334, 0);
    }
L_3ad7f8:;
    ra = ld(u32(sp) + 0x80);
    call.load128(u32(sp) + 0x70, 23);
    call.load128(u32(sp) + 0x60, 22);
    call.load128(u32(sp) + 0x50, 21);
    call.load128(u32(sp) + 0x40, 20);
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x120);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3ae2f0[]={
    {0x3ae378,0},
    {0x3ae460,0},
    {0x3ae5a0,0},
};
}
// mod028::fn_3ae2f0 (mod028 3ae2f0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3ae2f0,"mod028::fn_3ae2f0",0x27bdff90u,kSites_3ae2f0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3ae2f0:break;
    case 0x3ae378:goto L_3ae378;
    case 0x3ae460:goto L_3ae460;
    case 0x3ae5a0:goto L_3ae5a0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x70);
    at = 0x370000;
    call.save128(u32(sp) + 0x60, 22);
    call.save128(u32(sp) + 0x50, 21);
    call.save128(u32(sp) + 0x40, 20);
    call.save128(u32(sp) + 0x30, 19);
    s4 = sx32(u32(a1) + 4);
    call.save128(u32(sp) + 0x20, 18);
    a2 = sx32(u32(s4) + 8);
    call.save128(u32(sp) + 0x10, 17);
    a2 = sx32(u32(a2) + 4);
    call.save128(u32(sp), 16);
    v1 = lhu(u32(a1) + 0xc);
    sh(u32(a0) + 0x470, u32(v1));
    v1 = lhu(u32(a1) + 0xe);
    sh(u32(a0) + 0x472, u32(v1));
    v1 = lhu(u32(a2));
    sh(u32(a0) + 0x474, u32(v1));
    v1 = lhu(u32(a2) + 2);
    sh(u32(a0) + 0x476, u32(v1));
    t1 = lw(u32(a1));
    a1 = lw(0x36d880);   // the battle system
    t0 = lw(u32(a1) + 0x68);
    v1 = lw(u32(t0) + 0x14c);
    v1 = lw(u32(v1) + 0x188);
    v1 = lbu(u32(v1) + 0x70);
    v1 = v1 & 0x1f;
    a2 = sx32(u32(v1) + 1);
    at = t1 < a2 ? 1 : 0;
    {const bool c=at != 0; at = 0 < t1 ? 1 : 0; if(c){goto L_3ae850;}}
    a3 = 0;
    if(at != 0){
        for(;;){
        L_3ae378:;
            v1 = lbu(u32(s4));
            if(v1 == a2) goto L_3ae398;
            a3 = sx32(u32(a3) + 1);
            v1 = a3 < t1 ? 1 : 0;
            s4 = sx32(u32(s4) + 0x74);
            if(v1 == 0)break;
            if(call.checkpoint(32,0x3ae378)){call.left=true;return;}
        }
    }
L_3ae398:;
    if(a3 != t1){
        v1 = lbu(u32(s4) + 3);
        if(v1 != 0){
            a3 = lhu(u32(s4) + 4);
            at = 0x370000;
            a2 = lhu(u32(a1) + 0x56);
            v1 = -129;
            a3 = sx32(u32(a3) - 0x23);
            a2 = a2 ^ 0xffff;
            a3 = a3 << 48;
            a2 = a2 & 0x7fff;
            a3 = static_cast<uint64_t>(s64(a3) >> 48);
            a2 = a3 ^ a2;
            a1 = 0x80;
            sh(u32(t0) + 0x1a8, u32(a2));
            a2 = lw(0x36d880);   // the battle system
            a3 = lw(u32(a2) + 0x68);
            a2 = lbu(u32(a3) + 0x19a);
            v1 = a2 & v1;
            v1 = v1 | a1;
            sb(u32(a3) + 0x19a, u32(v1));
        }
        v1 = lbu(u32(s4) + 6);
        at = 0x370000;
        s3 = sx32(u32(s4) + 0x10);
        s2 = sx32(u32(s4) + 0x18);
        s1 = sx32(u32(s4) + 0x40);
        s0 = sx32(u32(s4) + 0x5c);
        t9 = sx32(u32(s4) + 0x38);
        t8 = sx32(u32(s4) + 0x64);
        t7 = sx32(u32(s4) + 0x6c);
        t6 = 0;
        t5 = 0;
        sb(u32(a0) + 0x4dc, u32(v1));
        t3 = a0;
        a1 = lbu(u32(a0) + 0x4dc);
        t2 = a0;
        v1 = lw(0x36d880);   // the battle system
        t1 = a0;
        sb(u32(v1) + 0x5d, u32(a1));
        a3 = 0x3fb50000;
        a2 = 0x3c8e0000;
        a3 = 0x3fb56abe;
        a2 = 0x3c8efa35;
        fu[2] = u32(a3);
        a1 = 1;
        fu[1] = u32(a2);
        v1 = 0x3f800000;
        for(;;){
        L_3ae460:;
            a2 = lbu(u32(s3));
            a2 = sx32(u32(a2) - 1);
            at = s64(a2) < 4ll ? 1u : 0u;
            if(s64(a2) >= 0){
                if(at != 0) goto L_3ae480;
            }
            a2 = 0;
            goto L_3ae490;
        L_3ae480:;
            a2 = sx32(u32(a2) << 1);
            a2 = sx32(u32(a0) + u32(a2));
            a2 = lhu(u32(a2) + 0x470);
        L_3ae490:;
            a3 = a2 & 0xffff;
            if(a3 != 0){
                sh(u32(t3) + 0x480, u32(a2));
                t0 = lbu(u32(s0));
                a2 = a2 << 48;
                t0 = t0 & 1;
                a2 = static_cast<uint64_t>(s64(a2) >> 48);
                if(t0 != 0){
                    sb(u32(a0) + 0x4e7, u32(t6));
                }
                t0 = lbu(u32(s0));
                t0 = t0 & 2;
                {const bool c=t0 == 0; t0 = sx32(u32(a0) + u32(t6));
                    if(!c){
                        sb(u32(t0) + 0x494, u32(a1));
                    }
                }
                t0 = lbu(u32(s0));
                t0 = t0 & 4;
                {const bool c=t0 == 0; t0 = sx32(u32(a0) + u32(t6));
                    if(!c){
                        sb(u32(t0) + 0x49c, u32(a1));
                    }
                }
                t0 = lh(u32(s2));
                fu[0] = u32(t0);
                fu[0] = bozo::ps2f::fromInt(fu[0]);
                sw(u32(t2) + 0x380, fu[0]);
                sw(u32(t2) + 0x384, 0);
                t0 = lh(u32(s2) + 2);
                fu[0] = u32(t0);
                fu[0] = bozo::ps2f::fromInt(fu[0]);
                sw(u32(t2) + 0x388, fu[0]);
                sw(u32(t2) + 0x38c, u32(v1));
                t0 = lbu(u32(s1));
                t4 = sx32(u32(t0) >> 1);
                if(s64(t0) >= 0){
                    fu[0] = u32(t0);
                    fu[0] = bozo::ps2f::fromInt(fu[0]);
                }else{
                    t0 = t0 & 1;
                    t4 = t4 | t0;
                    fu[0] = u32(t4);
                    fu[0] = bozo::ps2f::fromInt(fu[0]);
                    fu[0] = bozo::fadd(ctx, fu[0], fu[0]);
                }
                fu[0] = bozo::fmul(ctx, fu[0], fu[2]);
                fu[0] = bozo::fmul(ctx, fu[1], fu[0]);
                sw(u32(t1) + 0x440, fu[0]);
                t4 = lbu(u32(t8));
                t0 = sx32(u32(a0) + u32(t6));
                if(t4 != 0){
                    sb(u32(t0) + 0x4a4, u32(t4));
                }
                t4 = lbu(u32(t7));
                t0 = sx32(u32(a0) + u32(t6));
                if(t4 != 0){
                    sb(u32(t0) + 0x4ac, u32(t4));
                }
                s6 = lbu(u32(t9));
                s5 = sx32(u32(a0) + u32(t6));
                t3 = sx32(u32(t3) + 2);
                t2 = sx32(u32(t2) + 0x10);
                t1 = sx32(u32(t1) + 4);
                t6 = sx32(u32(t6) + 1);
                t4 = 0;
                t0 = a0;
                sb(u32(s5) + 0x4b4, u32(s6));
            L_3ae5a0:;
                s5 = lh(u32(t0) + 0x478);
                if(s5 != a3){
                    t4 = sx32(u32(t4) + 1);
                    s5 = s64(t4) < 4ll ? 1u : 0u;
                    t0 = sx32(u32(t0) + 2);
                    if(s5 != 0){if(call.checkpoint(32,0x3ae5a0)){call.left=true;return;} goto L_3ae5a0;}
                }
                a3 = s64(t4) < 4ll ? 1u : 0u;
                if(a3 != 0) goto L_3ae5e8;
                a3 = lb(u32(a0) + 0x4e4);
                a3 = sx32(u32(a3) << 1);
                a3 = sx32(u32(a0) + u32(a3));
                sh(u32(a3) + 0x478, u32(a2));
                a2 = lb(u32(a0) + 0x4e4);
                a2 = sx32(u32(a2) + 1);
                sb(u32(a0) + 0x4e4, u32(a2));
            }
        L_3ae5e8:;
            t5 = sx32(u32(t5) + 1);
            a2 = s64(t5) < 8ll ? 1u : 0u;
            s3 = sx32(u32(s3) + 1);
            s1 = sx32(u32(s1) + 1);
            s0 = sx32(u32(s0) + 1);
            s2 = sx32(u32(s2) + 4);
            t9 = sx32(u32(t9) + 1);
            t8 = sx32(u32(t8) + 1);
            t7 = sx32(u32(t7) + 1);
            if(a2 == 0)break;
            if(call.checkpoint(32,0x3ae460)){call.left=true;return;}
        }
        sw(u32(a0) + 0x1f4, u32(t6));
        a2 = 0x3f800000;
        a3 = lh(u32(s4) + 0x4c);
        a1 = sx32(u32(s4) + 0x4c);
        fu[0] = u32(a3);
        fu[0] = bozo::ps2f::fromInt(fu[0]);
        sw(u32(a0) + 0x400, fu[0]);
        sw(u32(a0) + 0x404, 0);
        a3 = lh(u32(s4) + 0x4e);
        fu[0] = u32(a3);
        fu[0] = bozo::ps2f::fromInt(fu[0]);
        sw(u32(a0) + 0x408, fu[0]);
        sw(u32(a0) + 0x40c, u32(a2));
        a2 = lbu(u32(s4) + 0x48);
        v1 = sx32(u32(s4) + 0x48);
        if(s64(a2) >= 0){
            fu[0] = u32(a2);
            fu[2] = bozo::ps2f::fromInt(fu[0]);
        }else{
            a3 = sx32(u32(a2) >> 1);
            a2 = a2 & 1;
            a3 = a3 | a2;
            fu[0] = u32(a3);
            fu[2] = bozo::ps2f::fromInt(fu[0]);
            fu[2] = bozo::fadd(ctx, fu[2], fu[2]);
        }
        a3 = 0x3fb50000;
        a2 = 0x3c8e0000;
        t0 = 0x3fb56abe;
        fu[1] = u32(t0);
        a3 = 0x3c8efa35;
        fu[0] = u32(a3);
        a2 = 0x3f800000;
        fu[2] = bozo::fmul(ctx, fu[2], fu[1]);
        fu[0] = bozo::fmul(ctx, fu[0], fu[2]);
        sw(u32(a0) + 0x460, fu[0]);
        a3 = lh(u32(a1) + 4);
        fu[0] = u32(a3);
        fu[0] = bozo::ps2f::fromInt(fu[0]);
        sw(u32(a0) + 0x410, fu[0]);
        sw(u32(a0) + 0x414, 0);
        a3 = lh(u32(a1) + 6);
        fu[0] = u32(a3);
        fu[0] = bozo::ps2f::fromInt(fu[0]);
        sw(u32(a0) + 0x418, fu[0]);
        sw(u32(a0) + 0x41c, u32(a2));
        a2 = lbu(u32(v1) + 1);
        a3 = sx32(u32(a2) >> 1);
        if(s64(a2) >= 0){
            fu[0] = u32(a2);
            fu[2] = bozo::ps2f::fromInt(fu[0]);
        }else{
            a2 = a2 & 1;
            a3 = a3 | a2;
            fu[0] = u32(a3);
            fu[2] = bozo::ps2f::fromInt(fu[0]);
            fu[2] = bozo::fadd(ctx, fu[2], fu[2]);
        }
        a3 = 0x3fb50000;
        a2 = 0x3c8e0000;
        a3 = 0x3fb56abe;
        a2 = 0x3c8efa35;
        fu[1] = u32(a3);
        v1 = sx32(u32(v1) + 2);
        fu[0] = u32(a2);
        fu[2] = bozo::fmul(ctx, fu[2], fu[1]);
        a2 = 0x3f800000;
        fu[0] = bozo::fmul(ctx, fu[0], fu[2]);
        sw(u32(a0) + 0x464, fu[0]);
        a3 = lh(u32(a1) + 8);
        fu[0] = u32(a3);
        fu[0] = bozo::ps2f::fromInt(fu[0]);
        sw(u32(a0) + 0x420, fu[0]);
        sw(u32(a0) + 0x424, 0);
        a3 = lh(u32(a1) + 0xa);
        fu[0] = u32(a3);
        fu[0] = bozo::ps2f::fromInt(fu[0]);
        sw(u32(a0) + 0x428, fu[0]);
        sw(u32(a0) + 0x42c, u32(a2));
        a2 = lbu(u32(v1));
        a3 = sx32(u32(a2) >> 1);
        if(s64(a2) >= 0){
            fu[0] = u32(a2);
            fu[2] = bozo::ps2f::fromInt(fu[0]);
        }else{
            a2 = a2 & 1;
            a3 = a3 | a2;
            fu[0] = u32(a3);
            fu[2] = bozo::ps2f::fromInt(fu[0]);
            fu[2] = bozo::fadd(ctx, fu[2], fu[2]);
        }
        a3 = 0x3fb50000;
        a2 = 0x3c8e0000;
        t0 = 0x3fb56abe;
        fu[1] = u32(t0);
        a3 = 0x3c8efa35;
        fu[0] = u32(a3);
        a2 = 0x3f800000;
        fu[2] = bozo::fmul(ctx, fu[2], fu[1]);
        fu[0] = bozo::fmul(ctx, fu[0], fu[2]);
        sw(u32(a0) + 0x468, fu[0]);
        a3 = lh(u32(a1) + 0xc);
        fu[0] = u32(a3);
        fu[0] = bozo::ps2f::fromInt(fu[0]);
        sw(u32(a0) + 0x430, fu[0]);
        sw(u32(a0) + 0x434, 0);
        a1 = lh(u32(a1) + 0xe);
        fu[0] = u32(a1);
        fu[0] = bozo::ps2f::fromInt(fu[0]);
        sw(u32(a0) + 0x438, fu[0]);
        sw(u32(a0) + 0x43c, u32(a2));
        v1 = lbu(u32(v1) + 1);
        if(s64(v1) >= 0){
            fu[0] = u32(v1);
            fu[2] = bozo::ps2f::fromInt(fu[0]);
        }else{
            a1 = sx32(u32(v1) >> 1);
            v1 = v1 & 1;
            a1 = a1 | v1;
            fu[0] = u32(a1);
            fu[2] = bozo::ps2f::fromInt(fu[0]);
            fu[2] = bozo::fadd(ctx, fu[2], fu[2]);
        }
        a1 = 0x3fb50000;
        v1 = 0x3c8e0000;
        a1 = 0x3fb56abe;
        v1 = 0x3c8efa35;
        fu[1] = u32(a1);
        fu[0] = u32(v1);
        fu[2] = bozo::fmul(ctx, fu[2], fu[1]);
        fu[0] = bozo::fmul(ctx, fu[0], fu[2]);
        sw(u32(a0) + 0x46c, fu[0]);
    }
L_3ae850:;
    call.load128(u32(sp) + 0x60, 22);
    call.load128(u32(sp) + 0x50, 21);
    call.load128(u32(sp) + 0x40, 20);
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x70);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3b65b0[]={
    {0x3b6608,0x1118e0},
    {0x3b6644,0x10e5d0},
    {0x3b6688,0x35f730},
    {0x3b66c8,0},
    {0x3b6718,0},
    {0x3b6848,0},
    {0x3b6898,0},
    {0x3b6988,0},
    {0x3b69f0,0x35f730},
    {0x3b6a14,0x5056d0,true},
    {0x3b6aa0,0x35f730},
    {0x3b6ab4,0x35f6b0},
    {0x3b6ad0,0x35f700},
    {0x3b6ae0,0x11e520},
    {0x3b6af8,0x100b30},
    {0x3b6b08,0x35f760},
};
}
// mod028::fn_3b65b0 (mod028 3b65b0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3b65b0,"mod028::fn_3b65b0",0x27bdffb0u,kSites_3b65b0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3b65b0:break;
    case 0x3b6608:goto L_3b6608;
    case 0x3b6644:goto L_3b6644;
    case 0x3b6688:goto L_3b6688;
    case 0x3b66c8:goto L_3b66c8;
    case 0x3b6718:goto L_3b6718;
    case 0x3b6848:goto L_3b6848;
    case 0x3b6898:goto L_3b6898;
    case 0x3b6988:goto L_3b6988;
    case 0x3b69f0:goto L_3b69f0;
    case 0x3b6a14:goto L_3b6a14;
    case 0x3b6aa0:goto L_3b6aa0;
    case 0x3b6ab4:goto L_3b6ab4;
    case 0x3b6ad0:goto L_3b6ad0;
    case 0x3b6ae0:goto L_3b6ae0;
    case 0x3b6af8:goto L_3b6af8;
    case 0x3b6b08:goto L_3b6b08;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x50);
    sd(u32(sp) + 0x40, ra);
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    v1 = lb(u32(a0) + 0x4e1);
    at = v1 < 6 ? 1 : 0;
    s0 = a0;
    if(at != 0){
        a0 = 0x510000;
        v1 = sx32(u32(v1) << 2);
        a0 = 0x510170;
        v1 = sx32(u32(v1) + u32(a0));
        v1 = lw(u32(v1));
        { const uint32_t target = u32(v1); switch (target) { case 0x3b6b18: goto L_3b6b18; case 0x3b65f8: goto L_3b65f8; case 0x3b6630: goto L_3b6630; case 0x3b6660: goto L_3b6660; case 0x3b69d8: goto L_3b69d8; case 0x3b6a30: goto L_3b6a30; default: break; } bozo_call_indirect(rdram, ctx, rt, target); return; }
    L_3b65f8:;
        at = 0x360000;
        a0 = lw(0x35ddb0);   // the sound player
        a1 = -1;
        if(call.guest(0x1118e0,0x3b6608))return;
    L_3b6608:;
        if(v0 != 0){
            v1 = lb(u32(s0) + 0x4e1);
            v1 = sx32(u32(v1) + 1);
            sb(u32(s0) + 0x4e1, u32(v1));
            goto L_3b6b18;
        }
        v0 = lb(u32(s0) + 0x4e1);
        v0 = sx32(u32(v0) + 2);
        sb(u32(s0) + 0x4e1, u32(v0));
        goto L_3b6660;
    L_3b6630:;
        at = 0x360000;
        a0 = lw(0x35ddb0);   // the sound player
        a1 = 0;
        a2 = -1;
        if(call.guest(0x10e5d0,0x3b6644))return;
    L_3b6644:;
        if(v0 == 0) goto L_3b6b18;
        v1 = lb(u32(s0) + 0x4e1);
        v1 = sx32(u32(v1) + 1);
        sb(u32(s0) + 0x4e1, u32(v1));
        goto L_3b6b18;
    L_3b6660:;
        at = 0x370000;
        v0 = lw(0x36d880);   // the battle system
        a1 = 0x10;
        v1 = lw(u32(v0) + 0x68);
        v0 = lw(u32(v1) + 0x14c);
        a0 = lw(u32(v1) + 0x154);
        v0 = lw(u32(v0) + 0x188);
        v0 = lbu(u32(v0) + 0x72);
        s1 = v0 & 0x1f;
        if(call.guest(0x35f730,0x3b6688))return;
    L_3b6688:;
        v1 = sx32(u32(v0) + 0x7f);
        v0 = -128;
        t4 = v1 & v0;
        if(t4 != 0){
            v0 = sx32(u32(s1) - 1);
            if(s1 == 0) goto L_3b69c8;
            t3 = 0;
            v1 = sx32(u32(v0) << 4);
            v0 = 0x510000;
            v0 = 0x50f0f0;
            a1 = sx32(u32(v0) + u32(v1));
            a0 = a1;
            v0 = 0x20000;
            v0 = 0x2ea7b;
            for(;;){
            L_3b66c8:;
                a3 = lw(u32(a0));
                a2 = lhu(u32(a0) + 2);
                v1 = lw(u32(a1) + 4);
                t1 = a3 << 47;
                t1 = t1 >> 47;
                a2 = a2 << 52;
                a3 = sx32(u32(t1) << 2);
                t2 = sx32(u32(t4) + u32(t1));
                t0 = sx32(u32(t4) + u32(a3));
                t1 = a2 >> 53;
                if(t3 == 0){
                    a2 = lbu(u32(a0) + 3);
                    at = 0ll < s64(t1) ? 1u : 0u;
                    a3 = 0;
                    a2 = a2 << 56;
                    t0 = a2 >> 60;
                    if(at == 0) goto L_3b69b0;
                    at = s64(t1) < 9ll ? 1u : 0u;
                    a2 = sx32(u32(t1) - 8);
                    if(at == 0){
                        for(;;){
                        L_3b6718:;
                            a3 = sx32(u32(a3) + 8);
                            v1 = bozo::mult(ctx->hi, ctx->lo, u32(v1), u32(v0));
                            t6 = lbu(u32(t2));
                            t5 = s64(a3) < s64(a2) ? 1u : 0u;
                            v1 = sx32(u32(v1) + 0x7fff);
                            t7 = sx32(u32(v1) + 0x2576);
                            v1 = sx32(u32(t7) >> (u32(t0) & 31));
                            v1 = v1 & 0xff;
                            v1 = t6 ^ v1;
                            t6 = bozo::mult(ctx->hi, ctx->lo, u32(t7), u32(v0));
                            sb(u32(t2), u32(v1));
                            v1 = lbu(u32(t2) + 1);
                            t6 = sx32(u32(t6) + 0x7fff);
                            t7 = sx32(u32(t6) + 0x2576);
                            t6 = sx32(u32(t7) >> (u32(t0) & 31));
                            t6 = t6 & 0xff;
                            v1 = v1 ^ t6;
                            sb(u32(t2) + 1, u32(v1));
                            t6 = bozo::mult(ctx->hi, ctx->lo, u32(t7), u32(v0));
                            t2 = sx32(u32(t2) + 2);
                            v1 = lbu(u32(t2));
                            t6 = sx32(u32(t6) + 0x7fff);
                            t7 = sx32(u32(t6) + 0x2576);
                            t6 = sx32(u32(t7) >> (u32(t0) & 31));
                            t6 = t6 & 0xff;
                            v1 = v1 ^ t6;
                            t6 = bozo::mult(ctx->hi, ctx->lo, u32(t7), u32(v0));
                            sb(u32(t2), u32(v1));
                            v1 = lbu(u32(t2) + 1);
                            t6 = sx32(u32(t6) + 0x7fff);
                            t7 = sx32(u32(t6) + 0x2576);
                            t6 = sx32(u32(t7) >> (u32(t0) & 31));
                            t6 = t6 & 0xff;
                            v1 = v1 ^ t6;
                            sb(u32(t2) + 1, u32(v1));
                            t6 = bozo::mult(ctx->hi, ctx->lo, u32(t7), u32(v0));
                            t2 = sx32(u32(t2) + 2);
                            v1 = lbu(u32(t2));
                            t6 = sx32(u32(t6) + 0x7fff);
                            t7 = sx32(u32(t6) + 0x2576);
                            t6 = sx32(u32(t7) >> (u32(t0) & 31));
                            t6 = t6 & 0xff;
                            v1 = v1 ^ t6;
                            t6 = bozo::mult(ctx->hi, ctx->lo, u32(t7), u32(v0));
                            sb(u32(t2), u32(v1));
                            v1 = lbu(u32(t2) + 1);
                            t6 = sx32(u32(t6) + 0x7fff);
                            t7 = sx32(u32(t6) + 0x2576);
                            t6 = sx32(u32(t7) >> (u32(t0) & 31));
                            t6 = t6 & 0xff;
                            v1 = v1 ^ t6;
                            sb(u32(t2) + 1, u32(v1));
                            t6 = bozo::mult(ctx->hi, ctx->lo, u32(t7), u32(v0));
                            t2 = sx32(u32(t2) + 2);
                            v1 = lbu(u32(t2));
                            t6 = sx32(u32(t6) + 0x7fff);
                            t7 = sx32(u32(t6) + 0x2576);
                            t6 = sx32(u32(t7) >> (u32(t0) & 31));
                            t6 = t6 & 0xff;
                            v1 = v1 ^ t6;
                            sb(u32(t2), u32(v1));
                            v1 = bozo::mult(ctx->hi, ctx->lo, u32(t7), u32(v0));
                            t6 = lbu(u32(t2) + 1);
                            v1 = sx32(u32(v1) + 0x7fff);
                            v1 = sx32(u32(v1) + 0x2576);
                            t7 = sx32(u32(v1) >> (u32(t0) & 31));
                            t7 = t7 & 0xff;
                            t6 = t6 ^ t7;
                            sb(u32(t2) + 1, u32(t6));
                            t2 = sx32(u32(t2) + 2);
                            if(t5 == 0)break;
                            if(call.checkpoint(32,0x3b6718)){call.left=true;return;}
                        }
                    }
                    at = s64(a3) < s64(t1) ? 1u : 0u;
                    if(at == 0) goto L_3b69b0;
                    for(;;){
                    L_3b6848:;
                        a3 = sx32(u32(a3) + 1);
                        v1 = bozo::mult(ctx->hi, ctx->lo, u32(v1), u32(v0));
                        t5 = lbu(u32(t2));
                        a2 = s64(a3) < s64(t1) ? 1u : 0u;
                        v1 = sx32(u32(v1) + 0x7fff);
                        v1 = sx32(u32(v1) + 0x2576);
                        t6 = sx32(u32(v1) >> (u32(t0) & 31));
                        t6 = t6 & 0xff;
                        t5 = t5 ^ t6;
                        sb(u32(t2), u32(t5));
                        t2 = sx32(u32(t2) + 1);
                        if(a2 == 0)break;
                        if(call.checkpoint(32,0x3b6848)){call.left=true;return;}
                    }
                }else{
                    at = 0ll < s64(t1) ? 1u : 0u;
                    a3 = 0;
                    if(at == 0) goto L_3b69b0;
                    at = s64(t1) < 9ll ? 1u : 0u;
                    a2 = sx32(u32(t1) - 8);
                    if(at == 0){
                        for(;;){
                        L_3b6898:;
                            t5 = lw(u32(t0));
                            v1 = bozo::mult(ctx->hi, ctx->lo, u32(v1), u32(v0));
                            a3 = sx32(u32(a3) + 8);
                            t2 = s64(a3) < s64(a2) ? 1u : 0u;
                            v1 = sx32(u32(v1) + 0x7fff);
                            t6 = sx32(u32(v1) + 0x2576);
                            v1 = t5 ^ t6;
                            sw(u32(t0), u32(v1));
                            v1 = bozo::mult(ctx->hi, ctx->lo, u32(t6), u32(v0));
                            t5 = lw(u32(t0) + 4);
                            v1 = sx32(u32(v1) + 0x7fff);
                            t6 = sx32(u32(v1) + 0x2576);
                            v1 = bozo::mult(ctx->hi, ctx->lo, u32(t6), u32(v0));
                            t5 = t5 ^ t6;
                            sw(u32(t0) + 4, u32(t5));
                            t0 = sx32(u32(t0) + 8);
                            t5 = lw(u32(t0));
                            v1 = sx32(u32(v1) + 0x7fff);
                            t6 = sx32(u32(v1) + 0x2576);
                            v1 = bozo::mult(ctx->hi, ctx->lo, u32(t6), u32(v0));
                            t5 = t5 ^ t6;
                            v1 = sx32(u32(v1) + 0x7fff);
                            sw(u32(t0), u32(t5));
                            t6 = sx32(u32(v1) + 0x2576);
                            t5 = lw(u32(t0) + 4);
                            v1 = bozo::mult(ctx->hi, ctx->lo, u32(t6), u32(v0));
                            v1 = sx32(u32(v1) + 0x7fff);
                            t7 = sx32(u32(v1) + 0x2576);
                            v1 = t5 ^ t6;
                            sw(u32(t0) + 4, u32(v1));
                            t0 = sx32(u32(t0) + 8);
                            t5 = lw(u32(t0));
                            v1 = bozo::mult(ctx->hi, ctx->lo, u32(t7), u32(v0));
                            v1 = sx32(u32(v1) + 0x7fff);
                            t6 = sx32(u32(v1) + 0x2576);
                            t5 = t5 ^ t7;
                            sw(u32(t0), u32(t5));
                            v1 = bozo::mult(ctx->hi, ctx->lo, u32(t6), u32(v0));
                            t5 = lw(u32(t0) + 4);
                            v1 = sx32(u32(v1) + 0x7fff);
                            t7 = sx32(u32(v1) + 0x2576);
                            v1 = bozo::mult(ctx->hi, ctx->lo, u32(t7), u32(v0));
                            t5 = t5 ^ t6;
                            sw(u32(t0) + 4, u32(t5));
                            t0 = sx32(u32(t0) + 8);
                            t5 = lw(u32(t0));
                            v1 = sx32(u32(v1) + 0x7fff);
                            v1 = sx32(u32(v1) + 0x2576);
                            t5 = t5 ^ t7;
                            sw(u32(t0), u32(t5));
                            t5 = lw(u32(t0) + 4);
                            t5 = t5 ^ v1;
                            sw(u32(t0) + 4, u32(t5));
                            t0 = sx32(u32(t0) + 8);
                            if(t2 == 0)break;
                            if(call.checkpoint(32,0x3b6898)){call.left=true;return;}
                        }
                    }
                    at = s64(a3) < s64(t1) ? 1u : 0u;
                    if(at == 0) goto L_3b69b0;
                    for(;;){
                    L_3b6988:;
                        t2 = lw(u32(t0));
                        v1 = bozo::mult(ctx->hi, ctx->lo, u32(v1), u32(v0));
                        a3 = sx32(u32(a3) + 1);
                        a2 = s64(a3) < s64(t1) ? 1u : 0u;
                        v1 = sx32(u32(v1) + 0x7fff);
                        v1 = sx32(u32(v1) + 0x2576);
                        t2 = t2 ^ v1;
                        sw(u32(t0), u32(t2));
                        t0 = sx32(u32(t0) + 4);
                        if(a2 == 0)break;
                        if(call.checkpoint(32,0x3b6988)){call.left=true;return;}
                    }
                }
            L_3b69b0:;
                t3 = sx32(u32(t3) + 1);
                v1 = s64(t3) < 2ll ? 1u : 0u;
                a1 = sx32(u32(a1) + 8);
                a0 = sx32(u32(a0) + 8);
                if(v1 == 0)break;
                if(call.checkpoint(32,0x3b66c8)){call.left=true;return;}
            }
        }
    L_3b69c8:;
        v0 = lb(u32(s0) + 0x4e1);
        v0 = sx32(u32(v0) + 1);
        sb(u32(s0) + 0x4e1, u32(v0));
    L_3b69d8:;
        at = 0x370000;
        v0 = lw(0x36d880);   // the battle system
        v0 = lw(u32(v0) + 0x68);
        a0 = lw(u32(v0) + 0x154);
        a1 = 0x10;
        if(call.guest(0x35f730,0x3b69f0))return;
    L_3b69f0:;
        at = 0x370000;
        v1 = sx32(u32(v0) + 0x7f);
        a0 = lw(0x36d880);   // the battle system
        v0 = -128;
        a1 = lw(u32(s0) + 0x228);
        t0 = v1 & v0;
        a2 = 1;
        a3 = 0;
        if(call.direct(0x5056d0,0x3b6a14))return;
    L_3b6a14:;
        if(v0 == 0) goto L_3b6b18;
        v1 = lb(u32(s0) + 0x4e1);
        v1 = sx32(u32(v1) + 1);
        sb(u32(s0) + 0x4e1, u32(v1));
        goto L_3b6b18;
    L_3b6a30:;
        at = 0x360000;
        a0 = lw(0x35ddb0);   // the sound player
        a1 = lbu(u32(a0) + 0x370);
        v1 = 1;
        if(a1 == 0){
            v1 = lw(u32(a0) + 0x38);
            {const bool c=s64(v1) < 0; v1 = 0; if(c){goto L_3b6a60;}}
            v1 = lw(u32(a0) + 0x3bc);
        }
    L_3b6a60:;
        if(s64(v1) <= 0) goto L_3b6b18;
        v1 = 0;
        if(a1 != 0){
            v1 = 0;
        }else{
            v1 = lbu(u32(a0) + 0x452);
            v1 = v1 & 0xff;
        }
        at = 0x370000;
        if(v1 != 0) goto L_3b6b18;
        a1 = 0x10;
        v0 = lw(0x36d880);   // the battle system
        v0 = lw(u32(v0) + 0x68);
        s1 = lw(u32(v0) + 0x154);
        a0 = s1;
        if(call.guest(0x35f730,0x3b6aa0))return;
    L_3b6aa0:;
        s2 = v0;
        a0 = s1;
        if(s2 != 0){
            a1 = 0x10;
            if(call.guest(0x35f6b0,0x3b6ab4))return;
        L_3b6ab4:;
            at = 0x370000;
            if(v0 == 0) goto L_3b6af0;
            a0 = s1;
            v0 = lw(0x36d880);   // the battle system
            s3 = lw(u32(v0) + 0x68);
            a1 = 0x10;
            if(call.guest(0x35f700,0x3b6ad0))return;
        L_3b6ad0:;
            at = 0x360000;
            a0 = lw(0x35dd88);   // the disc state
            a1 = v0;
            if(call.guest(0x11e520,0x3b6ae0))return;
        L_3b6ae0:;
            v1 = sx32(u32(v0) + 0x80);
            v0 = lw(u32(s3) + 0x58);
            v0 = sx32(u32(v0) + u32(v1));
            sw(u32(s3) + 0x58, u32(v0));
        }
    L_3b6af0:;
        a0 = s2;
        if(call.guest(0x100b30,0x3b6af8))return;
    L_3b6af8:;
        a0 = s1;
        a1 = 0x10;
        a2 = 0;
        if(call.guest(0x35f760,0x3b6b08))return;
    L_3b6b08:;
        v1 = lb(u32(s0) + 0x4e1);
        v1 = sx32(u32(v1) + 1);
        sb(u32(s0) + 0x4e1, u32(v1));
    }
L_3b6b18:;
    ra = ld(u32(sp) + 0x40);
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x50);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3b6b40[]={
    {0x3b6b80,0},
    {0x3b6bac,0x35f700},
    {0x3b6c5c,0x35f730},
    {0x3b6c6c,0x35f660},
    {0x3b6cac,0x35f700},
    {0x3b6cbc,0x11e520},
    {0x3b6d04,0x35f730},
    {0x3b6d18,0x35f6b0},
    {0x3b6d34,0x35f700},
    {0x3b6d44,0x11e520},
    {0x3b6d60,0x100b30},
    {0x3b6d70,0x35f760},
    {0x3b6d94,0x35f730},
    {0x3b6da8,0x35f6b0},
    {0x3b6dc4,0x35f700},
    {0x3b6dd4,0x11e520},
    {0x3b6df0,0x100b30},
    {0x3b6e00,0x35f760},
    {0x3b6e0c,0x35f730},
    {0x3b6e28,0},
};
}
// mod028::fn_3b6b40 (mod028 3b6b40): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3b6b40,"mod028::fn_3b6b40",0x27bdffa0u,kSites_3b6b40)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3b6b40:break;
    case 0x3b6b80:goto L_3b6b80;
    case 0x3b6bac:goto L_3b6bac;
    case 0x3b6c5c:goto L_3b6c5c;
    case 0x3b6c6c:goto L_3b6c6c;
    case 0x3b6cac:goto L_3b6cac;
    case 0x3b6cbc:goto L_3b6cbc;
    case 0x3b6d04:goto L_3b6d04;
    case 0x3b6d18:goto L_3b6d18;
    case 0x3b6d34:goto L_3b6d34;
    case 0x3b6d44:goto L_3b6d44;
    case 0x3b6d60:goto L_3b6d60;
    case 0x3b6d70:goto L_3b6d70;
    case 0x3b6d94:goto L_3b6d94;
    case 0x3b6da8:goto L_3b6da8;
    case 0x3b6dc4:goto L_3b6dc4;
    case 0x3b6dd4:goto L_3b6dd4;
    case 0x3b6df0:goto L_3b6df0;
    case 0x3b6e00:goto L_3b6e00;
    case 0x3b6e0c:goto L_3b6e0c;
    case 0x3b6e28:goto L_3b6e28;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x60);
    at = 0x370000;
    sd(u32(sp) + 0x50, ra);
    call.save128(u32(sp) + 0x40, 20);
    call.save128(u32(sp) + 0x30, 19);
    s4 = a0;
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    s2 = 0;
    call.save128(u32(sp), 16);
    v0 = lw(0x36d880);   // the battle system
    s0 = s4;
    v0 = lw(u32(v0) + 0x68);
    s1 = lw(u32(v0) + 0x14c);
    s3 = lw(u32(v0) + 0x154);
    for(;;){
    L_3b6b80:;
        v0 = s64(s2) < 3ll ? 1u : 0u;
        at = s64(s2) < 7ll ? 1u : 0u;
        if(v0 == 0){
            v1 = 2;
            if(at == 0) goto L_3b6ba0;
            v0 = sx32(u32(s4) + u32(s2));
            sb(u32(v0) + 0x24, u32(v1));
            goto L_3b6cd8;
        }
    L_3b6ba0:;
        a0 = s3;
        a1 = s2;
        if(call.guest(0x35f700,0x3b6bac))return;
    L_3b6bac:;
        if(s64(v0) > 0){
            v0 = 0x10;
            if(s2 == v0) goto L_3b6bc8;
            if(s2 != 0) goto L_3b6c30;
        }
    L_3b6bc8:;
        v1 = sx32(u32(s4) + u32(s2));
        v0 = 7;
        sb(u32(v1) + 0x24, u32(v0));
        v0 = lbu(u32(v1) + 0x4f7);
        if(v0 == 0) goto L_3b6cd8;
        v0 = v0 & 0xff;
        a0 = 3;
        v1 = sx32(u32(s4) + u32(v0));
        v0 = 15;
        sb(u32(v1) + 0x4e9, u32(a0));
        if(s2 == v0){
            at = 0x370000;
            v0 = 0;
            a0 = lw(0x36d880);   // the battle system
            v1 = 0;
            v0 = -5;
            a1 = lw(u32(a0) + 0x68);
            a0 = lbu(u32(a1) + 0x19d);
            v0 = a0 & v0;
            v0 = v0 | v1;
            sb(u32(a1) + 0x19d, u32(v0));
        }
        v0 = lb(u32(s4) + 0x4e5);
        v0 = sx32(u32(v0) + 1);
        sb(u32(s4) + 0x4e5, u32(v0));
        goto L_3b6cd8;
    L_3b6c30:;
        v0 = s64(s2) < 7ll ? 1u : 0u;
        at = s64(s2) < 11ll ? 1u : 0u;
        if(v0 == 0){
            if(at == 0) goto L_3b6c50;
            v0 = lw(u32(s0) + 0x33c);
            v0 = sx32(u32(v0) + 1);
            sw(u32(s0) + 0x33c, u32(v0));
        }
    L_3b6c50:;
        a0 = s3;
        a1 = s2;
        if(call.guest(0x35f730,0x3b6c5c))return;
    L_3b6c5c:;
        a0 = s3;
        if(v0 != 0){
            a1 = s2;
            if(call.guest(0x35f660,0x3b6c6c))return;
        L_3b6c6c:;
            if(v0 == 0) goto L_3b6ca0;
            v0 = lw(u32(s0) + 0x2d0);
            v1 = 2;
            if(v0 != 0){
                v0 = sx32(u32(s4) + u32(s2));
                sb(u32(v0) + 0x24, u32(v1));
                goto L_3b6cd8;
            }
            v1 = 4;
            v0 = sx32(u32(s4) + u32(s2));
            sb(u32(v0) + 0x24, u32(v1));
            goto L_3b6cd8;
        }
    L_3b6ca0:;
        a0 = s3;
        a1 = s2;
        if(call.guest(0x35f700,0x3b6cac))return;
    L_3b6cac:;
        at = 0x360000;
        a0 = lw(0x35dd88);   // the disc state
        a1 = v0;
        if(call.guest(0x11e520,0x3b6cbc))return;
    L_3b6cbc:;
        v1 = lw(u32(s4) + 0x1e0);
        v0 = sx32(u32(v1) + u32(v0));
        sw(u32(s4) + 0x1e0, u32(v0));
        v0 = lw(u32(s4) + 0x1e4);
        v0 = sx32(u32(v0) + 1);
        sw(u32(s4) + 0x1e4, u32(v0));
    L_3b6cd8:;
        s2 = sx32(u32(s2) + 1);
        v0 = s64(s2) < 17ll ? 1u : 0u;
        s0 = sx32(u32(s0) + 4);
        if(v0 == 0)break;
        if(call.checkpoint(32,0x3b6b80)){call.left=true;return;}
    }
    v0 = lw(u32(s1) + 0x188);
    v0 = lw(u32(v0) + 0x68);
    v0 = v0 & 2;
    a0 = s3;
    if(v0 != 0){
        a1 = 0x10;
        if(call.guest(0x35f730,0x3b6d04))return;
    L_3b6d04:;
        s0 = v0;
        a0 = s3;
        if(s0 != 0){
            a1 = 0x10;
            if(call.guest(0x35f6b0,0x3b6d18))return;
        L_3b6d18:;
            at = 0x370000;
            if(v0 == 0) goto L_3b6d58;
            a0 = s3;
            v0 = lw(0x36d880);   // the battle system
            s1 = lw(u32(v0) + 0x68);
            a1 = 0x10;
            if(call.guest(0x35f700,0x3b6d34))return;
        L_3b6d34:;
            at = 0x360000;
            a0 = lw(0x35dd88);   // the disc state
            a1 = v0;
            if(call.guest(0x11e520,0x3b6d44))return;
        L_3b6d44:;
            v1 = sx32(u32(v0) + 0x80);
            v0 = lw(u32(s1) + 0x58);
            v0 = sx32(u32(v0) + u32(v1));
            sw(u32(s1) + 0x58, u32(v0));
        }
    L_3b6d58:;
        a0 = s0;
        if(call.guest(0x100b30,0x3b6d60))return;
    L_3b6d60:;
        a0 = s3;
        a1 = 0x10;
        a2 = 0;
        if(call.guest(0x35f760,0x3b6d70))return;
    L_3b6d70:;
        v0 = 6;
        sb(u32(s4) + 0x4e1, u32(v0));
    }else{
        v0 = lbu(u32(s4) + 0x4f2);
        a0 = s3;
        if(v0 == 0) goto L_3b6e00;
        a1 = 0x10;
        if(call.guest(0x35f730,0x3b6d94))return;
    L_3b6d94:;
        s0 = v0;
        a0 = s3;
        if(s0 != 0){
            a1 = 0x10;
            if(call.guest(0x35f6b0,0x3b6da8))return;
        L_3b6da8:;
            at = 0x370000;
            if(v0 == 0) goto L_3b6de8;
            a0 = s3;
            v0 = lw(0x36d880);   // the battle system
            s1 = lw(u32(v0) + 0x68);
            a1 = 0x10;
            if(call.guest(0x35f700,0x3b6dc4))return;
        L_3b6dc4:;
            at = 0x360000;
            a0 = lw(0x35dd88);   // the disc state
            a1 = v0;
            if(call.guest(0x11e520,0x3b6dd4))return;
        L_3b6dd4:;
            v1 = sx32(u32(v0) + 0x80);
            v0 = lw(u32(s1) + 0x58);
            v0 = sx32(u32(v0) + u32(v1));
            sw(u32(s1) + 0x58, u32(v0));
        }
    L_3b6de8:;
        a0 = s0;
        if(call.guest(0x100b30,0x3b6df0))return;
    L_3b6df0:;
        a0 = s3;
        a1 = 0x10;
        a2 = 0;
        if(call.guest(0x35f760,0x3b6e00))return;
    }
L_3b6e00:;
    a0 = s3;
    a1 = 0x10;
    if(call.guest(0x35f730,0x3b6e0c))return;
L_3b6e0c:;
    v1 = 1;
    if(v0 != 0){
        sb(u32(s4) + 0x4e1, u32(v1));
    }
    a3 = 0;
    a2 = 0;
    a1 = s4;
    a0 = 2;
    for(;;){
    L_3b6e28:;
        v1 = lw(u32(a1) + 0x358);
        if(s64(v1) > 0){
            if(a3 != 0) goto L_3b6e50;
            sw(u32(s4) + 0x1e8, u32(a2));
            a3 = 1;
        }else{
            v1 = sx32(u32(s4) + u32(a2));
            sb(u32(v1) + 0x490, u32(a0));
        }
    L_3b6e50:;
        a2 = sx32(u32(a2) + 1);
        v1 = s64(a2) < 4ll ? 1u : 0u;
        a1 = sx32(u32(a1) + 4);
        if(v1 == 0)break;
        if(call.checkpoint(32,0x3b6e28)){call.left=true;return;}
    }
    ra = ld(u32(sp) + 0x50);
    call.load128(u32(sp) + 0x40, 20);
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x60);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3ba7a0[]={
    {0x3ba834,0x100b30},
    {0x3ba880,0x3baa90,true},
    {0x3ba8c0,0x3d7fb0,true},
    {0x3ba8dc,0},
    {0x3ba8ec,0x3b7c40,true},
    {0x3ba968,0x3ae0a0,true},
    {0x3ba9fc,0x3b8150},
    {0x3baa10,0x4f30c0,true},
    {0x3baa18,0x4f2c90,true},
    {0x3baa40,0},
};
}
// mod028::fn_3ba7a0 (mod028 3ba7a0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3ba7a0,"mod028::fn_3ba7a0",0x27bdffa0u,kSites_3ba7a0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3ba7a0:break;
    case 0x3ba834:goto L_3ba834;
    case 0x3ba880:goto L_3ba880;
    case 0x3ba8c0:goto L_3ba8c0;
    case 0x3ba8dc:goto L_3ba8dc;
    case 0x3ba8ec:goto L_3ba8ec;
    case 0x3ba968:goto L_3ba968;
    case 0x3ba9fc:goto L_3ba9fc;
    case 0x3baa10:goto L_3baa10;
    case 0x3baa18:goto L_3baa18;
    case 0x3baa40:goto L_3baa40;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x60);
    sd(u32(sp) + 0x50, ra);
    call.save128(u32(sp) + 0x40, 20);
    call.save128(u32(sp) + 0x30, 19);
    s4 = a0;
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    s3 = lw(u32(a0) + 0x1e8);
    v1 = sx32(u32(s3) + u32(a0));
    s2 = sx32(u32(s3) + 1);
    a1 = lb(u32(v1) + 0x490);
    s0 = sx32(u32(v1) + 0x490);
    if(a1 == 0){
        v1 = sx32(u32(s3) << 2);
        v1 = sx32(u32(v1) + u32(s4));
        a0 = lw(u32(v1) + 0x368);
        v1 = lw(u32(v1) + 0x358);
        v1 = s64(a0) < s64(v1) ? 1u : 0u;
        a0 = sx32(u32(s2) << 2);
        if(v1 == 0){
            v1 = -1;
            a0 = sx32(u32(a0) + u32(s4));
            a0 = lw(u32(a0) + 0x68);
            if(a0 != v1) goto L_3ba818;
            v0 = sx32(u32(a1) + 1);
            sb(u32(s0), u32(v0));
            goto L_3ba820;
        }
    L_3ba818:;
        goto L_3baa68;
    }
L_3ba820:;
    v0 = lw(u32(s4) + 0x1f0);
    v0 = sx32(u32(v0) << 2);
    v0 = sx32(u32(v0) + u32(s4));
    a0 = lw(u32(v0) + 0x230);
    if(call.guest(0x100b30,0x3ba834))return;
L_3ba834:;
    v1 = lw(u32(s4) + 0x1f0);
    at = 0x370000;
    v0 = sx32(u32(s3) << 2);
    a0 = s4;
    a2 = s3;
    v1 = sx32(u32(v1) << 2);
    v1 = sx32(u32(v1) + u32(s4));
    sw(u32(v1) + 0x230, 0);
    v1 = lw(0x36d880);   // the battle system
    v1 = lw(u32(v1) + 0x68);
    v0 = sx32(u32(v0) + u32(v1));
    s1 = lw(u32(v0) + 0x12c);
    v0 = lw(u32(s1) + 0x1c);
    v1 = lh(u32(s1));
    v0 = v0 & 0x7fff;
    v1 = v1 ^ 0x3f97;
    v0 = v0 ^ 0x3b9a;
    a1 = v1 ^ v0;
    if(call.direct(0x3baa90,0x3ba880))return;
L_3ba880:;
    sw(u32(v0) + 0x818, u32(s1));
    v1 = s2 & 0xf;
    a3 = lhu(u32(v0) + 0x352);
    a0 = sx32(u32(v1) << 7);
    v1 = -1921;
    s1 = v0;
    at = 0x370000;
    a1 = s1;
    v1 = a3 & v1;
    v1 = v1 | a0;
    sh(u32(v0) + 0x352, u32(v1));
    v0 = lw(0x36d880);   // the battle system
    v0 = lw(u32(v0) + 0x68);
    a0 = lw(u32(v0) + 0xe8);
    a2 = s3;
    if(call.direct(0x3d7fb0,0x3ba8c0))return;
L_3ba8c0:;
    at = 0x360000;
    a1 = s1;
    a0 = lw(0x35dde8);   // the scene table
    t9 = lw(u32(a0) + 0x10);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3ba8dc))return;
L_3ba8dc:;
    a1 = s1;
    a0 = s4;
    a2 = 0;
    if(call.direct(0x3b7c40,0x3ba8ec))return;
L_3ba8ec:;
    v1 = lw(u32(s4) + 0x1f0);
    v1 = sx32(u32(v1) + 1);
    sw(u32(s4) + 0x1f0, u32(v1));
    v1 = lb(u32(s0));
    v1 = sx32(u32(v1) + 1);
    sb(u32(s0), u32(v1));
    a1 = lw(u32(s4) + 0x1ec);
    v1 = lw(u32(s4) + 0x1f0);
    v1 = s64(v1) < s64(a1) ? 1u : 0u;
    if(v1 == 0){
        if(s64(a1) > 0){
            a0 = lw(u32(s4) + 0x20c);
            at = 0x370000;
            v1 = lw(0x36d880);   // the battle system
            v0 = -1017;
            bozo::div(ctx->hi, ctx->lo, u32(a0), u32(a1));
            a0 = lw(u32(v1) + 0x68);
            a1 = ctx->lo;
            v1 = lhu(u32(a0) + 0x198);
            v0 = v1 & v0;
            v1 = a1 & 0x7f;
            v1 = sx32(u32(v1) << 3);
            v0 = v0 | v1;
            sh(u32(a0) + 0x198, u32(v0));
            sw(u32(s4) + 0x20c, u32(a1));
        }
        a0 = s4;
        if(call.direct(0x3ae0a0,0x3ba968))return;
    L_3ba968:;
        v1 = lw(u32(s4) + 0x208);
        v0 = lw(u32(s4) + 0x20c);
        v1 = sx32(u32(v1) - u32(v0));
        v0 = s64(v1) < 6ll ? 1u : 0u;
        {const bool c=v0 != 0; v0 = 2;
            if(!c){
            }else{
                at = s64(v1) < -5ll ? 1u : 0u;
                v0 = 0;
                if(at != 0){
                    goto L_3ba9a8;
                }
                v0 = 1;
            }
        }
    L_3ba9a8:;
        at = 0x370000;
        a0 = lw(0x36d880);   // the battle system
        v0 = v0 & 3;
        v1 = sx32(u32(v0) << 1);
        v0 = -7;
        a1 = lw(u32(a0) + 0x68);
        at = 0x370000;
        a0 = lbu(u32(a1) + 0x198);
        v0 = a0 & v0;
        v0 = v0 | v1;
        sb(u32(a1) + 0x198, u32(v0));
        v0 = lw(0x36d880);   // the battle system
        v0 = lw(u32(v0) + 0x68);
        v0 = lw(u32(v0) + 0x14c);
        v0 = lw(u32(v0) + 0x188);
        v0 = lw(u32(v0) + 0x68);
        v0 = v0 & 0x100;
        a0 = s4;
        if(v0 == 0){
            if(call.guest(0x3b8150,0x3ba9fc))return;
        L_3ba9fc:;
        }
        a0 = lw(u32(s4) + 0x24c);
        a1 = sx32(u32(s4) + 0x338);
        a2 = 0;
        if(call.direct(0x4f30c0,0x3baa10))return;
    L_3baa10:;
        a0 = lw(u32(s4) + 0x24c);
        if(call.direct(0x4f2c90,0x3baa18))return;
    L_3baa18:;
        v1 = lw(u32(s4) + 0x14);
        v1 = sx32(u32(v1) + 1);
        sw(u32(s4) + 0x14, u32(v1));
    }else{
        a1 = sx32(u32(s3) + 1);
        at = s64(a1) < 4ll ? 1u : 0u;
        v1 = sx32(u32(a1) << 2);
        if(at == 0) goto L_3baa68;
        a0 = sx32(u32(s4) + u32(v1));
        for(;;){
        L_3baa40:;
            v1 = lw(u32(a0) + 0x358);
            if(s64(v1) > 0){
                sw(u32(s4) + 0x1e8, u32(a1));
                goto L_3baa68;
            }
            a1 = sx32(u32(a1) + 1);
            v1 = s64(a1) < 4ll ? 1u : 0u;
            a0 = sx32(u32(a0) + 4);
            if(v1 == 0)break;
            if(call.checkpoint(32,0x3baa40)){call.left=true;return;}
        }
    }
L_3baa68:;
    ra = ld(u32(sp) + 0x50);
    call.load128(u32(sp) + 0x40, 20);
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x60);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3c1120[]={
    {0x3c1180,0},
    {0x3c11a0,0},
    {0x3c11c8,0},
    {0x3c11f0,0},
    {0x3c1230,0},
    {0x3c1268,0x100ab0},
    {0x3c12e0,0},
    {0x3c1320,0},
    {0x3c1358,0},
    {0x3c1388,0},
    {0x3c13b8,0},
    {0x3c1420,0},
    {0x3c1498,0},
    {0x3c1578,0x35f040},
    {0x3c15b0,0},
    {0x3c1644,0x10c210},
    {0x3c16a4,0x3b6b40},
};
}
// mod028::fn_3c1120 (mod028 3c1120): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3c1120,"mod028::fn_3c1120",0x27bdffd0u,kSites_3c1120)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3c1120:break;
    case 0x3c1180:goto L_3c1180;
    case 0x3c11a0:goto L_3c11a0;
    case 0x3c11c8:goto L_3c11c8;
    case 0x3c11f0:goto L_3c11f0;
    case 0x3c1230:goto L_3c1230;
    case 0x3c1268:goto L_3c1268;
    case 0x3c12e0:goto L_3c12e0;
    case 0x3c1320:goto L_3c1320;
    case 0x3c1358:goto L_3c1358;
    case 0x3c1388:goto L_3c1388;
    case 0x3c13b8:goto L_3c13b8;
    case 0x3c1420:goto L_3c1420;
    case 0x3c1498:goto L_3c1498;
    case 0x3c1578:goto L_3c1578;
    case 0x3c15b0:goto L_3c15b0;
    case 0x3c1644:goto L_3c1644;
    case 0x3c16a4:goto L_3c16a4;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    v1 = 0x170000;
    sd(u32(sp) + 0x20, ra);
    v0 = 0x170000;
    call.save128(u32(sp) + 0x10, 17);
    v1 = 0x16e6d0;
    call.save128(u32(sp), 16);
    s1 = a0;
    sw(u32(a0), u32(v1));
    v0 = 0x16e6e0;
    sw(u32(a0), u32(v0));
    v1 = 0x170000;
    sw(u32(a0) + 4, 0);
    v0 = 0x170000;
    v1 = 0x16e6f0;
    sw(u32(a0) + 8, 0);
    sw(u32(a0), u32(v1));
    v0 = 0x16f1e0;
    sb(u32(a0) + 0xe, 0);
    a1 = sx32(u32(s1) + 0x380);
    sb(u32(a0) + 0xf, 0);
    sw(u32(a0) + 0x10, 0);
    sw(u32(a0), u32(v0));
    v1 = sx32(u32(s1) + 0x400);
    for(;;){
    L_3c1180:;
        a1 = sx32(u32(a1) + 0x10);
        if(a1 == v1)break;
        if(call.checkpoint(32,0x3c1180)){call.left=true;return;}
    }
    v0 = sx32(u32(s1) + 0x440);
    for(;;){
    L_3c11a0:;
        v1 = sx32(u32(v1) + 0x10);
        if(v1 == v0)break;
        if(call.checkpoint(32,0x3c11a0)){call.left=true;return;}
    }
    a0 = sx32(u32(s1) + 0x14);
    v1 = 0;
    goto L_3c11d8;
L_3c11c8:;
    sw(u32(a0), 0);
    a0 = sx32(u32(a0) + 4);
    v1 = sx32(u32(v1) + 1);
L_3c11d8:;
    v0 = s64(v1) < 4ll ? 1u : 0u;
    if(v0 != 0){if(call.checkpoint(32,0x3c11c8)){call.left=true;return;} goto L_3c11c8;}
    s0 = 0;
    goto L_3c12c8;
L_3c11f0:;
    v0 = sx32(u32(s0) + u32(s1));
    sb(u32(v0) + 0x24, 0);
    v1 = 0x510000;
    v0 = sx32(u32(s0) << 1);
    a0 = -1;
    v0 = sx32(u32(v0) + u32(s1));
    a1 = 0;
    sh(u32(v0) + 0x36, 0);
    v1 = 0x50f260;
    v0 = sx32(u32(s0) << 2);
    v0 = sx32(u32(v0) + u32(s1));
    sw(u32(v0) + 0x158, u32(a0));
    sw(u32(v0) + 0x114, u32(a0));
    sw(u32(v0) + 0xd0, u32(a0));
    sw(u32(v0) + 0x19c, 0);
    goto L_3c1250;
L_3c1230:;
    v0 = sx32(u32(v1) + u32(a1));
    v0 = lbu(u32(v0));
    {const bool c=s0 != v0; v0 = 0;
        if(!c){
            goto L_3c1258;
        }
    }
    a1 = sx32(u32(a1) + 1);
L_3c1250:;
    v0 = 1;
    if(a1 == 0){if(call.checkpoint(32,0x3c1230)){call.left=true;return;} goto L_3c1230;}
L_3c1258:;
    a0 = 0x1c;
    if(v0 != 0){
        a1 = 0;
        if(call.guest(0x100ab0,0x3c1268))return;   // operator new
    L_3c1268:;
        if(v0 != 0){
            sw(u32(v0) + 0x10, 0);
            v1 = 0;
            a1 = lhu(u32(v0) + 0x1a);
            a0 = 0;
            v1 = 0xffffffffffff0000ull;
            v1 = -65535;
            v1 = a1 & v1;
            v1 = v1 | a0;
            sh(u32(v0) + 0x1a, u32(v1));
        }
        v1 = sx32(u32(s0) << 2);
        v1 = sx32(u32(v1) + u32(s1));
        sw(u32(v1) + 0x2d0, u32(v0));
    }else{
        v0 = sx32(u32(s0) << 2);
        v0 = sx32(u32(v0) + u32(s1));
        sw(u32(v0) + 0x2d0, 0);
    }
    v0 = sx32(u32(s0) + u32(s1));
    sb(u32(v0) + 0x4f7, 0);
    s0 = sx32(u32(s0) + 1);
L_3c12c8:;
    v0 = s64(s0) < 17ll ? 1u : 0u;
    a1 = 0x510000;
    if(v0 != 0){if(call.checkpoint(32,0x3c11f0)){call.left=true;return;} goto L_3c11f0;}
    a3 = 0;
    a1 = 0x50ea40;
    goto L_3c1308;
L_3c12e0:;
    a0 = sx32(u32(a1) + u32(a3));
    v1 = lbu(u32(a0));
    a2 = sx32(u32(a3) + 1);
    v0 = sx32(u32(a3) + u32(s1));
    a3 = sx32(u32(a3) + 1);
    v1 = sx32(u32(v1) + u32(s1));
    sb(u32(v1) + 0x4f7, u32(a2));
    v1 = lbu(u32(a0));
    sb(u32(v0) + 0x508, u32(v1));
L_3c1308:;
    v0 = a3 < 5 ? 1 : 0;
    v1 = 0;
    if(v0 != 0){if(call.checkpoint(32,0x3c12e0)){call.left=true;return;} goto L_3c12e0;}
    goto L_3c1330;
L_3c1320:;
    v0 = sx32(u32(v1) + u32(s1));
    sb(u32(v0) + 0x4ea, 0);
    v1 = sx32(u32(v1) + 1);
L_3c1330:;
    v0 = s64(v1) < 5ll ? 1u : 0u;
    if(v0 != 0){if(call.checkpoint(32,0x3c1320)){call.left=true;return;} goto L_3c1320;}
    sb(u32(s1) + 0x4e5, 0);
    a1 = sx32(u32(s1) + 0x250);
    a0 = sx32(u32(s1) + 0x270);
    v1 = 0;
    goto L_3c1370;
L_3c1358:;
    sw(u32(a1), 0);
    sw(u32(a0), 0);
    v1 = sx32(u32(v1) + 1);
    a1 = sx32(u32(a1) + 4);
    a0 = sx32(u32(a0) + 4);
L_3c1370:;
    v0 = s64(v1) < 8ll ? 1u : 0u;
    if(v0 != 0){if(call.checkpoint(32,0x3c1358)){call.left=true;return;} goto L_3c1358;}
    a0 = 0;
    v1 = -1;
    goto L_3c13a0;
L_3c1388:;
    v0 = sx32(u32(a0) + u32(s1));
    sb(u32(v0) + 0x58, 0);
    v0 = sx32(u32(a0) << 2);
    v0 = sx32(u32(v0) + u32(s1));
    a0 = sx32(u32(a0) + 1);
    sw(u32(v0) + 0x68, u32(v1));
L_3c13a0:;
    v0 = s64(a0) < 13ll ? 1u : 0u;
    if(v0 != 0){if(call.checkpoint(32,0x3c1388)){call.left=true;return;} goto L_3c1388;}
    fu[0] = 0;
    a1 = 0;
    goto L_3c1400;
L_3c13b8:;
    v0 = sx32(u32(a1) << 2);
    a0 = sx32(u32(v0) + u32(s1));
    v1 = sx32(u32(a1) + u32(s1));
    sw(u32(a0) + 0x358, 0);
    v0 = sx32(u32(a1) << 4);
    sw(u32(a0) + 0x368, 0);
    v0 = sx32(u32(s1) + u32(v0));
    sw(u32(a0) + 0x230, 0);
    v0 = sx32(u32(v0) + 0x400);
    sb(u32(v1) + 0x490, 0);
    if (!call.native(0x3c13e0)) { call.storeQuad(u32(v0), &ctx->vu0_vf[0]); }
    v0 = sx32(u32(a1) << 2);
    v1 = sx32(u32(v0) + u32(s1));
    v0 = sx32(u32(a1) << 2);
    v0 = sx32(u32(v0) + u32(s1));
    a1 = sx32(u32(a1) + 1);
    sw(u32(v1) + 0x460, fu[0]);
    sw(u32(v0) + 0x338, 0);
L_3c1400:;
    v0 = s64(a1) < 4ll ? 1u : 0u;
    if(v0 != 0){if(call.checkpoint(32,0x3c13b8)){call.left=true;return;} goto L_3c13b8;}
    fu[0] = 0;
    t0 = 0;
    v1 = -1;
    goto L_3c1480;
L_3c1420:;
    v0 = sx32(u32(t0) << 4);
    v0 = sx32(u32(s1) + u32(v0));
    v0 = sx32(u32(v0) + 0x380);
    if (!call.native(0x3c142c)) { call.storeQuad(u32(v0), &ctx->vu0_vf[0]); }
    a3 = sx32(u32(t0) + u32(s1));
    a2 = sx32(u32(t0) + u32(s1));
    v0 = sx32(u32(t0) << 2);
    a1 = sx32(u32(v0) + u32(s1));
    v0 = sx32(u32(t0) << 1);
    a0 = sx32(u32(v0) + u32(s1));
    sw(u32(a1) + 0x440, fu[0]);
    v0 = sx32(u32(t0) + u32(s1));
    sh(u32(a0) + 0x480, 0);
    a1 = sx32(u32(t0) + u32(s1));
    sb(u32(v0) + 0x494, 0);
    a0 = sx32(u32(t0) + u32(s1));
    sb(u32(a3) + 0x49c, 0);
    v0 = sx32(u32(t0) << 2);
    sb(u32(a2) + 0x4a4, 0);
    v0 = sx32(u32(v0) + u32(s1));
    sb(u32(a1) + 0x4ac, 0);
    t0 = sx32(u32(t0) + 1);
    sb(u32(a0) + 0x4b4, 0);
    sw(u32(v0) + 0x4bc, u32(v1));
L_3c1480:;
    v0 = s64(t0) < 8ll ? 1u : 0u;
    a0 = 0;
    if(v0 != 0){if(call.checkpoint(32,0x3c1420)){call.left=true;return;} goto L_3c1420;}
    goto L_3c14b8;
L_3c1498:;
    v0 = sx32(u32(a0) << 1);
    v1 = sx32(u32(v0) + u32(s1));
    v0 = sx32(u32(a0) << 2);
    sh(u32(v1) + 0x470, 0);
    v0 = sx32(u32(v0) + u32(s1));
    sh(u32(v1) + 0x478, 0);
    a0 = sx32(u32(a0) + 1);
    sw(u32(v0) + 0x348, 0);
L_3c14b8:;
    v0 = s64(a0) < 4ll ? 1u : 0u;
    if(v0 != 0){if(call.checkpoint(32,0x3c1498)){call.left=true;return;} goto L_3c1498;}
    sw(u32(s1) + 0x334, 0);
    v0 = -1;
    sw(u32(s1) + 0x1e0, 0);
    at = 0x370000;
    sw(u32(s1) + 0x1e4, 0);
    sw(u32(s1) + 0x1ec, 0);
    sw(u32(s1) + 0x1f0, 0);
    sw(u32(s1) + 0x1f4, 0);
    sw(u32(s1) + 0x1f8, 0);
    sw(u32(s1) + 0x1fc, 0);
    sw(u32(s1) + 0x200, 0);
    sw(u32(s1) + 0x240, 0);
    sw(u32(s1) + 0x244, 0);
    sw(u32(s1) + 0x248, 0);
    sb(u32(s1) + 0x4df, 0);
    sb(u32(s1) + 0x4e0, 0);
    sb(u32(s1) + 0x4e6, 0);
    sb(u32(s1) + 0x4e1, 0);
    sb(u32(s1) + 0x4e2, 0);
    sb(u32(s1) + 0x4e3, 0);
    sb(u32(s1) + 0x4e9, 0);
    sb(u32(s1) + 0x4e4, 0);
    sb(u32(s1) + 0x4e7, u32(v0));
    sb(u32(s1) + 0x4e8, 0);
    sw(u32(s1) + 0x210, u32(v0));
    sw(u32(s1) + 0x214, u32(v0));
    sw(u32(s1) + 0x218, u32(v0));
    sw(u32(s1) + 0x21c, 0);
    sw(u32(s1) + 0x208, 0);
    sw(u32(s1) + 0x20c, 0);
    sb(u32(s1) + 0x4ef, 0);
    sb(u32(s1) + 0x4f0, 0);
    sb(u32(s1) + 0x4f1, 0);
    sb(u32(s1) + 0x4f3, 0);
    sb(u32(s1) + 0x4f4, 0);
    sb(u32(s1) + 0x4f5, 0);
    sb(u32(s1) + 0x4f6, 0);
    v1 = lw(0x36d880);   // the battle system
    v0 = lw(u32(v1) + 0x68);
    a0 = lw(u32(v1) + 0x7c);
    v0 = lw(u32(v0) + 0x14c);
    v0 = lw(u32(v0) + 0x188);
    s0 = lh(u32(v0) + 0x6e);
    a1 = 0;
    if(call.guest(0x35f040,0x3c1578))return;
L_3c1578:;
    at = 0x370000;
    a0 = 0x30000;
    a2 = lw(0x36d880);   // the battle system
    v1 = 0x260000;
    a1 = 0x343fd;
    a3 = 0;
    a0 = 0x269ec3;
    t3 = lw(u32(a2) + 0x8c);
    t2 = lw(u32(t3) + 4);
    t1 = sx32(u32(t3) + 0x24);
    v1 = sx32(u32(t3) + 0xd6);
    t0 = sx32(u32(v1) - u32(t1));
    goto L_3c15d0;
L_3c15b0:;
    a2 = lbu(u32(t1));
    v1 = bozo::mult(ctx->hi, ctx->lo, u32(t2), u32(a1));
    a3 = sx32(u32(a3) + 1);
    v1 = sx32(u32(v1) + u32(a0));
    a2 = sx32(u32(a2) << 8);
    v1 = sx32(u32(v1) >> 1);
    t2 = sx32(u32(a2) + u32(v1));
    t1 = sx32(u32(t1) + 1);
L_3c15d0:;
    v1 = s64(a3) < s64(t0) ? 1u : 0u;
    if(v1 != 0){if(call.checkpoint(32,0x3c15b0)){call.left=true;return;} goto L_3c15b0;}
    v1 = lw(u32(t3) + 0x18);
    {const bool c=t2 == v1; v1 = 0;
        if(!c){
        }else{
            v1 = lbu(u32(t3) + 0x32);
            v1 = v1 << 56;
            v1 = v1 >> 58;
            v1 = sx32(u32(v1) - 6);
        }
    }
    if(s64(v1) > 0){
        v1 = 0x2d;
        {const bool c=s0 != v1; v1 = v0 & 0x500; if(c){goto L_3c1690;}}
        if(v1 == 0) goto L_3c1690;
        v0 = v0 & 0x400;
        if(v0 != 0){
            v0 = 0x41;
            sw(u32(s1) + 0x228, u32(v0));
        }else{
            v0 = 0x96c0000;
            a0 = 0x96caf79;
            if(call.guest(0x10c210,0x3c1644))return;   // random below
        L_3c1644:;
            a0 = 0x20c0000;
            v1 = 0x510000;
            a0 = 0x20ca4a9;
            v1 = 0x50ea50;
            bozo::multu(ctx->hi, ctx->lo, u32(a0), u32(v0));
            a0 = ctx->hi;
            v0 = sx32(u32(v0) - u32(a0));
            v0 = sx32(u32(v0) >> 1);
            v0 = sx32(u32(v0) + u32(a0));
            v0 = sx32(u32(v0) >> 22);
            v0 = sx32(u32(v1) + u32(v0));
            v0 = lbu(u32(v0));
            sw(u32(s1) + 0x228, u32(v0));
        }
        v0 = 1;
        sb(u32(s1) + 0x4f2, u32(v0));
        goto L_3c1698;
    }
L_3c1690:;
    sw(u32(s1) + 0x228, u32(s0));
    sb(u32(s1) + 0x4f2, 0);
L_3c1698:;
    a0 = s1;
    sb(u32(s1) + 0x4dc, 0);
    if(call.guest(0x3b6b40,0x3c16a4))return;
L_3c16a4:;
    at = 0x510000;
    v0 = s1;
    sb(0x513428, 0);
    at = 0x510000;
    sw(0x513438, 0);
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3c9560[]={
    {0x3c95ac,0x366a30},
    {0x3c95c0,0x366810},
    {0x3c95d8,0x366810},
    {0x3c95f0,0x366810},
    {0x3c9600,0x366990},
    {0x3c9610,0x366990},
    {0x3c9628,0x43f140,true},
    {0x3c9644,0x26d830},
    {0x3c965c,0x366990},
    {0x3c96a0,0x100cb0},
    {0x3c96fc,0x43e870,true},
    {0x3c97b4,0x266300},
    {0x3c97c8,0x132e40},
    {0x3c9914,0x100ab0},
    {0x3c9928,0x132e40},
    {0x3c9930,0x10c740},
    {0x3c9938,0x10c740},
    {0x3c9940,0x10c740},
    {0x3c9948,0x10c740},
    {0x3c9adc,0x10c040},
    {0x3c9b20,0},
    {0x3c9b54,0x10c740},
    {0x3c9b78,0},
    {0x3c9bac,0x10c040},
    {0x3c9c10,0},
    {0x3c9c44,0x10c040},
    {0x3c9c88,0},
    {0x3c9ce4,0x10c210},
    {0x3c9d04,0x3cc730,true},
    {0x3c9d10,0x3c5120,true},
    {0x3c9d1c,0x3cc680,true},
    {0x3c9d28,0x3cc4b0,true},
    {0x3c9d34,0x3c4c90,true},
    {0x3c9d40,0x3cc400,true},
    {0x3c9d4c,0x3cc230,true},
    {0x3c9d58,0x3c5000,true},
    {0x3c9d64,0x3cc180,true},
    {0x3c9d70,0x3cbfc0,true},
    {0x3c9d78,0x10c210},
    {0x3c9d84,0x3c4dc0,true},
    {0x3c9d90,0x3cbf00,true},
    {0x3c9d9c,0x3cbd40,true},
    {0x3c9da8,0x3c4ee0,true},
    {0x3c9db4,0x3cbc80,true},
    {0x3c9dbc,0x10c040},
    {0x3c9de4,0x3cbac0,true},
    {0x3c9df0,0x3c4b70,true},
    {0x3c9dfc,0x3cba00,true},
    {0x3c9e08,0x3cb940,true},
    {0x3c9e14,0x3cb880,true},
    {0x3c9e20,0x3cb7d0,true},
    {0x3c9e2c,0x3cb720,true},
    {0x3c9e34,0x10c040},
    {0x3c9e58,0x3cb670,true},
    {0x3c9e68,0x3cb500,true},
    {0x3c9e78,0x3cb500,true},
    {0x3c9e88,0x3cb500,true},
    {0x3c9e98,0x3cb500,true},
    {0x3c9ea8,0x3cb500,true},
    {0x3c9eb8,0x3cb500,true},
    {0x3c9ec8,0x3cb3a0,true},
    {0x3c9ed8,0x3cb3a0,true},
    {0x3c9ee8,0x3cb3a0,true},
    {0x3c9ef8,0x3cb3a0,true},
    {0x3c9f08,0x3cb3a0,true},
    {0x3c9f18,0x3cb3a0,true},
    {0x3c9f28,0x3cb240,true},
    {0x3c9f38,0x3cb240,true},
    {0x3c9f48,0x3cb240,true},
    {0x3c9f58,0x3cb240,true},
    {0x3c9f68,0x3cb240,true},
    {0x3c9f78,0x3cb240,true},
    {0x3c9f80,0x10c210},
    {0x3c9f90,0x3cb240,true},
    {0x3c9fa0,0x3cb240,true},
    {0x3c9fb0,0x3cb240,true},
    {0x3c9fc0,0x3cb240,true},
    {0x3c9fd0,0x3cb240,true},
    {0x3c9fe4,0x3cb240,true},
    {0x3c9ff0,0x3cb210,true},
    {0x3c9ffc,0x3cb1b0,true},
    {0x3ca008,0x3cb1a0,true},
    {0x3ca010,0},
    {0x3ca024,0x3caf40,true},
    {0x3ca040,0},
    {0x3ca050,0x3cadf0,true},
    {0x3ca06c,0x3e4570,true},
    {0x3ca0f8,0x100ab0},
    {0x3ca108,0x49a1b0,true},
    {0x3ca128,0},
    {0x3ca138,0},
    {0x3ca14c,0},
    {0x3ca158,0x499c40,true},
    {0x3ca16c,0},
    {0x3ca18c,0},
    {0x3ca1b4,0},
    {0x3ca1d0,0x100ab0},
    {0x3ca1e0,0x499be0,true},
    {0x3ca200,0},
    {0x3ca210,0},
    {0x3ca224,0},
    {0x3ca230,0x499c40,true},
    {0x3ca268,0},
    {0x3ca288,0},
    {0x3ca2ac,0},
    {0x3ca2c4,0x366810},
    {0x3ca2d0,0x366990},
    {0x3ca2dc,0x3c66f0,true},
    {0x3ca310,0x366810},
    {0x3ca320,0x3668b0},
    {0x3ca330,0x100af0},
    {0x3ca33c,0x137460},
    {0x3ca348,0x366990},
    {0x3ca368,0x132c88},
    {0x3ca370,0x3fd520,true},
    {0x3ca3a0,0},
    {0x3ca3ac,0x366930},
    {0x3ca48c,0x366990},
    {0x3ca4b4,0x366990},
    {0x3ca548,0x366990},
    {0x3ca558,0x366990},
    {0x3ca568,0x366990},
    {0x3ca57c,0x3c8de0,true},
    {0x3ca58c,0x4243b0,true},
    {0x3ca5a0,0},
    {0x3ca5ac,0x366930},
    {0x3ca5d0,0},
    {0x3ca5dc,0x366930},
    {0x3ca600,0x366990},
    {0x3ca62c,0x366990},
    {0x3ca644,0x4241a0,true},
    {0x3ca670,0},
    {0x3ca67c,0x100af0},
    {0x3ca68c,0x100af0},
    {0x3ca6b8,0},
    {0x3ca6dc,0},
    {0x3ca710,0},
    {0x3ca728,0},
    {0x3ca76c,0x3c5b90,true},
    {0x3ca78c,0},
    {0x3ca7b0,0},
    {0x3ca80c,0},
    {0x3ca894,0x100af0},
    {0x3ca8c0,0},
    {0x3ca900,0x100af0},
    {0x3ca910,0x100af0},
    {0x3ca938,0},
    {0x3caa38,0},
    {0x3caa7c,0x407550,true},
    {0x3caa88,0x3e7740,true},
    {0x3caa98,0},
    {0x3caacc,0x407420,true},
    {0x3caad8,0x100ab0},
    {0x3caae8,0x4f2540,true},
    {0x3cab00,0},
    {0x3cab80,0},
    {0x3cac80,0x132e40},
    {0x3cad18,0},
};
}
// mod028::fn_3c9560 (mod028 3c9560): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3c9560,"mod028::fn_3c9560",0x27bdfe70u,kSites_3c9560)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3c9560:break;
    case 0x3c95ac:goto L_3c95ac;
    case 0x3c95c0:goto L_3c95c0;
    case 0x3c95d8:goto L_3c95d8;
    case 0x3c95f0:goto L_3c95f0;
    case 0x3c9600:goto L_3c9600;
    case 0x3c9610:goto L_3c9610;
    case 0x3c9628:goto L_3c9628;
    case 0x3c9644:goto L_3c9644;
    case 0x3c965c:goto L_3c965c;
    case 0x3c96a0:goto L_3c96a0;
    case 0x3c96fc:goto L_3c96fc;
    case 0x3c97b4:goto L_3c97b4;
    case 0x3c97c8:goto L_3c97c8;
    case 0x3c9914:goto L_3c9914;
    case 0x3c9928:goto L_3c9928;
    case 0x3c9930:goto L_3c9930;
    case 0x3c9938:goto L_3c9938;
    case 0x3c9940:goto L_3c9940;
    case 0x3c9948:goto L_3c9948;
    case 0x3c9adc:goto L_3c9adc;
    case 0x3c9b20:goto L_3c9b20;
    case 0x3c9b54:goto L_3c9b54;
    case 0x3c9b78:goto L_3c9b78;
    case 0x3c9bac:goto L_3c9bac;
    case 0x3c9c10:goto L_3c9c10;
    case 0x3c9c44:goto L_3c9c44;
    case 0x3c9c88:goto L_3c9c88;
    case 0x3c9ce4:goto L_3c9ce4;
    case 0x3c9d04:goto L_3c9d04;
    case 0x3c9d10:goto L_3c9d10;
    case 0x3c9d1c:goto L_3c9d1c;
    case 0x3c9d28:goto L_3c9d28;
    case 0x3c9d34:goto L_3c9d34;
    case 0x3c9d40:goto L_3c9d40;
    case 0x3c9d4c:goto L_3c9d4c;
    case 0x3c9d58:goto L_3c9d58;
    case 0x3c9d64:goto L_3c9d64;
    case 0x3c9d70:goto L_3c9d70;
    case 0x3c9d78:goto L_3c9d78;
    case 0x3c9d84:goto L_3c9d84;
    case 0x3c9d90:goto L_3c9d90;
    case 0x3c9d9c:goto L_3c9d9c;
    case 0x3c9da8:goto L_3c9da8;
    case 0x3c9db4:goto L_3c9db4;
    case 0x3c9dbc:goto L_3c9dbc;
    case 0x3c9de4:goto L_3c9de4;
    case 0x3c9df0:goto L_3c9df0;
    case 0x3c9dfc:goto L_3c9dfc;
    case 0x3c9e08:goto L_3c9e08;
    case 0x3c9e14:goto L_3c9e14;
    case 0x3c9e20:goto L_3c9e20;
    case 0x3c9e2c:goto L_3c9e2c;
    case 0x3c9e34:goto L_3c9e34;
    case 0x3c9e58:goto L_3c9e58;
    case 0x3c9e68:goto L_3c9e68;
    case 0x3c9e78:goto L_3c9e78;
    case 0x3c9e88:goto L_3c9e88;
    case 0x3c9e98:goto L_3c9e98;
    case 0x3c9ea8:goto L_3c9ea8;
    case 0x3c9eb8:goto L_3c9eb8;
    case 0x3c9ec8:goto L_3c9ec8;
    case 0x3c9ed8:goto L_3c9ed8;
    case 0x3c9ee8:goto L_3c9ee8;
    case 0x3c9ef8:goto L_3c9ef8;
    case 0x3c9f08:goto L_3c9f08;
    case 0x3c9f18:goto L_3c9f18;
    case 0x3c9f28:goto L_3c9f28;
    case 0x3c9f38:goto L_3c9f38;
    case 0x3c9f48:goto L_3c9f48;
    case 0x3c9f58:goto L_3c9f58;
    case 0x3c9f68:goto L_3c9f68;
    case 0x3c9f78:goto L_3c9f78;
    case 0x3c9f80:goto L_3c9f80;
    case 0x3c9f90:goto L_3c9f90;
    case 0x3c9fa0:goto L_3c9fa0;
    case 0x3c9fb0:goto L_3c9fb0;
    case 0x3c9fc0:goto L_3c9fc0;
    case 0x3c9fd0:goto L_3c9fd0;
    case 0x3c9fe4:goto L_3c9fe4;
    case 0x3c9ff0:goto L_3c9ff0;
    case 0x3c9ffc:goto L_3c9ffc;
    case 0x3ca008:goto L_3ca008;
    case 0x3ca010:goto L_3ca010;
    case 0x3ca024:goto L_3ca024;
    case 0x3ca040:goto L_3ca040;
    case 0x3ca050:goto L_3ca050;
    case 0x3ca06c:goto L_3ca06c;
    case 0x3ca0f8:goto L_3ca0f8;
    case 0x3ca108:goto L_3ca108;
    case 0x3ca128:goto L_3ca128;
    case 0x3ca138:goto L_3ca138;
    case 0x3ca14c:goto L_3ca14c;
    case 0x3ca158:goto L_3ca158;
    case 0x3ca16c:goto L_3ca16c;
    case 0x3ca18c:goto L_3ca18c;
    case 0x3ca1b4:goto L_3ca1b4;
    case 0x3ca1d0:goto L_3ca1d0;
    case 0x3ca1e0:goto L_3ca1e0;
    case 0x3ca200:goto L_3ca200;
    case 0x3ca210:goto L_3ca210;
    case 0x3ca224:goto L_3ca224;
    case 0x3ca230:goto L_3ca230;
    case 0x3ca268:goto L_3ca268;
    case 0x3ca288:goto L_3ca288;
    case 0x3ca2ac:goto L_3ca2ac;
    case 0x3ca2c4:goto L_3ca2c4;
    case 0x3ca2d0:goto L_3ca2d0;
    case 0x3ca2dc:goto L_3ca2dc;
    case 0x3ca310:goto L_3ca310;
    case 0x3ca320:goto L_3ca320;
    case 0x3ca330:goto L_3ca330;
    case 0x3ca33c:goto L_3ca33c;
    case 0x3ca348:goto L_3ca348;
    case 0x3ca368:goto L_3ca368;
    case 0x3ca370:goto L_3ca370;
    case 0x3ca3a0:goto L_3ca3a0;
    case 0x3ca3ac:goto L_3ca3ac;
    case 0x3ca48c:goto L_3ca48c;
    case 0x3ca4b4:goto L_3ca4b4;
    case 0x3ca548:goto L_3ca548;
    case 0x3ca558:goto L_3ca558;
    case 0x3ca568:goto L_3ca568;
    case 0x3ca57c:goto L_3ca57c;
    case 0x3ca58c:goto L_3ca58c;
    case 0x3ca5a0:goto L_3ca5a0;
    case 0x3ca5ac:goto L_3ca5ac;
    case 0x3ca5d0:goto L_3ca5d0;
    case 0x3ca5dc:goto L_3ca5dc;
    case 0x3ca600:goto L_3ca600;
    case 0x3ca62c:goto L_3ca62c;
    case 0x3ca644:goto L_3ca644;
    case 0x3ca670:goto L_3ca670;
    case 0x3ca67c:goto L_3ca67c;
    case 0x3ca68c:goto L_3ca68c;
    case 0x3ca6b8:goto L_3ca6b8;
    case 0x3ca6dc:goto L_3ca6dc;
    case 0x3ca710:goto L_3ca710;
    case 0x3ca728:goto L_3ca728;
    case 0x3ca76c:goto L_3ca76c;
    case 0x3ca78c:goto L_3ca78c;
    case 0x3ca7b0:goto L_3ca7b0;
    case 0x3ca80c:goto L_3ca80c;
    case 0x3ca894:goto L_3ca894;
    case 0x3ca8c0:goto L_3ca8c0;
    case 0x3ca900:goto L_3ca900;
    case 0x3ca910:goto L_3ca910;
    case 0x3ca938:goto L_3ca938;
    case 0x3caa38:goto L_3caa38;
    case 0x3caa7c:goto L_3caa7c;
    case 0x3caa88:goto L_3caa88;
    case 0x3caa98:goto L_3caa98;
    case 0x3caacc:goto L_3caacc;
    case 0x3caad8:goto L_3caad8;
    case 0x3caae8:goto L_3caae8;
    case 0x3cab00:goto L_3cab00;
    case 0x3cab80:goto L_3cab80;
    case 0x3cac80:goto L_3cac80;
    case 0x3cad18:goto L_3cad18;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x190);
    v0 = -128;
    sd(u32(sp) + 0xa0, ra);
    call.save128(u32(sp) + 0x90, 30);
    call.save128(u32(sp) + 0x80, 23);
    call.save128(u32(sp) + 0x70, 22);
    call.save128(u32(sp) + 0x60, 21);
    call.save128(u32(sp) + 0x50, 20);
    s5 = a0;
    call.save128(u32(sp) + 0x40, 19);
    call.save128(u32(sp) + 0x30, 18);
    call.save128(u32(sp) + 0x20, 17);
    call.save128(u32(sp) + 0x10, 16);
    sb(u32(sp) + 0xcf, u32(a1));
    v1 = lw(u32(a0) + 0x81c);
    v1 = sx32(u32(v1) + 0x7f);
    a0 = sx32(u32(sp) + 0x170);
    a1 = v1 & v0;
    if(call.guest(0x366a30,0x3c95ac))return;
L_3c95ac:;
    a0 = sx32(u32(sp) + 0x170);
    a1 = 0x1000;
    a2 = -1;
    a3 = 0;
    if(call.guest(0x366810,0x3c95c0))return;
L_3c95c0:;
    s2 = v0;
    a0 = sx32(u32(sp) + 0x170);
    a1 = 0x1800;
    a2 = -1;
    a3 = 0;
    if(call.guest(0x366810,0x3c95d8))return;
L_3c95d8:;
    s1 = v0;
    a0 = sx32(u32(sp) + 0x170);
    a1 = 0x1900;
    a2 = -1;
    a3 = 0;
    if(call.guest(0x366810,0x3c95f0))return;
L_3c95f0:;
    a1 = s1;
    s3 = v0;
    a0 = sx32(u32(sp) + 0x170);
    if(call.guest(0x366990,0x3c9600))return;
L_3c9600:;
    a1 = s2;
    s1 = v0;
    a0 = sx32(u32(sp) + 0x170);
    if(call.guest(0x366990,0x3c9610))return;
L_3c9610:;
    s2 = v0;
    v0 = lw(u32(s5) + 0x48);
    a0 = s5;
    if(v0 == 0){
        if(call.direct(0x43f140,0x3c9628))return;
    L_3c9628:;
        if(v0 != 0) goto L_3c9638;
        goto L_3c9650;
    }
L_3c9638:;
    a0 = lw(u32(s5) + 0x48);
    a1 = s2;
    if(call.guest(0x26d830,0x3c9644))return;
L_3c9644:;
    sw(u32(s5) + 0x40, u32(s2));
    sw(u32(s5) + 0x44, u32(s1));
L_3c9650:;
    a1 = s3;
    a0 = sx32(u32(sp) + 0x170);
    if(call.guest(0x366990,0x3c965c))return;
L_3c965c:;
    sw(u32(s5) + 0x834, u32(v0));
    s2 = 0x1a;
    v1 = lw(u32(s5) + 0x818);
    v0 = 2;
    v1 = lbu(u32(v1) + 0x5a);
    v1 = v1 ^ 0x65;
    v1 = v1 & 3;
    s1 = 0;
    if(v1 == v0){
        v0 = 0x1e;
        s1 = 1;
        s2 = 0x1e;
    }
    at = 0x360000;
    if(s1 != 0){
        s0 = lw(0x35ded0);
        if(call.guest(0x100cb0,0x3c96a0))return;   // the default heap
    L_3c96a0:;
        at = 0x360000;
        sw(0x35ded0, u32(v0));
    }
    at = 0x510000;
    v0 = lbu(0x513308);
    t2 = 1;
    a0 = s5;
    v0 = v0 | s2;
    at = 0x510000;
    sb(0x513308, u32(v0));
    sd(u32(sp), t2);
    at = 0x360000;
    sd(u32(sp) + 8, 0);
    a1 = lw(0x35de60);
    at = 0x360000;
    a2 = lw(0x35dde8);   // the scene table
    at = 0x360000;
    a3 = lw(0x35de08);
    at = 0x360000;
    t0 = lw(0x35de10);
    at = 0x360000;
    t1 = lw(0x35ddf8);   // the scene
    t3 = 0;
    if(call.direct(0x43e870,0x3c96fc))return;
L_3c96fc:;
    at = 0x510000;
    v1 = s2 & 0xff;
    v0 = lbu(0x513308);
    v1 = ~(v1 | 0);
    v1 = v1 & 0xff;
    v0 = v0 & v1;
    at = 0x510000;
    sb(0x513308, u32(v0));
    if(s1 != 0){
        at = 0x360000;
        sw(0x35ded0, u32(s0));
    }
    v0 = lw(u32(s5) + 0x48);
    v0 = lw(u32(v0) + 0xb8);
    if(v0 != 0){
        call.load128(u32(v0) + 0x20, 2);
        call.save128(u32(s5) + 0x1d0, 2);
    }else{
        v0 = sx32(u32(s5) + 0x1d0);
        if (!call.native(0x3c974c)) { call.storeQuad(u32(v0), &ctx->vu0_vf[0]); }
    }
    at = 0x370000;
    v1 = lw(0x36d880);   // the battle system
    v0 = lw(u32(s5) + 0x48);
    v1 = lw(u32(v1) + 0x68);
    v1 = lw(u32(v1) + 0xb0);
    v1 = lw(u32(v1) + 0x40);
    a1 = lbu(u32(v1) + 0x5a4);
    if(v0 != 0){
        v0 = lw(u32(s5) + 0x40);
        if(v0 == 0) goto L_3c97b8;
        a0 = lbu(u32(s5) + 0x67);
        v0 = a1 & 0xff;
        v1 = a0 << 59;
        v1 = v1 >> 63;
        {const bool c=v1 == v0; v1 = a1 & 1; if(c){goto L_3c97b8;}}
        v0 = -17;
        v0 = a0 & v0;
        v1 = sx32(u32(v1) << 4);
        v0 = v0 | v1;
        sb(u32(s5) + 0x67, u32(v0));
        a0 = lw(u32(s5) + 0x48);
        a2 = 0;
        if(call.guest(0x266300,0x3c97b4))return;
    L_3c97b4:;
    }
L_3c97b8:;
    a0 = sx32(u32(s5) + 0xfa0);
    a1 = 0;
    a2 = 0x50;
    if(call.guest(0x132e40,0x3c97c8))return;   // memset
L_3c97c8:;
    v0 = lw(u32(s5) + 0x818);
    at = 0x370000;
    t3 = lw(0x36d880);   // the battle system
    v1 = lbu(u32(v0) + 0x5a);
    a2 = lw(u32(t3) + 0x84);
    v0 = lw(u32(t3) + 0x68);
    v1 = v1 ^ 0x65;
    t4 = v1 & 3;
    t1 = lw(u32(v0) + 0x194);
    t0 = lw(u32(v0) + 0x110);
    a3 = lw(u32(v0) + 0x114);
    a1 = lw(u32(v0) + 0x124);
    a0 = lw(u32(v0) + 0x118);
    v1 = lw(u32(v0) + 0x11c);
    a3 = sx32(u32(t0) + u32(a3));
    a2 = sx32(u32(a2) + u32(a3));
    a1 = sx32(u32(a1) + u32(a2));
    a0 = a0 ^ a1;
    v0 = lw(u32(v0) + 0x120);
    v1 = v1 ^ a0;
    v0 = v0 ^ v1;
    t2 = 1;
    if(t1 != v0){
        v1 = 0;
    }else{
        v0 = 2;
        if(t4 != t2){
            if(t4 == v0) goto L_3c9848;
            t4 = 0;
            goto L_3c9850;
        }
    L_3c9848:;
        t4 = sx32(u32(t4) - 1);
    L_3c9850:;
        at = s64(t2) < 3ll ? 1u : 0u;
        if(s64(t2) >= 0){
            if(at != 0) goto L_3c9868;
        }
        t2 = 0;
    L_3c9868:;
        v1 = lw(u32(t3) + 0x68);
        v0 = sx32(u32(t4) << 1);
        v0 = sx32(u32(v0) + u32(t4));
        v0 = sx32(u32(t2) + u32(v0));
        v0 = sx32(u32(v0) << 2);
        v0 = sx32(u32(v0) + u32(v1));
        v1 = lw(u32(v0) + 0x110);
    }
    v0 = 0x400000;
    v0 = v1 & v0;
    if(v0 == 0){
        v1 = lw(u32(s5) + 0x818);
        at = 0x370000;
        v0 = 1;
        v1 = lbu(u32(v1) + 0x5a);
        v1 = v1 ^ 0x65;
        v1 = v1 & 3;
        a0 = lw(0x36d880);
        if(v1 != v0){
            v0 = 2;
            if(v1 == v0) goto L_3c98d0;
            v1 = 0;
            goto L_3c98d8;
        }
    L_3c98d0:;
        v1 = sx32(u32(v1) - 1);
    L_3c98d8:;
        v0 = sx32(u32(v1) + u32(a0));
        v1 = lbu(u32(v0) + 0x5e);
        v0 = 10;
        v1 = v1 ^ 0x77;
        if(v1 != v0) goto L_3c9908;
    }
    a0 = lbu(u32(s5) + 0x100a);
    v0 = -2;
    v1 = 1;
    v0 = a0 & v0;
    v0 = v0 | v1;
    sb(u32(s5) + 0x100a, u32(v0));
L_3c9908:;
    a0 = 0x1c4;
    a1 = 0;
    if(call.guest(0x100ab0,0x3c9914))return;   // operator new
L_3c9914:;
    s2 = v0;
    a1 = 0;
    a0 = s2;
    a2 = 0x1c4;
    if(call.guest(0x132e40,0x3c9928))return;   // memset
L_3c9928:;
    if(call.guest(0x10c740,0x3c9930))return;   // operator new (record)
L_3c9930:;
    sh(u32(s2) + 8, u32(v0));
    if(call.guest(0x10c740,0x3c9938))return;   // operator new (record)
L_3c9938:;
    sh(u32(s2) + 0xe, u32(v0));
    if(call.guest(0x10c740,0x3c9940))return;   // operator new (record)
L_3c9940:;
    sw(u32(s2) + 0xf0, u32(v0));
    if(call.guest(0x10c740,0x3c9948))return;   // operator new (record)
L_3c9948:;
    sw(u32(s2) + 0xf8, u32(v0));
    a1 = lw(u32(s2) + 0xe8);
    a0 = lw(u32(s2) + 0xe4);
    v0 = lw(u32(s2) + 0xec);
    v1 = lw(u32(s2) + 0xf8);
    a0 = sx32(u32(a1) + u32(a0));
    v0 = sx32(u32(v0) + 0x4cab);
    v1 = v1 ^ a0;
    v0 = v0 ^ v1;
    sw(u32(s2) + 0xf4, u32(v0));
    v0 = lw(u32(s2) + 0x118);
    a1 = lw(u32(s2) + 0x110);
    a0 = lw(u32(s2) + 0x114);
    v1 = lw(u32(s2) + 0xf0);
    v0 = sx32(u32(v0) + 0x16b7);
    a0 = sx32(u32(a1) + u32(a0));
    v1 = v1 ^ a0;
    v0 = v0 ^ v1;
    sw(u32(s2) + 0xfc, u32(v0));
    v0 = lw(u32(s2) + 0x124);
    a1 = lw(u32(s2) + 0x120);
    a0 = lw(u32(s2) + 0x11c);
    v1 = lw(u32(s2) + 0xf8);
    v0 = sx32(u32(v0) + 0x4cab);
    a0 = sx32(u32(a1) + u32(a0));
    v1 = v1 ^ a0;
    v0 = v0 ^ v1;
    sw(u32(s2) + 0x100, u32(v0));
    v0 = lw(u32(s2) + 0x138);
    a1 = lw(u32(s2) + 0x134);
    a0 = lw(u32(s2) + 0x13c);
    v1 = lw(u32(s2) + 0xf0);
    v0 = sx32(u32(v0) + 0x16b7);
    a0 = sx32(u32(a1) + u32(a0));
    v1 = v1 ^ a0;
    v0 = v0 ^ v1;
    sw(u32(s2) + 0x104, u32(v0));
    v0 = lw(u32(s2) + 0x148);
    a1 = lw(u32(s2) + 0x140);
    a0 = lw(u32(s2) + 0x144);
    v1 = lw(u32(s2) + 0xf0);
    v0 = sx32(u32(v0) + 0x16b7);
    a0 = sx32(u32(a1) + u32(a0));
    v1 = v1 ^ a0;
    v0 = v0 ^ v1;
    sw(u32(s2) + 0x108, u32(v0));
    v0 = lw(u32(s2) + 0x154);
    a1 = lw(u32(s2) + 0x158);
    a0 = lw(u32(s2) + 0x15c);
    v1 = lw(u32(s2) + 0xf8);
    v0 = sx32(u32(v0) + 0x4cab);
    a0 = sx32(u32(a1) + u32(a0));
    v1 = v1 ^ a0;
    v0 = v0 ^ v1;
    sw(u32(s2) + 0x10c, u32(v0));
    v0 = lhu(u32(s2) + 0xe);
    a1 = lhu(u32(s2));
    a0 = lhu(u32(s2) + 4);
    v1 = lhu(u32(s2) + 2);
    v0 = sx32(u32(v0) + 0x187);
    a0 = sx32(u32(a1) + u32(a0));
    v1 = v1 ^ a0;
    v0 = v0 ^ v1;
    sh(u32(s2) + 0xa, u32(v0));
    v0 = lhu(u32(s2) + 0x176);
    a1 = lhu(u32(s2) + 0x16c);
    a0 = lhu(u32(s2) + 8);
    v1 = lhu(u32(s2) + 0x170);
    v0 = sx32(u32(v0) + 0x3d6);
    a0 = sx32(u32(a1) + u32(a0));
    v1 = v1 ^ a0;
    v0 = v0 ^ v1;
    sh(u32(s2) + 6, u32(v0));
    v0 = lhu(u32(s2) + 0x172);
    a1 = lhu(u32(s2) + 0x174);
    a0 = lhu(u32(s2) + 8);
    v1 = lhu(u32(s2) + 0x16e);
    v0 = sx32(u32(v0) + 0x3d6);
    a0 = sx32(u32(a1) + u32(a0));
    v1 = v1 ^ a0;
    v0 = v0 ^ v1;
    sh(u32(s2) + 0xc, u32(v0));
    v0 = lhu(u32(s2) + 0xe);
    a1 = lhu(u32(s2) + 0x17e);
    a0 = lhu(u32(s2) + 0x182);
    v1 = lhu(u32(s2) + 0x180);
    v0 = sx32(u32(v0) + 0x652);
    a0 = sx32(u32(a1) + u32(a0));
    v1 = v1 ^ a0;
    v0 = v0 ^ v1;
    sh(u32(s2) + 0x10, u32(v0));
    v0 = lhu(u32(s2) + 0xe);
    a1 = lhu(u32(s2) + 0x17c);
    a0 = lhu(u32(s2) + 0x178);
    v1 = lhu(u32(s2) + 0x17a);
    v0 = sx32(u32(v0) + 0x652);
    a0 = sx32(u32(a1) + u32(a0));
    v1 = v1 ^ a0;
    v0 = v0 ^ v1;
    sh(u32(s2) + 0x12, u32(v0));
    if(call.guest(0x10c040,0x3c9adc))return;
L_3c9adc:;
    v0 = 0x4e990000;
    v1 = 0x70000;
    v0 = 0x4e99ed1e;
    a0 = 0x73d01;
    fu[1] = u32(v0);
    t1 = sx32(u32(s2) + 0x184);
    t0 = 12;
    fu[0] = bozo::fmul(ctx, fu[1], fu[0]);
    v0 = 0x180000;
    v1 = 0x18c58b;
    fu[0] = bozo::ps2f::toInt(fu[0]);
    v0 = sx32(fu[0]);
    sw(u32(s2) + 0x130, u32(v0));
    a3 = lw(u32(s2) + 0x130);
    a2 = 0;
    goto L_3c9b40;
L_3c9b20:;
    a1 = lhu(u32(t1));
    v0 = bozo::mult(ctx->hi, ctx->lo, u32(a3), u32(a0));
    a2 = sx32(u32(a2) + 1);
    v0 = sx32(u32(v0) + u32(v1));
    a1 = sx32(u32(a1) << 3);
    v0 = sx32(u32(v0) >> 1);
    a3 = sx32(u32(a1) + u32(v0));
    t1 = sx32(u32(t1) + 2);
L_3c9b40:;
    v0 = s64(a2) < s64(t0) ? 1u : 0u;
    if(v0 != 0){if(call.checkpoint(32,0x3c9b20)){call.left=true;return;} goto L_3c9b20;}
    sw(u32(s2) + 0x128, u32(a3));
    if(call.guest(0x10c740,0x3c9b54))return;   // operator new (record)
L_3c9b54:;
    sw(u32(s2) + 0x14, u32(v0));
    t1 = sx32(u32(s2) + 0x19e);
    a3 = lw(u32(s2) + 0x14);
    v0 = 0x40000;
    t0 = 0x10;
    a2 = 0;
    a0 = 0xefb9;
    v1 = 0x44565;
    goto L_3c9b98;
L_3c9b78:;
    a1 = lbu(u32(t1));
    v0 = bozo::mult(ctx->hi, ctx->lo, u32(a3), u32(a0));
    a2 = sx32(u32(a2) + 1);
    v0 = sx32(u32(v0) + u32(v1));
    a1 = sx32(u32(a1) << 7);
    v0 = sx32(u32(v0) >> 1);
    a3 = sx32(u32(a1) + u32(v0));
    t1 = sx32(u32(t1) + 1);
L_3c9b98:;
    v0 = s64(a2) < s64(t0) ? 1u : 0u;
    if(v0 != 0){if(call.checkpoint(32,0x3c9b78)){call.left=true;return;} goto L_3c9b78;}
    sw(u32(s2) + 0x164, u32(a3));
    if(call.guest(0x10c040,0x3c9bac))return;
L_3c9bac:;
    v0 = 0x4f000000;
    fu[1] = u32(v0);
    bozo::fcompare(ctx, bozo::ps2f::le(fu[1], fu[0]));
    if(!(bozo::fcond(ctx))){
        fu[0] = bozo::ps2f::toInt(fu[0]);
        v1 = sx32(fu[0]);
        sw(u32(s2) + 0x18, u32(v1));
    }else{
        fu[0] = bozo::fsub(ctx, fu[0], fu[1]);
        v0 = 0xffffffff80000000ull;
        fu[0] = bozo::ps2f::toInt(fu[0]);
        v1 = sx32(fu[0]);
        v1 = v1 | v0;
        sw(u32(s2) + 0x18, u32(v1));
    }
    v0 = 0x40000;
    a3 = lw(u32(s2) + 0x18);
    t1 = sx32(u32(s2) + 0x1ae);
    t0 = 0x10;
    a2 = 0;
    a0 = 0xefb9;
    v1 = 0x44565;
    goto L_3c9c30;
L_3c9c10:;
    a1 = lbu(u32(t1));
    v0 = bozo::mult(ctx->hi, ctx->lo, u32(a3), u32(a0));
    a2 = sx32(u32(a2) + 1);
    v0 = sx32(u32(v0) + u32(v1));
    a1 = sx32(u32(a1) << 7);
    v0 = sx32(u32(v0) >> 1);
    a3 = sx32(u32(a1) + u32(v0));
    t1 = sx32(u32(t1) + 1);
L_3c9c30:;
    v0 = s64(a2) < s64(t0) ? 1u : 0u;
    if(v0 != 0){if(call.checkpoint(32,0x3c9c10)){call.left=true;return;} goto L_3c9c10;}
    sw(u32(s2) + 0x14c, u32(a3));
    if(call.guest(0x10c040,0x3c9c44))return;
L_3c9c44:;
    v0 = 0x4e810000;
    t0 = sx32(u32(s2) + 0x1c);
    v0 = 0x4e81d65b;
    a3 = 0x32;
    fu[1] = u32(v0);
    fu[0] = bozo::fmul(ctx, fu[1], fu[0]);
    v0 = 0x180000;
    v1 = 0x184d27;
    fu[0] = bozo::ps2f::toInt(fu[0]);
    v0 = sx32(fu[0]);
    sw(u32(s2) + 0x160, u32(v0));
    a2 = lw(u32(s2) + 0x160);
    a1 = 0;
    goto L_3c9ca8;
L_3c9c88:;
    a0 = lw(u32(t0));
    v0 = bozo::mult(ctx->hi, ctx->lo, u32(a2), u32(v1));
    a1 = sx32(u32(a1) + 1);
    v0 = sx32(u32(v0) + 0xe31);
    v0 = sx32(u32(v0) >> 1);
    t0 = sx32(u32(t0) + 4);
    a2 = sx32(u32(a0) + u32(v0));
L_3c9ca8:;
    v0 = s64(a1) < s64(a3) ? 1u : 0u;
    if(v0 != 0){if(call.checkpoint(32,0x3c9c88)){call.left=true;return;} goto L_3c9c88;}
    sw(u32(s2) + 0x150, u32(a2));
    v0 = 0x80000;
    a0 = 0x887a5;
    a1 = lhu(u32(s2) + 0x1c0);
    v0 = lhu(u32(s2) + 0x1c2);
    v1 = lw(u32(s2) + 0xf0);
    a1 = sx32(u32(a1) + 0x36c2);
    v0 = sx32(u32(v0) + 0x16b7);
    v1 = a1 ^ v1;
    v0 = v0 ^ v1;
    sw(u32(s2) + 0x168, u32(v0));
    if(call.guest(0x10c210,0x3c9ce4))return;   // random below
L_3c9ce4:;
    s1 = sx32(0 - u32(v0));
    a0 = s2;
    v0 = 0x61a00000;
    a1 = s1;
    v0 = 0x61a057e8;
    s0 = 0;
    sw(u32(s2) + 0x12c, u32(v0));
    if(call.direct(0x3cc730,0x3c9d04))return;
L_3c9d04:;
    a0 = s2;
    a1 = s1;
    if(call.direct(0x3c5120,0x3c9d10))return;
L_3c9d10:;
    a0 = s2;
    a1 = 0;
    if(call.direct(0x3cc680,0x3c9d1c))return;
L_3c9d1c:;
    a0 = s2;
    a1 = s1;
    if(call.direct(0x3cc4b0,0x3c9d28))return;
L_3c9d28:;
    a0 = s2;
    a1 = 0;
    if(call.direct(0x3c4c90,0x3c9d34))return;
L_3c9d34:;
    a0 = s2;
    a1 = 0;
    if(call.direct(0x3cc400,0x3c9d40))return;
L_3c9d40:;
    a0 = s2;
    a1 = 0;
    if(call.direct(0x3cc230,0x3c9d4c))return;
L_3c9d4c:;
    a0 = s2;
    a1 = 0;
    if(call.direct(0x3c5000,0x3c9d58))return;
L_3c9d58:;
    a0 = s2;
    a1 = 0;
    if(call.direct(0x3cc180,0x3c9d64))return;
L_3c9d64:;
    a0 = s2;
    a1 = -248;
    if(call.direct(0x3cbfc0,0x3c9d70))return;
L_3c9d70:;
    a0 = 0x238;
    if(call.guest(0x10c210,0x3c9d78))return;   // random below
L_3c9d78:;
    a1 = sx32(0 - u32(v0));
    a0 = s2;
    if(call.direct(0x3c4dc0,0x3c9d84))return;
L_3c9d84:;
    a0 = s2;
    a1 = 0;
    if(call.direct(0x3cbf00,0x3c9d90))return;
L_3c9d90:;
    a0 = s2;
    a1 = s1;
    if(call.direct(0x3cbd40,0x3c9d9c))return;
L_3c9d9c:;
    a0 = s2;
    a1 = s1;
    if(call.direct(0x3c4ee0,0x3c9da8))return;
L_3c9da8:;
    a1 = s1;
    a0 = s2;
    if(call.direct(0x3cbc80,0x3c9db4))return;
L_3c9db4:;
    if(call.guest(0x10c040,0x3c9dbc))return;
L_3c9dbc:;
    v0 = 0xffffffffc88e0000ull;
    a0 = s2;
    v0 = 0xffffffffc88e7b77ull;
    fu[1] = u32(v0);
    fu[0] = bozo::fmul(ctx, fu[1], fu[0]);
    fu[0] = bozo::ps2f::toInt(fu[0]);
    s1 = sx32(fu[0]);
    a1 = s1;
    if(call.direct(0x3cbac0,0x3c9de4))return;
L_3c9de4:;
    a0 = s2;
    a1 = 0;
    if(call.direct(0x3c4b70,0x3c9df0))return;
L_3c9df0:;
    a0 = s2;
    a1 = -20211;
    if(call.direct(0x3cba00,0x3c9dfc))return;
L_3c9dfc:;
    a0 = s2;
    a1 = -35;
    if(call.direct(0x3cb940,0x3c9e08))return;
L_3c9e08:;
    a0 = s2;
    a1 = s1;
    if(call.direct(0x3cb880,0x3c9e14))return;
L_3c9e14:;
    a0 = s2;
    a1 = 0;
    if(call.direct(0x3cb7d0,0x3c9e20))return;
L_3c9e20:;
    a0 = s2;
    a1 = 0;
    if(call.direct(0x3cb720,0x3c9e2c))return;
L_3c9e2c:;
    if(call.guest(0x10c040,0x3c9e34))return;
L_3c9e34:;
    v0 = 0xffffffffc5c00000ull;
    v0 = 0xffffffffc5c08066ull;
    fu[1] = u32(v0);
    fu[0] = bozo::fmul(ctx, fu[1], fu[0]);
    fu[0] = bozo::ps2f::toInt(fu[0]);
    a1 = sx32(fu[0]);
    a0 = s2;
    if(call.direct(0x3cb670,0x3c9e58))return;
L_3c9e58:;
    a0 = s2;
    a1 = 0;
    a2 = 0;
    if(call.direct(0x3cb500,0x3c9e68))return;
L_3c9e68:;
    a0 = s2;
    a1 = 1;
    a2 = 0;
    if(call.direct(0x3cb500,0x3c9e78))return;
L_3c9e78:;
    a0 = s2;
    a1 = 2;
    a2 = 0;
    if(call.direct(0x3cb500,0x3c9e88))return;
L_3c9e88:;
    a0 = s2;
    a1 = 3;
    a2 = 0;
    if(call.direct(0x3cb500,0x3c9e98))return;
L_3c9e98:;
    a0 = s2;
    a1 = 4;
    a2 = 0;
    if(call.direct(0x3cb500,0x3c9ea8))return;
L_3c9ea8:;
    a0 = s2;
    a1 = 5;
    a2 = 0;
    if(call.direct(0x3cb500,0x3c9eb8))return;
L_3c9eb8:;
    a0 = s2;
    a1 = 0;
    a2 = 0;
    if(call.direct(0x3cb3a0,0x3c9ec8))return;
L_3c9ec8:;
    a0 = s2;
    a1 = 1;
    a2 = 0;
    if(call.direct(0x3cb3a0,0x3c9ed8))return;
L_3c9ed8:;
    a0 = s2;
    a1 = 2;
    a2 = 0;
    if(call.direct(0x3cb3a0,0x3c9ee8))return;
L_3c9ee8:;
    a0 = s2;
    a1 = 3;
    a2 = 0;
    if(call.direct(0x3cb3a0,0x3c9ef8))return;
L_3c9ef8:;
    a0 = s2;
    a1 = 4;
    a2 = 0;
    if(call.direct(0x3cb3a0,0x3c9f08))return;
L_3c9f08:;
    a0 = s2;
    a1 = 5;
    a2 = 0;
    if(call.direct(0x3cb3a0,0x3c9f18))return;
L_3c9f18:;
    a0 = s2;
    a1 = 0;
    a2 = s1;
    if(call.direct(0x3cb240,0x3c9f28))return;
L_3c9f28:;
    a0 = s2;
    a1 = 1;
    a2 = s1;
    if(call.direct(0x3cb240,0x3c9f38))return;
L_3c9f38:;
    a0 = s2;
    a1 = 2;
    a2 = 0;
    if(call.direct(0x3cb240,0x3c9f48))return;
L_3c9f48:;
    a0 = s2;
    a1 = 3;
    a2 = 0;
    if(call.direct(0x3cb240,0x3c9f58))return;
L_3c9f58:;
    a0 = s2;
    a1 = 4;
    a2 = -682;
    if(call.direct(0x3cb240,0x3c9f68))return;
L_3c9f68:;
    a0 = s2;
    a1 = 5;
    a2 = 0;
    if(call.direct(0x3cb240,0x3c9f78))return;
L_3c9f78:;
    a0 = 0x7d6;
    if(call.guest(0x10c210,0x3c9f80))return;   // random below
L_3c9f80:;
    a2 = sx32(0 - u32(v0));
    a0 = s2;
    a1 = 6;
    if(call.direct(0x3cb240,0x3c9f90))return;
L_3c9f90:;
    a0 = s2;
    a1 = 7;
    a2 = 0;
    if(call.direct(0x3cb240,0x3c9fa0))return;
L_3c9fa0:;
    a0 = s2;
    a1 = 8;
    a2 = s1;
    if(call.direct(0x3cb240,0x3c9fb0))return;
L_3c9fb0:;
    a0 = s2;
    a1 = 9;
    a2 = s1;
    if(call.direct(0x3cb240,0x3c9fc0))return;
L_3c9fc0:;
    a0 = s2;
    a1 = 10;
    a2 = -6188;
    if(call.direct(0x3cb240,0x3c9fd0))return;
L_3c9fd0:;
    v0 = 0xfffffffffffe0000ull;
    a0 = s2;
    a1 = 11;
    a2 = 0xfffffffffffe7751ull;
    if(call.direct(0x3cb240,0x3c9fe4))return;
L_3c9fe4:;
    a0 = s2;
    a1 = 0;
    if(call.direct(0x3cb210,0x3c9ff0))return;
L_3c9ff0:;
    a0 = s2;
    a1 = 0;
    if(call.direct(0x3cb1b0,0x3c9ffc))return;
L_3c9ffc:;
    a0 = s2;
    a1 = 0;
    if(call.direct(0x3cb1a0,0x3ca008))return;
L_3ca008:;
    s3 = 0;
    goto L_3ca028;
L_3ca010:;
    a0 = s2;
    a1 = s3;
    a2 = s1;
    a3 = 0;
    if(call.direct(0x3caf40,0x3ca024))return;
L_3ca024:;
    s3 = sx32(u32(s3) + 1);
L_3ca028:;
    v0 = s64(s3) < 16ll ? 1u : 0u;
    if(v0 != 0){if(call.checkpoint(32,0x3ca010)){call.left=true;return;} goto L_3ca010;}
    s1 = 1;
    goto L_3ca058;
L_3ca040:;
    a0 = s2;
    a1 = s1;
    a2 = s0;
    if(call.direct(0x3cadf0,0x3ca050))return;
L_3ca050:;
    s1 = sx32(u32(s1) + 1);
L_3ca058:;
    v0 = s64(s1) < 199ll ? 1u : 0u;
    a0 = s5;
    if(v0 != 0){if(call.checkpoint(32,0x3ca040)){call.left=true;return;} goto L_3ca040;}
    sw(u32(s5) + 0x830, u32(s2));
    if(call.direct(0x3e4570,0x3ca06c))return;
L_3ca06c:;
    v1 = lw(u32(s5) + 0x818);
    s1 = v0 & 0xff;
    v0 = 0x5a6;
    a0 = lh(u32(v1));
    v1 = lw(u32(v1) + 0x1c);
    a0 = a0 ^ 0x3f97;
    v1 = v1 & 0x7fff;
    v1 = v1 ^ 0x3b9a;
    a1 = a0 ^ v1;
    s0 = 0;
    if(a1 != v0){
        v0 = 0x66660000;
        a0 = sx32(u32(a1) >> 31);
        v1 = 0x66666667;
        bozo::mult(ctx->hi, ctx->lo, u32(v1), u32(a1));
        v0 = 0x56e;
        v1 = ctx->hi;
        v1 = sx32(static_cast<uint32_t>(s32(v1) >> 2));
        a0 = sx32(u32(v1) + u32(a0));
        v1 = sx32(u32(a0) << 2);
        v1 = sx32(u32(v1) + u32(a0));
        v1 = sx32(u32(v1) << 1);
        if(v1 != v0) goto L_3ca0d8;
    }
    s0 = 1;
L_3ca0d8:;
    if(s0 == 0){
        v0 = lbu(u32(s5) + 0x1007);
        v0 = v0 & 1;
        a0 = 0xa40;
        if(v0 != 0) goto L_3ca1b8;
        a1 = 0;
        if(call.guest(0x100ab0,0x3ca0f8))return;   // operator new
    L_3ca0f8:;
        a0 = v0;
        if(v0 != 0){
            a1 = 1;
            if(call.direct(0x49a1b0,0x3ca108))return;
        }
    L_3ca108:;
        s2 = v0;
        if(s2 == 0) goto L_3ca1b8;
        t9 = lw(u32(s2));
        a1 = sx32(u32(s5) + 0x150);
        t9 = lw(u32(t9) + 0x20);
        a0 = s2;
        if(call.guest(u32(t9),0x3ca128))return;
    L_3ca128:;
        t9 = lw(u32(s5));
        t9 = lw(u32(t9) + 0x34);
        a0 = s5;
        if(call.guest(u32(t9),0x3ca138))return;
    L_3ca138:;
        t9 = lw(u32(s2));
        a1 = v0;
        t9 = lw(u32(t9) + 0x34);
        a0 = s2;
        if(call.guest(u32(t9),0x3ca14c))return;
    L_3ca14c:;
        a0 = s2;
        a1 = 0;
        if(call.direct(0x499c40,0x3ca158))return;
    L_3ca158:;
        sw(u32(s2) + 0xa10, u32(s5));
        t9 = lw(u32(s2));
        t9 = lw(u32(t9) + 0x130);
        a0 = s2;
        if(call.guest(u32(t9),0x3ca16c))return;
    L_3ca16c:;
        at = 0x360000;
        if(v0 != 0){
            a1 = s2;
            a0 = lw(0x35ddf8);   // the scene
            t9 = lw(u32(a0) + 0x10);
            t9 = lw(u32(t9) + 0x24);
            a2 = -1;
            if(call.guest(u32(t9),0x3ca18c))return;
        L_3ca18c:;
            sw(u32(s5) + 0x87c, u32(s2));
            goto L_3ca1b8;
        }
        if(s2 == 0) goto L_3ca1b8;
        t9 = lw(u32(s2));
        a0 = s2;
        t9 = lw(u32(t9) + 8);
        a1 = 1;
        if(call.guest(u32(t9),0x3ca1b4))return;
    L_3ca1b4:;
    }
L_3ca1b8:;
    if(s0 == 0){
        a0 = 0xb00;
        if(s1 == 0) goto L_3ca2b0;
        a1 = 0;
        if(call.guest(0x100ab0,0x3ca1d0))return;   // operator new
    L_3ca1d0:;
        a0 = v0;
        if(v0 != 0){
            if(call.direct(0x499be0,0x3ca1e0))return;
        }
    L_3ca1e0:;
        s0 = v0;
        if(s0 == 0) goto L_3ca2b0;
        t9 = lw(u32(s0));
        a1 = sx32(u32(s5) + 0x150);
        t9 = lw(u32(t9) + 0x20);
        a0 = s0;
        if(call.guest(u32(t9),0x3ca200))return;
    L_3ca200:;
        t9 = lw(u32(s5));
        t9 = lw(u32(t9) + 0x34);
        a0 = s5;
        if(call.guest(u32(t9),0x3ca210))return;
    L_3ca210:;
        t9 = lw(u32(s0));
        a1 = v0;
        t9 = lw(u32(t9) + 0x34);
        a0 = s0;
        if(call.guest(u32(t9),0x3ca224))return;
    L_3ca224:;
        a0 = s0;
        a1 = 0;
        if(call.direct(0x499c40,0x3ca230))return;
    L_3ca230:;
        sw(u32(s0) + 0xa10, u32(s5));
        v0 = lbu(u32(s5) + 0x1007);
        v0 = v0 & 1;
        sb(u32(s0) + 0xaf4, u32(v0));
        if(v0 != 0){
            v0 = 0x4802;
            sh(u32(s0) + 0x6c, u32(v0));
        }else{
            v0 = 0x4801;
            sh(u32(s0) + 0x6c, u32(v0));
        }
        t9 = lw(u32(s0));
        t9 = lw(u32(t9) + 0x130);
        a0 = s0;
        if(call.guest(u32(t9),0x3ca268))return;
    L_3ca268:;
        at = 0x360000;
        if(v0 != 0){
            a1 = s0;
            a0 = lw(0x35ddf8);   // the scene
            t9 = lw(u32(a0) + 0x10);
            t9 = lw(u32(t9) + 0x24);
            a2 = -1;
            if(call.guest(u32(t9),0x3ca288))return;
        L_3ca288:;
            sw(u32(s5) + 0x880, u32(s0));
            goto L_3ca2b0;
        }
        if(s0 == 0) goto L_3ca2b0;
        t9 = lw(u32(s0));
        a0 = s0;
        t9 = lw(u32(t9) + 8);
        a1 = 1;
        if(call.guest(u32(t9),0x3ca2ac))return;
    L_3ca2ac:;
    }
L_3ca2b0:;
    a0 = sx32(u32(sp) + 0x170);
    a1 = 0x8500;
    a2 = -1;
    a3 = 0;
    if(call.guest(0x366810,0x3ca2c4))return;
L_3ca2c4:;
    a0 = sx32(u32(sp) + 0x170);
    a1 = v0;
    if(call.guest(0x366990,0x3ca2d0))return;
L_3ca2d0:;
    a1 = v0;
    a0 = s5;
    if(call.direct(0x3c66f0,0x3ca2dc))return;
L_3ca2dc:;
    fu[0] = lwu(u32(s5) + 0x3e8);
    v1 = 1;
    v0 = 0xfff;
    a0 = sx32(u32(sp) + 0x170);
    a1 = 0x3000;
    a2 = -1;
    a3 = 0;
    sw(u32(s5) + 0xfa0, fu[0]);
    sw(u32(s5) + 0xfa4, 0);
    sw(u32(s5) + 0xfa8, 0);
    sb(u32(s5) + 0xfac, u32(v1));
    sh(u32(s5) + 0xfae, u32(v0));
    if(call.guest(0x366810,0x3ca310))return;
L_3ca310:;
    s2 = v0;
    a0 = sx32(u32(sp) + 0x170);
    a1 = s2;
    if(call.guest(0x3668b0,0x3ca320))return;
L_3ca320:;
    s1 = v0;
    a1 = 0;
    a0 = sx32(u32(s1) + 0x115);
    if(call.guest(0x100af0,0x3ca330))return;   // operator new (list)
L_3ca330:;
    s0 = v0;
    a0 = 0;
    if(call.guest(0x137460,0x3ca33c))return;   // the data cache's flush
L_3ca33c:;
    a1 = s2;
    a0 = sx32(u32(sp) + 0x170);
    if(call.guest(0x366990,0x3ca348))return;
L_3ca348:;
    sw(u32(s5) + 0x824, u32(v0));
    v1 = sx32(u32(s0) + 0x7f);
    sw(u32(s5) + 0x828, u32(s0));
    v0 = -128;
    a1 = lw(u32(s5) + 0x824);
    a2 = s1;
    a0 = v1 & v0;
    if(call.guest(0x132c88,0x3ca368))return;
L_3ca368:;
    a0 = s5;
    if(call.direct(0x3fd520,0x3ca370))return;
L_3ca370:;
    v0 = lhu(u32(sp) + 0x18a);
    s2 = -1;
    s4 = 0;
    s1 = 0;
    s6 = -1;
    s7 = -1;
    fp = 0;
    sb(u32(sp) + 0xb0, 0);
    s0 = 0;
    v0 = v0 << 48;
    s3 = v0 >> 49;
    goto L_3ca4f8;
L_3ca3a0:;
    a0 = sx32(u32(sp) + 0x170);
    a1 = s0;
    if(call.guest(0x366930,0x3ca3ac))return;
L_3ca3ac:;
    a0 = v0 & 0xff00;
    v1 = 0x2100;
    {const bool c=a0 != v1; a0 = v0 & 0xff;
        if(!c){
            v1 = 6;
            s4 = sx32(u32(s4) + 1);
            if(a0 == v1){
                v1 = 1;
                sb(u32(s5) + 0xb4, u32(v1));
            }else{
                v1 = 0x4e;
                if(a0 == v1){
                    fp = 1;
                    goto L_3ca400;
                }
                v1 = 0x4f;
                {const bool c=a0 != v1; v1 = 1; if(c){goto L_3ca400;}}
                sb(u32(sp) + 0xb0, u32(v1));
            }
        L_3ca400:;
            v1 = 0x10000;
            v0 = v0 & v1;
            if(v0 == 0) goto L_3ca4f0;
            a0 = lbu(u32(s5) + 0x1008);
            v0 = -65;
            v1 = 0x40;
            v0 = a0 & v0;
            v0 = v0 | v1;
            sb(u32(s5) + 0x1008, u32(v0));
            goto L_3ca4f0;
        }
    }
    v1 = 0x8100;
    if(v0 == v1){
        s2 = s0;
    }else{
        v1 = 0x8200;
        if(v0 == v1){
            s6 = s0;
            goto L_3ca4f0;
        }
        v1 = 0x8300;
        if(v0 == v1){
            s7 = s0;
            goto L_3ca4f0;
        }
        v1 = 0x5c00;
        a0 = sx32(u32(sp) + 0x170);
        if(v0 == v1){
            a1 = s0;
            if(call.guest(0x366990,0x3ca48c))return;
        L_3ca48c:;
            v1 = sx32(u32(s1) << 2);
            v1 = sx32(u32(v1) + u32(s5));
            s1 = sx32(u32(s1) + 1);
            sw(u32(v1) + 0x848, u32(v0));
            goto L_3ca4f0;
        }
        v1 = 0x8600;
        a0 = sx32(u32(sp) + 0x170);
        if(v0 != v1) goto L_3ca4f0;
        a1 = s0;
        if(call.guest(0x366990,0x3ca4b4))return;
    L_3ca4b4:;
        if(v0 == 0) goto L_3ca4f0;
        v1 = lw(u32(v0));
        at = s64(v1) < 13ll ? 1u : 0u;
        if(s64(v1) > 0){
            if(at != 0) goto L_3ca4e0;
        }
        sw(u32(s5) + 0x2fc, 0);
        sw(u32(s5) + 0x844, 0);
        goto L_3ca4f0;
    L_3ca4e0:;
        sw(u32(s5) + 0x2fc, u32(v1));
        v0 = sx32(u32(v0) + 4);
        sw(u32(s5) + 0x844, u32(v0));
    }
L_3ca4f0:;
    s0 = sx32(u32(s0) + 1);
L_3ca4f8:;
    v0 = s64(s0) < s64(s3) ? 1u : 0u;
    v1 = 0;
    if(v0 != 0){if(call.checkpoint(32,0x3ca3a0)){call.left=true;return;} goto L_3ca3a0;}
    if(fp != 0){
        v0 = lbu(u32(sp) + 0xb0);
        if(v0 == 0) goto L_3ca520;
        v1 = 1;
    }
L_3ca520:;
    a2 = lbu(u32(s5) + 0x1008);
    v0 = v1 & 1;
    a1 = s2;
    v1 = sx32(u32(v0) << 7);
    a0 = sx32(u32(sp) + 0x170);
    v0 = -129;
    v0 = a2 & v0;
    v0 = v0 | v1;
    sb(u32(s5) + 0x1008, u32(v0));
    if(call.guest(0x366990,0x3ca548))return;
L_3ca548:;
    a1 = s6;
    s1 = v0;
    a0 = sx32(u32(sp) + 0x170);
    if(call.guest(0x366990,0x3ca558))return;
L_3ca558:;
    a1 = s7;
    s0 = v0;
    a0 = sx32(u32(sp) + 0x170);
    if(call.guest(0x366990,0x3ca568))return;
L_3ca568:;
    a1 = s1;
    a2 = s0;
    a3 = v0;
    a0 = s5;
    if(call.direct(0x3c8de0,0x3ca57c))return;
L_3ca57c:;
    a1 = sx32(u32(s4) + 4);
    a0 = s5;
    a2 = 0xb0;
    if(call.direct(0x4243b0,0x3ca58c))return;
L_3ca58c:;
    sb(u32(s5) + 0xca, u32(s4));
    s2 = 0;
    s4 = 0;
    goto L_3ca650;
L_3ca5a0:;
    a0 = sx32(u32(sp) + 0x170);
    a1 = s2;
    if(call.guest(0x366930,0x3ca5ac))return;
L_3ca5ac:;
    s1 = v0;
    v1 = v0 & 0xff00;
    v0 = 0x2100;
    s6 = 0;
    if(v1 == v0){
        s1 = s1 & 0xff;
        s0 = 0;
        goto L_3ca610;
    L_3ca5d0:;
        a0 = sx32(u32(sp) + 0x170);
        a1 = s0;
        if(call.guest(0x366930,0x3ca5dc))return;
    L_3ca5dc:;
        a0 = v0 & 0xff00;
        v1 = 0x2700;
        if(a0 == v1){
            v0 = v0 & 0xff;
            a1 = s0;
            if(s1 != v0) goto L_3ca608;
            a0 = sx32(u32(sp) + 0x170);
            if(call.guest(0x366990,0x3ca600))return;
        L_3ca600:;
            s6 = v0;
            goto L_3ca620;
        }
    L_3ca608:;
        s0 = sx32(u32(s0) + 1);
    L_3ca610:;
        v0 = s64(s0) < s64(s3) ? 1u : 0u;
        if(v0 != 0){if(call.checkpoint(32,0x3ca5d0)){call.left=true;return;} goto L_3ca5d0;}
    L_3ca620:;
        a0 = sx32(u32(sp) + 0x170);
        a1 = s2;
        if(call.guest(0x366990,0x3ca62c))return;
    L_3ca62c:;
        a1 = v0;
        a3 = s1;
        t0 = s6;
        a0 = s5;
        a2 = s4;
        if(call.direct(0x4241a0,0x3ca644))return;
    L_3ca644:;
        s4 = sx32(u32(s4) + 1);
    }
    s2 = sx32(u32(s2) + 1);
L_3ca650:;
    v0 = s64(s2) < s64(s3) ? 1u : 0u;
    if(v0 != 0){if(call.checkpoint(32,0x3ca5a0)){call.left=true;return;} goto L_3ca5a0;}
    s2 = lw(u32(s5) + 0x80);
    s1 = lw(u32(s5) + 0x8c);
    s0 = 0;
    goto L_3ca6a0;
L_3ca670:;
    a0 = 0x38;
    a1 = 0;
    if(call.guest(0x100af0,0x3ca67c))return;   // operator new (list)
L_3ca67c:;
    sw(u32(s2) + 4, u32(v0));
    a0 = 0x38;
    a1 = 0;
    if(call.guest(0x100af0,0x3ca68c))return;   // operator new (list)
L_3ca68c:;
    sw(u32(s2) + 8, u32(v0));
    s0 = sx32(u32(s0) + 1);
    v0 = 14;
    sw(u32(s2) + 0xc, u32(v0));
    s2 = sx32(u32(s2) + 0x1a0);
L_3ca6a0:;
    v0 = s64(s0) < s64(s1) ? 1u : 0u;
    if(v0 != 0){if(call.checkpoint(32,0x3ca670)){call.left=true;return;} goto L_3ca670;}
    s0 = 0;
    goto L_3ca6f0;
L_3ca6b8:;
    t9 = lw(u32(s5));
    v0 = 0x510000;
    v1 = sx32(u32(s0) << 1);
    v0 = 0x50e8a0;
    v0 = sx32(u32(v0) + u32(v1));
    a1 = lhu(u32(v0));
    t9 = lw(u32(t9) + 0x108);
    a0 = s5;
    if(call.guest(u32(t9),0x3ca6dc))return;
L_3ca6dc:;
    v1 = sx32(u32(s0) << 2);
    v1 = sx32(u32(v1) + u32(sp));
    s0 = sx32(u32(s0) + 1);
    sw(u32(v1) + 0xd0, u32(v0));
L_3ca6f0:;
    v0 = s0 < 0xe ? 1 : 0;
    if(v0 != 0){if(call.checkpoint(32,0x3ca6b8)){call.left=true;return;} goto L_3ca6b8;}
    a3 = lw(u32(s5) + 0x80);
    a2 = lw(u32(s5) + 0x8c);
    a1 = 0;
    goto L_3ca758;
L_3ca710:;
    a0 = lw(u32(a3) + 4);
    v1 = 0;
    if(a0 != 0){
        goto L_3ca740;
    L_3ca728:;
        v0 = sx32(u32(v1) << 2);
        v0 = sx32(u32(v0) + u32(sp));
        v1 = sx32(u32(v1) + 1);
        v0 = lw(u32(v0) + 0xd0);
        sw(u32(a0), u32(v0));
        a0 = sx32(u32(a0) + 4);
    L_3ca740:;
        v0 = lw(u32(a3) + 0xc);
        v0 = s64(v1) < s64(v0) ? 1u : 0u;
        if(v0 != 0){if(call.checkpoint(32,0x3ca728)){call.left=true;return;} goto L_3ca728;}
    }
    a1 = sx32(u32(a1) + 1);
    a3 = sx32(u32(a3) + 0x1a0);
L_3ca758:;
    v0 = s64(a1) < s64(a2) ? 1u : 0u;
    a0 = s5;
    if(v0 != 0){if(call.checkpoint(32,0x3ca710)){call.left=true;return;} goto L_3ca710;}
    if(call.direct(0x3c5b90,0x3ca76c))return;
L_3ca76c:;
    t9 = lw(u32(s5));
    a1 = 1;
    fu[12] = 0;
    a0 = s5;
    a3 = 0;
    t9 = lw(u32(t9) + 0x44);
    a2 = 1;
    if(call.guest(u32(t9),0x3ca78c))return;
L_3ca78c:;
    s4 = lw(u32(s5) + 0x48);
    v1 = sx32(u32(sp) + 0x160);
    s3 = 0;
    s2 = 0;
    v0 = lw(u32(s4) + 0x20);
    s6 = lw(u32(v0) + 4);
    if (!call.native(0x3ca7a4)) { call.storeQuad(u32(v1), &ctx->vu0_vf[0]); }
    s1 = 0;
    goto L_3ca878;
L_3ca7b0:;
    v0 = lw(u32(s4) + 0x18);
    v1 = sx32(u32(s1) << 4);
    a0 = sx32(u32(v0) + u32(v1));
    v0 = lbu(u32(a0));
    if(v0 == 0){
        v1 = lw(u32(a0) + 0xc);
        v0 = 10;
        v1 = lbu(u32(v1) + 0xf);
        at = s64(s3) < 12ll ? 1u : 0u;
        if(v1 == v0){
            if(at == 0) goto L_3ca870;
            s0 = lw(u32(a0) + 8);
            if(s0 == 0) goto L_3ca870;
            a0 = lw(u32(s0) + 0x3e4);
            if(a0 != 0){
                t9 = lw(u32(a0));
                t9 = lw(u32(t9) + 0x20);
                a1 = sx32(u32(sp) + 0x160);
                if(call.guest(u32(t9),0x3ca80c))return;
            L_3ca80c:;
            }
            v0 = sx32(u32(s3) << 2);
            v0 = sx32(u32(v0) + u32(sp));
            s3 = sx32(u32(s3) + 1);
            sw(u32(v0) + 0x130, u32(s0));
            goto L_3ca870;
        }
        v0 = 2;
        {const bool c=v1 == v0; v0 = 0x22;
            if(!c){
                if(v1 != v0) goto L_3ca870;
            }
        }
        at = s64(s2) < 5ll ? 1u : 0u;
        if(at == 0) goto L_3ca870;
        a0 = lw(u32(s4) + 0x18);
        v0 = sx32(u32(s2) << 2);
        v1 = sx32(u32(s1) << 4);
        v0 = sx32(u32(v0) + u32(sp));
        s2 = sx32(u32(s2) + 1);
        v1 = sx32(u32(v1) + u32(a0));
        v1 = lw(u32(v1) + 8);
        sw(u32(v0) + 0x110, u32(v1));
    }
L_3ca870:;
    s1 = sx32(u32(s1) + 1);
L_3ca878:;
    v0 = s64(s1) < s64(s6) ? 1u : 0u;
    if(v0 != 0){if(call.checkpoint(32,0x3ca7b0)){call.left=true;return;} goto L_3ca7b0;}
    a0 = sx32(u32(s3) << 2);
    if(s3 != 0){
        a1 = 0;
        if(call.guest(0x100af0,0x3ca894))return;   // operator new (list)
    L_3ca894:;
        sw(u32(s5) + 0x360, u32(v0));
        a1 = 0;
        a0 = lw(u32(s5) + 0x350);
        v0 = s3 & 0xf;
        v1 = sx32(u32(v0) << 14);
        v0 = 0xfffffffffffc0000ull;
        v0 = 0xfffffffffffc3fffull;
        v0 = a0 & v0;
        v0 = v0 | v1;
        sw(u32(s5) + 0x350, u32(v0));
        goto L_3ca8e0;
    L_3ca8c0:;
        a0 = sx32(u32(a1) << 2);
        v1 = sx32(u32(a0) + u32(sp));
        v0 = lw(u32(s5) + 0x360);
        v1 = lw(u32(v1) + 0x130);
        a1 = sx32(u32(a1) + 1);
        v0 = sx32(u32(v0) + u32(a0));
        sw(u32(v0), u32(v1));
    L_3ca8e0:;
        v0 = s64(a1) < s64(s3) ? 1u : 0u;
        if(v0 != 0){if(call.checkpoint(32,0x3ca8c0)){call.left=true;return;} goto L_3ca8c0;}
    }
    a0 = sx32(u32(s2) << 2);
    if(s2 != 0){
        a1 = 0;
        if(call.guest(0x100af0,0x3ca900))return;   // operator new (list)
    L_3ca900:;
        sw(u32(s5) + 0x364, u32(v0));
        a0 = sx32(u32(s2) << 2);
        a1 = 0;
        if(call.guest(0x100af0,0x3ca910))return;   // operator new (list)
    L_3ca910:;
        sw(u32(s5) + 0x370, u32(v0));
        a2 = 0;
        a0 = lbu(u32(s5) + 0x352);
        v0 = s2 & 7;
        v1 = sx32(u32(v0) << 2);
        v0 = -29;
        v0 = a0 & v0;
        v0 = v0 | v1;
        sb(u32(s5) + 0x352, u32(v0));
        goto L_3ca988;
    L_3ca938:;
        a1 = sx32(u32(a2) << 2);
        a0 = sx32(u32(a1) + u32(sp));
        v0 = lw(u32(s5) + 0x364);
        v1 = lw(u32(a0) + 0x110);
        v0 = sx32(u32(v0) + u32(a1));
        sw(u32(v0), u32(v1));
        v1 = lw(u32(a0) + 0x110);
        v0 = lbu(u32(v1) + 0x2a2);
        if(v0 != 0){
            fu[0] = lwu(u32(v1) + 0x2b4);
        }else{
            fu[0] = lwu(u32(v1) + 0x22c);
        }
        v0 = lw(u32(s5) + 0x370);
        v1 = sx32(u32(a2) << 2);
        a2 = sx32(u32(a2) + 1);
        v0 = sx32(u32(v0) + u32(v1));
        sw(u32(v0), fu[0]);
    L_3ca988:;
        v0 = s64(a2) < s64(s2) ? 1u : 0u;
        if(v0 != 0){if(call.checkpoint(32,0x3ca938)){call.left=true;return;} goto L_3ca938;}
    }
    at = 0x370000;
    v0 = lw(0x36d880);   // the battle system
    fu[0] = lwu(u32(s5) + 0x3e4);
    fu[1] = lwu(u32(v0) + 0x40);
    bozo::fcompare(ctx, bozo::ps2f::le(fu[0], fu[1]));
    if(!(bozo::fcond(ctx))){
        sw(u32(v0) + 0x40, fu[0]);
    }
    a0 = lw(u32(s5) + 0x334);
    v1 = lw(u32(s5) + 0x840);
    a2 = 0;
    v0 = lw(u32(s5) + 0xa28);
    a1 = lw(u32(s5) + 0x3d4);
    v1 = a0 ^ v1;
    v0 = sx32(u32(v0) + u32(v1));
    a2 = 0x2477;
    v0 = s64(a2) < 9335ll ? 1u : 0u;
    v1 = 0x2477;
    v0 = v0 & 0xff;
    a0 = 0x9687;
    if (v0 != 0) a2 = v1;
    a1 = 0;
    v0 = 0x9688;
    v1 = s64(a2) < s64(v0) ? 1u : 0u;
    v1 = v1 & 0xff;
    v0 = 0x27000000;
    if (v1 == 0) a2 = a0;
    v0 = 0x27009ce5;
    a2 = sx32(u32(a2) - 0x2477);
    v0 = a2 ^ v0;
    sw(u32(s5) + 0x334, u32(v0));
    a0 = lw(u32(s5) + 0x334);
    v1 = lw(u32(s5) + 0x840);
    v0 = lw(u32(s5) + 0xa28);
    v1 = a0 ^ v1;
    v0 = sx32(u32(v0) + u32(v1));
    sw(u32(s5) + 0x3d4, u32(v0));
    goto L_3caa50;
L_3caa38:;
    v0 = sx32(u32(a1) << 2);
    v0 = sx32(u32(v0) + u32(s5));
    v0 = lw(u32(v0) + 0x888);
    if(v0 != 0) goto L_3caa60;
    a1 = sx32(u32(a1) + 1);
L_3caa50:;
    v0 = s64(a1) < 16ll ? 1u : 0u;
    if(v0 != 0){if(call.checkpoint(32,0x3caa38)){call.left=true;return;} goto L_3caa38;}
L_3caa60:;
    at = s64(a1) < 16ll ? 1u : 0u;
    if(at != 0){
        a1 = sx32(u32(a1) + 1);
        a0 = s5;
        a2 = 0;
        if(call.direct(0x407550,0x3caa7c))return;
    L_3caa7c:;
    }
    a0 = s5;
    if(call.direct(0x3e7740,0x3caa88))return;
L_3caa88:;
    a1 = sx32(u32(s5) + 0xe20);
    a0 = 6;
    v1 = 0;
    goto L_3caaa8;
L_3caa98:;
    sw(u32(a1) + 0x30, 0);
    a1 = sx32(u32(a1) + 0x40);
    v1 = sx32(u32(v1) + 1);
L_3caaa8:;
    v0 = s64(v1) < s64(a0) ? 1u : 0u;
    if(v0 != 0){if(call.checkpoint(32,0x3caa98)){call.left=true;return;} goto L_3caa98;}
    v0 = lw(u32(s5) + 0x8c8);
    a0 = s5;
    v0 = lw(u32(v0));
    a1 = sx32(u32(v0) + 0x30);
    if(call.direct(0x407420,0x3caacc))return;
L_3caacc:;
    a0 = 0x250;
    a1 = 0;
    if(call.guest(0x100ab0,0x3caad8))return;   // operator new
L_3caad8:;
    a0 = v0;
    if(v0 != 0){
        if(call.direct(0x4f2540,0x3caae8))return;
    }
L_3caae8:;
    sw(u32(s5) + 0xa34, u32(v0));
    t9 = lw(u32(s5));
    a0 = s5;
    t9 = lw(u32(t9) + 0x38);
    a1 = 0;
    if(call.guest(u32(t9),0x3cab00))return;
L_3cab00:;
    v0 = lb(u32(s5) + 0xc4);
    at = s64(v0) < 4ll ? 1u : 0u;
    if(at != 0){
        v0 = sx32(u32(v0) + 2);
        sb(u32(s5) + 0xc6, u32(v0));
    }else{
        at = 0x370000;
        a0 = lw(0x36d880);   // the battle system
        v0 = 0x66660000;
        v1 = lw(u32(s5) + 0x818);
        v0 = 0x66666667;
        a2 = 0;
        a1 = lw(u32(a0) + 0x68);
        a0 = lh(u32(v1));
        a1 = lw(u32(a1) + 0x14c);
        v1 = lw(u32(v1) + 0x1c);
        a0 = a0 ^ 0x3f97;
        v1 = v1 & 0x7fff;
        v1 = v1 ^ 0x3b9a;
        a0 = a0 ^ v1;
        bozo::mult(ctx->hi, ctx->lo, u32(v0), u32(a0));
        v1 = sx32(u32(a0) >> 31);
        v0 = ctx->hi;
        v0 = sx32(static_cast<uint32_t>(s32(v0) >> 2));
        v1 = sx32(u32(v0) + u32(v1));
        v0 = sx32(u32(v1) << 2);
        v0 = sx32(u32(v0) + u32(v1));
        a0 = sx32(u32(v0) << 1);
        goto L_3cabc8;
    L_3cab80:;
        v1 = lw(u32(a1) + 0x188);
        v0 = sx32(u32(a2) << 1);
        v0 = sx32(u32(v0) + u32(v1));
        v0 = lhu(u32(v0) + 0x74);
        v1 = 6;
        if(a0 == v0){
            v0 = a2 & 1;
            sb(u32(s5) + 0xc6, u32(v1));
            a0 = lbu(u32(s5) + 0x356);
            v1 = sx32(u32(v0) << 1);
            v0 = -3;
            v0 = a0 & v0;
            v0 = v0 | v1;
            sb(u32(s5) + 0x356, u32(v0));
            goto L_3cabd8;
        }
        a2 = sx32(u32(a2) + 1);
    L_3cabc8:;
        v0 = s64(a2) < 2ll ? 1u : 0u;
        if(v0 != 0){if(call.checkpoint(32,0x3cab80)){call.left=true;return;} goto L_3cab80;}
    }
L_3cabd8:;
    a0 = 1;
    sb(u32(s5) + 0xb2, u32(a0));
    a2 = -3;
    v0 = lbu(u32(sp) + 0xcf);
    v0 = v0 & 1;
    v1 = sx32(u32(v0) << 1);
    v0 = lbu(u32(s5) + 0x1006);
    v0 = v0 & a2;
    v0 = v0 | v1;
    sb(u32(s5) + 0x1006, u32(v0));
    v0 = lbu(u32(sp) + 0xcf);
    if(v0 != 0){
        a1 = lbu(u32(s5) + 0x352);
        v0 = 0;
        a0 = 0;
        v1 = 0;
        v0 = -65;
        v0 = a1 & v0;
        v0 = v0 | a0;
        sb(u32(s5) + 0x352, u32(v0));
        v0 = lbu(u32(s5) + 0x1008);
        v0 = v0 & a2;
        v0 = v0 | v1;
        sb(u32(s5) + 0x1008, u32(v0));
        sw(u32(s5) + 0x374, 0);
    }else{
        v0 = 1;
        v1 = 2;
        v0 = 0x3f800000;
        sw(u32(s5) + 0x374, u32(v0));
        v0 = lbu(u32(s5) + 0x1008);
        v0 = v0 & a2;
        v0 = v0 | v1;
        sb(u32(s5) + 0x1008, u32(v0));
    }
    v0 = 0x3f800000;
    sw(u32(s5) + 0x378, u32(v0));
    a0 = sx32(u32(s5) + 0xa40);
    a1 = 0;
    a2 = 0x60;
    if(call.guest(0x132e40,0x3cac80))return;   // memset
L_3cac80:;
    v1 = lw(u32(s5) + 0x818);
    if(v1 != 0){
        a0 = lw(u32(v1) + 0x1c);
        v0 = 0x66660000;
        a1 = lh(u32(v1));
        a0 = a0 & 0x7fff;
        a1 = a1 ^ 0x3f97;
        a0 = a0 ^ 0x3b9a;
        v1 = 0x66666667;
        a0 = a1 ^ a0;
        bozo::mult(ctx->hi, ctx->lo, u32(v1), u32(a0));
        v0 = 0x564;
        v1 = ctx->hi;
        a0 = sx32(u32(a0) >> 31);
        v1 = sx32(static_cast<uint32_t>(s32(v1) >> 2));
        a0 = sx32(u32(v1) + u32(a0));
        v1 = sx32(u32(a0) << 2);
        v1 = sx32(u32(v1) + u32(a0));
        v1 = sx32(u32(v1) << 1);
        {const bool c=v1 == v0; v0 = 0x550;
            if(!c){
                if(v1 == v0) goto L_3cacf0;
                goto L_3cad08;
            }
        }
    L_3cacf0:;
        a0 = lbu(u32(s5) + 0x100c);
        v0 = -33;
        v1 = 0x20;
        v0 = a0 & v0;
        v0 = v0 | v1;
        sb(u32(s5) + 0x100c, u32(v0));
    }
L_3cad08:;
    t9 = lw(u32(s5));
    t9 = lw(u32(t9) + 0x94);
    a0 = s5;
    if(call.guest(u32(t9),0x3cad18))return;
L_3cad18:;
    ra = ld(u32(sp) + 0xa0);
    call.load128(u32(sp) + 0x90, 30);
    call.load128(u32(sp) + 0x80, 23);
    call.load128(u32(sp) + 0x70, 22);
    call.load128(u32(sp) + 0x60, 21);
    call.load128(u32(sp) + 0x50, 20);
    call.load128(u32(sp) + 0x40, 19);
    call.load128(u32(sp) + 0x30, 18);
    call.load128(u32(sp) + 0x20, 17);
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0x190);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3d28f0[]={
    {0x3d2974,0x36af50},
    {0x3d2984,0x36af50},
    {0x3d29d0,0},
    {0x3d2bf0,0x10e5d0},
    {0x3d2c10,0},
    {0x3d2c58,0},
    {0x3d2c7c,0x505850,true},
    {0x3d2c90,0},
    {0x3d2cb4,0x505850,true},
    {0x3d2fa8,0},
    {0x3d3030,0},
    {0x3d30b4,0x10c740},
    {0x3d30f0,0},
    {0x3d3148,0},
    {0x3d31c8,0},
    {0x3d3260,0x10c740},
    {0x3d32a0,0},
    {0x3d3680,0},
    {0x3d3700,0},
    {0x3d3780,0x10c740},
    {0x3d37c0,0},
    {0x3d3818,0x4d4870,true},
    {0x3d3a10,0},
    {0x3d3a98,0},
    {0x3d3b48,0x10c740},
    {0x3d3b88,0},
    {0x3d3be0,0},
    {0x3d3c60,0},
    {0x3d3d10,0x10c740},
    {0x3d3d50,0},
    {0x3d41bc,0x100ab0},
    {0x3d4254,0x3ce9d0,true},
    {0x3d4270,0x3ce9d0,true},
    {0x3d428c,0},
    {0x3d42cc,0x100ab0},
    {0x3d4364,0x3ce9d0,true},
    {0x3d4384,0x3ce9d0,true},
    {0x3d43a4,0},
    {0x3d43d8,0},
    {0x3d4514,0x100ab0},
    {0x3d45b4,0x3ce9d0,true},
    {0x3d45d0,0},
    {0x3d46d8,0x35f040},
    {0x3d4790,0},
    {0x3d47a8,0x35ee80},
};
}
// mod028::fn_3d28f0 (mod028 3d28f0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3d28f0,"mod028::fn_3d28f0",0x27bdff90u,kSites_3d28f0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3d28f0:break;
    case 0x3d2974:goto L_3d2974;
    case 0x3d2984:goto L_3d2984;
    case 0x3d29d0:goto L_3d29d0;
    case 0x3d2bf0:goto L_3d2bf0;
    case 0x3d2c10:goto L_3d2c10;
    case 0x3d2c58:goto L_3d2c58;
    case 0x3d2c7c:goto L_3d2c7c;
    case 0x3d2c90:goto L_3d2c90;
    case 0x3d2cb4:goto L_3d2cb4;
    case 0x3d2fa8:goto L_3d2fa8;
    case 0x3d3030:goto L_3d3030;
    case 0x3d30b4:goto L_3d30b4;
    case 0x3d30f0:goto L_3d30f0;
    case 0x3d3148:goto L_3d3148;
    case 0x3d31c8:goto L_3d31c8;
    case 0x3d3260:goto L_3d3260;
    case 0x3d32a0:goto L_3d32a0;
    case 0x3d3680:goto L_3d3680;
    case 0x3d3700:goto L_3d3700;
    case 0x3d3780:goto L_3d3780;
    case 0x3d37c0:goto L_3d37c0;
    case 0x3d3818:goto L_3d3818;
    case 0x3d3a10:goto L_3d3a10;
    case 0x3d3a98:goto L_3d3a98;
    case 0x3d3b48:goto L_3d3b48;
    case 0x3d3b88:goto L_3d3b88;
    case 0x3d3be0:goto L_3d3be0;
    case 0x3d3c60:goto L_3d3c60;
    case 0x3d3d10:goto L_3d3d10;
    case 0x3d3d50:goto L_3d3d50;
    case 0x3d41bc:goto L_3d41bc;
    case 0x3d4254:goto L_3d4254;
    case 0x3d4270:goto L_3d4270;
    case 0x3d428c:goto L_3d428c;
    case 0x3d42cc:goto L_3d42cc;
    case 0x3d4364:goto L_3d4364;
    case 0x3d4384:goto L_3d4384;
    case 0x3d43a4:goto L_3d43a4;
    case 0x3d43d8:goto L_3d43d8;
    case 0x3d4514:goto L_3d4514;
    case 0x3d45b4:goto L_3d45b4;
    case 0x3d45d0:goto L_3d45d0;
    case 0x3d46d8:goto L_3d46d8;
    case 0x3d4790:goto L_3d4790;
    case 0x3d47a8:goto L_3d47a8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x70);
    v1 = 0x170000;
    sd(u32(sp) + 0x60, ra);
    v0 = 0x170000;
    call.save128(u32(sp) + 0x50, 21);
    v1 = 0x16e6d0;
    call.save128(u32(sp) + 0x40, 20);
    v0 = 0x16e6e0;
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    s2 = a0;
    call.save128(u32(sp), 16);
    sw(u32(a0), u32(v1));
    sw(u32(a0), u32(v0));
    v1 = 0x170000;
    sw(u32(a0) + 4, 0);
    v0 = 0x170000;
    v1 = 0x16e6f0;
    sw(u32(a0) + 8, 0);
    sw(u32(a0), u32(v1));
    v0 = 0x16f2d0;
    sb(u32(a0) + 0xe, 0);
    sb(u32(a0) + 0xf, 0);
    sw(u32(a0) + 0x10, 0);
    sw(u32(a0), u32(v0));
    sw(u32(a0) + 0x14, 0);
    sw(u32(a0) + 0x18, 0);
    sw(u32(a0) + 0x1c, 0);
    sw(u32(a0) + 0x20, 0);
    sw(u32(a0) + 0x24, 0);
    sw(u32(a0) + 0x43c, 0);
    if(call.guest(0x36af50,0x3d2974))return;
L_3d2974:;
    v0 = v0 << 33;
    v0 = v0 >> 33;
    sw(u32(s2) + 0x28, u32(v0));
    if(call.guest(0x36af50,0x3d2984))return;
L_3d2984:;
    v0 = v0 << 33;
    v1 = 0;
    v0 = v0 >> 33;
    sw(u32(s2) + 0x4a4, u32(v0));
    sw(u32(s2) + 0x2c, 0);
    sw(u32(s2) + 0x30, 0);
    sw(u32(s2) + 0x418, 0);
    sw(u32(s2) + 0x41c, 0);
    sw(u32(s2) + 0x420, 0);
    sw(u32(s2) + 0x440, 0);
    sw(u32(s2) + 0x444, 0);
    sw(u32(s2) + 0x448, 0);
    sw(u32(s2) + 0x44c, 0);
    sw(u32(s2) + 0x450, 0);
    sw(u32(s2) + 0x49c, 0);
    sw(u32(s2) + 0x454, 0);
    sw(u32(s2) + 0x4a0, 0);
    goto L_3d29e8;
L_3d29d0:;
    v0 = sx32(u32(v1) << 2);
    v0 = sx32(u32(v0) + u32(s2));
    v1 = sx32(u32(v1) + 1);
    sw(u32(v0) + 0x468, 0);
    sw(u32(v0) + 0x478, 0);
L_3d29e8:;
    v0 = s64(v1) < 4ll ? 1u : 0u;
    if(v0 != 0){if(call.checkpoint(32,0x3d29d0)){call.left=true;return;} goto L_3d29d0;}
    sw(u32(s2) + 0x48c, 0);
    a1 = 0;
    v0 = -1;
    sw(u32(s2) + 0x490, 0);
    sw(u32(s2) + 0x494, u32(v0));
    a0 = -2;
    sw(u32(s2) + 0x498, u32(v0));
    s1 = -3;
    sw(u32(s2) + 0x408, 0);
    s4 = 0;
    sw(u32(s2) + 0x40c, 0);
    v0 = -5;
    a2 = lbu(u32(s2) + 0x4ac);
    s3 = 4;
    t7 = -9;
    s0 = 0;
    t5 = -17;
    t6 = 0;
    t3 = -33;
    t4 = 0;
    t1 = -65;
    t2 = 0;
    a3 = -129;
    t0 = 0;
    a2 = a2 & a0;
    at = 0x370000;
    s5 = a2 | a1;
    sb(u32(s2) + 0x4ac, u32(s5));
    a2 = 0;
    s5 = lbu(u32(s2) + 0x4ac);
    s1 = s5 & s1;
    s1 = s1 | s4;
    sb(u32(s2) + 0x4ac, u32(s1));
    s1 = lbu(u32(s2) + 0x4ac);
    s1 = s1 & v0;
    s1 = s1 | s3;
    sb(u32(s2) + 0x4ac, u32(s1));
    s1 = lbu(u32(s2) + 0x4ac);
    t7 = s1 & t7;
    t7 = t7 | s0;
    sb(u32(s2) + 0x4ac, u32(t7));
    t7 = lbu(u32(s2) + 0x4ac);
    t5 = t7 & t5;
    t5 = t5 | t6;
    sb(u32(s2) + 0x4ac, u32(t5));
    t5 = lbu(u32(s2) + 0x4ac);
    t3 = t5 & t3;
    t3 = t3 | t4;
    sb(u32(s2) + 0x4ac, u32(t3));
    t3 = lbu(u32(s2) + 0x4ac);
    t1 = t3 & t1;
    t1 = t1 | t2;
    sb(u32(s2) + 0x4ac, u32(t1));
    t1 = lbu(u32(s2) + 0x4ac);
    a3 = t1 & a3;
    a3 = a3 | t0;
    sb(u32(s2) + 0x4ac, u32(a3));
    a3 = lbu(u32(s2) + 0x4ad);
    a3 = a3 & a0;
    a1 = a3 | a1;
    sb(u32(s2) + 0x4ad, u32(a1));
    a1 = lbu(u32(s2) + 0x4ad);
    v0 = a1 & v0;
    v0 = v0 | a2;
    sb(u32(s2) + 0x4ad, u32(v0));
    v0 = lw(0x36d880);   // the battle system
    v0 = lw(u32(v0) + 0x68);
    v0 = lw(u32(v0) + 0x14c);
    v0 = lw(u32(v0) + 0x188);
    s3 = lw(u32(v0) + 0x68);
    v0 = s3 & 4;
    v1 = 1;
    if(v0 != 0){
        v0 = lbu(u32(s2) + 0x4ac);
        v0 = v0 & a0;
        v0 = v0 | v1;
        sb(u32(s2) + 0x4ac, u32(v0));
    }
    v0 = s3 & 0x80;
    at = 0x370000;
    if(v0 == 0){
        v0 = lw(0x36d880);   // the battle system
        v0 = lw(u32(v0) + 0x68);
        v0 = lbu(u32(v0) + 0xf8);
        v0 = v0 << 59;
        v0 = v0 >> 63;
        if(v0 == 0) goto L_3d2b68;
    }
    a0 = lbu(u32(s2) + 0x4ac);
    v0 = -9;
    v1 = 8;
    v0 = a0 & v0;
    v0 = v0 | v1;
    sb(u32(s2) + 0x4ac, u32(v0));
L_3d2b68:;
    v0 = s3 & 0x80;
    if(v0 != 0){
        a0 = lbu(u32(s2) + 0x4ad);
        v0 = -5;
        v1 = 4;
        v0 = a0 & v0;
        v0 = v0 | v1;
        sb(u32(s2) + 0x4ad, u32(v0));
    }
    at = 0x370000;
    v1 = lw(0x36d880);   // the battle system
    v0 = 0xbb;
    v1 = lw(u32(v1) + 0x68);
    a0 = lbu(u32(v1) + 0x4f);
    v1 = lw(u32(v1) + 0x1a4);
    a0 = a0 ^ 0x9b;
    v1 = v1 << 44;
    v1 = v1 >> 56;
    s1 = a0 & 0xff;
    if(v1 == v0){
        if(s1 != 0) goto L_3d2ce8;
        a0 = lbu(u32(s2) + 0x4ad);
        v0 = -3;
        v1 = 2;
        at = 0x360000;
        a1 = 0xc0;
        v0 = a0 & v0;
        v0 = v0 | v1;
        sb(u32(s2) + 0x4ad, u32(v0));
        a0 = lw(0x35ddb0);   // the sound player
        a2 = -1;
        if(call.guest(0x10e5d0,0x3d2bf0))return;
    L_3d2bf0:;
        at = 0x370000;
        a1 = 0x53;
        v0 = lw(0x36d880);   // the battle system
        v0 = lw(u32(v0) + 0x68);
        a2 = lw(u32(v0) + 0xe8);
        v1 = 10;
        goto L_3d2cc8;
    L_3d2c10:;
        v0 = sx32(u32(a1) << 2);
        v0 = sx32(u32(v0) + u32(a2));
        s0 = lw(u32(v0) - 0x118);
        if(s0 != 0){
            v0 = lw(u32(s0) + 0x818);
            a0 = lh(u32(v0));
            v0 = lw(u32(v0) + 0x1c);
            a0 = a0 ^ 0x3f97;
            v0 = v0 & 0x7fff;
            v0 = v0 ^ 0x3b9a;
            v0 = a0 ^ v0;
            if(v0 != v1) goto L_3d2cc0;
            t9 = lw(u32(s0));
            t9 = lw(u32(t9) + 0x24);
            a0 = s0;
            if(call.guest(u32(t9),0x3d2c58))return;
        L_3d2c58:;
            at = 0x370000;
            a1 = 0x23;
            a0 = lw(0x36d880);   // the battle system
            a2 = v0;
            a3 = 0;
            t0 = 0xa2;
            t1 = 0x29;
            t2 = -3156;
            if(call.direct(0x505850,0x3d2c7c))return;
        L_3d2c7c:;
            sw(u32(s2) + 0x494, u32(v0));
            t9 = lw(u32(s0));
            t9 = lw(u32(t9) + 0x24);
            a0 = s0;
            if(call.guest(u32(t9),0x3d2c90))return;
        L_3d2c90:;
            at = 0x370000;
            a1 = 0x2c;
            a0 = lw(0x36d880);   // the battle system
            a2 = v0;
            a3 = 0;
            t0 = 0xa2;
            t1 = 0x21;
            t2 = 0;
            if(call.direct(0x505850,0x3d2cb4))return;
        L_3d2cb4:;
            sw(u32(s2) + 0x498, u32(v0));
            goto L_3d2cd8;
        }
    L_3d2cc0:;
        a1 = sx32(u32(a1) + 1);
    L_3d2cc8:;
        v0 = s64(a1) < 87ll ? 1u : 0u;
        if(v0 != 0){if(call.checkpoint(32,0x3d2c10)){call.left=true;return;} goto L_3d2c10;}
    L_3d2cd8:;
        v0 = 0xffffffffc2880000ull;
        sw(u32(s2) + 0x420, u32(v0));
        goto L_3d2d08;
    }
L_3d2ce8:;
    a0 = lbu(u32(s2) + 0x4ad);
    v1 = 0;
    v0 = -3;
    v1 = 0;
    v0 = a0 & v0;
    v0 = v0 | v1;
    sb(u32(s2) + 0x4ad, u32(v0));
L_3d2d08:;
    v1 = 1;
    v0 = s3 & 0x10;
    if(s1 == v1){
        if(v0 != 0){
            v0 = 1;
            v1 = 0x42690000;
            a0 = 0x426927f0;
            sw(u32(s2) + 0x34, u32(a0));
            v1 = 2;
            a0 = lbu(u32(s2) + 0x4ac);
            v0 = -3;
            v0 = a0 & v0;
            v0 = v0 | v1;
            sb(u32(s2) + 0x4ac, u32(v0));
            goto L_3d2e20;
        }
        v0 = 1;
        a2 = 0x20;
        at = 0x370000;
        v0 = 0x41d50000;
        a1 = -33;
        v0 = 0x41d5ae14;
        v1 = 0;
        sw(u32(s2) + 0x34, u32(v0));
        a0 = lw(0x36d880);   // the battle system
        v0 = -2;
        a3 = lw(u32(a0) + 0x68);
        a0 = lbu(u32(a3) + 0xf9);
        a0 = a0 & a1;
        a0 = a0 | a2;
        sb(u32(a3) + 0xf9, u32(a0));
        a0 = lbu(u32(s2) + 0x4ac);
        v0 = a0 & v0;
        v0 = v0 | v1;
        sb(u32(s2) + 0x4ac, u32(v0));
        v0 = lbu(u32(s2) + 0x4ac);
        v0 = v0 & a1;
        v0 = v0 | a2;
        sb(u32(s2) + 0x4ac, u32(v0));
    }else{
        v0 = 2;
        {const bool c=s1 != v0; v0 = 1;
            if(!c){
                v1 = 0x42320000;
                a0 = 0x423228f6;
                sw(u32(s2) + 0x34, u32(a0));
                v1 = 2;
                a0 = lbu(u32(s2) + 0x4ac);
                v0 = -3;
                v0 = a0 & v0;
                v0 = v0 | v1;
                sb(u32(s2) + 0x4ac, u32(v0));
                goto L_3d2e20;
            }
        }
        v0 = 3;
        {const bool c=s1 != v0; v0 = 1;
            if(!c){
                v1 = 0x42590000;
                a0 = 0x425928f6;
                sw(u32(s2) + 0x34, u32(a0));
                v1 = 2;
                a0 = lbu(u32(s2) + 0x4ac);
                v0 = -3;
                v0 = a0 & v0;
                v0 = v0 | v1;
                sb(u32(s2) + 0x4ac, u32(v0));
                goto L_3d2e20;
            }
        }
        sw(u32(s2) + 0x34, 0);
    }
L_3d2e20:;
    v0 = s3 & 8;
    if(v0 != 0){
        a0 = lbu(u32(s2) + 0x4ac);
        v0 = a0 << 58;
        v0 = v0 >> 63;
        {const bool c=v0 != 0; v0 = -3; if(c){goto L_3d2e50;}}
        v1 = 2;
        v0 = a0 & v0;
        v0 = v0 | v1;
        sb(u32(s2) + 0x4ac, u32(v0));
    }
L_3d2e50:;
    v1 = lbu(u32(s2) + 0x4ac);
    v0 = v1 << 62;
    v0 = v0 >> 63;
    {const bool c=v0 == 0; v0 = v1 & 1;
        if(!c){
            if(v0 != 0) goto L_3d2eb0;
            v0 = 3;
            if(s1 != v0){
                v0 = 1;
                if(s1 == 0) goto L_3d2e98;
                if(s1 != v0) goto L_3d2eb0;
                v0 = v1 << 58;
                v0 = v0 >> 63;
                if(v0 != 0) goto L_3d2eb0;
            }
        L_3d2e98:;
            a0 = lbu(u32(s2) + 0x4ad);
            v0 = -2;
            v1 = 1;
            v0 = a0 & v0;
            v0 = v0 | v1;
            sb(u32(s2) + 0x4ad, u32(v0));
        }
    }
L_3d2eb0:;
    at = 0x370000;
    v0 = lw(0x36d880);   // the battle system
    v0 = lw(u32(v0) + 0x68);
    v0 = lbu(u32(v0) + 0x199);
    v0 = v0 << 59;
    v0 = v0 >> 63;
    if(v0 == 0){
        if(s1 != 0) goto L_3d2ef8;
        a0 = lbu(u32(s2) + 0x4ac);
        v0 = 0;
        v1 = 0;
        v0 = -5;
        v0 = a0 & v0;
        v0 = v0 | v1;
        sb(u32(s2) + 0x4ac, u32(v0));
    }
L_3d2ef8:;
    a1 = lw(u32(s2) + 0x430);
    a0 = lw(u32(s2) + 0x424);
    v0 = 0x112e0000;
    v1 = 0x112e4667;
    at = 0x370000;
    v0 = 0x3b9c0000;
    v0 = 0x3b9cf91a;
    a0 = sx32(u32(a1) + u32(a0));
    v1 = a0 ^ v1;
    sw(u32(s2) + 0x410, u32(v1));
    a0 = lw(u32(s2) + 0x428);
    v1 = lw(u32(s2) + 0x42c);
    v1 = sx32(u32(a0) - u32(v1));
    v1 = sx32(u32(v1) + 0x3a7b);
    v0 = v1 ^ v0;
    sw(u32(s2) + 0x414, u32(v0));
    v1 = lw(0x36d880);   // the battle system
    v0 = lw(u32(v1) + 0x68);
    v0 = lbu(u32(v0) + 0x19d);
    v0 = v0 << 60;
    v0 = v0 >> 63;
    s3 = lw(u32(v1) + 0x8c);
    if(v0 == 0){
        if(s1 != 0) goto L_3d32d0;
        a2 = lw(u32(v1) + 0x44);
        v0 = 0x94f0000;
        a1 = 0x94f2095;
        t1 = sx32(u32(s3) + 0x24);
        v0 = sx32(u32(s3) + 0xd6);
        t2 = lw(u32(s3) + 4);
        t0 = sx32(u32(v0) - u32(t1));
        a3 = 0;
        v0 = 0x260000;
        bozo::mult(ctx->hi, ctx->lo, u32(a1), u32(a2));
        v1 = 0x30000;
        a0 = 0x343fd;
        v1 = 0x269ec3;
        v0 = ctx->hi;
        a1 = sx32(u32(a2) >> 31);
        v0 = sx32(static_cast<uint32_t>(s32(v0) >> 1));
        s0 = sx32(u32(v0) + u32(a1));
        goto L_3d2fc8;
    L_3d2fa8:;
        a1 = lbu(u32(t1));
        v0 = bozo::mult(ctx->hi, ctx->lo, u32(t2), u32(a0));
        a3 = sx32(u32(a3) + 1);
        v0 = sx32(u32(v0) + u32(v1));
        a1 = sx32(u32(a1) << 8);
        v0 = sx32(u32(v0) >> 1);
        t2 = sx32(u32(a1) + u32(v0));
        t1 = sx32(u32(t1) + 1);
    L_3d2fc8:;
        v0 = s64(a3) < s64(t0) ? 1u : 0u;
        if(v0 != 0){if(call.checkpoint(32,0x3d2fa8)){call.left=true;return;} goto L_3d2fa8;}
        v0 = lw(u32(s3) + 0x18);
        {const bool c=t2 == v0; v0 = 0;
            if(!c){
            }else{
                v1 = lw(u32(s3) + 0x38);
                v0 = 0x1e570000;
                v0 = 0x1e578f3b;
                v0 = v1 ^ v0;
            }
        }
        at = s64(s0) < s64(v0) ? 1u : 0u;
        if(at != 0){
            t2 = lw(u32(s3) + 4);
            a0 = 0x30000;
            t1 = sx32(u32(s3) + 0x24);
            v1 = sx32(u32(s3) + 0xd6);
            t0 = sx32(u32(v1) - u32(t1));
            a1 = 0x343fd;
            v1 = 0x260000;
            v0 = s0;
            a3 = 0;
            a0 = 0x269ec3;
            goto L_3d3050;
        L_3d3030:;
            a2 = lbu(u32(t1));
            v1 = bozo::mult(ctx->hi, ctx->lo, u32(t2), u32(a1));
            a3 = sx32(u32(a3) + 1);
            v1 = sx32(u32(v1) + u32(a0));
            a2 = sx32(u32(a2) << 8);
            v1 = sx32(u32(v1) >> 1);
            t2 = sx32(u32(a2) + u32(v1));
            t1 = sx32(u32(t1) + 1);
        L_3d3050:;
            v1 = s64(a3) < s64(t0) ? 1u : 0u;
            if(v1 != 0){if(call.checkpoint(32,0x3d3030)){call.left=true;return;} goto L_3d3030;}
            v1 = lw(u32(s3) + 0x18);
            {const bool c=t2 != v1; v1 = 0x40000; if(c){goto L_3d3120;}}
            a0 = 0x49b0a;
            v0 = sx32(u32(v0) + u32(a0));
            v1 = s64(v0) < s64(a0) ? 1u : 0u;
            if (v1 != 0) v0 = a0;
            v1 = 0x250000;
            a2 = 0x25904e;
            v1 = 0x250000;
            a0 = 0x25904f;
            a1 = s64(v0) < s64(a0) ? 1u : 0u;
            v1 = 0xfffffffffffb0000ull;
            a0 = 0xfffffffffffb64f6ull;
            a1 = a1 & 0xff;
            v1 = 0x1e570000;
            if (a1 == 0) v0 = a2;
            v1 = 0x1e578f3b;
            v0 = sx32(u32(v0) + u32(a0));
            v0 = v0 ^ v1;
            sw(u32(s3) + 0x38, u32(v0));
            if(call.guest(0x10c740,0x3d30b4))return;   // operator new (record)
        L_3d30b4:;
            v0 = sx32(u32(v0) - 0x3b1);
            t1 = sx32(u32(s3) + 0x24);
            sw(u32(s3) + 4, u32(v0));
            v0 = sx32(u32(s3) + 0xd6);
            a1 = lw(u32(s3) + 4);
            t0 = sx32(u32(v0) - u32(t1));
            v0 = 0x30000;
            a0 = 0x343fd;
            v0 = 0x260000;
            v1 = 0x269ec3;
            v0 = a1 & 0x6e;
            sb(u32(s3) + 0x24, u32(v0));
            a3 = lw(u32(s3) + 4);
            a2 = 0;
            goto L_3d3110;
        L_3d30f0:;
            a1 = lbu(u32(t1));
            v0 = bozo::mult(ctx->hi, ctx->lo, u32(a3), u32(a0));
            a2 = sx32(u32(a2) + 1);
            v0 = sx32(u32(v0) + u32(v1));
            a1 = sx32(u32(a1) << 8);
            v0 = sx32(u32(v0) >> 1);
            a3 = sx32(u32(a1) + u32(v0));
            t1 = sx32(u32(t1) + 1);
        L_3d3110:;
            v0 = s64(a2) < s64(t0) ? 1u : 0u;
            if(v0 != 0){if(call.checkpoint(32,0x3d30f0)){call.left=true;return;} goto L_3d30f0;}
            sw(u32(s3) + 0x18, u32(a3));
        }
    L_3d3120:;
        t1 = lw(u32(s3) + 4);
        v1 = 0x30000;
        t0 = sx32(u32(s3) + 0x24);
        v0 = sx32(u32(s3) + 0xd6);
        a0 = 0x343fd;
        a3 = sx32(u32(v0) - u32(t0));
        a2 = 0;
        v0 = 0x260000;
        v1 = 0x269ec3;
        goto L_3d3168;
    L_3d3148:;
        a1 = lbu(u32(t0));
        v0 = bozo::mult(ctx->hi, ctx->lo, u32(t1), u32(a0));
        a2 = sx32(u32(a2) + 1);
        v0 = sx32(u32(v0) + u32(v1));
        a1 = sx32(u32(a1) << 8);
        v0 = sx32(u32(v0) >> 1);
        t1 = sx32(u32(a1) + u32(v0));
        t0 = sx32(u32(t0) + 1);
    L_3d3168:;
        v0 = s64(a2) < s64(a3) ? 1u : 0u;
        if(v0 != 0){if(call.checkpoint(32,0x3d3148)){call.left=true;return;} goto L_3d3148;}
        v0 = lw(u32(s3) + 0x18);
        {const bool c=t1 == v0; v0 = 0;
            if(!c){
            }else{
                v1 = lw(u32(s3) + 0x3c);
                v0 = 0x39650000;
                v0 = 0x39657ad3;
                v0 = v1 ^ v0;
            }
        }
        at = s64(v0) < s64(s0) ? 1u : 0u;
        t0 = sx32(u32(s3) + 0x24);
        if(at == 0) goto L_3d32d0;
        v0 = sx32(u32(s3) + 0xd6);
        a3 = sx32(u32(v0) - u32(t0));
        t1 = lw(u32(s3) + 4);
        v0 = 0x30000;
        a2 = 0;
        a0 = 0x343fd;
        v0 = 0x260000;
        v1 = 0x269ec3;
        goto L_3d31e8;
    L_3d31c8:;
        a1 = lbu(u32(t0));
        v0 = bozo::mult(ctx->hi, ctx->lo, u32(t1), u32(a0));
        a2 = sx32(u32(a2) + 1);
        v0 = sx32(u32(v0) + u32(v1));
        a1 = sx32(u32(a1) << 8);
        v0 = sx32(u32(v0) >> 1);
        t1 = sx32(u32(a1) + u32(v0));
        t0 = sx32(u32(t0) + 1);
    L_3d31e8:;
        v0 = s64(a2) < s64(a3) ? 1u : 0u;
        if(v0 != 0){if(call.checkpoint(32,0x3d31c8)){call.left=true;return;} goto L_3d31c8;}
        v0 = lw(u32(s3) + 0x18);
        v1 = 0x630000;
        if(t1 != v0) goto L_3d32d0;
        v0 = 0x630000;
        v1 = 0x63538c;
        a0 = 0x63538c;
        s0 = sx32(u32(s0) + u32(v1));
        v0 = 0x630000;
        v1 = 0x63538c;
        v0 = 0x840000;
        v1 = s64(s0) < s64(v1) ? 1u : 0u;
        a1 = 0x8448d0;
        v1 = v1 & 0xff;
        v0 = 0x840000;
        if (v1 != 0) s0 = a0;
        v0 = 0x8448d1;
        v1 = s64(s0) < s64(v0) ? 1u : 0u;
        a0 = v1 & 0xff;
        v0 = 0xffffffffff9c0000ull;
        v1 = 0xffffffffff9cac74ull;
        if (a0 == 0) s0 = a1;
        v0 = 0x39650000;
        s0 = sx32(u32(s0) + u32(v1));
        v0 = 0x39657ad3;
        v0 = s0 ^ v0;
        sw(u32(s3) + 0x3c, u32(v0));
        if(call.guest(0x10c740,0x3d3260))return;   // operator new (record)
    L_3d3260:;
        v0 = sx32(u32(v0) - 0x3b1);
        t1 = sx32(u32(s3) + 0x24);
        sw(u32(s3) + 4, u32(v0));
        v0 = sx32(u32(s3) + 0xd6);
        a1 = lw(u32(s3) + 4);
        t0 = sx32(u32(v0) - u32(t1));
        v0 = 0x30000;
        a0 = 0x343fd;
        v0 = 0x260000;
        v1 = 0x269ec3;
        v0 = a1 & 0x6e;
        sb(u32(s3) + 0x24, u32(v0));
        a3 = lw(u32(s3) + 4);
        a2 = 0;
        goto L_3d32c0;
    L_3d32a0:;
        a1 = lbu(u32(t1));
        v0 = bozo::mult(ctx->hi, ctx->lo, u32(a3), u32(a0));
        a2 = sx32(u32(a2) + 1);
        v0 = sx32(u32(v0) + u32(v1));
        a1 = sx32(u32(a1) << 8);
        v0 = sx32(u32(v0) >> 1);
        a3 = sx32(u32(a1) + u32(v0));
        t1 = sx32(u32(t1) + 1);
    L_3d32c0:;
        v0 = s64(a2) < s64(t0) ? 1u : 0u;
        if(v0 != 0){if(call.checkpoint(32,0x3d32a0)){call.left=true;return;} goto L_3d32a0;}
        sw(u32(s3) + 0x18, u32(a3));
    }
L_3d32d0:;
    v0 = lhu(u32(s3) + 0x14);
    v0 = v0 ^ 0x75fa;
    sh(u32(s2) + 0x4a8, u32(v0));
    v0 = lhu(u32(s3) + 0x16);
    v0 = v0 ^ 0x5643;
    sh(u32(s2) + 0x4aa, u32(v0));
    v0 = lbu(u32(s2) + 0x4ac);
    v0 = v0 << 61;
    v0 = v0 >> 63;
    at = 0x370000;
    if(v0 == 0){
        v1 = lw(0x36d880);   // the battle system
        a1 = lw(u32(v1) + 0xa8);
        a0 = lhu(u32(v1) + 0x22);
        v0 = lw(u32(v1) + 0x4c);
        v1 = lw(u32(v1) + 0x74);
        v0 = a0 ^ v0;
        v0 = sx32(u32(v1) + u32(v0));
        s0 = 0;
        if(a1 == v0){
            v0 = 0x71060000;
            v0 = 0x7106e5f3;
            s0 = v1 ^ v0;
        }
        at = 0x370000;
        v0 = lw(0x36d880);   // the battle system
        v0 = lw(u32(v0) + 0x68);
        v0 = lbu(u32(v0) + 0x19f);
        v0 = v0 << 61;
        v0 = v0 >> 63;
        if(v0 != 0){
            s0 = sx32(u32(s0) << 1);
        }
        at = 0x370000;
        t4 = lw(0x36d880);   // the battle system
        t2 = 0;
        v0 = lw(u32(t4) + 0x68);
        a2 = lw(u32(t4) + 0x84);
        t1 = lw(u32(v0) + 0x194);
        t0 = lw(u32(v0) + 0x110);
        a3 = lw(u32(v0) + 0x114);
        a1 = lw(u32(v0) + 0x124);
        a0 = lw(u32(v0) + 0x118);
        v1 = lw(u32(v0) + 0x11c);
        a3 = sx32(u32(t0) + u32(a3));
        a2 = sx32(u32(a2) + u32(a3));
        a1 = sx32(u32(a1) + u32(a2));
        a0 = a0 ^ a1;
        v0 = lw(u32(v0) + 0x120);
        v1 = v1 ^ a0;
        v0 = v0 ^ v1;
        t3 = 1;
        if(t1 != v0){
            v1 = 0;
        }else{
            v0 = 2;
            goto L_3d33d0;
            if(t3 != v0){
                t3 = 0;
                goto L_3d33d8;
            }
        L_3d33d0:;
            t3 = 0;
        L_3d33d8:;
            at = s64(t2) < 3ll ? 1u : 0u;
            if(s64(t2) >= 0){
                if(at != 0) goto L_3d33f0;
            }
            t2 = 0;
        L_3d33f0:;
            v1 = lw(u32(t4) + 0x68);
            v0 = 0;
            v0 = 0;
            v0 = 0;
            v0 = 0;
            v0 = sx32(u32(v0) + u32(v1));
            v1 = lw(u32(v0) + 0x110);
        }
        v0 = 0x10000000;
        v0 = v1 & v0;
        {const bool c=v0 == 0; v0 = sx32(static_cast<uint32_t>(s32(s0) >> 1));
            if(!c){
                if(s64(s0) < 0){
                    v0 = sx32(u32(s0) + 1);
                    v0 = sx32(static_cast<uint32_t>(s32(v0) >> 1));
                }
                s0 = sx32(u32(s0) + u32(v0));
            }
        }
        at = 0x370000;
        t4 = lw(0x36d880);   // the battle system
        t2 = 0;
        v0 = lw(u32(t4) + 0x68);
        a2 = lw(u32(t4) + 0x84);
        t1 = lw(u32(v0) + 0x194);
        t0 = lw(u32(v0) + 0x110);
        a3 = lw(u32(v0) + 0x114);
        a1 = lw(u32(v0) + 0x124);
        a0 = lw(u32(v0) + 0x118);
        v1 = lw(u32(v0) + 0x11c);
        a3 = sx32(u32(t0) + u32(a3));
        a2 = sx32(u32(a2) + u32(a3));
        a1 = sx32(u32(a1) + u32(a2));
        a0 = a0 ^ a1;
        v0 = lw(u32(v0) + 0x120);
        v1 = v1 ^ a0;
        v0 = v0 ^ v1;
        t3 = 1;
        if(t1 != v0){
            v1 = 0;
        }else{
            v0 = 2;
            goto L_3d34a8;
            if(t3 != v0){
                t3 = 0;
                goto L_3d34b0;
            }
        L_3d34a8:;
            t3 = 0;
        L_3d34b0:;
            at = s64(t2) < 3ll ? 1u : 0u;
            if(s64(t2) >= 0){
                if(at != 0) goto L_3d34c8;
            }
            t2 = 0;
        L_3d34c8:;
            v1 = lw(u32(t4) + 0x68);
            v0 = 0;
            v0 = 0;
            v0 = 0;
            v0 = 0;
            v0 = sx32(u32(v0) + u32(v1));
            v1 = lw(u32(v0) + 0x110);
        }
        v0 = 0x2000000;
        v0 = v1 & v0;
        {const bool c=v0 == 0; v0 = sx32(u32(s0) << 1);
            if(!c){
                s0 = sx32(u32(v0) + u32(s0));
            }
        }
        at = 0x370000;
        v0 = lw(0x36d880);   // the battle system
        v0 = lw(u32(v0) + 0x68);
        v0 = lbu(u32(v0) + 0x19c);
        v0 = v0 & 1;
        {const bool c=v0 == 0; v0 = 0x55550000;
            if(!c){
                v1 = sx32(u32(s0) >> 31);
                v0 = 0x55555556;
                bozo::mult(ctx->hi, ctx->lo, u32(v0), u32(s0));
                v0 = ctx->hi;
                s0 = sx32(u32(v0) + u32(v1));
            }
        }
        at = 0x370000;
        t4 = lw(0x36d880);   // the battle system
        t2 = 0;
        v0 = lw(u32(t4) + 0x68);
        a2 = lw(u32(t4) + 0x84);
        t1 = lw(u32(v0) + 0x194);
        t0 = lw(u32(v0) + 0x110);
        a3 = lw(u32(v0) + 0x114);
        a1 = lw(u32(v0) + 0x124);
        a0 = lw(u32(v0) + 0x118);
        v1 = lw(u32(v0) + 0x11c);
        a3 = sx32(u32(t0) + u32(a3));
        a2 = sx32(u32(a2) + u32(a3));
        a1 = sx32(u32(a1) + u32(a2));
        a0 = a0 ^ a1;
        v0 = lw(u32(v0) + 0x120);
        v1 = v1 ^ a0;
        v0 = v0 ^ v1;
        t3 = 1;
        if(t1 != v0){
            v1 = 0;
        }else{
            v0 = 2;
            goto L_3d35a8;
            if(t3 != v0){
                t3 = 0;
                goto L_3d35b0;
            }
        L_3d35a8:;
            t3 = 0;
        L_3d35b0:;
            at = s64(t2) < 3ll ? 1u : 0u;
            if(s64(t2) >= 0){
                if(at != 0) goto L_3d35c8;
            }
            t2 = 0;
        L_3d35c8:;
            v1 = lw(u32(t4) + 0x68);
            v0 = 0;
            v0 = 0;
            v0 = 0;
            v0 = 0;
            v0 = sx32(u32(v0) + u32(v1));
            v1 = lw(u32(v0) + 0x110);
        }
        v0 = 0x1000000;
        v0 = v1 & v0;
        if(v0 != 0){
            s0 = 0;
        }
        v0 = 0x10000;
        v1 = 0x117e4;
        t1 = lw(u32(s3) + 4);
        v0 = 0x10000;
        s0 = sx32(u32(s0) + u32(v1));
        a2 = 0x117e4;
        v1 = 0x10000;
        v0 = 0x80000;
        v1 = 0x117e4;
        a0 = 0x8b904;
        v1 = s64(s0) < s64(v1) ? 1u : 0u;
        a1 = v1 & 0xff;
        v0 = 0x80000;
        v1 = 0x8b905;
        if (a1 != 0) s0 = a2;
        v1 = s64(s0) < s64(v1) ? 1u : 0u;
        v0 = 0xfffffffffffe0000ull;
        v1 = v1 & 0xff;
        v0 = 0xfffffffffffee81cull;
        if (v1 == 0) s0 = a0;
        t0 = sx32(u32(s3) + 0x24);
        s0 = sx32(u32(s0) + u32(v0));
        v1 = sx32(u32(s3) + 0xd6);
        v0 = sx32(u32(s3) + 0x24);
        a2 = 0;
        a3 = sx32(u32(v1) - u32(v0));
        v0 = 0x30000;
        a0 = 0x343fd;
        v0 = 0x260000;
        v1 = 0x269ec3;
        goto L_3d36a0;
    L_3d3680:;
        a1 = lbu(u32(t0));
        v0 = bozo::mult(ctx->hi, ctx->lo, u32(t1), u32(a0));
        a2 = sx32(u32(a2) + 1);
        v0 = sx32(u32(v0) + u32(v1));
        a1 = sx32(u32(a1) << 8);
        v0 = sx32(u32(v0) >> 1);
        t1 = sx32(u32(a1) + u32(v0));
        t0 = sx32(u32(t0) + 1);
    L_3d36a0:;
        v0 = s64(a2) < s64(a3) ? 1u : 0u;
        if(v0 != 0){if(call.checkpoint(32,0x3d3680)){call.left=true;return;} goto L_3d3680;}
        v0 = lw(u32(s3) + 0x18);
        {const bool c=t1 == v0; v0 = 0;
            if(!c){
            }else{
                v1 = lw(u32(s3) + 0x6c);
                v0 = 0x37ce0000;
                v0 = 0x37ce67a3;
                v0 = v1 ^ v0;
            }
        }
        t1 = sx32(u32(s3) + 0x24);
        v1 = sx32(u32(s3) + 0xd6);
        t2 = lw(u32(s3) + 4);
        t0 = sx32(u32(v1) - u32(t1));
        v0 = sx32(u32(s0) + u32(v0));
        v1 = 0x30000;
        a3 = 0;
        a1 = 0x343fd;
        v1 = 0x260000;
        a0 = 0x269ec3;
        goto L_3d3720;
    L_3d3700:;
        a2 = lbu(u32(t1));
        v1 = bozo::mult(ctx->hi, ctx->lo, u32(t2), u32(a1));
        a3 = sx32(u32(a3) + 1);
        v1 = sx32(u32(v1) + u32(a0));
        a2 = sx32(u32(a2) << 8);
        v1 = sx32(u32(v1) >> 1);
        t2 = sx32(u32(a2) + u32(v1));
        t1 = sx32(u32(t1) + 1);
    L_3d3720:;
        v1 = s64(a3) < s64(t0) ? 1u : 0u;
        if(v1 != 0){if(call.checkpoint(32,0x3d3700)){call.left=true;return;} goto L_3d3700;}
        v1 = lw(u32(s3) + 0x18);
        if(t2 == v1){
            v0 = sx32(u32(v0) + 0x75f1);
            v1 = 0x5f60000;
            a0 = s64(v0) < 30193ll ? 1u : 0u;
            a1 = 0x5f656f0;
            a2 = 0x75f1;
            a0 = a0 & 0xff;
            if (a0 != 0) v0 = a2;
            v1 = 0x5f60000;
            a0 = 0x5f656f1;
            a0 = s64(v0) < s64(a0) ? 1u : 0u;
            v1 = 0x37ce0000;
            a0 = a0 & 0xff;
            v1 = 0x37ce67a3;
            if (a0 == 0) v0 = a1;
            v0 = sx32(u32(v0) - 0x75f1);
            v0 = v0 ^ v1;
            sw(u32(s3) + 0x6c, u32(v0));
            if(call.guest(0x10c740,0x3d3780))return;   // operator new (record)
        L_3d3780:;
            v0 = sx32(u32(v0) - 0x3b1);
            t1 = sx32(u32(s3) + 0x24);
            sw(u32(s3) + 4, u32(v0));
            v0 = sx32(u32(s3) + 0xd6);
            a1 = lw(u32(s3) + 4);
            t0 = sx32(u32(v0) - u32(t1));
            v0 = 0x30000;
            a0 = 0x343fd;
            v0 = 0x260000;
            v1 = 0x269ec3;
            v0 = a1 & 0x6e;
            sb(u32(s3) + 0x24, u32(v0));
            a3 = lw(u32(s3) + 4);
            a2 = 0;
            goto L_3d37e0;
        L_3d37c0:;
            a1 = lbu(u32(t1));
            v0 = bozo::mult(ctx->hi, ctx->lo, u32(a3), u32(a0));
            a2 = sx32(u32(a2) + 1);
            v0 = sx32(u32(v0) + u32(v1));
            a1 = sx32(u32(a1) << 8);
            v0 = sx32(u32(v0) >> 1);
            a3 = sx32(u32(a1) + u32(v0));
            t1 = sx32(u32(t1) + 1);
        L_3d37e0:;
            v0 = s64(a2) < s64(t0) ? 1u : 0u;
            if(v0 != 0){if(call.checkpoint(32,0x3d37c0)){call.left=true;return;} goto L_3d37c0;}
            sw(u32(s3) + 0x18, u32(a3));
        }
        v1 = lw(u32(s2) + 0x28);
        v0 = 0x31f50000;
        at = 0x370000;
        v0 = 0x31f595c3;
        v0 = v1 ^ v0;
        v0 = s0 ^ v0;
        sw(u32(s2) + 0x424, u32(v0));
        v0 = lw(0x36d880);   // the battle system
        a0 = lw(u32(v0) + 0xfc);
        if(call.direct(0x4d4870,0x3d3818))return;
    L_3d3818:;
        v1 = sx32(u32(v0) + 0x385);
        v0 = s64(v1) < 906ll ? 1u : 0u;
        s0 = 0x1075;
        if(v0 != 0){
            v0 = 0x385;
            s0 = 0x1057;
            if(v1 == v0){
                goto L_3d3908;
            }
            at = 0x370000;
            v0 = lw(0x36d880);   // the battle system
            v1 = lw(u32(v0) + 0x68);
            a1 = lhu(u32(v0) + 0x54);
            a0 = lw(u32(v0) + 0x60);
            v1 = lw(u32(v1) + 0x19c);
            v0 = lw(u32(v0) + 0x84);
            v1 = v1 << 45;
            v1 = v1 >> 57;
            v1 = a0 ^ v1;
            v0 = sx32(u32(v0) + u32(v1));
            v0 = v0 & 0xffff;
            s0 = 0;
            if(a1 == v0){
                v0 = 0x2c160000;
                v0 = 0x2c167e89;
                s0 = a0 ^ v0;
            }
            v0 = sx32(u32(s0) << 4);
            a0 = sx32(u32(v0) + u32(s0));
            v0 = 0xffffffff9e650000ull;
            v1 = 0xffffffff9e65299dull;
            v0 = sx32(u32(a0) << 2);
            a0 = sx32(u32(a0) + u32(v0));
            a1 = sx32(u32(a0) << 1);
            v0 = 0x78780000;
            bozo::mult(ctx->hi, ctx->lo, u32(v1), u32(a1));
            a0 = sx32(u32(a1) >> 31);
            v0 = 0x78787879;
            v1 = ctx->hi;
            v1 = sx32(u32(v1) + u32(a1));
            v1 = sx32(static_cast<uint32_t>(s32(v1) >> 17));
            v1 = sx32(u32(v1) + u32(a0));
            s0 = sx32(0 + u32(v1));
            bozo::mult(ctx->hi, ctx->lo, u32(v0), u32(s0));
            v1 = sx32(u32(s0) >> 31);
            v0 = ctx->hi;
            v0 = sx32(static_cast<uint32_t>(s32(v0) >> 3));
            v0 = sx32(u32(v0) + u32(v1));
            s0 = sx32(u32(v0) + 0x1057);
            at = s64(s0) < 4184ll ? 1u : 0u;
            if(at == 0) goto L_3d3908;
            s0 = 0x1058;
        }
    L_3d3908:;
        at = 0x370000;
        v0 = lw(0x36d880);   // the battle system
        v1 = lw(u32(v0) + 0x68);
        a2 = lhu(u32(v0) + 0x54);
        a1 = lw(u32(v0) + 0x60);
        v1 = lw(u32(v1) + 0x19c);
        v0 = lw(u32(v0) + 0x84);
        v1 = v1 << 45;
        a0 = v1 >> 57;
        v1 = a1 ^ a0;
        v0 = sx32(u32(v0) + u32(v1));
        v0 = v0 & 0xffff;
        s0 = sx32(u32(s0) - 0x1057);
        if(a2 != v0){
            v0 = 0;
        }else{
            v0 = sx32(u32(a0) - 5);
        }
        v0 = v0 ^ 0xc73;
        sw(u32(s2) + 0x434, u32(v0));
        at = 0x370000;
        v0 = s0 ^ 0x31b5;
        sw(u32(s2) + 0x438, u32(v0));
        v0 = lw(0x36d880);   // the battle system
        v1 = lw(u32(v0) + 0x68);
        a2 = lhu(u32(v0) + 0x54);
        a1 = lw(u32(v0) + 0x60);
        v1 = lw(u32(v1) + 0x19c);
        v0 = lw(u32(v0) + 0x84);
        v1 = v1 << 45;
        a0 = v1 >> 57;
        v1 = a1 ^ a0;
        v0 = sx32(u32(v0) + u32(v1));
        v0 = v0 & 0xffff;
        if(a2 != v0){
            v0 = 0;
        }else{
            v0 = sx32(u32(a0) - 5);
        }
        at = 0x370000;
        a1 = lw(0x36d880);   // the battle system
        s0 = sx32(u32(s0) + u32(v0));
        s0 = sx32(u32(s0) + 0x2676);
        v1 = 0x2676;
        v0 = s64(s0) < 9846ll ? 1u : 0u;
        a3 = 0x26c6;
        v0 = v0 & 0xff;
        a2 = 0;
        if (v0 != 0) s0 = v1;
        v1 = s64(s0) < 9927ll ? 1u : 0u;
        v0 = 0x30000;
        s3 = lw(u32(a1) + 0x8c);
        v1 = v1 & 0xff;
        a0 = 0x343fd;
        if (v1 == 0) s0 = a3;
        v0 = 0x260000;
        if (!call.native(0x3d39ec)) { s0 = sx32(u32(s0) - 0x2676); }
        v1 = 0x269ec3;
        t1 = lw(u32(s3) + 4);
        a1 = sx32(u32(s3) + 0xd6);
        v0 = sx32(u32(s3) + 0x24);
        t0 = sx32(u32(s3) + 0x24);
        a3 = sx32(u32(a1) - u32(v0));
        goto L_3d3a30;
    L_3d3a10:;
        a1 = lbu(u32(t0));
        v0 = bozo::mult(ctx->hi, ctx->lo, u32(t1), u32(a0));
        a2 = sx32(u32(a2) + 1);
        v0 = sx32(u32(v0) + u32(v1));
        a1 = sx32(u32(a1) << 8);
        v0 = sx32(u32(v0) >> 1);
        t1 = sx32(u32(a1) + u32(v0));
        t0 = sx32(u32(t0) + 1);
    L_3d3a30:;
        v0 = s64(a2) < s64(a3) ? 1u : 0u;
        if(v0 != 0){if(call.checkpoint(32,0x3d3a10)){call.left=true;return;} goto L_3d3a10;}
        v0 = lw(u32(s3) + 0x18);
        {const bool c=t1 == v0; v0 = 0;
            if(!c){
            }else{
                v1 = lw(u32(s3) + 0x28);
                v0 = 0xfffffffffffe0000ull;
                v0 = 0xfffffffffffeeb01ull;
                v1 = v1 << 40;
                v1 = v1 >> 40;
                v0 = sx32(u32(v1) + u32(v0));
            }
        }
        t1 = sx32(u32(s3) + 0x24);
        v1 = sx32(u32(s3) + 0xd6);
        t2 = lw(u32(s3) + 4);
        t0 = sx32(u32(v1) - u32(t1));
        v0 = sx32(u32(s0) + u32(v0));
        v1 = 0x30000;
        a3 = 0;
        a1 = 0x343fd;
        v1 = 0x260000;
        a0 = 0x269ec3;
        goto L_3d3ab8;
    L_3d3a98:;
        a2 = lbu(u32(t1));
        v1 = bozo::mult(ctx->hi, ctx->lo, u32(t2), u32(a1));
        a3 = sx32(u32(a3) + 1);
        v1 = sx32(u32(v1) + u32(a0));
        a2 = sx32(u32(a2) << 8);
        v1 = sx32(u32(v1) >> 1);
        t2 = sx32(u32(a2) + u32(v1));
        t1 = sx32(u32(t1) + 1);
    L_3d3ab8:;
        v1 = s64(a3) < s64(t0) ? 1u : 0u;
        if(v1 != 0){if(call.checkpoint(32,0x3d3a98)){call.left=true;return;} goto L_3d3a98;}
        v1 = lw(u32(s3) + 0x18);
        a0 = 0xd0000;
        if(t2 == v1){
            v1 = 0xd0000;
            a0 = 0xdb764;
            a1 = 0xdb764;
            v0 = sx32(u32(v0) + u32(a0));
            v1 = 0xd0000;
            a0 = 0xdb764;
            v1 = 0xa60000;
            a0 = s64(v0) < s64(a0) ? 1u : 0u;
            a2 = 0xa64de3;
            a0 = a0 & 0xff;
            v1 = 0xa60000;
            if (a0 != 0) v0 = a1;
            v1 = 0xa64de4;
            a0 = s64(v0) < s64(v1) ? 1u : 0u;
            a1 = a0 & 0xff;
            v1 = 0xfffffffffff20000ull;
            a0 = 0xfffffffffff2489cull;
            if (a1 == 0) v0 = a2;
            v0 = sx32(u32(v0) + u32(a0));
            v1 = 0x10000;
            a0 = lw(u32(s3) + 0x28);
            v1 = 0x114ff;
            v0 = sx32(u32(v0) + u32(v1));
            v1 = v0 << 40;
            v0 = 0xffffffffff000000ull;
            v1 = v1 >> 40;
            v0 = a0 & v0;
            v0 = v0 | v1;
            sw(u32(s3) + 0x28, u32(v0));
            if(call.guest(0x10c740,0x3d3b48))return;   // operator new (record)
        L_3d3b48:;
            v0 = sx32(u32(v0) - 0x3b1);
            t1 = sx32(u32(s3) + 0x24);
            sw(u32(s3) + 4, u32(v0));
            v0 = sx32(u32(s3) + 0xd6);
            a1 = lw(u32(s3) + 4);
            t0 = sx32(u32(v0) - u32(t1));
            v0 = 0x30000;
            a0 = 0x343fd;
            v0 = 0x260000;
            v1 = 0x269ec3;
            v0 = a1 & 0x6e;
            sb(u32(s3) + 0x24, u32(v0));
            a3 = lw(u32(s3) + 4);
            a2 = 0;
            goto L_3d3ba8;
        L_3d3b88:;
            a1 = lbu(u32(t1));
            v0 = bozo::mult(ctx->hi, ctx->lo, u32(a3), u32(a0));
            a2 = sx32(u32(a2) + 1);
            v0 = sx32(u32(v0) + u32(v1));
            a1 = sx32(u32(a1) << 8);
            v0 = sx32(u32(v0) >> 1);
            a3 = sx32(u32(a1) + u32(v0));
            t1 = sx32(u32(t1) + 1);
        L_3d3ba8:;
            v0 = s64(a2) < s64(t0) ? 1u : 0u;
            if(v0 != 0){if(call.checkpoint(32,0x3d3b88)){call.left=true;return;} goto L_3d3b88;}
            sw(u32(s3) + 0x18, u32(a3));
        }
        t1 = lw(u32(s3) + 4);
        v1 = 0x30000;
        t0 = sx32(u32(s3) + 0x24);
        v0 = sx32(u32(s3) + 0xd6);
        a0 = 0x343fd;
        a3 = sx32(u32(v0) - u32(t0));
        a2 = 0;
        v0 = 0x260000;
        v1 = 0x269ec3;
        goto L_3d3c00;
    L_3d3be0:;
        a1 = lbu(u32(t0));
        v0 = bozo::mult(ctx->hi, ctx->lo, u32(t1), u32(a0));
        a2 = sx32(u32(a2) + 1);
        v0 = sx32(u32(v0) + u32(v1));
        a1 = sx32(u32(a1) << 8);
        v0 = sx32(u32(v0) >> 1);
        t1 = sx32(u32(a1) + u32(v0));
        t0 = sx32(u32(t0) + 1);
    L_3d3c00:;
        v0 = s64(a2) < s64(a3) ? 1u : 0u;
        if(v0 != 0){if(call.checkpoint(32,0x3d3be0)){call.left=true;return;} goto L_3d3be0;}
        v0 = lw(u32(s3) + 0x18);
        {const bool c=t1 == v0; v0 = 0;
            if(!c){
            }else{
                v0 = lw(u32(s3) + 0x78);
                v0 = v0 << 33;
                v0 = v0 >> 47;
                v0 = sx32(u32(v0) - 0x49f7);
            }
        }
        t1 = sx32(u32(s3) + 0x24);
        v1 = sx32(u32(s3) + 0xd6);
        t2 = lw(u32(s3) + 4);
        t0 = sx32(u32(v1) - u32(t1));
        v0 = sx32(u32(s0) + u32(v0));
        v1 = 0x30000;
        a3 = 0;
        a1 = 0x343fd;
        v1 = 0x260000;
        a0 = 0x269ec3;
        goto L_3d3c80;
    L_3d3c60:;
        a2 = lbu(u32(t1));
        v1 = bozo::mult(ctx->hi, ctx->lo, u32(t2), u32(a1));
        a3 = sx32(u32(a3) + 1);
        v1 = sx32(u32(v1) + u32(a0));
        a2 = sx32(u32(a2) << 8);
        v1 = sx32(u32(v1) >> 1);
        t2 = sx32(u32(a2) + u32(v1));
        t1 = sx32(u32(t1) + 1);
    L_3d3c80:;
        v1 = s64(a3) < s64(t0) ? 1u : 0u;
        if(v1 != 0){if(call.checkpoint(32,0x3d3c60)){call.left=true;return;} goto L_3d3c60;}
        v1 = lw(u32(s3) + 0x18);
        a0 = 0x80000;
        if(t2 == v1){
            v1 = 0x80000;
            a0 = 0x8b277;
            a2 = 0x8b277;
            v0 = sx32(u32(v0) + u32(a0));
            v1 = 0x80000;
            a0 = 0x8b277;
            v1 = 0xa0000;
            a0 = s64(v0) < s64(a0) ? 1u : 0u;
            a1 = 0xa3916;
            a0 = a0 & 0xff;
            v1 = 0xa0000;
            if (a0 != 0) v0 = a2;
            v1 = 0xa3917;
            a0 = s64(v0) < s64(v1) ? 1u : 0u;
            a0 = a0 & 0xff;
            v1 = 0xfffffffffff70000ull;
            if (a0 == 0) v0 = a1;
            v1 = 0xfffffffffff74d89ull;
            a0 = lw(u32(s3) + 0x78);
            v0 = sx32(u32(v0) + u32(v1));
            v1 = 0xffffffff80000000ull;
            a1 = sx32(u32(v0) + 0x49f7);
            v0 = 0xffffffff80003fffull;
            v1 = a1 << 47;
            v1 = v1 >> 47;
            v1 = sx32(u32(v1) << 14);
            v0 = a0 & v0;
            v0 = v0 | v1;
            sw(u32(s3) + 0x78, u32(v0));
            if(call.guest(0x10c740,0x3d3d10))return;   // operator new (record)
        L_3d3d10:;
            v0 = sx32(u32(v0) - 0x3b1);
            t1 = sx32(u32(s3) + 0x24);
            sw(u32(s3) + 4, u32(v0));
            v0 = sx32(u32(s3) + 0xd6);
            a1 = lw(u32(s3) + 4);
            t0 = sx32(u32(v0) - u32(t1));
            v0 = 0x30000;
            a0 = 0x343fd;
            v0 = 0x260000;
            v1 = 0x269ec3;
            v0 = a1 & 0x6e;
            sb(u32(s3) + 0x24, u32(v0));
            a3 = lw(u32(s3) + 4);
            a2 = 0;
            goto L_3d3d70;
        L_3d3d50:;
            a1 = lbu(u32(t1));
            v0 = bozo::mult(ctx->hi, ctx->lo, u32(a3), u32(a0));
            a2 = sx32(u32(a2) + 1);
            v0 = sx32(u32(v0) + u32(v1));
            a1 = sx32(u32(a1) << 8);
            v0 = sx32(u32(v0) >> 1);
            a3 = sx32(u32(a1) + u32(v0));
            t1 = sx32(u32(t1) + 1);
        L_3d3d70:;
            v0 = s64(a2) < s64(t0) ? 1u : 0u;
            if(v0 != 0){if(call.checkpoint(32,0x3d3d50)){call.left=true;return;} goto L_3d3d50;}
            sw(u32(s3) + 0x18, u32(a3));
        }
        v1 = lw(u32(s2) + 0x4a4);
        v0 = 0x112e0000;
        at = 0x370000;
        v0 = 0x112e4667;
        v1 = s0 ^ v1;
        sw(u32(s2) + 0x430, u32(v1));
        a0 = lw(u32(s2) + 0x430);
        v1 = lw(u32(s2) + 0x424);
        v1 = sx32(u32(a0) + u32(v1));
        v0 = v1 ^ v0;
        sw(u32(s2) + 0x410, u32(v0));
        v0 = lw(0x36d880);   // the battle system
        a1 = lw(u32(v0) + 0x90);
        v0 = lw(u32(v0) + 0x68);
        a0 = lw(u32(v0) + 0x180);
        v1 = lw(u32(v0) + 0xec);
        v0 = lw(u32(v0) + 0x190);
        v1 = v1 ^ a0;
        v0 = sx32(u32(v0) + u32(v1));
        if(a1 != v0){
            a0 = 0;
        }else{
            v0 = 0x5b9a0000;
            v0 = 0x5b9ae365;
            a0 = a0 ^ v0;
        }
        at = 0x370000;
        v0 = lw(0x36d880);   // the battle system
        v0 = lw(u32(v0) + 0x68);
        v0 = lbu(u32(v0) + 0x19f);
        v0 = v0 << 61;
        v0 = v0 >> 63;
        if(v0 != 0){
            a0 = sx32(u32(a0) << 1);
        }
        at = 0x370000;
        t5 = lw(0x36d880);   // the battle system
        t3 = 0;
        v0 = lw(u32(t5) + 0x68);
        a3 = lw(u32(t5) + 0x84);
        t2 = lw(u32(v0) + 0x194);
        t1 = lw(u32(v0) + 0x110);
        t0 = lw(u32(v0) + 0x114);
        a2 = lw(u32(v0) + 0x124);
        a1 = lw(u32(v0) + 0x118);
        v1 = lw(u32(v0) + 0x11c);
        t0 = sx32(u32(t1) + u32(t0));
        a3 = sx32(u32(a3) + u32(t0));
        a2 = sx32(u32(a2) + u32(a3));
        a1 = a1 ^ a2;
        v0 = lw(u32(v0) + 0x120);
        v1 = v1 ^ a1;
        v0 = v0 ^ v1;
        t4 = 1;
        if(t2 != v0){
            v1 = 0;
        }else{
            v0 = 2;
            goto L_3d3e88;
            if(t4 != v0){
                t4 = 0;
                goto L_3d3e90;
            }
        L_3d3e88:;
            t4 = 0;
        L_3d3e90:;
            at = s64(t3) < 3ll ? 1u : 0u;
            if(s64(t3) >= 0){
                if(at != 0) goto L_3d3ea8;
            }
            t3 = 0;
        L_3d3ea8:;
            v1 = lw(u32(t5) + 0x68);
            v0 = 0;
            v0 = 0;
            v0 = 0;
            v0 = 0;
            v0 = sx32(u32(v0) + u32(v1));
            v1 = lw(u32(v0) + 0x110);
        }
        v0 = 0x8000000;
        v0 = v1 & v0;
        if(v0 != 0){
            a0 = sx32(u32(a0) << 1);
        }
        at = 0x370000;
        v0 = lw(0x36d880);   // the battle system
        v0 = lw(u32(v0) + 0x68);
        v0 = lbu(u32(v0) + 0x19c);
        v0 = v0 & 1;
        {const bool c=v0 == 0; v0 = 0x55550000;
            if(!c){
                v1 = sx32(u32(a0) >> 31);
                v0 = 0x55555556;
                bozo::mult(ctx->hi, ctx->lo, u32(v0), u32(a0));
                v0 = ctx->hi;
                a0 = sx32(u32(v0) + u32(v1));
            }
        }
        at = 0x370000;
        t5 = lw(0x36d880);   // the battle system
        t3 = 0;
        v0 = lw(u32(t5) + 0x68);
        a3 = lw(u32(t5) + 0x84);
        t2 = lw(u32(v0) + 0x194);
        t1 = lw(u32(v0) + 0x110);
        t0 = lw(u32(v0) + 0x114);
        a2 = lw(u32(v0) + 0x124);
        a1 = lw(u32(v0) + 0x118);
        v1 = lw(u32(v0) + 0x11c);
        t0 = sx32(u32(t1) + u32(t0));
        a3 = sx32(u32(a3) + u32(t0));
        a2 = sx32(u32(a2) + u32(a3));
        a1 = a1 ^ a2;
        v0 = lw(u32(v0) + 0x120);
        v1 = v1 ^ a1;
        v0 = v0 ^ v1;
        t4 = 1;
        if(t2 != v0){
            v1 = 0;
        }else{
            v0 = 2;
            goto L_3d3f88;
            if(t4 != v0){
                t4 = 0;
                goto L_3d3f90;
            }
        L_3d3f88:;
            t4 = 0;
        L_3d3f90:;
            at = s64(t3) < 3ll ? 1u : 0u;
            if(s64(t3) >= 0){
                if(at != 0) goto L_3d3fa8;
            }
            t3 = 0;
        L_3d3fa8:;
            v1 = lw(u32(t5) + 0x68);
            v0 = 0;
            v0 = 0;
            v0 = 0;
            v0 = 0;
            v0 = sx32(u32(v0) + u32(v1));
            v1 = lw(u32(v0) + 0x110);
        }
        v0 = 0x4000000;
        v0 = v1 & v0;
        if(v0 != 0){
            a0 = 0;
        }
        v0 = 0x460;
        v0 = 0x460;
        v0 = 0x40000;
        v1 = 0x4d060;
        v0 = 0x40000;
        a0 = sx32(u32(a0) + u32(v1));
        a2 = 0x4d060;
        v1 = 0x40000;
        v0 = 0x770000;
        v1 = 0x4d060;
        a3 = 0x774140;
        v1 = s64(a0) < s64(v1) ? 1u : 0u;
        a1 = v1 & 0xff;
        v0 = 0x770000;
        v1 = 0x774141;
        if (a1 != 0) a0 = a2;
        v0 = 0xfffffffffffb0000ull;
        a1 = s64(a0) < s64(v1) ? 1u : 0u;
        v1 = 0xfffffffffffb2fa0ull;
        a2 = lw(u32(s2) + 0x4a4);
        v0 = a1 & 0xff;
        if (v0 == 0) a0 = a3;
        v0 = 0x75e10000;
        a0 = sx32(u32(a0) + u32(v1));
        a1 = 0x75e1f6cb;
        v1 = 0xffffffffea0e0000ull;
        v0 = a0;
        v1 = 0xffffffffea0ea0ebull;
        bozo::mult(ctx->hi, ctx->lo, u32(v1), u32(v0));
        a2 = a2 ^ a1;
        a0 = a0 ^ a2;
        t0 = sx32(u32(v0) >> 31);
        sw(u32(s2) + 0x428, u32(a0));
        a3 = 0x460;
        v1 = sx32(u32(s0) << 3);
        a1 = sx32(u32(v1) - u32(s0));
        v1 = sx32(u32(a1) << 2);
        v1 = sx32(u32(v1) - u32(a1));
        a1 = sx32(u32(v1) + 0x460);
        v1 = sx32(u32(s0) << 3);
        a0 = sx32(u32(v1) - u32(s0));
        v1 = 0xffffffffea0e0000ull;
        t3 = 0xffffffffea0ea0ebull;
        v1 = sx32(u32(a0) << 2);
        v1 = sx32(u32(v1) - u32(a0));
        a2 = ctx->hi;
        t4 = sx32(u32(v1) + 0x460);
        v1 = 0x20000;
        t2 = 0x2e76b;
        a0 = sx32(u32(a2) + u32(v0));
        v1 = 0x20000;
        a0 = sx32(static_cast<uint32_t>(s32(a0) >> 10));
        a2 = 0x750000;
        a0 = sx32(u32(a0) + u32(t0));
        v1 = 0x2e76b;
        a0 = bozo::mult(ctx->hi, ctx->lo, u32(a0), u32(a1));
        bozo::div(ctx->hi, ctx->lo, u32(v0), u32(a3));
        a1 = 0x20000;
        t1 = 0x2e76b;
        a1 = 0x750000;
        t0 = 0x75584c;
        a1 = 0xfffffffffffd0000ull;
        t5 = ctx->hi;
        v0 = 0x75584b;
        a3 = 0xfffffffffffd1895ull;
        a2 = lw(u32(s2) + 0x28);
        a1 = 0x3b9c0000;
        t5 = bozo::mult(ctx->hi1, ctx->lo1, u32(t5), u32(t4));
        a1 = 0x3b9cf91a;
        bozo::mult(ctx->hi, ctx->lo, u32(t3), u32(t5));
        t4 = sx32(u32(t5) >> 31);
        t3 = ctx->hi;
        t3 = sx32(u32(t3) + u32(t5));
        t3 = sx32(static_cast<uint32_t>(s32(t3) >> 10));
        t3 = sx32(u32(t3) + u32(t4));
        a0 = sx32(u32(a0) + u32(t3));
        a0 = sx32(u32(a0) + u32(t2));
        t1 = s64(a0) < s64(t1) ? 1u : 0u;
        t1 = t1 & 0xff;
        if (t1 != 0) a0 = v1;
        v1 = s64(a0) < s64(t0) ? 1u : 0u;
        v1 = v1 & 0xff;
        if (v1 == 0) a0 = v0;
        a0 = sx32(u32(a0) + u32(a3));
        if (!call.native(0x3d4134)) { v0 = a0 ^ a2; }
        sw(u32(s2) + 0x42c, u32(v0));
        v1 = lw(u32(s2) + 0x428);
        v0 = lw(u32(s2) + 0x42c);
        v0 = sx32(u32(v1) - u32(v0));
        v0 = sx32(u32(v0) + 0x3a7b);
        v0 = v0 ^ a1;
        sw(u32(s2) + 0x414, u32(v0));
    }
    v1 = lbu(u32(s2) + 0x4ac);
    v0 = v1 << 61;
    v0 = v0 >> 63;
    {const bool c=v0 != 0; v0 = v1 << 60;
        if(!c){
            v0 = v0 >> 63;
            if(v0 != 0) goto L_3d4188;
            v0 = 1;
            sw(u32(s2) + 0x20, u32(v0));
            goto L_3d4190;
        }
    }
L_3d4188:;
    v0 = 5;
    sw(u32(s2) + 0x20, u32(v0));
L_3d4190:;
    v1 = lbu(u32(s2) + 0x4ac);
    v0 = v1 << 61;
    v0 = v0 >> 63;
    {const bool c=v0 == 0; v0 = v1 << 58;
        if(!c){
            v0 = v0 >> 63;
            if(v0 == 0) goto L_3d4290;
        }
    }
    a0 = 0x44;
    a1 = 0;
    if(call.guest(0x100ab0,0x3d41bc))return;   // operator new
L_3d41bc:;
    a0 = 0x170000;
    if(v0 != 0){
        v1 = 0x170000;
        a0 = 0x16e6d0;
        v1 = 0x16e6e0;
        sw(u32(v0), u32(a0));
        sw(u32(v0), u32(v1));
        a0 = 0x170000;
        sw(u32(v0) + 4, 0);
        v1 = 0x170000;
        a0 = 0x16e6f0;
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a0));
        v1 = 0x16f2b0;
        sb(u32(v0) + 0xe, 0);
        sb(u32(v0) + 0xf, 0);
        sw(u32(v0) + 0x10, 0);
        sw(u32(v0), u32(v1));
        sw(u32(v0) + 0x14, 0);
        sw(u32(v0) + 0x24, 0);
        sw(u32(v0) + 0x28, 0);
        sw(u32(v0) + 0x2c, 0);
        sw(u32(v0) + 0x34, 0);
        sw(u32(v0) + 0x38, 0);
        sw(u32(v0) + 0x3c, 0);
        sb(u32(v0) + 0x40, 0);
        sb(u32(v0) + 0x41, 0);
        sb(u32(v0) + 0x42, 0);
    }
    s0 = v0;
    v0 = lbu(u32(s2) + 0x4ac);
    v0 = v0 << 58;
    v0 = v0 >> 63;
    a0 = s0;
    if(v0 != 0){
        a1 = 1;
        a2 = 0;
        if(call.direct(0x3ce9d0,0x3d4254))return;
    L_3d4254:;
    }else{
        a0 = s0;
        a1 = 0;
        a2 = 0;
        if(call.direct(0x3ce9d0,0x3d4270))return;
    }
L_3d4270:;
    at = 0x360000;
    a0 = lw(0x35dde8);   // the scene table
    a1 = s0;
    t9 = lw(u32(a0) + 0x10);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3d428c))return;
L_3d428c:;
    sw(u32(s2) + 0x450, u32(s0));
L_3d4290:;
    v1 = lbu(u32(s2) + 0x4ac);
    v0 = v1 & 1;
    {const bool c=v0 != 0; v0 = v1 << 62; if(c){goto L_3d43a8;}}
    v0 = v0 >> 63;
    at = 0x370000;
    if(v0 == 0){
        v0 = lw(0x36d880);   // the battle system
        v0 = lbu(u32(v0) + 0x53);
        v0 = v0 << 62;
        v0 = v0 >> 63;
        a0 = 0x44;
        if(v0 != 0) goto L_3d43a8;
        a1 = 0;
        if(call.guest(0x100ab0,0x3d42cc))return;   // operator new
    L_3d42cc:;
        a0 = 0x170000;
        if(v0 != 0){
            v1 = 0x170000;
            a0 = 0x16e6d0;
            v1 = 0x16e6e0;
            sw(u32(v0), u32(a0));
            sw(u32(v0), u32(v1));
            a0 = 0x170000;
            sw(u32(v0) + 4, 0);
            v1 = 0x170000;
            a0 = 0x16e6f0;
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a0));
            v1 = 0x16f2b0;
            sb(u32(v0) + 0xe, 0);
            sb(u32(v0) + 0xf, 0);
            sw(u32(v0) + 0x10, 0);
            sw(u32(v0), u32(v1));
            sw(u32(v0) + 0x14, 0);
            sw(u32(v0) + 0x24, 0);
            sw(u32(v0) + 0x28, 0);
            sw(u32(v0) + 0x2c, 0);
            sw(u32(v0) + 0x34, 0);
            sw(u32(v0) + 0x38, 0);
            sw(u32(v0) + 0x3c, 0);
            sb(u32(v0) + 0x40, 0);
            sb(u32(v0) + 0x41, 0);
            sb(u32(v0) + 0x42, 0);
        }
        a2 = 1;
        s0 = v0;
        if(s1 == a2){
            v0 = 6;
            a0 = s0;
            sw(u32(s2) + 0x43c, u32(v0));
            a1 = 2;
            a2 = 0;
            if(call.direct(0x3ce9d0,0x3d4364))return;
        L_3d4364:;
        }else{
            v0 = 0x2f;
            sw(u32(s2) + 0x43c, u32(v0));
            a0 = s0;
            a1 = 2;
            if(call.direct(0x3ce9d0,0x3d4384))return;
        L_3d4384:;
        }
        at = 0x360000;
        a0 = lw(0x35dde8);   // the scene table
        a1 = s0;
        t9 = lw(u32(a0) + 0x10);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3d43a4))return;
    L_3d43a4:;
        sw(u32(s2) + 0x454, u32(s0));
    }
L_3d43a8:;
    v0 = lbu(u32(s2) + 0x4ac);
    v0 = v0 << 61;
    v0 = v0 >> 63;
    at = 0x370000;
    if(v0 == 0){
        s4 = 0;
        v0 = lw(0x36d880);   // the battle system
        v0 = lw(u32(v0) + 0x68);
        s5 = lw(u32(v0) + 0xe8);
        s3 = 0x68;
        goto L_3d45f0;
    L_3d43d8:;
        v0 = sx32(u32(s3) << 2);
        v0 = sx32(u32(v0) + u32(s5));
        s1 = lw(u32(v0) - 0x16c);
        if(s1 != 0){
            v0 = 1;
            if(s1 != 0){
                v0 = lw(u32(s1) + 0x818);
                if(v0 == 0){
                    v0 = 1;
                    goto L_3d4470;
                }
                a2 = lw(u32(v0) + 0x14);
                a1 = lhu(u32(v0) + 0x62);
                a0 = lw(u32(v0) + 0x30);
                v1 = lw(u32(v0) + 4);
                a0 = sx32(u32(a1) + u32(a0));
                v0 = lw(u32(v0) + 0x1c);
                v1 = v1 ^ a0;
                v0 = v0 ^ v1;
                if(a2 != v0){
                    v0 = 0x120;
                }else{
                    v0 = a1 ^ 0xa9c3;
                }
                v0 = v0 & 0x20;
                if(v0 != 0){
                    v0 = 1;
                    goto L_3d4470;
                }
                v0 = 0;
            }
        L_3d4470:;
            if(v0 != 0) goto L_3d45e8;
            v0 = 0;
            if(s1 != 0){
                v0 = lbu(u32(s1) + 0x1008);
                v0 = v0 << 62;
                v0 = v0 >> 63;
                v0 = v0 & 0xff;
            }
            if(v0 == 0) goto L_3d45e8;
            v0 = lw(u32(s1) + 0x818);
            a2 = lw(u32(v0) + 0x14);
            a1 = lhu(u32(v0) + 0x62);
            a0 = lw(u32(v0) + 0x30);
            v1 = lw(u32(v0) + 4);
            a0 = sx32(u32(a1) + u32(a0));
            v0 = lw(u32(v0) + 0x1c);
            v1 = v1 ^ a0;
            v0 = v0 ^ v1;
            {const bool c=a2 == v0; v0 = 0x120;
                if(!c){
                }else{
                    v0 = a1 ^ 0xa9c3;
                }
            }
            v0 = v0 & 0x800;
            if(v0 != 0) goto L_3d45e8;
            v0 = sx32(u32(s4) << 2);
            v0 = sx32(u32(v0) + u32(s2));
            sw(u32(v0) + 0x478, u32(s1));
            v0 = lbu(u32(s2) + 0x4ad);
            v0 = v0 << 61;
            v0 = v0 >> 63;
            a0 = 0x44;
            if(v0 == 0){
                a1 = 0;
                if(call.guest(0x100ab0,0x3d4514))return;   // operator new
            L_3d4514:;
                a0 = 0x170000;
                if(v0 != 0){
                    v1 = 0x170000;
                    a0 = 0x16e6d0;
                    v1 = 0x16e6e0;
                    sw(u32(v0), u32(a0));
                    sw(u32(v0), u32(v1));
                    a0 = 0x170000;
                    sw(u32(v0) + 4, 0);
                    v1 = 0x170000;
                    a0 = 0x16e6f0;
                    sw(u32(v0) + 8, 0);
                    sw(u32(v0), u32(a0));
                    v1 = 0x16f2b0;
                    sb(u32(v0) + 0xe, 0);
                    sb(u32(v0) + 0xf, 0);
                    sw(u32(v0) + 0x10, 0);
                    sw(u32(v0), u32(v1));
                    sw(u32(v0) + 0x14, 0);
                    sw(u32(v0) + 0x24, 0);
                    sw(u32(v0) + 0x28, 0);
                    sw(u32(v0) + 0x2c, 0);
                    sw(u32(v0) + 0x34, 0);
                    sw(u32(v0) + 0x38, 0);
                    sw(u32(v0) + 0x3c, 0);
                    sb(u32(v0) + 0x40, 0);
                    sb(u32(v0) + 0x41, 0);
                    sb(u32(v0) + 0x42, 0);
                }
                s0 = v0;
                v0 = lw(u32(s1) + 0x818);
                a0 = s0;
                a1 = 3;
                v1 = lh(u32(v0));
                v0 = lw(u32(v0) + 0x1c);
                v1 = v1 ^ 0x3f97;
                v0 = v0 & 0x7fff;
                v0 = v0 ^ 0x3b9a;
                a2 = v1 ^ v0;
                if(call.direct(0x3ce9d0,0x3d45b4))return;
            L_3d45b4:;
                at = 0x360000;
                a1 = s0;
                a0 = lw(0x35dde8);   // the scene table
                t9 = lw(u32(a0) + 0x10);
                t9 = lw(u32(t9) + 0x24);
                a2 = -1;
                if(call.guest(u32(t9),0x3d45d0))return;
            L_3d45d0:;
                v0 = sx32(u32(s4) << 2);
                v0 = sx32(u32(v0) + u32(s2));
                sw(u32(v0) + 0x468, u32(s0));
            }
            s4 = sx32(u32(s4) + 1);
        }
    L_3d45e8:;
        s3 = sx32(u32(s3) + 1);
    L_3d45f0:;
        v0 = s64(s3) < 108ll ? 1u : 0u;
        if(v0 != 0){if(call.checkpoint(32,0x3d43d8)){call.left=true;return;} goto L_3d43d8;}
        sw(u32(s2) + 0x48c, u32(s4));
        at = 0x370000;
        v0 = lw(0x36d880);   // the battle system
        s0 = lw(u32(v0) + 0x100);
        if(s0 != 0){
            v0 = 1;
            if(s0 != 0){
                v0 = lw(u32(s0) + 0x818);
                if(v0 == 0){
                    v0 = 1;
                    goto L_3d4698;
                }
                a2 = lw(u32(v0) + 0x14);
                a1 = lhu(u32(v0) + 0x62);
                a0 = lw(u32(v0) + 0x30);
                v1 = lw(u32(v0) + 4);
                a0 = sx32(u32(a1) + u32(a0));
                v0 = lw(u32(v0) + 0x1c);
                v1 = v1 ^ a0;
                v0 = v0 ^ v1;
                if(a2 != v0){
                    v0 = 0x120;
                }else{
                    v0 = a1 ^ 0xa9c3;
                }
                v0 = v0 & 0x20;
                if(v0 != 0){
                    v0 = 1;
                    goto L_3d4698;
                }
                v0 = 0;
            }
        L_3d4698:;
            if(v0 != 0) goto L_3d46e8;
            v0 = 0;
            if(s0 != 0){
                v0 = lbu(u32(s0) + 0x1008);
                v0 = v0 << 62;
                v0 = v0 >> 63;
                v0 = v0 & 0xff;
            }
            at = 0x370000;
            if(v0 == 0) goto L_3d46e8;
            v0 = lw(0x36d880);   // the battle system
            a0 = lw(u32(v0) + 0x7c);
            a1 = 0;
            if(call.guest(0x35f040,0x3d46d8))return;
        L_3d46d8:;
            v0 = v0 & 0x500;
            if(v0 == 0) goto L_3d4780;
        }
    L_3d46e8:;
        at = 0x360000;
        a2 = lwu(0x35da00);   // the random seed
        v1 = 0x3c6e0000;
        v0 = 0x5b0000;
        a0 = 0x3c6ef35f;
        v0 = 0x5b644c;
        v1 = bozo::mult(ctx->hi, ctx->lo, u32(s4), u32(v0));
        a1 = a2 << 6;
        at = 0x360000;
        a1 = a1 + a2;
        v0 = 0x59a20000;
        a1 = a1 << 6;
        v0 = 0x59a2d531;
        a1 = a1 + a2;
        a1 = a1 << 2;
        a1 = a1 + a2;
        a1 = a1 << 2;
        a2 = a1 + a2;
        a1 = a2 << 2;
        a2 = a2 + a1;
        a1 = a2 << 2;
        a1 = a2 + a1;
        a0 = a1 + a0;
        a0 = a0 << 32;
        a0 = static_cast<uint64_t>(s64(a0) >> 32);
        bozo::divu(ctx->hi, ctx->lo, u32(a0), u32(v1));
        sw(0x35da00, u32(a0));   // the random seed
        v1 = ctx->hi;
        bozo::multu(ctx->hi, ctx->lo, u32(v0), u32(v1));
        v0 = ctx->hi;
        v0 = sx32(u32(v0) >> 21);
        v0 = sx32(u32(v0) << 2);
        v0 = sx32(u32(v0) + u32(s2));
        s0 = lw(u32(v0) + 0x478);
    L_3d4780:;
        sw(u32(s2) + 0x488, u32(s0));
    }
    s0 = 0;
    goto L_3d47b0;
L_3d4790:;
    at = 0x370000;
    v0 = lw(0x36d880);   // the battle system
    a1 = s0;
    a0 = lw(u32(v0) + 0x7c);
    a2 = -1;
    if(call.guest(0x35ee80,0x3d47a8))return;
L_3d47a8:;
    s0 = sx32(u32(s0) + 1);
L_3d47b0:;
    v0 = s64(s0) < 2ll ? 1u : 0u;
    {const bool c=v0 != 0; v0 = s2; if(c){if(call.checkpoint(32,0x3d4790)){call.left=true;return;} goto L_3d4790;}}
    ra = ld(u32(sp) + 0x60);
    call.load128(u32(sp) + 0x50, 21);
    call.load128(u32(sp) + 0x40, 20);
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x70);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_432fb0[]={
    {0x433020,0},
    {0x433058,0},
    {0x4330c8,0},
    {0x4330fc,0x2665e0},
    {0x433114,0x132bf0},
    {0x433124,0x134a28},
    {0x43313c,0x1347c8},
    {0x433150,0x2bedb0},
};
}
// mod028::fn_432fb0 (mod028 432fb0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x432fb0,"mod028::fn_432fb0",0x27bdfee0u,kSites_432fb0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x432fb0:break;
    case 0x433020:goto L_433020;
    case 0x433058:goto L_433058;
    case 0x4330c8:goto L_4330c8;
    case 0x4330fc:goto L_4330fc;
    case 0x433114:goto L_433114;
    case 0x433124:goto L_433124;
    case 0x43313c:goto L_43313c;
    case 0x433150:goto L_433150;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x120);
    at = 0x370000;
    sd(u32(sp) + 0x60, ra);
    call.save128(u32(sp) + 0x50, 21);
    call.save128(u32(sp) + 0x40, 20);
    s5 = a0;
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    a0 = lw(0x36d880);   // the battle system
    v1 = lw(u32(a0) + 0x68);
    v1 = lw(u32(v1) + 0x14c);
    if(v1 != 0){
        t2 = lbu(u32(a0) + 0x5b);
        a3 = 0x510000;
        v1 = lw(u32(v1) + 0x188);
        a3 = 0x50bb30;
        a2 = sx32(u32(sp) + 0x90);
        a1 = 4;
        a0 = lhu(u32(v1) + 0x70);
        v1 = lbu(u32(v1) + 0x70);
        a0 = a0 << 48;
        t1 = a0 >> 54;
        v1 = v1 & 0x1f;
        t0 = sx32(u32(v1) + 1);
        for(;;){
        L_433020:;
            call.load128(u32(a3), 4);
            a1 = sx32(u32(a1) - 1);
            call.load128(u32(a3) + 0x10, 3);
            call.save128(u32(a2), 4);
            a3 = sx32(u32(a3) + 0x20);
            call.save128(u32(a2) + 0x10, 3);
            a2 = sx32(u32(a2) + 0x20);
            if(s64(a1) <= 0)break;
            if(call.checkpoint(32,0x433020)){call.left=true;return;}
        }
        fu[0] = lwu(u32(a3));
        a1 = 0;
        a0 = sx32(u32(sp) + 0x90);
        a3 = 0;
        sw(u32(a2), fu[0]);
        for(;;){
        L_433058:;
            v1 = lw(u32(a0));
            if(t2 == v1){
                v1 = lw(u32(a0) + 4);
                if(t1 != v1) goto L_433088;
                v1 = lw(u32(a0) + 8);
                if(t0 != v1) goto L_433088;
                a3 = 1;
                goto L_433098;
            }
        L_433088:;
            a1 = sx32(u32(a1) + 1);
            v1 = a1 < 0xb ? 1 : 0;
            a0 = sx32(u32(a0) + 0xc);
            if(v1 == 0)break;
            if(call.checkpoint(32,0x433058)){call.left=true;return;}
        }
    L_433098:;
        if(a3 == 0) goto L_433190;
        sb(u32(s5) + 0x578, 0);
        s2 = 0;
        s4 = lw(u32(s5) + 0x48);
        v1 = lw(u32(s4) + 0x20);
        s3 = lw(u32(v1) + 4);
        at = 0ll < s64(s3) ? 1u : 0u;
        sb(u32(sp) + 0x80, 0);
        if(at != 0){
            s0 = 0;
            for(;;){
            L_4330c8:;
                a0 = lw(u32(s4) + 0x18);
                v1 = 1;
                a1 = sx32(u32(a0) + u32(s0));
                a0 = lw(u32(a1) + 0xc);
                a0 = lbu(u32(a0) + 0xf);
                if(a0 == v1){
                    s1 = lw(u32(a1) + 8);
                    a0 = s4;
                    if(s1 == 0) goto L_433150;
                    a1 = s2;
                    a2 = sx32(u32(sp) + 0x70);
                    if(call.guest(0x2665e0,0x4330fc))return;
                L_4330fc:;
                    a1 = 0x510000;
                    if(v0 == 0) goto L_433150;
                    a0 = sx32(u32(sp) + 0x70);
                    a1 = 0x510450;
                    a2 = 3;
                    if(call.guest(0x132bf0,0x433114))return;
                L_433114:;
                    a0 = sx32(u32(sp) + 0x70);
                    if(v0 != 0) goto L_433150;
                    if(call.guest(0x134a28,0x433124))return;
                L_433124:;
                    v1 = 5;
                    a1 = 0x510000;
                    if(v0 != v1){
                        a0 = sx32(u32(sp) + 0x70);
                        a1 = 0x510460;
                        if(call.guest(0x1347c8,0x43313c))return;
                    L_43313c:;
                        if(v0 != 0) goto L_433150;
                    }
                    a0 = s1;
                    if(call.guest(0x2bedb0,0x433150))return;
                }
            L_433150:;
                s2 = sx32(u32(s2) + 1);
                v1 = s64(s2) < s64(s3) ? 1u : 0u;
                s0 = sx32(u32(s0) + 0x10);
                if(v1 == 0)break;
                if(call.checkpoint(32,0x4330c8)){call.left=true;return;}
            }
        }
        a0 = lw(u32(s5) + 0x1b8);
        v1 = lw(u32(a0) + 0x14);
        a0 = sx32(u32(a0) + u32(v1));
        v1 = lbu(u32(a0) + 0x80);
        sb(u32(a0) + 0xc8, u32(v1));
        v1 = lbu(u32(a0) + 0x81);
        sb(u32(a0) + 0xc9, u32(v1));
        v1 = lbu(u32(a0) + 0x82);
        sb(u32(a0) + 0xca, u32(v1));
        v1 = lbu(u32(a0) + 0x83);
        sb(u32(a0) + 0xcb, u32(v1));
    }
L_433190:;
    ra = ld(u32(sp) + 0x60);
    call.load128(u32(sp) + 0x50, 21);
    call.load128(u32(sp) + 0x40, 20);
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x120);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_515020[]={
    {0x51503c,0x435800},
    {0x515088,0},
};
}
// mod033::fn_515020 (mod033 515020): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x515020,"mod033::fn_515020",0x27bdff70u,kSites_515020)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x515020:break;
    case 0x51503c:goto L_51503c;
    case 0x515088:goto L_515088;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x90);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    s1 = lbu(u32(a0) + 0x576);
    s0 = a0;
    if(call.guest(0x435800,0x51503c))return;
L_51503c:;
    a3 = 0x510000;
    if(s1 != 0){
        t2 = sx32(u32(sp) + 0x30);
        a3 = 0x515280;
        t1 = sx32(u32(s0) + 0x1f0);
        call.load128(u32(a3), 6);
        t0 = 0;
        call.load128(u32(a3) + 0x10, 5);
        call.load128(u32(a3) + 0x20, 4);
        call.load128(u32(a3) + 0x30, 3);
        call.save128(u32(t2), 6);
        call.save128(u32(t2) + 0x10, 5);
        call.save128(u32(t2) + 0x20, 4);
        call.save128(u32(t2) + 0x30, 3);
        call.load128(u32(a3) + 0x40, 3);
        fu[0] = lwu(0x5152d0);
        call.save128(u32(t2) + 0x40, 3);
        sw(u32(t2) + 0x50, fu[0]);
        for(;;){
        L_515088:;
            a0 = lw(u32(t2) + 8);
            t0 = sx32(u32(t0) + 1);
            v1 = t0 < 7 ? 1 : 0;
            sw(u32(t1) + 0x5c, u32(a0));
            t2 = sx32(u32(t2) + 0xc);
            t1 = sx32(u32(t1) + 0x70);
            if(v1 == 0)break;
            if(call.checkpoint(32,0x515088)){call.left=true;return;}
        }
        at = 0x370000;
        v1 = lw(0x36d880);   // the battle system
        v1 = lw(u32(v1) + 0x68);
        v1 = lw(u32(v1) + 0x14c);
        if(v1 == 0) goto L_515108;
        a0 = lw(u32(v1) + 0x188);
        a0 = lhu(u32(a0) + 0x70);
        v1 = 0x4c;
        a0 = a0 << 48;
        a0 = a0 >> 54;
        if(a0 != v1){
            v1 = 0x34;
            if(a0 != v1){
                goto L_515108;
            }
            v1 = 0x4ec;
            sw(u32(s0) + 0x640, u32(v1));
            goto L_515108;
        }
        v1 = 0x4ee;
        sw(u32(s0) + 0x640, u32(v1));
    }
L_515108:;
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x90);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_514b30[]={
    {0x514b44,0x435800},
    {0x514d10,0},
};
}
// mod034::fn_514b30 (mod034 514b30): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x514b30,"mod034::fn_514b30",0x27bdff40u,kSites_514b30)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x514b30:break;
    case 0x514b44:goto L_514b44;
    case 0x514d10:goto L_514d10;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0xc0);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    s0 = a0;
    if(call.guest(0x435800,0x514b44))return;
L_514b44:;
    at = 0x370000;
    a1 = 0x21;
    v1 = lw(0x36d880);   // the battle system
    a0 = 0;
    v1 = lw(u32(v1) + 0x68);
    v1 = lw(u32(v1) + 0x14c);
    a2 = lw(u32(v1) + 0x188);
    v1 = lbu(u32(a2) + 0x70);
    a2 = lhu(u32(a2) + 0x70);
    v1 = v1 & 0x1f;
    a2 = a2 << 48;
    a2 = a2 >> 54;
    v1 = sx32(u32(v1) + 1);
    if(a2 != a1){
        a1 = 0x20;
        if(a2 != a1){
            a1 = 0x1f;
            if(a2 != a1){
                a1 = 0x1e;
                if(a2 != a1){
                    goto L_514cc0;
                }
                a1 = 0x510000;
                a1 = 0x514f00;
                a3 = sx32(u32(sp) + 0xa0);
                call.load128(u32(a1), 6);
                fu[0] = lwu(0x514f10);
                at = s64(v1) < 0ll ? 1u : 0u;
                a1 = lbu(0x514f14);
                call.save128(u32(a3), 6);
                sw(u32(a3) + 0x10, fu[0]);
                sb(u32(a3) + 0x14, u32(a1));
                if(at != 0) goto L_514cc0;
                at = v1 < 0x15 ? 1 : 0;
                if(at == 0) goto L_514cc0;
                v1 = sx32(u32(v1) + u32(sp));
                a0 = lbu(u32(v1) + 0xa0);
                goto L_514cc0;
            }
            a1 = 0x510000;
            a1 = 0x514f20;
            a3 = sx32(u32(sp) + 0x80);
            call.load128(u32(a1), 6);
            fu[0] = lwu(0x514f30);
            at = s64(v1) < 0ll ? 1u : 0u;
            a1 = lbu(0x514f34);
            call.save128(u32(a3), 6);
            sw(u32(a3) + 0x10, fu[0]);
            sb(u32(a3) + 0x14, u32(a1));
            if(at != 0) goto L_514cc0;
            at = v1 < 0x15 ? 1 : 0;
            if(at == 0) goto L_514cc0;
            v1 = sx32(u32(v1) + u32(sp));
            a0 = lbu(u32(v1) + 0x80);
            goto L_514cc0;
        }
        a1 = 0x510000;
        a1 = 0x514f40;
        a3 = sx32(u32(sp) + 0x60);
        call.load128(u32(a1), 6);
        fu[0] = lwu(0x514f50);
        at = s64(v1) < 0ll ? 1u : 0u;
        a1 = lbu(0x514f54);
        call.save128(u32(a3), 6);
        sw(u32(a3) + 0x10, fu[0]);
        sb(u32(a3) + 0x14, u32(a1));
        if(at != 0) goto L_514cc0;
        at = v1 < 0x15 ? 1 : 0;
        if(at == 0) goto L_514cc0;
        v1 = sx32(u32(v1) + u32(sp));
        a0 = lbu(u32(v1) + 0x60);
    }else{
        a1 = 0x510000;
        a1 = 0x514f60;
        a3 = sx32(u32(sp) + 0x40);
        call.load128(u32(a1), 6);
        fu[0] = lwu(0x514f70);
        at = s64(v1) < 0ll ? 1u : 0u;
        a1 = lbu(0x514f74);
        call.save128(u32(a3), 6);
        sw(u32(a3) + 0x10, fu[0]);
        sb(u32(a3) + 0x14, u32(a1));
        if(at != 0) goto L_514cc0;
        at = v1 < 0x15 ? 1 : 0;
        if(at == 0) goto L_514cc0;
        v1 = sx32(u32(v1) + u32(sp));
        a0 = lbu(u32(v1) + 0x40);
    }
L_514cc0:;
    v1 = 0x510000;
    v1 = 0x514f80;
    at = a0 < 8 ? 1 : 0;
    call.load128(u32(v1), 5);
    a2 = sx32(u32(sp) + 0x20);
    if (at == 0) a0 = 0;
    call.load128(u32(v1) + 0x10, 3);
    call.save128(u32(a2), 5);
    call.save128(u32(a2) + 0x10, 3);
    v1 = sx32(u32(a0) << 2);
    a2 = sx32(u32(s0) + 0x1f0);
    a0 = sx32(u32(v1) + u32(sp));
    a1 = 0;
    a3 = lw(u32(a0) + 0x20);
    v1 = lhu(u32(s0) + 0x570);
    a0 = a3 & 0xffff;
    v1 = v1 & a0;
    sh(u32(s0) + 0x570, u32(v1));
    a0 = 1;
    for(;;){
    L_514d10:;
        v1 = sx32(u32(a0) << (u32(a1) & 31));
        v1 = a3 & v1;
        if(v1 == 0){
            sw(u32(a2) + 0x20, 0);
            sb(u32(a2) + 0x50, u32(a0));
            sw(u32(a2) + 0x54, 0);
            sw(u32(a2) + 0x58, 0);
        }
        a1 = sx32(u32(a1) + 1);
        v1 = s64(a1) < 8ll ? 1u : 0u;
        a2 = sx32(u32(a2) + 0x70);
        if(v1 == 0)break;
        if(call.checkpoint(32,0x514d10)){call.left=true;return;}
    }
    v1 = lhu(u32(s0) + 0x570);
    if(v1 == 0){
        v1 = 0xffffffffbf800000ull;
        sw(u32(s0) + 0x640, u32(v1));
    }
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0xc0);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_51b5d0[]={
    {0x51b5f4,0x435800},
    {0x51b628,0},
    {0x51b680,0},
    {0x51b6c0,0},
    {0x51b6d0,0x43a140},
    {0x51b6f0,0},
    {0x51b700,0x439fc0},
    {0x51b720,0},
    {0x51b730,0x439f60},
    {0x51b760,0},
    {0x51b774,0x43a680},
};
}
// mod042::fn_51b5d0 (mod042 51b5d0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x51b5d0,"mod042::fn_51b5d0",0x27bdff80u,kSites_51b5d0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x51b5d0:break;
    case 0x51b5f4:goto L_51b5f4;
    case 0x51b628:goto L_51b628;
    case 0x51b680:goto L_51b680;
    case 0x51b6c0:goto L_51b6c0;
    case 0x51b6d0:goto L_51b6d0;
    case 0x51b6f0:goto L_51b6f0;
    case 0x51b700:goto L_51b700;
    case 0x51b720:goto L_51b720;
    case 0x51b730:goto L_51b730;
    case 0x51b760:goto L_51b760;
    case 0x51b774:goto L_51b774;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x80);
    sd(u32(sp) + 0x40, ra);
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    s0 = lbu(u32(a0) + 0x576);
    s1 = a0;
    if(call.guest(0x435800,0x51b5f4))return;
L_51b5f4:;
    v1 = 0x520000;
    if(s0 != 0){
        t0 = sx32(u32(sp) + 0x50);
        v1 = 0x51bc00;
        a3 = sx32(u32(s1) + 0x1f0);
        call.load128(u32(v1), 5);
        a2 = 0;
        call.load128(u32(v1) + 0x10, 4);
        call.load128(u32(v1) + 0x20, 3);
        call.save128(u32(t0), 5);
        call.save128(u32(t0) + 0x10, 4);
        call.save128(u32(t0) + 0x20, 3);
        for(;;){
        L_51b628:;
            a0 = lw(u32(t0) + 8);
            a2 = sx32(u32(a2) + 1);
            v1 = a2 < 4 ? 1 : 0;
            sw(u32(a3) + 0x5c, u32(a0));
            t0 = sx32(u32(t0) + 0xc);
            a3 = sx32(u32(a3) + 0x70);
            if(v1 == 0)break;
            if(call.checkpoint(32,0x51b628)){call.left=true;return;}
        }
    }
    at = 0x370000;
    a0 = lw(0x36d880);   // the battle system
    v1 = 0x5f;
    a0 = lw(u32(a0) + 0x68);
    a0 = lw(u32(a0) + 0x14c);
    a0 = lw(u32(a0) + 0x188);
    a0 = lhu(u32(a0) + 0x70);
    a0 = a0 << 48;
    a0 = a0 >> 54;
    a2 = sx32(u32(s1) + 0x1f0);
    if(a0 != v1){
        a1 = 0;
        a0 = 1;
        for(;;){
        L_51b680:;
            sw(u32(a2) + 0x20, 0);
            sb(u32(a2) + 0x50, u32(a0));
            a1 = sx32(u32(a1) + 1);
            sw(u32(a2) + 0x54, 0);
            v1 = a1 < 8 ? 1 : 0;
            sw(u32(a2) + 0x58, 0);
            a2 = sx32(u32(a2) + 0x70);
            if(v1 == 0)break;
            if(call.checkpoint(32,0x51b680)){call.left=true;return;}
        }
        s0 = lw(u32(s1) + 0x1ec);
        if(s0 != 0){
            s3 = lw(u32(s1) + 0x1c8);
            at = 0ll < s64(s3) ? 1u : 0u;
            s2 = 0;
            if(at != 0){
                for(;;){
                L_51b6c0:;
                    a1 = lw(u32(s0));
                    a0 = s1;
                    a2 = 1;
                    if(call.guest(0x43a140,0x51b6d0))return;
                L_51b6d0:;
                    s2 = sx32(u32(s2) + 1);
                    v1 = s64(s2) < s64(s3) ? 1u : 0u;
                    s0 = sx32(u32(s0) + 8);
                    if(v1 == 0)break;
                    if(call.checkpoint(32,0x51b6c0)){call.left=true;return;}
                }
            }
            s3 = lw(u32(s1) + 0x1cc);
            at = 0ll < s64(s3) ? 1u : 0u;
            s2 = 0;
            if(at != 0){
                for(;;){
                L_51b6f0:;
                    a1 = lw(u32(s0));
                    a0 = s1;
                    a2 = 1;
                    if(call.guest(0x439fc0,0x51b700))return;
                L_51b700:;
                    s2 = sx32(u32(s2) + 1);
                    v1 = s64(s2) < s64(s3) ? 1u : 0u;
                    s0 = sx32(u32(s0) + 8);
                    if(v1 == 0)break;
                    if(call.checkpoint(32,0x51b6f0)){call.left=true;return;}
                }
            }
            s3 = lw(u32(s1) + 0x1d0);
            at = 0ll < s64(s3) ? 1u : 0u;
            s2 = 0;
            if(at == 0) goto L_51b740;
            for(;;){
            L_51b720:;
                a1 = lw(u32(s0));
                a0 = s1;
                a2 = 1;
                if(call.guest(0x439f60,0x51b730))return;
            L_51b730:;
                s2 = sx32(u32(s2) + 1);
                v1 = s64(s2) < s64(s3) ? 1u : 0u;
                s0 = sx32(u32(s0) + 8);
                if(v1 == 0)break;
                if(call.checkpoint(32,0x51b720)){call.left=true;return;}
            }
        }
    L_51b740:;
        s3 = lw(u32(s1) + 0x1c0);
        s2 = lw(u32(s1) + 0x1c4);
        if(s3 != 0){
            at = 0ll < s64(s2) ? 1u : 0u;
            {const bool c=at == 0; at = 0ll < s64(s2) ? 1u : 0u; if(c){goto L_51b788;}}
            s0 = 0;
            if(at == 0) goto L_51b788;
            for(;;){
            L_51b760:;
                a1 = lw(u32(s3));
                a0 = s1;
                if(a1 != 0){
                    if(call.guest(0x43a680,0x51b774))return;
                L_51b774:;
                }
                s0 = sx32(u32(s0) + 1);
                v1 = s64(s0) < s64(s2) ? 1u : 0u;
                s3 = sx32(u32(s3) + 4);
                if(v1 == 0)break;
                if(call.checkpoint(32,0x51b760)){call.left=true;return;}
            }
        }
    L_51b788:;
        sh(u32(s1) + 0x570, 0);
    }
    ra = ld(u32(sp) + 0x40);
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x80);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_535680[]={
    {0x535694,0x489bc0},
};
}
// mod155::fn_535680 (mod155 535680): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x535680,"mod155::fn_535680",0x27bdffe0u,kSites_535680)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x535680:break;
    case 0x535694:goto L_535694;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    s0 = a0;
    if(call.guest(0x489bc0,0x535694))return;
L_535694:;
    sb(u32(s0) + 0x1760, 0);
    sb(u32(s0) + 0x1761, 0);
    a0 = lw(u32(s0) + 0x818);
    if(a0 != 0){
        a1 = lh(u32(a0));
        v1 = 0x5be;
        a0 = lw(u32(a0) + 0x1c);
        a1 = a1 ^ 0x3f97;
        a0 = a0 & 0x7fff;
        a0 = a0 ^ 0x3b9a;
        a0 = a1 ^ a0;
        at = 0x370000;
        if(a0 != v1) goto L_535728;
        v1 = 0x1e;
        a1 = lw(0x36d880);   // the battle system
        a0 = lbu(u32(a1) + 0x5b);
        if(a0 != v1) goto L_535728;
        v1 = lw(u32(a1) + 0x68);
        v1 = lw(u32(v1) + 0x14c);
        if(v1 == 0) goto L_535728;
        a0 = lw(u32(v1) + 0x188);
        a1 = sx32(u32(a0) + 0x70);
        v1 = 0x92;
        a0 = lhu(u32(a0) + 0x70);
        a0 = a0 << 48;
        a0 = a0 >> 54;
        if(a0 != v1) goto L_535728;
        v1 = lbu(u32(a1));
        v1 = v1 & 0x1f;
        {const bool c=v1 != 0; v1 = 1; if(c){goto L_535728;}}
        sb(u32(s0) + 0x1760, u32(v1));
    }
L_535728:;
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

// mod001::fn_30c7f0 (mod001 30c7f0): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x30c7f0,"mod001::fn_30c7f0",leaf,v0,0x28a10021u)
{
    VP2S_LIFTED_NAMES;
    at = s64(a1) < 33ll ? 1u : 0u;
    if(at != 0){
        if(s64(a1) > 0) goto L_30c810;
    }
    a1 = 1;
L_30c810:;
    a2 = lw(u32(a0) + 0x188);
    v1 = sx32(u32(a1) - 1);
    a1 = lbu(u32(a2) + 0x70);
    a0 = v1 & 0x1f;
    v1 = -32;
    v1 = a1 & v1;
    v1 = v1 | a0;
    sb(u32(a2) + 0x70, u32(v1));
    return;
}

// mod001::fn_30c840 (mod001 30c840): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x30c840,"mod001::fn_30c840",leaf,v0,0x28a100e2u)
{
    VP2S_LIFTED_NAMES;
    at = s64(a1) < 226ll ? 1u : 0u;
    if(at != 0){
        if(s64(a1) > 0) goto L_30c860;
    }
    a1 = 1;
L_30c860:;
    a2 = lw(u32(a0) + 0x188);
    v1 = 0xffffffffffff0000ull;
    v1 = -65473;
    a0 = a1 & 0x3ff;
    a1 = lhu(u32(a2) + 0x70);
    a0 = sx32(u32(a0) << 6);
    v1 = a1 & v1;
    v1 = v1 | a0;
    sh(u32(a2) + 0x70, u32(v1));
    return;
}

// mod001::fn_30c890 (mod001 30c890): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x30c890,"mod001::fn_30c890",leaf,v0,0x28a10036u)
{
    VP2S_LIFTED_NAMES;
    at = s64(a1) < 54ll ? 1u : 0u;
    if(at != 0){
        if(s64(a1) > 0) goto L_30c8b0;
    }
    a1 = 1;
L_30c8b0:;
    v1 = lw(u32(a0) + 0x188);
    sh(u32(v1) + 0x6c, u32(a1));
    return;
}

// mod001::fn_30c8c0 (mod001 30c8c0): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x30c8c0,"mod001::fn_30c8c0",leaf,v0,0x28a10000u)
{
    VP2S_LIFTED_NAMES;
    at = s64(a1) < 0ll ? 1u : 0u;
    if(at != 0){
        a1 = 0x2d;
    }
    v1 = lw(u32(a0) + 0x188);
    sh(u32(v1) + 0x6e, u32(a1));
    return;
}

// mod001::fn_30c8e0 (mod001 30c8e0): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x30c8e0,"mod001::fn_30c8e0",leaf,v0,0x04a00009u)
{
    VP2S_LIFTED_NAMES;
    at = s64(a1) < 13ll ? 1u : 0u;
    if(s64(a1) >= 0){
        if(at == 0) goto L_30c908;
        v0 = lw(u32(a0) + 0x188);
        v1 = sx32(u32(a1) << 3);
        v0 = sx32(u32(v0) + u32(v1));
        v0 = lw(u32(v0));
        return;
    }
L_30c908:;
    v0 = 0;
    return;
}

// mod001::fn_30c960 (mod001 30c960): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x30c960,"mod001::fn_30c960",leaf,v0,0x04a00009u)
{
    VP2S_LIFTED_NAMES;
    at = s64(a1) < 13ll ? 1u : 0u;
    if(s64(a1) >= 0){
        if(at == 0) goto L_30c988;
        v1 = lw(u32(a0) + 0x188);
        v0 = sx32(u32(a1) << 3);
        v0 = sx32(u32(v0) + u32(v1));
        v0 = lh(u32(v0) + 4);
        return;
    }
L_30c988:;
    v0 = -1;
    return;
}

// mod001::fn_30c9a0 (mod001 30c9a0): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x30c9a0,"mod001::fn_30c9a0",leaf,v0,0x04a00007u)
{
    VP2S_LIFTED_NAMES;
    at = s64(a1) < 13ll ? 1u : 0u;
    if(s64(a1) >= 0){
        if(at == 0) goto L_30c9c0;
        v1 = lw(u32(a0) + 0x188);
        a1 = sx32(u32(a1) << 3);
        v1 = sx32(u32(v1) + u32(a1));
        sw(u32(v1), u32(a2));
    }
L_30c9c0:;
    return;
}
