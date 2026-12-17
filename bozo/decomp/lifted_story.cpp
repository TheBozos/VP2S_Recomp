// Lifted by tools/vp2_decomp_lift.py: drafts, the generated code statement for statement.
#include "decomp/lifted.h"

using vp2s::decomp::lookUpBlock;

namespace vp2s::decomp {
void linkLiftedStory(){}
}

namespace {
constexpr vp2s::decomp::Site kSites_3a62e0[]={
    {0x3a6478,0x5145e0},
    {0x3a6494,0x399010,true},
    {0x3a64c8,0},
    {0x3a65d8,0},
    {0x3a66a4,0},
    {0x3a66cc,0x505850,true},
    {0x3a66f0,0x39bd40,true},
    {0x3a6728,0},
    {0x3a6864,0x396cc0,true},
    {0x3a687c,0x396960,true},
    {0x3a6898,0},
    {0x3a69d0,0x396780,true},
    {0x3a69e0,0x39ad00,true},
    {0x3a6a28,0x3d47e0,true},
    {0x3a6a40,0x47ded0,true},
    {0x3a6a50,0},
    {0x3a6a80,0x3d47e0,true},
    {0x3a6aa0,0x47ade0,true},
    {0x3a6b30,0x505a10,true},
    {0x3a6b64,0x39caa0,true},
    {0x3a6b6c,0x39bd40,true},
    {0x3a6bcc,0},
    {0x3a6bf8,0x39caa0,true},
    {0x3a6c00,0x39bd40,true},
    {0x3a6c58,0},
    {0x3a6db8,0x39caa0,true},
    {0x3a6dc0,0x39bd40,true},
    {0x3a6de4,0x397a50,true},
    {0x3a6e20,0x39caa0,true},
    {0x3a6e28,0x39bd40,true},
    {0x3a6e30,0x4fbbc0,true},
    {0x3a6e80,0},
    {0x3a6ea4,0},
    {0x3a6f14,0x35eff0},
    {0x3a6f48,0x39caa0,true},
    {0x3a6f50,0x39bd40,true},
    {0x3a6f78,0x3a8170,true},
    {0x3a6f80,0x39c310,true},
    {0x3a6f90,0},
    {0x3a7098,0x3a4aa0,true},
    {0x3a70c8,0x35eff0},
    {0x3a70ec,0x3a3880,true},
    {0x3a7118,0x3a5f70,true},
    {0x3a7130,0},
    {0x3a72f4,0x39b940,true},
    {0x3a730c,0x3a8630,true},
    {0x3a7324,0x39bd40,true},
    {0x3a7340,0},
    {0x3a7370,0x3d47e0,true},
    {0x3a7390,0x47ade0,true},
    {0x3a7408,0x5145e0},
    {0x3a7418,0},
    {0x3a7450,0x39b400,true},
    {0x3a7458,0x3939a0,true},
    {0x3a7468,0x3a5280,true},
    {0x3a74a8,0},
    {0x3a7804,0x100ab0},
    {0x3a7814,0x430710,true},
    {0x3a78ec,0x38dd40,true},
    {0x3a792c,0},
    {0x3a7954,0},
    {0x3a797c,0x505a10,true},
    {0x3a7be0,0x3a60b0,true},
    {0x3a7c38,0},
    {0x3a7e08,0},
    {0x3a7e68,0x3d47e0,true},
    {0x3a7e88,0x47ded0,true},
    {0x3a7e9c,0x47ded0,true},
    {0x3a7eb0,0},
    {0x3a7ee0,0x3d47e0,true},
    {0x3a7f04,0x47ade0,true},
    {0x3a7f24,0x47ade0,true},
    {0x3a7f60,0},
    {0x3a7fcc,0x514600},
    {0x3a7ff8,0},
    {0x3a802c,0x39caa0,true},
    {0x3a8034,0x39bd40,true},
    {0x3a8080,0x5145e0},
    {0x3a8124,0x5145e0},
};
}
// mod028::fn_3a62e0 (mod028 3a62e0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a62e0,"mod028::fn_3a62e0",0x27bdff20u,kSites_3a62e0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a62e0:break;
    case 0x3a6478:goto L_3a6478;
    case 0x3a6494:goto L_3a6494;
    case 0x3a64c8:goto L_3a64c8;
    case 0x3a65d8:goto L_3a65d8;
    case 0x3a66a4:goto L_3a66a4;
    case 0x3a66cc:goto L_3a66cc;
    case 0x3a66f0:goto L_3a66f0;
    case 0x3a6728:goto L_3a6728;
    case 0x3a6864:goto L_3a6864;
    case 0x3a687c:goto L_3a687c;
    case 0x3a6898:goto L_3a6898;
    case 0x3a69d0:goto L_3a69d0;
    case 0x3a69e0:goto L_3a69e0;
    case 0x3a6a28:goto L_3a6a28;
    case 0x3a6a40:goto L_3a6a40;
    case 0x3a6a50:goto L_3a6a50;
    case 0x3a6a80:goto L_3a6a80;
    case 0x3a6aa0:goto L_3a6aa0;
    case 0x3a6b30:goto L_3a6b30;
    case 0x3a6b64:goto L_3a6b64;
    case 0x3a6b6c:goto L_3a6b6c;
    case 0x3a6bcc:goto L_3a6bcc;
    case 0x3a6bf8:goto L_3a6bf8;
    case 0x3a6c00:goto L_3a6c00;
    case 0x3a6c58:goto L_3a6c58;
    case 0x3a6db8:goto L_3a6db8;
    case 0x3a6dc0:goto L_3a6dc0;
    case 0x3a6de4:goto L_3a6de4;
    case 0x3a6e20:goto L_3a6e20;
    case 0x3a6e28:goto L_3a6e28;
    case 0x3a6e30:goto L_3a6e30;
    case 0x3a6e80:goto L_3a6e80;
    case 0x3a6ea4:goto L_3a6ea4;
    case 0x3a6f14:goto L_3a6f14;
    case 0x3a6f48:goto L_3a6f48;
    case 0x3a6f50:goto L_3a6f50;
    case 0x3a6f78:goto L_3a6f78;
    case 0x3a6f80:goto L_3a6f80;
    case 0x3a6f90:goto L_3a6f90;
    case 0x3a7098:goto L_3a7098;
    case 0x3a70c8:goto L_3a70c8;
    case 0x3a70ec:goto L_3a70ec;
    case 0x3a7118:goto L_3a7118;
    case 0x3a7130:goto L_3a7130;
    case 0x3a72f4:goto L_3a72f4;
    case 0x3a730c:goto L_3a730c;
    case 0x3a7324:goto L_3a7324;
    case 0x3a7340:goto L_3a7340;
    case 0x3a7370:goto L_3a7370;
    case 0x3a7390:goto L_3a7390;
    case 0x3a7408:goto L_3a7408;
    case 0x3a7418:goto L_3a7418;
    case 0x3a7450:goto L_3a7450;
    case 0x3a7458:goto L_3a7458;
    case 0x3a7468:goto L_3a7468;
    case 0x3a74a8:goto L_3a74a8;
    case 0x3a7804:goto L_3a7804;
    case 0x3a7814:goto L_3a7814;
    case 0x3a78ec:goto L_3a78ec;
    case 0x3a792c:goto L_3a792c;
    case 0x3a7954:goto L_3a7954;
    case 0x3a797c:goto L_3a797c;
    case 0x3a7be0:goto L_3a7be0;
    case 0x3a7c38:goto L_3a7c38;
    case 0x3a7e08:goto L_3a7e08;
    case 0x3a7e68:goto L_3a7e68;
    case 0x3a7e88:goto L_3a7e88;
    case 0x3a7e9c:goto L_3a7e9c;
    case 0x3a7eb0:goto L_3a7eb0;
    case 0x3a7ee0:goto L_3a7ee0;
    case 0x3a7f04:goto L_3a7f04;
    case 0x3a7f24:goto L_3a7f24;
    case 0x3a7f60:goto L_3a7f60;
    case 0x3a7fcc:goto L_3a7fcc;
    case 0x3a7ff8:goto L_3a7ff8;
    case 0x3a802c:goto L_3a802c;
    case 0x3a8034:goto L_3a8034;
    case 0x3a8080:goto L_3a8080;
    case 0x3a8124:goto L_3a8124;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0xe0);
    at = 0x370000;
    sd(u32(sp) + 0xa0, ra);
    call.save128(u32(sp) + 0x90, 30);
    call.save128(u32(sp) + 0x80, 23);
    call.save128(u32(sp) + 0x70, 22);
    call.save128(u32(sp) + 0x60, 21);
    call.save128(u32(sp) + 0x50, 20);
    call.save128(u32(sp) + 0x40, 19);
    call.save128(u32(sp) + 0x30, 18);
    call.save128(u32(sp) + 0x20, 17);
    call.save128(u32(sp) + 0x10, 16);
    sw(u32(sp) + 4, fu[21]);
    sw(u32(sp), fu[20]);
    v1 = lw(0x36d880);   // the battle system
    v0 = lw(u32(a0) + 0x204);
    fu[3] = lwu(u32(v1) + 0x2c);
    s4 = a0;
    if(s64(v0) >= 0){
        fu[0] = u32(v0);
        fu[2] = bozo::ps2f::fromInt(fu[0]);
    }else{
        v1 = sx32(u32(v0) >> 1);
        v0 = v0 & 1;
        v1 = v1 | v0;
        fu[0] = u32(v1);
        fu[2] = bozo::ps2f::fromInt(fu[0]);
        fu[2] = bozo::fadd(ctx, fu[2], fu[2]);
    }
    v1 = 0x43290000;
    v0 = 0x4f000000;
    v1 = 0x4329774c;
    fu[1] = u32(v1);
    fu[0] = u32(v0);
    fu[1] = bozo::fmul(ctx, fu[1], fu[3]);
    fu[1] = bozo::fadd(ctx, fu[2], fu[1]);
    bozo::fcompare(ctx, bozo::ps2f::le(fu[0], fu[1]));
    if(!(bozo::fcond(ctx))){
        fu[1] = bozo::ps2f::toInt(fu[1]);
        v1 = sx32(fu[1]);
        sw(u32(s4) + 0x204, u32(v1));
    }else{
        fu[1] = bozo::fsub(ctx, fu[1], fu[0]);
        v0 = 0xffffffff80000000ull;
        fu[1] = bozo::ps2f::toInt(fu[1]);
        v1 = sx32(fu[1]);
        v1 = v1 | v0;
        sw(u32(s4) + 0x204, u32(v1));
    }
    v0 = lw(u32(s4) + 0x208);
    if(s64(v0) >= 0){
        fu[0] = u32(v0);
        fu[2] = bozo::ps2f::fromInt(fu[0]);
    }else{
        v1 = sx32(u32(v0) >> 1);
        v0 = v0 & 1;
        v1 = v1 | v0;
        fu[0] = u32(v1);
        fu[2] = bozo::ps2f::fromInt(fu[0]);
        fu[2] = bozo::fadd(ctx, fu[2], fu[2]);
    }
    v1 = 0x42f60000;
    v0 = 0x4f000000;
    v1 = 0x42f67ef9;
    fu[1] = u32(v1);
    fu[0] = u32(v0);
    fu[1] = bozo::fmul(ctx, fu[1], fu[3]);
    fu[1] = bozo::fadd(ctx, fu[2], fu[1]);
    bozo::fcompare(ctx, bozo::ps2f::le(fu[0], fu[1]));
    if(!(bozo::fcond(ctx))){
        fu[1] = bozo::ps2f::toInt(fu[1]);
        v1 = sx32(fu[1]);
        sw(u32(s4) + 0x208, u32(v1));
    }else{
        fu[1] = bozo::fsub(ctx, fu[1], fu[0]);
        v0 = 0xffffffff80000000ull;
        fu[1] = bozo::ps2f::toInt(fu[1]);
        v1 = sx32(fu[1]);
        v1 = v1 | v0;
        sw(u32(s4) + 0x208, u32(v1));
    }
    at = 0x370000;
    v1 = lw(0x36d880);   // the battle system
    v0 = lw(u32(v1) + 0x68);
    v0 = lbu(u32(v0) + 0x19f);
    v0 = v0 & 1;
    if(v0 != 0){
        a0 = lw(u32(v1) + 0x78);
        if(a0 == 0) goto L_3a6478;
        v0 = lw(u32(a0) + 0x1c);
        a1 = 1;
        a2 = 1;
        if(v0 != a1) goto L_3a6478;
        if(call.guest(0x5145e0,0x3a6478))return;
    }
L_3a6478:;
    at = 0x370000;
    v0 = lw(0x36d880);   // the battle system
    a0 = s4;
    v0 = lw(u32(v0) + 0x68);
    s3 = lw(u32(v0) + 0xe8);
    a1 = 1;
    if(call.direct(0x399010,0x3a6494))return;
L_3a6494:;
    if(v0 != 0){
        v0 = lbu(u32(s4) + 0x430);
        if(v0 == 0){
            v0 = lbu(u32(s4) + 0x431);
            if(v0 != 0) goto L_3a64c0;
            v0 = lbu(u32(s4) + 0x437);
            if(v0 == 0) goto L_3a66e8;
        }
    L_3a64c0:;
        s1 = 4;
        goto L_3a66d8;
    L_3a64c8:;
        v0 = sx32(u32(s1) << 2);
        v0 = sx32(u32(v0) + u32(s3));
        s0 = lw(u32(v0) + 0x34);
        if(s0 != 0){
            v0 = 1;
            if(s0 != 0){
                v0 = lbu(u32(s0) + 0x1006);
                v0 = v0 << 62;
                v0 = v0 >> 63;
                v0 = v0 & 0xff;
            }
            if(v0 != 0) goto L_3a66d0;
            v0 = 1;
            if(s0 != 0){
                v0 = lw(u32(s0) + 0x818);
                if(v0 == 0){
                    v0 = 1;
                    goto L_3a6588;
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
                    goto L_3a6588;
                }
                v0 = 0;
            }
        L_3a6588:;
            if(v0 != 0) goto L_3a66d0;
            v0 = 0;
            if(s0 != 0){
                v0 = lbu(u32(s0) + 0x1008);
                v0 = v0 << 62;
                v0 = v0 >> 63;
                v0 = v0 & 0xff;
            }
            if(v0 == 0) goto L_3a66d0;
            v1 = lbu(u32(s0) + 0xb9);
            v0 = 0xff;
            if(v1 == v0) goto L_3a66d0;
            t9 = lw(u32(s0));
            t9 = lw(u32(t9) + 0x134);
            a0 = s0;
            if(call.guest(u32(t9),0x3a65d8))return;
        L_3a65d8:;
            v0 = lbu(u32(s0) + 0x1009);
            v0 = v0 << 62;
            v0 = v0 >> 63;
            {const bool c=v0 != 0; v0 = 0x45f90000; if(c){goto L_3a66d0;}}
            v0 = 0x45f93733;
            fu[0] = u32(v0);
            at = 0x360000;
            v0 = 0x3c6e0000;
            a3 = lw(0x35da00);   // the random seed
            a2 = 0x3c6ef35f;
            v1 = 0x3f800000;
            v0 = 0xffffffffc5710000ull;
            fu[1] = u32(v1);
            v0 = 0xffffffffc571d000ull;
            fu[3] = fu[0] & 0x7FFFFFFFu;
            a1 = 0x3f800000;
            fu[0] = u32(v0);
            a0 = s0;
            v1 = a3 << 32;
            at = 0x360000;
            v1 = v1 >> 32;
            v0 = v1 << 6;
            v0 = v0 + v1;
            v0 = v0 << 6;
            v0 = v0 + v1;
            v0 = v0 << 2;
            v0 = v0 + v1;
            v0 = v0 << 2;
            v1 = v0 + v1;
            v0 = v1 << 2;
            v1 = v1 + v0;
            v0 = v1 << 2;
            v0 = v1 + v0;
            v0 = v0 + a2;
            v0 = v0 << 32;
            v0 = static_cast<uint64_t>(s64(v0) >> 32);
            sw(0x35da00, u32(v0));   // the random seed
            at = 0x360000;
            v0 = lw(0x35da00);   // the random seed
            v0 = v0 << 41;
            v0 = v0 >> 41;
            v0 = v0 | a1;
            sw(u32(sp) + 0xdc, u32(v0));
            fu[2] = lwu(u32(sp) + 0xdc);
            t9 = lw(u32(a0));
            fu[1] = bozo::fsub(ctx, fu[2], fu[1]);
            t9 = lw(u32(t9) + 0x24);
            fu[1] = bozo::fmul(ctx, fu[3], fu[1]);
            fu[20] = bozo::fadd(ctx, fu[0], fu[1]);
            if(call.guest(u32(t9),0x3a66a4))return;
        L_3a66a4:;
            fu[0] = bozo::ps2f::toInt(fu[20]);
            at = 0x370000;
            a0 = lw(0x36d880);   // the battle system
            a2 = v0;
            a1 = 0x284;
            a3 = 0;
            t0 = 0;
            t2 = sx32(fu[0]);
            t1 = 0x2c;
            if(call.direct(0x505850,0x3a66cc))return;
        L_3a66cc:;
        }
    L_3a66d0:;
        s1 = sx32(u32(s1) + 1);
    L_3a66d8:;
        v0 = s64(s1) < 12ll ? 1u : 0u;
        if(v0 != 0){if(call.checkpoint(32,0x3a64c8)){call.left=true;return;} goto L_3a64c8;}
    L_3a66e8:;
        a0 = s4;
        if(call.direct(0x39bd40,0x3a66f0))return;
    L_3a66f0:;
        at = 0x370000;
        a0 = 4;
        v1 = lw(0x36d880);   // the battle system
        v1 = lw(u32(v1) + 0x68);
        sb(u32(v1) + 0x4c, u32(a0));
    }else{
        v1 = lbu(u32(s4) + 0x442);
        at = 0x370000;
        if(v1 != 0){
            v1 = lw(0x36d880);   // the battle system
            v1 = lw(u32(v1) + 0x70);
            a1 = 0;
            goto L_3a6758;
        L_3a6728:;
            a0 = sx32(u32(a1) << 2);
            a0 = sx32(u32(a0) + u32(s3));
            s2 = lw(u32(a0) + 0x34);
            if(s2 != 0){
                a0 = lw(u32(s2) + 0x2f8);
                if(v1 != a0) goto L_3a6750;
                goto L_3a6808;
            }
        L_3a6750:;
            a1 = sx32(u32(a1) + 1);
        L_3a6758:;
            a0 = s64(a1) < 12ll ? 1u : 0u;
            {const bool c=a0 != 0; a0 = 0x7fff0000; if(c){if(call.checkpoint(32,0x3a6728)){call.left=true;return;} goto L_3a6728;}}
            a0 = 0x7ffffff8;
            a0 = s64(v1) < s64(a0) ? 1u : 0u;
            a1 = 0;
            if(a0 == 0){
                a1 = 1;
            }
            at = 0x370000;
            if(a1 != 0){
                a0 = lw(0x36d880);   // the battle system
                a0 = lw(u32(a0) + 0x68);
                a2 = lw(u32(a0) + 0xf0);
                a0 = 0x7fff0000;
                if(a2 == 0) goto L_3a6800;
                a0 = 0x7ffffff8;
                a0 = s64(v1) < s64(a0) ? 1u : 0u;
                a1 = 0;
                if(a0 == 0){
                    a1 = 1;
                }
                s2 = 0;
                if(a1 != 0){
                    at = 0x370000;
                    a0 = lw(0x36d880);   // the battle system
                    a0 = lbu(u32(a0) + 0x53);
                    a0 = a0 << 56;
                    a0 = a0 >> 63;
                    s2 = 0;
                    if(a0 == 0){
                        goto L_3a67f8;
                    }
                    a0 = sx32(u32(v1) << 3);
                    v1 = sx32(u32(a0) - u32(v1));
                    v1 = sx32(u32(v1) << 4);
                    v1 = sx32(u32(v1) + u32(a2));
                    s2 = lw(u32(v1) + 0x5d4);
                }
            L_3a67f8:;
                goto L_3a6808;
            }
        L_3a6800:;
            s2 = 0;
        L_3a6808:;
            sw(u32(s4) + 0x218, u32(s2));
            at = 0x370000;
            v1 = 0;
            a2 = lw(0x36d880);   // the battle system
            a0 = 0;
            v1 = -225;
            a1 = lw(u32(a2) + 0x68);
            a3 = lbu(u32(a1) + 0xf8);
            a2 = lw(u32(a2) + 0x68);
            a3 = a3 << 56;
            a1 = lbu(u32(a2) + 0xf8);
            v1 = a1 & v1;
            a1 = a3 >> 61;
            v1 = v1 | a0;
            s1 = a1 & 0xff;
            sb(u32(a2) + 0xf8, u32(v1));
            if(s2 != 0) goto L_3a6ec8;
            goto L_3a8128;
        }
        s0 = lw(u32(s4) + 0x348);
        a0 = s4;
        if(call.direct(0x396cc0,0x3a6864))return;
    L_3a6864:;
        s5 = v0;
        a2 = s0;
        if(s5 != 0){
            a1 = sx32(u32(s5) - 1);
            a0 = s4;
            if(call.direct(0x396960,0x3a687c))return;
        L_3a687c:;
        }
        at = 0x370000;
        v1 = lw(0x36d880);   // the battle system
        v1 = lw(u32(v1) + 0x70);
        a1 = 0;
        goto L_3a68c8;
    L_3a6898:;
        a0 = sx32(u32(a1) << 2);
        a0 = sx32(u32(a0) + u32(s3));
        s2 = lw(u32(a0) + 0x34);
        if(s2 != 0){
            a0 = lw(u32(s2) + 0x2f8);
            if(v1 != a0) goto L_3a68c0;
            goto L_3a6978;
        }
    L_3a68c0:;
        a1 = sx32(u32(a1) + 1);
    L_3a68c8:;
        a0 = s64(a1) < 12ll ? 1u : 0u;
        {const bool c=a0 != 0; a0 = 0x7fff0000; if(c){if(call.checkpoint(32,0x3a6898)){call.left=true;return;} goto L_3a6898;}}
        a0 = 0x7ffffff8;
        a0 = s64(v1) < s64(a0) ? 1u : 0u;
        a1 = 0;
        if(a0 == 0){
            a1 = 1;
        }
        at = 0x370000;
        if(a1 != 0){
            a0 = lw(0x36d880);   // the battle system
            a0 = lw(u32(a0) + 0x68);
            a2 = lw(u32(a0) + 0xf0);
            a0 = 0x7fff0000;
            if(a2 == 0) goto L_3a6970;
            a0 = 0x7ffffff8;
            a0 = s64(v1) < s64(a0) ? 1u : 0u;
            a1 = 0;
            if(a0 == 0){
                a1 = 1;
            }
            s2 = 0;
            if(a1 != 0){
                at = 0x370000;
                a0 = lw(0x36d880);   // the battle system
                a0 = lbu(u32(a0) + 0x53);
                a0 = a0 << 56;
                a0 = a0 >> 63;
                s2 = 0;
                if(a0 == 0){
                    goto L_3a6968;
                }
                a0 = sx32(u32(v1) << 3);
                v1 = sx32(u32(a0) - u32(v1));
                v1 = sx32(u32(v1) << 4);
                v1 = sx32(u32(v1) + u32(a2));
                s2 = lw(u32(v1) + 0x5d4);
            }
        L_3a6968:;
            goto L_3a6978;
        }
    L_3a6970:;
        s2 = 0;
    L_3a6978:;
        sw(u32(s4) + 0x218, u32(s2));
        at = 0x370000;
        v1 = 0;
        a2 = lw(0x36d880);   // the battle system
        a0 = 0;
        v1 = -225;
        a1 = lw(u32(a2) + 0x68);
        a3 = lbu(u32(a1) + 0xf8);
        a2 = lw(u32(a2) + 0x68);
        a3 = a3 << 56;
        a1 = lbu(u32(a2) + 0xf8);
        v1 = a1 & v1;
        a1 = a3 >> 61;
        v1 = v1 | a0;
        s1 = a1 & 0xff;
        sb(u32(a2) + 0xf8, u32(v1));
        if(s2 == 0) goto L_3a8128;
        s0 = 0;
        if(s5 == 0){
            a0 = s4;
            a1 = s2;
            if(call.direct(0x396780,0x3a69d0))return;
        L_3a69d0:;
            s0 = v0 & 0xff;
        }
        a0 = s4;
        if(call.direct(0x39ad00,0x3a69e0))return;
    L_3a69e0:;
        v0 = v0 & 0xff;
        if(s5 == 0){
            if(s0 != 0) goto L_3a6a00;
            if(v0 == 0) goto L_3a6b78;
            if(s1 != 0) goto L_3a6b78;
        }
    L_3a6a00:;
        v0 = lw(u32(s4) + 0xf4);
        at = 0x370000;
        if(v0 != 0){
            v0 = lw(0x36d880);   // the battle system
            a2 = lw(u32(s4) + 0x180);
            a3 = lw(u32(s4) + 0x184);
            v0 = lw(u32(v0) + 0x68);
            a0 = lw(u32(v0) + 0xe4);
            a1 = lw(u32(s4) + 0x17c);
            if(call.direct(0x3d47e0,0x3a6a28))return;
        L_3a6a28:;
            v0 = v0 & 0xff;
            if(v0 != 0){
                a0 = lw(u32(s4) + 0xf4);
                a1 = 1;
                if(call.direct(0x47ded0,0x3a6a40))return;
            }
        L_3a6a40:;
            sw(u32(s4) + 0xf4, 0);
        }
        s1 = 0;
        goto L_3a6ab8;
    L_3a6a50:;
        v0 = sx32(u32(s1) << 2);
        v1 = sx32(u32(v0) + u32(s4));
        v0 = lw(u32(v1) + 0xf8);
        at = 0x370000;
        if(v0 != 0){
            v0 = lw(0x36d880);   // the battle system
            a2 = lw(u32(v1) + 0x3f0);
            a3 = lw(u32(v1) + 0x400);
            v0 = lw(u32(v0) + 0x68);
            a0 = lw(u32(v0) + 0xe4);
            a1 = lw(u32(v1) + 0x3e0);
            if(call.direct(0x3d47e0,0x3a6a80))return;
        L_3a6a80:;
            v0 = v0 & 0xff;
            if(v0 != 0){
                v0 = sx32(u32(s1) << 2);
                v0 = sx32(u32(v0) + u32(s4));
                a0 = lw(u32(v0) + 0xf8);
                a1 = 1;
                if(call.direct(0x47ade0,0x3a6aa0))return;
            }
        L_3a6aa0:;
            v0 = sx32(u32(s1) << 2);
            v0 = sx32(u32(v0) + u32(s4));
            sw(u32(v0) + 0xf8, 0);
        }
        s1 = sx32(u32(s1) + 1);
    L_3a6ab8:;
        v0 = s64(s1) < 4ll ? 1u : 0u;
        at = 0x370000;
        if(v0 != 0){if(call.checkpoint(32,0x3a6a50)){call.left=true;return;} goto L_3a6a50;}
        v0 = lw(0x36d880);   // the battle system
        s1 = lw(u32(v0) + 0xf4);
        if(s0 != 0){
            v0 = lw(u32(v0) + 0x68);
            v0 = lbu(u32(v0) + 0x19d);
            v0 = v0 << 60;
            v0 = v0 >> 63;
            if(v0 != 0) goto L_3a6b50;
            v0 = lbu(u32(s1) + 0x149);
            v0 = v0 & 0x20;
            {const bool c=v0 == 0; v0 = 1;
                if(!c){
                }else{
                    v0 = 0;
                }
            }
            at = 0x370000;
            if(v0 != 0) goto L_3a6b50;
            a1 = 14;
            a0 = lw(0x36d880);   // the battle system
            a2 = 0;
            a3 = 0;
            t0 = 0x7f;
            t1 = 0x40;
            t2 = 0;
            if(call.direct(0x505a10,0x3a6b30))return;
        L_3a6b30:;
            a0 = lbu(u32(s1) + 0x149);
            v1 = -33;
            v0 = 8;
            v1 = a0 & v1;
            v1 = v1 | 0x20;
            sb(u32(s1) + 0x149, u32(v1));
            sw(u32(s4) + 0x18, u32(v0));
            goto L_3a6b58;
        }
    L_3a6b50:;
        sw(u32(s4) + 0x18, 0);
    L_3a6b58:;
        a0 = s4;
        a1 = 0;
        if(call.direct(0x39caa0,0x3a6b64))return;
    L_3a6b64:;
        a0 = s4;
        if(call.direct(0x39bd40,0x3a6b6c))return;
    L_3a6b6c:;
        sb(u32(s4) + 0x42d, 0);
        goto L_3a8128;
    L_3a6b78:;
        v0 = lbu(u32(s4) + 0x441);
        {const bool c=v0 == 0; v0 = 0;
            if(!c){
                goto L_3a6be8;
            }
        }
        at = 0x370000;
        v1 = lw(0x36d880);   // the battle system
        v0 = lbu(u32(v1) + 0x53);
        v0 = v0 << 56;
        v0 = v0 >> 63;
        if(v0 != 0){
            v0 = lw(u32(v1) + 0x68);
            a0 = lw(u32(v0) + 0xf0);
            if(a0 == 0) goto L_3a6be0;
            t9 = lw(u32(a0));
            t9 = lw(u32(t9) + 0x7c);
            if(call.guest(u32(t9),0x3a6bcc))return;
        L_3a6bcc:;
            if(v0 == 0) goto L_3a6be0;
            v0 = 1;
            goto L_3a6be8;
        }
    L_3a6be0:;
        v0 = 0;
    L_3a6be8:;
        a0 = s4;
        if(v0 != 0){
            a1 = 0;
            if(call.direct(0x39caa0,0x3a6bf8))return;
        L_3a6bf8:;
            a0 = s4;
            if(call.direct(0x39bd40,0x3a6c00))return;
        L_3a6c00:;
            v1 = 7;
            at = 0x370000;
            sw(u32(s4) + 0x18, u32(v1));
            a0 = 0xa0;
            a1 = lw(0x36d880);   // the battle system
            v1 = -225;
            a2 = lw(u32(a1) + 0x68);
            a1 = lbu(u32(a2) + 0xf8);
            v1 = a1 & v1;
            v1 = v1 | a0;
            sb(u32(a2) + 0xf8, u32(v1));
            sb(u32(s4) + 0x42d, 0);
            goto L_3a8128;
        }
        at = 0x370000;
        v0 = lw(0x36d880);   // the battle system
        fu[0] = 0;
        v1 = 0;
        v0 = lw(u32(v0) + 0x68);
        a0 = lw(u32(v0) + 0xe8);
        t1 = 11;
        goto L_3a6d98;
    L_3a6c58:;
        v0 = sx32(u32(v1) << 2);
        v0 = sx32(u32(v0) + u32(a0));
        v0 = lw(u32(v0) + 0x34);
        if(v0 != 0){
            a1 = 1;
            if(v0 != 0){
                a1 = lw(u32(v0) + 0x818);
                if(a1 == 0){
                    a1 = 1;
                    goto L_3a6cf0;
                }
                t2 = lw(u32(a1) + 0x14);
                t0 = lhu(u32(a1) + 0x62);
                a3 = lw(u32(a1) + 0x30);
                a2 = lw(u32(a1) + 4);
                a3 = sx32(u32(t0) + u32(a3));
                a1 = lw(u32(a1) + 0x1c);
                a2 = a2 ^ a3;
                a1 = a1 ^ a2;
                if(t2 != a1){
                    a1 = 0x120;
                }else{
                    a1 = t0 ^ 0xa9c3;
                }
                a1 = a1 & 0x20;
                if(a1 != 0){
                    a1 = 1;
                    goto L_3a6cf0;
                }
                a1 = 0;
            }
        L_3a6cf0:;
            if(a1 != 0) goto L_3a6d90;
            a1 = 0;
            if(v0 != 0){
                a1 = lbu(u32(v0) + 0x1008);
                a1 = a1 << 62;
                a1 = a1 >> 63;
                a1 = a1 & 0xff;
            }
            if(a1 != 0) goto L_3a6d90;
            fu[1] = lwu(u32(v0) + 0x474);
            bozo::fcompare(ctx, bozo::ps2f::le(fu[1], fu[0]));
            if(!bozo::fcond(ctx)) goto L_3a6d90;
            a1 = lbu(u32(v0) + 0xb9);
            if(a1 != t1) goto L_3a6d90;
            v0 = lw(u32(v0) + 0x818);
            t0 = lw(u32(v0) + 0x14);
            a3 = lhu(u32(v0) + 0x62);
            a2 = lw(u32(v0) + 0x30);
            a1 = lw(u32(v0) + 4);
            a2 = sx32(u32(a3) + u32(a2));
            v0 = lw(u32(v0) + 0x1c);
            a1 = a1 ^ a2;
            v0 = v0 ^ a1;
            if(t0 != v0){
                v0 = 0x120;
            }else{
                v0 = a3 ^ 0xa9c3;
            }
            v0 = v0 & 0x800;
            if(v0 == 0) goto L_3a6d90;
            v0 = 1;
            goto L_3a6da8;
        }
    L_3a6d90:;
        v1 = sx32(u32(v1) + 1);
    L_3a6d98:;
        v0 = s64(v1) < 4ll ? 1u : 0u;
        {const bool c=v0 != 0; v0 = 0; if(c){if(call.checkpoint(32,0x3a6c58)){call.left=true;return;} goto L_3a6c58;}}
    L_3a6da8:;
        a0 = s4;
        if(v0 != 0){
            a1 = 0;
            if(call.direct(0x39caa0,0x3a6db8))return;
        L_3a6db8:;
            a0 = s4;
            if(call.direct(0x39bd40,0x3a6dc0))return;
        L_3a6dc0:;
            v1 = 9;
            sw(u32(s4) + 0x18, u32(v1));
            sb(u32(s4) + 0x42d, 0);
            goto L_3a8128;
        }
        v0 = lw(u32(s4) + 0x354);
        a0 = s4;
        if(v0 == 0){
            if(call.direct(0x397a50,0x3a6de4))return;
        L_3a6de4:;
            if(v0 == 0) goto L_3a6ec8;
            v1 = lbu(u32(s2) + 0xb9);
            v0 = 1;
            at = 0x370000;
            if(v1 != v0) goto L_3a6ec8;
            v0 = lw(0x36d880);   // the battle system
            v0 = lw(u32(v0) + 0x68);
            v0 = lbu(u32(v0) + 0x19e);
            v0 = v0 << 60;
            v0 = v0 >> 63;
            a0 = s4;
            if(v0 != 0) goto L_3a6ec8;
            a1 = 0;
            if(call.direct(0x39caa0,0x3a6e20))return;
        L_3a6e20:;
            a0 = s4;
            if(call.direct(0x39bd40,0x3a6e28))return;
        L_3a6e28:;
            a0 = lw(u32(s4) + 0x368);
            if(call.direct(0x4fbbc0,0x3a6e30))return;
        L_3a6e30:;
            v1 = 3;
            at = 0x370000;
            sw(u32(s4) + 0x18, u32(v1));
            a0 = 0x60;
            sb(u32(s4) + 0x42d, 0);
            v1 = -225;
            a1 = lw(0x36d880);   // the battle system
            a2 = lw(u32(a1) + 0x68);
            at = 0x370000;
            a1 = lbu(u32(a2) + 0xf8);
            v1 = a1 & v1;
            v1 = v1 | a0;
            sb(u32(a2) + 0xf8, u32(v1));
            v1 = lw(0x36d880);   // the battle system
            v1 = lw(u32(v1) + 0x68);
            s1 = lw(u32(v1) + 0xe8);
            s0 = 0;
            if(s1 != 0){
                goto L_3a6eb0;
            L_3a6e80:;
                v1 = sx32(u32(s0) << 2);
                v1 = sx32(u32(v1) + u32(s1));
                a0 = lw(u32(v1) + 0x34);
                if(a0 != 0){
                    t9 = lw(u32(a0));
                    t9 = lw(u32(t9) + 0x128);
                    a1 = 3;
                    if(call.guest(u32(t9),0x3a6ea4))return;
                L_3a6ea4:;
                }
                s0 = sx32(u32(s0) + 1);
            L_3a6eb0:;
                v1 = s64(s0) < 12ll ? 1u : 0u;
                if(v1 != 0){if(call.checkpoint(32,0x3a6e80)){call.left=true;return;} goto L_3a6e80;}
            }
            sb(u32(s4) + 0x43d, 0);
            goto L_3a8128;
        }
    L_3a6ec8:;
        v0 = lbu(u32(s4) + 0x442);
        if(v0 == 0){
            v0 = lw(u32(s4) + 0x354);
            at = 0x370000;
            if(v0 != 0) goto L_3a6f68;
            a0 = lw(0x36d880);   // the battle system
            v1 = lw(u32(a0) + 0x8c);
            v0 = lbu(u32(v1) + 3);
            v0 = v0 << 61;
            v0 = v0 >> 62;
            if(v0 == 0) goto L_3a6f68;
            v0 = lhu(u32(v1) + 0xe4);
            a1 = 0;
            a0 = lw(u32(a0) + 0x7c);
            v0 = v0 ^ 0x3ace;
            s0 = v0 & 0xffff;
            if(call.guest(0x35eff0,0x3a6f14))return;
        L_3a6f14:;
            v1 = s0 & 0xffff;
            v0 = v0 & v1;
            if(v0 == 0){
                v0 = 0;
            }else{
                v0 = 1;
            }
            a0 = s4;
            if(v0 == 0) goto L_3a6f68;
            a1 = 0;
            if(call.direct(0x39caa0,0x3a6f48))return;
        L_3a6f48:;
            a0 = s4;
            if(call.direct(0x39bd40,0x3a6f50))return;
        L_3a6f50:;
            a0 = 1;
            v1 = 4;
            sb(u32(s4) + 0x43f, u32(a0));
            sw(u32(s4) + 0x18, u32(v1));
            goto L_3a8128;
        }
    L_3a6f68:;
        a0 = s4;
        a1 = s1;
        a2 = 0;
        if(call.direct(0x3a8170,0x3a6f78))return;
    L_3a6f78:;
        a0 = s4;
        if(call.direct(0x39c310,0x3a6f80))return;
    L_3a6f80:;
        v0 = lw(u32(s4) + 0x218);
        v0 = lw(u32(v0) + 0x83c);
        a0 = 0;
        goto L_3a6fc0;
    L_3a6f90:;
        v1 = sx32(u32(a0) << 2);
        v1 = sx32(u32(v1) + u32(s3));
        s0 = lw(u32(v1) + 0x34);
        if(s0 != 0){
            v1 = lw(u32(s0) + 0x2f8);
            if(v0 != v1) goto L_3a6fb8;
            goto L_3a7070;
        }
    L_3a6fb8:;
        a0 = sx32(u32(a0) + 1);
    L_3a6fc0:;
        v1 = s64(a0) < 12ll ? 1u : 0u;
        {const bool c=v1 != 0; v1 = 0x7fff0000; if(c){if(call.checkpoint(32,0x3a6f90)){call.left=true;return;} goto L_3a6f90;}}
        v1 = 0x7ffffff8;
        v1 = s64(v0) < s64(v1) ? 1u : 0u;
        a0 = 0;
        if(v1 == 0){
            a0 = 1;
        }
        at = 0x370000;
        if(a0 != 0){
            v1 = lw(0x36d880);   // the battle system
            v1 = lw(u32(v1) + 0x68);
            a1 = lw(u32(v1) + 0xf0);
            v1 = 0x7fff0000;
            if(a1 == 0) goto L_3a7068;
            v1 = 0x7ffffff8;
            v1 = s64(v0) < s64(v1) ? 1u : 0u;
            a0 = 0;
            if(v1 == 0){
                a0 = 1;
            }
            s0 = 0;
            if(a0 != 0){
                at = 0x370000;
                v1 = lw(0x36d880);   // the battle system
                v1 = lbu(u32(v1) + 0x53);
                v1 = v1 << 56;
                v1 = v1 >> 63;
                s0 = 0;
                if(v1 == 0){
                    goto L_3a7060;
                }
                v1 = sx32(u32(v0) << 3);
                v0 = sx32(u32(v1) - u32(v0));
                v0 = sx32(u32(v0) << 4);
                v0 = sx32(u32(v0) + u32(a1));
                s0 = lw(u32(v0) + 0x5d4);
            }
        L_3a7060:;
            goto L_3a7070;
        }
    L_3a7068:;
        s0 = 0;
    L_3a7070:;
        sb(u32(s4) + 0x441, 0);
        sb(u32(s4) + 0x442, 0);
        v0 = 10;
        v1 = lbu(u32(s2) + 0xb9);
        s6 = 0;
        s5 = 0;
        if(v1 != v0){
            a0 = s4;
            a1 = s3;
            if(call.direct(0x3a4aa0,0x3a7098))return;
        L_3a7098:;
            if(v0 == 0) goto L_3a70a8;
            s6 = 1;
            goto L_3a7100;
        }
    L_3a70a8:;
        v1 = lbu(u32(s2) + 0xb9);
        v0 = 1;
        at = 0x370000;
        if(v1 == v0){
            v0 = lw(0x36d880);   // the battle system
            a0 = lw(u32(v0) + 0x7c);
            a1 = 0;
            if(call.guest(0x35eff0,0x3a70c8))return;
        L_3a70c8:;
            v0 = v0 & 0xf0;
            if(v0 != 0){
                sw(u32(s4) + 0x1a0, 0);
            }
            a2 = s0;
            a0 = s4;
            a1 = s3;
            a3 = 0;
            if(call.direct(0x3a3880,0x3a70ec))return;
        L_3a70ec:;
            s6 = v0 & 0xff;
        }else{
            s5 = 1;
            sw(u32(s4) + 0x1a0, 0);
        }
    L_3a7100:;
        if(s5 == 0){
            if(s6 == 0) goto L_3a7118;
        }
        a0 = s4;
        if(call.direct(0x3a5f70,0x3a7118))return;
    L_3a7118:;
        s0 = 0;
        if(s6 == 0){
            a0 = 0;
            v1 = 0;
            a1 = 12;
            goto L_3a7238;
        L_3a7130:;
            v0 = sx32(u32(v1) << 2);
            v0 = sx32(u32(v0) + u32(s3));
            v0 = lw(u32(v0) + 0x34);
            if(v0 != 0){
                a2 = 1;
                if(v0 != 0){
                    a2 = lw(u32(v0) + 0x818);
                    if(a2 == 0){
                        a2 = 1;
                        goto L_3a71c8;
                    }
                    t2 = lw(u32(a2) + 0x14);
                    t1 = lhu(u32(a2) + 0x62);
                    t0 = lw(u32(a2) + 0x30);
                    a3 = lw(u32(a2) + 4);
                    t0 = sx32(u32(t1) + u32(t0));
                    a2 = lw(u32(a2) + 0x1c);
                    a3 = a3 ^ t0;
                    a2 = a2 ^ a3;
                    if(t2 != a2){
                        a2 = 0x120;
                    }else{
                        a2 = t1 ^ 0xa9c3;
                    }
                    a2 = a2 & 0x20;
                    if(a2 != 0){
                        a2 = 1;
                        goto L_3a71c8;
                    }
                    a2 = 0;
                }
            L_3a71c8:;
                if(a2 != 0) goto L_3a7230;
                a2 = 1;
                if(v0 != 0){
                    a2 = lbu(u32(v0) + 0x1006);
                    a2 = a2 << 62;
                    a2 = a2 >> 63;
                    a2 = a2 & 0xff;
                }
                if(a2 != 0) goto L_3a7230;
                a2 = 0;
                if(v0 != 0){
                    a2 = lbu(u32(v0) + 0x1008);
                    a2 = a2 << 62;
                    a2 = a2 >> 63;
                    a2 = a2 & 0xff;
                }
                if(a2 == 0) goto L_3a7230;
                v0 = lbu(u32(v0) + 0xb9);
                if(v0 == a1) goto L_3a7230;
                a0 = sx32(u32(a0) + 1);
            }
        L_3a7230:;
            v1 = sx32(u32(v1) + 1);
        L_3a7238:;
            v0 = s64(v1) < 4ll ? 1u : 0u;
            if(v0 != 0){if(call.checkpoint(32,0x3a7130)){call.left=true;return;} goto L_3a7130;}
            if(a0 == 0){
                fu[1] = lwu(u32(s4) + 0x1e0);
                fu[0] = 0;
                bozo::fcompare(ctx, bozo::ps2f::le(fu[1], fu[0]));
                v0 = 0x3f050000;
                if(!bozo::fcond(ctx)) goto L_3a7270;
                v0 = 0x3f051eb8;
                sw(u32(s4) + 0x1e0, u32(v0));
            }
        L_3a7270:;
            fu[1] = lwu(u32(s4) + 0x1e0);
            fu[0] = 0;
            bozo::fcompare(ctx, bozo::ps2f::le(fu[1], fu[0]));
            at = 0x370000;
            if(!(bozo::fcond(ctx))){
                a0 = -225;
                a2 = lw(0x36d880);   // the battle system
                a1 = 0x20;
                v0 = -9;
                v1 = 8;
                fu[0] = lwu(u32(a2) + 0x30);
                at = 0x370000;
                fu[0] = bozo::fsub(ctx, fu[1], fu[0]);
                sw(u32(s4) + 0x1e0, fu[0]);
                a2 = lw(0x36d880);   // the battle system
                a3 = lw(u32(a2) + 0x68);
                at = 0x370000;
                a2 = lbu(u32(a3) + 0xf8);
                a0 = a2 & a0;
                a0 = a0 | a1;
                sb(u32(a3) + 0xf8, u32(a0));
                a0 = lw(0x36d880);   // the battle system
                a1 = lw(u32(a0) + 0x68);
                a0 = lbu(u32(a1) + 0x19e);
                v0 = a0 & v0;
                v0 = v0 | v1;
                sb(u32(a1) + 0x19e, u32(v0));
            }else{
                a0 = s4;
                a1 = s2;
                if(call.direct(0x39b940,0x3a72f4))return;
            L_3a72f4:;
                s0 = v0 & 0xff;
                v0 = lw(u32(s4) + 0x354);
                a0 = s4;
                if(v0 == 0){
                    a1 = 0;
                    if(call.direct(0x3a8630,0x3a730c))return;
                L_3a730c:;
                    if(v0 == 0) goto L_3a7440;
                    a0 = s4;
                    if(s0 != 0){
                        if(call.direct(0x39bd40,0x3a7324))return;
                    L_3a7324:;
                    }
                    sw(u32(s4) + 0x1c, 0);
                    if(s1 == 0){
                        sw(u32(s4) + 0x20, 0);
                        s0 = 0;
                        goto L_3a73a8;
                    L_3a7340:;
                        v1 = sx32(u32(s0) << 2);
                        a0 = sx32(u32(v1) + u32(s4));
                        v1 = lw(u32(a0) + 0xf8);
                        at = 0x370000;
                        if(v1 != 0){
                            a1 = lw(u32(a0) + 0x3e0);
                            v0 = lw(0x36d880);   // the battle system
                            a2 = lw(u32(a0) + 0x3f0);
                            a3 = lw(u32(a0) + 0x400);
                            v0 = lw(u32(v0) + 0x68);
                            a0 = lw(u32(v0) + 0xe4);
                            if(call.direct(0x3d47e0,0x3a7370))return;
                        L_3a7370:;
                            v1 = v0 & 0xff;
                            if(v1 != 0){
                                v0 = sx32(u32(s0) << 2);
                                v0 = sx32(u32(v0) + u32(s4));
                                a0 = lw(u32(v0) + 0xf8);
                                a1 = 0;
                                if(call.direct(0x47ade0,0x3a7390))return;
                            }
                        L_3a7390:;
                            v1 = sx32(u32(s0) << 2);
                            v1 = sx32(u32(v1) + u32(s4));
                            sw(u32(v1) + 0xf8, 0);
                        }
                        s0 = sx32(u32(s0) + 1);
                    L_3a73a8:;
                        v1 = s64(s0) < 4ll ? 1u : 0u;
                        if(v1 != 0){if(call.checkpoint(32,0x3a7340)){call.left=true;return;} goto L_3a7340;}
                    }else{
                        v1 = 1;
                        sw(u32(s4) + 0x20, u32(v1));
                    }
                    at = 0x370000;
                    a0 = lw(0x36d880);   // the battle system
                    v1 = lw(u32(a0) + 0x68);
                    v1 = lbu(u32(v1) + 0x19f);
                    v1 = v1 & 1;
                    if(v1 != 0){
                        a0 = lw(u32(a0) + 0x78);
                        if(a0 == 0) goto L_3a7408;
                        a1 = lw(u32(a0) + 0x1c);
                        v1 = 8;
                        {const bool c=a1 != v1; a1 = 1; if(c){goto L_3a7408;}}
                        a2 = 1;
                        if(call.guest(0x5145e0,0x3a7408))return;
                    }
                L_3a7408:;
                    a2 = lw(u32(s4) + 0x364);
                    a1 = 0;
                    a0 = 1;
                    goto L_3a7428;
                L_3a7418:;
                    v1 = sx32(u32(a1) << 5);
                    v1 = sx32(u32(a2) + u32(v1));
                    a1 = sx32(u32(a1) + 1);
                    sb(u32(v1) + 0x4c8, u32(a0));
                L_3a7428:;
                    v1 = s64(a1) < 4ll ? 1u : 0u;
                    if(v1 != 0){if(call.checkpoint(32,0x3a7418)){call.left=true;return;} goto L_3a7418;}
                    goto L_3a8128;
                }
            L_3a7440:;
                a0 = s4;
                if(s0 != 0) goto L_3a7450;
                a1 = s2;
                if(call.direct(0x39b400,0x3a7450))return;
            }
        L_3a7450:;
            a0 = s4;
            if(call.direct(0x3939a0,0x3a7458))return;
        L_3a7458:;
        }else{
            a0 = s4;
            if(call.direct(0x3a5280,0x3a7468))return;
        }
    L_3a7468:;
        at = 0x370000;
        a1 = lw(0x36d880);   // the battle system
        v1 = 1;
        a0 = lw(u32(a1) + 0x68);
        a0 = lbu(u32(a0) + 0xf8);
        a0 = a0 << 56;
        a0 = a0 >> 61;
        s7 = a0 & 0xff;
        if(s7 == v1){
            fu[21] = lwu(u32(a1) + 0x2c);
            v1 = 0;
            a3 = 0;
            a0 = -9;
            a1 = 0;
            goto L_3a74d8;
        L_3a74a8:;
            v1 = sx32(u32(a3) << 2);
            v1 = sx32(u32(v1) + u32(s3));
            a2 = lw(u32(v1) + 0x34);
            if(a2 != 0){
                v1 = lbu(u32(a2) + 0x100a);
                v1 = v1 & a0;
                v1 = v1 | a1;
                sb(u32(a2) + 0x100a, u32(v1));
            }
            a3 = sx32(u32(a3) + 1);
        L_3a74d8:;
            v1 = s64(a3) < 4ll ? 1u : 0u;
            if(v1 != 0){if(call.checkpoint(32,0x3a74a8)){call.left=true;return;} goto L_3a74a8;}
            a0 = lbu(u32(s2) + 0xb9);
            v1 = 10;
            if(a0 != v1){
                fu[1] = lwu(u32(s4) + 0x1e0);
                fu[0] = 0;
                bozo::fcompare(ctx, bozo::ps2f::le(fu[1], fu[0]));
                fp = 0;
                if(!(bozo::fcond(ctx))){
                    fp = 1;
                }
                if(fp == 0){
                    if(s0 == 0){
                        fu[1] = lwu(u32(s4) + 0x1e4);
                        fu[0] = 0;
                        bozo::fcompare(ctx, bozo::ps2f::le(fu[1], fu[0]));
                        fu[0] = bozo::fsub(ctx, fu[1], fu[21]);
                        if(bozo::fcond(ctx)) goto L_3a7540;
                        sw(u32(s4) + 0x1e4, fu[0]);
                        goto L_3a7980;
                    }
                L_3a7540:;
                    at = 0x370000;
                    if(s0 != 0){
                        v0 = lw(0x36d880);   // the battle system
                        a1 = lw(u32(v0) + 0xa8);
                        a0 = lhu(u32(v0) + 0x22);
                        v1 = lw(u32(v0) + 0x4c);
                        v0 = lw(u32(v0) + 0x74);
                        v1 = a0 ^ v1;
                        v0 = sx32(u32(v0) + u32(v1));
                        {const bool c=a1 == v0; v0 = 0;
                            if(!c){
                            }else{
                                v0 = a0 ^ 0x2839;
                            }
                        }
                        fu[0] = u32(v0);
                        fu[20] = bozo::ps2f::fromInt(fu[0]);
                    }
                    v0 = 0x426e0000;
                    v0 = 0x426ecccd;
                    fu[0] = u32(v0);
                    fu[12] = bozo::fmul(ctx, fu[0], fu[21]);
                    if(s0 != 0){
                        v0 = 0x400c0000;
                        v0 = 0x400ccccd;
                        fu[0] = u32(v0);
                        fu[12] = bozo::fmul(ctx, fu[12], fu[0]);
                    }
                    at = 0x370000;
                    v0 = lw(0x36d880);   // the battle system
                    a1 = lw(u32(v0) + 0xa8);
                    a0 = lhu(u32(v0) + 0x22);
                    v1 = lw(u32(v0) + 0x4c);
                    v0 = lw(u32(v0) + 0x74);
                    v1 = a0 ^ v1;
                    v0 = sx32(u32(v0) + u32(v1));
                    a3 = 0;
                    if(a1 == v0){
                        a3 = a0 ^ 0x2839;
                    }
                    at = 0x370000;
                    fu[0] = bozo::ps2f::toInt(fu[12]);
                    v0 = lw(0x36d880);   // the battle system
                    v1 = sx32(fu[0]);
                    a1 = lhu(u32(v0) + 0x22);
                    a0 = lw(u32(v0) + 0x4c);
                    a3 = sx32(u32(v1) + u32(a3));
                    a2 = lw(u32(v0) + 0xa8);
                    v1 = lw(u32(v0) + 0x74);
                    a0 = a1 ^ a0;
                    v1 = sx32(u32(v1) + u32(a0));
                    if(a2 != v1){
                        a3 = 0;
                    }
                    a3 = sx32(u32(a3) + 0xa0b);
                    v1 = s64(a3) < 2571ll ? 1u : 0u;
                    a1 = 0xa0b;
                    v1 = v1 & 0xff;
                    a0 = 0x51eb;
                    if (v1 != 0) a3 = a1;
                    v1 = s64(a3) < 20972ll ? 1u : 0u;
                    v1 = v1 & 0xff;
                    if (v1 == 0) a3 = a0;
                    a3 = sx32(u32(a3) - 0xa0b);
                    v1 = a3 ^ 0x2839;
                    v1 = v1 & 0xffff;
                    sh(u32(v0) + 0x22, u32(v1));
                    a1 = lhu(u32(v0) + 0x22);
                    a0 = lw(u32(v0) + 0x4c);
                    v1 = lw(u32(v0) + 0x74);
                    a1 = a1 & 0xffff;
                    a0 = a1 ^ a0;
                    v1 = sx32(u32(v1) + u32(a0));
                    sw(u32(v0) + 0xa8, u32(v1));
                    if(s0 == 0) goto L_3a7980;
                    v0 = lw(u32(s4) + 0x354);
                    at = 0x370000;
                    if(v0 != 0){
                        v0 = lw(0x36d880);   // the battle system
                        a1 = lw(u32(v0) + 0xa8);
                        a0 = lhu(u32(v0) + 0x22);
                        v1 = lw(u32(v0) + 0x4c);
                        v0 = lw(u32(v0) + 0x74);
                        v1 = a0 ^ v1;
                        v0 = sx32(u32(v0) + u32(v1));
                        v1 = 0;
                        if(a1 == v0){
                            v1 = a0 ^ 0x2839;
                        }
                        v0 = lw(u32(s4) + 0x358);
                        at = s64(v1) < s64(v0) ? 1u : 0u;
                        {const bool c=at == 0; at = 0x370000;
                            if(!c){
                                v0 = lw(0x36d880);   // the battle system
                                a1 = lw(u32(v0) + 0xa8);
                                a0 = lhu(u32(v0) + 0x22);
                                v1 = lw(u32(v0) + 0x4c);
                                v0 = lw(u32(v0) + 0x74);
                                v1 = a0 ^ v1;
                                v0 = sx32(u32(v0) + u32(v1));
                                {const bool c=a1 == v0; v0 = 0;
                                    if(!c){
                                    }else{
                                        v0 = a0 ^ 0x2839;
                                    }
                                }
                                v0 = s64(v0) < 18400ll ? 1u : 0u;
                                if(v0 != 0) goto L_3a77a0;
                            }
                        }
                        at = 0x370000;
                        v0 = lw(0x36d880);   // the battle system
                        a1 = lhu(u32(v0) + 0x22);
                        a0 = lw(u32(v0) + 0x4c);
                        v1 = lw(u32(v0) + 0x74);
                        a2 = lw(u32(v0) + 0xa8);
                        a0 = a1 ^ a0;
                        v1 = sx32(u32(v1) + u32(a0));
                        a3 = lw(u32(s4) + 0x358);
                        if(a2 != v1){
                            a3 = 0;
                        }
                        a3 = sx32(u32(a3) + 0xa0b);
                        v1 = s64(a3) < 2571ll ? 1u : 0u;
                        a1 = 0xa0b;
                        v1 = v1 & 0xff;
                        a0 = 0x51eb;
                        if (v1 != 0) a3 = a1;
                        v1 = s64(a3) < 20972ll ? 1u : 0u;
                        v1 = v1 & 0xff;
                        if (v1 == 0) a3 = a0;
                        a3 = sx32(u32(a3) - 0xa0b);
                        v1 = a3 ^ 0x2839;
                        v1 = v1 & 0xffff;
                        sh(u32(v0) + 0x22, u32(v1));
                        a1 = lhu(u32(v0) + 0x22);
                        a0 = lw(u32(v0) + 0x4c);
                        v1 = lw(u32(v0) + 0x74);
                        a1 = a1 & 0xffff;
                        a0 = a1 ^ a0;
                        v1 = sx32(u32(v1) + u32(a0));
                        sw(u32(v0) + 0xa8, u32(v1));
                        sw(u32(s4) + 0x354, 0);
                    }
                L_3a77a0:;
                    v0 = 0x468f0000;
                    v0 = 0x468fc000;
                    fu[0] = u32(v0);
                    bozo::fcompare(ctx, bozo::ps2f::eq(fu[0], fu[20]));
                    at = 0x370000;
                    if(bozo::fcond(ctx)) goto L_3a7980;
                    v0 = lw(0x36d880);   // the battle system
                    a1 = lw(u32(v0) + 0xa8);
                    a0 = lhu(u32(v0) + 0x22);
                    v1 = lw(u32(v0) + 0x4c);
                    v0 = lw(u32(v0) + 0x74);
                    v1 = a0 ^ v1;
                    v0 = sx32(u32(v0) + u32(v1));
                    {const bool c=a1 == v0; v0 = 0;
                        if(!c){
                        }else{
                            v0 = a0 ^ 0x2839;
                        }
                    }
                    v0 = s64(v0) < 18400ll ? 1u : 0u;
                    a0 = 0x120;
                    if(v0 != 0) goto L_3a7980;
                    a1 = 0;
                    if(call.guest(0x100ab0,0x3a7804))return;   // operator new
                L_3a7804:;
                    s5 = v0;
                    if(v0 != 0){
                        a0 = s5;
                        if(call.direct(0x430710,0x3a7814))return;
                    L_3a7814:;
                        v1 = 0x170000;
                        v0 = 0x170000;
                        v1 = 0x16e6c0;
                        v0 = 0x16fae0;
                        sw(u32(s5) + 0xc0, u32(v1));
                        a0 = 11;
                        v1 = 0x170000;
                        sw(u32(s5), u32(v0));
                        v1 = 0x16fb64;
                        v0 = 1;
                        sw(u32(s5) + 0xc0, u32(v1));
                        v1 = 0x170000;
                        sb(u32(s5) + 0x65, u32(v0));
                        v1 = 0x16f0a0;
                        v0 = 0x170000;
                        sw(u32(s5), u32(v1));
                        v0 = 0x16f124;
                        sw(u32(s5) + 0xc0, u32(v0));
                        v1 = 0x4400;
                        sw(u32(s5) + 0x100, 0);
                        v0 = s5;
                        sw(u32(s5) + 0xfc, 0);
                        sw(u32(s5) + 0xf8, 0);
                        sw(u32(s5) + 0xf4, 0);
                        sb(u32(s5) + 0x119, u32(a0));
                        sh(u32(s5) + 0x6c, u32(v1));
                    }
                    s5 = v0;
                    if(s5 != 0){
                        v0 = 1;
                        a0 = s5;
                        sw(u32(sp) + 0xb0, u32(v0));
                        a1 = sx32(u32(sp) + 0xb0);
                        v0 = 0x10800000;
                        a3 = 4;
                        v0 = 0x10808080;
                        t0 = 0;
                        sw(u32(sp) + 0xb4, u32(v0));
                        v0 = 0xffffffffc0800000ull;
                        sw(u32(sp) + 0xbc, 0);
                        v0 = 0xffffffffc0808072ull;
                        sw(u32(sp) + 0xcc, 0);
                        sw(u32(sp) + 0xb8, u32(v0));
                        v0 = 0x40400000;
                        sb(u32(sp) + 0xd0, 0);
                        sw(u32(sp) + 0xc0, u32(v0));
                        v0 = 0x41700000;
                        sw(u32(sp) + 0xc4, u32(v0));
                        v0 = 0x40a00000;
                        sw(u32(sp) + 0xc8, u32(v0));
                        v0 = 0xff0000;
                        a2 = 0xffee6b;
                        if(call.direct(0x38dd40,0x3a78ec))return;
                    L_3a78ec:;
                        if(v0 != 0){
                            a0 = lbu(u32(s5) + 0x11a);
                            v0 = -9;
                            v1 = 8;
                            at = 0x360000;
                            a2 = s5;
                            a3 = -1;
                            v0 = a0 & v0;
                            v0 = v0 | v1;
                            sb(u32(s5) + 0x11a, u32(v0));
                            a1 = lw(0x35ddf8);   // the scene
                            t9 = lw(u32(a1) + 0x10);
                            t9 = lw(u32(t9) + 0x2c);
                            a0 = a1;
                            if(call.guest(u32(t9),0x3a792c))return;
                        L_3a792c:;
                            goto L_3a7958;
                        }
                        if(s5 == 0) goto L_3a7958;
                        t9 = lw(u32(s5));
                        a0 = s5;
                        t9 = lw(u32(t9) + 8);
                        a1 = 1;
                        if(call.guest(u32(t9),0x3a7954))return;
                    L_3a7954:;
                    }
                L_3a7958:;
                    at = 0x370000;
                    a0 = lw(0x36d880);   // the battle system
                    a1 = 0x247;
                    a2 = 0;
                    a3 = 0;
                    t0 = 0x7f;
                    t1 = 0x40;
                    t2 = 0;
                    if(call.direct(0x505a10,0x3a797c))return;
                L_3a797c:;
                    sw(u32(s4) + 0x354, 0);
                }
            L_3a7980:;
                v0 = lw(u32(s4) + 0x198);
                at = 0x370000;
                if(v0 == 0){
                    v0 = 0x422a0000;
                    a1 = lw(0x36d880);   // the battle system
                    v0 = 0x422a0a3d;
                    fu[0] = u32(v0);
                    v1 = 0;
                    a0 = 1;
                    a2 = lw(u32(a1) + 0x68);
                    t2 = lw(u32(a1) + 0x84);
                    v0 = lw(u32(a2) + 0x194);
                    t4 = lw(u32(a2) + 0x110);
                    t3 = lw(u32(a2) + 0x114);
                    t1 = lw(u32(a2) + 0x124);
                    t0 = lw(u32(a2) + 0x118);
                    a3 = lw(u32(a2) + 0x11c);
                    t3 = sx32(u32(t4) + u32(t3));
                    t2 = sx32(u32(t2) + u32(t3));
                    t1 = sx32(u32(t1) + u32(t2));
                    t0 = t0 ^ t1;
                    a2 = lw(u32(a2) + 0x120);
                    a3 = a3 ^ t0;
                    a2 = a2 ^ a3;
                    fu[12] = bozo::fmul(ctx, fu[0], fu[21]);
                    if(v0 == a2){
                        v0 = 2;
                        goto L_3a7a08;
                        if(a0 != v0){
                            a0 = 0;
                            goto L_3a7a10;
                        }
                    L_3a7a08:;
                        a0 = 0;
                    L_3a7a10:;
                        at = s64(v1) < 3ll ? 1u : 0u;
                        if(s64(v1) >= 0){
                            if(at != 0) goto L_3a7a28;
                        }
                        v1 = 0;
                    L_3a7a28:;
                        a1 = lw(u32(a1) + 0x68);
                        v0 = 0;
                        v0 = 0;
                        v0 = 0;
                        v0 = 0;
                        v0 = sx32(u32(v0) + u32(a1));
                        v1 = lw(u32(v0) + 0x110);
                    }
                    v0 = 0x20000000;
                    v0 = v1 & v0;
                    {const bool c=v0 == 0; v0 = 0x3f330000;
                        if(!c){
                            v0 = 0x3f333333;
                            fu[0] = u32(v0);
                            fu[12] = bozo::fmul(ctx, fu[12], fu[0]);
                        }
                    }
                    if(s0 == 0){
                        if(fp == 0) goto L_3a7a90;
                    }
                    v0 = 0x403d0000;
                    v0 = 0x403d70a4;
                    fu[0] = u32(v0);
                    fu[12] = bozo::fmul(ctx, fu[12], fu[0]);
                L_3a7a90:;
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
                    if(a1 != v0){
                        a0 = 0;
                    }else{
                        v0 = 0x2c160000;
                        v0 = 0x2c167e89;
                        a0 = a0 ^ v0;
                    }
                    at = 0x370000;
                    v1 = lw(0x36d880);   // the battle system
                    fu[0] = bozo::ps2f::toInt(fu[12]);
                    a1 = lw(u32(v1) + 0x68);
                    v0 = sx32(fu[0]);
                    a2 = lw(u32(v1) + 0x60);
                    v0 = sx32(u32(a0) - u32(v0));
                    a3 = lhu(u32(v1) + 0x54);
                    a0 = lw(u32(v1) + 0x84);
                    a1 = lw(u32(a1) + 0x19c);
                    a1 = a1 << 45;
                    a1 = a1 >> 57;
                    a1 = a2 ^ a1;
                    a0 = sx32(u32(a0) + u32(a1));
                    a0 = a0 & 0xffff;
                    if(a3 != a0){
                        v0 = 0;
                    }
                    a0 = 0xe0000;
                    a1 = 0xebb63;
                    a0 = 0xe0000;
                    v0 = sx32(u32(v0) + u32(a1));
                    t0 = 0xebb63;
                    a1 = 0xe0000;
                    a0 = 0x120000;
                    a1 = 0xebb63;
                    a3 = 0x12c5c3;
                    a1 = s64(v0) < s64(a1) ? 1u : 0u;
                    a2 = a1 & 0xff;
                    a0 = 0x120000;
                    a1 = 0x12c5c4;
                    if (a2 != 0) v0 = t0;
                    a2 = s64(v0) < s64(a1) ? 1u : 0u;
                    a0 = 0xfffffffffff10000ull;
                    a1 = 0xfffffffffff1449dull;
                    a2 = a2 & 0xff;
                    a0 = 0x2c160000;
                    if (a2 == 0) v0 = a3;
                    a0 = 0x2c167e89;
                    v0 = sx32(u32(v0) + u32(a1));
                    v0 = v0 ^ a0;
                    sw(u32(v1) + 0x60, u32(v0));
                    a0 = lw(u32(v1) + 0x68);
                    a1 = lw(u32(v1) + 0x60);
                    v0 = lw(u32(v1) + 0x84);
                    a0 = lw(u32(a0) + 0x19c);
                    a0 = a0 << 45;
                    a0 = a0 >> 57;
                    a0 = a1 ^ a0;
                    v0 = sx32(u32(v0) + u32(a0));
                    v0 = v0 & 0xffff;
                    sh(u32(v1) + 0x54, u32(v0));
                }
                fu[12] = fu[21];
                if(s0 == 0){
                    if(fp == 0) goto L_3a7bd8;
                }
                v0 = 0x403d0000;
                v0 = 0x403d70a4;
                fu[0] = u32(v0);
                fu[12] = bozo::fmul(ctx, fu[12], fu[0]);
            L_3a7bd8:;
                a0 = s4;
                if(call.direct(0x3a60b0,0x3a7be0))return;
            L_3a7be0:;
                v1 = 0x41c80000;
                fu[0] = u32(v1);
                fu[12] = bozo::fmul(ctx, fu[0], fu[21]);
                if(s0 == 0){
                    if(fp == 0) goto L_3a7c10;
                }
                v1 = 0x3ff40000;
                v1 = 0x3ff47ae1;
                fu[0] = u32(v1);
                fu[12] = bozo::fmul(ctx, fu[12], fu[0]);
            L_3a7c10:;
                v1 = 0x27000000;
                fu[0] = bozo::ps2f::toInt(fu[12]);
                a0 = 0x27009ce5;
                t1 = 0;
                a2 = 0x2477;
                a1 = 0x9687;
                v1 = sx32(fu[0]);
                t4 = 0x9688;
                goto L_3a7da0;
            L_3a7c38:;
                a3 = sx32(u32(t1) << 2);
                a3 = sx32(u32(a3) + u32(s3));
                t0 = lw(u32(a3) + 0x34);
                if(t0 != 0){
                    a3 = 1;
                    if(t0 != 0){
                        a3 = lw(u32(t0) + 0x818);
                        if(a3 == 0){
                            a3 = 1;
                            goto L_3a7cd0;
                        }
                        t6 = lw(u32(a3) + 0x14);
                        t5 = lhu(u32(a3) + 0x62);
                        t3 = lw(u32(a3) + 0x30);
                        t2 = lw(u32(a3) + 4);
                        t3 = sx32(u32(t5) + u32(t3));
                        a3 = lw(u32(a3) + 0x1c);
                        t2 = t2 ^ t3;
                        a3 = a3 ^ t2;
                        if(t6 != a3){
                            a3 = 0x120;
                        }else{
                            a3 = t5 ^ 0xa9c3;
                        }
                        a3 = a3 & 0x20;
                        if(a3 != 0){
                            a3 = 1;
                            goto L_3a7cd0;
                        }
                        a3 = 0;
                    }
                L_3a7cd0:;
                    if(a3 != 0) goto L_3a7d98;
                    a3 = 1;
                    if(t0 != 0){
                        a3 = lbu(u32(t0) + 0x1006);
                        a3 = a3 << 62;
                        a3 = a3 >> 63;
                        a3 = a3 & 0xff;
                    }
                    if(a3 != 0) goto L_3a7d98;
                    t3 = lw(u32(t0) + 0x334);
                    t2 = lw(u32(t0) + 0x840);
                    a3 = lw(u32(t0) + 0xa28);
                    t5 = lw(u32(t0) + 0x3d4);
                    t2 = t3 ^ t2;
                    a3 = sx32(u32(a3) + u32(t2));
                    {const bool c=t5 == a3; a3 = 0;
                        if(!c){
                        }else{
                            a3 = t3 ^ a0;
                        }
                    }
                    t5 = lw(u32(t0) + 0x334);
                    t3 = lw(u32(t0) + 0x840);
                    t2 = lw(u32(t0) + 0xa28);
                    t6 = lw(u32(t0) + 0x3d4);
                    t3 = t5 ^ t3;
                    t2 = sx32(u32(t2) + u32(t3));
                    a3 = sx32(u32(a3) - u32(v1));
                    if(t6 != t2){
                        a3 = 0;
                    }
                    a3 = sx32(u32(a3) + 0x2477);
                    t2 = s64(a3) < 9335ll ? 1u : 0u;
                    t2 = t2 & 0xff;
                    if (t2 != 0) a3 = a2;
                    t2 = s64(a3) < s64(t4) ? 1u : 0u;
                    t2 = t2 & 0xff;
                    if (t2 == 0) a3 = a1;
                    a3 = sx32(u32(a3) - 0x2477);
                    a3 = a3 ^ a0;
                    sw(u32(t0) + 0x334, u32(a3));
                    t3 = lw(u32(t0) + 0x334);
                    t2 = lw(u32(t0) + 0x840);
                    a3 = lw(u32(t0) + 0xa28);
                    t2 = t3 ^ t2;
                    a3 = sx32(u32(a3) + u32(t2));
                    sw(u32(t0) + 0x3d4, u32(a3));
                }
            L_3a7d98:;
                t1 = sx32(u32(t1) + 1);
            L_3a7da0:;
                a3 = s64(t1) < 12ll ? 1u : 0u;
                if(a3 != 0){if(call.checkpoint(32,0x3a7c38)){call.left=true;return;} goto L_3a7c38;}
            }
            v1 = 0x420c0000;
            fu[0] = u32(v1);
            at = 0x370000;
            a1 = lw(0x36d880);   // the battle system
            fu[12] = bozo::fmul(ctx, fu[0], fu[21]);
            fu[0] = bozo::ps2f::toInt(fu[12]);
            a0 = lw(u32(a1) + 0x48);
            v1 = sx32(fu[0]);
            v1 = sx32(u32(v1) + u32(a0));
            sw(u32(a1) + 0x48, u32(v1));
        }
        if(s7 != s1){
            if(s7 == 0){
                sw(u32(s4) + 0x18, 0);
                a1 = 0;
                a2 = lw(u32(s4) + 0x364);
                a0 = 2;
                goto L_3a7e18;
            L_3a7e08:;
                v1 = sx32(u32(a1) << 5);
                v1 = sx32(u32(a2) + u32(v1));
                a1 = sx32(u32(a1) + 1);
                sb(u32(v1) + 0x4c8, u32(a0));
            L_3a7e18:;
                v1 = s64(a1) < 4ll ? 1u : 0u;
                if(v1 != 0){if(call.checkpoint(32,0x3a7e08)){call.left=true;return;} goto L_3a7e08;}
                sb(u32(s4) + 0x42c, 0);
                goto L_3a7f80;
            }
            s3 = 0;
            if(s6 != 0){
                s3 = 1;
            }
            v1 = lw(u32(s4) + 0xf4);
            at = 0x370000;
            if(v1 != 0){
                v0 = lw(0x36d880);   // the battle system
                a2 = lw(u32(s4) + 0x180);
                a3 = lw(u32(s4) + 0x184);
                v0 = lw(u32(v0) + 0x68);
                a0 = lw(u32(v0) + 0xe4);
                a1 = lw(u32(s4) + 0x17c);
                if(call.direct(0x3d47e0,0x3a7e68))return;
            L_3a7e68:;
                v1 = v0 & 0xff;
                if(v1 != 0){
                    if(s3 != 0){
                        a0 = lw(u32(s4) + 0xf4);
                        a1 = 1;
                        if(call.direct(0x47ded0,0x3a7e88))return;
                    L_3a7e88:;
                        goto L_3a7ea0;
                    }
                    a0 = lw(u32(s4) + 0xf4);
                    a1 = 0;
                    if(call.direct(0x47ded0,0x3a7e9c))return;
                L_3a7e9c:;
                }
            L_3a7ea0:;
                sw(u32(s4) + 0xf4, 0);
            }
            s0 = 0;
            goto L_3a7f40;
        L_3a7eb0:;
            v1 = sx32(u32(s0) << 2);
            a0 = sx32(u32(v1) + u32(s4));
            v1 = lw(u32(a0) + 0xf8);
            at = 0x370000;
            if(v1 != 0){
                a1 = lw(u32(a0) + 0x3e0);
                v0 = lw(0x36d880);   // the battle system
                a2 = lw(u32(a0) + 0x3f0);
                a3 = lw(u32(a0) + 0x400);
                v0 = lw(u32(v0) + 0x68);
                a0 = lw(u32(v0) + 0xe4);
                if(call.direct(0x3d47e0,0x3a7ee0))return;
            L_3a7ee0:;
                v1 = v0 & 0xff;
                if(v1 != 0){
                    v0 = sx32(u32(s0) << 2);
                    if(s3 != 0){
                        v0 = sx32(u32(v0) + u32(s4));
                        a0 = lw(u32(v0) + 0xf8);
                        a1 = 1;
                        if(call.direct(0x47ade0,0x3a7f04))return;
                    L_3a7f04:;
                        goto L_3a7f28;
                    }
                    v0 = sx32(u32(s0) << 2);
                    v0 = sx32(u32(v0) + u32(s4));
                    a0 = lw(u32(v0) + 0xf8);
                    a1 = 0;
                    if(call.direct(0x47ade0,0x3a7f24))return;
                L_3a7f24:;
                }
            L_3a7f28:;
                v1 = sx32(u32(s0) << 2);
                v1 = sx32(u32(v1) + u32(s4));
                sw(u32(v1) + 0xf8, 0);
            }
            s0 = sx32(u32(s0) + 1);
        L_3a7f40:;
            v1 = s64(s0) < 4ll ? 1u : 0u;
            a0 = 1;
            if(v1 != 0){if(call.checkpoint(32,0x3a7eb0)){call.left=true;return;} goto L_3a7eb0;}
            if(s7 != a0) goto L_3a7f80;
            a2 = lw(u32(s4) + 0x364);
            a1 = 0;
            goto L_3a7f70;
        L_3a7f60:;
            v1 = sx32(u32(a1) << 5);
            v1 = sx32(u32(a2) + u32(v1));
            a1 = sx32(u32(a1) + 1);
            sb(u32(v1) + 0x4c8, u32(a0));
        L_3a7f70:;
            v1 = s64(a1) < 4ll ? 1u : 0u;
            if(v1 != 0){if(call.checkpoint(32,0x3a7f60)){call.left=true;return;} goto L_3a7f60;}
        }
    L_3a7f80:;
        if(s6 == 0){
            if(s2 == 0) goto L_3a8090;
            a0 = lw(u32(s2) + 0x88);
            v1 = 10;
            at = 0x370000;
            if(a0 == v1) goto L_3a8090;
            v1 = lw(0x36d880);   // the battle system
            v0 = lw(u32(v1) + 0x68);
            v0 = lbu(u32(v0) + 0x19f);
            v0 = v0 & 1;
            if(v0 != 0){
                a0 = lw(u32(v1) + 0x78);
                a1 = 4;
                if(a0 == 0) goto L_3a7fd8;
                if(call.guest(0x514600,0x3a7fcc))return;
            L_3a7fcc:;
                if(v0 == 0) goto L_3a8090;
            }
        L_3a7fd8:;
            at = 0x370000;
            v0 = lw(0x36d880);   // the battle system
            v0 = lw(u32(v0) + 0x68);
            a0 = lw(u32(v0) + 0xf0);
            t9 = lw(u32(a0));
            t9 = lw(u32(t9) + 0xdc);
            a1 = sx32(u32(s2) + 0x150);
            if(call.guest(u32(t9),0x3a7ff8))return;
        L_3a7ff8:;
            a0 = v0 & 0xff;
            if(a0 != 0){
                v1 = lbu(u32(s4) + 0x42c);
                {const bool c=v1 == 0; v1 = 1;
                    if(!c){
                        if(s1 != v1) goto L_3a8088;
                        if(s7 != 0) goto L_3a8088;
                    }
                }
                a0 = s4;
                a1 = 0;
                if(call.direct(0x39caa0,0x3a802c))return;
            L_3a802c:;
                a0 = s4;
                if(call.direct(0x39bd40,0x3a8034))return;
            L_3a8034:;
                at = 0x370000;
                v1 = 0;
                a2 = lw(0x36d880);   // the battle system
                a1 = 0;
                a0 = -225;
                v1 = 5;
                a3 = lw(u32(a2) + 0x68);
                at = 0x370000;
                a2 = lbu(u32(a3) + 0xf8);
                a0 = a2 & a0;
                a0 = a0 | a1;
                sb(u32(a3) + 0xf8, u32(a0));
                sw(u32(s4) + 0x18, u32(v1));
                v1 = lw(0x36d880);   // the battle system
                a0 = lw(u32(v1) + 0x78);
                a1 = 1;
                if(a0 != 0){
                    a2 = 1;
                    if(call.guest(0x5145e0,0x3a8080))return;
                }
            L_3a8080:;
                goto L_3a8128;
            }
        L_3a8088:;
            sb(u32(s4) + 0x42c, u32(a0));
        }
    L_3a8090:;
        at = 0x370000;
        a0 = lw(0x36d880);   // the battle system
        v1 = lw(u32(a0) + 0x68);
        v1 = lbu(u32(v1) + 0x19f);
        v1 = v1 & 1;
        if(v1 == 0) goto L_3a8128;
        a0 = lw(u32(a0) + 0x78);
        if(a0 == 0) goto L_3a8128;
        a1 = lw(u32(a0) + 0x1c);
        v1 = 2;
        if(a1 == v1){
            fu[1] = lwu(u32(s4) + 0x448);
            v1 = 0x42cb0000;
            v1 = 0x42cb999a;
            fu[0] = u32(v1);
            bozo::fcompare(ctx, bozo::ps2f::le(fu[1], fu[0]));
            if(!bozo::fcond(ctx)) goto L_3a8118;
        }
        v1 = 9;
        if(a1 != v1) goto L_3a8128;
        fu[1] = lwu(u32(s4) + 0x448);
        v1 = 0x434b0000;
        v1 = 0x434b3333;
        fu[0] = u32(v1);
        bozo::fcompare(ctx, bozo::ps2f::le(fu[1], fu[0]));
        if(bozo::fcond(ctx)) goto L_3a8128;
    L_3a8118:;
        a1 = 1;
        a2 = 1;
        if(call.guest(0x5145e0,0x3a8124))return;
    L_3a8124:;
        sw(u32(s4) + 0x448, 0);
    }
L_3a8128:;
    ra = ld(u32(sp) + 0xa0);
    call.load128(u32(sp) + 0x90, 30);
    fu[21] = lwu(u32(sp) + 4);
    call.load128(u32(sp) + 0x80, 23);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x70, 22);
    call.load128(u32(sp) + 0x60, 21);
    call.load128(u32(sp) + 0x50, 20);
    call.load128(u32(sp) + 0x40, 19);
    call.load128(u32(sp) + 0x30, 18);
    call.load128(u32(sp) + 0x20, 17);
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0xe0);
    return;
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3b8150[]={
    {0x3b81b0,0},
    {0x3b8794,0x10c210},
    {0x3b87bc,0x505c80,true},
    {0x3b8870,0x505c80,true},
    {0x3b8928,0x10c210},
    {0x3b8950,0x505c80,true},
    {0x3b8a00,0x505c80,true},
    {0x3b8ab4,0x505c80,true},
    {0x3b8b6c,0x505c80,true},
    {0x3b8b9c,0x505c80,true},
    {0x3b8c54,0x505c80,true},
    {0x3b8c70,0x505c80,true},
    {0x3b8ca0,0x505c80,true},
    {0x3b8d54,0x505c80,true},
    {0x3b8e14,0x505c80,true},
    {0x3b8ecc,0x505c80,true},
    {0x3b8ee8,0x505c80,true},
    {0x3b8f24,0x505c80,true},
    {0x3b8fe4,0x505c80,true},
    {0x3b9098,0x505c80,true},
    {0x3b9148,0x505c80,true},
    {0x3b9208,0x505c80,true},
    {0x3b92b8,0x505c80,true},
    {0x3b92e8,0x505c80,true},
    {0x3b9398,0x505c80,true},
    {0x3b9448,0x505c80,true},
    {0x3b9464,0x505c80,true},
    {0x3b95a8,0x505c80,true},
    {0x3b9658,0x505c80,true},
    {0x3b9674,0x505c80,true},
    {0x3b96a0,0x505c80,true},
    {0x3b9780,0x505c80,true},
    {0x3b9830,0x505c80,true},
    {0x3b98f0,0x505c80,true},
    {0x3b99a0,0x505c80,true},
    {0x3b9a60,0x10c210},
    {0x3b9aa8,0x100ab0},
    {0x3b9abc,0x36eb10,true},
    {0x3b9adc,0x36e750,true},
    {0x3b9b14,0},
    {0x3b9b30,0},
    {0x3b9b44,0x100ab0},
    {0x3b9c20,0},
    {0x3b9cd8,0},
    {0x3b9d1c,0},
    {0x3b9d70,0},
    {0x3b9d88,0},
    {0x3b9d98,0},
    {0x3b9df8,0},
    {0x3b9ec8,0},
    {0x3b9f74,0x10c210},
    {0x3ba050,0},
    {0x3ba070,0},
    {0x3ba0cc,0x100ab0},
    {0x3ba1a0,0},
    {0x3ba258,0},
    {0x3ba29c,0},
    {0x3ba2d0,0},
    {0x3ba390,0x10c210},
    {0x3ba3d8,0},
    {0x3ba420,0x10c210},
    {0x3ba440,0x10c210},
    {0x3ba488,0},
    {0x3ba4ac,0x10c210},
    {0x3ba4d0,0x10c210},
    {0x3ba4f8,0x10c210},
    {0x3ba530,0x10c210},
    {0x3ba558,0x10c210},
    {0x3ba580,0x10c210},
    {0x3ba5b8,0x100ab0},
    {0x3ba5cc,0x36eb10,true},
    {0x3ba5ec,0x36e750,true},
    {0x3ba618,0},
    {0x3ba630,0},
    {0x3ba778,0x3d97b0,true},
};
}
// mod028::fn_3b8150 (mod028 3b8150): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3b8150,"mod028::fn_3b8150",0x27bdfdd0u,kSites_3b8150)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3b8150:break;
    case 0x3b81b0:goto L_3b81b0;
    case 0x3b8794:goto L_3b8794;
    case 0x3b87bc:goto L_3b87bc;
    case 0x3b8870:goto L_3b8870;
    case 0x3b8928:goto L_3b8928;
    case 0x3b8950:goto L_3b8950;
    case 0x3b8a00:goto L_3b8a00;
    case 0x3b8ab4:goto L_3b8ab4;
    case 0x3b8b6c:goto L_3b8b6c;
    case 0x3b8b9c:goto L_3b8b9c;
    case 0x3b8c54:goto L_3b8c54;
    case 0x3b8c70:goto L_3b8c70;
    case 0x3b8ca0:goto L_3b8ca0;
    case 0x3b8d54:goto L_3b8d54;
    case 0x3b8e14:goto L_3b8e14;
    case 0x3b8ecc:goto L_3b8ecc;
    case 0x3b8ee8:goto L_3b8ee8;
    case 0x3b8f24:goto L_3b8f24;
    case 0x3b8fe4:goto L_3b8fe4;
    case 0x3b9098:goto L_3b9098;
    case 0x3b9148:goto L_3b9148;
    case 0x3b9208:goto L_3b9208;
    case 0x3b92b8:goto L_3b92b8;
    case 0x3b92e8:goto L_3b92e8;
    case 0x3b9398:goto L_3b9398;
    case 0x3b9448:goto L_3b9448;
    case 0x3b9464:goto L_3b9464;
    case 0x3b95a8:goto L_3b95a8;
    case 0x3b9658:goto L_3b9658;
    case 0x3b9674:goto L_3b9674;
    case 0x3b96a0:goto L_3b96a0;
    case 0x3b9780:goto L_3b9780;
    case 0x3b9830:goto L_3b9830;
    case 0x3b98f0:goto L_3b98f0;
    case 0x3b99a0:goto L_3b99a0;
    case 0x3b9a60:goto L_3b9a60;
    case 0x3b9aa8:goto L_3b9aa8;
    case 0x3b9abc:goto L_3b9abc;
    case 0x3b9adc:goto L_3b9adc;
    case 0x3b9b14:goto L_3b9b14;
    case 0x3b9b30:goto L_3b9b30;
    case 0x3b9b44:goto L_3b9b44;
    case 0x3b9c20:goto L_3b9c20;
    case 0x3b9cd8:goto L_3b9cd8;
    case 0x3b9d1c:goto L_3b9d1c;
    case 0x3b9d70:goto L_3b9d70;
    case 0x3b9d88:goto L_3b9d88;
    case 0x3b9d98:goto L_3b9d98;
    case 0x3b9df8:goto L_3b9df8;
    case 0x3b9ec8:goto L_3b9ec8;
    case 0x3b9f74:goto L_3b9f74;
    case 0x3ba050:goto L_3ba050;
    case 0x3ba070:goto L_3ba070;
    case 0x3ba0cc:goto L_3ba0cc;
    case 0x3ba1a0:goto L_3ba1a0;
    case 0x3ba258:goto L_3ba258;
    case 0x3ba29c:goto L_3ba29c;
    case 0x3ba2d0:goto L_3ba2d0;
    case 0x3ba390:goto L_3ba390;
    case 0x3ba3d8:goto L_3ba3d8;
    case 0x3ba420:goto L_3ba420;
    case 0x3ba440:goto L_3ba440;
    case 0x3ba488:goto L_3ba488;
    case 0x3ba4ac:goto L_3ba4ac;
    case 0x3ba4d0:goto L_3ba4d0;
    case 0x3ba4f8:goto L_3ba4f8;
    case 0x3ba530:goto L_3ba530;
    case 0x3ba558:goto L_3ba558;
    case 0x3ba580:goto L_3ba580;
    case 0x3ba5b8:goto L_3ba5b8;
    case 0x3ba5cc:goto L_3ba5cc;
    case 0x3ba5ec:goto L_3ba5ec;
    case 0x3ba618:goto L_3ba618;
    case 0x3ba630:goto L_3ba630;
    case 0x3ba778:goto L_3ba778;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x230);
    at = 0x370000;
    sd(u32(sp) + 0x70, ra);
    call.save128(u32(sp) + 0x60, 22);
    call.save128(u32(sp) + 0x50, 21);
    call.save128(u32(sp) + 0x40, 20);
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    v1 = lw(0x36d880);   // the battle system
    a0 = lw(u32(v1) + 0x68);
    v1 = lbu(u32(a0) + 0xf8);
    v1 = v1 << 59;
    v1 = v1 >> 63;
    if(v1 == 0){
        s2 = lw(u32(a0) + 0xe8);
        s1 = sx32(u32(sp) + 0x1f0);
        s5 = 0;
        a2 = 0;
        v1 = s1;
        a0 = sx32(u32(sp) + 0x200);
        a1 = s2;
        for(;;){
        L_3b81b0:;
            t4 = lw(u32(a1) + 0x34);
            if(t4 != 0){
                a3 = 1;
                if(t4 != 0){
                    a3 = lw(u32(t4) + 0x818);
                    if(a3 == 0){
                        a3 = 1;
                        goto L_3b8238;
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
                        goto L_3b8238;
                    }
                    a3 = 0;
                }
            L_3b8238:;
                if(a3 != 0) goto L_3b8270;
                sw(u32(a0), u32(t4));
                s5 = sx32(u32(s5) + 1);
                a3 = lw(u32(t4) + 0x818);
                a0 = sx32(u32(a0) + 4);
                t0 = lh(u32(a3));
                a3 = lw(u32(a3) + 0x1c);
                t0 = t0 ^ 0x3f97;
                a3 = a3 & 0x7fff;
                a3 = a3 ^ 0x3b9a;
                a3 = t0 ^ a3;
                sw(u32(v1), u32(a3));
                v1 = sx32(u32(v1) + 4);
            }
        L_3b8270:;
            a2 = sx32(u32(a2) + 1);
            a3 = s64(a2) < 4ll ? 1u : 0u;
            a1 = sx32(u32(a1) + 4);
            if(a3 == 0)break;
            if(call.checkpoint(32,0x3b81b0)){call.left=true;return;}
        }
        at = 0x370000;
        a3 = -1;
        a0 = lw(0x36d880);   // the battle system
        s0 = sx32(u32(sp) + 0x22c);
        s6 = sx32(u32(sp) + 0x224);
        s4 = 0;
        s3 = 0;
        a1 = lw(u32(a0) + 0x68);
        v1 = lbu(u32(a0) + 0x5b);
        a2 = lw(u32(a1) + 0x1a4);
        a1 = lhu(u32(a1) + 0x1a6);
        a2 = a2 << 44;
        a2 = a2 >> 56;
        sw(u32(sp) + 0x228, u32(a3));
        a1 = a1 << 51;
        sw(u32(s0), u32(a3));
        sw(u32(sp) + 0x220, 0);
        sw(u32(s6), 0);
        a3 = lw(u32(a0) + 0x68);
        a3 = lbu(u32(a3) + 0x19c);
        a3 = a3 & 1;
        a1 = a1 >> 57;
        if(a3 == 0){
            t0 = lw(u32(a0) + 0xf4);
            t0 = lw(u32(t0) + 0x3ec);
            t1 = sx32(u32(t0) + 0x90e);
            t0 = s64(t1) < 7318ll ? 1u : 0u;
            a3 = 0;
            if(t0 == 0){
                at = s64(t1) < 8358ll ? 1u : 0u;
                if(at == 0) goto L_3b8308;
                a3 = 1;
            }
        L_3b8308:;
            t0 = 0x18;
            {const bool c=a2 != t0; t0 = 6;
                if(!c){
                    if(v1 != t0) goto L_3b83b8;
                    a3 = 0x3c6e0000;
                    at = 0x360000;
                    t2 = 0x3c6ef35f;
                    v1 = lwu(0x35da00);   // the random seed
                    a3 = 0x2c40000;
                    s4 = 1;
                    t1 = 0x2c4affa;
                    a3 = 0xffffffffb8f30000ull;
                    t0 = 0xffffffffb8f34b99ull;
                    a3 = lw(u32(sp) + 0x200);
                    t3 = v1 << 6;
                    at = 0x360000;
                    t3 = t3 + v1;
                    t3 = t3 << 6;
                    t3 = t3 + v1;
                    sw(u32(sp) + 0x220, u32(a3));
                    a3 = t3 << 2;
                    a3 = a3 + v1;
                    a3 = a3 << 2;
                    a3 = a3 + v1;
                    v1 = a3 << 2;
                    a3 = a3 + v1;
                    v1 = a3 << 2;
                    v1 = a3 + v1;
                    v1 = v1 + t2;
                    v1 = v1 << 32;
                    v1 = static_cast<uint64_t>(s64(v1) >> 32);
                    bozo::divu(ctx->hi, ctx->lo, u32(v1), u32(t1));
                    sw(0x35da00, u32(v1));   // the random seed
                    v1 = ctx->hi;
                    bozo::multu(ctx->hi, ctx->lo, u32(t0), u32(v1));
                    v1 = ctx->hi;
                    v1 = sx32(u32(v1) >> 24);
                    v1 = sx32(u32(v1) + 0xf);
                    sw(u32(sp) + 0x228, u32(v1));
                    goto L_3b8768;
                }
            }
        L_3b83b8:;
            t0 = 0x1c;
            {const bool c=a2 != t0; t0 = 9;
                if(!c){
                    if(v1 != t0) goto L_3b8468;
                    a3 = 0x3c6e0000;
                    at = 0x360000;
                    t2 = 0x3c6ef35f;
                    v1 = lwu(0x35da00);   // the random seed
                    a3 = 0x2c40000;
                    s4 = 1;
                    t1 = 0x2c4affa;
                    a3 = 0xffffffffb8f30000ull;
                    t0 = 0xffffffffb8f34b99ull;
                    a3 = lw(u32(sp) + 0x200);
                    t3 = v1 << 6;
                    at = 0x360000;
                    t3 = t3 + v1;
                    t3 = t3 << 6;
                    t3 = t3 + v1;
                    sw(u32(sp) + 0x220, u32(a3));
                    a3 = t3 << 2;
                    a3 = a3 + v1;
                    a3 = a3 << 2;
                    a3 = a3 + v1;
                    v1 = a3 << 2;
                    a3 = a3 + v1;
                    v1 = a3 << 2;
                    v1 = a3 + v1;
                    v1 = v1 + t2;
                    v1 = v1 << 32;
                    v1 = static_cast<uint64_t>(s64(v1) >> 32);
                    bozo::divu(ctx->hi, ctx->lo, u32(v1), u32(t1));
                    sw(0x35da00, u32(v1));   // the random seed
                    v1 = ctx->hi;
                    bozo::multu(ctx->hi, ctx->lo, u32(t0), u32(v1));
                    v1 = ctx->hi;
                    v1 = sx32(u32(v1) >> 24);
                    v1 = sx32(u32(v1) + 0x11);
                    sw(u32(sp) + 0x228, u32(v1));
                    goto L_3b8768;
                }
            }
        L_3b8468:;
            t0 = 0x23;
            {const bool c=a2 != t0; t0 = 13;
                if(!c){
                    if(v1 != t0) goto L_3b8518;
                    a3 = 0x3c6e0000;
                    at = 0x360000;
                    t2 = 0x3c6ef35f;
                    v1 = lwu(0x35da00);   // the random seed
                    a3 = 0x2c40000;
                    s4 = 1;
                    t1 = 0x2c4affa;
                    a3 = 0xffffffffb8f30000ull;
                    t0 = 0xffffffffb8f34b99ull;
                    a3 = lw(u32(sp) + 0x200);
                    t3 = v1 << 6;
                    at = 0x360000;
                    t3 = t3 + v1;
                    t3 = t3 << 6;
                    t3 = t3 + v1;
                    sw(u32(sp) + 0x220, u32(a3));
                    a3 = t3 << 2;
                    a3 = a3 + v1;
                    a3 = a3 << 2;
                    a3 = a3 + v1;
                    v1 = a3 << 2;
                    a3 = a3 + v1;
                    v1 = a3 << 2;
                    v1 = a3 + v1;
                    v1 = v1 + t2;
                    v1 = v1 << 32;
                    v1 = static_cast<uint64_t>(s64(v1) >> 32);
                    bozo::divu(ctx->hi, ctx->lo, u32(v1), u32(t1));
                    sw(0x35da00, u32(v1));   // the random seed
                    v1 = ctx->hi;
                    bozo::multu(ctx->hi, ctx->lo, u32(t0), u32(v1));
                    v1 = ctx->hi;
                    v1 = sx32(u32(v1) >> 24);
                    v1 = sx32(u32(v1) + 0x13);
                    sw(u32(sp) + 0x228, u32(v1));
                    goto L_3b8768;
                }
            }
        L_3b8518:;
            t0 = 0x2f;
            {const bool c=a2 != t0; t0 = 15;
                if(!c){
                    if(v1 != t0) goto L_3b85c8;
                    a3 = 0x3c6e0000;
                    at = 0x360000;
                    t2 = 0x3c6ef35f;
                    v1 = lwu(0x35da00);   // the random seed
                    a3 = 0x2c40000;
                    s4 = 1;
                    t1 = 0x2c4affa;
                    a3 = 0xffffffffb8f30000ull;
                    t0 = 0xffffffffb8f34b99ull;
                    a3 = lw(u32(sp) + 0x200);
                    t3 = v1 << 6;
                    at = 0x360000;
                    t3 = t3 + v1;
                    t3 = t3 << 6;
                    t3 = t3 + v1;
                    sw(u32(sp) + 0x220, u32(a3));
                    a3 = t3 << 2;
                    a3 = a3 + v1;
                    a3 = a3 << 2;
                    a3 = a3 + v1;
                    v1 = a3 << 2;
                    a3 = a3 + v1;
                    v1 = a3 << 2;
                    v1 = a3 + v1;
                    v1 = v1 + t2;
                    v1 = v1 << 32;
                    v1 = static_cast<uint64_t>(s64(v1) >> 32);
                    bozo::divu(ctx->hi, ctx->lo, u32(v1), u32(t1));
                    sw(0x35da00, u32(v1));   // the random seed
                    v1 = ctx->hi;
                    bozo::multu(ctx->hi, ctx->lo, u32(t0), u32(v1));
                    v1 = ctx->hi;
                    v1 = sx32(u32(v1) >> 24);
                    v1 = sx32(u32(v1) + 0x15);
                    sw(u32(sp) + 0x228, u32(v1));
                    goto L_3b8768;
                }
            }
        L_3b85c8:;
            t0 = 0x34;
            {const bool c=a2 != t0; t0 = 11;
                if(!c){
                    if(v1 != t0) goto L_3b8680;
                    if(a3 != 0) goto L_3b8680;
                    a3 = 0x3c6e0000;
                    at = 0x360000;
                    t2 = 0x3c6ef35f;
                    v1 = lwu(0x35da00);   // the random seed
                    a3 = 0x2c40000;
                    s4 = 1;
                    t1 = 0x2c4affa;
                    a3 = 0xffffffffb8f30000ull;
                    t0 = 0xffffffffb8f34b99ull;
                    a3 = lw(u32(sp) + 0x200);
                    t3 = v1 << 6;
                    at = 0x360000;
                    t3 = t3 + v1;
                    t3 = t3 << 6;
                    t3 = t3 + v1;
                    sw(u32(sp) + 0x220, u32(a3));
                    a3 = t3 << 2;
                    a3 = a3 + v1;
                    a3 = a3 << 2;
                    a3 = a3 + v1;
                    v1 = a3 << 2;
                    a3 = a3 + v1;
                    v1 = a3 << 2;
                    v1 = a3 + v1;
                    v1 = v1 + t2;
                    v1 = v1 << 32;
                    v1 = static_cast<uint64_t>(s64(v1) >> 32);
                    bozo::divu(ctx->hi, ctx->lo, u32(v1), u32(t1));
                    sw(0x35da00, u32(v1));   // the random seed
                    v1 = ctx->hi;
                    bozo::multu(ctx->hi, ctx->lo, u32(t0), u32(v1));
                    v1 = ctx->hi;
                    v1 = sx32(u32(v1) >> 24);
                    v1 = sx32(u32(v1) + 0x18);
                    sw(u32(sp) + 0x228, u32(v1));
                    goto L_3b8768;
                }
            }
        L_3b8680:;
            t0 = 0x39;
            {const bool c=a2 != t0; t0 = 8;
                if(!c){
                    if(v1 != t0) goto L_3b86b8;
                    if(a3 != 0) goto L_3b86b8;
                    v1 = 0x17;
                    s4 = 1;
                    sw(u32(sp) + 0x228, u32(v1));
                    v1 = lw(u32(sp) + 0x200);
                    sw(u32(sp) + 0x220, u32(v1));
                    goto L_3b8768;
                }
            }
        L_3b86b8:;
            a3 = 0x6e;
            {const bool c=a2 != a3; a3 = 0x17;
                if(!c){
                    if(v1 != a3) goto L_3b8768;
                    a3 = 0x3c6e0000;
                    at = 0x360000;
                    t2 = 0x3c6ef35f;
                    v1 = lwu(0x35da00);   // the random seed
                    a3 = 0x2c40000;
                    s4 = 1;
                    t1 = 0x2c4affa;
                    a3 = 0xffffffffb8f30000ull;
                    t0 = 0xffffffffb8f34b99ull;
                    a3 = lw(u32(sp) + 0x200);
                    t3 = v1 << 6;
                    at = 0x360000;
                    t3 = t3 + v1;
                    t3 = t3 << 6;
                    t3 = t3 + v1;
                    sw(u32(sp) + 0x220, u32(a3));
                    a3 = t3 << 2;
                    a3 = a3 + v1;
                    a3 = a3 << 2;
                    a3 = a3 + v1;
                    v1 = a3 << 2;
                    a3 = a3 + v1;
                    v1 = a3 << 2;
                    v1 = a3 + v1;
                    v1 = v1 + t2;
                    v1 = v1 << 32;
                    v1 = static_cast<uint64_t>(s64(v1) >> 32);
                    bozo::divu(ctx->hi, ctx->lo, u32(v1), u32(t1));
                    sw(0x35da00, u32(v1));   // the random seed
                    v1 = ctx->hi;
                    bozo::multu(ctx->hi, ctx->lo, u32(t0), u32(v1));
                    v1 = ctx->hi;
                    v1 = sx32(u32(v1) >> 24);
                    v1 = sx32(u32(v1) + 0x1a);
                    sw(u32(sp) + 0x228, u32(v1));
                }
            }
        L_3b8768:;
            if(s4 == 0) goto L_3b8778;
            s3 = 1;
        }
    L_3b8778:;
        v1 = 0x74;
        if(s4 == 0){
            if(a2 == v1){
                v0 = 0x900000;
                a0 = 0x907e7b;
                if(call.guest(0x10c210,0x3b8794))return;   // random below
            L_3b8794:;
                at = 0x470000;
                at = 0x47db2e;
                at = v0 < at ? 1 : 0;
                {const bool c=at == 0; at = 0x370000; if(c){goto L_3b8858;}}
                a1 = 0x5aa;
                a0 = lw(0x36d880);   // the battle system
                a2 = 0;
                a3 = 0;
                if(call.direct(0x505c80,0x3b87bc))return;
            L_3b87bc:;
                at = 0x360000;
                v1 = 0x3c6e0000;
                a3 = lwu(0x35da00);   // the random seed
                a1 = 0x3c6ef35f;
                a0 = 0x37a0000;
                v1 = 0x37300000;
                a0 = 0x37a9fc7;
                v1 = 0x37303219;
                sw(u32(sp) + 0x220, u32(v0));
                s4 = 1;
                a2 = a3 << 6;
                at = 0x360000;
                a2 = a2 + a3;
                a2 = a2 << 6;
                a2 = a2 + a3;
                a2 = a2 << 2;
                a2 = a2 + a3;
                a2 = a2 << 2;
                a3 = a2 + a3;
                a2 = a3 << 2;
                a3 = a3 + a2;
                a2 = a3 << 2;
                a2 = a3 + a2;
                a1 = a2 + a1;
                a1 = a1 << 32;
                a1 = static_cast<uint64_t>(s64(a1) >> 32);
                bozo::divu(ctx->hi, ctx->lo, u32(a1), u32(a0));
                sw(0x35da00, u32(a1));   // the random seed
                a0 = ctx->hi;
                bozo::multu(ctx->hi, ctx->lo, u32(v1), u32(a0));
                v1 = ctx->hi;
                v1 = sx32(u32(v1) >> 22);
                v1 = sx32(u32(v1) + 0x3e0);
                sw(u32(sp) + 0x228, u32(v1));
                goto L_3b9a38;
            L_3b8858:;
                at = 0x370000;
                a0 = lw(0x36d880);   // the battle system
                a1 = 0x5b4;
                a2 = 0;
                a3 = 0;
                if(call.direct(0x505c80,0x3b8870))return;
            L_3b8870:;
                at = 0x360000;
                v1 = 0x3c6e0000;
                a3 = lwu(0x35da00);   // the random seed
                a1 = 0x3c6ef35f;
                a0 = 0x37a0000;
                v1 = 0x37300000;
                a0 = 0x37a9fc7;
                v1 = 0x37303219;
                sw(u32(sp) + 0x220, u32(v0));
                s4 = 1;
                a2 = a3 << 6;
                at = 0x360000;
                a2 = a2 + a3;
                a2 = a2 << 6;
                a2 = a2 + a3;
                a2 = a2 << 2;
                a2 = a2 + a3;
                a2 = a2 << 2;
                a3 = a2 + a3;
                a2 = a3 << 2;
                a3 = a3 + a2;
                a2 = a3 << 2;
                a2 = a3 + a2;
                a1 = a2 + a1;
                a1 = a1 << 32;
                a1 = static_cast<uint64_t>(s64(a1) >> 32);
                bozo::divu(ctx->hi, ctx->lo, u32(a1), u32(a0));
                sw(0x35da00, u32(a1));   // the random seed
                a0 = ctx->hi;
                bozo::multu(ctx->hi, ctx->lo, u32(v1), u32(a0));
                v1 = ctx->hi;
                v1 = sx32(u32(v1) >> 22);
                v1 = sx32(u32(v1) + 0x3e5);
                sw(u32(sp) + 0x228, u32(v1));
            }else{
                v1 = 0xd8;
                {const bool c=a2 != v1; v1 = 1; if(c){goto L_3b8a98;}}
                if(a1 == v1){
                    v0 = 0x900000;
                    a0 = 0x907e7b;
                    if(call.guest(0x10c210,0x3b8928))return;   // random below
                L_3b8928:;
                    at = 0x470000;
                    at = 0x47db2e;
                    at = v0 < at ? 1 : 0;
                    {const bool c=at == 0; at = 0x370000; if(c){goto L_3b89e8;}}
                    a1 = 0x5aa;
                    a0 = lw(0x36d880);   // the battle system
                    a2 = 0;
                    a3 = 0;
                    if(call.direct(0x505c80,0x3b8950))return;
                L_3b8950:;
                    at = 0x360000;
                    v1 = 0x3c6e0000;
                    a3 = lwu(0x35da00);   // the random seed
                    a1 = 0x3c6ef35f;
                    a0 = 0x8290000;
                    v1 = 0xfffffffffadb0000ull;
                    a0 = 0x829f7c6;
                    v1 = 0xfffffffffadbfefdull;
                    sw(u32(sp) + 0x220, u32(v0));
                    s4 = 1;
                    a2 = a3 << 6;
                    at = 0x360000;
                    a2 = a2 + a3;
                    a2 = a2 << 6;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a3 = a2 + a3;
                    a2 = a3 << 2;
                    a3 = a3 + a2;
                    a2 = a3 << 2;
                    a2 = a3 + a2;
                    a1 = a2 + a1;
                    a1 = a1 << 32;
                    a1 = static_cast<uint64_t>(s64(a1) >> 32);
                    bozo::divu(ctx->hi, ctx->lo, u32(a1), u32(a0));
                    sw(0x35da00, u32(a1));   // the random seed
                    a0 = ctx->hi;
                    bozo::multu(ctx->hi, ctx->lo, u32(v1), u32(a0));
                    v1 = ctx->hi;
                    v1 = sx32(u32(v1) >> 26);
                    v1 = sx32(u32(v1) + 0x3e3);
                    sw(u32(sp) + 0x228, u32(v1));
                    goto L_3b9a38;
                L_3b89e8:;
                    at = 0x370000;
                    a0 = lw(0x36d880);   // the battle system
                    a1 = 0x5b4;
                    a2 = 0;
                    a3 = 0;
                    if(call.direct(0x505c80,0x3b8a00))return;
                L_3b8a00:;
                    at = 0x360000;
                    v1 = 0x3c6e0000;
                    a3 = lwu(0x35da00);   // the random seed
                    a1 = 0x3c6ef35f;
                    a0 = 0x8290000;
                    v1 = 0xfffffffffadb0000ull;
                    a0 = 0x829f7c6;
                    v1 = 0xfffffffffadbfefdull;
                    sw(u32(sp) + 0x220, u32(v0));
                    s4 = 1;
                    a2 = a3 << 6;
                    at = 0x360000;
                    a2 = a2 + a3;
                    a2 = a2 << 6;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a3 = a2 + a3;
                    a2 = a3 << 2;
                    a3 = a3 + a2;
                    a2 = a3 << 2;
                    a2 = a3 + a2;
                    a1 = a2 + a1;
                    a1 = a1 << 32;
                    a1 = static_cast<uint64_t>(s64(a1) >> 32);
                    bozo::divu(ctx->hi, ctx->lo, u32(a1), u32(a0));
                    sw(0x35da00, u32(a1));   // the random seed
                    a0 = ctx->hi;
                    bozo::multu(ctx->hi, ctx->lo, u32(v1), u32(a0));
                    v1 = ctx->hi;
                    v1 = sx32(u32(v1) >> 26);
                    v1 = sx32(u32(v1) + 0x3e8);
                    sw(u32(sp) + 0x228, u32(v1));
                    goto L_3b9a38;
                }
            L_3b8a98:;
                v1 = 0x92;
                if(a2 == v1){
                    a1 = 0x5be;
                    a2 = 0;
                    a3 = 0;
                    if(call.direct(0x505c80,0x3b8ab4))return;
                L_3b8ab4:;
                    at = 0x360000;
                    v1 = 0x3c6e0000;
                    a3 = lwu(0x35da00);   // the random seed
                    a1 = 0x3c6ef35f;
                    a0 = 0x97d0000;
                    v1 = 0xffffffffd7d10000ull;
                    a0 = 0x97d4aac;
                    v1 = 0xffffffffd7d1bccdull;
                    sw(u32(sp) + 0x220, u32(v0));
                    s4 = 1;
                    a2 = a3 << 6;
                    at = 0x360000;
                    a2 = a2 + a3;
                    a2 = a2 << 6;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a3 = a2 + a3;
                    a2 = a3 << 2;
                    a3 = a3 + a2;
                    a2 = a3 << 2;
                    a2 = a3 + a2;
                    a1 = a2 + a1;
                    a1 = a1 << 32;
                    a1 = static_cast<uint64_t>(s64(a1) >> 32);
                    bozo::divu(ctx->hi, ctx->lo, u32(a1), u32(a0));
                    sw(0x35da00, u32(a1));   // the random seed
                    a0 = ctx->hi;
                    bozo::multu(ctx->hi, ctx->lo, u32(v1), u32(a0));
                    v1 = ctx->hi;
                    v1 = sx32(u32(v1) >> 25);
                    v1 = sx32(u32(v1) + 0x3ea);
                    sw(u32(sp) + 0x228, u32(v1));
                    goto L_3b9a38;
                }
                v1 = 0xc9;
                if(a2 == v1){
                    a1 = 0x5be;
                    a2 = 0;
                    a3 = 0;
                    if(call.direct(0x505c80,0x3b8b6c))return;
                L_3b8b6c:;
                    v1 = 0x3ee;
                    sw(u32(sp) + 0x220, u32(v0));
                    sw(u32(sp) + 0x228, u32(v1));
                    s4 = 1;
                    goto L_3b9a38;
                }
                v1 = 0xa0;
                if(a2 == v1){
                    a1 = 0x5c8;
                    a2 = 0;
                    a3 = 0;
                    if(call.direct(0x505c80,0x3b8b9c))return;
                L_3b8b9c:;
                    at = 0x360000;
                    v1 = 0x3c6e0000;
                    a3 = lwu(0x35da00);   // the random seed
                    a1 = 0x3c6ef35f;
                    a0 = 0xe440000;
                    v1 = 0xffffffffd7490000ull;
                    a0 = 0xe44f716;
                    v1 = 0xffffffffd749329bull;
                    sw(u32(sp) + 0x220, u32(v0));
                    s4 = 1;
                    a2 = a3 << 6;
                    at = 0x360000;
                    a2 = a2 + a3;
                    a2 = a2 << 6;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a3 = a2 + a3;
                    a2 = a3 << 2;
                    a3 = a3 + a2;
                    a2 = a3 << 2;
                    a2 = a3 + a2;
                    a1 = a2 + a1;
                    a1 = a1 << 32;
                    a1 = static_cast<uint64_t>(s64(a1) >> 32);
                    bozo::divu(ctx->hi, ctx->lo, u32(a1), u32(a0));
                    sw(0x35da00, u32(a1));   // the random seed
                    a0 = ctx->hi;
                    bozo::multu(ctx->hi, ctx->lo, u32(v1), u32(a0));
                    v1 = ctx->hi;
                    v1 = sx32(u32(v1) >> 26);
                    v1 = sx32(u32(v1) + 0x3ef);
                    sw(u32(sp) + 0x228, u32(v1));
                    goto L_3b9a38;
                }
                v1 = 0xca;
                if(a2 == v1){
                    a1 = 9;
                    a2 = 1;
                    a3 = 0;
                    if(call.direct(0x505c80,0x3b8c54))return;
                L_3b8c54:;
                    at = 0x370000;
                    if(v0 != 0){
                        a1 = 9;
                        a0 = lw(0x36d880);   // the battle system
                        a2 = 1;
                        a3 = 0;
                        if(call.direct(0x505c80,0x3b8c70))return;
                    L_3b8c70:;
                        v1 = 0xa0;
                        sw(u32(sp) + 0x220, u32(v0));
                        sw(u32(sp) + 0x228, u32(v1));
                        s4 = 1;
                        goto L_3b9a38;
                    }
                    at = 0x370000;
                    a0 = lw(0x36d880);   // the battle system
                    a1 = 0x5c8;
                    a2 = 0;
                    a3 = 0;
                    if(call.direct(0x505c80,0x3b8ca0))return;
                L_3b8ca0:;
                    at = 0x360000;
                    v1 = 0x3c6e0000;
                    a3 = lwu(0x35da00);   // the random seed
                    a1 = 0x3c6ef35f;
                    a0 = 0x17c80000;
                    v1 = 0xffffffffd7490000ull;
                    a0 = 0x17c84864;
                    v1 = 0xffffffffd7492147ull;
                    sw(u32(sp) + 0x220, u32(v0));
                    s4 = 1;
                    a2 = a3 << 6;
                    at = 0x360000;
                    a2 = a2 + a3;
                    a2 = a2 << 6;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a3 = a2 + a3;
                    a2 = a3 << 2;
                    a3 = a3 + a2;
                    a2 = a3 << 2;
                    a2 = a3 + a2;
                    a1 = a2 + a1;
                    a1 = a1 << 32;
                    a1 = static_cast<uint64_t>(s64(a1) >> 32);
                    bozo::divu(ctx->hi, ctx->lo, u32(a1), u32(a0));
                    sw(0x35da00, u32(a1));   // the random seed
                    a0 = ctx->hi;
                    bozo::multu(ctx->hi, ctx->lo, u32(v1), u32(a0));
                    v1 = ctx->hi;
                    v1 = sx32(u32(v1) >> 26);
                    v1 = sx32(u32(v1) + 0x3f6);
                    sw(u32(sp) + 0x228, u32(v1));
                    goto L_3b9a38;
                }
                v1 = 0x73;
                if(a2 == v1){
                    a1 = 0x5d2;
                    a2 = 0;
                    a3 = 0;
                    if(call.direct(0x505c80,0x3b8d54))return;
                L_3b8d54:;
                    at = 0x360000;
                    v1 = 0x3c6e0000;
                    a3 = lwu(0x35da00);   // the random seed
                    a1 = 0x3c6ef35f;
                    a0 = 0x65e0000;
                    v1 = 0xfffffffff1390000ull;
                    a0 = 0x65e1733;
                    v1 = 0xfffffffff13930a9ull;
                    sw(u32(sp) + 0x220, u32(v0));
                    s4 = 1;
                    a2 = a3 << 6;
                    at = 0x360000;
                    a2 = a2 + a3;
                    a2 = a2 << 6;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a3 = a2 + a3;
                    a2 = a3 << 2;
                    a3 = a3 + a2;
                    a2 = a3 << 2;
                    a2 = a3 + a2;
                    a1 = a2 + a1;
                    a1 = a1 << 32;
                    a1 = static_cast<uint64_t>(s64(a1) >> 32);
                    bozo::divu(ctx->hi, ctx->lo, u32(a1), u32(a0));
                    sw(0x35da00, u32(a1));   // the random seed
                    a0 = ctx->hi;
                    bozo::multu(ctx->hi, ctx->lo, u32(v1), u32(a0));
                    v1 = ctx->hi;
                    v1 = sx32(u32(v1) >> 25);
                    v1 = sx32(u32(v1) + 0x3fb);
                    sw(u32(sp) + 0x228, u32(v1));
                    goto L_3b9a38;
                }
                v1 = 0xc3;
                {const bool c=a2 != v1; v1 = 1; if(c){goto L_3b8eb0;}}
                if(a1 == v1){
                    a1 = 0x5d2;
                    a2 = 0;
                    a3 = 0;
                    if(call.direct(0x505c80,0x3b8e14))return;
                L_3b8e14:;
                    at = 0x360000;
                    v1 = 0x3c6e0000;
                    a3 = lwu(0x35da00);   // the random seed
                    a1 = 0x3c6ef35f;
                    a0 = 0x7d80000;
                    v1 = 0xffffffff828a0000ull;
                    a0 = 0x7d81b64;
                    v1 = 0xffffffff828af7e3ull;
                    sw(u32(sp) + 0x220, u32(v0));
                    s4 = 1;
                    a2 = a3 << 6;
                    at = 0x360000;
                    a2 = a2 + a3;
                    a2 = a2 << 6;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a3 = a2 + a3;
                    a2 = a3 << 2;
                    a3 = a3 + a2;
                    a2 = a3 << 2;
                    a2 = a3 + a2;
                    a1 = a2 + a1;
                    a1 = a1 << 32;
                    a1 = static_cast<uint64_t>(s64(a1) >> 32);
                    bozo::divu(ctx->hi, ctx->lo, u32(a1), u32(a0));
                    sw(0x35da00, u32(a1));   // the random seed
                    a0 = ctx->hi;
                    bozo::multu(ctx->hi, ctx->lo, u32(v1), u32(a0));
                    v1 = ctx->hi;
                    v1 = sx32(u32(v1) >> 25);
                    v1 = sx32(u32(v1) + 0x400);
                    sw(u32(sp) + 0x228, u32(v1));
                    goto L_3b9a38;
                }
            L_3b8eb0:;
                v1 = 0x1d;
                if(a2 == v1){
                    a1 = 0x5d2;
                    a2 = 0;
                    a3 = 0;
                    if(call.direct(0x505c80,0x3b8ecc))return;
                L_3b8ecc:;
                    at = 0x370000;
                    sw(u32(sp) + 0x220, u32(v0));
                    a0 = lw(0x36d880);   // the battle system
                    a1 = 0x5dc;
                    a2 = 0;
                    a3 = 0;
                    if(call.direct(0x505c80,0x3b8ee8))return;
                L_3b8ee8:;
                    sw(u32(s6), u32(v0));
                    v1 = 0x3fe;
                    sw(u32(sp) + 0x228, u32(v1));
                    s4 = 2;
                    v1 = 0x405;
                    sw(u32(s0), u32(v1));
                    goto L_3b9a38;
                }
                v1 = 0x84;
                if(a2 == v1){
                    a1 = 0x5dc;
                    a2 = 0;
                    a3 = 0;
                    if(call.direct(0x505c80,0x3b8f24))return;
                L_3b8f24:;
                    at = 0x360000;
                    v1 = 0x3c6e0000;
                    a3 = lwu(0x35da00);   // the random seed
                    a1 = 0x3c6ef35f;
                    a0 = 0x101f0000;
                    v1 = 0x5f460000;
                    a0 = 0x101f20a4;
                    v1 = 0x5f46a4c3;
                    sw(u32(sp) + 0x220, u32(v0));
                    s4 = 1;
                    a2 = a3 << 6;
                    at = 0x360000;
                    a2 = a2 + a3;
                    a2 = a2 << 6;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a3 = a2 + a3;
                    a2 = a3 << 2;
                    a3 = a3 + a2;
                    a2 = a3 << 2;
                    a2 = a3 + a2;
                    a1 = a2 + a1;
                    a1 = a1 << 32;
                    a1 = static_cast<uint64_t>(s64(a1) >> 32);
                    bozo::divu(ctx->hi, ctx->lo, u32(a1), u32(a0));
                    sw(0x35da00, u32(a1));   // the random seed
                    a0 = ctx->hi;
                    bozo::multu(ctx->hi, ctx->lo, u32(v1), u32(a0));
                    v1 = ctx->hi;
                    v1 = sx32(u32(v1) >> 25);
                    v1 = sx32(u32(v1) + 0x402);
                    sw(u32(sp) + 0x228, u32(v1));
                    goto L_3b9a38;
                }
                v1 = 0x31;
                {const bool c=a2 != v1; v1 = 1; if(c){goto L_3b9080;}}
                if(a1 == v1){
                    a1 = 0x5dc;
                    a2 = 0;
                    a3 = 0;
                    if(call.direct(0x505c80,0x3b8fe4))return;
                L_3b8fe4:;
                    at = 0x360000;
                    v1 = 0x3c6e0000;
                    a3 = lwu(0x35da00);   // the random seed
                    a1 = 0x3c6ef35f;
                    a0 = 0x6bc0000;
                    v1 = 0xffffffff98050000ull;
                    a0 = 0x6bc6488;
                    v1 = 0xffffffff980563f5ull;
                    sw(u32(sp) + 0x220, u32(v0));
                    s4 = 1;
                    a2 = a3 << 6;
                    at = 0x360000;
                    a2 = a2 + a3;
                    a2 = a2 << 6;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a3 = a2 + a3;
                    a2 = a3 << 2;
                    a3 = a3 + a2;
                    a2 = a3 << 2;
                    a2 = a3 + a2;
                    a1 = a2 + a1;
                    a1 = a1 << 32;
                    a1 = static_cast<uint64_t>(s64(a1) >> 32);
                    bozo::divu(ctx->hi, ctx->lo, u32(a1), u32(a0));
                    sw(0x35da00, u32(a1));   // the random seed
                    a0 = ctx->hi;
                    bozo::multu(ctx->hi, ctx->lo, u32(v1), u32(a0));
                    v1 = ctx->hi;
                    v1 = sx32(u32(v1) >> 25);
                    v1 = sx32(u32(v1) + 0x406);
                    sw(u32(sp) + 0x228, u32(v1));
                    goto L_3b9a38;
                }
            L_3b9080:;
                v1 = 0xc2;
                a1 = 0x5e6;
                if(a2 == v1){
                    a2 = 0;
                    a3 = 0;
                    if(call.direct(0x505c80,0x3b9098))return;
                L_3b9098:;
                    at = 0x360000;
                    v1 = 0x3c6e0000;
                    a3 = lwu(0x35da00);   // the random seed
                    a1 = 0x3c6ef35f;
                    a0 = 0x1430000;
                    v1 = 0xffffffffca9e0000ull;
                    a0 = 0x143720a;
                    v1 = 0xffffffffca9e4eefull;
                    sw(u32(sp) + 0x220, u32(v0));
                    s4 = 1;
                    a2 = a3 << 6;
                    at = 0x360000;
                    a2 = a2 + a3;
                    a2 = a2 << 6;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a3 = a2 + a3;
                    a2 = a3 << 2;
                    a3 = a3 + a2;
                    a2 = a3 << 2;
                    a2 = a3 + a2;
                    a1 = a2 + a1;
                    a1 = a1 << 32;
                    a1 = static_cast<uint64_t>(s64(a1) >> 32);
                    bozo::divu(ctx->hi, ctx->lo, u32(a1), u32(a0));
                    sw(0x35da00, u32(a1));   // the random seed
                    a0 = ctx->hi;
                    bozo::multu(ctx->hi, ctx->lo, u32(v1), u32(a0));
                    v1 = ctx->hi;
                    v1 = sx32(u32(v1) >> 23);
                    v1 = sx32(u32(v1) + 0x409);
                    sw(u32(sp) + 0x228, u32(v1));
                    goto L_3b9a38;
                }
                v1 = 0xdc;
                a1 = 0x5f0;
                if(a2 == v1){
                    a2 = 0;
                    a3 = 0;
                    if(call.direct(0x505c80,0x3b9148))return;
                L_3b9148:;
                    at = 0x360000;
                    v1 = 0x3c6e0000;
                    a3 = lwu(0x35da00);   // the random seed
                    a1 = 0x3c6ef35f;
                    a0 = 0xa1d0000;
                    v1 = 0x2fb80000;
                    a0 = 0xa1d5175;
                    v1 = 0x2fb8be39;
                    sw(u32(sp) + 0x220, u32(v0));
                    s4 = 1;
                    a2 = a3 << 6;
                    at = 0x360000;
                    a2 = a2 + a3;
                    a2 = a2 << 6;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a3 = a2 + a3;
                    a2 = a3 << 2;
                    a3 = a3 + a2;
                    a2 = a3 << 2;
                    a2 = a3 + a2;
                    a1 = a2 + a1;
                    a1 = a1 << 32;
                    a1 = static_cast<uint64_t>(s64(a1) >> 32);
                    bozo::divu(ctx->hi, ctx->lo, u32(a1), u32(a0));
                    sw(0x35da00, u32(a1));   // the random seed
                    a1 = ctx->hi;
                    bozo::multu(ctx->hi, ctx->lo, u32(v1), u32(a1));
                    a0 = ctx->hi;
                    v1 = sx32(u32(a1) - u32(a0));
                    v1 = sx32(u32(v1) >> 1);
                    v1 = sx32(u32(v1) + u32(a0));
                    v1 = sx32(u32(v1) >> 25);
                    v1 = sx32(u32(v1) + 0x40b);
                    sw(u32(sp) + 0x228, u32(v1));
                    goto L_3b9a38;
                }
                v1 = 0xbe;
                a1 = 0x5fa;
                if(a2 == v1){
                    a2 = 1;
                    a3 = 0;
                    if(call.direct(0x505c80,0x3b9208))return;
                L_3b9208:;
                    at = 0x360000;
                    v1 = 0x3c6e0000;
                    a3 = lwu(0x35da00);   // the random seed
                    a1 = 0x3c6ef35f;
                    a0 = 0xdcc0000;
                    v1 = 0x6f510000;
                    a0 = 0xdcc691d;
                    v1 = 0x6f510ddb;
                    sw(u32(sp) + 0x220, u32(v0));
                    s4 = 1;
                    a2 = a3 << 6;
                    at = 0x360000;
                    a2 = a2 + a3;
                    a2 = a2 << 6;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a3 = a2 + a3;
                    a2 = a3 << 2;
                    a3 = a3 + a2;
                    a2 = a3 << 2;
                    a2 = a3 + a2;
                    a1 = a2 + a1;
                    a1 = a1 << 32;
                    a1 = static_cast<uint64_t>(s64(a1) >> 32);
                    bozo::divu(ctx->hi, ctx->lo, u32(a1), u32(a0));
                    sw(0x35da00, u32(a1));   // the random seed
                    a0 = ctx->hi;
                    bozo::multu(ctx->hi, ctx->lo, u32(v1), u32(a0));
                    v1 = ctx->hi;
                    v1 = sx32(u32(v1) >> 25);
                    v1 = sx32(u32(v1) + 0x40e);
                    sw(u32(sp) + 0x228, u32(v1));
                    goto L_3b9a38;
                }
                v1 = 0xdd;
                a1 = 0x5fb;
                if(a2 == v1){
                    a2 = 1;
                    a3 = 0;
                    if(call.direct(0x505c80,0x3b92b8))return;
                L_3b92b8:;
                    v1 = 0x410;
                    sw(u32(sp) + 0x220, u32(v0));
                    sw(u32(sp) + 0x228, u32(v1));
                    s4 = 1;
                    goto L_3b9a38;
                }
                v1 = 0x75;
                a1 = 0x618;
                if(a2 == v1){
                    a2 = 0;
                    a3 = 0;
                    if(call.direct(0x505c80,0x3b92e8))return;
                L_3b92e8:;
                    at = 0x360000;
                    v1 = 0x3c6e0000;
                    a3 = lwu(0x35da00);   // the random seed
                    a1 = 0x3c6ef35f;
                    a0 = 0x3070000;
                    v1 = 0x15210000;
                    a0 = 0x3074b04;
                    v1 = 0x1521f5ab;
                    sw(u32(sp) + 0x220, u32(v0));
                    s4 = 1;
                    a2 = a3 << 6;
                    at = 0x360000;
                    a2 = a2 + a3;
                    a2 = a2 << 6;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a3 = a2 + a3;
                    a2 = a3 << 2;
                    a3 = a3 + a2;
                    a2 = a3 << 2;
                    a2 = a3 + a2;
                    a1 = a2 + a1;
                    a1 = a1 << 32;
                    a1 = static_cast<uint64_t>(s64(a1) >> 32);
                    bozo::divu(ctx->hi, ctx->lo, u32(a1), u32(a0));
                    sw(0x35da00, u32(a1));   // the random seed
                    a0 = ctx->hi;
                    bozo::multu(ctx->hi, ctx->lo, u32(v1), u32(a0));
                    v1 = ctx->hi;
                    v1 = sx32(u32(v1) >> 21);
                    v1 = sx32(u32(v1) + 0x414);
                    sw(u32(sp) + 0x228, u32(v1));
                    goto L_3b9a38;
                }
                v1 = 0xb7;
                a1 = 0x622;
                if(a2 == v1){
                    a2 = 0;
                    a3 = 0;
                    if(call.direct(0x505c80,0x3b9398))return;
                L_3b9398:;
                    at = 0x360000;
                    v1 = 0x3c6e0000;
                    a3 = lwu(0x35da00);   // the random seed
                    a1 = 0x3c6ef35f;
                    a0 = 0x8500000;
                    v1 = 0xffffffffb8c30000ull;
                    a0 = 0x850387b;
                    v1 = 0xffffffffb8c346cdull;
                    sw(u32(sp) + 0x220, u32(v0));
                    s4 = 1;
                    a2 = a3 << 6;
                    at = 0x360000;
                    a2 = a2 + a3;
                    a2 = a2 << 6;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a3 = a2 + a3;
                    a2 = a3 << 2;
                    a3 = a3 + a2;
                    a2 = a3 << 2;
                    a2 = a3 + a2;
                    a1 = a2 + a1;
                    a1 = a1 << 32;
                    a1 = static_cast<uint64_t>(s64(a1) >> 32);
                    bozo::divu(ctx->hi, ctx->lo, u32(a1), u32(a0));
                    sw(0x35da00, u32(a1));   // the random seed
                    a0 = ctx->hi;
                    bozo::multu(ctx->hi, ctx->lo, u32(v1), u32(a0));
                    v1 = ctx->hi;
                    v1 = sx32(u32(v1) >> 25);
                    v1 = sx32(u32(v1) + 0x420);
                    sw(u32(sp) + 0x228, u32(v1));
                    goto L_3b9a38;
                }
                v1 = 0xba;
                a1 = 0x62c;
                if(a2 == v1){
                    a2 = 0;
                    a3 = 0;
                    if(call.direct(0x505c80,0x3b9448))return;
                L_3b9448:;
                    at = 0x370000;
                    sw(u32(sp) + 0x220, u32(v0));
                    a0 = lw(0x36d880);   // the battle system
                    a1 = 0x62c;
                    a2 = 0;
                    a3 = 0;
                    if(call.direct(0x505c80,0x3b9464))return;
                L_3b9464:;
                    sw(u32(s6), u32(v0));
                    at = 0x360000;
                    a3 = lwu(0x35da00);   // the random seed
                    v1 = 0x3c6e0000;
                    a1 = 0x3c6ef35f;
                    a0 = 0x106f0000;
                    v1 = 0x75db0000;
                    a0 = 0x106f2084;
                    v1 = 0x75db6629;
                    a2 = a3 << 6;
                    at = 0x360000;
                    a2 = a2 + a3;
                    a2 = a2 << 6;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a3 = a2 + a3;
                    a2 = a3 << 2;
                    a3 = a3 + a2;
                    a2 = a3 << 2;
                    a2 = a3 + a2;
                    a1 = a2 + a1;
                    a1 = a1 << 32;
                    a1 = static_cast<uint64_t>(s64(a1) >> 32);
                    bozo::divu(ctx->hi, ctx->lo, u32(a1), u32(a0));
                    sw(0x35da00, u32(a1));   // the random seed
                    a1 = ctx->hi;
                    bozo::multu(ctx->hi, ctx->lo, u32(v1), u32(a1));
                    a0 = ctx->hi;
                    v1 = sx32(u32(a1) - u32(a0));
                    v1 = sx32(u32(v1) >> 1);
                    v1 = sx32(u32(v1) + u32(a0));
                    a1 = sx32(u32(v1) >> 25);
                    v1 = 0x42f;
                    if(a1 == 0){
                        s4 = 1;
                        sw(u32(sp) + 0x228, u32(v1));
                        goto L_3b9a38;
                    }
                    s4 = 1;
                    a0 = 0x430;
                    if(a1 == s4){
                        v1 = 0x431;
                        sw(u32(sp) + 0x228, u32(a0));
                        s4 = 2;
                        sw(u32(s0), u32(v1));
                        goto L_3b9a38;
                    }
                    a0 = 2;
                    v1 = 0x432;
                    if(a1 == a0){
                        sw(u32(sp) + 0x228, u32(v1));
                        goto L_3b9a38;
                    }
                    v1 = 3;
                    {const bool c=a1 != v1; v1 = 0x433;
                        if(!c){
                            sw(u32(sp) + 0x228, u32(v1));
                            goto L_3b9a38;
                        }
                    }
                    v1 = 4;
                    {const bool c=a1 != v1; v1 = 0x438;
                        if(!c){
                            sw(u32(sp) + 0x228, u32(v1));
                            goto L_3b9a38;
                        }
                    }
                    s4 = 2;
                    a0 = 0x439;
                    v1 = 0x43a;
                    sw(u32(sp) + 0x228, u32(a0));
                    sw(u32(s0), u32(v1));
                    goto L_3b9a38;
                }
                v1 = 0xbb;
                a1 = 0x636;
                if(a2 == v1){
                    a2 = 0;
                    a3 = 0;
                    if(call.direct(0x505c80,0x3b95a8))return;
                L_3b95a8:;
                    at = 0x360000;
                    v1 = 0x3c6e0000;
                    a3 = lwu(0x35da00);   // the random seed
                    a1 = 0x3c6ef35f;
                    a0 = 0x19360000;
                    v1 = 0xffffffffcb120000ull;
                    a0 = 0x19368152;
                    v1 = 0xffffffffcb121075ull;
                    sw(u32(sp) + 0x220, u32(v0));
                    s4 = 1;
                    a2 = a3 << 6;
                    at = 0x360000;
                    a2 = a2 + a3;
                    a2 = a2 << 6;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a3 = a2 + a3;
                    a2 = a3 << 2;
                    a3 = a3 + a2;
                    a2 = a3 << 2;
                    a2 = a3 + a2;
                    a1 = a2 + a1;
                    a1 = a1 << 32;
                    a1 = static_cast<uint64_t>(s64(a1) >> 32);
                    bozo::divu(ctx->hi, ctx->lo, u32(a1), u32(a0));
                    sw(0x35da00, u32(a1));   // the random seed
                    a0 = ctx->hi;
                    bozo::multu(ctx->hi, ctx->lo, u32(v1), u32(a0));
                    v1 = ctx->hi;
                    v1 = sx32(u32(v1) >> 26);
                    v1 = sx32(u32(v1) + 0x43d);
                    sw(u32(sp) + 0x228, u32(v1));
                    goto L_3b9a38;
                }
                v1 = 0xcf;
                a1 = 9;
                if(a2 == v1){
                    a2 = 1;
                    a3 = 0;
                    if(call.direct(0x505c80,0x3b9658))return;
                L_3b9658:;
                    at = 0x370000;
                    if(v0 != 0){
                        a1 = 9;
                        a0 = lw(0x36d880);   // the battle system
                        a2 = 1;
                        a3 = 0;
                        if(call.direct(0x505c80,0x3b9674))return;
                    L_3b9674:;
                        v1 = 0xa1;
                        sw(u32(sp) + 0x220, u32(v0));
                        sw(u32(sp) + 0x228, u32(v1));
                        s4 = 1;
                        goto L_3b9a38;
                    }
                    at = 0x370000;
                    a0 = lw(0x36d880);   // the battle system
                    a1 = 0x62c;
                    a2 = 0;
                    a3 = 0;
                    if(call.direct(0x505c80,0x3b96a0))return;
                L_3b96a0:;
                    at = 0x360000;
                    v1 = 0x3c6e0000;
                    a3 = lwu(0x35da00);   // the random seed
                    a1 = 0x3c6ef35f;
                    a0 = 0xc2d0000;
                    v1 = 0xfffffffffc3c0000ull;
                    a0 = 0xc2ddaa0;
                    v1 = 0xfffffffffc3c2af7ull;
                    sw(u32(sp) + 0x220, u32(v0));
                    a2 = a3 << 6;
                    at = 0x360000;
                    a2 = a2 + a3;
                    a2 = a2 << 6;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a3 = a2 + a3;
                    a2 = a3 << 2;
                    a3 = a3 + a2;
                    a2 = a3 << 2;
                    a2 = a3 + a2;
                    a1 = a2 + a1;
                    a1 = a1 << 32;
                    a1 = static_cast<uint64_t>(s64(a1) >> 32);
                    bozo::divu(ctx->hi, ctx->lo, u32(a1), u32(a0));
                    a0 = ctx->hi;
                    bozo::multu(ctx->hi, ctx->lo, u32(v1), u32(a0));
                    v1 = ctx->hi;
                    a0 = sx32(u32(v1) >> 26);
                    sw(0x35da00, u32(a1));
                    if(a0 == 0){
                        v1 = 0x420;
                        s4 = 1;
                        sw(u32(sp) + 0x228, u32(v1));
                        goto L_3b9a38;
                    }
                    v1 = 2;
                    {const bool c=a0 != v1; v1 = 0x421;
                        if(!c){
                            s4 = 1;
                            sw(u32(sp) + 0x228, u32(v1));
                            goto L_3b9a38;
                        }
                    }
                    v1 = 0x423;
                    sw(u32(sp) + 0x228, u32(v1));
                    s4 = 1;
                    goto L_3b9a38;
                }
                v1 = 0x30;
                a1 = 0x500;
                if(a2 == v1){
                    a2 = 0;
                    a3 = 0;
                    if(call.direct(0x505c80,0x3b9780))return;
                L_3b9780:;
                    at = 0x360000;
                    v1 = 0x3c6e0000;
                    a3 = lwu(0x35da00);   // the random seed
                    a1 = 0x3c6ef35f;
                    a0 = 0x4b30000;
                    v1 = 0xffffffffd9c50000ull;
                    a0 = 0x4b3c1ce;
                    v1 = 0xffffffffd9c58235ull;
                    sw(u32(sp) + 0x220, u32(v0));
                    s4 = 1;
                    a2 = a3 << 6;
                    at = 0x360000;
                    a2 = a2 + a3;
                    a2 = a2 << 6;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a3 = a2 + a3;
                    a2 = a3 << 2;
                    a3 = a3 + a2;
                    a2 = a3 << 2;
                    a2 = a3 + a2;
                    a1 = a2 + a1;
                    a1 = a1 << 32;
                    a1 = static_cast<uint64_t>(s64(a1) >> 32);
                    bozo::divu(ctx->hi, ctx->lo, u32(a1), u32(a0));
                    sw(0x35da00, u32(a1));   // the random seed
                    a0 = ctx->hi;
                    bozo::multu(ctx->hi, ctx->lo, u32(v1), u32(a0));
                    v1 = ctx->hi;
                    v1 = sx32(u32(v1) >> 25);
                    v1 = sx32(u32(v1) + 0x3d2);
                    sw(u32(sp) + 0x228, u32(v1));
                    goto L_3b9a38;
                }
                v1 = 0x39;
                a1 = 0x514;
                if(a2 == v1){
                    a2 = 0;
                    a3 = 0;
                    if(call.direct(0x505c80,0x3b9830))return;
                L_3b9830:;
                    at = 0x360000;
                    v1 = 0x3c6e0000;
                    a3 = lwu(0x35da00);   // the random seed
                    a1 = 0x3c6ef35f;
                    a0 = 0x7c50000;
                    v1 = 0x7800000;
                    a0 = 0x7c5afbe;
                    v1 = 0x780b8c1;
                    sw(u32(sp) + 0x220, u32(v0));
                    s4 = 1;
                    a2 = a3 << 6;
                    at = 0x360000;
                    a2 = a2 + a3;
                    a2 = a2 << 6;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a3 = a2 + a3;
                    a2 = a3 << 2;
                    a3 = a3 + a2;
                    a2 = a3 << 2;
                    a2 = a3 + a2;
                    a1 = a2 + a1;
                    a1 = a1 << 32;
                    a1 = static_cast<uint64_t>(s64(a1) >> 32);
                    bozo::divu(ctx->hi, ctx->lo, u32(a1), u32(a0));
                    sw(0x35da00, u32(a1));   // the random seed
                    a1 = ctx->hi;
                    bozo::multu(ctx->hi, ctx->lo, u32(v1), u32(a1));
                    a0 = ctx->hi;
                    v1 = sx32(u32(a1) - u32(a0));
                    v1 = sx32(u32(v1) >> 1);
                    v1 = sx32(u32(v1) + u32(a0));
                    v1 = sx32(u32(v1) >> 25);
                    v1 = sx32(u32(v1) + 0x3d4);
                    sw(u32(sp) + 0x228, u32(v1));
                    goto L_3b9a38;
                }
                v1 = 0x6e;
                a1 = 0x564;
                if(a2 == v1){
                    a2 = 0;
                    a3 = 0;
                    if(call.direct(0x505c80,0x3b98f0))return;
                L_3b98f0:;
                    at = 0x360000;
                    v1 = 0x3c6e0000;
                    a3 = lwu(0x35da00);   // the random seed
                    a1 = 0x3c6ef35f;
                    a0 = 0xad30000;
                    v1 = 0x2f4b0000;
                    a0 = 0xad378e8;
                    v1 = 0x2f4b140b;
                    sw(u32(sp) + 0x220, u32(v0));
                    s4 = 1;
                    a2 = a3 << 6;
                    at = 0x360000;
                    a2 = a2 + a3;
                    a2 = a2 << 6;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a3 = a2 + a3;
                    a2 = a3 << 2;
                    a3 = a3 + a2;
                    a2 = a3 << 2;
                    a2 = a3 + a2;
                    a1 = a2 + a1;
                    a1 = a1 << 32;
                    a1 = static_cast<uint64_t>(s64(a1) >> 32);
                    bozo::divu(ctx->hi, ctx->lo, u32(a1), u32(a0));
                    sw(0x35da00, u32(a1));   // the random seed
                    a0 = ctx->hi;
                    bozo::multu(ctx->hi, ctx->lo, u32(v1), u32(a0));
                    v1 = ctx->hi;
                    v1 = sx32(u32(v1) >> 24);
                    v1 = sx32(u32(v1) + 0x3d6);
                    sw(u32(sp) + 0x228, u32(v1));
                    goto L_3b9a38;
                }
                v1 = 0x5f;
                a1 = 0x56e;
                if(a2 != v1) goto L_3b9a38;
                a2 = 0;
                a3 = 0;
                if(call.direct(0x505c80,0x3b99a0))return;
            L_3b99a0:;
                at = 0x360000;
                v1 = 0x3c6e0000;
                a3 = lwu(0x35da00);   // the random seed
                a1 = 0x3c6ef35f;
                a0 = 0xa180000;
                v1 = 0x195b0000;
                a0 = 0xa18819e;
                v1 = 0x195b756d;
                sw(u32(sp) + 0x220, u32(v0));
                s4 = 1;
                a2 = a3 << 6;
                at = 0x360000;
                a2 = a2 + a3;
                a2 = a2 << 6;
                a2 = a2 + a3;
                a2 = a2 << 2;
                a2 = a2 + a3;
                a2 = a2 << 2;
                a3 = a2 + a3;
                a2 = a3 << 2;
                a3 = a3 + a2;
                a2 = a3 << 2;
                a2 = a3 + a2;
                a1 = a2 + a1;
                a1 = a1 << 32;
                a1 = static_cast<uint64_t>(s64(a1) >> 32);
                bozo::divu(ctx->hi, ctx->lo, u32(a1), u32(a0));
                sw(0x35da00, u32(a1));   // the random seed
                a0 = ctx->hi;
                bozo::multu(ctx->hi, ctx->lo, u32(v1), u32(a0));
                v1 = ctx->hi;
                v1 = sx32(u32(v1) >> 23);
                v1 = sx32(u32(v1) + 0x3d8);
                sw(u32(sp) + 0x228, u32(v1));
            }
        L_3b9a38:;
            at = 0x370000;
            v1 = lw(0x36d880);   // the battle system
            v1 = lw(u32(v1) + 0x68);
            v1 = lbu(u32(v1) + 0x19c);
            v1 = v1 & 1;
            if(v1 == 0) goto L_3b9a78;
            v0 = 0x410000;
            a0 = 0x41ea93;
            if(call.guest(0x10c210,0x3b9a60))return;   // random below
        L_3b9a60:;
            at = 0x2a0000;
            at = 0x2ae44c;
            at = v0 < at ? 1 : 0;
            if(at == 0) goto L_3b9a78;
            sw(u32(sp) + 0x220, 0);
        }
    L_3b9a78:;
        s0 = lw(u32(sp) + 0x220);
        if(s0 != 0){
            v0 = 1;
            if(s4 == v0){
                if(s3 != 0){
                    s0 = 0;
                }
                a0 = 0x58;
                a1 = 0;
                if(call.guest(0x100ab0,0x3b9aa8))return;   // operator new
            L_3b9aa8:;
                s1 = v0;
                a0 = s1;
                if(s1 != 0){
                    if(call.direct(0x36eb10,0x3b9abc))return;
                L_3b9abc:;
                    s1 = v0;
                }
                t0 = lw(u32(sp) + 0x228);
                fu[12] = 0;
                a1 = s0;
                a0 = s1;
                a2 = 0;
                a3 = 0;
                if(call.direct(0x36e750,0x3b9adc))return;
            L_3b9adc:;
                if(v0 != 0){
                    v0 = 1;
                    sb(u32(s1) + 0x51, u32(v0));
                    if(s3 != 0){
                        sb(u32(s1) + 0x54, u32(v0));
                    }
                    at = 0x360000;
                    a0 = lw(0x35dde8);   // the scene table
                    a1 = s1;
                    t9 = lw(u32(a0) + 0x10);
                    t9 = lw(u32(t9) + 0x24);
                    a2 = -1;
                    if(call.guest(u32(t9),0x3b9b14))return;
                L_3b9b14:;
                    goto L_3b9d20;
                }
                t9 = lw(u32(s1));
                t9 = lw(u32(t9) + 0x10);
                a0 = s1;
                if(call.guest(u32(t9),0x3b9b30))return;
            L_3b9b30:;
            }else{
                a0 = 0x6c;
                a1 = 0;
                if(call.guest(0x100ab0,0x3b9b44))return;   // operator new
            L_3b9b44:;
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
                    v1 = 0x16e250;
                    sb(u32(v0) + 0xe, 0);
                    sb(u32(v0) + 0xf, 0);
                    sw(u32(v0) + 0x10, 0);
                    sw(u32(v0), u32(v1));
                    sw(u32(v0) + 0x14, 0);
                    sw(u32(v0) + 0x18, 0);
                    sw(u32(v0) + 0x20, 0);
                    sw(u32(v0) + 0x28, 0);
                    sw(u32(v0) + 0x48, 0);
                    sw(u32(v0) + 0x2c, 0);
                    sw(u32(v0) + 0x4c, 0);
                    sw(u32(v0) + 0x30, 0);
                    sw(u32(v0) + 0x50, 0);
                    sw(u32(v0) + 0x34, 0);
                    sw(u32(v0) + 0x54, 0);
                    sw(u32(v0) + 0x38, 0);
                    sw(u32(v0) + 0x58, 0);
                    sw(u32(v0) + 0x3c, 0);
                    sw(u32(v0) + 0x5c, 0);
                    sw(u32(v0) + 0x40, 0);
                    sw(u32(v0) + 0x60, 0);
                    sw(u32(v0) + 0x44, 0);
                    sw(u32(v0) + 0x64, 0);
                    sw(u32(v0) + 0x68, 0);
                }
                at = s64(s4) < 9ll ? 1u : 0u;
                if(s64(s4) > 0){
                    if(at == 0) goto L_3b9d00;
                    sw(u32(v0) + 0x24, 0);
                    at = 0ll < s64(s4) ? 1u : 0u;
                    a3 = 0;
                    sw(u32(v0) + 0x1c, u32(s4));
                    if(at == 0) goto L_3b9d00;
                    at = s64(s4) < 9ll ? 1u : 0u;
                    a2 = sx32(u32(s4) - 8);
                    if(at == 0){
                        a1 = sx32(u32(sp) + 0x220);
                        a0 = v0;
                        v1 = sx32(u32(sp) + 0x228);
                        for(;;){
                        L_3b9c20:;
                            t1 = lw(u32(a1));
                            a3 = sx32(u32(a3) + 8);
                            t0 = s64(a3) < s64(a2) ? 1u : 0u;
                            sw(u32(a0) + 0x48, u32(t1));
                            t1 = lw(u32(v1));
                            sw(u32(a0) + 0x28, u32(t1));
                            t1 = lw(u32(a1) + 4);
                            sw(u32(a0) + 0x4c, u32(t1));
                            t1 = lw(u32(v1) + 4);
                            sw(u32(a0) + 0x2c, u32(t1));
                            t1 = lw(u32(a1) + 8);
                            sw(u32(a0) + 0x50, u32(t1));
                            t1 = lw(u32(v1) + 8);
                            sw(u32(a0) + 0x30, u32(t1));
                            t1 = lw(u32(a1) + 0xc);
                            sw(u32(a0) + 0x54, u32(t1));
                            t1 = lw(u32(v1) + 0xc);
                            sw(u32(a0) + 0x34, u32(t1));
                            t1 = lw(u32(a1) + 0x10);
                            sw(u32(a0) + 0x58, u32(t1));
                            t1 = lw(u32(v1) + 0x10);
                            sw(u32(a0) + 0x38, u32(t1));
                            t1 = lw(u32(a1) + 0x14);
                            sw(u32(a0) + 0x5c, u32(t1));
                            t1 = lw(u32(v1) + 0x14);
                            sw(u32(a0) + 0x3c, u32(t1));
                            t1 = lw(u32(a1) + 0x18);
                            sw(u32(a0) + 0x60, u32(t1));
                            t1 = lw(u32(v1) + 0x18);
                            sw(u32(a0) + 0x40, u32(t1));
                            t1 = lw(u32(a1) + 0x1c);
                            sw(u32(a0) + 0x64, u32(t1));
                            a1 = sx32(u32(a1) + 0x20);
                            t1 = lw(u32(v1) + 0x1c);
                            sw(u32(a0) + 0x44, u32(t1));
                            v1 = sx32(u32(v1) + 0x20);
                            a0 = sx32(u32(a0) + 0x20);
                            if(t0 == 0)break;
                            if(call.checkpoint(32,0x3b9c20)){call.left=true;return;}
                        }
                    }
                    at = s64(a3) < s64(s4) ? 1u : 0u;
                    a0 = sx32(u32(a3) << 2);
                    if(at == 0) goto L_3b9d00;
                    v1 = sx32(u32(a0) + u32(sp));
                    a2 = sx32(u32(v0) + u32(a0));
                    t0 = sx32(u32(v1) + 0x220);
                    a1 = sx32(u32(v1) + 0x228);
                    for(;;){
                    L_3b9cd8:;
                        a0 = lw(u32(t0));
                        a3 = sx32(u32(a3) + 1);
                        v1 = s64(a3) < s64(s4) ? 1u : 0u;
                        sw(u32(a2) + 0x48, u32(a0));
                        t0 = sx32(u32(t0) + 4);
                        a0 = lw(u32(a1));
                        sw(u32(a2) + 0x28, u32(a0));
                        a1 = sx32(u32(a1) + 4);
                        a2 = sx32(u32(a2) + 4);
                        if(v1 == 0)break;
                        if(call.checkpoint(32,0x3b9cd8)){call.left=true;return;}
                    }
                }
            L_3b9d00:;
                at = 0x360000;
                a0 = lw(0x35dde8);   // the scene table
                a1 = v0;
                t9 = lw(u32(a0) + 0x10);
                t9 = lw(u32(t9) + 0x24);
                a2 = -1;
                if(call.guest(u32(t9),0x3b9d1c))return;
            L_3b9d1c:;
            }
        L_3b9d20:;
            goto L_3ba778;
        }
        at = 0x370000;
        a0 = lw(0x36d880);   // the battle system
        v1 = lw(u32(a0) + 0x68);
        v1 = lbu(u32(v1) + 0xf9);
        v1 = v1 << 56;
        v1 = v1 >> 63;
        if(v1 == 0){
            t0 = lw(u32(a0) + 0xf4);
            a2 = 0x510000;
            a3 = sx32(u32(sp) + 0x170);
            t2 = 0;
            t1 = 0;
            a2 = 0x50ecf0;
            a1 = a3;
            v1 = 0x2a;
            a0 = 14;
            t4 = 1;
            for(;;){
            L_3b9d70:;
                at = 0ll < s64(s5) ? 1u : 0u;
                s4 = 0;
                s3 = 0;
                if(at != 0){
                    t7 = s1;
                    for(;;){
                    L_3b9d88:;
                        t5 = lw(u32(t7));
                        s0 = 0;
                        t6 = a2;
                    L_3b9d98:;
                        t3 = lhu(u32(t6));
                        if(t5 == t3){
                            s4 = sx32(u32(s4) + 1);
                        }else{
                            s0 = sx32(u32(s0) + 1);
                            t3 = s64(s0) < 2ll ? 1u : 0u;
                            t6 = sx32(u32(t6) + 2);
                            if(t3 != 0){if(call.checkpoint(32,0x3b9d98)){call.left=true;return;} goto L_3b9d98;}
                        }
                        s3 = sx32(u32(s3) + 1);
                        t3 = s64(s3) < s64(s5) ? 1u : 0u;
                        t7 = sx32(u32(t7) + 4);
                        if(t3 == 0)break;
                        if(call.checkpoint(32,0x3b9d88)){call.left=true;return;}
                    }
                }
                if (!call.native(0x3b9dd0)) { t3 = s64(s4) < 2ll ? 1u : 0u; }
                if(t3 == 0){
                    at = 0ll < s64(s5) ? 1u : 0u;
                    if(t1 == a0){
                        t7 = 0;
                        t6 = 0;
                        if(at != 0){
                            t5 = s1;
                            for(;;){
                            L_3b9df8:;
                                t3 = lw(u32(t5));
                                if(t3 == v1){
                                    t7 = 1;
                                    goto L_3b9e20;
                                }
                                t6 = sx32(u32(t6) + 1);
                                t3 = s64(t6) < s64(s5) ? 1u : 0u;
                                t5 = sx32(u32(t5) + 4);
                                if(t3 == 0)break;
                                if(call.checkpoint(32,0x3b9df8)){call.left=true;return;}
                            }
                        }
                    L_3b9e20:;
                        if(t7 != 0) goto L_3b9e90;
                    }
                    t5 = sx32(u32(t1) + 0xa33);
                    t3 = sx32(static_cast<uint32_t>(s32(t5) >> 3));
                    if(s64(t5) < 0){
                        t3 = sx32(u32(t5) + 7);
                        t3 = sx32(static_cast<uint32_t>(s32(t3) >> 3));
                    }
                    t3 = sx32(u32(t0) + u32(t3));
                    t5 = sx32(u32(t1) + 0xa33);
                    t6 = lbu(u32(t3) + 4);
                    t3 = t5 & 7;
                    if(s64(t5) < 0){
                        if(t3 == 0) goto L_3b9e5c;
                        t3 = sx32(u32(t3) - 8);
                    }
                L_3b9e5c:;
                    t3 = sx32(u32(t4) << (u32(t3) & 31));
                    t3 = t6 & t3;
                    t3 = 0 < t3 ? 1 : 0;
                    if(t3 == 0){
                        sw(u32(a1), u32(t4));
                        sw(u32(a1) + 4, u32(t1));
                    }else{
                        sw(u32(a1), 0);
                        sw(u32(a1) + 4, u32(t1));
                    }
                    a1 = sx32(u32(a1) + 8);
                    t2 = sx32(u32(t2) + 1);
                }
            L_3b9e90:;
                t1 = sx32(u32(t1) + 1);
                t3 = t1 < 0x33 ? 1 : 0;
                a2 = sx32(u32(a2) + 0x14);
                if(t3 == 0)break;
                if(call.checkpoint(32,0x3b9d70)){call.left=true;return;}
            }
            at = 0ll < s64(t2) ? 1u : 0u;
            if(s64(t2) > 0){
                s3 = -1;
                t1 = 0;
                s0 = 0;
                a2 = 0;
                if(at != 0){
                    a1 = sx32(u32(sp) + 0x130);
                    a0 = sx32(u32(sp) + 0xf0);
                    for(;;){
                    L_3b9ec8:;
                        v1 = lw(u32(a3));
                        if(v1 != 0){
                            v1 = lw(u32(a3) + 4);
                            t1 = sx32(u32(t1) + 1);
                            sw(u32(a1), u32(v1));
                            a1 = sx32(u32(a1) + 4);
                        }else{
                            v1 = lw(u32(a3) + 4);
                            s0 = sx32(u32(s0) + 1);
                            sw(u32(a0), u32(v1));
                            a0 = sx32(u32(a0) + 4);
                        }
                        a2 = sx32(u32(a2) + 1);
                        v1 = s64(a2) < s64(t2) ? 1u : 0u;
                        a3 = sx32(u32(a3) + 8);
                        if(v1 == 0)break;
                        if(call.checkpoint(32,0x3b9ec8)){call.left=true;return;}
                    }
                }
                if(s64(t1) > 0){
                    s3 = lw(u32(sp) + 0x130);
                    a3 = sx32(u32(s3) + 0xa33);
                    a1 = a3 & 7;
                    if(s64(a3) < 0){
                        a0 = 1;
                        if(a1 == 0) goto L_3b9f30;
                        a1 = sx32(u32(a1) - 8);
                    }
                    a0 = 1;
                L_3b9f30:;
                    v1 = sx32(static_cast<uint32_t>(s32(a3) >> 3));
                    a2 = sx32(u32(a0) << (u32(a1) & 31));
                    if(s64(a3) < 0){
                        v1 = sx32(u32(a3) + 7);
                        v1 = sx32(static_cast<uint32_t>(s32(v1) >> 3));
                    }
                    a1 = sx32(u32(v1) + u32(t0));
                    a0 = lbu(u32(a1) + 4);
                    v1 = ~(a2 | 0);
                    v1 = a0 & v1;
                    v1 = v1 | a2;
                    sb(u32(a1) + 4, u32(v1));
                }else{
                    if(s64(s0) <= 0) goto L_3ba018;
                    v0 = 0x33c0000;
                    a0 = 0x33c948a;
                    if(call.guest(0x10c210,0x3b9f74))return;   // random below
                L_3b9f74:;
                    at = 0x7a0000;
                    at = 0x7a8628;
                    at = v0 < at ? 1 : 0;
                    {const bool c=at == 0; at = 0x360000; if(c){goto L_3ba018;}}
                    v1 = 0x3c6e0000;
                    a3 = lwu(0x35da00);   // the random seed
                    a1 = 0x3c6ef35f;
                    v1 = 0x13a0000;
                    a0 = 0x13a2f36;
                    v1 = 0xffffffffd0970000ull;
                    a0 = bozo::mult(ctx->hi, ctx->lo, u32(s0), u32(a0));
                    v1 = 0xffffffffd097430bull;
                    a2 = a3 << 6;
                    at = 0x360000;
                    a2 = a2 + a3;
                    a2 = a2 << 6;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a2 = a2 + a3;
                    a2 = a2 << 2;
                    a3 = a2 + a3;
                    a2 = a3 << 2;
                    a3 = a3 + a2;
                    a2 = a3 << 2;
                    a2 = a3 + a2;
                    a1 = a2 + a1;
                    a1 = a1 << 32;
                    a1 = static_cast<uint64_t>(s64(a1) >> 32);
                    bozo::divu(ctx->hi, ctx->lo, u32(a1), u32(a0));
                    sw(0x35da00, u32(a1));   // the random seed
                    a0 = ctx->hi;
                    bozo::multu(ctx->hi, ctx->lo, u32(v1), u32(a0));
                    v1 = ctx->hi;
                    v1 = sx32(u32(v1) >> 24);
                    v1 = sx32(u32(v1) << 2);
                    v1 = sx32(u32(v1) + u32(sp));
                    s3 = lw(u32(v1) + 0xf0);
                }
            L_3ba018:;
                v1 = -1;
                a0 = sx32(u32(s3) << 2);
                if(s3 == v1) goto L_3ba2a8;
                v1 = 0x510000;
                a0 = sx32(u32(a0) + u32(s3));
                s2 = sx32(u32(sp) + 0xe0);
                s3 = sx32(u32(sp) + 0xd0);
                v1 = 0x50ecf0;
                a0 = sx32(u32(a0) << 2);
                s0 = 0;
                v0 = 0;
                a2 = s3;
                a3 = sx32(u32(v1) + u32(a0));
                a1 = s2;
                for(;;){
                L_3ba050:;
                    t2 = lhu(u32(a3) + 4);
                    if(t2 != 0){
                        t1 = lhu(u32(a3) + 6);
                        at = 0ll < s64(s5) ? 1u : 0u;
                        t0 = 0;
                        if(at == 0) goto L_3ba0b0;
                        a0 = s1;
                        for(;;){
                        L_3ba070:;
                            v1 = lw(u32(a0));
                            {const bool c=t2 != v1; v1 = sx32(u32(t0) << 2);
                                if(!c){
                                    s0 = sx32(u32(s0) + 1);
                                    v1 = sx32(u32(v1) + u32(sp));
                                    v1 = lw(u32(v1) + 0x200);
                                    sw(u32(a2), u32(v1));
                                    sw(u32(a1), u32(t1));
                                    a2 = sx32(u32(a2) + 4);
                                    a1 = sx32(u32(a1) + 4);
                                    goto L_3ba0b0;
                                }
                            }
                            t0 = sx32(u32(t0) + 1);
                            v1 = s64(t0) < s64(s5) ? 1u : 0u;
                            a0 = sx32(u32(a0) + 4);
                            if(v1 == 0)break;
                            if(call.checkpoint(32,0x3ba070)){call.left=true;return;}
                        }
                    }
                L_3ba0b0:;
                    v0 = sx32(u32(v0) + 1);
                    v1 = s64(v0) < 4ll ? 1u : 0u;
                    a3 = sx32(u32(a3) + 4);
                    if(v1 == 0)break;
                    if(call.checkpoint(32,0x3ba050)){call.left=true;return;}
                }
                a0 = 0x6c;
                a1 = 0;
                if(call.guest(0x100ab0,0x3ba0cc))return;   // operator new
            L_3ba0cc:;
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
                    v1 = 0x16e250;
                    sb(u32(v0) + 0xe, 0);
                    sb(u32(v0) + 0xf, 0);
                    sw(u32(v0) + 0x10, 0);
                    sw(u32(v0), u32(v1));
                    sw(u32(v0) + 0x14, 0);
                    sw(u32(v0) + 0x18, 0);
                    sw(u32(v0) + 0x20, 0);
                    sw(u32(v0) + 0x28, 0);
                    sw(u32(v0) + 0x48, 0);
                    sw(u32(v0) + 0x2c, 0);
                    sw(u32(v0) + 0x4c, 0);
                    sw(u32(v0) + 0x30, 0);
                    sw(u32(v0) + 0x50, 0);
                    sw(u32(v0) + 0x34, 0);
                    sw(u32(v0) + 0x54, 0);
                    sw(u32(v0) + 0x38, 0);
                    sw(u32(v0) + 0x58, 0);
                    sw(u32(v0) + 0x3c, 0);
                    sw(u32(v0) + 0x5c, 0);
                    sw(u32(v0) + 0x40, 0);
                    sw(u32(v0) + 0x60, 0);
                    sw(u32(v0) + 0x44, 0);
                    sw(u32(v0) + 0x64, 0);
                    sw(u32(v0) + 0x68, 0);
                }
                at = s64(s0) < 9ll ? 1u : 0u;
                if(s64(s0) > 0){
                    if(at == 0) goto L_3ba280;
                    sw(u32(v0) + 0x24, 0);
                    at = 0ll < s64(s0) ? 1u : 0u;
                    a1 = 0;
                    sw(u32(v0) + 0x1c, u32(s0));
                    if(at == 0) goto L_3ba280;
                    at = s64(s0) < 9ll ? 1u : 0u;
                    a0 = sx32(u32(s0) - 8);
                    if(at == 0){
                        v1 = v0;
                        for(;;){
                        L_3ba1a0:;
                            a3 = lw(u32(s3));
                            a1 = sx32(u32(a1) + 8);
                            a2 = s64(a1) < s64(a0) ? 1u : 0u;
                            sw(u32(v1) + 0x48, u32(a3));
                            a3 = lw(u32(s2));
                            sw(u32(v1) + 0x28, u32(a3));
                            a3 = lw(u32(s3) + 4);
                            sw(u32(v1) + 0x4c, u32(a3));
                            a3 = lw(u32(s2) + 4);
                            sw(u32(v1) + 0x2c, u32(a3));
                            a3 = lw(u32(s3) + 8);
                            sw(u32(v1) + 0x50, u32(a3));
                            a3 = lw(u32(s2) + 8);
                            sw(u32(v1) + 0x30, u32(a3));
                            a3 = lw(u32(s3) + 0xc);
                            sw(u32(v1) + 0x54, u32(a3));
                            a3 = lw(u32(s2) + 0xc);
                            sw(u32(v1) + 0x34, u32(a3));
                            a3 = lw(u32(s3) + 0x10);
                            sw(u32(v1) + 0x58, u32(a3));
                            a3 = lw(u32(s2) + 0x10);
                            sw(u32(v1) + 0x38, u32(a3));
                            a3 = lw(u32(s3) + 0x14);
                            sw(u32(v1) + 0x5c, u32(a3));
                            a3 = lw(u32(s2) + 0x14);
                            sw(u32(v1) + 0x3c, u32(a3));
                            a3 = lw(u32(s3) + 0x18);
                            sw(u32(v1) + 0x60, u32(a3));
                            a3 = lw(u32(s2) + 0x18);
                            sw(u32(v1) + 0x40, u32(a3));
                            a3 = lw(u32(s3) + 0x1c);
                            sw(u32(v1) + 0x64, u32(a3));
                            s3 = sx32(u32(s3) + 0x20);
                            a3 = lw(u32(s2) + 0x1c);
                            sw(u32(v1) + 0x44, u32(a3));
                            s2 = sx32(u32(s2) + 0x20);
                            v1 = sx32(u32(v1) + 0x20);
                            if(a2 == 0)break;
                            if(call.checkpoint(32,0x3ba1a0)){call.left=true;return;}
                        }
                    }
                    at = s64(a1) < s64(s0) ? 1u : 0u;
                    a0 = sx32(u32(a1) << 2);
                    if(at == 0) goto L_3ba280;
                    v1 = sx32(u32(a0) + u32(sp));
                    a3 = sx32(u32(v0) + u32(a0));
                    t0 = sx32(u32(v1) + 0xd0);
                    a2 = sx32(u32(v1) + 0xe0);
                    for(;;){
                    L_3ba258:;
                        a0 = lw(u32(t0));
                        a1 = sx32(u32(a1) + 1);
                        v1 = s64(a1) < s64(s0) ? 1u : 0u;
                        sw(u32(a3) + 0x48, u32(a0));
                        t0 = sx32(u32(t0) + 4);
                        a0 = lw(u32(a2));
                        sw(u32(a3) + 0x28, u32(a0));
                        a2 = sx32(u32(a2) + 4);
                        a3 = sx32(u32(a3) + 4);
                        if(v1 == 0)break;
                        if(call.checkpoint(32,0x3ba258)){call.left=true;return;}
                    }
                }
            L_3ba280:;
                at = 0x360000;
                a0 = lw(0x35dde8);   // the scene table
                a1 = v0;
                t9 = lw(u32(a0) + 0x10);
                t9 = lw(u32(t9) + 0x24);
                a2 = -1;
                if(call.guest(u32(t9),0x3ba29c))return;
            L_3ba29c:;
                goto L_3ba778;
            }
        L_3ba2a8:;
            a1 = sx32(u32(s2) + 0x10);
            s2 = 0;
            s0 = 0;
            a3 = 4;
            a0 = sx32(u32(sp) + 0xb0);
            v1 = sx32(u32(sp) + 0x90);
            a2 = 0x66660000;
            t1 = 0x596;
            t4 = 0x66666667;
            t0 = 0x5a0;
            for(;;){
            L_3ba2d0:;
                a2 = lw(u32(a1) + 0x34);
                if(a2 != 0){
                    t2 = 0;
                    if(a2 != 0){
                        t2 = lbu(u32(a2) + 0x1008);
                        t2 = t2 << 62;
                        t2 = t2 >> 63;
                    }
                    if(t2 == 0) goto L_3ba368;
                    t2 = lw(u32(a2) + 0x818);
                    t3 = lh(u32(t2));
                    t2 = lw(u32(t2) + 0x1c);
                    t3 = t3 ^ 0x3f97;
                    t2 = t2 & 0x7fff;
                    t2 = t2 ^ 0x3b9a;
                    t2 = t3 ^ t2;
                    bozo::mult(ctx->hi, ctx->lo, u32(t4), u32(t2));
                    t3 = sx32(u32(t2) >> 31);
                    t2 = ctx->hi;
                    t2 = sx32(static_cast<uint32_t>(s32(t2) >> 2));
                    t3 = sx32(u32(t2) + u32(t3));
                    t2 = sx32(u32(t3) << 2);
                    t2 = sx32(u32(t2) + u32(t3));
                    t2 = sx32(u32(t2) << 1);
                    if(t2 == t1){
                        sw(u32(a0), u32(a2));
                        s2 = sx32(u32(s2) + 1);
                        a0 = sx32(u32(a0) + 4);
                        goto L_3ba368;
                    }
                    if(t2 != t0) goto L_3ba368;
                    sw(u32(v1), u32(a2));
                    s0 = sx32(u32(s0) + 1);
                    v1 = sx32(u32(v1) + 4);
                }
            L_3ba368:;
                a3 = sx32(u32(a3) + 1);
                a2 = s64(a3) < 8ll ? 1u : 0u;
                a1 = sx32(u32(a1) + 4);
                if(a2 == 0)break;
                if(call.checkpoint(32,0x3ba2d0)){call.left=true;return;}
            }
            v1 = sx32(u32(s2) + u32(s0));
            if(s64(v1) <= 0) goto L_3ba638;
            v0 = 0x360000;
            a0 = 0x3603cc;
            if(call.guest(0x10c210,0x3ba390))return;   // random below
        L_3ba390:;
            at = 0x230000;
            at = 0x231e27;
            at = v0 < at ? 1 : 0;
            a0 = 0;
            if(at == 0) goto L_3ba638;
            v0 = -1;
            at = 0ll < s64(s5) ? 1u : 0u;
            sw(u32(sp) + 0x80, u32(v0));
            a0 = 1;
            t0 = 0;
            if(at != 0){
                v0 = 4;
                v0 = sx32(u32(v0) + u32(sp));
                a3 = sx32(u32(v0) + 0x80);
                a1 = 8;
                v1 = 9;
                a2 = 1;
                for(;;){
                L_3ba3d8:;
                    v0 = lw(u32(s1));
                    if(v0 != a2){
                        if(v0 == a1) goto L_3ba3f8;
                        if(v0 != v1) goto L_3ba408;
                    }
                L_3ba3f8:;
                    sw(u32(a3), u32(v0));
                    a3 = sx32(u32(a3) + 4);
                    a0 = sx32(u32(a0) + 1);
                L_3ba408:;
                    t0 = sx32(u32(t0) + 1);
                    v0 = s64(t0) < s64(s5) ? 1u : 0u;
                    s1 = sx32(u32(s1) + 4);
                    if(v0 == 0)break;
                    if(call.checkpoint(32,0x3ba3d8)){call.left=true;return;}
                }
            }
            if(call.guest(0x10c210,0x3ba420))return;   // random below
        L_3ba420:;
            v0 = sx32(u32(v0) << 2);
            s3 = 0;
            v0 = sx32(u32(v0) + u32(sp));
            s1 = -1;
            s4 = lw(u32(v0) + 0x80);
            v0 = 0x7d0000;
            a0 = 0x7d97e3;
            if(call.guest(0x10c210,0x3ba440))return;   // random below
        L_3ba440:;
            at = 0x3f0000;
            at = 0x3f76bf;
            at = v0 < at ? 1 : 0;
            v1 = 1;
            if(at != 0){
                sw(u32(sp) + 0x218, 0);
                sw(u32(sp) + 0x21c, u32(v1));
            }else{
                v1 = 1;
                sw(u32(sp) + 0x21c, 0);
                sw(u32(sp) + 0x218, u32(v1));
            }
            t1 = 0;
            t0 = sx32(u32(sp) + 0x218);
            a3 = -1;
            a2 = 8;
            a1 = 9;
            a0 = 1;
            for(;;){
            L_3ba488:;
                v1 = lw(u32(t0));
                if(v1 == 0){
                    if(s64(s0) <= 0) goto L_3ba510;
                    if(s4 == a3){
                        a0 = s0;
                        if(call.guest(0x10c210,0x3ba4ac))return;   // random below
                    L_3ba4ac:;
                        v1 = sx32(u32(v0) << 2);
                        v1 = sx32(u32(v1) + u32(sp));
                        s3 = lw(u32(v1) + 0x90);
                        s1 = 0x3dd;
                        goto L_3ba5a8;
                    }
                    if(s4 == a2){
                        a0 = s0;
                        if(call.guest(0x10c210,0x3ba4d0))return;   // random below
                    L_3ba4d0:;
                        v1 = sx32(u32(v0) << 2);
                        v1 = sx32(u32(v1) + u32(sp));
                        s3 = lw(u32(v1) + 0x90);
                        s1 = 0x3de;
                        goto L_3ba5a8;
                    }
                    if(s4 != a1) goto L_3ba598;
                    a0 = s0;
                    if(call.guest(0x10c210,0x3ba4f8))return;   // random below
                L_3ba4f8:;
                    v1 = sx32(u32(v0) << 2);
                    v1 = sx32(u32(v1) + u32(sp));
                    s3 = lw(u32(v1) + 0x90);
                    s1 = 0x3df;
                    goto L_3ba5a8;
                }
            L_3ba510:;
                if(v1 == a0){
                    if(s64(s2) <= 0) goto L_3ba598;
                    if(s4 == a0){
                        a0 = s2;
                        if(call.guest(0x10c210,0x3ba530))return;   // random below
                    L_3ba530:;
                        v1 = sx32(u32(v0) << 2);
                        v1 = sx32(u32(v1) + u32(sp));
                        s3 = lw(u32(v1) + 0xb0);
                        s1 = 0x3da;
                        goto L_3ba5a8;
                    }
                    if(s4 == a2){
                        a0 = s2;
                        if(call.guest(0x10c210,0x3ba558))return;   // random below
                    L_3ba558:;
                        v1 = sx32(u32(v0) << 2);
                        v1 = sx32(u32(v1) + u32(sp));
                        s3 = lw(u32(v1) + 0xb0);
                        s1 = 0x3db;
                        goto L_3ba5a8;
                    }
                    if(s4 != a1) goto L_3ba598;
                    a0 = s2;
                    if(call.guest(0x10c210,0x3ba580))return;   // random below
                L_3ba580:;
                    v1 = sx32(u32(v0) << 2);
                    v1 = sx32(u32(v1) + u32(sp));
                    s3 = lw(u32(v1) + 0xb0);
                    s1 = 0x3dc;
                    goto L_3ba5a8;
                }
            L_3ba598:;
                t1 = sx32(u32(t1) + 1);
                v1 = s64(t1) < 2ll ? 1u : 0u;
                t0 = sx32(u32(t0) + 4);
                if(v1 == 0)break;
                if(call.checkpoint(32,0x3ba488)){call.left=true;return;}
            }
        L_3ba5a8:;
            a0 = 0x58;
            if(s3 == 0) goto L_3ba638;
            a1 = 0;
            if(call.guest(0x100ab0,0x3ba5b8))return;   // operator new
        L_3ba5b8:;
            s0 = v0;
            a0 = s0;
            if(s0 != 0){
                if(call.direct(0x36eb10,0x3ba5cc))return;
            L_3ba5cc:;
                s0 = v0;
            }
            a1 = s3;
            fu[12] = 0;
            t0 = s1;
            a0 = s0;
            a2 = 0;
            a3 = 0;
            if(call.direct(0x36e750,0x3ba5ec))return;
        L_3ba5ec:;
            if(v0 != 0){
                v0 = 1;
                at = 0x360000;
                sb(u32(s0) + 0x51, u32(v0));
                a1 = s0;
                a0 = lw(0x35dde8);   // the scene table
                t9 = lw(u32(a0) + 0x10);
                t9 = lw(u32(t9) + 0x24);
                a2 = -1;
                if(call.guest(u32(t9),0x3ba618))return;
            L_3ba618:;
            }else{
                t9 = lw(u32(s0));
                t9 = lw(u32(t9) + 0x10);
                a0 = s0;
                if(call.guest(u32(t9),0x3ba630))return;
            }
        L_3ba630:;
            goto L_3ba778;
        }
    L_3ba638:;
        at = 0x370000;
        v1 = lw(0x36d880);   // the battle system
        a1 = lw(u32(v1) + 0x68);
        v1 = lbu(u32(a1) + 0x19c);
        v1 = v1 & 1;
        if(v1 == 0){
            a0 = lbu(u32(a1) + 0x198);
            v1 = a0 & 1;
            if(v1 == 0) goto L_3ba670;
        }
        a1 = 4;
        goto L_3ba6d0;
    L_3ba670:;
        v1 = lbu(u32(a1) + 0xf9);
        v1 = v1 << 56;
        v1 = v1 >> 63;
        if(v1 != 0){
            a1 = 3;
        }else{
            v1 = a0 << 61;
            v1 = v1 >> 62;
            a1 = 2;
            if(v1 == a1){
                goto L_3ba6d0;
            }
            a1 = 1;
            if(v1 == a1){
                goto L_3ba6d0;
            }
            a1 = 0;
        }
    L_3ba6d0:;
        at = 0x360000;
        if(s64(s5) <= 0) goto L_3ba778;
        v0 = s5 ^ 1;
        t0 = lwu(0x35da00);   // the random seed
        a2 = v0 < 1 ? 1 : 0;
        v0 = 0x3c6e0000;
        a0 = 0x3c6ef35f;
        v0 = 0x1400000;
        v1 = 0x1403cda;
        v0 = 0x19940000;
        a3 = t0 << 6;
        v0 = 0x1994bc49;
        a3 = a3 + t0;
        at = 0x360000;
        a3 = a3 << 6;
        a3 = a3 + t0;
        a3 = a3 << 2;
        a3 = a3 + t0;
        a3 = a3 << 2;
        t0 = a3 + t0;
        a3 = t0 << 2;
        t0 = t0 + a3;
        a3 = t0 << 2;
        a3 = t0 + a3;
        a0 = a3 + a0;
        a0 = a0 << 32;
        a0 = static_cast<uint64_t>(s64(a0) >> 32);
        v1 = bozo::mult(ctx->hi, ctx->lo, u32(s5), u32(v1));
        sw(0x35da00, u32(a0));   // the random seed
        bozo::divu(ctx->hi, ctx->lo, u32(a0), u32(v1));
        v1 = ctx->hi;
        bozo::multu(ctx->hi, ctx->lo, u32(v0), u32(v1));
        v0 = ctx->hi;
        v0 = sx32(u32(v0) >> 21);
        v0 = sx32(u32(v0) << 2);
        v0 = sx32(u32(v0) + u32(sp));
        a0 = lw(u32(v0) + 0x200);
        if(call.direct(0x3d97b0,0x3ba778))return;
    }
L_3ba778:;
    ra = ld(u32(sp) + 0x70);
    call.load128(u32(sp) + 0x60, 22);
    call.load128(u32(sp) + 0x50, 21);
    call.load128(u32(sp) + 0x40, 20);
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x230);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bf5d0[]={
    {0x3bf618,0x506240,true},
    {0x3bf624,0x100ab0},
    {0x3bf638,0x4ecb30,true},
    {0x3bf65c,0},
    {0x3bf6f0,0},
    {0x3bf7e8,0},
    {0x3bf86c,0x100ab0},
    {0x3bf8c8,0},
    {0x3bf954,0},
    {0x3bf964,0x100ab0},
    {0x3bf9dc,0},
    {0x3bf9f0,0x382a30,true},
    {0x3bf9fc,0x100ab0},
    {0x3bfa10,0x3d8150,true},
    {0x3bfa34,0},
    {0x3bfa44,0x100ab0},
    {0x3bfa58,0x3d50d0,true},
    {0x3bfa7c,0},
    {0x3bfa8c,0x100ab0},
    {0x3bfaa0,0x3929a0,true},
    {0x3bfac4,0},
    {0x3bfad4,0x100ab0},
    {0x3bfae4,0x3ad830,true},
    {0x3bfaf0,0x10c740},
    {0x3bfb10,0x100af0},
    {0x3bfb2c,0x3ae880},
    {0x3bfbd4,0x100af0},
    {0x3bfbe8,0x132e40},
    {0x3bfc08,0},
    {0x3bfc10,0x10c210},
    {0x3bfc40,0},
    {0x3bfccc,0x100af0},
    {0x3bfcf8,0},
    {0x3bfd00,0x10c210},
    {0x3bfd30,0},
    {0x3bfd94,0x100af0},
    {0x3bfe68,0x100af0},
    {0x3bfea8,0},
    {0x3bfef0,0x100b30},
    {0x3bfef8,0x100b30},
    {0x3bff04,0x100ab0},
    {0x3bff18,0x4f34d0,true},
    {0x3bfff0,0},
    {0x3c00e8,0},
    {0x3c014c,0x10c210},
    {0x3c01b8,0x10c210},
};
}
// mod028::fn_3bf5d0 (mod028 3bf5d0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bf5d0,"mod028::fn_3bf5d0",0x27bdff30u,kSites_3bf5d0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bf5d0:break;
    case 0x3bf618:goto L_3bf618;
    case 0x3bf624:goto L_3bf624;
    case 0x3bf638:goto L_3bf638;
    case 0x3bf65c:goto L_3bf65c;
    case 0x3bf6f0:goto L_3bf6f0;
    case 0x3bf7e8:goto L_3bf7e8;
    case 0x3bf86c:goto L_3bf86c;
    case 0x3bf8c8:goto L_3bf8c8;
    case 0x3bf954:goto L_3bf954;
    case 0x3bf964:goto L_3bf964;
    case 0x3bf9dc:goto L_3bf9dc;
    case 0x3bf9f0:goto L_3bf9f0;
    case 0x3bf9fc:goto L_3bf9fc;
    case 0x3bfa10:goto L_3bfa10;
    case 0x3bfa34:goto L_3bfa34;
    case 0x3bfa44:goto L_3bfa44;
    case 0x3bfa58:goto L_3bfa58;
    case 0x3bfa7c:goto L_3bfa7c;
    case 0x3bfa8c:goto L_3bfa8c;
    case 0x3bfaa0:goto L_3bfaa0;
    case 0x3bfac4:goto L_3bfac4;
    case 0x3bfad4:goto L_3bfad4;
    case 0x3bfae4:goto L_3bfae4;
    case 0x3bfaf0:goto L_3bfaf0;
    case 0x3bfb10:goto L_3bfb10;
    case 0x3bfb2c:goto L_3bfb2c;
    case 0x3bfbd4:goto L_3bfbd4;
    case 0x3bfbe8:goto L_3bfbe8;
    case 0x3bfc08:goto L_3bfc08;
    case 0x3bfc10:goto L_3bfc10;
    case 0x3bfc40:goto L_3bfc40;
    case 0x3bfccc:goto L_3bfccc;
    case 0x3bfcf8:goto L_3bfcf8;
    case 0x3bfd00:goto L_3bfd00;
    case 0x3bfd30:goto L_3bfd30;
    case 0x3bfd94:goto L_3bfd94;
    case 0x3bfe68:goto L_3bfe68;
    case 0x3bfea8:goto L_3bfea8;
    case 0x3bfef0:goto L_3bfef0;
    case 0x3bfef8:goto L_3bfef8;
    case 0x3bff04:goto L_3bff04;
    case 0x3bff18:goto L_3bff18;
    case 0x3bfff0:goto L_3bfff0;
    case 0x3c00e8:goto L_3c00e8;
    case 0x3c014c:goto L_3c014c;
    case 0x3c01b8:goto L_3c01b8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0xd0);
    at = 0x370000;
    sd(u32(sp) + 0x90, ra);
    call.save128(u32(sp) + 0x80, 30);
    call.save128(u32(sp) + 0x70, 23);
    call.save128(u32(sp) + 0x60, 22);
    call.save128(u32(sp) + 0x50, 21);
    call.save128(u32(sp) + 0x40, 20);
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    s1 = a0;
    a0 = lw(0x36d880);   // the battle system
    s2 = lw(u32(a0) + 0x68);
    s7 = lw(u32(s2) + 0x14c);
    s0 = lw(u32(a0) + 0x80);
    if(call.direct(0x506240,0x3bf618))return;
L_3bf618:;
    a0 = 0x68;
    a1 = 0;
    if(call.guest(0x100ab0,0x3bf624))return;   // operator new
L_3bf624:;
    s3 = v0;
    a0 = s3;
    if(s3 != 0){
        if(call.direct(0x4ecb30,0x3bf638))return;
    L_3bf638:;
        s3 = v0;
    }
    at = 0x360000;
    a0 = lw(0x35dde8);   // the scene table
    a1 = s3;
    t9 = lw(u32(a0) + 0x10);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3bf65c))return;
L_3bf65c:;
    at = 0x370000;
    v0 = -2;
    a0 = lw(0x36d880);   // the battle system
    v1 = 1;
    sw(u32(a0) + 0xec, u32(s3));
    at = 0x510000;
    sb(0x513300, 0);
    at = 0x360000;
    a0 = lbu(u32(s2) + 0xf8);
    a1 = lw(0x35ddf8);   // the scene
    v0 = a0 & v0;
    a1 = lbu(u32(a1) + 0x40e5);
    at = 0x360000;
    a0 = a1 & 1;
    v0 = v0 | a0;
    sb(u32(s2) + 0xf8, u32(v0));
    v0 = lw(0x35ddf8);   // the scene
    sb(u32(v0) + 0x40e5, u32(v1));
    at = 0x510000;
    sb(0x513308, u32(v1));
    at = 0x370000;
    a1 = lw(0x36d880);   // the battle system
    t2 = lw(u32(a1) + 0x8c);
    a0 = lw(u32(t2) + 4);
    t1 = sx32(u32(t2) + 0x24);
    v0 = sx32(u32(t2) + 0xd6);
    t0 = sx32(u32(v0) - u32(t1));
    at = 0ll < s64(t0) ? 1u : 0u;
    a3 = 0;
    if(at != 0){
        at = s64(t0) < 9ll ? 1u : 0u;
        a2 = sx32(u32(t0) - 8);
        if(at == 0){
            v1 = 0x30000;
            v0 = 0x260000;
            v1 = 0x343fd;
            v0 = 0x269ec3;
            for(;;){
            L_3bf6f0:;
                t5 = lbu(u32(t1));
                t4 = bozo::mult(ctx->hi, ctx->lo, u32(a0), u32(v1));
                a3 = sx32(u32(a3) + 8);
                t3 = s64(a3) < s64(a2) ? 1u : 0u;
                t4 = sx32(u32(t4) + u32(v0));
                a0 = lbu(u32(t1) + 1);
                t5 = sx32(u32(t5) << 8);
                t4 = sx32(u32(t4) >> 1);
                t4 = sx32(u32(t5) + u32(t4));
                t5 = bozo::mult(ctx->hi, ctx->lo, u32(t4), u32(v1));
                t1 = sx32(u32(t1) + 2);
                t6 = sx32(u32(a0) << 8);
                t5 = sx32(u32(t5) + u32(v0));
                a0 = lbu(u32(t1) + 1);
                t4 = lbu(u32(t1));
                t5 = sx32(u32(t5) >> 1);
                t5 = sx32(u32(t6) + u32(t5));
                t5 = bozo::mult(ctx->hi, ctx->lo, u32(t5), u32(v1));
                t7 = sx32(u32(a0) << 8);
                t1 = sx32(u32(t1) + 2);
                t6 = sx32(u32(t4) << 8);
                t5 = sx32(u32(t5) + u32(v0));
                t4 = lbu(u32(t1));
                a0 = lbu(u32(t1) + 1);
                t5 = sx32(u32(t5) >> 1);
                t5 = sx32(u32(t6) + u32(t5));
                t5 = bozo::mult(ctx->hi, ctx->lo, u32(t5), u32(v1));
                s3 = sx32(u32(t4) << 8);
                t1 = sx32(u32(t1) + 2);
                t5 = sx32(u32(t5) + u32(v0));
                t6 = sx32(u32(a0) << 8);
                t5 = sx32(u32(t5) >> 1);
                t5 = sx32(u32(t7) + u32(t5));
                t4 = lbu(u32(t1));
                a0 = lbu(u32(t1) + 1);
                t7 = bozo::mult(ctx->hi, ctx->lo, u32(t5), u32(v1));
                t5 = sx32(u32(t4) << 8);
                t4 = sx32(u32(a0) << 8);
                t1 = sx32(u32(t1) + 2);
                a0 = sx32(u32(t7) + u32(v0));
                a0 = sx32(u32(a0) >> 1);
                a0 = sx32(u32(s3) + u32(a0));
                a0 = bozo::mult(ctx->hi, ctx->lo, u32(a0), u32(v1));
                a0 = sx32(u32(a0) + u32(v0));
                a0 = sx32(u32(a0) >> 1);
                a0 = sx32(u32(t6) + u32(a0));
                a0 = bozo::mult(ctx->hi, ctx->lo, u32(a0), u32(v1));
                a0 = sx32(u32(a0) + u32(v0));
                a0 = sx32(u32(a0) >> 1);
                a0 = sx32(u32(t5) + u32(a0));
                a0 = bozo::mult(ctx->hi, ctx->lo, u32(a0), u32(v1));
                a0 = sx32(u32(a0) + u32(v0));
                a0 = sx32(u32(a0) >> 1);
                a0 = sx32(u32(t4) + u32(a0));
                if(t3 == 0)break;
                if(call.checkpoint(32,0x3bf6f0)){call.left=true;return;}
            }
        }
        at = s64(a3) < s64(t0) ? 1u : 0u;
        v1 = 0x30000;
        if(at == 0) goto L_3bf810;
        v0 = 0x260000;
        t3 = 0x343fd;
        a2 = 0x269ec3;
        for(;;){
        L_3bf7e8:;
            t4 = lbu(u32(t1));
            v1 = bozo::mult(ctx->hi, ctx->lo, u32(a0), u32(t3));
            a3 = sx32(u32(a3) + 1);
            v0 = s64(a3) < s64(t0) ? 1u : 0u;
            v1 = sx32(u32(v1) + u32(a2));
            a0 = sx32(u32(t4) << 8);
            v1 = sx32(u32(v1) >> 1);
            a0 = sx32(u32(a0) + u32(v1));
            t1 = sx32(u32(t1) + 1);
            if(v0 == 0)break;
            if(call.checkpoint(32,0x3bf7e8)){call.left=true;return;}
        }
    }
L_3bf810:;
    v0 = lw(u32(t2) + 0x18);
    {const bool c=a0 == v0; v0 = 0;
        if(!c){
            v0 = s64(v0) < 2ll ? 1u : 0u;
        }else{
            v0 = lbu(u32(t2) + 0x32);
            v0 = v0 << 56;
            v0 = v0 >> 58;
            v0 = sx32(u32(v0) - 6);
            v0 = s64(v0) < 2ll ? 1u : 0u;
        }
    }
    if(v0 == 0){
        a1 = lw(u32(a1) + 0x68);
        v0 = -65;
        v1 = 0x40;
        a0 = lbu(u32(a1) + 0x1a7);
        v0 = a0 & v0;
        v0 = v0 | v1;
        sb(u32(a1) + 0x1a7, u32(v0));
    }
    a0 = 0x194;
    a1 = 0;
    if(call.guest(0x100ab0,0x3bf86c))return;   // operator new
L_3bf86c:;
    s3 = v0;
    if(v0 != 0){
        v1 = 0x170000;
        v0 = 0x170000;
        v1 = 0x16e6d0;
        v0 = 0x16e6e0;
        sw(u32(s3), u32(v1));
        a1 = sx32(u32(s3) + 0x14);
        sw(u32(s3), u32(v0));
        v1 = 0x170000;
        sw(u32(s3) + 4, 0);
        v0 = 0x170000;
        v1 = 0x16e6f0;
        sw(u32(s3) + 8, 0);
        sw(u32(s3), u32(v1));
        v0 = 0x16eed0;
        sb(u32(s3) + 0xe, 0);
        a0 = sx32(u32(s3) + 0xd4);
        sb(u32(s3) + 0xf, 0);
        v1 = 0;
        sw(u32(s3) + 0x10, 0);
        sw(u32(s3), u32(v0));
        for(;;){
        L_3bf8c8:;
            sw(u32(a1), 0);
            sw(u32(a0), 0);
            v1 = sx32(u32(v1) + 8);
            sw(u32(a1) + 4, 0);
            v0 = s64(v1) < 48ll ? 1u : 0u;
            sw(u32(a0) + 4, 0);
            a1 = sx32(u32(a1) + 8);
            sw(u32(a1), 0);
            a0 = sx32(u32(a0) + 8);
            sw(u32(a0), 0);
            sw(u32(a1) + 4, 0);
            sw(u32(a0) + 4, 0);
            a1 = sx32(u32(a1) + 8);
            sw(u32(a1), 0);
            a0 = sx32(u32(a0) + 8);
            sw(u32(a0), 0);
            sw(u32(a1) + 4, 0);
            sw(u32(a0) + 4, 0);
            a1 = sx32(u32(a1) + 8);
            sw(u32(a1), 0);
            a0 = sx32(u32(a0) + 8);
            sw(u32(a0), 0);
            sw(u32(a1) + 4, 0);
            sw(u32(a0) + 4, 0);
            a1 = sx32(u32(a1) + 8);
            a0 = sx32(u32(a0) + 8);
            if(v0 == 0)break;
            if(call.checkpoint(32,0x3bf8c8)){call.left=true;return;}
        }
    }
    at = 0x360000;
    a0 = lw(0x35dde8);   // the scene table
    a1 = s3;
    t9 = lw(u32(a0) + 0x10);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3bf954))return;
L_3bf954:;
    a0 = 0x24;
    a1 = 0;
    sw(u32(s0) + 0x14, u32(s3));
    if(call.guest(0x100ab0,0x3bf964))return;   // operator new
L_3bf964:;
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
        v1 = 0x16f140;
        sb(u32(v0) + 0xe, 0);
        sb(u32(v0) + 0xf, 0);
        sw(u32(v0) + 0x10, 0);
        sw(u32(v0), u32(v1));
        sw(u32(v0) + 0x14, 0);
        sw(u32(v0) + 0x1c, 0);
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0) + 0x20, 0);
    }
    at = 0x360000;
    a0 = lw(0x35dde8);   // the scene table
    a1 = v0;
    t9 = lw(u32(a0) + 0x10);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3bf9dc))return;
L_3bf9dc:;
    at = 0x370000;
    v0 = lw(0x36d880);   // the battle system
    v0 = lw(u32(v0) + 0x68);
    a0 = lw(u32(v0) + 0xb0);
    if(call.direct(0x382a30,0x3bf9f0))return;
L_3bf9f0:;
    a0 = 0x98;
    a1 = 0;
    if(call.guest(0x100ab0,0x3bf9fc))return;   // operator new
L_3bf9fc:;
    s0 = v0;
    a0 = s0;
    if(s0 != 0){
        if(call.direct(0x3d8150,0x3bfa10))return;
    L_3bfa10:;
        s0 = v0;
    }
    at = 0x360000;
    a0 = lw(0x35dde8);   // the scene table
    a1 = s0;
    t9 = lw(u32(a0) + 0x10);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3bfa34))return;
L_3bfa34:;
    a0 = 0x8c;
    a1 = 0;
    sw(u32(s2) + 0xe8, u32(s0));
    if(call.guest(0x100ab0,0x3bfa44))return;   // operator new
L_3bfa44:;
    s0 = v0;
    a0 = s0;
    if(s0 != 0){
        if(call.direct(0x3d50d0,0x3bfa58))return;
    L_3bfa58:;
        s0 = v0;
    }
    at = 0x360000;
    a0 = lw(0x35dde8);   // the scene table
    a1 = s0;
    t9 = lw(u32(a0) + 0x10);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3bfa7c))return;
L_3bfa7c:;
    a0 = 0x43c;
    a1 = 0;
    sw(u32(s2) + 0xe4, u32(s0));
    if(call.guest(0x100ab0,0x3bfa8c))return;   // operator new
L_3bfa8c:;
    s0 = v0;
    a0 = s0;
    if(s0 != 0){
        if(call.direct(0x3929a0,0x3bfaa0))return;
    L_3bfaa0:;
        s0 = v0;
    }
    at = 0x360000;
    a0 = lw(0x35dde8);   // the scene table
    a1 = s0;
    t9 = lw(u32(a0) + 0x10);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3bfac4))return;
L_3bfac4:;
    a0 = 0x450;
    a1 = 0;
    sw(u32(s2) + 0x148, u32(s0));
    if(call.guest(0x100ab0,0x3bfad4))return;   // operator new
L_3bfad4:;
    a0 = v0;
    if(v0 != 0){
        if(call.direct(0x3ad830,0x3bfae4))return;
    L_3bfae4:;
    }
    sw(u32(s2) + 0x150, u32(v0));
    if(call.guest(0x10c740,0x3bfaf0))return;   // operator new (record)
L_3bfaf0:;
    v1 = 0x37;
    a1 = 0;
    bozo::divu(ctx->hi, ctx->lo, u32(v0), u32(v1));
    v0 = ctx->hi;
    a0 = sx32(u32(v0) + 0x14);
    if(call.guest(0x100af0,0x3bfb10))return;   // operator new (list)
L_3bfb10:;
    v1 = 0x66;
    fp = v0;
    sb(u32(v0), u32(v1));
    a0 = s1;
    v1 = 0x75;
    sb(u32(v0) + 1, u32(v1));
    if(call.guest(0x3ae880,0x3bfb2c))return;
L_3bfb2c:;
    at = 0x360000;
    v0 = 0x3c6e0000;
    a2 = lwu(0x35da00);   // the random seed
    a0 = 0x3c6ef35f;
    v0 = 0x43a20000;
    v1 = 0x3f800000;
    v0 = 0x43a28666;
    a1 = 0;
    fu[2] = u32(v0);
    fu[0] = u32(v1);
    v0 = a2 << 6;
    at = 0x360000;
    v0 = v0 + a2;
    v0 = v0 << 6;
    v0 = v0 + a2;
    v0 = v0 << 2;
    v0 = v0 + a2;
    v0 = v0 << 2;
    a2 = v0 + a2;
    v0 = a2 << 2;
    a2 = a2 + v0;
    v0 = a2 << 2;
    v0 = a2 + v0;
    v0 = v0 + a0;
    v0 = v0 << 32;
    v0 = static_cast<uint64_t>(s64(v0) >> 32);
    sw(0x35da00, u32(v0));   // the random seed
    at = 0x360000;
    v0 = lw(0x35da00);   // the random seed
    v0 = v0 << 41;
    v0 = v0 >> 41;
    v0 = v0 | v1;
    sw(u32(sp) + 0xcc, u32(v0));
    fu[1] = lwu(u32(sp) + 0xcc);
    fu[0] = bozo::fsub(ctx, fu[1], fu[0]);
    fu[0] = bozo::fmul(ctx, fu[2], fu[0]);
    fu[0] = bozo::ps2f::toInt(fu[0]);
    v0 = sx32(fu[0]);
    s0 = sx32(u32(v0) + 0x20);
    a0 = s0;
    if(call.guest(0x100af0,0x3bfbd4))return;   // operator new (list)
L_3bfbd4:;
    s6 = v0;
    a2 = s0;
    a0 = s6;
    a1 = 0;
    if(call.guest(0x132e40,0x3bfbe8))return;   // memset
L_3bfbe8:;
    v1 = 1;
    v0 = 2;
    sw(u32(sp) + 0xb8, 0);
    s4 = sx32(u32(sp) + 0xb8);
    sw(u32(sp) + 0xbc, u32(v1));
    s3 = 0;
    sw(u32(sp) + 0xc0, u32(v0));
    s0 = sx32(u32(sp) + 0xbc);
    for(;;){
    L_3bfc08:;
        a0 = 3;
        if(call.guest(0x10c210,0x3bfc10))return;   // random below
    L_3bfc10:;
        v0 = sx32(u32(v0) << 2);
        a1 = lw(u32(s0));
        v0 = sx32(u32(v0) + u32(sp));
        s3 = sx32(u32(s3) + 1);
        a0 = sx32(u32(v0) + 0xb8);
        v1 = lw(u32(a0));
        v0 = s64(s3) < 11ll ? 1u : 0u;
        sw(u32(s0), u32(v1));
        sw(u32(a0), u32(a1));
        if(v0 == 0)break;
        if(call.checkpoint(32,0x3bfc08)){call.left=true;return;}
    }
    s0 = 0;
    for(;;){
    L_3bfc40:;
        a0 = lw(u32(s4));
        v1 = 2;
        v0 = 1;
        if(a0 != v1){
            if(a0 != v0){
                if(a0 != 0){
                    goto L_3bfe70;
                }
                at = 0x360000;
                a0 = lwu(0x35da00);   // the random seed
                v0 = 0x3c6e0000;
                v0 = 0x3c6ef35f;
                a1 = 0;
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
                v0 = v0 & 0xff;
                a0 = sx32(u32(v0) + 0x740);
                if(call.guest(0x100af0,0x3bfccc))return;   // operator new (list)
            L_3bfccc:;
                sw(u32(s1) + 0x244, u32(v0));
                goto L_3bfe70;
            }
            sw(u32(sp) + 0xa4, u32(v0));
            v0 = 3;
            sw(u32(sp) + 0xa8, u32(v1));
            s3 = sx32(u32(sp) + 0xa0);
            sw(u32(sp) + 0xa0, 0);
            sw(u32(sp) + 0xac, u32(v0));
            s5 = 0;
            for(;;){
            L_3bfcf8:;
                a0 = 4;
                if(call.guest(0x10c210,0x3bfd00))return;   // random below
            L_3bfd00:;
                v0 = sx32(u32(v0) << 2);
                a1 = lw(u32(sp) + 0xa0);
                v0 = sx32(u32(v0) + u32(sp));
                s5 = sx32(u32(s5) + 1);
                a0 = sx32(u32(v0) + 0xa0);
                v1 = lw(u32(a0));
                v0 = s64(s5) < 11ll ? 1u : 0u;
                sw(u32(sp) + 0xa0, u32(v1));
                sw(u32(a0), u32(a1));
                if(v0 == 0)break;
                if(call.checkpoint(32,0x3bfcf8)){call.left=true;return;}
            }
            s5 = 0;
            for(;;){
            L_3bfd30:;
                at = 0x360000;
                a0 = lwu(0x35da00);   // the random seed
                v0 = 0x3c6e0000;
                v0 = 0x3c6ef35f;
                a1 = 0;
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
                v0 = v0 & 0xff;
                a0 = sx32(u32(v0) + 0x12f0);
                if(call.guest(0x100af0,0x3bfd94))return;   // operator new (list)
            L_3bfd94:;
                a0 = lw(u32(s3));
                s5 = sx32(u32(s5) + 1);
                v1 = s64(s5) < 4ll ? 1u : 0u;
                a0 = sx32(u32(a0) << 2);
                s3 = sx32(u32(s3) + 4);
                a0 = sx32(u32(s1) + u32(a0));
                sw(u32(a0) + 0x230, u32(v0));
                if(v1 == 0)break;
                if(call.checkpoint(32,0x3bfd30)){call.left=true;return;}
            }
        }else{
            at = 0x360000;
            a2 = lwu(0x35da00);   // the random seed
            v0 = 0x3c6e0000;
            a0 = 0x3c6ef35f;
            v1 = 0x3f800000;
            v0 = 0x435b0000;
            a1 = 0;
            v0 = 0x435b2148;
            fu[2] = u32(v0);
            fu[0] = u32(v1);
            v0 = a2 << 6;
            at = 0x360000;
            v0 = v0 + a2;
            v0 = v0 << 6;
            v0 = v0 + a2;
            v0 = v0 << 2;
            v0 = v0 + a2;
            v0 = v0 << 2;
            a2 = v0 + a2;
            v0 = a2 << 2;
            a2 = a2 + v0;
            v0 = a2 << 2;
            v0 = a2 + v0;
            v0 = v0 + a0;
            v0 = v0 << 32;
            v0 = static_cast<uint64_t>(s64(v0) >> 32);
            sw(0x35da00, u32(v0));   // the random seed
            at = 0x360000;
            v0 = lw(0x35da00);   // the random seed
            v0 = v0 << 41;
            v0 = v0 >> 41;
            v0 = v0 | v1;
            sw(u32(sp) + 0xc8, u32(v0));
            fu[1] = lwu(u32(sp) + 0xc8);
            fu[0] = bozo::fsub(ctx, fu[1], fu[0]);
            fu[0] = bozo::fmul(ctx, fu[2], fu[0]);
            fu[0] = bozo::ps2f::toInt(fu[0]);
            v0 = sx32(fu[0]);
            v0 = sx32(u32(v0) + 0x7fff);
            a0 = sx32(u32(v0) + 0x1781);
            if(call.guest(0x100af0,0x3bfe68))return;   // operator new (list)
        L_3bfe68:;
            sw(u32(s1) + 0x240, u32(v0));
        }
    L_3bfe70:;
        s0 = sx32(u32(s0) + 1);
        v0 = s64(s0) < 3ll ? 1u : 0u;
        s4 = sx32(u32(s4) + 4);
        if(v0 == 0)break;
        if(call.checkpoint(32,0x3bfc40)){call.left=true;return;}
    }
    v1 = lw(u32(s7) + 0x188);
    at = 0x370000;
    a0 = 0x510000;
    v0 = lw(0x36d880);   // the battle system
    a1 = 0;
    a0 = 0x50ea68;
    v1 = lh(u32(v1) + 0x6c);
    sb(u32(v0) + 0x5b, u32(v1));
    sw(u32(s1) + 0x204, u32(v1));
L_3bfea8:;
    v0 = lbu(u32(a0));
    at = 0x370000;
    if(v0 == v1){
        v0 = -129;
        a0 = lw(0x36d880);   // the battle system
        v1 = 0x80;
        a1 = lw(u32(a0) + 0x68);
        a0 = lbu(u32(a1) + 0x1a7);
        v0 = a0 & v0;
        v0 = v0 | v1;
        sb(u32(a1) + 0x1a7, u32(v0));
    }else{
        a1 = sx32(u32(a1) + 1);
        v0 = a1 < 7 ? 1 : 0;
        a0 = sx32(u32(a0) + 1);
        if(v0 != 0){if(call.checkpoint(32,0x3bfea8)){call.left=true;return;} goto L_3bfea8;}
    }
    a0 = s6;
    if(call.guest(0x100b30,0x3bfef0))return;
L_3bfef0:;
    a0 = fp;
    if(call.guest(0x100b30,0x3bfef8))return;
L_3bfef8:;
    a0 = 0x5c;
    a1 = 0;
    if(call.guest(0x100ab0,0x3bff04))return;   // operator new
L_3bff04:;
    a0 = v0;
    if(a0 != 0){
        if(call.direct(0x4f34d0,0x3bff18))return;
    L_3bff18:;
        a0 = v0;
    }
    sw(u32(s1) + 0x24c, u32(a0));
    a0 = lw(u32(s7) + 0x188);
    v1 = 1;
    a0 = lbu(u32(a0) + 0x70);
    a0 = a0 << 58;
    a0 = a0 >> 63;
    at = 0x370000;
    if(a0 == v1){
        v1 = 1;
        a1 = lw(0x36d880);   // the battle system
        a0 = 0x80;
        v1 = -129;
        a2 = lw(u32(a1) + 0x68);
        a1 = lbu(u32(a2) + 0xf9);
        v1 = a1 & v1;
        v1 = v1 | a0;
        sb(u32(a2) + 0xf9, u32(v1));
    }
    v1 = lw(u32(s7) + 0x188);
    s0 = lw(u32(v1) + 0x68);
    v1 = s0 & 1;
    at = 0x370000;
    if(v1 != 0){
        v1 = -9;
        a1 = lw(0x36d880);   // the battle system
        a0 = 8;
        a2 = lw(u32(a1) + 0x68);
        a1 = lbu(u32(a2) + 0x199);
        v1 = a1 & v1;
        v1 = v1 | a0;
        sb(u32(a2) + 0x199, u32(v1));
    }
    v1 = s0 & 0x40;
    at = 0x370000;
    if(v1 == 0){
        v1 = lw(0x36d880);   // the battle system
        t1 = lw(u32(v1) + 0x8c);
        t4 = lw(u32(t1) + 4);
        t0 = sx32(u32(t1) + 0x24);
        v1 = sx32(u32(t1) + 0xd6);
        a3 = sx32(u32(v1) - u32(t0));
        at = 0ll < s64(a3) ? 1u : 0u;
        a2 = 0;
        if(at != 0){
            at = s64(a3) < 9ll ? 1u : 0u;
            a1 = sx32(u32(a3) - 8);
            if(at == 0){
                a0 = 0x30000;
                v1 = 0x260000;
                a0 = 0x343fd;
                v1 = 0x269ec3;
                for(;;){
                L_3bfff0:;
                    t5 = lbu(u32(t0));
                    t4 = bozo::mult(ctx->hi, ctx->lo, u32(t4), u32(a0));
                    t3 = lbu(u32(t0) + 1);
                    a2 = sx32(u32(a2) + 8);
                    t2 = s64(a2) < s64(a1) ? 1u : 0u;
                    t4 = sx32(u32(t4) + u32(v1));
                    t5 = sx32(u32(t5) << 8);
                    t4 = sx32(u32(t4) >> 1);
                    t4 = sx32(u32(t5) + u32(t4));
                    t6 = sx32(u32(t3) << 8);
                    t5 = bozo::mult(ctx->hi, ctx->lo, u32(t4), u32(a0));
                    t0 = sx32(u32(t0) + 2);
                    t3 = lbu(u32(t0) + 1);
                    t5 = sx32(u32(t5) + u32(v1));
                    t4 = lbu(u32(t0));
                    t5 = sx32(u32(t5) >> 1);
                    t5 = sx32(u32(t6) + u32(t5));
                    t5 = bozo::mult(ctx->hi, ctx->lo, u32(t5), u32(a0));
                    t7 = sx32(u32(t3) << 8);
                    t0 = sx32(u32(t0) + 2);
                    t6 = sx32(u32(t4) << 8);
                    t5 = sx32(u32(t5) + u32(v1));
                    t4 = lbu(u32(t0));
                    t3 = lbu(u32(t0) + 1);
                    t5 = sx32(u32(t5) >> 1);
                    t5 = sx32(u32(t6) + u32(t5));
                    t5 = bozo::mult(ctx->hi, ctx->lo, u32(t5), u32(a0));
                    s3 = sx32(u32(t4) << 8);
                    t0 = sx32(u32(t0) + 2);
                    t5 = sx32(u32(t5) + u32(v1));
                    t6 = sx32(u32(t3) << 8);
                    t5 = sx32(u32(t5) >> 1);
                    t5 = sx32(u32(t7) + u32(t5));
                    t4 = lbu(u32(t0));
                    t3 = lbu(u32(t0) + 1);
                    t7 = bozo::mult(ctx->hi, ctx->lo, u32(t5), u32(a0));
                    t5 = sx32(u32(t4) << 8);
                    t4 = sx32(u32(t3) << 8);
                    t0 = sx32(u32(t0) + 2);
                    t3 = sx32(u32(t7) + u32(v1));
                    t3 = sx32(u32(t3) >> 1);
                    t3 = sx32(u32(s3) + u32(t3));
                    t3 = bozo::mult(ctx->hi, ctx->lo, u32(t3), u32(a0));
                    t3 = sx32(u32(t3) + u32(v1));
                    t3 = sx32(u32(t3) >> 1);
                    t3 = sx32(u32(t6) + u32(t3));
                    t3 = bozo::mult(ctx->hi, ctx->lo, u32(t3), u32(a0));
                    t3 = sx32(u32(t3) + u32(v1));
                    t3 = sx32(u32(t3) >> 1);
                    t3 = sx32(u32(t5) + u32(t3));
                    t3 = bozo::mult(ctx->hi, ctx->lo, u32(t3), u32(a0));
                    t3 = sx32(u32(t3) + u32(v1));
                    t3 = sx32(u32(t3) >> 1);
                    t4 = sx32(u32(t4) + u32(t3));
                    if(t2 == 0)break;
                    if(call.checkpoint(32,0x3bfff0)){call.left=true;return;}
                }
            }
            at = s64(a2) < s64(a3) ? 1u : 0u;
            a0 = 0x30000;
            if(at == 0) goto L_3c0110;
            v1 = 0x260000;
            t2 = 0x343fd;
            a1 = 0x269ec3;
            for(;;){
            L_3c00e8:;
                t3 = lbu(u32(t0));
                a0 = bozo::mult(ctx->hi, ctx->lo, u32(t4), u32(t2));
                a2 = sx32(u32(a2) + 1);
                v1 = s64(a2) < s64(a3) ? 1u : 0u;
                a0 = sx32(u32(a0) + u32(a1));
                t3 = sx32(u32(t3) << 8);
                a0 = sx32(u32(a0) >> 1);
                t4 = sx32(u32(t3) + u32(a0));
                t0 = sx32(u32(t0) + 1);
                if(v1 == 0)break;
                if(call.checkpoint(32,0x3c00e8)){call.left=true;return;}
            }
        }
    L_3c0110:;
        v1 = lw(u32(t1) + 0x18);
        {const bool c=t4 == v1; v1 = 0;
            if(!c){
            }else{
                v1 = lbu(u32(t1) + 0x7b);
                v1 = v1 << 56;
                v1 = v1 >> 63;
                v1 = v1 ^ 1;
                v1 = 0 < v1 ? 1 : 0;
            }
        }
        if(v1 == 0) goto L_3c0188;
        v0 = 0x10000;
        a0 = 0x192b1;
        if(call.guest(0x10c210,0x3c014c))return;   // random below
    L_3c014c:;
        at = 0xf583;
        at = v0 < at ? 1 : 0;
        if(at == 0) goto L_3c0188;
    }
    at = 0x370000;
    a1 = lw(0x36d880);   // the battle system
    v1 = -5;
    a0 = 4;
    a2 = lw(u32(a1) + 0x68);
    a1 = lbu(u32(a2) + 0x199);
    v1 = a1 & v1;
    v1 = v1 | a0;
    sb(u32(a2) + 0x199, u32(v1));
L_3c0188:;
    v1 = s0 & 0x20;
    at = 0x370000;
    if(v1 == 0){
        v1 = lw(0x36d880);   // the battle system
        v1 = lw(u32(v1) + 0x8c);
        if (!call.native(0x3c019c)) { v1 = lbu(u32(v1) + 8); }
        v1 = v1 << 62;
        v1 = v1 >> 63;
        a0 = 0xc79a;
        if(v1 == 0) goto L_3c01f0;
        if(call.guest(0x10c210,0x3c01b8))return;   // random below
    L_3c01b8:;
        at = v0 < 0x7878 ? 1 : 0;
        if(at == 0) goto L_3c01f0;
    }
    at = 0x370000;
    a1 = lw(0x36d880);   // the battle system
    v1 = -17;
    a0 = 0x10;
    a2 = lw(u32(a1) + 0x68);
    a1 = lbu(u32(a2) + 0x199);
    v1 = a1 & v1;
    v1 = v1 | a0;
    sb(u32(a2) + 0x199, u32(v1));
L_3c01f0:;
    at = 0x370000;
    a1 = lw(0x36d880);   // the battle system
    v1 = lw(u32(a1) + 0xf4);
    a0 = lbu(u32(v1) + 0x149);
    a0 = a0 & 1;
    a0 = 0 < a0 ? 1 : 0;
    if(a0 != 0){
        t1 = lw(u32(a1) + 0x68);
        a2 = -2;
        a3 = 1;
        at = 0x370000;
        a0 = -9;
        t0 = lbu(u32(t1) + 0x198);
        a1 = 8;
        a2 = t0 & a2;
        a2 = a2 | a3;
        sb(u32(t1) + 0x198, u32(a2));
        a2 = lw(0x36d880);   // the battle system
        a3 = lw(u32(a2) + 0x68);
        a2 = lbu(u32(a3) + 0x199);
        a0 = a2 & a0;
        a0 = a0 | a1;
        sb(u32(a3) + 0x199, u32(a0));
    }
    a0 = lbu(u32(v1) + 0x3b);
    a0 = a0 & 0x80;
    a0 = 0 < a0 ? 1 : 0;
    at = 0x370000;
    if(a0 != 0){
        a0 = -129;
        a2 = lw(0x36d880);   // the battle system
        a1 = 0x80;
        a3 = lw(u32(a2) + 0x68);
        a2 = lbu(u32(a3) + 0x19b);
        a0 = a2 & a0;
        a0 = a0 | a1;
        sb(u32(a3) + 0x19b, u32(a0));
    }
    a0 = lbu(u32(v1) + 0x149);
    a0 = a0 & 2;
    a0 = 0 < a0 ? 1 : 0;
    at = 0x370000;
    if(a0 != 0){
        a0 = -2;
        a2 = lw(0x36d880);   // the battle system
        a1 = 1;
        a3 = lw(u32(a2) + 0x68);
        a2 = lbu(u32(a3) + 0x19c);
        a0 = a2 & a0;
        a0 = a0 | a1;
        sb(u32(a3) + 0x19c, u32(a0));
    }
    a0 = lbu(u32(v1) + 0x149);
    a0 = a0 & 4;
    a0 = 0 < a0 ? 1 : 0;
    at = 0x370000;
    if(a0 != 0){
        a0 = -3;
        a2 = lw(0x36d880);   // the battle system
        a1 = 2;
        a3 = lw(u32(a2) + 0x68);
        a2 = lbu(u32(a3) + 0x19d);
        a0 = a2 & a0;
        a0 = a0 | a1;
        sb(u32(a3) + 0x19d, u32(a0));
    }
    v1 = lbu(u32(v1) + 0x149);
    v1 = v1 & 0x10;
    v1 = 0 < v1 ? 1 : 0;
    at = 0x370000;
    if(v1 != 0){
        v1 = -3;
        a1 = lw(0x36d880);   // the battle system
        a0 = 2;
        a2 = lw(u32(a1) + 0x68);
        a1 = lbu(u32(a2) + 0x19f);
        v1 = a1 & v1;
        v1 = v1 | a0;
        sb(u32(a2) + 0x19f, u32(v1));
    }
    at = 0x370000;
    a0 = lw(0x36d880);   // the battle system
    v1 = 0x11;
    a0 = lw(u32(a0) + 0x68);
    a0 = lw(u32(a0) + 0x14c);
    a0 = lw(u32(a0) + 0x188);
    a1 = lhu(u32(a0) + 0x70);
    a0 = lbu(u32(a0) + 0x70);
    a1 = a1 << 48;
    t2 = a1 >> 54;
    a0 = a0 & 0x1f;
    t1 = sx32(u32(a0) + 1);
    if(t2 == v1){
        t0 = 1;
        if(t1 != t0) goto L_3c03a8;
        a3 = lbu(u32(s2) + 0x19f);
        a1 = -2;
        a2 = 1;
        v1 = -9;
        a0 = 8;
        a1 = a3 & a1;
        a1 = a1 | a2;
        sb(u32(s2) + 0x19f, u32(a1));
        a1 = lbu(u32(s2) + 0x19d);
        v1 = a1 & v1;
        v1 = v1 | a0;
        sb(u32(s2) + 0x19d, u32(v1));
        sb(u32(s1) + 0x4e8, u32(t0));
        goto L_3c03b0;
    }
L_3c03a8:;
    v1 = 2;
    sb(u32(s1) + 0x4e8, u32(v1));
L_3c03b0:;
    v1 = t2 & 0xff;
    t0 = sx32(u32(v1) << 12);
    at = 0x370000;
    v1 = t1 & 0x7f;
    a1 = -8129;
    t1 = lw(0x36d880);   // the battle system
    a2 = sx32(u32(v1) << 6);
    v1 = 0xfffffffffff00000ull;
    a0 = 0x40;
    a3 = 0xfffffffffff00fffull;
    v1 = -65;
    t2 = lw(u32(t1) + 0x68);
    at = 0x370000;
    t1 = lw(u32(t2) + 0x1a4);
    a3 = t1 & a3;
    a3 = a3 | t0;
    sw(u32(t2) + 0x1a4, u32(a3));
    a3 = lw(0x36d880);   // the battle system
    t0 = lw(u32(a3) + 0x68);
    at = 0x370000;
    a3 = lhu(u32(t0) + 0x1a6);
    a1 = a3 & a1;
    a1 = a1 | a2;
    sh(u32(t0) + 0x1a6, u32(a1));
    a1 = lw(0x36d880);   // the battle system
    a2 = lw(u32(a1) + 0x68);
    a1 = lbu(u32(a2) + 0x19f);
    v1 = a1 & v1;
    v1 = v1 | a0;
    sb(u32(a2) + 0x19f, u32(v1));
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
    sp = sx32(u32(sp) + 0xd0);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_4f6c30[]={
    {0x4f6c6c,0x3cdee0,true},
    {0x4f6ca8,0x132e40},
    {0x4f6ccc,0x100ab0},
    {0x4f6cdc,0x2e9520},
    {0x4f6d08,0x2f0d60},
    {0x4f6d50,0x2f06c0},
    {0x4f6dc0,0x2ec960},
    {0x4f6dd0,0x100ab0},
    {0x4f6de0,0x2e9520},
    {0x4f6e0c,0x2f0d60},
    {0x4f6e58,0x2f06c0},
    {0x4f6ec8,0x2ec960},
    {0x4f6ed0,0x2ef860},
    {0x4f6ee8,0x100ab0},
    {0x4f6ef8,0x2e9520},
    {0x4f6f5c,0x2eef60},
    {0x4f6ff0,0x2ec960},
    {0x4f7010,0},
    {0x4f7034,0x100ab0},
    {0x4f7044,0x2e9520},
    {0x4f7070,0x2f0d60},
    {0x4f709c,0x2f06c0},
    {0x4f7110,0x2ec960},
    {0x4f7120,0x100ab0},
    {0x4f7130,0x2e9520},
    {0x4f715c,0x2f0d60},
    {0x4f7198,0x2f06c0},
    {0x4f720c,0x2ec960},
    {0x4f724c,0x100af0},
    {0x4f7264,0x145100},
    {0x4f7278,0x4303e0,true},
    {0x4f7284,0x3cd8d0,true},
    {0x4f7290,0x4f68b0,true},
};
}
// mod028::fn_4f6c30 (mod028 4f6c30): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x4f6c30,"mod028::fn_4f6c30",0x27bdff60u,kSites_4f6c30)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x4f6c30:break;
    case 0x4f6c6c:goto L_4f6c6c;
    case 0x4f6ca8:goto L_4f6ca8;
    case 0x4f6ccc:goto L_4f6ccc;
    case 0x4f6cdc:goto L_4f6cdc;
    case 0x4f6d08:goto L_4f6d08;
    case 0x4f6d50:goto L_4f6d50;
    case 0x4f6dc0:goto L_4f6dc0;
    case 0x4f6dd0:goto L_4f6dd0;
    case 0x4f6de0:goto L_4f6de0;
    case 0x4f6e0c:goto L_4f6e0c;
    case 0x4f6e58:goto L_4f6e58;
    case 0x4f6ec8:goto L_4f6ec8;
    case 0x4f6ed0:goto L_4f6ed0;
    case 0x4f6ee8:goto L_4f6ee8;
    case 0x4f6ef8:goto L_4f6ef8;
    case 0x4f6f5c:goto L_4f6f5c;
    case 0x4f6ff0:goto L_4f6ff0;
    case 0x4f7010:goto L_4f7010;
    case 0x4f7034:goto L_4f7034;
    case 0x4f7044:goto L_4f7044;
    case 0x4f7070:goto L_4f7070;
    case 0x4f709c:goto L_4f709c;
    case 0x4f7110:goto L_4f7110;
    case 0x4f7120:goto L_4f7120;
    case 0x4f7130:goto L_4f7130;
    case 0x4f715c:goto L_4f715c;
    case 0x4f7198:goto L_4f7198;
    case 0x4f720c:goto L_4f720c;
    case 0x4f724c:goto L_4f724c;
    case 0x4f7264:goto L_4f7264;
    case 0x4f7278:goto L_4f7278;
    case 0x4f7284:goto L_4f7284;
    case 0x4f7290:goto L_4f7290;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0xa0);
    sd(u32(sp) + 0x90, ra);
    call.save128(u32(sp) + 0x80, 23);
    call.save128(u32(sp) + 0x70, 22);
    call.save128(u32(sp) + 0x60, 21);
    call.save128(u32(sp) + 0x50, 20);
    s5 = a0;
    call.save128(u32(sp) + 0x40, 19);
    call.save128(u32(sp) + 0x30, 18);
    call.save128(u32(sp) + 0x20, 17);
    call.save128(u32(sp) + 0x10, 16);
    sw(u32(sp) + 8, fu[22]);
    sw(u32(sp) + 4, fu[21]);
    sw(u32(sp), fu[20]);
    if(call.direct(0x3cdee0,0x4f6c6c))return;
L_4f6c6c:;
    v0 = 0x170000;
    v1 = 0x170000;
    v0 = 0x175550;
    v1 = 0x1755d4;
    sw(u32(s5), u32(v0));
    a0 = sx32(u32(s5) + 0x110);
    v0 = 1;
    sw(u32(s5) + 0xc0, u32(v1));
    sb(u32(s5) + 0x65, u32(v0));
    a1 = 0;
    sb(u32(s5) + 0xba, u32(v0));
    a2 = 4;
    sb(u32(s5) + 0x18c, 0);
    sw(u32(s5) + 0x184, 0);
    if(call.guest(0x132e40,0x4f6ca8))return;   // memset
L_4f6ca8:;
    at = 0x370000;
    a0 = 0x11c;
    v0 = lw(0x36d880);   // the battle system
    a1 = 0;
    v0 = lw(u32(v0) + 0x68);
    s4 = lw(u32(v0) + 0x140);
    s0 = lw(u32(v0) + 0x9c);
    s3 = sx32(u32(s4) + 0x40);
    if(call.guest(0x100ab0,0x4f6ccc))return;   // operator new
L_4f6ccc:;
    s1 = v0;
    if(v0 != 0){
        a0 = s1;
        if(call.guest(0x2e9520,0x4f6cdc))return;
    L_4f6cdc:;
        v1 = 0x160000;
        v0 = 3;
        fu[12] = 0;
        v1 = 0x15a450;
        sw(u32(s1), u32(v1));
        a0 = s1;
        sb(u32(s1) + 0x38, u32(v0));
        fu[13] = fu[12];
        fu[14] = fu[12];
        fu[15] = fu[12];
        if(call.guest(0x2f0d60,0x4f6d08))return;
    }
L_4f6d08:;
    v0 = 0x42200000;
    fu[3] = u32(v0);
    at = 0x370000;
    fu[2] = lwu(u32(s3));
    a0 = s1;
    v0 = 0x43cf0000;
    a1 = s0;
    v1 = 0x43cf8000;
    v0 = lw(0x36d880);   // the battle system
    fu[14] = 0;
    fu[1] = lwu(u32(s3) + 4);
    fu[0] = u32(v1);
    fu[12] = bozo::fsub(ctx, fu[3], fu[2]);
    v0 = lbu(u32(v0) + 0x5b);
    fu[13] = bozo::fsub(ctx, fu[0], fu[1]);
    fu[15] = fu[14];
    a2 = sx32(u32(v0) + 0x36af);
    if(call.guest(0x2f06c0,0x4f6d50))return;
L_4f6d50:;
    if(v0 != 0){
        fu[2] = lwu(u32(s3) + 8);
        v0 = 0x4b7f0000;
        v1 = 0x4b7ffed3;
        a3 = 0x3f400000;
        fu[1] = u32(v1);
        v0 = 0x41200000;
        fu[0] = u32(v0);
        a0 = s4;
        a1 = s1;
        v0 = 0x3f4a0000;
        fu[1] = bozo::fsub(ctx, fu[1], fu[2]);
        a2 = 0x3f4aaaab;
        v0 = 0xffffffff805f0000ull;
        v1 = 0xffffffff805f453eull;
        v0 = 1;
        fu[0] = bozo::fadd(ctx, fu[0], fu[1]);
        fu[0] = bozo::ps2f::toInt(fu[0]);
        t0 = sx32(fu[0]);
        sw(u32(s1) + 0x2c, u32(t0));
        sb(u32(s1) + 0x3f, 0);
        sw(u32(s1) + 0x108, u32(a3));
        sw(u32(s1) + 0x10c, u32(a2));
        sw(u32(s1) + 0x94, u32(v1));
        sb(u32(s1) + 0x3c, u32(v0));
        if(call.guest(0x2ec960,0x4f6dc0))return;
    }
L_4f6dc0:;
    a0 = 0x11c;
    a1 = 0;
    sw(u32(s5) + 0x114, u32(s1));
    if(call.guest(0x100ab0,0x4f6dd0))return;   // operator new
L_4f6dd0:;
    s1 = v0;
    if(v0 != 0){
        a0 = s1;
        if(call.guest(0x2e9520,0x4f6de0))return;
    L_4f6de0:;
        v1 = 0x160000;
        v0 = 3;
        fu[12] = 0;
        v1 = 0x15a450;
        sw(u32(s1), u32(v1));
        a0 = s1;
        sb(u32(s1) + 0x38, u32(v0));
        fu[13] = fu[12];
        fu[14] = fu[12];
        fu[15] = fu[12];
        if(call.guest(0x2f0d60,0x4f6e0c))return;
    L_4f6e0c:;
    }
    v0 = 0x43f10000;
    fu[3] = u32(v0);
    a1 = s0;
    fu[2] = lwu(u32(s3));
    a0 = s1;
    v0 = 0x43cf0000;
    a2 = 0x7d5;
    v0 = 0x43cf8000;
    fu[1] = lwu(u32(s3) + 4);
    fu[0] = u32(v0);
    fu[20] = 0;
    fu[22] = bozo::fsub(ctx, fu[3], fu[2]);
    fu[21] = bozo::fsub(ctx, fu[0], fu[1]);
    fu[14] = fu[20];
    fu[15] = fu[20];
    fu[12] = fu[22];
    fu[13] = fu[21];
    if(call.guest(0x2f06c0,0x4f6e58))return;
L_4f6e58:;
    if(v0 != 0){
        fu[2] = lwu(u32(s3) + 8);
        v0 = 0x4b7f0000;
        v1 = 0x4b7ffed3;
        a3 = 0x3f400000;
        fu[1] = u32(v1);
        v0 = 0x41200000;
        fu[0] = u32(v0);
        a0 = s4;
        a1 = s1;
        v0 = 0x3f4a0000;
        fu[1] = bozo::fsub(ctx, fu[1], fu[2]);
        a2 = 0x3f4aaaab;
        v0 = 0xffffffff805f0000ull;
        v1 = 0xffffffff805f453eull;
        v0 = 1;
        fu[0] = bozo::fadd(ctx, fu[0], fu[1]);
        fu[0] = bozo::ps2f::toInt(fu[0]);
        t0 = sx32(fu[0]);
        sw(u32(s1) + 0x2c, u32(t0));
        sb(u32(s1) + 0x3f, 0);
        sw(u32(s1) + 0x108, u32(a3));
        sw(u32(s1) + 0x10c, u32(a2));
        sw(u32(s1) + 0x94, u32(v1));
        sb(u32(s1) + 0x3c, u32(v0));
        if(call.guest(0x2ec960,0x4f6ec8))return;
    L_4f6ec8:;
        a0 = s1;
        if(call.guest(0x2ef860,0x4f6ed0))return;
    L_4f6ed0:;
        fu[20] = lwu(u32(v0) + 8);
    }
    a0 = 0x118;
    a1 = 0;
    sw(u32(s5) + 0x118, u32(s1));
    if(call.guest(0x100ab0,0x4f6ee8))return;   // operator new
L_4f6ee8:;
    s0 = v0;
    if(v0 != 0){
        a0 = s0;
        if(call.guest(0x2e9520,0x4f6ef8))return;
    L_4f6ef8:;
        v1 = 0x160000;
        v0 = 2;
        v1 = 0x15a350;
        sw(u32(s0), u32(v1));
        sb(u32(s0) + 0x38, u32(v0));
    }
    at = 0x370000;
    v0 = lw(0x36d880);   // the battle system
    v0 = lw(u32(v0) + 0xf4);
    s1 = lw(u32(v0) + 0x19c);
    if(s64(s1) < 0){
        s1 = 0;
    }
    v0 = 0x7fff0000;
    fu[12] = 0;
    a0 = s0;
    a1 = 0x7fffffff;
    a2 = 0;
    fu[13] = fu[12];
    a3 = 0;
    fu[14] = fu[12];
    t0 = 0;
    fu[15] = fu[12];
    if(call.guest(0x2eef60,0x4f6f5c))return;
L_4f6f5c:;
    fu[0] = bozo::fadd(ctx, fu[22], fu[20]);
    if(v0 != 0){
        v0 = 0x4b7f0000;
        a1 = 0x4b7ffed3;
        v1 = 0xffffffff805f0000ull;
        t1 = 1;
        a0 = 0x41200000;
        a3 = 0x420c0000;
        v0 = 0x3f6a0000;
        sw(u32(s0) + 0x18, fu[0]);
        a2 = 0xffffffff805f453eull;
        sw(u32(s0) + 0x1c, fu[21]);
        v1 = 0x3f6aaaab;
        sb(u32(s0) + 0x3c, u32(t1));
        fu[1] = u32(a1);
        sw(u32(s0) + 0x10c, u32(s1));
        fu[0] = u32(a0);
        sb(u32(s0) + 0x3c, u32(t1));
        v0 = 0x3f550000;
        fu[2] = lwu(u32(s3) + 8);
        v0 = 0x3f555555;
        a0 = s4;
        a1 = s0;
        fu[1] = bozo::fsub(ctx, fu[1], fu[2]);
        fu[0] = bozo::fadd(ctx, fu[0], fu[1]);
        fu[0] = bozo::ps2f::toInt(fu[0]);
        t0 = sx32(fu[0]);
        sw(u32(s0) + 0x2c, u32(t0));
        sw(u32(s0) + 0x20, u32(a3));
        sb(u32(s0) + 0x3c, u32(t1));
        sw(u32(s0) + 0x98, u32(t1));
        sw(u32(s0) + 0x94, u32(a2));
        sb(u32(s0) + 0x3c, u32(t1));
        sw(u32(s0) + 0x104, u32(v1));
        sw(u32(s0) + 0x108, u32(v0));
        if(call.guest(0x2ec960,0x4f6ff0))return;
    }
L_4f6ff0:;
    v0 = 0x43020000;
    sw(u32(s5) + 0x11c, u32(s0));
    s7 = 0x510000;
    fu[20] = u32(v0);
    s2 = sx32(u32(s5) + 0x120);
    s1 = sx32(u32(s5) + 0x150);
    s0 = 0;
    s7 = 0x513b60;
    for(;;){
    L_4f7010:;
        a0 = 0x11c;
        fu[3] = lwu(u32(s7));
        a1 = 0;
        fu[2] = lwu(u32(s3));
        fu[1] = lwu(u32(s7) + 4);
        fu[0] = lwu(u32(s3) + 4);
        fu[22] = bozo::fsub(ctx, fu[3], fu[2]);
        fu[21] = bozo::fsub(ctx, fu[1], fu[0]);
        if(call.guest(0x100ab0,0x4f7034))return;   // operator new
    L_4f7034:;
        s6 = v0;
        if(v0 != 0){
            a0 = s6;
            if(call.guest(0x2e9520,0x4f7044))return;
        L_4f7044:;
            v1 = 0x160000;
            v0 = 3;
            fu[12] = 0;
            v1 = 0x15a450;
            sw(u32(s6), u32(v1));
            a0 = s6;
            sb(u32(s6) + 0x38, u32(v0));
            fu[13] = fu[12];
            fu[14] = fu[12];
            fu[15] = fu[12];
            if(call.guest(0x2f0d60,0x4f7070))return;
        }
    L_4f7070:;
        at = 0x370000;
        v0 = lw(0x36d880);   // the battle system
        fu[14] = 0;
        a2 = sx32(u32(s0) + 0x7d6);
        a0 = s6;
        fu[12] = fu[22];
        fu[15] = fu[14];
        v0 = lw(u32(v0) + 0x68);
        a1 = lw(u32(v0) + 0x9c);
        fu[13] = fu[21];
        if(call.guest(0x2f06c0,0x4f709c))return;
    L_4f709c:;
        if(v0 != 0){
            fu[2] = lwu(u32(s3) + 8);
            v0 = 0x4b7f0000;
            v1 = 0x4b7ffed3;
            a2 = 1;
            fu[1] = u32(v1);
            v0 = 0x40a00000;
            fu[0] = u32(v0);
            a0 = s4;
            v1 = 0x42000000;
            a1 = s6;
            v0 = 2;
            fu[1] = bozo::fsub(ctx, fu[1], fu[2]);
            fu[0] = bozo::fadd(ctx, fu[0], fu[1]);
            fu[0] = bozo::ps2f::toInt(fu[0]);
            a3 = sx32(fu[0]);
            sw(u32(s6) + 0x2c, u32(a3));
            sb(u32(s6) + 0x3f, 0);
            sw(u32(s6) + 0x20, fu[20]);
            sb(u32(s6) + 0x3c, u32(a2));
            sw(u32(s6) + 0x24, u32(v1));
            sb(u32(s6) + 0x3c, u32(a2));
            sw(u32(s6) + 0x98, u32(v0));
            sb(u32(s6) + 0x3c, u32(a2));
            sw(u32(s6) + 0x9c, u32(a2));
            sb(u32(s6) + 0x3c, u32(a2));
            if(call.guest(0x2ec960,0x4f7110))return;
        }
    L_4f7110:;
        a0 = 0x11c;
        a1 = 0;
        sw(u32(s2), u32(s6));
        if(call.guest(0x100ab0,0x4f7120))return;   // operator new
    L_4f7120:;
        s6 = v0;
        if(v0 != 0){
            a0 = s6;
            if(call.guest(0x2e9520,0x4f7130))return;
        L_4f7130:;
            v1 = 0x160000;
            v0 = 3;
            fu[12] = 0;
            v1 = 0x15a450;
            sw(u32(s6), u32(v1));
            a0 = s6;
            sb(u32(s6) + 0x38, u32(v0));
            fu[13] = fu[12];
            fu[14] = fu[12];
            fu[15] = fu[12];
            if(call.guest(0x2f0d60,0x4f715c))return;
        L_4f715c:;
        }
        at = 0x370000;
        v0 = lw(0x36d880);   // the battle system
        v1 = 0x41400000;
        fu[14] = 0;
        a2 = sx32(u32(s0) + 0x7e2);
        fu[1] = bozo::fadd(ctx, fu[22], fu[20]);
        a0 = s6;
        v0 = lw(u32(v0) + 0x68);
        fu[0] = u32(v1);
        fu[13] = fu[21];
        fu[12] = bozo::fadd(ctx, fu[0], fu[1]);
        a1 = lw(u32(v0) + 0x9c);
        fu[15] = fu[14];
        if(call.guest(0x2f06c0,0x4f7198))return;
    L_4f7198:;
        if(v0 != 0){
            fu[2] = lwu(u32(s3) + 8);
            v0 = 0x4b7f0000;
            v1 = 0x4b7ffed3;
            a3 = 0x3f400000;
            fu[1] = u32(v1);
            v0 = 0x40a00000;
            fu[0] = u32(v0);
            a0 = s4;
            v1 = 0x42000000;
            a1 = s6;
            v0 = 0x3f4a0000;
            fu[1] = bozo::fsub(ctx, fu[1], fu[2]);
            a2 = 0x3f4aaaab;
            v0 = 1;
            fu[0] = bozo::fadd(ctx, fu[0], fu[1]);
            fu[0] = bozo::ps2f::toInt(fu[0]);
            t0 = sx32(fu[0]);
            sw(u32(s6) + 0x2c, u32(t0));
            sb(u32(s6) + 0x3f, 0);
            sw(u32(s6) + 0x108, u32(a3));
            sw(u32(s6) + 0x10c, u32(a2));
            sw(u32(s6) + 0x24, u32(v1));
            sb(u32(s6) + 0x3c, u32(v0));
            sw(u32(s6) + 0x9c, u32(v0));
            sb(u32(s6) + 0x3c, u32(v0));
            if(call.guest(0x2ec960,0x4f720c))return;
        L_4f720c:;
        }
        v0 = 5;
        sw(u32(s1), u32(s6));
        if(s0 == v0){
            v0 = 0x425c0000;
            fu[20] = u32(v0);
        }
        s0 = sx32(u32(s0) + 1);
        v0 = s64(s0) < 12ll ? 1u : 0u;
        s7 = sx32(u32(s7) + 8);
        s2 = sx32(u32(s2) + 4);
        s1 = sx32(u32(s1) + 4);
        if(v0 == 0)break;
        if(call.checkpoint(32,0x4f7010)){call.left=true;return;}
    }
    a0 = 0x18;
    a1 = 0;
    if(call.guest(0x100af0,0x4f724c))return;   // operator new (list)
L_4f724c:;
    a0 = v0;
    a1 = 0;
    a2 = 0;
    a3 = 8;
    t0 = 1;
    if(call.guest(0x145100,0x4f7264))return;   // List::init
L_4f7264:;
    sw(u32(s5) + 0x180, u32(v0));
    a0 = s5;
    a1 = 0x64;
    sb(u32(s5) + 0x18d, 0);
    if(call.direct(0x4303e0,0x4f7278))return;
L_4f7278:;
    a0 = s5;
    a1 = 1;
    if(call.direct(0x3cd8d0,0x4f7284))return;
L_4f7284:;
    fu[12] = 0;
    a0 = s5;
    if(call.direct(0x4f68b0,0x4f7290))return;
L_4f7290:;
    v0 = s5;
    ra = ld(u32(sp) + 0x90);
    call.load128(u32(sp) + 0x80, 23);
    fu[22] = lwu(u32(sp) + 8);
    call.load128(u32(sp) + 0x70, 22);
    fu[21] = lwu(u32(sp) + 4);
    call.load128(u32(sp) + 0x60, 21);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x50, 20);
    call.load128(u32(sp) + 0x40, 19);
    call.load128(u32(sp) + 0x30, 18);
    call.load128(u32(sp) + 0x20, 17);
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0xa0);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_51ae20[]={
    {0x51ae34,0x434930},
    {0x51ae48,0},
};
}
// mod036::fn_51ae20 (mod036 51ae20): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE_GUARD_AT(0x51ae20,"mod036::fn_51ae20",0xc,0x0c10d24cu,kSites_51ae20)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x51ae20:break;
    case 0x51ae34:goto L_51ae34;
    case 0x51ae48:goto L_51ae48;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    s0 = a0;
    if(call.guest(0x434930,0x51ae34))return;
L_51ae34:;
    a2 = sx32(u32(s0) + 0x1f0);
    a3 = 1;
    a1 = 0;
    a0 = 1;
    for(;;){
    L_51ae48:;
        v1 = sx32(u32(a0) << (u32(a1) & 31));
        v1 = v1 & 3;
        if(v1 != 0){
            v1 = lw(u32(a2) + 0x20);
            at = 0ll < s64(v1) ? 1u : 0u;
            if(at == 0) goto L_51ae70;
            a3 = 0;
            goto L_51ae80;
        }
    L_51ae70:;
        a1 = sx32(u32(a1) + 1);
        v1 = s64(a1) < 8ll ? 1u : 0u;
        a2 = sx32(u32(a2) + 0x70);
        if(v1 == 0)break;
        if(call.checkpoint(32,0x51ae48)){call.left=true;return;}
    }
L_51ae80:;
    at = 0x370000;
    if(a3 != 0){
        v1 = lw(0x36d880);   // the battle system
        if(v1 == 0) goto L_51aee8;
        v1 = lw(u32(v1) + 0x68);
        a0 = lbu(u32(v1) + 0x19c);
        a2 = sx32(u32(v1) + 0x19c);
        v1 = a0 << 56;
        v1 = v1 >> 61;
        if(v1 != 0) goto L_51aee8;
        v1 = -225;
        a1 = 0x20;
        a0 = a0 & v1;
        at = 0x370000;
        a0 = a0 | a1;
        v1 = -9;
        sb(u32(a2), u32(a0));
        a0 = lw(0x36d880);   // the battle system
        a1 = lw(u32(a0) + 0xf4);
        a0 = lbu(u32(a1) + 0x149);
        v1 = a0 & v1;
        v1 = v1 | 8;
        sb(u32(a1) + 0x149, u32(v1));
    }
L_51aee8:;
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}
