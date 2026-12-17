// Lifted by tools/vp2_decomp_lift.py: drafts, the generated code statement for statement.
#include "decomp/lifted.h"

using vp2s::decomp::lookUpBlock;

namespace vp2s::decomp {
void linkLiftedEvents(){}
}

namespace {
constexpr vp2s::decomp::Site kSites_39fd50[]={
    {0x39fd78,0x3ed500},
};
}
// mod003::fn_39fd50 (mod003 39fd50): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x39fd50,"mod003::fn_39fd50",0x27bdfff0u,kSites_39fd50)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x39fd50:break;
    case 0x39fd78:goto L_39fd78;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    sd(u32(sp), ra);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(u32(a0) + 0x604);
    v1 = lw(u32(v1));
    a2 = lw(u32(v0));
    a1 = sx32(u32(v1) + 0x5000);
    if(call.guest(0x3ed500,0x39fd78))return;   // Script::setVariable
L_39fd78:;
    ra = ld(u32(sp));
    v0 = 1;
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_39fd90[]={
    {0x39fdb8,0x3ed6a0},
};
}
// mod003::fn_39fd90 (mod003 39fd90): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x39fd90,"mod003::fn_39fd90",0x27bdffd0u,kSites_39fd90)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x39fd90:break;
    case 0x39fdb8:goto L_39fdb8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    s1 = a0;
    v0 = lw(u32(a0) + 0x604);
    s0 = lw(u32(v0));
    v0 = s0 & 0xffff;
    a1 = sx32(u32(v0) + 0x5000);
    if(call.guest(0x3ed6a0,0x39fdb8))return;   // Script::value
L_39fdb8:;
    v1 = 0x40000;
    v1 = s0 & v1;
    if(v1 != 0){
        v0 = 0 < v0 ? 1 : 0;
        v0 = v0 ^ 1;
        v0 = v0 & 0xff;
    }
    v1 = 0x30000;
    a0 = s0 & v1;
    v1 = 0x20000;
    {const bool c=a0 == v1; v1 = 0x10000;
        if(!c){
            if(a0 != v1){
                if(a0 != 0){
                    goto L_39fe30;
                }
                sw(u32(s1) + 0x424, u32(v0));
                goto L_39fe30;
            }
            v1 = lw(u32(s1) + 0x424);
            v0 = v1 & v0;
            sw(u32(s1) + 0x424, u32(v0));
        }else{
            v1 = lw(u32(s1) + 0x424);
            v0 = v1 | v0;
            sw(u32(s1) + 0x424, u32(v0));
        }
    }
L_39fe30:;
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    v0 = 1;
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

// mod003::fn_39fe50 (mod003 39fe50): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x39fe50,"mod003::fn_39fe50",leaf,v0,0x3c010049u)
{
    VP2S_LIFTED_NAMES;
    at = 0x490000;
    v1 = lw(u32(a0) + 0x604);
    a2 = lw(0x48e048);   // the field manager
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    at = a1 < 6 ? 1 : 0;
    v0 = lw(u32(v1));
    a3 = sx32(u32(a2) + 0xb0);
    sh(u32(a2) + 0xb2, u32(v0));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(a2) + 0xc0, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(a2) + 0xc4, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(a2) + 0xc8, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(u32(v1));
    { const bool c = at != 0; sh(u32(a2) + 0xb4, u32(v0)); if (c) { call.runOn(0x39fee8); return; } }
    v0 = lw(u32(a0) + 0x604);
    v0 = lw(u32(v0));
    sh(u32(a3) + 6, u32(v0)); call.runOn(0x39fef0); return;
    call.runOn(0x39fee8);
}

// mod003::fn_39ff00 (mod003 39ff00): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x39ff00,"mod003::fn_39ff00",leaf,v0,0x8c830604u)
{
    VP2S_LIFTED_NAMES;
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(u32(a0) + 0x604);
    v0 = lw(u32(v0));
    v0 = v0 & 1;
    v0 = 0 < v0 ? 1 : 0;
    { const bool c = v0 == 0; a1 = lw(u32(v1)); if (c) { call.runOn(0x39ff40); return; } }
    at = 0x490000;
    v1 = lw(0x48e048);   // the field manager
    v0 = lw(u32(v1) + 0xd0);
    v0 = v0 | a1;
    sw(u32(v1) + 0xd0, u32(v0)); call.runOn(0x39ff58); return;
    call.runOn(0x39ff40);
}

// mod003::fn_39ff60 (mod003 39ff60): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x39ff60,"mod003::fn_39ff60",leaf,v0,0x8c840604u)
{
    VP2S_LIFTED_NAMES;
    a0 = lw(u32(a0) + 0x604);
    at = 0x490000;
    v1 = lw(0x48e048);   // the field manager
    v0 = 1;
    a0 = lw(u32(a0));
    sh(u32(v1) + 0xb0, u32(a0));
    return;
}

// mod003::fn_39ff80 (mod003 39ff80): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x39ff80,"mod003::fn_39ff80",leaf,v0,0x8c840604u)
{
    VP2S_LIFTED_NAMES;
    a0 = lw(u32(a0) + 0x604);
    at = 0x490000;
    v1 = lw(0x48e048);   // the field manager
    v0 = 1;
    a0 = lw(u32(a0));
    sh(u32(v1) + 0xac, u32(a0));
    return;
}

// mod003::fn_3a00a0 (mod003 3a00a0): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3a00a0,"mod003::fn_3a00a0",leaf,v0,0x8c840604u)
{
    VP2S_LIFTED_NAMES;
    a0 = lw(u32(a0) + 0x604);
    at = 0x490000;
    v1 = lw(0x48e048);   // the field manager
    v0 = 1;
    a0 = lw(u32(a0));
    sh(u32(v1) + 0xae, u32(a0));
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a1040[]={
    {0x3a1088,0x2bff10},
    {0x3a1114,0x379cb0},
};
}
// mod003::fn_3a1040 (mod003 3a1040): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a1040,"mod003::fn_3a1040",0x27bdffe0u,kSites_3a1040)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a1040:break;
    case 0x3a1088:goto L_3a1088;
    case 0x3a1114:goto L_3a1114;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    v0 = 0x3f800000;
    sd(u32(sp) + 0x10, ra);
    at = a1 < 2 ? 1 : 0;
    sw(u32(sp) + 4, fu[21]);
    sw(u32(sp), fu[20]);
    v1 = lw(u32(a0) + 0x604);
    fu[20] = u32(v0);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[21] = lwu(u32(v1));
    if(at == 0){
        v1 = lw(u32(a0) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(a0) + 0x604, u32(v0));
        fu[20] = lwu(u32(v1));
    }
    a0 = 0x24;
    if(call.guest(0x2bff10,0x3a1088))return;
L_3a1088:;
    a0 = 0x160000;
    if(v0 != 0){
        v1 = 0x160000;
        a0 = 0x15bee0;
        a2 = 0x160000;
        sw(u32(v0), u32(a0));
        v1 = 0x15bef0;
        sw(u32(v0), u32(v1));
        a1 = 0x160000;
        sw(u32(v0) + 4, 0);
        a0 = 0x160000;
        a2 = 0x15bf00;
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        v1 = 0x30000;
        sb(u32(v0) + 0xe, 0);
        a1 = 0x15d720;
        sb(u32(v0) + 0xf, 0);
        a0 = 0x15d700;
        sw(u32(v0) + 0x10, 0);
        v1 = 0x30084;
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
        sw(u32(v0) + 0x1c, fu[21]);
        sw(u32(v0) + 0x20, fu[20]);
    }
    a1 = v0;
    if(v0 != 0){
        at = 0x490000;
        v0 = lw(0x48e048);   // the field manager
        v0 = lw(u32(v0) + 0x14);
        a0 = sx32(u32(v0) + 0x30);
        if(call.guest(0x379cb0,0x3a1114))return;
    L_3a1114:;
    }
    ra = ld(u32(sp) + 0x10);
    fu[21] = lwu(u32(sp) + 4);
    v0 = 1;
    fu[20] = lwu(u32(sp));
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a1130[]={
    {0x3a11a4,0x2bff10},
    {0x3a123c,0x379cb0},
};
}
// mod003::fn_3a1130 (mod003 3a1130): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a1130,"mod003::fn_3a1130",0x27bdffa0u,kSites_3a1130)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a1130:break;
    case 0x3a11a4:goto L_3a11a4;
    case 0x3a123c:goto L_3a123c;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x60);
    sd(u32(sp) + 0x50, ra);
    call.save128(u32(sp) + 0x40, 19);
    call.save128(u32(sp) + 0x30, 18);
    call.save128(u32(sp) + 0x20, 17);
    call.save128(u32(sp) + 0x10, 16);
    sw(u32(sp), fu[20]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    s3 = lw(u32(v1));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    s2 = lw(u32(v1));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    s1 = lw(u32(v1));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    s0 = lw(u32(v1));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[20] = lwu(u32(v1));
    a0 = 0x30;
    if(call.guest(0x2bff10,0x3a11a4))return;
L_3a11a4:;
    a0 = 0x160000;
    if(v0 != 0){
        v1 = 0x160000;
        a0 = 0x15bee0;
        a2 = 0x160000;
        sw(u32(v0), u32(a0));
        v1 = 0x15bef0;
        sw(u32(v0), u32(v1));
        a1 = 0x160000;
        sw(u32(v0) + 4, 0);
        a0 = 0x160000;
        a2 = 0x15bf00;
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        v1 = 0x30000;
        sb(u32(v0) + 0xe, 0);
        a1 = 0x15d720;
        sb(u32(v0) + 0xf, 0);
        a0 = 0x15d740;
        sw(u32(v0) + 0x10, 0);
        v1 = 0x300be;
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
        sw(u32(v0) + 0x1c, u32(s3));
        sw(u32(v0) + 0x20, u32(s2));
        sw(u32(v0) + 0x24, u32(s1));
        sw(u32(v0) + 0x28, u32(s0));
        sw(u32(v0) + 0x2c, fu[20]);
    }
    a1 = v0;
    if(v0 != 0){
        at = 0x490000;
        v0 = lw(0x48e048);   // the field manager
        v0 = lw(u32(v0) + 0x14);
        a0 = sx32(u32(v0) + 0x30);
        if(call.guest(0x379cb0,0x3a123c))return;
    L_3a123c:;
    }
    ra = ld(u32(sp) + 0x50);
    call.load128(u32(sp) + 0x40, 19);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x30, 18);
    v0 = 1;
    call.load128(u32(sp) + 0x20, 17);
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0x60);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a1270[]={
    {0x3a12d4,0x37a900,true},
};
}
// mod003::fn_3a1270 (mod003 3a1270): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a1270,"mod003::fn_3a1270",0x27bdfff0u,kSites_3a1270)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a1270:break;
    case 0x3a12d4:goto L_3a12d4;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    v0 = 0x47430000;
    sd(u32(sp), ra);
    v0 = 0x47435000;
    v1 = lw(u32(a0) + 0x604);
    fu[13] = u32(v0);
    at = a1 < 2 ? 1 : 0;
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[12] = lwu(u32(v1));
    a2 = 0;
    if(at == 0){
        v1 = lw(u32(a0) + 0x604);
        at = a1 < 3 ? 1 : 0;
        v0 = sx32(u32(v1) + 4);
        sw(u32(a0) + 0x604, u32(v0));
        fu[13] = lwu(u32(v1));
        if(at != 0) goto L_3a12c0;
        a2 = lw(u32(a0) + 0x604);
    }
L_3a12c0:;
    at = 0x490000;
    v0 = lw(0x48e048);   // the field manager
    a0 = lw(u32(v0) + 0x14);
    a1 = a2;
    if(call.direct(0x37a900,0x3a12d4))return;
L_3a12d4:;
    ra = ld(u32(sp));
    v0 = 1;
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a12f0[]={
    {0x3a1320,0x2bff10},
    {0x3a1430,0x379cb0},
};
}
// mod003::fn_3a12f0 (mod003 3a12f0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a12f0,"mod003::fn_3a12f0",0x27bdffd0u,kSites_3a12f0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a12f0:break;
    case 0x3a1320:goto L_3a1320;
    case 0x3a1430:goto L_3a1430;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    v0 = sx32(u32(a1) - 2);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    s0 = sx32(u32(v0) >> 1);
    s1 = a0;
    if(s0 == 0){
        v0 = 1;
    }else{
        a0 = 0x2c;
        if(call.guest(0x2bff10,0x3a1320))return;
    L_3a1320:;
        a0 = 0x160000;
        if(v0 != 0){
            v1 = 0x160000;
            a0 = 0x15bee0;
            a2 = 0x160000;
            sw(u32(v0), u32(a0));
            v1 = 0x15bef0;
            sw(u32(v0), u32(v1));
            a1 = 0x160000;
            sw(u32(v0) + 4, 0);
            a0 = 0x160000;
            a2 = 0x15bf00;
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            v1 = 0x30000;
            sb(u32(v0) + 0xe, 0);
            a1 = 0x15d720;
            sb(u32(v0) + 0xf, 0);
            a0 = 0x15d7c0;
            sw(u32(v0) + 0x10, 0);
            v1 = 0x3009c;
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
            sw(u32(v0) + 0x28, 0);
        }
        v1 = 0x3f800000;
        if(v0 == 0){
            v0 = 1;
            sw(u32(s1) + 0x14, u32(v1));
            goto L_3a1438;
        }
        a0 = lw(u32(s1) + 0x604);
        v1 = sx32(u32(a0) + 4);
        sw(u32(s1) + 0x604, u32(v1));
        fu[1] = lwu(u32(a0));
        a0 = lw(u32(s1) + 0x604);
        v1 = sx32(u32(a0) + 4);
        sw(u32(s1) + 0x604, u32(v1));
        v1 = lw(u32(a0));
        a0 = sx32(u32(v1) >> 1);
        if(s64(v1) >= 0){
            fu[0] = u32(v1);
            fu[0] = bozo::ps2f::fromInt(fu[0]);
        }else{
            v1 = v1 & 1;
            a0 = a0 | v1;
            fu[0] = u32(a0);
            fu[0] = bozo::ps2f::fromInt(fu[0]);
            fu[0] = bozo::fadd(ctx, fu[0], fu[0]);
        }
        v1 = lw(u32(s1) + 0x604);
        at = 0x490000;
        sw(u32(v0) + 0x1c, u32(s0));
        sw(u32(v0) + 0x20, fu[1]);
        sw(u32(v0) + 0x24, fu[0]);
        sw(u32(v0) + 0x28, u32(v1));
        a0 = lw(0x48e048);   // the field manager
        v1 = lw(u32(s1) + 0x420);
        v1 = sx32(u32(v1) >> 16);
        v1 = v1 & 0xffff;
        a0 = lw(u32(a0) + 0x14);
        if(v1 == 0){
            a0 = sx32(u32(a0) + 0x30);
        }else{
            a0 = sx32(u32(a0) + 0x240);
        }
        a1 = v0;
        if(call.guest(0x379cb0,0x3a1430))return;
    L_3a1430:;
        v0 = 1;
    }
L_3a1438:;
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

// mod003::fn_3a1450 (mod003 3a1450): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3a1450,"mod003::fn_3a1450",leaf,v0,0x03e00008u)
{
    VP2S_LIFTED_NAMES;
    v0 = 1;
    return;
}

// mod003::fn_3a1460 (mod003 3a1460): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3a1460,"mod003::fn_3a1460",leaf,v0,0x03e00008u)
{
    VP2S_LIFTED_NAMES;
    v0 = 1;
    return;
}

// mod003::fn_3a1470 (mod003 3a1470): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3a1470,"mod003::fn_3a1470",leaf,v0,0x03e00008u)
{
    VP2S_LIFTED_NAMES;
    v0 = 1;
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a1480[]={
    {0x3a14a0,0x2bff10},
    {0x3a154c,0x379cb0},
};
}
// mod003::fn_3a1480 (mod003 3a1480): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a1480,"mod003::fn_3a1480",0x27bdffd0u,kSites_3a1480)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a1480:break;
    case 0x3a14a0:goto L_3a14a0;
    case 0x3a154c:goto L_3a154c;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    s1 = a0;
    s0 = a1;
    a0 = 0x24;
    if(call.guest(0x2bff10,0x3a14a0))return;
L_3a14a0:;
    if(v0 != 0){
        t1 = lw(u32(s1) + 0x604);
        t0 = 0x160000;
        t0 = 0x15bee0;
        a3 = 0x160000;
        a2 = 0x160000;
        a1 = 0x160000;
        a0 = 0x160000;
        v1 = 0x30000;
        a3 = 0x15bef0;
        a2 = 0x15bf00;
        a1 = 0x15d720;
        a0 = 0x15d780;
        sw(u32(v0), u32(t0));
        v1 = 0x30094;
        sw(u32(v0), u32(a3));
        sw(u32(v0) + 4, 0);
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        sb(u32(v0) + 0xe, 0);
        sb(u32(v0) + 0xf, 0);
        sw(u32(v0) + 0x10, 0);
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
        sw(u32(v0) + 0x1c, u32(t1));
        sw(u32(v0) + 0x20, u32(s0));
    }
    at = 0x490000;
    if(v0 != 0){
        v1 = lw(u32(s1) + 0x420);
        a0 = lw(0x48e048);   // the field manager
        v1 = sx32(u32(v1) >> 16);
        v1 = v1 & 0xffff;
        a0 = lw(u32(a0) + 0x14);
        if(v1 == 0){
            a0 = sx32(u32(a0) + 0x30);
        }else{
            a0 = sx32(u32(a0) + 0x240);
        }
        a1 = v0;
        if(call.guest(0x379cb0,0x3a154c))return;
    L_3a154c:;
    }
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    v0 = 1;
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a1570[]={
    {0x3a15a4,0x2bff10},
    {0x3a1644,0x379cb0},
};
}
// mod003::fn_3a1570 (mod003 3a1570): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a1570,"mod003::fn_3a1570",0x27bdffc0u,kSites_3a1570)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a1570:break;
    case 0x3a15a4:goto L_3a15a4;
    case 0x3a1644:goto L_3a1644;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x40);
    sd(u32(sp) + 0x30, ra);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    s2 = a0;
    call.save128(u32(sp), 16);
    v0 = lw(u32(a0) + 0x604);
    v0 = lw(u32(v0));
    a0 = 0x24;
    s1 = v0 & 0xff;
    v0 = v0 & 0x100;
    s0 = 0 < v0 ? 1 : 0;
    if(call.guest(0x2bff10,0x3a15a4))return;
L_3a15a4:;
    a0 = 0x160000;
    if(v0 != 0){
        v1 = 0x160000;
        a0 = 0x15bee0;
        a2 = 0x160000;
        sw(u32(v0), u32(a0));
        v1 = 0x15bef0;
        sw(u32(v0), u32(v1));
        a1 = 0x160000;
        sw(u32(v0) + 4, 0);
        a0 = 0x160000;
        a2 = 0x15bf00;
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        v1 = 0x30000;
        sb(u32(v0) + 0xe, 0);
        a1 = 0x15d720;
        sb(u32(v0) + 0xf, 0);
        a0 = 0x15d7a0;
        sw(u32(v0) + 0x10, 0);
        v1 = 0x30093;
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
        sw(u32(v0) + 0x1c, u32(s1));
        sb(u32(v0) + 0x20, u32(s0));
    }
    at = 0x490000;
    if(v0 != 0){
        v1 = lw(u32(s2) + 0x420);
        a0 = lw(0x48e048);   // the field manager
        v1 = sx32(u32(v1) >> 16);
        v1 = v1 & 0xffff;
        a0 = lw(u32(a0) + 0x14);
        if(v1 == 0){
            a0 = sx32(u32(a0) + 0x30);
        }else{
            a0 = sx32(u32(a0) + 0x240);
        }
        a1 = v0;
        if(call.guest(0x379cb0,0x3a1644))return;
    L_3a1644:;
    }
    ra = ld(u32(sp) + 0x30);
    call.load128(u32(sp) + 0x20, 18);
    v0 = 1;
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x40);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a1670[]={
    {0x3a16b8,0x2bff10},
    {0x3a175c,0x379cb0},
};
}
// mod003::fn_3a1670 (mod003 3a1670): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a1670,"mod003::fn_3a1670",0x27bdffc0u,kSites_3a1670)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a1670:break;
    case 0x3a16b8:goto L_3a16b8;
    case 0x3a175c:goto L_3a175c;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x40);
    at = a1 < 2 ? 1 : 0;
    sd(u32(sp) + 0x30, ra);
    call.save128(u32(sp) + 0x20, 17);
    call.save128(u32(sp) + 0x10, 16);
    s1 = a0;
    sw(u32(sp), fu[20]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[20] = lwu(u32(v1));
    s0 = 15;
    if(at == 0){
        v0 = lw(u32(s1) + 0x604);
        s0 = lw(u32(v0));
    }
    a0 = 0x24;
    if(call.guest(0x2bff10,0x3a16b8))return;
L_3a16b8:;
    a0 = 0x160000;
    if(v0 != 0){
        v1 = 0x160000;
        a0 = 0x15bee0;
        a2 = 0x160000;
        sw(u32(v0), u32(a0));
        v1 = 0x15bef0;
        sw(u32(v0), u32(v1));
        a1 = 0x160000;
        sw(u32(v0) + 4, 0);
        a0 = 0x160000;
        a2 = 0x15bf00;
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        v1 = 0x30000;
        sb(u32(v0) + 0xe, 0);
        a1 = 0x15d720;
        sb(u32(v0) + 0xf, 0);
        a0 = 0x15d760;
        sw(u32(v0) + 0x10, 0);
        v1 = 0x30092;
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
        sw(u32(v0) + 0x1c, fu[20]);
        sw(u32(v0) + 0x20, u32(s0));
    }
    at = 0x490000;
    if(v0 != 0){
        v1 = lw(u32(s1) + 0x420);
        a0 = lw(0x48e048);   // the field manager
        v1 = sx32(u32(v1) >> 16);
        v1 = v1 & 0xffff;
        a0 = lw(u32(a0) + 0x14);
        if(v1 == 0){
            a0 = sx32(u32(a0) + 0x30);
        }else{
            a0 = sx32(u32(a0) + 0x240);
        }
        a1 = v0;
        if(call.guest(0x379cb0,0x3a175c))return;
    L_3a175c:;
    }
    ra = ld(u32(sp) + 0x30);
    call.load128(u32(sp) + 0x20, 17);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x10, 16);
    v0 = 1;
    sp = sx32(u32(sp) + 0x40);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a1780[]={
    {0x3a17c0,0x379c80,true},
};
}
// mod003::fn_3a1780 (mod003 3a1780): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a1780,"mod003::fn_3a1780",0x27bdffe0u,kSites_3a1780)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a1780:break;
    case 0x3a17c0:goto L_3a17c0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    at = 0x490000;
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    v1 = lw(0x48e048);   // the field manager
    v0 = lw(u32(a0) + 0x420);
    v1 = lw(u32(v1) + 0x14);
    v0 = sx32(u32(v0) >> 16);
    v0 = v0 & 0xffff;
    s0 = a0;
    if(v0 == 0){
        a0 = sx32(u32(v1) + 0x30);
    }else{
        a0 = sx32(u32(v1) + 0x240);
    }
    if(call.direct(0x379c80,0x3a17c0))return;
L_3a17c0:;
    v1 = 0x3f800000;
    if(v0 != 0){
        v0 = 0;
        sw(u32(s0) + 0x14, u32(v1));
    }else{
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a17f0[]={
    {0x3a1814,0x2bff10},
    {0x3a18e8,0x379cb0},
};
}
// mod003::fn_3a17f0 (mod003 3a17f0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a17f0,"mod003::fn_3a17f0",0x27bdffd0u,kSites_3a17f0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a17f0:break;
    case 0x3a1814:goto L_3a1814;
    case 0x3a18e8:goto L_3a18e8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 16);
    sw(u32(sp), fu[20]);
    s0 = a0;
    v0 = lw(u32(a0) + 0x604);
    fu[20] = lwu(u32(v0) + 4);
    a0 = 0x24;
    if(call.guest(0x2bff10,0x3a1814))return;
L_3a1814:;
    if(v0 != 0){
        v1 = lw(u32(s0) + 0x604);
        v1 = lw(u32(v1));
        a0 = sx32(u32(v1) >> 1);
        if(s64(v1) >= 0){
            fu[0] = u32(v1);
            fu[0] = bozo::ps2f::fromInt(fu[0]);
        }else{
            v1 = v1 & 1;
            a0 = a0 | v1;
            fu[0] = u32(a0);
            fu[0] = bozo::ps2f::fromInt(fu[0]);
            fu[0] = bozo::fadd(ctx, fu[0], fu[0]);
        }
        a0 = 0x160000;
        v1 = 0x160000;
        a0 = 0x15bee0;
        a2 = 0x160000;
        sw(u32(v0), u32(a0));
        v1 = 0x15bef0;
        sw(u32(v0), u32(v1));
        a1 = 0x160000;
        sw(u32(v0) + 4, 0);
        a0 = 0x160000;
        a2 = 0x15bf00;
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        v1 = 0x30000;
        sb(u32(v0) + 0xe, 0);
        a1 = 0x15d720;
        sb(u32(v0) + 0xf, 0);
        a0 = 0x15d7e0;
        sw(u32(v0) + 0x10, 0);
        v1 = 0x3007f;
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
        sw(u32(v0) + 0x1c, fu[0]);
        sw(u32(v0) + 0x20, fu[20]);
    }
    at = 0x490000;
    a0 = lw(0x48e048);   // the field manager
    v1 = lw(u32(s0) + 0x420);
    v1 = sx32(u32(v1) >> 16);
    v1 = v1 & 0xffff;
    a0 = lw(u32(a0) + 0x14);
    if(v1 == 0){
        a0 = sx32(u32(a0) + 0x30);
    }else{
        a0 = sx32(u32(a0) + 0x240);
    }
    a1 = v0;
    if(call.guest(0x379cb0,0x3a18e8))return;
L_3a18e8:;
    ra = ld(u32(sp) + 0x20);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x10, 16);
    v0 = 1;
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a1900[]={
    {0x3a1924,0x2bff10},
    {0x3a19f8,0x379cb0},
};
}
// mod003::fn_3a1900 (mod003 3a1900): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a1900,"mod003::fn_3a1900",0x27bdffd0u,kSites_3a1900)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a1900:break;
    case 0x3a1924:goto L_3a1924;
    case 0x3a19f8:goto L_3a19f8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 16);
    sw(u32(sp), fu[20]);
    s0 = a0;
    v0 = lw(u32(a0) + 0x604);
    fu[20] = lwu(u32(v0) + 4);
    a0 = 0x24;
    if(call.guest(0x2bff10,0x3a1924))return;
L_3a1924:;
    if(v0 != 0){
        v1 = lw(u32(s0) + 0x604);
        v1 = lw(u32(v1));
        a0 = sx32(u32(v1) >> 1);
        if(s64(v1) >= 0){
            fu[0] = u32(v1);
            fu[0] = bozo::ps2f::fromInt(fu[0]);
        }else{
            v1 = v1 & 1;
            a0 = a0 | v1;
            fu[0] = u32(a0);
            fu[0] = bozo::ps2f::fromInt(fu[0]);
            fu[0] = bozo::fadd(ctx, fu[0], fu[0]);
        }
        a0 = 0x160000;
        v1 = 0x160000;
        a0 = 0x15bee0;
        a2 = 0x160000;
        sw(u32(v0), u32(a0));
        v1 = 0x15bef0;
        sw(u32(v0), u32(v1));
        a1 = 0x160000;
        sw(u32(v0) + 4, 0);
        a0 = 0x160000;
        a2 = 0x15bf00;
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        v1 = 0x30000;
        sb(u32(v0) + 0xe, 0);
        a1 = 0x15d720;
        sb(u32(v0) + 0xf, 0);
        a0 = 0x15d800;
        sw(u32(v0) + 0x10, 0);
        v1 = 0x3007e;
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
        sw(u32(v0) + 0x1c, fu[0]);
        sw(u32(v0) + 0x20, fu[20]);
    }
    at = 0x490000;
    a0 = lw(0x48e048);   // the field manager
    v1 = lw(u32(s0) + 0x420);
    v1 = sx32(u32(v1) >> 16);
    v1 = v1 & 0xffff;
    a0 = lw(u32(a0) + 0x14);
    if(v1 == 0){
        a0 = sx32(u32(a0) + 0x30);
    }else{
        a0 = sx32(u32(a0) + 0x240);
    }
    a1 = v0;
    if(call.guest(0x379cb0,0x3a19f8))return;
L_3a19f8:;
    ra = ld(u32(sp) + 0x20);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x10, 16);
    v0 = 1;
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a1a10[]={
    {0x3a1a30,0x3c5400,true},
    {0x3a1a38,0x377e20,true},
};
}
// mod003::fn_3a1a10 (mod003 3a1a10): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a1a10,"mod003::fn_3a1a10",0x27bdffe0u,kSites_3a1a10)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a1a10:break;
    case 0x3a1a30:goto L_3a1a30;
    case 0x3a1a38:goto L_3a1a38;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    at = 0x490000;
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    v0 = lw(0x48e048);   // the field manager
    s0 = lw(u32(v0) + 0x14);
    a0 = sx32(u32(s0) + 0x240);
    if(call.direct(0x3c5400,0x3a1a30))return;
L_3a1a30:;
    a0 = sx32(u32(s0) + 0x30);
    if(call.direct(0x377e20,0x3a1a38))return;
L_3a1a38:;
    ra = ld(u32(sp) + 0x10);
    v0 = 1;
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a1a50[]={
    {0x3a1a80,0x1347c8},
    {0x3a1aa0,0x377fa0,true},
    {0x3a1aa8,0x3c5520,true},
};
}
// mod003::fn_3a1a50 (mod003 3a1a50): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a1a50,"mod003::fn_3a1a50",0x27bdffd0u,kSites_3a1a50)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a1a50:break;
    case 0x3a1a80:goto L_3a1a80;
    case 0x3a1aa0:goto L_3a1aa0;
    case 0x3a1aa8:goto L_3a1aa8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    a1 = 0x490000;
    sd(u32(sp) + 0x20, ra);
    at = 0x490000;
    call.save128(u32(sp) + 0x10, 17);
    a1 = 0x48d4b8;
    call.save128(u32(sp), 16);
    s1 = a0;
    v0 = lw(0x48e048);   // the field manager
    s0 = lw(u32(v0) + 0x14);
    a0 = sx32(u32(s0) + 0x36d);
    if(call.guest(0x1347c8,0x3a1a80))return;
L_3a1a80:;
    v1 = 0x3f800000;
    if(v0 == 0){
        v0 = 0;
        sw(u32(s1) + 0x14, u32(v1));
    }else{
        a0 = sx32(u32(s0) + 0x30);
        if(call.direct(0x377fa0,0x3a1aa0))return;
    L_3a1aa0:;
        a0 = sx32(u32(s0) + 0x240);
        if(call.direct(0x3c5520,0x3a1aa8))return;
    L_3a1aa8:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a1ad0[]={
    {0x3a1b0c,0x379ce0,true},
    {0x3a1b38,0},
};
}
// mod003::fn_3a1ad0 (mod003 3a1ad0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a1ad0,"mod003::fn_3a1ad0",0x27bdffe0u,kSites_3a1ad0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a1ad0:break;
    case 0x3a1b0c:goto L_3a1b0c;
    case 0x3a1b38:goto L_3a1b38;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    at = 0x490000;
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    v1 = lw(0x48e048);   // the field manager
    v0 = lw(u32(a0) + 0x420);
    v0 = sx32(u32(v0) >> 16);
    v0 = v0 & 0xffff;
    v1 = lw(u32(v1) + 0x14);
    if(v0 == 0){
        s0 = sx32(u32(v1) + 0x30);
    }else{
        s0 = sx32(u32(v1) + 0x240);
    }
    a0 = s0;
    if(call.direct(0x379ce0,0x3a1b0c))return;
L_3a1b0c:;
    a0 = lbu(u32(s0) + 0x81);
    v0 = -2;
    v1 = 0;
    v0 = a0 & v0;
    v0 = v0 | v1;
    sb(u32(s0) + 0x81, u32(v0));
    a0 = lw(u32(s0) + 8);
    t9 = lw(u32(a0) + 0x10);
    t9 = lw(u32(t9) + 0x44);
    if(call.guest(u32(t9),0x3a1b38))return;
L_3a1b38:;
    ra = ld(u32(sp) + 0x10);
    v0 = 1;
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a1b50[]={
    {0x3a1b68,0x2bff10},
    {0x3a1c10,0x379cb0},
};
}
// mod003::fn_3a1b50 (mod003 3a1b50): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a1b50,"mod003::fn_3a1b50",0x27bdffe0u,kSites_3a1b50)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a1b50:break;
    case 0x3a1b68:goto L_3a1b68;
    case 0x3a1c10:goto L_3a1c10;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    s0 = a0;
    a0 = 0x20;
    if(call.guest(0x2bff10,0x3a1b68))return;
L_3a1b68:;
    if(v0 != 0){
        t1 = lw(u32(s0) + 0x604);
        t0 = 0x160000;
        a3 = 0x160000;
        a2 = 0x160000;
        a1 = 0x160000;
        a0 = 0x160000;
        v1 = 0x30000;
        t0 = 0x15bee0;
        a3 = 0x15bef0;
        a2 = 0x15bf00;
        a1 = 0x15d720;
        a0 = 0x15d8c0;
        t1 = lw(u32(t1));
        v1 = 0x30076;
        sw(u32(v0), u32(t0));
        sw(u32(v0), u32(a3));
        sw(u32(v0) + 4, 0);
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        sb(u32(v0) + 0xe, 0);
        sb(u32(v0) + 0xf, 0);
        sw(u32(v0) + 0x10, 0);
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
        sw(u32(v0) + 0x1c, u32(t1));
    }
    at = 0x490000;
    a0 = lw(0x48e048);   // the field manager
    v1 = lw(u32(s0) + 0x420);
    v1 = sx32(u32(v1) >> 16);
    v1 = v1 & 0xffff;
    a0 = lw(u32(a0) + 0x14);
    if(v1 == 0){
        a0 = sx32(u32(a0) + 0x30);
    }else{
        a0 = sx32(u32(a0) + 0x240);
    }
    a1 = v0;
    if(call.guest(0x379cb0,0x3a1c10))return;
L_3a1c10:;
    ra = ld(u32(sp) + 0x10);
    v0 = 1;
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a1c30[]={
    {0x3a1c48,0x2bff10},
    {0x3a1ce0,0x379cb0},
};
}
// mod003::fn_3a1c30 (mod003 3a1c30): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a1c30,"mod003::fn_3a1c30",0x27bdffe0u,kSites_3a1c30)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a1c30:break;
    case 0x3a1c48:goto L_3a1c48;
    case 0x3a1ce0:goto L_3a1ce0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    s0 = a0;
    a0 = 0x1c;
    if(call.guest(0x2bff10,0x3a1c48))return;
L_3a1c48:;
    a0 = 0x160000;
    if(v0 != 0){
        v1 = 0x160000;
        a0 = 0x15bee0;
        a2 = 0x160000;
        sw(u32(v0), u32(a0));
        v1 = 0x15bef0;
        sw(u32(v0), u32(v1));
        a1 = 0x160000;
        sw(u32(v0) + 4, 0);
        a0 = 0x160000;
        a2 = 0x15bf00;
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        v1 = 0x30000;
        sb(u32(v0) + 0xe, 0);
        a1 = 0x15d720;
        sb(u32(v0) + 0xf, 0);
        a0 = 0x15d820;
        sw(u32(v0) + 0x10, 0);
        v1 = 0x30052;
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
    }
    at = 0x490000;
    a0 = lw(0x48e048);   // the field manager
    v1 = lw(u32(s0) + 0x420);
    v1 = sx32(u32(v1) >> 16);
    v1 = v1 & 0xffff;
    a0 = lw(u32(a0) + 0x14);
    if(v1 == 0){
        a0 = sx32(u32(a0) + 0x30);
    }else{
        a0 = sx32(u32(a0) + 0x240);
    }
    a1 = v0;
    if(call.guest(0x379cb0,0x3a1ce0))return;
L_3a1ce0:;
    ra = ld(u32(sp) + 0x10);
    v0 = 1;
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a1d00[]={
    {0x3a1d54,0x3c5660,true},
    {0x3a1db0,0x10e030},
    {0x3a1dd8,0x10e030},
};
}
// mod003::fn_3a1d00 (mod003 3a1d00): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a1d00,"mod003::fn_3a1d00",0x27bdffc0u,kSites_3a1d00)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a1d00:break;
    case 0x3a1d54:goto L_3a1d54;
    case 0x3a1db0:goto L_3a1db0;
    case 0x3a1dd8:goto L_3a1dd8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x40);
    at = 0x490000;
    sd(u32(sp) + 0x30, ra);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    a1 = lw(u32(v1));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    s2 = lw(u32(v1));
    v1 = lw(0x48e048);   // the field manager
    v0 = s2 & 2;
    a2 = 0 < v0 ? 1 : 0;
    s1 = lw(u32(v1) + 0x14);
    a0 = sx32(u32(s1) + 0x240);
    s0 = sx32(u32(s1) + 0x30);
    if(call.direct(0x3c5660,0x3a1d54))return;
L_3a1d54:;
    v1 = s2 & 5;
    v0 = 1;
    if(v1 == v0){
        sb(u32(s1) + 0x37e, u32(v0));
        goto L_3a1dd8;
    }
    sb(u32(s1) + 0x37e, 0);
    at = 0x490000;
    v0 = lw(0x48e048);   // the field manager
    v0 = lbu(u32(v0) + 0xdf);
    v0 = v0 << 56;
    v0 = v0 >> 63;
    at = 0x360000;
    if(v0 != 0){
        v0 = 0x43480000;
        fu[12] = 0;
        a0 = lw(0x35ddb0);   // the sound player
        fu[13] = u32(v0);
        a1 = lw(u32(s0));
        if(call.guest(0x10e030,0x3a1db0))return;
    L_3a1db0:;
    }else{
        at = 0x360000;
        v1 = 0x43960000;
        a0 = lw(0x35ddb0);   // the sound player
        v0 = 0x43fa0000;
        fu[12] = u32(v1);
        fu[13] = u32(v0);
        a1 = lw(u32(s0));
        if(call.guest(0x10e030,0x3a1dd8))return;
    }
L_3a1dd8:;
    ra = ld(u32(sp) + 0x30);
    call.load128(u32(sp) + 0x20, 18);
    v0 = 1;
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x40);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a1e00[]={
    {0x3a1e18,0x2bff10},
    {0x3a1eb0,0x379cb0},
};
}
// mod003::fn_3a1e00 (mod003 3a1e00): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a1e00,"mod003::fn_3a1e00",0x27bdffe0u,kSites_3a1e00)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a1e00:break;
    case 0x3a1e18:goto L_3a1e18;
    case 0x3a1eb0:goto L_3a1eb0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    s0 = a0;
    a0 = 0x1c;
    if(call.guest(0x2bff10,0x3a1e18))return;
L_3a1e18:;
    a0 = 0x160000;
    if(v0 != 0){
        v1 = 0x160000;
        a0 = 0x15bee0;
        a2 = 0x160000;
        sw(u32(v0), u32(a0));
        v1 = 0x15bef0;
        sw(u32(v0), u32(v1));
        a1 = 0x160000;
        sw(u32(v0) + 4, 0);
        a0 = 0x160000;
        a2 = 0x15bf00;
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        v1 = 0x30000;
        sb(u32(v0) + 0xe, 0);
        a1 = 0x15d720;
        sb(u32(v0) + 0xf, 0);
        a0 = 0x15d8e0;
        sw(u32(v0) + 0x10, 0);
        v1 = 0x30078;
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
    }
    at = 0x490000;
    a0 = lw(0x48e048);   // the field manager
    v1 = lw(u32(s0) + 0x420);
    v1 = sx32(u32(v1) >> 16);
    v1 = v1 & 0xffff;
    a0 = lw(u32(a0) + 0x14);
    if(v1 == 0){
        a0 = sx32(u32(a0) + 0x30);
    }else{
        a0 = sx32(u32(a0) + 0x240);
    }
    a1 = v0;
    if(call.guest(0x379cb0,0x3a1eb0))return;
L_3a1eb0:;
    ra = ld(u32(sp) + 0x10);
    v0 = 1;
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a1ed0[]={
    {0x3a1ef4,0x2bff10},
    {0x3a1fc8,0x379cb0},
};
}
// mod003::fn_3a1ed0 (mod003 3a1ed0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a1ed0,"mod003::fn_3a1ed0",0x27bdffd0u,kSites_3a1ed0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a1ed0:break;
    case 0x3a1ef4:goto L_3a1ef4;
    case 0x3a1fc8:goto L_3a1fc8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 16);
    sw(u32(sp), fu[20]);
    s0 = a0;
    v0 = lw(u32(a0) + 0x604);
    fu[20] = lwu(u32(v0) + 4);
    a0 = 0x24;
    if(call.guest(0x2bff10,0x3a1ef4))return;
L_3a1ef4:;
    if(v0 != 0){
        v1 = lw(u32(s0) + 0x604);
        v1 = lw(u32(v1));
        a0 = sx32(u32(v1) >> 1);
        if(s64(v1) >= 0){
            fu[0] = u32(v1);
            fu[0] = bozo::ps2f::fromInt(fu[0]);
        }else{
            v1 = v1 & 1;
            a0 = a0 | v1;
            fu[0] = u32(a0);
            fu[0] = bozo::ps2f::fromInt(fu[0]);
            fu[0] = bozo::fadd(ctx, fu[0], fu[0]);
        }
        a0 = 0x160000;
        v1 = 0x160000;
        a0 = 0x15bee0;
        a2 = 0x160000;
        sw(u32(v0), u32(a0));
        v1 = 0x15bef0;
        sw(u32(v0), u32(v1));
        a1 = 0x160000;
        sw(u32(v0) + 4, 0);
        a0 = 0x160000;
        a2 = 0x15bf00;
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        v1 = 0x30000;
        sb(u32(v0) + 0xe, 0);
        a1 = 0x15d720;
        sb(u32(v0) + 0xf, 0);
        a0 = 0x15d840;
        sw(u32(v0) + 0x10, 0);
        v1 = 0x30050;
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
        sw(u32(v0) + 0x1c, fu[0]);
        sw(u32(v0) + 0x20, fu[20]);
    }
    at = 0x490000;
    a0 = lw(0x48e048);   // the field manager
    v1 = lw(u32(s0) + 0x420);
    v1 = sx32(u32(v1) >> 16);
    v1 = v1 & 0xffff;
    a0 = lw(u32(a0) + 0x14);
    if(v1 == 0){
        a0 = sx32(u32(a0) + 0x30);
    }else{
        a0 = sx32(u32(a0) + 0x240);
    }
    a1 = v0;
    if(call.guest(0x379cb0,0x3a1fc8))return;
L_3a1fc8:;
    ra = ld(u32(sp) + 0x20);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x10, 16);
    v0 = 1;
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a1fe0[]={
    {0x3a2004,0x2bff10},
    {0x3a20d8,0x379cb0},
};
}
// mod003::fn_3a1fe0 (mod003 3a1fe0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a1fe0,"mod003::fn_3a1fe0",0x27bdffd0u,kSites_3a1fe0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a1fe0:break;
    case 0x3a2004:goto L_3a2004;
    case 0x3a20d8:goto L_3a20d8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 16);
    sw(u32(sp), fu[20]);
    s0 = a0;
    v0 = lw(u32(a0) + 0x604);
    fu[20] = lwu(u32(v0) + 4);
    a0 = 0x24;
    if(call.guest(0x2bff10,0x3a2004))return;
L_3a2004:;
    if(v0 != 0){
        v1 = lw(u32(s0) + 0x604);
        v1 = lw(u32(v1));
        a0 = sx32(u32(v1) >> 1);
        if(s64(v1) >= 0){
            fu[0] = u32(v1);
            fu[0] = bozo::ps2f::fromInt(fu[0]);
        }else{
            v1 = v1 & 1;
            a0 = a0 | v1;
            fu[0] = u32(a0);
            fu[0] = bozo::ps2f::fromInt(fu[0]);
            fu[0] = bozo::fadd(ctx, fu[0], fu[0]);
        }
        a0 = 0x160000;
        v1 = 0x160000;
        a0 = 0x15bee0;
        a2 = 0x160000;
        sw(u32(v0), u32(a0));
        v1 = 0x15bef0;
        sw(u32(v0), u32(v1));
        a1 = 0x160000;
        sw(u32(v0) + 4, 0);
        a0 = 0x160000;
        a2 = 0x15bf00;
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        v1 = 0x30000;
        sb(u32(v0) + 0xe, 0);
        a1 = 0x15d720;
        sb(u32(v0) + 0xf, 0);
        a0 = 0x15d860;
        sw(u32(v0) + 0x10, 0);
        v1 = 0x3004f;
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
        sw(u32(v0) + 0x1c, fu[0]);
        sw(u32(v0) + 0x20, fu[20]);
    }
    at = 0x490000;
    a0 = lw(0x48e048);   // the field manager
    v1 = lw(u32(s0) + 0x420);
    v1 = sx32(u32(v1) >> 16);
    v1 = v1 & 0xffff;
    a0 = lw(u32(a0) + 0x14);
    if(v1 == 0){
        a0 = sx32(u32(a0) + 0x30);
    }else{
        a0 = sx32(u32(a0) + 0x240);
    }
    a1 = v0;
    if(call.guest(0x379cb0,0x3a20d8))return;
L_3a20d8:;
    ra = ld(u32(sp) + 0x20);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x10, 16);
    v0 = 1;
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a20f0[]={
    {0x3a213c,0x2bff10},
    {0x3a2210,0x379cb0},
};
}
// mod003::fn_3a20f0 (mod003 3a20f0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a20f0,"mod003::fn_3a20f0",0x27bdffd0u,kSites_3a20f0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a20f0:break;
    case 0x3a213c:goto L_3a213c;
    case 0x3a2210:goto L_3a2210;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    v0 = 0x43b40000;
    sd(u32(sp) + 0x20, ra);
    fu[1] = u32(v0);
    call.save128(u32(sp) + 0x10, 16);
    sw(u32(sp), fu[20]);
    v0 = 0x40c90000;
    v1 = lw(u32(a0) + 0x604);
    v0 = 0x40c90fdb;
    s0 = a0;
    fu[0] = u32(v0);
    fu[2] = lwu(u32(v1) + 4);
    a0 = 0x24;
    fu[2] = bozo::ps2f::fromInt(fu[2]);
    fu[1] = bozo::fdiv(ctx, fu[2], fu[1]);
    fu[20] = bozo::fmul(ctx, fu[0], fu[1]);
    if(call.guest(0x2bff10,0x3a213c))return;
L_3a213c:;
    if(v0 != 0){
        v1 = lw(u32(s0) + 0x604);
        v1 = lw(u32(v1));
        a0 = sx32(u32(v1) >> 1);
        if(s64(v1) >= 0){
            fu[0] = u32(v1);
            fu[0] = bozo::ps2f::fromInt(fu[0]);
        }else{
            v1 = v1 & 1;
            a0 = a0 | v1;
            fu[0] = u32(a0);
            fu[0] = bozo::ps2f::fromInt(fu[0]);
            fu[0] = bozo::fadd(ctx, fu[0], fu[0]);
        }
        a0 = 0x160000;
        v1 = 0x160000;
        a0 = 0x15bee0;
        a2 = 0x160000;
        sw(u32(v0), u32(a0));
        v1 = 0x15bef0;
        sw(u32(v0), u32(v1));
        a1 = 0x160000;
        sw(u32(v0) + 4, 0);
        a0 = 0x160000;
        a2 = 0x15bf00;
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        v1 = 0x30000;
        sb(u32(v0) + 0xe, 0);
        a1 = 0x15d720;
        sb(u32(v0) + 0xf, 0);
        a0 = 0x15d880;
        sw(u32(v0) + 0x10, 0);
        v1 = 0x3004e;
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
        sw(u32(v0) + 0x1c, fu[0]);
        sw(u32(v0) + 0x20, fu[20]);
    }
    at = 0x490000;
    a0 = lw(0x48e048);   // the field manager
    v1 = lw(u32(s0) + 0x420);
    v1 = sx32(u32(v1) >> 16);
    v1 = v1 & 0xffff;
    a0 = lw(u32(a0) + 0x14);
    if(v1 == 0){
        a0 = sx32(u32(a0) + 0x30);
    }else{
        a0 = sx32(u32(a0) + 0x240);
    }
    a1 = v0;
    if(call.guest(0x379cb0,0x3a2210))return;
L_3a2210:;
    ra = ld(u32(sp) + 0x20);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x10, 16);
    v0 = 1;
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a2230[]={
    {0x3a227c,0x2bff10},
    {0x3a2350,0x379cb0},
};
}
// mod003::fn_3a2230 (mod003 3a2230): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a2230,"mod003::fn_3a2230",0x27bdffd0u,kSites_3a2230)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a2230:break;
    case 0x3a227c:goto L_3a227c;
    case 0x3a2350:goto L_3a2350;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    v0 = 0x43b40000;
    sd(u32(sp) + 0x20, ra);
    fu[1] = u32(v0);
    call.save128(u32(sp) + 0x10, 16);
    sw(u32(sp), fu[20]);
    v0 = 0x40c90000;
    v1 = lw(u32(a0) + 0x604);
    v0 = 0x40c90fdb;
    s0 = a0;
    fu[0] = u32(v0);
    fu[2] = lwu(u32(v1) + 4);
    a0 = 0x24;
    fu[2] = bozo::ps2f::fromInt(fu[2]);
    fu[1] = bozo::fdiv(ctx, fu[2], fu[1]);
    fu[20] = bozo::fmul(ctx, fu[0], fu[1]);
    if(call.guest(0x2bff10,0x3a227c))return;
L_3a227c:;
    if(v0 != 0){
        v1 = lw(u32(s0) + 0x604);
        v1 = lw(u32(v1));
        a0 = sx32(u32(v1) >> 1);
        if(s64(v1) >= 0){
            fu[0] = u32(v1);
            fu[0] = bozo::ps2f::fromInt(fu[0]);
        }else{
            v1 = v1 & 1;
            a0 = a0 | v1;
            fu[0] = u32(a0);
            fu[0] = bozo::ps2f::fromInt(fu[0]);
            fu[0] = bozo::fadd(ctx, fu[0], fu[0]);
        }
        a0 = 0x160000;
        v1 = 0x160000;
        a0 = 0x15bee0;
        a2 = 0x160000;
        sw(u32(v0), u32(a0));
        v1 = 0x15bef0;
        sw(u32(v0), u32(v1));
        a1 = 0x160000;
        sw(u32(v0) + 4, 0);
        a0 = 0x160000;
        a2 = 0x15bf00;
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        v1 = 0x30000;
        sb(u32(v0) + 0xe, 0);
        a1 = 0x15d720;
        sb(u32(v0) + 0xf, 0);
        a0 = 0x15d8a0;
        sw(u32(v0) + 0x10, 0);
        v1 = 0x3004d;
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
        sw(u32(v0) + 0x1c, fu[0]);
        sw(u32(v0) + 0x20, fu[20]);
    }
    at = 0x490000;
    a0 = lw(0x48e048);   // the field manager
    v1 = lw(u32(s0) + 0x420);
    v1 = sx32(u32(v1) >> 16);
    v1 = v1 & 0xffff;
    a0 = lw(u32(a0) + 0x14);
    if(v1 == 0){
        a0 = sx32(u32(a0) + 0x30);
    }else{
        a0 = sx32(u32(a0) + 0x240);
    }
    a1 = v0;
    if(call.guest(0x379cb0,0x3a2350))return;
L_3a2350:;
    ra = ld(u32(sp) + 0x20);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x10, 16);
    v0 = 1;
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a2370[]={
    {0x3a23a0,0x2bff10},
    {0x3a2460,0x118520},
    {0x3a2478,0x132c88},
    {0x3a2508,0x118520},
    {0x3a2520,0x132c88},
    {0x3a2570,0x379cb0},
};
}
// mod003::fn_3a2370 (mod003 3a2370): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a2370,"mod003::fn_3a2370",0x27bdff90u,kSites_3a2370)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a2370:break;
    case 0x3a23a0:goto L_3a23a0;
    case 0x3a2460:goto L_3a2460;
    case 0x3a2478:goto L_3a2478;
    case 0x3a2508:goto L_3a2508;
    case 0x3a2520:goto L_3a2520;
    case 0x3a2570:goto L_3a2570;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x70);
    sd(u32(sp) + 0x60, ra);
    call.save128(u32(sp) + 0x50, 20);
    call.save128(u32(sp) + 0x40, 19);
    call.save128(u32(sp) + 0x30, 18);
    s3 = a0;
    call.save128(u32(sp) + 0x20, 17);
    a0 = 0x34;
    call.save128(u32(sp) + 0x10, 16);
    sw(u32(sp) + 4, fu[21]);
    sw(u32(sp), fu[20]);
    if(call.guest(0x2bff10,0x3a23a0))return;
L_3a23a0:;
    s2 = v0;
    if(v0 != 0){
        v1 = 0x160000;
        v0 = 0x160000;
        v1 = 0x15bee0;
        a2 = 0x160000;
        sw(u32(s2), u32(v1));
        v0 = 0x15bef0;
        sw(u32(s2), u32(v0));
        v1 = 0x160000;
        sw(u32(s2) + 4, 0);
        a1 = 0x160000;
        v1 = 0x15bf00;
        sw(u32(s2) + 8, 0);
        sw(u32(s2), u32(v1));
        v0 = 0x10000;
        sb(u32(s2) + 0xe, 0);
        a0 = 0x1001a;
        sb(u32(s2) + 0xf, 0);
        v1 = 0x160000;
        a2 = 0x15d720;
        sw(u32(s2) + 0x10, 0);
        sw(u32(s2), u32(a2));
        v0 = 0x30000;
        a1 = 0x15e300;
        sw(u32(s2) + 0x18, 0);
        sw(u32(s2), u32(a1));
        v1 = 0x15d900;
        sw(u32(s2) + 0x18, u32(a0));
        v0 = 0x3004c;
        sw(u32(s2) + 0x1c, 0);
        sw(u32(s2) + 0x20, 0);
        sw(u32(s2), u32(v1));
        sw(u32(s2) + 0x18, u32(v0));
        sw(u32(s2) + 0x24, 0);
    }
    v1 = lw(u32(s3) + 0x604);
    at = 0x490000;
    a2 = 0;
    v0 = sx32(u32(v1) + 4);
    sw(u32(s3) + 0x604, u32(v0));
    v0 = lw(0x48e048);   // the field manager
    s0 = lw(u32(v1));
    s4 = lw(u32(s3) + 0x604);
    a0 = lw(u32(v0) + 0x74);
    s1 = sx32(u32(s0) << 2);
    a1 = s1;
    if(call.guest(0x118520,0x3a2460))return;   // the file found by name
L_3a2460:;
    sw(u32(s2) + 0x1c, u32(v0));
    a0 = lw(u32(s2) + 0x1c);
    a1 = s4;
    if(a0 != 0){
        a2 = s1;
        if(call.guest(0x132c88,0x3a2478))return;
    L_3a2478:;
        v0 = 0x66660000;
        v1 = sx32(u32(s0) >> 31);
        v0 = 0x66666667;
        bozo::mult(ctx->hi, ctx->lo, u32(v0), u32(s0));
        v0 = ctx->hi;
        v0 = sx32(static_cast<uint32_t>(s32(v0) >> 2));
        v0 = sx32(u32(v0) + u32(v1));
        sw(u32(s2) + 0x20, u32(v0));
    }
    v0 = lw(u32(s3) + 0x604);
    v1 = sx32(u32(s0) << 2);
    v0 = sx32(u32(v0) + u32(v1));
    sw(u32(s3) + 0x604, u32(v0));
    v1 = lw(u32(s3) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s3) + 0x604, u32(v0));
    s0 = lw(u32(v1));
    if(s64(s0) > 0){
        v1 = lw(u32(s3) + 0x604);
        s1 = sx32(u32(s0) << 2);
        at = 0x490000;
        a1 = s1;
        v0 = sx32(u32(v1) + 4);
        sw(u32(s3) + 0x604, u32(v0));
        fu[21] = lwu(u32(v1));
        v1 = lw(u32(s3) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s3) + 0x604, u32(v0));
        v0 = lw(0x48e048);   // the field manager
        fu[20] = lwu(u32(v1));
        s4 = lw(u32(s3) + 0x604);
        a0 = lw(u32(v0) + 0x74);
        a2 = 0;
        if(call.guest(0x118520,0x3a2508))return;   // the file found by name
    L_3a2508:;
        sw(u32(s2) + 0x24, u32(v0));
        a0 = lw(u32(s2) + 0x24);
        a1 = s4;
        if(a0 == 0) goto L_3a2540;
        a2 = s1;
        if(call.guest(0x132c88,0x3a2520))return;
    L_3a2520:;
        v0 = sx32(static_cast<uint32_t>(s32(s0) >> 1));
        if(s64(s0) < 0){
            v0 = sx32(u32(s0) + 1);
            v0 = sx32(static_cast<uint32_t>(s32(v0) >> 1));
        }
        sw(u32(s2) + 0x30, u32(v0));
        sw(u32(s2) + 0x28, fu[21]);
        sw(u32(s2) + 0x2c, fu[20]);
    }
L_3a2540:;
    at = 0x490000;
    v1 = lw(0x48e048);   // the field manager
    v0 = lw(u32(s3) + 0x420);
    v0 = sx32(u32(v0) >> 16);
    v0 = v0 & 0xffff;
    v1 = lw(u32(v1) + 0x14);
    if(v0 == 0){
        a0 = sx32(u32(v1) + 0x30);
    }else{
        a0 = sx32(u32(v1) + 0x240);
    }
    a1 = s2;
    if(call.guest(0x379cb0,0x3a2570))return;
L_3a2570:;
    ra = ld(u32(sp) + 0x60);
    fu[21] = lwu(u32(sp) + 4);
    call.load128(u32(sp) + 0x50, 20);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x40, 19);
    v0 = 1;
    call.load128(u32(sp) + 0x30, 18);
    call.load128(u32(sp) + 0x20, 17);
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0x70);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a25a0[]={
    {0x3a260c,0x2bff10},
    {0x3a26b0,0x379cb0},
};
}
// mod003::fn_3a25a0 (mod003 3a25a0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a25a0,"mod003::fn_3a25a0",0x27bdffc0u,kSites_3a25a0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a25a0:break;
    case 0x3a260c:goto L_3a260c;
    case 0x3a26b0:goto L_3a26b0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x40);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    s1 = a0;
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    s0 = lbu(u32(v1));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0x30, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0x34, fu[0]);
    v0 = lw(u32(a0) + 0x604);
    fu[0] = lwu(u32(v0));
    a0 = 0x40;
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0x38, fu[0]);
    if(call.guest(0x2bff10,0x3a260c))return;
L_3a260c:;
    a0 = 0x160000;
    if(v0 != 0){
        v1 = 0x160000;
        a0 = 0x15bee0;
        a2 = 0x160000;
        sw(u32(v0), u32(a0));
        v1 = 0x15bef0;
        sw(u32(v0), u32(v1));
        a1 = 0x160000;
        sw(u32(v0) + 4, 0);
        a0 = 0x160000;
        a2 = 0x15bf00;
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        v1 = 0x30000;
        sb(u32(v0) + 0xe, 0);
        a1 = 0x15d720;
        sb(u32(v0) + 0xf, 0);
        a0 = 0x15d920;
        sw(u32(v0) + 0x10, 0);
        v1 = 0x30049;
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
        sb(u32(v0) + 0x30, u32(s0));
        call.load128(u32(sp) + 0x30, 3);
        call.save128(u32(v0) + 0x20, 3);
    }
    at = 0x490000;
    a0 = lw(0x48e048);   // the field manager
    v1 = lw(u32(s1) + 0x420);
    v1 = sx32(u32(v1) >> 16);
    v1 = v1 & 0xffff;
    a0 = lw(u32(a0) + 0x14);
    if(v1 == 0){
        a0 = sx32(u32(a0) + 0x30);
    }else{
        a0 = sx32(u32(a0) + 0x240);
    }
    a1 = v0;
    if(call.guest(0x379cb0,0x3a26b0))return;
L_3a26b0:;
    ra = ld(u32(sp) + 0x20);
    v0 = 1;
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x40);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a26d0[]={
    {0x3a2710,0x37ae70,true},
};
}
// mod003::fn_3a26d0 (mod003 3a26d0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a26d0,"mod003::fn_3a26d0",0x27bdfff0u,kSites_3a26d0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a26d0:break;
    case 0x3a2710:goto L_3a2710;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    at = a1 < 5 ? 1 : 0;
    sd(u32(sp), ra);
    v0 = 0;
    if(at == 0){
        v0 = lw(u32(a0) + 0x604);
        v0 = lw(u32(v0) + 0x10);
        v0 = 0 < v0 ? 1 : 0;
    }
    v0 = v0 & 0xff;
    a2 = v0 | 2;
    at = 0x490000;
    a1 = lw(u32(a0) + 0x604);
    fu[12] = 0;
    v0 = lw(0x48e048);   // the field manager
    a0 = lw(u32(v0) + 0x14);
    if(call.direct(0x37ae70,0x3a2710))return;
L_3a2710:;
    ra = ld(u32(sp));
    v0 = 1;
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a2800[]={
    {0x3a2818,0x3ee110},
    {0x3a2848,0x2bff10},
    {0x3a28d8,0},
};
}
// mod003::fn_3a2800 (mod003 3a2800): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a2800,"mod003::fn_3a2800",0x27bdffd0u,kSites_3a2800)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a2800:break;
    case 0x3a2818:goto L_3a2818;
    case 0x3a2848:goto L_3a2848;
    case 0x3a28d8:goto L_3a28d8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    s1 = a0;
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a2818))return;
L_3a2818:;
    s0 = v0;
    if(s0 != 0){
        v0 = lw(u32(s0) + 0x18);
        v0 = v0 & 8;
        if(v0 != 0) goto L_3a2840;
    }
    v0 = 1;
    goto L_3a28e0;
L_3a2840:;
    a0 = 0x20;
    if(call.guest(0x2bff10,0x3a2848))return;
L_3a2848:;
    if(v0 != 0){
        t1 = lw(u32(s1) + 0x604);
        t0 = 0x160000;
        a3 = 0x160000;
        a2 = 0x160000;
        a1 = 0x160000;
        a0 = 0x160000;
        v1 = 0x10000;
        t0 = 0x15bee0;
        a3 = 0x15bef0;
        a2 = 0x15bf00;
        a1 = 0x15d720;
        a0 = 0x15dd20;
        t1 = lw(u32(t1));
        v1 = 0x100b0;
        sw(u32(v0), u32(t0));
        sw(u32(v0), u32(a3));
        sw(u32(v0) + 4, 0);
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        sb(u32(v0) + 0xe, 0);
        sb(u32(v0) + 0xf, 0);
        sw(u32(v0) + 0x10, 0);
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
        sw(u32(v0) + 0x1c, u32(t1));
    }
    t9 = lw(u32(s0) + 0x168);
    a1 = v0;
    a0 = sx32(u32(s0) + 0x158);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3a28d8))return;
L_3a28d8:;
    v0 = 1;
L_3a28e0:;
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a2900[]={
    {0x3a2914,0x3ee110},
    {0x3a2950,0x42ffe0,true},
};
}
// mod003::fn_3a2900 (mod003 3a2900): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a2900,"mod003::fn_3a2900",0x27bdffe0u,kSites_3a2900)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a2900:break;
    case 0x3a2914:goto L_3a2914;
    case 0x3a2950:goto L_3a2950;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    s0 = a0;
    if(call.guest(0x3ee110,0x3a2914))return;
L_3a2914:;
    if(v0 != 0){
        v1 = lw(u32(v0) + 0x18);
        v1 = v1 & 8;
        if(v1 != 0) goto L_3a2938;
    }
    v0 = 1;
    goto L_3a2958;
L_3a2938:;
    v1 = lw(u32(s0) + 0x604);
    a0 = v0;
    v0 = sx32(u32(v1) + 4);
    sw(u32(s0) + 0x604, u32(v0));
    a1 = lw(u32(v1));
    if(call.direct(0x42ffe0,0x3a2950))return;
L_3a2950:;
    v0 = 1;
L_3a2958:;
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a2970[]={
    {0x3a2984,0x3ee110},
    {0x3a29cc,0x430070,true},
    {0x3a29e0,0x4300c0,true},
};
}
// mod003::fn_3a2970 (mod003 3a2970): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a2970,"mod003::fn_3a2970",0x27bdffe0u,kSites_3a2970)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a2970:break;
    case 0x3a2984:goto L_3a2984;
    case 0x3a29cc:goto L_3a29cc;
    case 0x3a29e0:goto L_3a29e0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    s0 = a0;
    if(call.guest(0x3ee110,0x3a2984))return;
L_3a2984:;
    if(v0 != 0){
        v1 = lw(u32(v0) + 0x18);
        v1 = v1 & 8;
        if(v1 != 0) goto L_3a29a8;
    }
    v0 = 1;
    goto L_3a29e8;
L_3a29a8:;
    a1 = lw(u32(s0) + 0x604);
    v1 = -1;
    a0 = sx32(u32(a1) + 4);
    sw(u32(s0) + 0x604, u32(a0));
    a1 = lw(u32(a1));
    a0 = v0;
    if(a1 == v1){
        if(call.direct(0x430070,0x3a29cc))return;
    L_3a29cc:;
    }else{
        a0 = v0;
        if(call.direct(0x4300c0,0x3a29e0))return;
    }
L_3a29e0:;
    v0 = 1;
L_3a29e8:;
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a2a00[]={
    {0x3a2a14,0x3ee110},
    {0x3a2a78,0},
    {0x3a2aa8,0},
};
}
// mod003::fn_3a2a00 (mod003 3a2a00): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a2a00,"mod003::fn_3a2a00",0x27bdffe0u,kSites_3a2a00)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a2a00:break;
    case 0x3a2a14:goto L_3a2a14;
    case 0x3a2a78:goto L_3a2a78;
    case 0x3a2aa8:goto L_3a2aa8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    s0 = a0;
    if(call.guest(0x3ee110,0x3a2a14))return;
L_3a2a14:;
    if(v0 != 0){
        v1 = lw(u32(v0) + 0x18);
        v1 = v1 & 8;
        if(v1 != 0) goto L_3a2a38;
    }
    v0 = 1;
    goto L_3a2ad8;
L_3a2a38:;
    at = 0x490000;
    v1 = lw(0x48e048);   // the field manager
    v1 = lw(u32(v1) + 0x28);
    v1 = lw(u32(v1) + 0x610);
    if(v1 == 0){
        v0 = 1;
    }else{
        a1 = lw(u32(v0) + 0x14);
        v0 = lw(u32(s0) + 0x604);
        v0 = lw(u32(v0));
        v0 = v0 & 1;
        a2 = sx32(u32(v1) + 0x590);
        if(v0 != 0){
            a0 = 0;
            v1 = -1;
            for(;;){
            L_3a2a78:;
                v0 = lw(u32(a2));
                if(a1 == v0){
                    sw(u32(a2), u32(v1));
                }
                a0 = sx32(u32(a0) + 1);
                v0 = s64(a0) < 4ll ? 1u : 0u;
                a2 = sx32(u32(a2) + 4);
                if(v0 == 0)break;
                if(call.checkpoint(32,0x3a2a78)){call.left=true;return;}
            }
        }else{
            a0 = 0;
            v1 = a2;
            for(;;){
            L_3a2aa8:;
                v0 = lw(u32(v1));
                {const bool c=s64(v0) >= 0; v0 = sx32(u32(a0) << 2);
                    if(!c){
                        v0 = sx32(u32(a2) + u32(v0));
                        sw(u32(v0), u32(a1));
                        goto L_3a2ad0;
                    }
                }
                a0 = sx32(u32(a0) + 1);
                v0 = s64(a0) < 4ll ? 1u : 0u;
                v1 = sx32(u32(v1) + 4);
                if(v0 == 0)break;
                if(call.checkpoint(32,0x3a2aa8)){call.left=true;return;}
            }
        }
    L_3a2ad0:;
        v0 = 1;
    }
L_3a2ad8:;
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a2af0[]={
    {0x3a2b08,0x3ee110},
    {0x3a2b28,0x2bff10},
    {0x3a2bb8,0},
};
}
// mod003::fn_3a2af0 (mod003 3a2af0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a2af0,"mod003::fn_3a2af0",0x27bdffd0u,kSites_3a2af0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a2af0:break;
    case 0x3a2b08:goto L_3a2b08;
    case 0x3a2b28:goto L_3a2b28;
    case 0x3a2bb8:goto L_3a2bb8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    s1 = a0;
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a2b08))return;
L_3a2b08:;
    s0 = v0;
    if(s0 == 0){
        v0 = 1;
    }else{
        a0 = 0x20;
        if(call.guest(0x2bff10,0x3a2b28))return;
    L_3a2b28:;
        if(v0 != 0){
            t1 = lw(u32(s1) + 0x604);
            t0 = 0x160000;
            a3 = 0x160000;
            a2 = 0x160000;
            a1 = 0x160000;
            a0 = 0x160000;
            v1 = 0x10000;
            t0 = 0x15bee0;
            a3 = 0x15bef0;
            a2 = 0x15bf00;
            a1 = 0x15d720;
            a0 = 0x15dde0;
            t1 = lw(u32(t1));
            v1 = 0x10043;
            sw(u32(v0), u32(t0));
            sw(u32(v0), u32(a3));
            sw(u32(v0) + 4, 0);
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            sb(u32(v0) + 0xe, 0);
            sb(u32(v0) + 0xf, 0);
            sw(u32(v0) + 0x10, 0);
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
            sw(u32(v0) + 0x1c, u32(t1));
        }
        t9 = lw(u32(s0) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s0) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a2bb8))return;
    L_3a2bb8:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a2be0[]={
    {0x3a2c10,0x3ee110},
    {0x3a2c68,0},
    {0x3a2c7c,0x384890,true},
};
}
// mod003::fn_3a2be0 (mod003 3a2be0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a2be0,"mod003::fn_3a2be0",0x27bdff80u,kSites_3a2be0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a2be0:break;
    case 0x3a2c10:goto L_3a2c10;
    case 0x3a2c68:goto L_3a2c68;
    case 0x3a2c7c:goto L_3a2c7c;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x80);
    sd(u32(sp) + 0x70, ra);
    call.save128(u32(sp) + 0x60, 22);
    call.save128(u32(sp) + 0x50, 21);
    s6 = a0;
    call.save128(u32(sp) + 0x40, 20);
    s5 = a1;
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a2c10))return;
L_3a2c10:;
    if(v0 != 0){
        v1 = lw(u32(v0) + 0x18);
        v1 = v1 & 0x800;
        if(v1 != 0) goto L_3a2c30;
    }
    v0 = 1;
    goto L_3a2cd8;
L_3a2c30:;
    s2 = v0;
    at = 0x490000;
    a0 = lw(u32(s6) + 0x604);
    v0 = lw(0x48e048);   // the field manager
    v1 = 0xffffffff80000000ull;
    s1 = 0;
    a0 = lw(u32(a0));
    s3 = lw(u32(v0) + 4);
    at = 0 < s5 ? 1 : 0;
    v0 = a0 & v1;
    s4 = 0 < v0 ? 1 : 0;
    if(at != 0){
        s0 = s2;
        for(;;){
        L_3a2c68:;
            v0 = lw(u32(s6) + 0x604);
            a0 = s3;
            a1 = lhu(u32(v0));
            a2 = 0x800;
            if(call.direct(0x384890,0x3a2c7c))return;
        L_3a2c7c:;
            at = s64(s1) < 24ll ? 1u : 0u;
            if(v0 != 0){
                if(at == 0) goto L_3a2cb0;
                sw(u32(s0) + 0x5c0, u32(v0));
                a0 = lbu(u32(s2) + 0x650);
                v0 = s4 & 1;
                v1 = sx32(u32(v0) << 7);
                v0 = -129;
                v0 = a0 & v0;
                v0 = v0 | v1;
                sb(u32(s2) + 0x650, u32(v0));
            }
        L_3a2cb0:;
            v1 = lw(u32(s6) + 0x604);
            s1 = sx32(u32(s1) + 1);
            s0 = sx32(u32(s0) + 4);
            v0 = s1 < s5 ? 1 : 0;
            v1 = sx32(u32(v1) + 4);
            sw(u32(s6) + 0x604, u32(v1));
            if(v0 == 0)break;
            if(call.checkpoint(32,0x3a2c68)){call.left=true;return;}
        }
    }
    v0 = 1;
L_3a2cd8:;
    ra = ld(u32(sp) + 0x70);
    call.load128(u32(sp) + 0x60, 22);
    call.load128(u32(sp) + 0x50, 21);
    call.load128(u32(sp) + 0x40, 20);
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x80);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a2d00[]={
    {0x3a2d18,0x3ee110},
    {0x3a2d48,0x2bff10},
    {0x3a2df0,0},
};
}
// mod003::fn_3a2d00 (mod003 3a2d00): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a2d00,"mod003::fn_3a2d00",0x27bdffd0u,kSites_3a2d00)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a2d00:break;
    case 0x3a2d18:goto L_3a2d18;
    case 0x3a2d48:goto L_3a2d48;
    case 0x3a2df0:goto L_3a2df0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    s1 = a0;
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a2d18))return;
L_3a2d18:;
    s0 = v0;
    if(s0 != 0){
        v0 = lw(u32(s0) + 0x18);
        v0 = v0 & 0x800;
        if(v0 != 0) goto L_3a2d40;
    }
    v0 = 1;
    goto L_3a2df8;
L_3a2d40:;
    a0 = 0x20;
    if(call.guest(0x2bff10,0x3a2d48))return;
L_3a2d48:;
    if(v0 != 0){
        t1 = lw(u32(s1) + 0x604);
        t0 = 0x160000;
        a3 = 0x160000;
        a2 = 0x160000;
        a1 = 0x160000;
        a0 = 0x160000;
        v1 = 0x10000;
        t0 = 0x15bee0;
        a3 = 0x15bef0;
        a2 = 0x15bf00;
        a1 = 0x15d720;
        a0 = 0x15dec0;
        t1 = lw(u32(t1));
        v1 = 0x1009e;
        sw(u32(v0), u32(t0));
        sw(u32(v0), u32(a3));
        sw(u32(v0) + 4, 0);
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        sb(u32(v0) + 0xe, 0);
        sb(u32(v0) + 0xf, 0);
        sw(u32(v0) + 0x10, 0);
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
        sw(u32(v0) + 0x1c, u32(t1));
    }
    v1 = 0x3f800000;
    if(v0 == 0){
        v0 = 1;
        sw(u32(s1) + 0x14, u32(v1));
    }else{
        t9 = lw(u32(s0) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s0) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a2df0))return;
    L_3a2df0:;
        v0 = 1;
    }
L_3a2df8:;
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a2e10[]={
    {0x3a2e38,0x3ee110},
    {0x3a2ec8,0x2bff10},
    {0x3a2f68,0x2173d0},
    {0x3a2f80,0},
};
}
// mod003::fn_3a2e10 (mod003 3a2e10): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a2e10,"mod003::fn_3a2e10",0x27bdff90u,kSites_3a2e10)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a2e10:break;
    case 0x3a2e38:goto L_3a2e38;
    case 0x3a2ec8:goto L_3a2ec8;
    case 0x3a2f68:goto L_3a2f68;
    case 0x3a2f80:goto L_3a2f80;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x70);
    sd(u32(sp) + 0x50, ra);
    call.save128(u32(sp) + 0x40, 19);
    call.save128(u32(sp) + 0x30, 18);
    s3 = a0;
    call.save128(u32(sp) + 0x20, 17);
    call.save128(u32(sp) + 0x10, 16);
    s1 = a1;
    sw(u32(sp), fu[20]);
    if(call.guest(0x3ee110,0x3a2e38))return;
L_3a2e38:;
    s2 = v0;
    if(s2 != 0){
        v0 = lw(u32(s2) + 0x18);
        v0 = v0 & 0x800;
        if(v0 != 0) goto L_3a2e60;
    }
    v0 = 1;
    goto L_3a2f88;
L_3a2e60:;
    v1 = lw(u32(s3) + 0x604);
    a1 = sx32(u32(sp) + 0x64);
    a0 = sx32(u32(sp) + 0x68);
    fu[20] = 0;
    at = s1 < 2 ? 1 : 0;
    v0 = sx32(u32(v1) + 4);
    sw(u32(s3) + 0x604, u32(v0));
    v0 = lw(u32(v1));
    sw(u32(sp) + 0x60, 0);
    s0 = 0 < v0 ? 1 : 0;
    sw(u32(a1), 0);
    sw(u32(a0), 0);
    sw(u32(sp) + 0x6c, 0);
    if(at == 0){
        v0 = lw(u32(s3) + 0x604);
        fu[20] = lwu(u32(v0));
        fu[0] = lwu(u32(v0) + 4);
        sw(u32(sp) + 0x60, fu[0]);
        v0 = sx32(u32(v0) + 8);
        fu[0] = lwu(u32(v0));
        sw(u32(a1), fu[0]);
        fu[0] = lwu(u32(v0) + 4);
        sw(u32(a0), fu[0]);
    }
    a0 = 0x40;
    if(call.guest(0x2bff10,0x3a2ec8))return;
L_3a2ec8:;
    s1 = v0;
    if(v0 != 0){
        v1 = 0x160000;
        v0 = 0x160000;
        v1 = 0x15bee0;
        t0 = 0x160000;
        sw(u32(s1), u32(v1));
        v0 = 0x15bef0;
        sw(u32(s1), u32(v0));
        v1 = 0x160000;
        sw(u32(s1) + 4, 0);
        a3 = 0x160000;
        v1 = 0x15bf00;
        sw(u32(s1) + 8, 0);
        sw(u32(s1), u32(v1));
        v0 = 0x10000;
        sb(u32(s1) + 0xe, 0);
        a2 = 0x100a6;
        sb(u32(s1) + 0xf, 0);
        a1 = s0 & 1;
        t0 = 0x15d720;
        sw(u32(s1) + 0x10, 0);
        sw(u32(s1), u32(t0));
        a3 = 0x15e080;
        sw(u32(s1) + 0x18, 0);
        v1 = -2;
        sw(u32(s1), u32(a3));
        v0 = 0x3f800000;
        sw(u32(s1) + 0x18, u32(a2));
        s0 = s1;
        a2 = lbu(u32(s1) + 0x30);
        a0 = sx32(u32(s1) + 0x20);
        v1 = a2 & v1;
        v1 = v1 | a1;
        sb(u32(s1) + 0x30, u32(v1));
        sw(u32(s1) + 0x1c, fu[20]);
        call.load128(u32(sp) + 0x60, 3);
        call.save128(u32(s1) + 0x20, 3);
        sw(u32(s1) + 0x2c, u32(v0));
        if(call.guest(0x2173d0,0x3a2f68))return;
    }
L_3a2f68:;
    t9 = lw(u32(s2) + 0x168);
    a1 = s1;
    a0 = sx32(u32(s2) + 0x158);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3a2f80))return;
L_3a2f80:;
    v0 = 1;
L_3a2f88:;
    ra = ld(u32(sp) + 0x50);
    call.load128(u32(sp) + 0x40, 19);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x30, 18);
    call.load128(u32(sp) + 0x20, 17);
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0x70);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a2fb0[]={
    {0x3a2fc8,0x3ee110},
    {0x3a2ff8,0x2bff10},
    {0x3a3088,0},
};
}
// mod003::fn_3a2fb0 (mod003 3a2fb0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a2fb0,"mod003::fn_3a2fb0",0x27bdffd0u,kSites_3a2fb0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a2fb0:break;
    case 0x3a2fc8:goto L_3a2fc8;
    case 0x3a2ff8:goto L_3a2ff8;
    case 0x3a3088:goto L_3a3088;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    s1 = a0;
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a2fc8))return;
L_3a2fc8:;
    s0 = v0;
    if(s0 != 0){
        v0 = lw(u32(s0) + 0x18);
        v0 = v0 & 0x800;
        if(v0 != 0) goto L_3a2ff0;
    }
    v0 = 1;
    goto L_3a3090;
L_3a2ff0:;
    a0 = 0x20;
    if(call.guest(0x2bff10,0x3a2ff8))return;
L_3a2ff8:;
    if(v0 != 0){
        t1 = lw(u32(s1) + 0x604);
        t0 = 0x160000;
        a3 = 0x160000;
        a2 = 0x160000;
        a1 = 0x160000;
        a0 = 0x160000;
        v1 = 0x10000;
        t0 = 0x15bee0;
        a3 = 0x15bef0;
        a2 = 0x15bf00;
        a1 = 0x15d720;
        a0 = 0x15e0a0;
        t1 = lw(u32(t1));
        v1 = 0x100a5;
        sw(u32(v0), u32(t0));
        sw(u32(v0), u32(a3));
        sw(u32(v0) + 4, 0);
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        sb(u32(v0) + 0xe, 0);
        sb(u32(v0) + 0xf, 0);
        sw(u32(v0) + 0x10, 0);
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
        sw(u32(v0) + 0x1c, u32(t1));
    }
    t9 = lw(u32(s0) + 0x168);
    a1 = v0;
    a0 = sx32(u32(s0) + 0x158);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3a3088))return;
L_3a3088:;
    v0 = 1;
L_3a3090:;
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a30b0[]={
    {0x3a30c4,0x3ee110},
};
}
// mod003::fn_3a30b0 (mod003 3a30b0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a30b0,"mod003::fn_3a30b0",0x27bdffe0u,kSites_3a30b0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a30b0:break;
    case 0x3a30c4:goto L_3a30c4;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    s0 = a0;
    if(call.guest(0x3ee110,0x3a30c4))return;
L_3a30c4:;
    if(v0 != 0){
        v1 = lw(u32(v0) + 0x18);
        v1 = v1 & 8;
        if(v1 != 0) goto L_3a30e8;
    }
    v0 = 1;
    goto L_3a3108;
L_3a30e8:;
    a0 = lw(u32(s0) + 0x604);
    v1 = lw(u32(v0) + 0x76c);
    fu[0] = lwu(u32(a0));
    sw(u32(v1) + 0x64, fu[0]);
    v0 = lw(u32(v0) + 0x770);
    sw(u32(v0) + 0x64, fu[0]);
    v0 = 1;
L_3a3108:;
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a3120[]={
    {0x3a3148,0},
    {0x3a3184,0},
};
}
// mod003::fn_3a3120 (mod003 3a3120): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a3120,"mod003::fn_3a3120",0x27bdffc0u,kSites_3a3120)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a3120:break;
    case 0x3a3148:goto L_3a3148;
    case 0x3a3184:goto L_3a3184;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x40);
    at = 0x490000;
    sd(u32(sp) + 0x30, ra);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    s2 = a0;
    call.save128(u32(sp), 16);
    v0 = lw(0x48e048);   // the field manager
    s1 = lw(u32(v0) + 4);
    s0 = s1;
L_3a3148:;
    s0 = lw(u32(s0) + 8);
    if(s1 != s0){
        v0 = lw(u32(s0) + 0x18);
        v0 = v0 & 0x20;
        if(v0 == 0){if(call.checkpoint(32,0x3a3148)){call.left=true;return;} goto L_3a3148;}
        v0 = lw(u32(s2) + 0x604);
        a0 = s0;
        t9 = lw(u32(s0));
        v0 = lw(u32(v0));
        t9 = lw(u32(t9) + 0x40);
        v0 = v0 & 1;
        a1 = 0 < v0 ? 1 : 0;
        if(call.guest(u32(t9),0x3a3184))return;
    L_3a3184:;
        if(call.checkpoint(32,0x3a3148)){call.left=true;return;}
        goto L_3a3148;
    }
    ra = ld(u32(sp) + 0x30);
    call.load128(u32(sp) + 0x20, 18);
    v0 = 1;
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x40);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a31b0[]={
    {0x3a31c4,0x3ee110},
    {0x3a3214,0x43b4d0,true},
};
}
// mod003::fn_3a31b0 (mod003 3a31b0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a31b0,"mod003::fn_3a31b0",0x27bdffe0u,kSites_3a31b0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a31b0:break;
    case 0x3a31c4:goto L_3a31c4;
    case 0x3a3214:goto L_3a3214;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    s0 = a0;
    if(call.guest(0x3ee110,0x3a31c4))return;
L_3a31c4:;
    if(v0 != 0){
        v1 = lw(u32(v0) + 0x18);
        v1 = v1 & 8;
        if(v1 != 0) goto L_3a31e8;
    }
    v0 = 1;
    goto L_3a3218;
L_3a31e8:;
    v1 = lw(u32(s0) + 0x604);
    a0 = sx32(u32(v0) + 0x3b0);
    fu[13] = 0;
    v0 = sx32(u32(v1) + 4);
    sw(u32(s0) + 0x604, u32(v0));
    fu[12] = lwu(u32(v1));
    v1 = lw(u32(s0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s0) + 0x604, u32(v0));
    a1 = lw(u32(v1));
    if(call.direct(0x43b4d0,0x3a3214))return;
L_3a3214:;
    v0 = 1;
L_3a3218:;
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a3230[]={
    {0x3a3258,0},
    {0x3a3298,0},
};
}
// mod003::fn_3a3230 (mod003 3a3230): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a3230,"mod003::fn_3a3230",0x27bdffc0u,kSites_3a3230)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a3230:break;
    case 0x3a3258:goto L_3a3258;
    case 0x3a3298:goto L_3a3298;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x40);
    at = 0x490000;
    sd(u32(sp) + 0x30, ra);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    s2 = a0;
    call.save128(u32(sp), 16);
    v0 = lw(0x48e048);   // the field manager
    s1 = lw(u32(v0) + 4);
    s0 = s1;
L_3a3258:;
    s0 = lw(u32(s0) + 8);
    if(s1 != s0){
        v0 = lw(u32(s0) + 0x18);
        v0 = v0 & 0x20;
        if(v0 == 0){if(call.checkpoint(32,0x3a3258)){call.left=true;return;} goto L_3a3258;}
        v0 = lw(u32(s2) + 0x604);
        a0 = s0;
        t9 = lw(u32(s0));
        a2 = 1;
        v0 = lw(u32(v0));
        t9 = lw(u32(t9) + 0x38);
        v0 = v0 & 1;
        a1 = 0 < v0 ? 1 : 0;
        if(call.guest(u32(t9),0x3a3298))return;
    L_3a3298:;
        if(call.checkpoint(32,0x3a3258)){call.left=true;return;}
        goto L_3a3258;
    }
    ra = ld(u32(sp) + 0x30);
    call.load128(u32(sp) + 0x20, 18);
    v0 = 1;
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x40);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a32c0[]={
    {0x3a32dc,0x3ee110},
    {0x3a3308,0x2bff10},
    {0x3a33a4,0x132c88},
    {0x3a33d8,0},
};
}
// mod003::fn_3a32c0 (mod003 3a32c0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a32c0,"mod003::fn_3a32c0",0x27bdffc0u,kSites_3a32c0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a32c0:break;
    case 0x3a32dc:goto L_3a32dc;
    case 0x3a3308:goto L_3a3308;
    case 0x3a33a4:goto L_3a33a4;
    case 0x3a33d8:goto L_3a33d8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x40);
    sd(u32(sp) + 0x30, ra);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    s2 = a0;
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a32dc))return;
L_3a32dc:;
    s1 = v0;
    if(s1 != 0){
        v0 = lw(u32(s1) + 0x18);
        v0 = v0 & 8;
        if(v0 != 0) goto L_3a3300;
    }
    v0 = 1;
    goto L_3a33e0;
L_3a3300:;
    a0 = 0x30;
    if(call.guest(0x2bff10,0x3a3308))return;
L_3a3308:;
    s0 = v0;
    if(v0 != 0){
        t4 = lw(u32(s2) + 0x604);
        t3 = 0x160000;
        t2 = 0x160000;
        t1 = 0x160000;
        t0 = 0x160000;
        a3 = 0x160000;
        v0 = 0x10000;
        t3 = 0x15bee0;
        v1 = 0x100ec;
        t2 = 0x15bef0;
        t1 = 0x15bf00;
        t0 = 0x15d720;
        a1 = sx32(u32(t4) + 4);
        a3 = 0x15de00;
        t4 = lw(u32(t4));
        v0 = -2;
        a0 = sx32(u32(s0) + 0x1c);
        a2 = 0x10;
        sw(u32(s0), u32(t3));
        sw(u32(s0), u32(t2));
        t3 = t4 & 1;
        sw(u32(s0) + 4, 0);
        t2 = 0 < t3 ? 1 : 0;
        sw(u32(s0) + 8, 0);
        sw(u32(s0), u32(t1));
        sb(u32(s0) + 0xe, 0);
        sb(u32(s0) + 0xf, 0);
        sw(u32(s0) + 0x10, 0);
        sw(u32(s0), u32(t0));
        sw(u32(s0) + 0x18, 0);
        sw(u32(s0), u32(a3));
        sw(u32(s0) + 0x18, u32(v1));
        v1 = lbu(u32(s0) + 0x2d);
        v0 = v1 & v0;
        v0 = v0 | t2;
        sb(u32(s0) + 0x2d, u32(v0));
        if(call.guest(0x132c88,0x3a33a4))return;
    L_3a33a4:;
        sb(u32(s0) + 0x2c, 0);
    }
    v1 = 0x3f800000;
    if(s0 == 0){
        v0 = 1;
        sw(u32(s2) + 0x14, u32(v1));
    }else{
        t9 = lw(u32(s1) + 0x168);
        a1 = s0;
        a0 = sx32(u32(s1) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a33d8))return;
    L_3a33d8:;
        v0 = 1;
    }
L_3a33e0:;
    ra = ld(u32(sp) + 0x30);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x40);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a3400[]={
    {0x3a3414,0x3ee110},
};
}
// mod003::fn_3a3400 (mod003 3a3400): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a3400,"mod003::fn_3a3400",0x27bdffe0u,kSites_3a3400)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a3400:break;
    case 0x3a3414:goto L_3a3414;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    s0 = a0;
    if(call.guest(0x3ee110,0x3a3414))return;
L_3a3414:;
    if(v0 != 0){
        v1 = lw(u32(v0) + 0x18);
        v1 = v1 & 2;
        if(v1 != 0) goto L_3a3438;
    }
    v0 = 1;
    goto L_3a3448;
L_3a3438:;
    v1 = lw(u32(s0) + 0x604);
    fu[0] = lwu(u32(v1));
    sw(u32(v0) + 0x29c, fu[0]);
    v0 = 1;
L_3a3448:;
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a3460[]={
    {0x3a3494,0x414280,true},
};
}
// mod003::fn_3a3460 (mod003 3a3460): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a3460,"mod003::fn_3a3460",0x27bdfff0u,kSites_3a3460)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a3460:break;
    case 0x3a3494:goto L_3a3494;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    at = 0x490000;
    sd(u32(sp), ra);
    v0 = lw(0x48e048);   // the field manager
    v1 = lw(u32(v0) + 0x18);
    if(v1 != 0){
        v0 = lw(u32(a0) + 0x604);
        v0 = lw(u32(v0));
        a0 = v1;
        v0 = v0 & 1;
        a1 = 0 < v0 ? 1 : 0;
        if(call.direct(0x414280,0x3a3494))return;
    L_3a3494:;
    }
    ra = ld(u32(sp));
    v0 = 1;
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a34b0[]={
    {0x3a34c8,0x3ee110},
    {0x3a34f8,0x2bff10},
    {0x3a35a0,0},
};
}
// mod003::fn_3a34b0 (mod003 3a34b0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a34b0,"mod003::fn_3a34b0",0x27bdffd0u,kSites_3a34b0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a34b0:break;
    case 0x3a34c8:goto L_3a34c8;
    case 0x3a34f8:goto L_3a34f8;
    case 0x3a35a0:goto L_3a35a0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    s1 = a0;
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a34c8))return;
L_3a34c8:;
    s0 = v0;
    if(s0 != 0){
        v0 = lw(u32(s0) + 0x18);
        v0 = v0 & 2;
        if(v0 != 0) goto L_3a34f0;
    }
    v0 = 1;
    goto L_3a35a8;
L_3a34f0:;
    a0 = 0x20;
    if(call.guest(0x2bff10,0x3a34f8))return;
L_3a34f8:;
    if(v0 != 0){
        t1 = lw(u32(s1) + 0x604);
        t0 = 0x160000;
        a3 = 0x160000;
        a2 = 0x160000;
        a1 = 0x160000;
        a0 = 0x160000;
        v1 = 0x10000;
        t0 = 0x15bee0;
        a3 = 0x15bef0;
        a2 = 0x15bf00;
        a1 = 0x15d720;
        a0 = 0x15de20;
        t1 = lw(u32(t1));
        v1 = 0x100e1;
        sw(u32(v0), u32(t0));
        sw(u32(v0), u32(a3));
        sw(u32(v0) + 4, 0);
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        sb(u32(v0) + 0xe, 0);
        sb(u32(v0) + 0xf, 0);
        sw(u32(v0) + 0x10, 0);
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
        sw(u32(v0) + 0x1c, u32(t1));
    }
    v1 = 0x3f800000;
    if(v0 == 0){
        v0 = 1;
        sw(u32(s1) + 0x14, u32(v1));
    }else{
        t9 = lw(u32(s0) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s0) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a35a0))return;
    L_3a35a0:;
        v0 = 1;
    }
L_3a35a8:;
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a35c0[]={
    {0x3a35d8,0x3ee110},
    {0x3a3608,0x2bff10},
    {0x3a36b0,0},
};
}
// mod003::fn_3a35c0 (mod003 3a35c0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a35c0,"mod003::fn_3a35c0",0x27bdffd0u,kSites_3a35c0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a35c0:break;
    case 0x3a35d8:goto L_3a35d8;
    case 0x3a3608:goto L_3a3608;
    case 0x3a36b0:goto L_3a36b0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    s1 = a0;
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a35d8))return;
L_3a35d8:;
    s0 = v0;
    if(s0 != 0){
        v0 = lw(u32(s0) + 0x18);
        v0 = v0 & 2;
        if(v0 != 0) goto L_3a3600;
    }
    v0 = 1;
    goto L_3a36b8;
L_3a3600:;
    a0 = 0x20;
    if(call.guest(0x2bff10,0x3a3608))return;
L_3a3608:;
    if(v0 != 0){
        t1 = lw(u32(s1) + 0x604);
        t0 = 0x160000;
        a3 = 0x160000;
        a2 = 0x160000;
        a1 = 0x160000;
        a0 = 0x160000;
        v1 = 0x10000;
        t0 = 0x15bee0;
        a3 = 0x15bef0;
        a2 = 0x15bf00;
        a1 = 0x15d720;
        a0 = 0x15de40;
        fu[0] = lwu(u32(t1));
        v1 = 0x100e0;
        sw(u32(v0), u32(t0));
        sw(u32(v0), u32(a3));
        sw(u32(v0) + 4, 0);
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        sb(u32(v0) + 0xe, 0);
        sb(u32(v0) + 0xf, 0);
        sw(u32(v0) + 0x10, 0);
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
        sw(u32(v0) + 0x1c, fu[0]);
    }
    v1 = 0x3f800000;
    if(v0 == 0){
        v0 = 1;
        sw(u32(s1) + 0x14, u32(v1));
    }else{
        t9 = lw(u32(s0) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s0) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a36b0))return;
    L_3a36b0:;
        v0 = 1;
    }
L_3a36b8:;
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a36d0[]={
    {0x3a36e8,0x3ee110},
    {0x3a3718,0x2bff10},
    {0x3a37c0,0},
};
}
// mod003::fn_3a36d0 (mod003 3a36d0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a36d0,"mod003::fn_3a36d0",0x27bdffd0u,kSites_3a36d0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a36d0:break;
    case 0x3a36e8:goto L_3a36e8;
    case 0x3a3718:goto L_3a3718;
    case 0x3a37c0:goto L_3a37c0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    s1 = a0;
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a36e8))return;
L_3a36e8:;
    s0 = v0;
    if(s0 != 0){
        v0 = lw(u32(s0) + 0x18);
        v0 = v0 & 2;
        if(v0 != 0) goto L_3a3710;
    }
    v0 = 1;
    goto L_3a37c8;
L_3a3710:;
    a0 = 0x20;
    if(call.guest(0x2bff10,0x3a3718))return;
L_3a3718:;
    if(v0 != 0){
        t1 = lw(u32(s1) + 0x604);
        t0 = 0x160000;
        a3 = 0x160000;
        a2 = 0x160000;
        a1 = 0x160000;
        a0 = 0x160000;
        v1 = 0x10000;
        t0 = 0x15bee0;
        a3 = 0x15bef0;
        a2 = 0x15bf00;
        a1 = 0x15d720;
        a0 = 0x15de60;
        t1 = lw(u32(t1));
        v1 = 0x100d5;
        sw(u32(v0), u32(t0));
        sw(u32(v0), u32(a3));
        sw(u32(v0) + 4, 0);
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        sb(u32(v0) + 0xe, 0);
        sb(u32(v0) + 0xf, 0);
        sw(u32(v0) + 0x10, 0);
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
        sw(u32(v0) + 0x1c, u32(t1));
    }
    v1 = 0x3f800000;
    if(v0 == 0){
        v0 = 1;
        sw(u32(s1) + 0x14, u32(v1));
    }else{
        t9 = lw(u32(s0) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s0) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a37c0))return;
    L_3a37c0:;
        v0 = 1;
    }
L_3a37c8:;
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a37e0[]={
    {0x3a38b8,0},
    {0x3a38e4,0x382a00,true},
    {0x3a3918,0x39d6c0,true},
};
}
// mod003::fn_3a37e0 (mod003 3a37e0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a37e0,"mod003::fn_3a37e0",0x27bdffb0u,kSites_3a37e0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a37e0:break;
    case 0x3a38b8:goto L_3a38b8;
    case 0x3a38e4:goto L_3a38e4;
    case 0x3a3918:goto L_3a3918;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x50);
    at = 0x490000;
    sd(u32(sp) + 0x40, ra);
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    s3 = a0;
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    v0 = lw(0x48e048);   // the field manager
    a0 = lw(u32(v0) + 0x30);
    v0 = lw(u32(a0) + 0x18);
    v1 = sx32(u32(v0) + 1);
    v0 = s64(v1) < 128ll ? 1u : 0u;
    if(v0 == 0){
        v1 = 0;
    }
    v0 = lw(u32(a0) + 0x14);
    {const bool c=v0 == v1; v0 = 1;
        if(!c){
        }else{
            v0 = lw(u32(a0) + 0x224);
            v1 = sx32(u32(v0) + 1);
            v0 = s64(v1) < 128ll ? 1u : 0u;
            if(v0 == 0){
                v1 = 0;
            }
            v0 = lw(u32(a0) + 0x220);
            {const bool c=v0 == v1; v0 = 1;
                if(!c){
                    goto L_3a3870;
                }
            }
            v0 = 0;
        }
    }
L_3a3870:;
    v1 = 0x3f800000;
    if(v0 != 0){
        v0 = 0;
        sw(u32(s3) + 0x14, u32(v1));
    }else{
        v1 = lw(u32(s3) + 0x604);
        at = 0x490000;
        v0 = sx32(u32(v1) + 4);
        sw(u32(s3) + 0x604, u32(v0));
        s2 = lw(u32(v1));
        v1 = lw(0x48e048);   // the field manager
        at = a1 < 2 ? 1 : 0;
        s1 = lw(u32(v1) + 0x1c);
        if(at == 0){
            s0 = sx32(u32(a1) - 1);
            if(s64(s0) <= 0) goto L_3a3918;
            for(;;){
            L_3a38b8:;
                v1 = lw(u32(s3) + 0x604);
                a0 = s1;
                v0 = sx32(u32(v1) + 4);
                sw(u32(s3) + 0x604, u32(v0));
                a1 = lw(u32(v1));
                v1 = lw(u32(s3) + 0x604);
                v0 = sx32(u32(v1) + 4);
                sw(u32(s3) + 0x604, u32(v0));
                a2 = lw(u32(v1));
                a3 = s2;
                if(call.direct(0x382a00,0x3a38e4))return;
            L_3a38e4:;
                s0 = sx32(u32(s0) - 2);
                if(s64(s0) <= 0)break;
                if(call.checkpoint(32,0x3a38b8)){call.left=true;return;}
            }
        }else{
            v0 = -1;
            if(s2 == v0) goto L_3a3918;
            a0 = lw(u32(v1) + 0x24);
            a1 = s2;
            a2 = 0;
            a3 = 0;
            if(call.direct(0x39d6c0,0x3a3918))return;
        }
    L_3a3918:;
        v0 = 1;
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
constexpr vp2s::decomp::Site kSites_3a3940[]={
    {0x3a39ac,0x39d700,true},
    {0x3a39e8,0},
    {0x3a3a08,0},
    {0x3a3a50,0},
    {0x3a3a70,0},
};
}
// mod003::fn_3a3940 (mod003 3a3940): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a3940,"mod003::fn_3a3940",0x27bdffb0u,kSites_3a3940)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a3940:break;
    case 0x3a39ac:goto L_3a39ac;
    case 0x3a39e8:goto L_3a39e8;
    case 0x3a3a08:goto L_3a3a08;
    case 0x3a3a50:goto L_3a3a50;
    case 0x3a3a70:goto L_3a3a70;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x50);
    at = 0x490000;
    sd(u32(sp) + 0x40, ra);
    v0 = -65;
    call.save128(u32(sp) + 0x30, 19);
    v1 = 0x40;
    call.save128(u32(sp) + 0x20, 18);
    a2 = 0;
    call.save128(u32(sp) + 0x10, 17);
    a3 = 0;
    call.save128(u32(sp), 16);
    s1 = a0;
    a1 = lw(0x48e048);   // the field manager
    t0 = lw(u32(a1) + 0x68);
    at = 0x490000;
    a1 = lbu(u32(t0) + 0x24);
    v0 = a1 & v0;
    v0 = v0 | v1;
    sb(u32(t0) + 0x24, u32(v0));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(0x48e048);   // the field manager
    s0 = lw(u32(v1));
    a0 = lw(u32(v0) + 0x24);
    a1 = s0;
    if(call.direct(0x39d700,0x3a39ac))return;
L_3a39ac:;
    v1 = v0 & 0xff;
    v0 = 0xff;
    if(v1 != v0){
        v0 = 5;
        {const bool c=v1 == v0; v0 = 0xfe; if(c){goto L_3a3a38;}}
        if(v1 != v0){
            goto L_3a3a98;
        }
        at = 0x490000;
        v0 = lw(0x48e048);   // the field manager
        s3 = lw(u32(v0) + 0x20);
        s2 = sx32(u32(s3) + 0x14);
    L_3a39e8:;
        s2 = lw(u32(s2) + 8);
        v0 = sx32(u32(s3) + 0x14);
        if(v0 != s2){
            t9 = lw(u32(s2));
            t9 = lw(u32(t9) + 0x28);
            a0 = s2;
            if(call.guest(u32(t9),0x3a3a08))return;
        L_3a3a08:;
            v0 = v0 & 0xff;
            if(v0 != 0){if(call.checkpoint(32,0x3a39e8)){call.left=true;return;} goto L_3a39e8;}
            v0 = lw(u32(s2) + 0x38);
            v1 = 0x3f800000;
            if(s0 != v0){if(call.checkpoint(32,0x3a39e8)){call.left=true;return;} goto L_3a39e8;}
            v0 = 0;
            sw(u32(s1) + 0x14, u32(v1));
            goto L_3a3ab0;
        }
        v0 = 1;
        goto L_3a3ab0;
    L_3a3a38:;
        v0 = 1;
        goto L_3a3ab0;
    }
    at = 0x490000;
    v0 = lw(0x48e048);   // the field manager
    s3 = lw(u32(v0) + 0x20);
    s2 = sx32(u32(s3) + 0x14);
    for(;;){
    L_3a3a50:;
        s2 = lw(u32(s2) + 8);
        v0 = sx32(u32(s3) + 0x14);
        if(v0 == s2) goto L_3a3aa8;
        t9 = lw(u32(s2));
        t9 = lw(u32(t9) + 0x28);
        a0 = s2;
        if(call.guest(u32(t9),0x3a3a70))return;
    L_3a3a70:;
        v0 = v0 & 0xff;
        if(v0 != 0){if(call.checkpoint(32,0x3a3a50)){call.left=true;return;} goto L_3a3a50;}
        v0 = lw(u32(s2) + 0x38);
        v1 = 0x3f800000;
        if(s0 == v0)break;
        if(call.checkpoint(32,0x3a3a50)){call.left=true;return;}
    }
    v0 = 0;
    sw(u32(s1) + 0x14, u32(v1));
    goto L_3a3ab0;
L_3a3a98:;
    v0 = 0x3f800000;
    sw(u32(s1) + 0x14, u32(v0));
    v0 = 0;
    goto L_3a3ab0;
L_3a3aa8:;
    v0 = 1;
L_3a3ab0:;
    ra = ld(u32(sp) + 0x40);
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x50);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a3ad0[]={
    {0x3a3af0,0x2bff10},
    {0x3a3b00,0x3a3b90,true},
    {0x3a3b38,0},
    {0x3a3b6c,0},
};
}
// mod003::fn_3a3ad0 (mod003 3a3ad0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a3ad0,"mod003::fn_3a3ad0",0x27bdffd0u,kSites_3a3ad0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a3ad0:break;
    case 0x3a3af0:goto L_3a3af0;
    case 0x3a3b00:goto L_3a3b00;
    case 0x3a3b38:goto L_3a3b38;
    case 0x3a3b6c:goto L_3a3b6c;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    v0 = lw(u32(a0) + 0x604);
    s1 = lw(u32(v0));
    a0 = 0x6c;
    if(call.guest(0x2bff10,0x3a3af0))return;
L_3a3af0:;
    s0 = v0;
    if(v0 != 0){
        a0 = s0;
        if(call.direct(0x3a3b90,0x3a3b00))return;
    L_3a3b00:;
        v1 = 0x160000;
        v0 = 0x160000;
        v1 = 0x15f340;
        v0 = 0x15f36c;
        sw(u32(s0), u32(v1));
        sw(u32(s0) + 0x18, u32(v0));
        sb(u32(s0) + 0x14, 0);
        sw(u32(s0) + 0x48, 0);
    }
    t9 = lw(u32(s0));
    a1 = s1;
    a0 = s0;
    t9 = lw(u32(t9) + 0x50);
    a2 = 0;
    if(call.guest(u32(t9),0x3a3b38))return;
L_3a3b38:;
    if(v0 == 0){
        v0 = 1;
    }else{
        at = 0x490000;
        v0 = lw(0x48e048);   // the field manager
        a1 = s0;
        a2 = -1;
        v0 = lw(u32(v0) + 0x20);
        t9 = lw(u32(v0) + 0x24);
        t9 = lw(u32(t9) + 0x24);
        a0 = sx32(u32(v0) + 0x14);
        if(call.guest(u32(t9),0x3a3b6c))return;
    L_3a3b6c:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

// mod003::fn_3a3cd0 (mod003 3a3cd0): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3a3cd0,"mod003::fn_3a3cd0",leaf,v0,0x8c840604u)
{
    VP2S_LIFTED_NAMES;
    a0 = lw(u32(a0) + 0x604);
    at = 0x490000;
    v1 = lw(0x48e048);   // the field manager
    v0 = 1;
    a0 = lw(u32(a0));
    at = 0x360000;
    sw(0x35dc40, u32(a0));
    sw(u32(v1) + 0xd4, u32(a0));
    return;
}

// mod003::fn_3a3d00 (mod003 3a3d00): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3a3d00,"mod003::fn_3a3d00",leaf,v0,0x03e00008u)
{
    VP2S_LIFTED_NAMES;
    v0 = 1;
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a3d10[]={
    {0x3a3d24,0x3ee110},
    {0x3a3d58,0x4320e0,true},
};
}
// mod003::fn_3a3d10 (mod003 3a3d10): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a3d10,"mod003::fn_3a3d10",0x27bdffe0u,kSites_3a3d10)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a3d10:break;
    case 0x3a3d24:goto L_3a3d24;
    case 0x3a3d58:goto L_3a3d58;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    s0 = a0;
    if(call.guest(0x3ee110,0x3a3d24))return;
L_3a3d24:;
    if(v0 != 0){
        v1 = lw(u32(v0) + 0x18);
        v1 = v1 & 8;
        if(v1 != 0) goto L_3a3d48;
    }
    v0 = 1;
    goto L_3a3d60;
L_3a3d48:;
    v1 = lw(u32(s0) + 0x604);
    a1 = lb(u32(v1));
    a0 = v0;
    if(call.direct(0x4320e0,0x3a3d58))return;
L_3a3d58:;
    v0 = 1;
L_3a3d60:;
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

// mod003::fn_3a3d70 (mod003 3a3d70): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3a3d70,"mod003::fn_3a3d70",leaf,v0,0x03e00008u)
{
    VP2S_LIFTED_NAMES;
    v0 = 1;
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a3d80[]={
    {0x3a3dac,0x3ee110},
    {0x3a3e54,0x384890,true},
    {0x3a3eb8,0},
    {0x3a3ed4,0x396c00,true},
};
}
// mod003::fn_3a3d80 (mod003 3a3d80): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a3d80,"mod003::fn_3a3d80",0x27bdff60u,kSites_3a3d80)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a3d80:break;
    case 0x3a3dac:goto L_3a3dac;
    case 0x3a3e54:goto L_3a3e54;
    case 0x3a3eb8:goto L_3a3eb8;
    case 0x3a3ed4:goto L_3a3ed4;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0xa0);
    sd(u32(sp) + 0x60, ra);
    call.save128(u32(sp) + 0x50, 21);
    call.save128(u32(sp) + 0x40, 20);
    s5 = a0;
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    s2 = a1;
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a3dac))return;
L_3a3dac:;
    s4 = v0;
    if(s4 == 0){
        v0 = 1;
    }else{
        v1 = lw(u32(s5) + 0x604);
        s1 = sx32(u32(sp) + 0x94);
        s0 = sx32(u32(sp) + 0x98);
        at = s2 < 2 ? 1 : 0;
        v0 = sx32(u32(v1) + 4);
        sw(u32(s5) + 0x604, u32(v0));
        a1 = lw(u32(v1));
        v1 = lw(u32(s5) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s5) + 0x604, u32(v0));
        s3 = lw(u32(v1));
        sw(u32(sp) + 0x90, 0);
        sw(u32(s1), 0);
        sw(u32(s0), 0);
        sw(u32(sp) + 0x9c, 0);
        if(at == 0){
            v1 = lw(u32(s5) + 0x604);
            v0 = sx32(u32(v1) + 4);
            sw(u32(s5) + 0x604, u32(v0));
            fu[0] = lwu(u32(v1));
            sw(u32(sp) + 0x90, fu[0]);
            v1 = lw(u32(s5) + 0x604);
            v0 = sx32(u32(v1) + 4);
            sw(u32(s5) + 0x604, u32(v0));
            fu[0] = lwu(u32(v1));
            sw(u32(s1), fu[0]);
            v1 = lw(u32(s5) + 0x604);
            v0 = sx32(u32(v1) + 4);
            sw(u32(s5) + 0x604, u32(v0));
            fu[0] = lwu(u32(v1));
            sw(u32(s0), fu[0]);
        }
        at = 0x490000;
        v0 = lw(0x48e048);   // the field manager
        a0 = lw(u32(v0) + 4);
        a2 = 2;
        if(call.direct(0x384890,0x3a3e54))return;
    L_3a3e54:;
        s2 = v0;
        if(s2 == 0){
            v0 = 1;
            goto L_3a3f60;
        }
        a0 = s4;
        fu[1] = lwu(u32(sp) + 0x90);
        fu[0] = lwu(u32(s2) + 0xa0);
        fu[0] = bozo::fadd(ctx, fu[1], fu[0]);
        sw(u32(sp) + 0x90, fu[0]);
        fu[1] = lwu(u32(s2) + 0xa4);
        fu[0] = lwu(u32(s1));
        fu[0] = bozo::fadd(ctx, fu[0], fu[1]);
        sw(u32(s1), fu[0]);
        fu[1] = lwu(u32(s2) + 0xa8);
        fu[0] = lwu(u32(s0));
        fu[0] = bozo::fadd(ctx, fu[0], fu[1]);
        sw(u32(s0), fu[0]);
        call.load128(u32(sp) + 0x90, 2);
        call.save128(u32(sp) + 0x70, 2);
        call.save128(u32(sp) + 0x80, 2);
        t9 = lw(u32(s4));
        t9 = lw(u32(t9) + 0x48);
        a1 = sx32(u32(sp) + 0x90);
        if(call.guest(u32(t9),0x3a3eb8))return;
    L_3a3eb8:;
        v0 = s3 & 2;
        if(v0 == 0){
            fu[12] = 0;
            a0 = s4;
            a1 = sx32(u32(s2) + 0xb0);
            if(call.direct(0x396c00,0x3a3ed4))return;
        L_3a3ed4:;
        }
        v0 = s3 & 1;
        if(v0 != 0){
            v0 = lw(u32(s4) + 0x18);
            v0 = v0 & 8;
            if(v0 == 0) goto L_3a3f58;
            v0 = lw(u32(s2) + 0x18);
            v0 = v0 & 8;
            if(v0 == 0) goto L_3a3f58;
            v0 = lw(u32(s2) + 0x488);
            if(v0 == 0){
                v0 = 0;
                goto L_3a3f60;
            }
            v1 = lw(u32(v0) + 0x7c);
            if(v1 == 0){
                v0 = 0;
                goto L_3a3f60;
            }
            v0 = lw(u32(v1) + 0x34);
            fu[1] = lwu(u32(v1) + 0x4c);
            fu[2] = lwu(u32(v0) + 0x64);
            fu[0] = bozo::fdiv(ctx, fu[1], fu[2]);
            fu[0] = bozo::ps2f::toInt(fu[0]);
            fu[0] = bozo::ps2f::fromInt(fu[0]);
            fu[0] = bozo::fmul(ctx, fu[0], fu[2]);
            fu[0] = bozo::fsub(ctx, fu[1], fu[0]);
            sw(u32(v1) + 0x4c, fu[0]);
        }
    L_3a3f58:;
        v0 = 1;
    }
L_3a3f60:;
    ra = ld(u32(sp) + 0x60);
    call.load128(u32(sp) + 0x50, 21);
    call.load128(u32(sp) + 0x40, 20);
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0xa0);
    return;
}

// mod003::fn_3a3f90 (mod003 3a3f90): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3a3f90,"mod003::fn_3a3f90",leaf,v0,0x03e00008u)
{
    VP2S_LIFTED_NAMES;
    v0 = 1;
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a3fa0[]={
    {0x3a3fc8,0x3ee110},
    {0x3a4020,0x2bff10},
    {0x3a40c0,0},
};
}
// mod003::fn_3a3fa0 (mod003 3a3fa0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a3fa0,"mod003::fn_3a3fa0",0x27bdffa0u,kSites_3a3fa0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a3fa0:break;
    case 0x3a3fc8:goto L_3a3fc8;
    case 0x3a4020:goto L_3a4020;
    case 0x3a40c0:goto L_3a40c0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x60);
    sd(u32(sp) + 0x50, ra);
    call.save128(u32(sp) + 0x40, 20);
    call.save128(u32(sp) + 0x30, 19);
    s4 = a0;
    call.save128(u32(sp) + 0x20, 18);
    s3 = a1;
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a3fc8))return;
L_3a3fc8:;
    s2 = v0;
    if(s2 != 0){
        v0 = lw(u32(s2) + 0x18);
        v0 = v0 & 8;
        if(v0 != 0) goto L_3a3ff0;
    }
    v0 = 1;
    goto L_3a40c8;
L_3a3ff0:;
    v1 = lw(u32(s4) + 0x604);
    at = s3 < 2 ? 1 : 0;
    v0 = sx32(u32(v1) + 4);
    sw(u32(s4) + 0x604, u32(v0));
    s1 = lw(u32(v1));
    s0 = 3;
    if(at == 0){
        v0 = lw(u32(s4) + 0x604);
        s0 = lw(u32(v0));
    }
    a0 = 0x24;
    if(call.guest(0x2bff10,0x3a4020))return;
L_3a4020:;
    a0 = 0x160000;
    if(v0 != 0){
        v1 = 0x160000;
        a0 = 0x15bee0;
        a2 = 0x160000;
        sw(u32(v0), u32(a0));
        v1 = 0x15bef0;
        sw(u32(v0), u32(v1));
        a1 = 0x160000;
        sw(u32(v0) + 4, 0);
        a0 = 0x160000;
        a2 = 0x15bf00;
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        v1 = 0x10000;
        sb(u32(v0) + 0xe, 0);
        a1 = 0x15d720;
        sb(u32(v0) + 0xf, 0);
        a0 = 0x15dea0;
        sw(u32(v0) + 0x10, 0);
        v1 = 0x1009f;
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
        sw(u32(v0) + 0x1c, u32(s1));
        sw(u32(v0) + 0x20, u32(s0));
    }
    v1 = 0x3f800000;
    if(v0 == 0){
        v0 = 1;
        sw(u32(s4) + 0x14, u32(v1));
    }else{
        t9 = lw(u32(s2) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s2) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a40c0))return;
    L_3a40c0:;
        v0 = 1;
    }
L_3a40c8:;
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
constexpr vp2s::decomp::Site kSites_3a40f0[]={
    {0x3a4118,0x2bff10},
    {0x3a4128,0x41de30,true},
    {0x3a4130,0x2bff10},
    {0x3a4140,0x3a4610,true},
    {0x3a41c0,0},
    {0x3a4360,0x257580},
    {0x3a4510,0x258050},
    {0x3a452c,0x258050},
    {0x3a45b4,0},
    {0x3a45cc,0},
    {0x3a45ec,0},
};
}
// mod003::fn_3a40f0 (mod003 3a40f0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a40f0,"mod003::fn_3a40f0",0x27bdffa0u,kSites_3a40f0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a40f0:break;
    case 0x3a4118:goto L_3a4118;
    case 0x3a4128:goto L_3a4128;
    case 0x3a4130:goto L_3a4130;
    case 0x3a4140:goto L_3a4140;
    case 0x3a41c0:goto L_3a41c0;
    case 0x3a4360:goto L_3a4360;
    case 0x3a4510:goto L_3a4510;
    case 0x3a452c:goto L_3a452c;
    case 0x3a45b4:goto L_3a45b4;
    case 0x3a45cc:goto L_3a45cc;
    case 0x3a45ec:goto L_3a45ec;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x60);
    sd(u32(sp) + 0x40, ra);
    call.save128(u32(sp) + 0x30, 18);
    call.save128(u32(sp) + 0x20, 17);
    s2 = a0;
    call.save128(u32(sp) + 0x10, 16);
    a0 = 0x490;
    sw(u32(sp) + 4, fu[21]);
    sw(u32(sp), fu[20]);
    if(call.guest(0x2bff10,0x3a4118))return;
L_3a4118:;
    s1 = v0;
    if(v0 != 0){
        a0 = s1;
        if(call.direct(0x41de30,0x3a4128))return;
    }
L_3a4128:;
    a0 = 0x2e0;
    if(call.guest(0x2bff10,0x3a4130))return;
L_3a4130:;
    s0 = v0;
    if(v0 != 0){
        a0 = s0;
        if(call.direct(0x3a4610,0x3a4140))return;
    L_3a4140:;
        v0 = 0x160000;
        v0 = 0x15f800;
        sw(u32(s0), u32(v0));
    }
    v1 = lw(u32(s2) + 0x604);
    a0 = s0;
    v0 = sx32(u32(v1) + 4);
    sw(u32(s2) + 0x604, u32(v0));
    v0 = lw(u32(v1));
    sw(u32(s1) + 0x14, u32(v0));
    v1 = lw(u32(s2) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s2) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0x50, fu[0]);
    v1 = lw(u32(s2) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s2) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0x54, fu[0]);
    v1 = lw(u32(s2) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s2) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0x58, fu[0]);
    t9 = lw(u32(s0));
    t9 = lw(u32(t9) + 0x20);
    a1 = sx32(u32(sp) + 0x50);
    if(call.guest(u32(t9),0x3a41c0))return;
L_3a41c0:;
    v1 = lw(u32(s2) + 0x604);
    v0 = 2;
    v1 = lbu(u32(v1));
    sw(u32(s0) + 0x2c8, u32(v1));
    a0 = lw(u32(s2) + 0x604);
    v1 = sx32(u32(a0) + 4);
    sw(u32(s2) + 0x604, u32(v1));
    v1 = lw(u32(a0));
    v1 = sx32(u32(v1) >> 8);
    sb(u32(s0) + 0x297, u32(v1));
    v1 = lbu(u32(s0) + 0x297);
    {const bool c=v1 == v0; v0 = 1;
        if(!c){
            if(v1 != v0){
                if(v1 == 0) goto L_3a4210;
                goto L_3a4248;
            }
        L_3a4210:;
            fu[1] = lwu(u32(s0) + 0x268);
            fu[0] = lwu(u32(s0) + 0x27c);
            fu[0] = bozo::fdiv(ctx, fu[1], fu[0]);
            sw(u32(s0) + 0x280, fu[0]);
        }else{
            fu[0] = lwu(u32(s0) + 0x27c);
            fu[1] = lwu(u32(s0) + 0x268);
            fu[0] = bozo::fmul(ctx, fu[0], fu[0]);
            fu[1] = bozo::fmul(ctx, fu[1], fu[1]);
            fu[0] = bozo::fdiv(ctx, fu[1], fu[0]);
            sw(u32(s0) + 0x280, fu[0]);
        }
    }
L_3a4248:;
    v1 = lw(u32(s2) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s2) + 0x604, u32(v0));
    v0 = lw(u32(v1));
    sw(u32(s0) + 0x2cc, u32(v0));
    v1 = lw(u32(s2) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s2) + 0x604, u32(v0));
    v1 = lw(u32(v1));
    v0 = v1 & 1;
    {const bool c=v0 == 0; v0 = 1;
        if(!c){
            sb(u32(s0) + 0x299, u32(v0));
        }else{
            sb(u32(s0) + 0x299, 0);
        }
    }
    v0 = v1 & 4;
    {const bool c=v0 == 0; v0 = 1;
        if(!c){
            sb(u32(s0) + 0x29d, u32(v0));
        }else{
            sb(u32(s0) + 0x29d, 0);
        }
    }
    v0 = v1 & 0x10;
    {const bool c=v0 == 0; v0 = 1;
        if(!c){
            sb(u32(s0) + 0x294, u32(v0));
        }else{
            sb(u32(s0) + 0x294, 0);
        }
    }
    v0 = v1 & 0x20;
    {const bool c=v0 == 0; v0 = 1;
        if(!c){
            sb(u32(s0) + 0x295, u32(v0));
        }else{
            sb(u32(s0) + 0x295, 0);
        }
    }
    v0 = v1 & 0x40;
    {const bool c=v0 == 0; v0 = 1;
        if(!c){
            sb(u32(s0) + 0x29a, u32(v0));
        }else{
            sb(u32(s0) + 0x29a, 0);
        }
    }
    v0 = v1 & 0x80;
    {const bool c=v0 == 0; v0 = 1;
        if(!c){
            sb(u32(s0) + 0x296, u32(v0));
        }else{
            sb(u32(s0) + 0x296, 0);
        }
    }
    v0 = v1 & 0x100;
    {const bool c=v0 == 0; v0 = 1;
        if(!c){
            sb(u32(s0) + 0x298, u32(v0));
        }else{
            sb(u32(s0) + 0x298, 0);
        }
    }
    v1 = lw(u32(s2) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s2) + 0x604, u32(v0));
    fu[12] = lwu(u32(v1));
    a0 = s0;
    if(call.guest(0x257580,0x3a4360))return;
L_3a4360:;
    v1 = lw(u32(s2) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s2) + 0x604, u32(v0));
    a0 = lw(u32(v1));
    v0 = a0 & 0xff;
    v1 = sx32(u32(v0) >> 1);
    if(s64(v0) >= 0){
        fu[0] = u32(v0);
        fu[1] = bozo::ps2f::fromInt(fu[0]);
    }else{
        v0 = v0 & 1;
        v1 = v1 | v0;
        fu[0] = u32(v1);
        fu[1] = bozo::ps2f::fromInt(fu[0]);
        fu[1] = bozo::fadd(ctx, fu[1], fu[1]);
    }
    v1 = 0x437f0000;
    v0 = sx32(u32(a0) >> 8);
    fu[0] = u32(v1);
    v0 = v0 & 0xff;
    fu[0] = bozo::fdiv(ctx, fu[1], fu[0]);
    sw(u32(s0) + 0x220, fu[0]);
    if(s64(v0) >= 0){
        fu[0] = u32(v0);
        fu[1] = bozo::ps2f::fromInt(fu[0]);
    }else{
        v1 = sx32(u32(v0) >> 1);
        v0 = v0 & 1;
        v1 = v1 | v0;
        fu[0] = u32(v1);
        fu[1] = bozo::ps2f::fromInt(fu[0]);
        fu[1] = bozo::fadd(ctx, fu[1], fu[1]);
    }
    v1 = 0x437f0000;
    v0 = sx32(u32(a0) >> 16);
    fu[0] = u32(v1);
    v0 = v0 & 0xff;
    fu[0] = bozo::fdiv(ctx, fu[1], fu[0]);
    sw(u32(s0) + 0x224, fu[0]);
    if(s64(v0) >= 0){
        fu[0] = u32(v0);
        fu[1] = bozo::ps2f::fromInt(fu[0]);
    }else{
        v1 = sx32(u32(v0) >> 1);
        v0 = v0 & 1;
        v1 = v1 | v0;
        fu[0] = u32(v1);
        fu[1] = bozo::ps2f::fromInt(fu[0]);
        fu[1] = bozo::fadd(ctx, fu[1], fu[1]);
    }
    v1 = 0x437f0000;
    v0 = 2;
    fu[0] = u32(v1);
    fu[0] = bozo::fdiv(ctx, fu[1], fu[0]);
    sw(u32(s0) + 0x228, fu[0]);
    a0 = lw(u32(s2) + 0x604);
    v1 = sx32(u32(a0) + 4);
    sw(u32(s2) + 0x604, u32(v1));
    fu[20] = lwu(u32(a0));
    a0 = lw(u32(s2) + 0x604);
    v1 = sx32(u32(a0) + 4);
    sw(u32(s2) + 0x604, u32(v1));
    fu[0] = lwu(u32(a0));
    sw(u32(s0) + 0x268, fu[0]);
    v1 = lbu(u32(s0) + 0x297);
    {const bool c=v1 == v0; v0 = 1;
        if(!c){
            if(v1 != v0){
                if(v1 == 0) goto L_3a4498;
                goto L_3a44d0;
            }
        L_3a4498:;
            fu[1] = lwu(u32(s0) + 0x268);
            fu[0] = lwu(u32(s0) + 0x27c);
            fu[0] = bozo::fdiv(ctx, fu[1], fu[0]);
            sw(u32(s0) + 0x280, fu[0]);
        }else{
            fu[0] = lwu(u32(s0) + 0x27c);
            fu[1] = lwu(u32(s0) + 0x268);
            fu[0] = bozo::fmul(ctx, fu[0], fu[0]);
            fu[1] = bozo::fmul(ctx, fu[1], fu[1]);
            fu[0] = bozo::fdiv(ctx, fu[1], fu[0]);
            sw(u32(s0) + 0x280, fu[0]);
        }
    }
L_3a44d0:;
    v1 = lw(u32(s2) + 0x604);
    a0 = s0;
    v0 = sx32(u32(v1) + 4);
    sw(u32(s2) + 0x604, u32(v0));
    fu[21] = lwu(u32(v1));
    v1 = lw(u32(s2) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s2) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    sw(u32(s0) + 0x284, fu[0]);
    v1 = lw(u32(s2) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s2) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    sw(u32(s0) + 0x260, fu[0]);
    if(call.guest(0x258050,0x3a4510))return;
L_3a4510:;
    v1 = lw(u32(s2) + 0x604);
    a0 = s0;
    v0 = sx32(u32(v1) + 4);
    sw(u32(s2) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    sw(u32(s0) + 0x278, fu[0]);
    if(call.guest(0x258050,0x3a452c))return;
L_3a452c:;
    sw(u32(s0) + 0x274, fu[20]);
    v0 = 2;
    sw(u32(s0) + 0x27c, fu[21]);
    v1 = lbu(u32(s0) + 0x297);
    {const bool c=v1 == v0; v0 = 1;
        if(!c){
            if(v1 != v0){
                if(v1 == 0) goto L_3a4560;
                goto L_3a4598;
            }
        L_3a4560:;
            fu[1] = lwu(u32(s0) + 0x268);
            fu[0] = lwu(u32(s0) + 0x27c);
            fu[0] = bozo::fdiv(ctx, fu[1], fu[0]);
            sw(u32(s0) + 0x280, fu[0]);
        }else{
            fu[0] = lwu(u32(s0) + 0x27c);
            fu[1] = lwu(u32(s0) + 0x268);
            fu[0] = bozo::fmul(ctx, fu[0], fu[0]);
            fu[1] = bozo::fmul(ctx, fu[1], fu[1]);
            fu[0] = bozo::fdiv(ctx, fu[1], fu[0]);
            sw(u32(s0) + 0x280, fu[0]);
        }
    }
L_3a4598:;
    at = 0x360000;
    a0 = lw(0x35de08);
    a1 = s0;
    t9 = lw(u32(a0) + 0x10);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3a45b4))return;
L_3a45b4:;
    sw(u32(s1) + 0x460, u32(s0));
    a1 = s0;
    t9 = lw(u32(s1));
    t9 = lw(u32(t9) + 0x9c);
    a0 = s1;
    if(call.guest(u32(t9),0x3a45cc))return;
L_3a45cc:;
    at = 0x490000;
    a1 = s1;
    v0 = lw(0x48e048);   // the field manager
    a0 = lw(u32(v0) + 4);
    t9 = lw(u32(a0) + 0x10);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3a45ec))return;
L_3a45ec:;
    ra = ld(u32(sp) + 0x40);
    fu[21] = lwu(u32(sp) + 4);
    call.load128(u32(sp) + 0x30, 18);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x20, 17);
    v0 = 1;
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0x60);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a4740[]={
    {0x3a4758,0x3ee110},
    {0x3a4788,0x2bff10},
    {0x3a4818,0},
};
}
// mod003::fn_3a4740 (mod003 3a4740): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a4740,"mod003::fn_3a4740",0x27bdffd0u,kSites_3a4740)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a4740:break;
    case 0x3a4758:goto L_3a4758;
    case 0x3a4788:goto L_3a4788;
    case 0x3a4818:goto L_3a4818;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    s1 = a0;
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a4758))return;
L_3a4758:;
    s0 = v0;
    if(s0 != 0){
        v0 = lw(u32(s0) + 0x18);
        v0 = v0 & 0x1000;
        if(v0 != 0) goto L_3a4780;
    }
    v0 = 1;
    goto L_3a4820;
L_3a4780:;
    a0 = 0x20;
    if(call.guest(0x2bff10,0x3a4788))return;
L_3a4788:;
    if(v0 != 0){
        t1 = lw(u32(s1) + 0x604);
        t0 = 0x160000;
        a3 = 0x160000;
        a2 = 0x160000;
        a1 = 0x160000;
        a0 = 0x160000;
        v1 = 0x10000;
        t0 = 0x15bee0;
        a3 = 0x15bef0;
        a2 = 0x15bf00;
        a1 = 0x15d720;
        a0 = 0x15dee0;
        t1 = lw(u32(t1));
        v1 = 0x100bf;
        sw(u32(v0), u32(t0));
        sw(u32(v0), u32(a3));
        sw(u32(v0) + 4, 0);
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        sb(u32(v0) + 0xe, 0);
        sb(u32(v0) + 0xf, 0);
        sw(u32(v0) + 0x10, 0);
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
        sw(u32(v0) + 0x1c, u32(t1));
    }
    t9 = lw(u32(s0) + 0x168);
    a1 = v0;
    a0 = sx32(u32(s0) + 0x158);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3a4818))return;
L_3a4818:;
    v0 = 1;
L_3a4820:;
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a4840[]={
    {0x3a4858,0x3ee110},
    {0x3a4888,0x2bff10},
    {0x3a4918,0},
};
}
// mod003::fn_3a4840 (mod003 3a4840): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a4840,"mod003::fn_3a4840",0x27bdffd0u,kSites_3a4840)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a4840:break;
    case 0x3a4858:goto L_3a4858;
    case 0x3a4888:goto L_3a4888;
    case 0x3a4918:goto L_3a4918;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    s1 = a0;
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a4858))return;
L_3a4858:;
    s0 = v0;
    if(s0 != 0){
        v0 = lw(u32(s0) + 0x18);
        v0 = v0 & 8;
        if(v0 != 0) goto L_3a4880;
    }
    v0 = 1;
    goto L_3a4920;
L_3a4880:;
    a0 = 0x20;
    if(call.guest(0x2bff10,0x3a4888))return;
L_3a4888:;
    if(v0 != 0){
        t1 = lw(u32(s1) + 0x604);
        t0 = 0x160000;
        a3 = 0x160000;
        a2 = 0x160000;
        a1 = 0x160000;
        a0 = 0x160000;
        v1 = 0x10000;
        t0 = 0x15bee0;
        a3 = 0x15bef0;
        a2 = 0x15bf00;
        a1 = 0x15d720;
        a0 = 0x15df00;
        t1 = lw(u32(t1));
        v1 = 0x100b9;
        sw(u32(v0), u32(t0));
        sw(u32(v0), u32(a3));
        sw(u32(v0) + 4, 0);
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        sb(u32(v0) + 0xe, 0);
        sb(u32(v0) + 0xf, 0);
        sw(u32(v0) + 0x10, 0);
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
        sw(u32(v0) + 0x1c, u32(t1));
    }
    t9 = lw(u32(s0) + 0x168);
    a1 = v0;
    a0 = sx32(u32(s0) + 0x158);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3a4918))return;
L_3a4918:;
    v0 = 1;
L_3a4920:;
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a4940[]={
    {0x3a496c,0x3ee110},
    {0x3a4a0c,0x2bff10},
    {0x3a4aa0,0},
};
}
// mod003::fn_3a4940 (mod003 3a4940): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a4940,"mod003::fn_3a4940",0x27bdffb0u,kSites_3a4940)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a4940:break;
    case 0x3a496c:goto L_3a496c;
    case 0x3a4a0c:goto L_3a4a0c;
    case 0x3a4aa0:goto L_3a4aa0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x50);
    sd(u32(sp) + 0x40, ra);
    call.save128(u32(sp) + 0x30, 17);
    call.save128(u32(sp) + 0x20, 16);
    s1 = a0;
    sw(u32(sp) + 0x10, fu[24]);
    sw(u32(sp) + 0xc, fu[23]);
    sw(u32(sp) + 8, fu[22]);
    sw(u32(sp) + 4, fu[21]);
    sw(u32(sp), fu[20]);
    if(call.guest(0x3ee110,0x3a496c))return;
L_3a496c:;
    s0 = v0;
    if(s0 != 0){
        v0 = lw(u32(s0) + 0x18);
        v0 = v0 & 8;
        if(v0 != 0) goto L_3a4990;
    }
    v0 = 1;
    goto L_3a4aa8;
L_3a4990:;
    v1 = lw(u32(s1) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s1) + 0x604, u32(v0));
    fu[24] = lwu(u32(v1));
    v1 = lw(u32(s1) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s1) + 0x604, u32(v0));
    fu[23] = lwu(u32(v1));
    v1 = lw(u32(s1) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s1) + 0x604, u32(v0));
    fu[22] = lwu(u32(v1));
    v1 = lw(u32(s1) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s1) + 0x604, u32(v0));
    v0 = lw(u32(s1) + 0x604);
    v0 = lw(u32(v0));
    fu[21] = lwu(u32(v1));
    if(s64(v0) >= 0){
        fu[0] = u32(v0);
        fu[20] = bozo::ps2f::fromInt(fu[0]);
    }else{
        v1 = sx32(u32(v0) >> 1);
        v0 = v0 & 1;
        v1 = v1 | v0;
        fu[0] = u32(v1);
        fu[20] = bozo::ps2f::fromInt(fu[0]);
        fu[20] = bozo::fadd(ctx, fu[20], fu[20]);
    }
    a0 = 0x30;
    if(call.guest(0x2bff10,0x3a4a0c))return;
L_3a4a0c:;
    a0 = 0x160000;
    if(v0 != 0){
        v1 = 0x160000;
        a0 = 0x15bee0;
        a2 = 0x160000;
        sw(u32(v0), u32(a0));
        v1 = 0x15bef0;
        sw(u32(v0), u32(v1));
        a1 = 0x160000;
        sw(u32(v0) + 4, 0);
        a0 = 0x160000;
        a2 = 0x15bf00;
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        v1 = 0x10000;
        sb(u32(v0) + 0xe, 0);
        a1 = 0x15d720;
        sb(u32(v0) + 0xf, 0);
        a0 = 0x15df20;
        sw(u32(v0) + 0x10, 0);
        v1 = 0x100b8;
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
        sw(u32(v0) + 0x1c, fu[24]);
        sw(u32(v0) + 0x20, fu[23]);
        sw(u32(v0) + 0x24, fu[22]);
        sw(u32(v0) + 0x28, fu[21]);
        sw(u32(v0) + 0x2c, fu[20]);
    }
    t9 = lw(u32(s0) + 0x168);
    a1 = v0;
    a0 = sx32(u32(s0) + 0x158);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3a4aa0))return;
L_3a4aa0:;
    v0 = 1;
L_3a4aa8:;
    ra = ld(u32(sp) + 0x40);
    call.load128(u32(sp) + 0x30, 17);
    fu[24] = lwu(u32(sp) + 0x10);
    call.load128(u32(sp) + 0x20, 16);
    fu[23] = lwu(u32(sp) + 0xc);
    fu[22] = lwu(u32(sp) + 8);
    fu[21] = lwu(u32(sp) + 4);
    fu[20] = lwu(u32(sp));
    sp = sx32(u32(sp) + 0x50);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a4ad0[]={
    {0x3a4af8,0x3ee110},
    {0x3a4b50,0x2bff10},
    {0x3a4be0,0x132e40},
    {0x3a4bf4,0x132c88},
    {0x3a4c10,0},
};
}
// mod003::fn_3a4ad0 (mod003 3a4ad0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a4ad0,"mod003::fn_3a4ad0",0x27bdffa0u,kSites_3a4ad0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a4ad0:break;
    case 0x3a4af8:goto L_3a4af8;
    case 0x3a4b50:goto L_3a4b50;
    case 0x3a4be0:goto L_3a4be0;
    case 0x3a4bf4:goto L_3a4bf4;
    case 0x3a4c10:goto L_3a4c10;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x60);
    sd(u32(sp) + 0x50, ra);
    call.save128(u32(sp) + 0x40, 20);
    call.save128(u32(sp) + 0x30, 19);
    s4 = a0;
    call.save128(u32(sp) + 0x20, 18);
    s3 = a1;
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a4af8))return;
L_3a4af8:;
    s2 = v0;
    if(s2 != 0){
        v0 = lw(u32(s2) + 0x18);
        v0 = v0 & 2;
        if(v0 != 0) goto L_3a4b20;
    }
    v0 = 1;
    goto L_3a4c18;
L_3a4b20:;
    v1 = lw(u32(s4) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s4) + 0x604, u32(v0));
    v0 = lw(u32(s2) + 0x18);
    v0 = v0 & 0x2000;
    s1 = lw(u32(v1));
    if(v0 != 0){
        v0 = 0xffffffff80000000ull;
        s1 = s1 | v0;
    }
    a0 = 0x34;
    if(call.guest(0x2bff10,0x3a4b50))return;
L_3a4b50:;
    s0 = v0;
    if(v0 != 0){
        at = s3 < 2 ? 1 : 0;
        a1 = 0;
        if(at == 0){
            a1 = lw(u32(s4) + 0x604);
        }
        v0 = 0x160000;
        a0 = 0x160000;
        v0 = 0x15bee0;
        v1 = 0x160000;
        sw(u32(s0), u32(v0));
        a0 = 0x15d720;
        v0 = 0x160000;
        v1 = 0x15df40;
        v0 = 0x15bef0;
        sw(u32(s0), u32(v0));
        v0 = 0x160000;
        sw(u32(s0) + 4, 0);
        v0 = 0x15bf00;
        sw(u32(s0) + 8, 0);
        sw(u32(s0), u32(v0));
        sb(u32(s0) + 0xe, 0);
        v0 = 0x10000;
        sb(u32(s0) + 0xf, 0);
        v0 = 0x100b6;
        sw(u32(s0) + 0x10, 0);
        sw(u32(s0), u32(a0));
        sw(u32(s0) + 0x18, 0);
        sw(u32(s0), u32(v1));
        sw(u32(s0) + 0x18, u32(v0));
        sw(u32(s0) + 0x1c, u32(s1));
        if(a1 == 0){
            a0 = sx32(u32(s0) + 0x20);
            a1 = 0;
            a2 = 0x11;
            if(call.guest(0x132e40,0x3a4be0))return;   // memset
        L_3a4be0:;
            goto L_3a4bf8;
        }
        a0 = sx32(u32(s0) + 0x20);
        a2 = 0x11;
        if(call.guest(0x132c88,0x3a4bf4))return;
    L_3a4bf4:;
    }
L_3a4bf8:;
    t9 = lw(u32(s2) + 0x168);
    a1 = s0;
    a0 = sx32(u32(s2) + 0x158);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3a4c10))return;
L_3a4c10:;
    v0 = 1;
L_3a4c18:;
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
constexpr vp2s::decomp::Site kSites_3a4c40[]={
    {0x3a4c50,0x3ee110},
    {0x3a4c9c,0},
    {0x3a4cb0,0},
};
}
// mod003::fn_3a4c40 (mod003 3a4c40): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a4c40,"mod003::fn_3a4c40",0x27bdffe0u,kSites_3a4c40)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a4c40:break;
    case 0x3a4c50:goto L_3a4c50;
    case 0x3a4c9c:goto L_3a4c9c;
    case 0x3a4cb0:goto L_3a4cb0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a4c50))return;
L_3a4c50:;
    s0 = v0;
    if(s0 != 0){
        v0 = lw(u32(s0) + 0x18);
        v0 = v0 & 4;
        if(v0 != 0) goto L_3a4c78;
    }
    v0 = 1;
    goto L_3a4cb8;
L_3a4c78:;
    v0 = -1;
    sw(u32(s0) + 0x458, u32(v0));
    a0 = lw(u32(s0) + 0x480);
    if(a0 != 0){
        t9 = lw(u32(a0) + 0x10);
        t9 = lw(u32(t9) + 0x38);
        if(call.guest(u32(t9),0x3a4c9c))return;
    L_3a4c9c:;
    }
    t9 = lw(u32(s0));
    t9 = lw(u32(t9) + 0xa8);
    a0 = s0;
    if(call.guest(u32(t9),0x3a4cb0))return;
L_3a4cb0:;
    v0 = 1;
L_3a4cb8:;
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a4cd0[]={
    {0x3a4ce0,0x3ee110},
    {0x3a4d00,0x2bff10},
    {0x3a4d80,0},
};
}
// mod003::fn_3a4cd0 (mod003 3a4cd0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a4cd0,"mod003::fn_3a4cd0",0x27bdffe0u,kSites_3a4cd0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a4cd0:break;
    case 0x3a4ce0:goto L_3a4ce0;
    case 0x3a4d00:goto L_3a4d00;
    case 0x3a4d80:goto L_3a4d80;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a4ce0))return;
L_3a4ce0:;
    s0 = v0;
    if(s0 == 0){
        v0 = 1;
    }else{
        a0 = 0x1c;
        if(call.guest(0x2bff10,0x3a4d00))return;
    L_3a4d00:;
        a0 = 0x160000;
        if(v0 != 0){
            v1 = 0x160000;
            a0 = 0x15bee0;
            a2 = 0x160000;
            sw(u32(v0), u32(a0));
            v1 = 0x15bef0;
            sw(u32(v0), u32(v1));
            a1 = 0x160000;
            sw(u32(v0) + 4, 0);
            a0 = 0x160000;
            a2 = 0x15bf00;
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            v1 = 0x10000;
            sb(u32(v0) + 0xe, 0);
            a1 = 0x15d720;
            sb(u32(v0) + 0xf, 0);
            a0 = 0x15df60;
            sw(u32(v0) + 0x10, 0);
            v1 = 0x100b3;
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
        }
        t9 = lw(u32(s0) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s0) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a4d80))return;
    L_3a4d80:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a4da0[]={
    {0x3a4db0,0x3ee110},
    {0x3a4dd0,0x2bff10},
    {0x3a4e50,0},
};
}
// mod003::fn_3a4da0 (mod003 3a4da0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a4da0,"mod003::fn_3a4da0",0x27bdffe0u,kSites_3a4da0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a4da0:break;
    case 0x3a4db0:goto L_3a4db0;
    case 0x3a4dd0:goto L_3a4dd0;
    case 0x3a4e50:goto L_3a4e50;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a4db0))return;
L_3a4db0:;
    s0 = v0;
    if(s0 == 0){
        v0 = 1;
    }else{
        a0 = 0x1c;
        if(call.guest(0x2bff10,0x3a4dd0))return;
    L_3a4dd0:;
        a0 = 0x160000;
        if(v0 != 0){
            v1 = 0x160000;
            a0 = 0x15bee0;
            a2 = 0x160000;
            sw(u32(v0), u32(a0));
            v1 = 0x15bef0;
            sw(u32(v0), u32(v1));
            a1 = 0x160000;
            sw(u32(v0) + 4, 0);
            a0 = 0x160000;
            a2 = 0x15bf00;
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            v1 = 0x10000;
            sb(u32(v0) + 0xe, 0);
            a1 = 0x15d720;
            sb(u32(v0) + 0xf, 0);
            a0 = 0x15df80;
            sw(u32(v0) + 0x10, 0);
            v1 = 0x100b2;
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
        }
        t9 = lw(u32(s0) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s0) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a4e50))return;
    L_3a4e50:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a4e70[]={
    {0x3a4e94,0x3ee110},
    {0x3a4ef0,0x2bff10},
    {0x3a4f80,0},
};
}
// mod003::fn_3a4e70 (mod003 3a4e70): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a4e70,"mod003::fn_3a4e70",0x27bdffa0u,kSites_3a4e70)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a4e70:break;
    case 0x3a4e94:goto L_3a4e94;
    case 0x3a4ef0:goto L_3a4ef0;
    case 0x3a4f80:goto L_3a4f80;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x60);
    sd(u32(sp) + 0x50, ra);
    call.save128(u32(sp) + 0x40, 20);
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    s0 = a0;
    if(call.guest(0x3ee110,0x3a4e94))return;
L_3a4e94:;
    s4 = v0;
    if(s4 == 0){
        v0 = 1;
    }else{
        v1 = lw(u32(s0) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s0) + 0x604, u32(v0));
        s3 = lw(u32(v1));
        v1 = lw(u32(s0) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s0) + 0x604, u32(v0));
        s2 = lw(u32(v1));
        v1 = lw(u32(s0) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s0) + 0x604, u32(v0));
        s1 = lw(u32(v1));
        v1 = lw(u32(s0) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s0) + 0x604, u32(v0));
        s0 = lw(u32(v1));
        a0 = 0x2c;
        if(call.guest(0x2bff10,0x3a4ef0))return;
    L_3a4ef0:;
        a0 = 0x160000;
        if(v0 != 0){
            v1 = 0x160000;
            a0 = 0x15bee0;
            a2 = 0x160000;
            sw(u32(v0), u32(a0));
            v1 = 0x15bef0;
            sw(u32(v0), u32(v1));
            a1 = 0x160000;
            sw(u32(v0) + 4, 0);
            a0 = 0x160000;
            a2 = 0x15bf00;
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            v1 = 0x10000;
            sb(u32(v0) + 0xe, 0);
            a1 = 0x15d720;
            sb(u32(v0) + 0xf, 0);
            a0 = 0x15dfa0;
            sw(u32(v0) + 0x10, 0);
            v1 = 0x100b1;
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
            sw(u32(v0) + 0x1c, u32(s3));
            sw(u32(v0) + 0x20, u32(s2));
            sw(u32(v0) + 0x24, u32(s1));
            sw(u32(v0) + 0x28, u32(s0));
        }
        t9 = lw(u32(s4) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s4) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a4f80))return;
    L_3a4f80:;
        v0 = 1;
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
constexpr vp2s::decomp::Site kSites_3a4fb0[]={
    {0x3a4fcc,0x3ee110},
    {0x3a5008,0x2bff10},
    {0x3a5090,0},
};
}
// mod003::fn_3a4fb0 (mod003 3a4fb0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a4fb0,"mod003::fn_3a4fb0",0x27bdffc0u,kSites_3a4fb0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a4fb0:break;
    case 0x3a4fcc:goto L_3a4fcc;
    case 0x3a5008:goto L_3a5008;
    case 0x3a5090:goto L_3a5090;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x40);
    sd(u32(sp) + 0x30, ra);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    s0 = a0;
    if(call.guest(0x3ee110,0x3a4fcc))return;
L_3a4fcc:;
    s2 = v0;
    if(s2 == 0){
        v0 = 1;
    }else{
        v1 = lw(u32(s0) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s0) + 0x604, u32(v0));
        s1 = lw(u32(v1));
        v1 = lw(u32(s0) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s0) + 0x604, u32(v0));
        s0 = lw(u32(v1));
        a0 = 0x24;
        if(call.guest(0x2bff10,0x3a5008))return;
    L_3a5008:;
        a0 = 0x160000;
        if(v0 != 0){
            v1 = 0x160000;
            a0 = 0x15bee0;
            a2 = 0x160000;
            sw(u32(v0), u32(a0));
            v1 = 0x15bef0;
            sw(u32(v0), u32(v1));
            a1 = 0x160000;
            sw(u32(v0) + 4, 0);
            a0 = 0x160000;
            a2 = 0x15bf00;
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            v1 = 0x10000;
            sb(u32(v0) + 0xe, 0);
            a1 = 0x15d720;
            sb(u32(v0) + 0xf, 0);
            a0 = 0x15dfc0;
            sw(u32(v0) + 0x10, 0);
            v1 = 0x1002c;
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
            sw(u32(v0) + 0x1c, u32(s1));
            sw(u32(v0) + 0x20, u32(s0));
        }
        t9 = lw(u32(s2) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s2) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a5090))return;
    L_3a5090:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x30);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x40);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a50b0[]={
    {0x3a50e8,0x3ee110},
    {0x3a5168,0x2bff10},
    {0x3a51f8,0x132c88},
    {0x3a5210,0x132e40},
    {0x3a5228,0},
};
}
// mod003::fn_3a50b0 (mod003 3a50b0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a50b0,"mod003::fn_3a50b0",0x27bdff60u,kSites_3a50b0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a50b0:break;
    case 0x3a50e8:goto L_3a50e8;
    case 0x3a5168:goto L_3a5168;
    case 0x3a51f8:goto L_3a51f8;
    case 0x3a5210:goto L_3a5210;
    case 0x3a5228:goto L_3a5228;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0xa0);
    sd(u32(sp) + 0x90, ra);
    call.save128(u32(sp) + 0x80, 30);
    call.save128(u32(sp) + 0x70, 23);
    call.save128(u32(sp) + 0x60, 22);
    call.save128(u32(sp) + 0x50, 21);
    s6 = a0;
    call.save128(u32(sp) + 0x40, 20);
    s5 = a1;
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a50e8))return;
L_3a50e8:;
    s4 = v0;
    if(s4 == 0){
        v0 = 1;
    }else{
        v1 = lw(u32(s6) + 0x604);
        at = s5 < 6 ? 1 : 0;
        v0 = sx32(u32(v1) + 4);
        sw(u32(s6) + 0x604, u32(v0));
        s3 = lw(u32(v1));
        v1 = lw(u32(s6) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s6) + 0x604, u32(v0));
        s2 = lw(u32(v1));
        v1 = lw(u32(s6) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s6) + 0x604, u32(v0));
        s1 = lw(u32(v1));
        v1 = lw(u32(s6) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s6) + 0x604, u32(v0));
        s7 = lw(u32(v1));
        v1 = lw(u32(s6) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s6) + 0x604, u32(v0));
        fp = lw(u32(v1));
        s0 = 0;
        if(at == 0){
            s0 = lw(u32(s6) + 0x604);
        }
        a0 = 0x44;
        if(call.guest(0x2bff10,0x3a5168))return;
    L_3a5168:;
        s5 = v0;
        if(v0 != 0){
            v0 = 0x160000;
            a0 = 0x160000;
            v0 = 0x15bee0;
            v1 = 0x160000;
            sw(u32(s5), u32(v0));
            a0 = 0x15d720;
            v0 = 0x160000;
            v1 = 0x15dfe0;
            v0 = 0x15bef0;
            sw(u32(s5), u32(v0));
            v0 = 0x160000;
            sw(u32(s5) + 4, 0);
            v0 = 0x15bf00;
            sw(u32(s5) + 8, 0);
            sw(u32(s5), u32(v0));
            sb(u32(s5) + 0xe, 0);
            v0 = 0x10000;
            sb(u32(s5) + 0xf, 0);
            v0 = 0x1002b;
            sw(u32(s5) + 0x10, 0);
            sw(u32(s5), u32(a0));
            sw(u32(s5) + 0x18, 0);
            sw(u32(s5), u32(v1));
            sw(u32(s5) + 0x18, u32(v0));
            sw(u32(s5) + 0x1c, u32(s3));
            sw(u32(s5) + 0x20, u32(s2));
            sw(u32(s5) + 0x24, u32(s1));
            sw(u32(s5) + 0x28, u32(s7));
            sw(u32(s5) + 0x2c, u32(fp));
            if(s0 != 0){
                a1 = s0;
                a0 = sx32(u32(s5) + 0x30);
                a2 = 0x10;
                if(call.guest(0x132c88,0x3a51f8))return;
            L_3a51f8:;
                sb(u32(s5) + 0x40, 0);
                goto L_3a5210;
            }
            a0 = sx32(u32(s5) + 0x30);
            a1 = 0;
            a2 = 0x11;
            if(call.guest(0x132e40,0x3a5210))return;   // memset
        }
    L_3a5210:;
        t9 = lw(u32(s4) + 0x168);
        a1 = s5;
        a0 = sx32(u32(s4) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a5228))return;
    L_3a5228:;
        v0 = 1;
    }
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
    sp = sx32(u32(sp) + 0xa0);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a5260[]={
    {0x3a528c,0x3ee110},
    {0x3a52f0,0x2bff10},
    {0x3a5380,0},
};
}
// mod003::fn_3a5260 (mod003 3a5260): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a5260,"mod003::fn_3a5260",0x27bdffa0u,kSites_3a5260)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a5260:break;
    case 0x3a528c:goto L_3a528c;
    case 0x3a52f0:goto L_3a52f0;
    case 0x3a5380:goto L_3a5380;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x60);
    sd(u32(sp) + 0x50, ra);
    call.save128(u32(sp) + 0x40, 19);
    call.save128(u32(sp) + 0x30, 18);
    s3 = a0;
    call.save128(u32(sp) + 0x20, 17);
    s2 = a1;
    call.save128(u32(sp) + 0x10, 16);
    sw(u32(sp) + 4, fu[21]);
    sw(u32(sp), fu[20]);
    if(call.guest(0x3ee110,0x3a528c))return;
L_3a528c:;
    s1 = v0;
    if(s1 != 0){
        v0 = lw(u32(s1) + 0x18);
        v0 = v0 & 8;
        if(v0 != 0) goto L_3a52b0;
    }
    v0 = 1;
    goto L_3a5388;
L_3a52b0:;
    v1 = lw(u32(s3) + 0x604);
    at = s2 < 3 ? 1 : 0;
    v0 = sx32(u32(v1) + 4);
    sw(u32(s3) + 0x604, u32(v0));
    fu[21] = lwu(u32(v1));
    v1 = lw(u32(s3) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s3) + 0x604, u32(v0));
    s0 = lw(u32(v1));
    if(at == 0){
        v0 = lw(u32(s3) + 0x604);
        fu[20] = lwu(u32(v0));
    }else{
        fu[20] = 0;
    }
    a0 = 0x28;
    if(call.guest(0x2bff10,0x3a52f0))return;
L_3a52f0:;
    v1 = 0x160000;
    if(v0 != 0){
        a1 = 0x160000;
        v1 = 0x15bee0;
        a0 = 0x160000;
        sw(u32(v0), u32(v1));
        fu[0] = bozo::ps2f::toInt(fu[20]);
        v1 = 0x160000;
        a1 = 0x15d720;
        v1 = 0x15bef0;
        a0 = 0x15e000;
        sw(u32(v0), u32(v1));
        v1 = 0x160000;
        sw(u32(v0) + 4, 0);
        v1 = 0x15bf00;
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(v1));
        fu[0] = bozo::ps2f::fromInt(fu[0]);
        sb(u32(v0) + 0xe, 0);
        v1 = 0x10000;
        sb(u32(v0) + 0xf, 0);
        v1 = 0x100af;
        sw(u32(v0) + 0x10, 0);
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
        sw(u32(v0) + 0x1c, fu[21]);
        sw(u32(v0) + 0x20, u32(s0));
        sw(u32(v0) + 0x24, fu[0]);
    }
    t9 = lw(u32(s1) + 0x168);
    a1 = v0;
    a0 = sx32(u32(s1) + 0x158);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3a5380))return;
L_3a5380:;
    v0 = 1;
L_3a5388:;
    ra = ld(u32(sp) + 0x50);
    call.load128(u32(sp) + 0x40, 19);
    fu[21] = lwu(u32(sp) + 4);
    call.load128(u32(sp) + 0x30, 18);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x20, 17);
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0x60);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a53b0[]={
    {0x3a53cc,0x3ee110},
};
}
// mod003::fn_3a53b0 (mod003 3a53b0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a53b0,"mod003::fn_3a53b0",0x27bdffd0u,kSites_3a53b0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a53b0:break;
    case 0x3a53cc:goto L_3a53cc;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    s1 = a0;
    s0 = a1;
    if(call.guest(0x3ee110,0x3a53cc))return;
L_3a53cc:;
    if(v0 != 0){
        v1 = lw(u32(v0) + 0x18);
        v1 = v1 & 8;
        if(v1 != 0) goto L_3a53f0;
    }
    v0 = 1;
    goto L_3a54a0;
L_3a53f0:;
    a0 = lw(u32(s1) + 0x604);
    at = s0 < 3 ? 1 : 0;
    v1 = sx32(u32(a0) + 4);
    sw(u32(s1) + 0x604, u32(v1));
    a3 = lw(u32(a0));
    a0 = lw(u32(s1) + 0x604);
    v1 = sx32(u32(a0) + 4);
    sw(u32(s1) + 0x604, u32(v1));
    a2 = lw(u32(a0));
    a1 = -1;
    if(at == 0){
        v1 = lw(u32(s1) + 0x604);
        a1 = lw(u32(v1));
    }
    v1 = lw(u32(v0) + 0x18);
    v1 = v1 & 0x10;
    if(v1 != 0){
        a0 = lbu(u32(s1) + 0x420);
        v1 = 9;
        if(a0 != v1) goto L_3a5450;
        sb(u32(v0) + 0x913, u32(a3));
        goto L_3a5498;
    }
L_3a5450:;
    v1 = -1;
    if(a1 != v1){
        sw(u32(v0) + 0x7b0, u32(a1));
        if(s64(a2) < 0) goto L_3a5498;
        sw(u32(v0) + 0x7b8, u32(a2));
    }else{
        sw(u32(v0) + 0x7b0, u32(v1));
        if(s64(a2) >= 0){
            sw(u32(v0) + 0x7b8, u32(a2));
        }
        v1 = 0xff;
        if(s64(a3) < 0) goto L_3a5498;
        if(a3 == v1) goto L_3a5498;
        sw(u32(v0) + 0x7bc, u32(a3));
    }
L_3a5498:;
    v0 = 1;
L_3a54a0:;
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a54c0[]={
    {0x3a54d4,0x3ee110},
};
}
// mod003::fn_3a54c0 (mod003 3a54c0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a54c0,"mod003::fn_3a54c0",0x27bdffe0u,kSites_3a54c0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a54c0:break;
    case 0x3a54d4:goto L_3a54d4;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    s0 = a0;
    if(call.guest(0x3ee110,0x3a54d4))return;
L_3a54d4:;
    if(v0 != 0){
        v1 = lw(u32(v0) + 0x18);
        v1 = v1 & 8;
        if(v1 != 0) goto L_3a54f8;
    }
    v0 = 1;
    goto L_3a5508;
L_3a54f8:;
    v1 = lw(u32(s0) + 0x604);
    v1 = lw(u32(v1));
    sb(u32(v0) + 0x7c2, u32(v1));
    v0 = 1;
L_3a5508:;
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a5520[]={
    {0x3a5544,0x3ee110},
    {0x3a55c4,0x2bff10},
    {0x3a5650,0},
};
}
// mod003::fn_3a5520 (mod003 3a5520): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a5520,"mod003::fn_3a5520",0x27bdffb0u,kSites_3a5520)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a5520:break;
    case 0x3a5544:goto L_3a5544;
    case 0x3a55c4:goto L_3a55c4;
    case 0x3a5650:goto L_3a5650;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x50);
    sd(u32(sp) + 0x40, ra);
    call.save128(u32(sp) + 0x30, 18);
    call.save128(u32(sp) + 0x20, 17);
    s2 = a0;
    call.save128(u32(sp) + 0x10, 16);
    sw(u32(sp) + 4, fu[21]);
    sw(u32(sp), fu[20]);
    if(call.guest(0x3ee110,0x3a5544))return;
L_3a5544:;
    s1 = v0;
    if(s1 != 0){
        v0 = lw(u32(s1) + 0x18);
        v0 = v0 & 8;
        if(v0 != 0) goto L_3a5568;
    }
    v0 = 1;
    goto L_3a5658;
L_3a5568:;
    v1 = lw(u32(s2) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s2) + 0x604, u32(v0));
    s0 = lw(u32(v1));
    v1 = lw(u32(s2) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s2) + 0x604, u32(v0));
    v0 = lw(u32(s2) + 0x604);
    v0 = lw(u32(v0));
    fu[21] = lwu(u32(v1));
    if(s64(v0) >= 0){
        fu[0] = u32(v0);
        fu[20] = bozo::ps2f::fromInt(fu[0]);
    }else{
        v1 = sx32(u32(v0) >> 1);
        v0 = v0 & 1;
        v1 = v1 | v0;
        fu[0] = u32(v1);
        fu[20] = bozo::ps2f::fromInt(fu[0]);
        fu[20] = bozo::fadd(ctx, fu[20], fu[20]);
    }
    a0 = 0x28;
    if(call.guest(0x2bff10,0x3a55c4))return;
L_3a55c4:;
    a0 = 0x160000;
    if(v0 != 0){
        v1 = 0x160000;
        a0 = 0x15bee0;
        a2 = 0x160000;
        sw(u32(v0), u32(a0));
        v1 = 0x15bef0;
        sw(u32(v0), u32(v1));
        a1 = 0x160000;
        sw(u32(v0) + 4, 0);
        a0 = 0x160000;
        a2 = 0x15bf00;
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        v1 = 0x10000;
        sb(u32(v0) + 0xe, 0);
        a1 = 0x15d720;
        sb(u32(v0) + 0xf, 0);
        a0 = 0x15e020;
        sw(u32(v0) + 0x10, 0);
        v1 = 0x100ac;
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
        sw(u32(v0) + 0x1c, u32(s0));
        sw(u32(v0) + 0x20, fu[21]);
        sw(u32(v0) + 0x24, fu[20]);
    }
    t9 = lw(u32(s1) + 0x168);
    a1 = v0;
    a0 = sx32(u32(s1) + 0x158);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3a5650))return;
L_3a5650:;
    v0 = 1;
L_3a5658:;
    ra = ld(u32(sp) + 0x40);
    call.load128(u32(sp) + 0x30, 18);
    fu[21] = lwu(u32(sp) + 4);
    call.load128(u32(sp) + 0x20, 17);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0x50);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a5680[]={
    {0x3a5694,0x3ee110},
};
}
// mod003::fn_3a5680 (mod003 3a5680): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a5680,"mod003::fn_3a5680",0x27bdffe0u,kSites_3a5680)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a5680:break;
    case 0x3a5694:goto L_3a5694;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    s0 = a0;
    if(call.guest(0x3ee110,0x3a5694))return;
L_3a5694:;
    if(v0 != 0){
        v1 = lw(u32(v0) + 0x18);
        v1 = v1 & 8;
        if(v1 != 0) goto L_3a56b8;
    }
    v0 = 1;
    goto L_3a57a0;
L_3a56b8:;
    a0 = lw(u32(s0) + 0x604);
    v1 = sx32(u32(a0) + 4);
    sw(u32(s0) + 0x604, u32(v1));
    a3 = lw(u32(a0));
    a0 = lw(u32(s0) + 0x604);
    v1 = a3 & 2;
    a2 = lw(u32(a0));
    if(v1 != 0){
        a0 = lbu(u32(s0) + 0x420);
        v1 = 9;
        if(a0 == v1){
            fu[0] = lwu(u32(s0) + 0x428);
            fu[0] = bozo::ps2f::fromInt(fu[0]);
            sw(u32(v0) + 0x8f4, fu[0]);
            v0 = 1;
            goto L_3a57a0;
        }
        v1 = lw(u32(s0) + 0x428);
        a1 = sx32(u32(v0) + 0x4b0);
        sw(u32(v0) + 0x4b0, u32(v1));
        v1 = lw(u32(s0) + 0x42c);
        sw(u32(v0) + 0x4b4, u32(v1));
        a0 = lw(u32(s0) + 0x430);
        v1 = sx32(static_cast<uint32_t>(s32(a0) >> 1));
        if(s64(a0) < 0){
            v1 = sx32(u32(a0) + 1);
            v1 = sx32(static_cast<uint32_t>(s32(v1) >> 1));
        }
        sw(u32(a1) + 8, u32(v1));
        v1 = lw(u32(a1) + 8);
        if(s64(v1) <= 0){
            v1 = 1;
            sw(u32(a1) + 8, u32(v1));
        }
        v1 = lw(u32(a1) + 8);
        at = s64(v1) < 17ll ? 1u : 0u;
        v1 = 0x10;
        if(at == 0){
            sw(u32(a1) + 8, u32(v1));
        }
        fu[0] = lwu(u32(s0) + 0x434);
        sw(u32(a1) + 0xc, fu[0]);
        fu[0] = lwu(u32(s0) + 0x438);
        sw(u32(a1) + 0x10, fu[0]);
    }
    v1 = a2 & 1;
    if(v1 != 0){
        v1 = lw(u32(v0) + 0x2c0);
        v1 = v1 | a3;
        sw(u32(v0) + 0x2c0, u32(v1));
    }else{
        v1 = lw(u32(v0) + 0x2c0);
        a0 = ~(a3 | 0);
        v1 = v1 & a0;
        sw(u32(v0) + 0x2c0, u32(v1));
    }
    v0 = 1;
L_3a57a0:;
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a57b0[]={
    {0x3a57cc,0x3ee110},
    {0x3a583c,0x2bff10},
    {0x3a58c8,0},
};
}
// mod003::fn_3a57b0 (mod003 3a57b0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a57b0,"mod003::fn_3a57b0",0x27bdffb0u,kSites_3a57b0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a57b0:break;
    case 0x3a57cc:goto L_3a57cc;
    case 0x3a583c:goto L_3a583c;
    case 0x3a58c8:goto L_3a58c8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x50);
    sd(u32(sp) + 0x30, ra);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    s2 = a0;
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a57cc))return;
L_3a57cc:;
    s1 = v0;
    if(s1 != 0){
        v0 = lw(u32(s1) + 0x18);
        v0 = v0 & 0x1000;
        if(v0 != 0) goto L_3a57f0;
    }
    v0 = 1;
    goto L_3a58d0;
L_3a57f0:;
    v1 = lw(u32(s2) + 0x604);
    a0 = 0x30;
    v0 = sx32(u32(v1) + 4);
    sw(u32(s2) + 0x604, u32(v0));
    s0 = lw(u32(v1));
    v1 = lw(u32(s2) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s2) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    sw(u32(sp) + 0x40, fu[0]);
    v1 = lw(u32(s2) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s2) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    sw(u32(sp) + 0x44, fu[0]);
    v0 = lw(u32(s2) + 0x604);
    fu[0] = lwu(u32(v0));
    sw(u32(sp) + 0x48, fu[0]);
    if(call.guest(0x2bff10,0x3a583c))return;
L_3a583c:;
    a0 = 0x160000;
    if(v0 != 0){
        v1 = 0x160000;
        a0 = 0x15bee0;
        a2 = 0x160000;
        sw(u32(v0), u32(a0));
        v1 = 0x15bef0;
        sw(u32(v0), u32(v1));
        a1 = 0x160000;
        sw(u32(v0) + 4, 0);
        a0 = 0x160000;
        a2 = 0x15bf00;
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        v1 = 0x10000;
        sb(u32(v0) + 0xe, 0);
        a1 = 0x15d720;
        sb(u32(v0) + 0xf, 0);
        a0 = 0x15e040;
        sw(u32(v0) + 0x10, 0);
        v1 = 0x100aa;
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
        sw(u32(v0) + 0x1c, u32(s0));
        call.load128(u32(sp) + 0x40, 3);
        call.save128(u32(v0) + 0x20, 3);
    }
    t9 = lw(u32(s1) + 0x168);
    a1 = v0;
    a0 = sx32(u32(s1) + 0x158);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3a58c8))return;
L_3a58c8:;
    v0 = 1;
L_3a58d0:;
    ra = ld(u32(sp) + 0x30);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x50);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a58f0[]={
    {0x3a5918,0x3ee110},
    {0x3a59a8,0x2bff10},
    {0x3a5a30,0},
};
}
// mod003::fn_3a58f0 (mod003 3a58f0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a58f0,"mod003::fn_3a58f0",0x27bdffb0u,kSites_3a58f0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a58f0:break;
    case 0x3a5918:goto L_3a5918;
    case 0x3a59a8:goto L_3a59a8;
    case 0x3a5a30:goto L_3a5a30;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x50);
    sd(u32(sp) + 0x40, ra);
    call.save128(u32(sp) + 0x30, 18);
    call.save128(u32(sp) + 0x20, 17);
    s2 = a0;
    call.save128(u32(sp) + 0x10, 16);
    s1 = a1;
    sw(u32(sp) + 4, fu[21]);
    sw(u32(sp), fu[20]);
    if(call.guest(0x3ee110,0x3a5918))return;
L_3a5918:;
    s0 = v0;
    if(s0 != 0){
        v0 = lw(u32(s0) + 0x18);
        v0 = v0 & 0x1000;
        if(v0 != 0) goto L_3a5940;
    }
    v0 = 1;
    goto L_3a5a38;
L_3a5940:;
    v1 = lw(u32(s2) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s2) + 0x604, u32(v0));
    v0 = lw(u32(v1));
    v1 = sx32(u32(v0) >> 1);
    if(s64(v0) >= 0){
        fu[0] = u32(v0);
        fu[21] = bozo::ps2f::fromInt(fu[0]);
    }else{
        v0 = v0 & 1;
        v1 = v1 | v0;
        fu[0] = u32(v1);
        fu[21] = bozo::ps2f::fromInt(fu[0]);
        fu[21] = bozo::fadd(ctx, fu[21], fu[21]);
    }
    at = s1 < 2 ? 1 : 0;
    if(at == 0){
        v1 = lw(u32(s2) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s2) + 0x604, u32(v0));
        fu[20] = lwu(u32(v1));
    }else{
        fu[20] = lwu(u32(s0) + 0x450);
    }
    a0 = 0x24;
    if(call.guest(0x2bff10,0x3a59a8))return;
L_3a59a8:;
    a0 = 0x160000;
    if(v0 != 0){
        v1 = 0x160000;
        a0 = 0x15bee0;
        a2 = 0x160000;
        sw(u32(v0), u32(a0));
        v1 = 0x15bef0;
        sw(u32(v0), u32(v1));
        a1 = 0x160000;
        sw(u32(v0) + 4, 0);
        a0 = 0x160000;
        a2 = 0x15bf00;
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        v1 = 0x10000;
        sb(u32(v0) + 0xe, 0);
        a1 = 0x15d720;
        sb(u32(v0) + 0xf, 0);
        a0 = 0x15e060;
        sw(u32(v0) + 0x10, 0);
        v1 = 0x100a9;
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
        sw(u32(v0) + 0x1c, fu[20]);
        sw(u32(v0) + 0x20, fu[21]);
    }
    t9 = lw(u32(s0) + 0x168);
    a1 = v0;
    a0 = sx32(u32(s0) + 0x158);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3a5a30))return;
L_3a5a30:;
    v0 = 1;
L_3a5a38:;
    ra = ld(u32(sp) + 0x40);
    call.load128(u32(sp) + 0x30, 18);
    fu[21] = lwu(u32(sp) + 4);
    call.load128(u32(sp) + 0x20, 17);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0x50);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a5a60[]={
    {0x3a5a7c,0x3ee110},
    {0x3a5ad8,0},
    {0x3a5b00,0x412550,true},
    {0x3a5b58,0},
};
}
// mod003::fn_3a5a60 (mod003 3a5a60): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a5a60,"mod003::fn_3a5a60",0x27bdffc0u,kSites_3a5a60)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a5a60:break;
    case 0x3a5a7c:goto L_3a5a7c;
    case 0x3a5ad8:goto L_3a5ad8;
    case 0x3a5b00:goto L_3a5b00;
    case 0x3a5b58:goto L_3a5b58;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x40);
    sd(u32(sp) + 0x30, ra);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    s2 = a0;
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a5a7c))return;
L_3a5a7c:;
    s1 = v0;
    if(s1 == 0){
        v0 = 1;
    }else{
        fu[0] = lwu(u32(s1) + 0xa0);
        sw(u32(s2) + 0x428, fu[0]);
        fu[0] = lwu(u32(s1) + 0xa4);
        sw(u32(s2) + 0x42c, fu[0]);
        fu[0] = lwu(u32(s1) + 0xa8);
        sw(u32(s2) + 0x430, fu[0]);
        v0 = lw(u32(s1) + 0x14);
        sw(u32(s2) + 0x434, u32(v0));
        v0 = lw(u32(s1) + 0x2bc);
        sw(u32(s2) + 0x438, u32(v0));
        v0 = lw(u32(s1) + 0x18);
        v0 = v0 & 8;
        s0 = 0;
        if(v0 != 0){
            t9 = lw(u32(s1));
            t9 = lw(u32(t9) + 0x8c);
            a0 = s1;
            if(call.guest(u32(t9),0x3a5ad8))return;
        L_3a5ad8:;
            if(v0 == 0) goto L_3a5ae8;
            s0 = 1;
        }
    L_3a5ae8:;
        v0 = lw(u32(s1) + 0x18);
        v0 = v0 & 0x10;
        a0 = s1;
        if(v0 != 0){
            if(call.direct(0x412550,0x3a5b00))return;
        L_3a5b00:;
            if(v0 != 0){
                s0 = s0 | 2;
            }
            v1 = lb(u32(s1) + 0x7c6);
            v0 = s64(v1) < 30ll ? 1u : 0u;
            at = s64(v1) < 35ll ? 1u : 0u;
            if(v0 == 0){
                v0 = 1;
                if(at == 0) goto L_3a5b30;
                goto L_3a5b38;
            }
        L_3a5b30:;
            v0 = 0;
        L_3a5b38:;
            if(v0 != 0){
                s0 = s0 | 4;
            }
            t9 = lw(u32(s1));
            t9 = lw(u32(t9) + 0xc4);
            a0 = s1;
            if(call.guest(u32(t9),0x3a5b58))return;
        L_3a5b58:;
            if(v0 == 0) goto L_3a5b68;
            s0 = s0 | 8;
        }
    L_3a5b68:;
        sw(u32(s2) + 0x43c, u32(s0));
        v0 = lw(u32(s1) + 0x18);
        v0 = v0 & 2;
        if(v0 != 0){
            fu[0] = lwu(u32(s1) + 0x1f0);
            sw(u32(s2) + 0x440, fu[0]);
            fu[0] = lwu(u32(s1) + 0x1f4);
            sw(u32(s2) + 0x444, fu[0]);
            fu[0] = lwu(u32(s1) + 0x1f8);
            sw(u32(s2) + 0x448, fu[0]);
        }else{
            sw(u32(s2) + 0x448, 0);
            sw(u32(s2) + 0x444, 0);
            sw(u32(s2) + 0x440, 0);
        }
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x30);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x40);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a5be0[]={
    {0x3a5bf8,0x3ee110},
    {0x3a5c18,0x2bff10},
    {0x3a5ca8,0},
};
}
// mod003::fn_3a5be0 (mod003 3a5be0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a5be0,"mod003::fn_3a5be0",0x27bdffd0u,kSites_3a5be0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a5be0:break;
    case 0x3a5bf8:goto L_3a5bf8;
    case 0x3a5c18:goto L_3a5c18;
    case 0x3a5ca8:goto L_3a5ca8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    s1 = a0;
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a5bf8))return;
L_3a5bf8:;
    s0 = v0;
    if(s0 == 0){
        v0 = 1;
    }else{
        a0 = 0x20;
        if(call.guest(0x2bff10,0x3a5c18))return;
    L_3a5c18:;
        if(v0 != 0){
            t1 = lw(u32(s1) + 0x604);
            t0 = 0x160000;
            a3 = 0x160000;
            a2 = 0x160000;
            a1 = 0x160000;
            a0 = 0x160000;
            v1 = 0x10000;
            t0 = 0x15bee0;
            a3 = 0x15bef0;
            a2 = 0x15bf00;
            a1 = 0x15d720;
            a0 = 0x15e0c0;
            t1 = lw(u32(t1));
            v1 = 0x100a4;
            sw(u32(v0), u32(t0));
            sw(u32(v0), u32(a3));
            sw(u32(v0) + 4, 0);
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            sb(u32(v0) + 0xe, 0);
            sb(u32(v0) + 0xf, 0);
            sw(u32(v0) + 0x10, 0);
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
            sw(u32(v0) + 0x1c, u32(t1));
        }
        t9 = lw(u32(s0) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s0) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a5ca8))return;
    L_3a5ca8:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a5cd0[]={
    {0x3a5d00,0x3ee110},
    {0x3a5dd8,0x2bff10},
    {0x3a5e68,0},
};
}
// mod003::fn_3a5cd0 (mod003 3a5cd0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a5cd0,"mod003::fn_3a5cd0",0x27bdffa0u,kSites_3a5cd0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a5cd0:break;
    case 0x3a5d00:goto L_3a5d00;
    case 0x3a5dd8:goto L_3a5dd8;
    case 0x3a5e68:goto L_3a5e68;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x60);
    sd(u32(sp) + 0x50, ra);
    call.save128(u32(sp) + 0x40, 19);
    call.save128(u32(sp) + 0x30, 18);
    s3 = a0;
    call.save128(u32(sp) + 0x20, 17);
    s2 = a1;
    call.save128(u32(sp) + 0x10, 16);
    sw(u32(sp) + 8, fu[22]);
    sw(u32(sp) + 4, fu[21]);
    sw(u32(sp), fu[20]);
    if(call.guest(0x3ee110,0x3a5d00))return;
L_3a5d00:;
    s1 = v0;
    if(s1 == 0){
        v0 = 1;
    }else{
        a0 = lw(u32(s3) + 0x604);
        v0 = 0x3f800000;
        v1 = 0x43fa0000;
        fu[21] = u32(v0);
        at = s2 < 2 ? 1 : 0;
        fu[22] = u32(v1);
        v0 = sx32(u32(a0) + 4);
        sw(u32(s3) + 0x604, u32(v0));
        s0 = lw(u32(a0));
        fu[20] = fu[21];
        if(at == 0){
            v1 = lw(u32(s3) + 0x604);
            v0 = sx32(u32(v1) + 4);
            sw(u32(s3) + 0x604, u32(v0));
            v0 = lw(u32(v1));
            v1 = sx32(u32(v0) >> 1);
            if(s64(v0) >= 0){
                fu[0] = u32(v0);
                fu[22] = bozo::ps2f::fromInt(fu[0]);
            }else{
                v0 = v0 & 1;
                v1 = v1 | v0;
                fu[0] = u32(v1);
                fu[22] = bozo::ps2f::fromInt(fu[0]);
                fu[22] = bozo::fadd(ctx, fu[22], fu[22]);
            }
            fu[0] = 0;
            bozo::fcompare(ctx, bozo::ps2f::eq(fu[0], fu[22]));
            v0 = 0x4b180000;
            if(!(!bozo::fcond(ctx))){
                v0 = 0x4b18967f;
                fu[22] = u32(v0);
            }
            at = s2 < 3 ? 1 : 0;
            if(at != 0) goto L_3a5dd0;
            v1 = lw(u32(s3) + 0x604);
            at = s2 < 4 ? 1 : 0;
            v0 = sx32(u32(v1) + 4);
            sw(u32(s3) + 0x604, u32(v0));
            fu[21] = lwu(u32(v1));
            if(at != 0) goto L_3a5dd0;
            v0 = lw(u32(s3) + 0x604);
            fu[20] = lwu(u32(v0));
        }
    L_3a5dd0:;
        a0 = 0x2c;
        if(call.guest(0x2bff10,0x3a5dd8))return;
    L_3a5dd8:;
        a0 = 0x160000;
        if(v0 != 0){
            v1 = 0x160000;
            a0 = 0x15bee0;
            a2 = 0x160000;
            sw(u32(v0), u32(a0));
            v1 = 0x15bef0;
            sw(u32(v0), u32(v1));
            a1 = 0x160000;
            sw(u32(v0) + 4, 0);
            a0 = 0x160000;
            a2 = 0x15bf00;
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            v1 = 0x10000;
            sb(u32(v0) + 0xe, 0);
            a1 = 0x15d720;
            sb(u32(v0) + 0xf, 0);
            a0 = 0x15e0e0;
            sw(u32(v0) + 0x10, 0);
            v1 = 0x100a1;
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
            sw(u32(v0) + 0x1c, u32(s0));
            sw(u32(v0) + 0x20, fu[22]);
            sw(u32(v0) + 0x24, fu[21]);
            sw(u32(v0) + 0x28, fu[20]);
        }
        t9 = lw(u32(s1) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s1) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a5e68))return;
    L_3a5e68:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x50);
    call.load128(u32(sp) + 0x40, 19);
    fu[22] = lwu(u32(sp) + 8);
    call.load128(u32(sp) + 0x30, 18);
    fu[21] = lwu(u32(sp) + 4);
    call.load128(u32(sp) + 0x20, 17);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0x60);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a5ea0[]={
    {0x3a5eb0,0x3ee110},
    {0x3a5ed0,0x2bff10},
    {0x3a5f50,0},
};
}
// mod003::fn_3a5ea0 (mod003 3a5ea0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a5ea0,"mod003::fn_3a5ea0",0x27bdffe0u,kSites_3a5ea0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a5ea0:break;
    case 0x3a5eb0:goto L_3a5eb0;
    case 0x3a5ed0:goto L_3a5ed0;
    case 0x3a5f50:goto L_3a5f50;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a5eb0))return;
L_3a5eb0:;
    s0 = v0;
    if(s0 == 0){
        v0 = 1;
    }else{
        a0 = 0x1c;
        if(call.guest(0x2bff10,0x3a5ed0))return;
    L_3a5ed0:;
        a0 = 0x160000;
        if(v0 != 0){
            v1 = 0x160000;
            a0 = 0x15bee0;
            a2 = 0x160000;
            sw(u32(v0), u32(a0));
            v1 = 0x15bef0;
            sw(u32(v0), u32(v1));
            a1 = 0x160000;
            sw(u32(v0) + 4, 0);
            a0 = 0x160000;
            a2 = 0x15bf00;
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            v1 = 0x10000;
            sb(u32(v0) + 0xe, 0);
            a1 = 0x15d720;
            sb(u32(v0) + 0xf, 0);
            a0 = 0x15e120;
            sw(u32(v0) + 0x10, 0);
            v1 = 0x100a0;
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
        }
        t9 = lw(u32(s0) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s0) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a5f50))return;
    L_3a5f50:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a5f70[]={
    {0x3a5f94,0x3ee110},
    {0x3a626c,0x2bff10},
    {0x3a627c,0x3a63b0,true},
    {0x3a6290,0x37cc80,true},
    {0x3a6298,0x37cc80,true},
    {0x3a62a0,0x37cc80,true},
    {0x3a62b0,0x3a63a0,true},
    {0x3a62bc,0x3a6390,true},
    {0x3a62c8,0x3a6390,true},
    {0x3a62d8,0x3a6340,true},
    {0x3a62e8,0x3a6330,true},
    {0x3a6308,0},
};
}
// mod003::fn_3a5f70 (mod003 3a5f70): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a5f70,"mod003::fn_3a5f70",0x27bdff50u,kSites_3a5f70)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a5f70:break;
    case 0x3a5f94:goto L_3a5f94;
    case 0x3a626c:goto L_3a626c;
    case 0x3a627c:goto L_3a627c;
    case 0x3a6290:goto L_3a6290;
    case 0x3a6298:goto L_3a6298;
    case 0x3a62a0:goto L_3a62a0;
    case 0x3a62b0:goto L_3a62b0;
    case 0x3a62bc:goto L_3a62bc;
    case 0x3a62c8:goto L_3a62c8;
    case 0x3a62d8:goto L_3a62d8;
    case 0x3a62e8:goto L_3a62e8;
    case 0x3a6308:goto L_3a6308;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0xb0);
    sd(u32(sp) + 0x40, ra);
    call.save128(u32(sp) + 0x30, 18);
    call.save128(u32(sp) + 0x20, 17);
    s2 = a1;
    call.save128(u32(sp) + 0x10, 16);
    s1 = a0;
    sw(u32(sp), fu[20]);
    if(call.guest(0x3ee110,0x3a5f94))return;
L_3a5f94:;
    s0 = v0;
    if(s0 == 0){
        v0 = 1;
    }else{
        at = s2 < 3 ? 1 : 0;
        if(at == 0){
            v1 = lw(u32(s1) + 0x604);
            v0 = sx32(u32(v1) + 4);
            sw(u32(s1) + 0x604, u32(v0));
            a0 = lw(u32(v1));
            v0 = a0 & 0xff;
            v1 = sx32(u32(v0) >> 1);
            if(s64(v0) >= 0){
                fu[0] = u32(v0);
                fu[1] = bozo::ps2f::fromInt(fu[0]);
            }else{
                v0 = v0 & 1;
                v1 = v1 | v0;
                fu[0] = u32(v1);
                fu[1] = bozo::ps2f::fromInt(fu[0]);
                fu[1] = bozo::fadd(ctx, fu[1], fu[1]);
            }
            v1 = 0x43800000;
            v0 = sx32(u32(a0) >> 8);
            fu[0] = u32(v1);
            v0 = v0 & 0xff;
            fu[0] = bozo::fdiv(ctx, fu[1], fu[0]);
            sw(u32(sp) + 0xa0, fu[0]);
            if(s64(v0) >= 0){
                fu[0] = u32(v0);
                fu[1] = bozo::ps2f::fromInt(fu[0]);
            }else{
                v1 = sx32(u32(v0) >> 1);
                v0 = v0 & 1;
                v1 = v1 | v0;
                fu[0] = u32(v1);
                fu[1] = bozo::ps2f::fromInt(fu[0]);
                fu[1] = bozo::fadd(ctx, fu[1], fu[1]);
            }
            v1 = 0x43800000;
            v0 = sx32(u32(a0) >> 16);
            fu[0] = u32(v1);
            v0 = v0 & 0xff;
            fu[0] = bozo::fdiv(ctx, fu[1], fu[0]);
            sw(u32(sp) + 0xa4, fu[0]);
            if(s64(v0) >= 0){
                fu[0] = u32(v0);
                fu[1] = bozo::ps2f::fromInt(fu[0]);
            }else{
                v1 = sx32(u32(v0) >> 1);
                v0 = v0 & 1;
                v1 = v1 | v0;
                fu[0] = u32(v1);
                fu[1] = bozo::ps2f::fromInt(fu[0]);
                fu[1] = bozo::fadd(ctx, fu[1], fu[1]);
            }
            v0 = 0x43800000;
            fu[0] = u32(v0);
            fu[0] = bozo::fdiv(ctx, fu[1], fu[0]);
            sw(u32(sp) + 0xa8, fu[0]);
        }else{
            call.load128(u32(s0) + 0xf0, 2);
            call.save128(u32(sp) + 0xa0, 2);
        }
        v1 = lw(u32(s1) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s1) + 0x604, u32(v0));
        a0 = lw(u32(v1));
        v0 = a0 & 0xff;
        v1 = sx32(u32(v0) >> 1);
        if(s64(v0) >= 0){
            fu[0] = u32(v0);
            fu[1] = bozo::ps2f::fromInt(fu[0]);
        }else{
            v0 = v0 & 1;
            v1 = v1 | v0;
            fu[0] = u32(v1);
            fu[1] = bozo::ps2f::fromInt(fu[0]);
            fu[1] = bozo::fadd(ctx, fu[1], fu[1]);
        }
        v0 = 0x43800000;
        a2 = sx32(u32(sp) + 0x94);
        fu[0] = u32(v0);
        fu[0] = bozo::fdiv(ctx, fu[1], fu[0]);
        v0 = sx32(u32(a0) >> 8);
        v0 = v0 & 0xff;
        sw(u32(sp) + 0x90, fu[0]);
        if(s64(v0) >= 0){
            fu[0] = u32(v0);
            fu[1] = bozo::ps2f::fromInt(fu[0]);
        }else{
            v1 = sx32(u32(v0) >> 1);
            v0 = v0 & 1;
            v1 = v1 | v0;
            fu[0] = u32(v1);
            fu[1] = bozo::ps2f::fromInt(fu[0]);
            fu[1] = bozo::fadd(ctx, fu[1], fu[1]);
        }
        v1 = 0x43800000;
        v0 = sx32(u32(a0) >> 16);
        fu[0] = u32(v1);
        v0 = v0 & 0xff;
        a1 = sx32(u32(sp) + 0x98);
        fu[0] = bozo::fdiv(ctx, fu[1], fu[0]);
        sw(u32(a2), fu[0]);
        if(s64(v0) >= 0){
            fu[0] = u32(v0);
            fu[1] = bozo::ps2f::fromInt(fu[0]);
        }else{
            v1 = sx32(u32(v0) >> 1);
            v0 = v0 & 1;
            v1 = v1 | v0;
            fu[0] = u32(v1);
            fu[1] = bozo::ps2f::fromInt(fu[0]);
            fu[1] = bozo::fadd(ctx, fu[1], fu[1]);
        }
        v0 = 0x43800000;
        fu[0] = u32(v0);
        fu[0] = bozo::fdiv(ctx, fu[1], fu[0]);
        sw(u32(a1), fu[0]);
        v1 = lw(u32(s1) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s1) + 0x604, u32(v0));
        v0 = lw(u32(s1) + 0x604);
        v0 = lw(u32(v0));
        fu[5] = lwu(u32(v1));
        if(s64(v0) >= 0){
            fu[0] = u32(v0);
            fu[20] = bozo::ps2f::fromInt(fu[0]);
        }else{
            v1 = sx32(u32(v0) >> 1);
            v0 = v0 & 1;
            v1 = v1 | v0;
            fu[0] = u32(v1);
            fu[20] = bozo::ps2f::fromInt(fu[0]);
            fu[20] = bozo::fadd(ctx, fu[20], fu[20]);
        }
        fu[0] = lwu(u32(sp) + 0x90);
        a0 = 0x60;
        fu[0] = bozo::fmul(ctx, fu[0], fu[5]);
        sw(u32(sp) + 0x90, fu[0]);
        fu[0] = lwu(u32(a2));
        fu[0] = bozo::fmul(ctx, fu[0], fu[5]);
        sw(u32(a2), fu[0]);
        fu[0] = lwu(u32(a1));
        fu[0] = bozo::fmul(ctx, fu[0], fu[5]);
        sw(u32(a1), fu[0]);
        fu[4] = lwu(u32(sp) + 0x9c);
        fu[3] = lwu(u32(sp) + 0xa0);
        fu[2] = lwu(u32(sp) + 0xa4);
        fu[1] = lwu(u32(sp) + 0xa8);
        fu[0] = lwu(u32(sp) + 0xac);
        fu[4] = bozo::fmul(ctx, fu[4], fu[5]);
        sw(u32(sp) + 0x9c, fu[4]);
        call.load128(u32(sp) + 0x90, 2);
        fu[3] = bozo::fmul(ctx, fu[3], fu[5]);
        fu[2] = bozo::fmul(ctx, fu[2], fu[5]);
        call.save128(u32(sp) + 0x80, 2);
        fu[1] = bozo::fmul(ctx, fu[1], fu[5]);
        fu[0] = bozo::fmul(ctx, fu[0], fu[5]);
        sw(u32(sp) + 0xa0, fu[3]);
        sw(u32(sp) + 0xa4, fu[2]);
        sw(u32(sp) + 0xa8, fu[1]);
        sw(u32(sp) + 0xac, fu[0]);
        call.load128(u32(sp) + 0xa0, 2);
        call.save128(u32(sp) + 0x70, 2);
        if(call.guest(0x2bff10,0x3a626c))return;
    L_3a626c:;
        s1 = v0;
        if(v0 != 0){
            a0 = s1;
            if(call.direct(0x3a63b0,0x3a627c))return;
        L_3a627c:;
            v0 = 0x160000;
            a0 = sx32(u32(s1) + 0x20);
            v0 = 0x15e140;
            sw(u32(s1), u32(v0));
            if(call.direct(0x37cc80,0x3a6290))return;
        L_3a6290:;
            a0 = sx32(u32(s1) + 0x30);
            if(call.direct(0x37cc80,0x3a6298))return;
        L_3a6298:;
            a0 = sx32(u32(s1) + 0x40);
            if(call.direct(0x37cc80,0x3a62a0))return;
        L_3a62a0:;
            v0 = 0x10000;
            a0 = s1;
            a1 = 0x10037;
            if(call.direct(0x3a63a0,0x3a62b0))return;
        L_3a62b0:;
            a0 = sx32(u32(s1) + 0x20);
            a1 = sx32(u32(sp) + 0xa0);
            if(call.direct(0x3a6390,0x3a62bc))return;
        L_3a62bc:;
            a0 = sx32(u32(s1) + 0x30);
            a1 = sx32(u32(sp) + 0x90);
            if(call.direct(0x3a6390,0x3a62c8))return;
        L_3a62c8:;
            a0 = sx32(u32(sp) + 0x50);
            a1 = sx32(u32(s1) + 0x30);
            a2 = sx32(u32(s1) + 0x20);
            if(call.direct(0x3a6340,0x3a62d8))return;
        L_3a62d8:;
            a0 = sx32(u32(sp) + 0x60);
            a1 = sx32(u32(s1) + 0x40);
            a2 = sx32(u32(sp) + 0x50);
            if(call.direct(0x3a6330,0x3a62e8))return;
        L_3a62e8:;
            sw(u32(s1) + 0x50, fu[20]);
            sw(u32(s1) + 0x54, 0);
        }
        t9 = lw(u32(s0) + 0x168);
        a1 = s1;
        a0 = sx32(u32(s0) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a6308))return;
    L_3a6308:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x40);
    call.load128(u32(sp) + 0x30, 18);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x20, 17);
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0xb0);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a6400[]={
    {0x3a6424,0x3ee110},
    {0x3a6450,0x2bff10},
    {0x3a64d0,0},
};
}
// mod003::fn_3a6400 (mod003 3a6400): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a6400,"mod003::fn_3a6400",0x27bdffb0u,kSites_3a6400)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a6400:break;
    case 0x3a6424:goto L_3a6424;
    case 0x3a6450:goto L_3a6450;
    case 0x3a64d0:goto L_3a64d0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x50);
    sd(u32(sp) + 0x40, ra);
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    s3 = a0;
    call.save128(u32(sp) + 0x10, 17);
    s2 = a1;
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a6424))return;
L_3a6424:;
    s1 = v0;
    if(s1 == 0){
        v0 = 1;
    }else{
        s0 = 0;
        if(s2 != 0){
            v0 = lw(u32(s3) + 0x604);
            s0 = lw(u32(v0));
        }
        a0 = 0x20;
        if(call.guest(0x2bff10,0x3a6450))return;
    L_3a6450:;
        a0 = 0x160000;
        if(v0 != 0){
            v1 = 0x160000;
            a0 = 0x15bee0;
            a2 = 0x160000;
            sw(u32(v0), u32(a0));
            v1 = 0x15bef0;
            sw(u32(v0), u32(v1));
            a1 = 0x160000;
            sw(u32(v0) + 4, 0);
            a0 = 0x160000;
            a2 = 0x15bf00;
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            v1 = 0x10000;
            sb(u32(v0) + 0xe, 0);
            a1 = 0x15d720;
            sb(u32(v0) + 0xf, 0);
            a0 = 0x15e1a0;
            sw(u32(v0) + 0x10, 0);
            v1 = 0x10035;
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
            sw(u32(v0) + 0x1c, u32(s0));
        }
        t9 = lw(u32(s1) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s1) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a64d0))return;
    L_3a64d0:;
        v0 = 1;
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
constexpr vp2s::decomp::Site kSites_3a6500[]={
    {0x3a6510,0x3ee110},
    {0x3a6530,0x2bff10},
    {0x3a65b0,0},
};
}
// mod003::fn_3a6500 (mod003 3a6500): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a6500,"mod003::fn_3a6500",0x27bdffe0u,kSites_3a6500)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a6500:break;
    case 0x3a6510:goto L_3a6510;
    case 0x3a6530:goto L_3a6530;
    case 0x3a65b0:goto L_3a65b0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a6510))return;
L_3a6510:;
    s0 = v0;
    if(s0 == 0){
        v0 = 1;
    }else{
        a0 = 0x1c;
        if(call.guest(0x2bff10,0x3a6530))return;
    L_3a6530:;
        a0 = 0x160000;
        if(v0 != 0){
            v1 = 0x160000;
            a0 = 0x15bee0;
            a2 = 0x160000;
            sw(u32(v0), u32(a0));
            v1 = 0x15bef0;
            sw(u32(v0), u32(v1));
            a1 = 0x160000;
            sw(u32(v0) + 4, 0);
            a0 = 0x160000;
            a2 = 0x15bf00;
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            v1 = 0x10000;
            sb(u32(v0) + 0xe, 0);
            a1 = 0x15d720;
            sb(u32(v0) + 0xf, 0);
            a0 = 0x15e1c0;
            sw(u32(v0) + 0x10, 0);
            v1 = 0x10034;
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
        }
        t9 = lw(u32(s0) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s0) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a65b0))return;
    L_3a65b0:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a65d0[]={
    {0x3a65f4,0x3ee110},
    {0x3a6620,0x2bff10},
    {0x3a66a0,0},
};
}
// mod003::fn_3a65d0 (mod003 3a65d0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a65d0,"mod003::fn_3a65d0",0x27bdffb0u,kSites_3a65d0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a65d0:break;
    case 0x3a65f4:goto L_3a65f4;
    case 0x3a6620:goto L_3a6620;
    case 0x3a66a0:goto L_3a66a0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x50);
    sd(u32(sp) + 0x40, ra);
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    s3 = a0;
    call.save128(u32(sp) + 0x10, 17);
    s2 = a1;
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a65f4))return;
L_3a65f4:;
    s1 = v0;
    if(s1 == 0){
        v0 = 1;
    }else{
        s0 = 0;
        if(s2 != 0){
            v0 = lw(u32(s3) + 0x604);
            s0 = lw(u32(v0));
        }
        a0 = 0x20;
        if(call.guest(0x2bff10,0x3a6620))return;
    L_3a6620:;
        a0 = 0x160000;
        if(v0 != 0){
            v1 = 0x160000;
            a0 = 0x15bee0;
            a2 = 0x160000;
            sw(u32(v0), u32(a0));
            v1 = 0x15bef0;
            sw(u32(v0), u32(v1));
            a1 = 0x160000;
            sw(u32(v0) + 4, 0);
            a0 = 0x160000;
            a2 = 0x15bf00;
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            v1 = 0x10000;
            sb(u32(v0) + 0xe, 0);
            a1 = 0x15d720;
            sb(u32(v0) + 0xf, 0);
            a0 = 0x15e1e0;
            sw(u32(v0) + 0x10, 0);
            v1 = 0x10033;
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
            sw(u32(v0) + 0x1c, u32(s0));
        }
        t9 = lw(u32(s1) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s1) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a66a0))return;
    L_3a66a0:;
        v0 = 1;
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
constexpr vp2s::decomp::Site kSites_3a66d0[]={
    {0x3a66ec,0x3ee110},
    {0x3a6720,0},
    {0x3a6750,0x2bff10},
    {0x3a67e0,0},
};
}
// mod003::fn_3a66d0 (mod003 3a66d0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a66d0,"mod003::fn_3a66d0",0x27bdffc0u,kSites_3a66d0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a66d0:break;
    case 0x3a66ec:goto L_3a66ec;
    case 0x3a6720:goto L_3a6720;
    case 0x3a6750:goto L_3a6750;
    case 0x3a67e0:goto L_3a67e0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x40);
    sd(u32(sp) + 0x30, ra);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    s2 = a0;
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a66ec))return;
L_3a66ec:;
    s1 = v0;
    if(s1 != 0){
        v0 = lw(u32(s1) + 0x18);
        v0 = v0 & 8;
        if(v0 != 0) goto L_3a6710;
    }
    v0 = 1;
    goto L_3a67e8;
L_3a6710:;
    v1 = lw(u32(s2) + 0x684);
    a0 = sx32(u32(s1) + 0x574);
    s0 = 0;
    a1 = 0;
L_3a6720:;
    v0 = lw(u32(a0));
    if(v1 == v0){
        s0 = v1;
    }else{
        a1 = sx32(u32(a1) + 1);
        v0 = s64(a1) < 8ll ? 1u : 0u;
        a0 = sx32(u32(a0) + 8);
        if(v0 != 0){if(call.checkpoint(32,0x3a6720)){call.left=true;return;} goto L_3a6720;}
    }
    a0 = 0x24;
    if(call.guest(0x2bff10,0x3a6750))return;
L_3a6750:;
    if(v0 != 0){
        t1 = lw(u32(s2) + 0x604);
        t0 = 0x160000;
        a3 = 0x160000;
        a2 = 0x160000;
        a1 = 0x160000;
        a0 = 0x160000;
        v1 = 0x10000;
        t0 = 0x15bee0;
        a3 = 0x15bef0;
        a2 = 0x15bf00;
        a1 = 0x15d720;
        a0 = 0x15ddc0;
        t1 = lw(u32(t1));
        v1 = 0x100f1;
        sw(u32(v0), u32(t0));
        sw(u32(v0), u32(a3));
        sw(u32(v0) + 4, 0);
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        sb(u32(v0) + 0xe, 0);
        sb(u32(v0) + 0xf, 0);
        sw(u32(v0) + 0x10, 0);
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
        sw(u32(v0) + 0x1c, u32(t1));
        sw(u32(v0) + 0x20, u32(s0));
    }
    t9 = lw(u32(s1) + 0x168);
    a1 = v0;
    a0 = sx32(u32(s1) + 0x158);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3a67e0))return;
L_3a67e0:;
    v0 = 1;
L_3a67e8:;
    ra = ld(u32(sp) + 0x30);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x40);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a6800[]={
    {0x3a6818,0x3ee110},
    {0x3a6838,0x2bff10},
    {0x3a68c8,0},
};
}
// mod003::fn_3a6800 (mod003 3a6800): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a6800,"mod003::fn_3a6800",0x27bdffd0u,kSites_3a6800)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a6800:break;
    case 0x3a6818:goto L_3a6818;
    case 0x3a6838:goto L_3a6838;
    case 0x3a68c8:goto L_3a68c8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    s1 = a0;
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a6818))return;
L_3a6818:;
    s0 = v0;
    if(s0 == 0){
        v0 = 1;
    }else{
        a0 = 0x20;
        if(call.guest(0x2bff10,0x3a6838))return;
    L_3a6838:;
        if(v0 != 0){
            t1 = lw(u32(s1) + 0x604);
            t0 = 0x160000;
            a3 = 0x160000;
            a2 = 0x160000;
            a1 = 0x160000;
            a0 = 0x160000;
            v1 = 0x10000;
            t0 = 0x15bee0;
            a3 = 0x15bef0;
            a2 = 0x15bf00;
            a1 = 0x15d720;
            a0 = 0x15e200;
            t1 = lw(u32(t1));
            v1 = 0x100b7;
            sw(u32(v0), u32(t0));
            sw(u32(v0), u32(a3));
            sw(u32(v0) + 4, 0);
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            sb(u32(v0) + 0xe, 0);
            sb(u32(v0) + 0xf, 0);
            sw(u32(v0) + 0x10, 0);
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
            sw(u32(v0) + 0x1c, u32(t1));
        }
        t9 = lw(u32(s0) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s0) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a68c8))return;
    L_3a68c8:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a68f0[]={
    {0x3a6908,0x3ee110},
    {0x3a6928,0x2bff10},
    {0x3a69b8,0},
};
}
// mod003::fn_3a68f0 (mod003 3a68f0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a68f0,"mod003::fn_3a68f0",0x27bdffd0u,kSites_3a68f0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a68f0:break;
    case 0x3a6908:goto L_3a6908;
    case 0x3a6928:goto L_3a6928;
    case 0x3a69b8:goto L_3a69b8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    s1 = a0;
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a6908))return;
L_3a6908:;
    s0 = v0;
    if(s0 == 0){
        v0 = 1;
    }else{
        a0 = 0x20;
        if(call.guest(0x2bff10,0x3a6928))return;
    L_3a6928:;
        if(v0 != 0){
            t1 = lw(u32(s1) + 0x604);
            t0 = 0x160000;
            a3 = 0x160000;
            a2 = 0x160000;
            a1 = 0x160000;
            a0 = 0x160000;
            v1 = 0x10000;
            t0 = 0x15bee0;
            a3 = 0x15bef0;
            a2 = 0x15bf00;
            a1 = 0x15d720;
            a0 = 0x15e220;
            t1 = lw(u32(t1));
            v1 = 0x100da;
            sw(u32(v0), u32(t0));
            sw(u32(v0), u32(a3));
            sw(u32(v0) + 4, 0);
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            sb(u32(v0) + 0xe, 0);
            sb(u32(v0) + 0xf, 0);
            sw(u32(v0) + 0x10, 0);
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
            sw(u32(v0) + 0x1c, u32(t1));
        }
        t9 = lw(u32(s0) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s0) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a69b8))return;
    L_3a69b8:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a69e0[]={
    {0x3a69f8,0x3ee110},
    {0x3a6a18,0x2bff10},
    {0x3a6aa8,0},
};
}
// mod003::fn_3a69e0 (mod003 3a69e0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a69e0,"mod003::fn_3a69e0",0x27bdffd0u,kSites_3a69e0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a69e0:break;
    case 0x3a69f8:goto L_3a69f8;
    case 0x3a6a18:goto L_3a6a18;
    case 0x3a6aa8:goto L_3a6aa8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    s1 = a0;
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a69f8))return;
L_3a69f8:;
    s0 = v0;
    if(s0 == 0){
        v0 = 1;
    }else{
        a0 = 0x20;
        if(call.guest(0x2bff10,0x3a6a18))return;
    L_3a6a18:;
        if(v0 != 0){
            t1 = lw(u32(s1) + 0x604);
            t0 = 0x160000;
            a3 = 0x160000;
            a2 = 0x160000;
            a1 = 0x160000;
            a0 = 0x160000;
            v1 = 0x10000;
            t0 = 0x15bee0;
            a3 = 0x15bef0;
            a2 = 0x15bf00;
            a1 = 0x15d720;
            a0 = 0x15e240;
            t1 = lw(u32(t1));
            v1 = 0x1002f;
            sw(u32(v0), u32(t0));
            sw(u32(v0), u32(a3));
            sw(u32(v0) + 4, 0);
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            sb(u32(v0) + 0xe, 0);
            sb(u32(v0) + 0xf, 0);
            sw(u32(v0) + 0x10, 0);
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
            sw(u32(v0) + 0x1c, u32(t1));
        }
        t9 = lw(u32(s0) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s0) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a6aa8))return;
    L_3a6aa8:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a6ad0[]={
    {0x3a6ae8,0x3ee110},
    {0x3a6b08,0x2bff10},
    {0x3a6b98,0},
};
}
// mod003::fn_3a6ad0 (mod003 3a6ad0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a6ad0,"mod003::fn_3a6ad0",0x27bdffd0u,kSites_3a6ad0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a6ad0:break;
    case 0x3a6ae8:goto L_3a6ae8;
    case 0x3a6b08:goto L_3a6b08;
    case 0x3a6b98:goto L_3a6b98;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    s1 = a0;
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a6ae8))return;
L_3a6ae8:;
    s0 = v0;
    if(s0 == 0){
        v0 = 1;
    }else{
        a0 = 0x20;
        if(call.guest(0x2bff10,0x3a6b08))return;
    L_3a6b08:;
        if(v0 != 0){
            t1 = lw(u32(s1) + 0x604);
            t0 = 0x160000;
            a3 = 0x160000;
            a2 = 0x160000;
            a1 = 0x160000;
            a0 = 0x160000;
            v1 = 0x10000;
            t0 = 0x15bee0;
            a3 = 0x15bef0;
            a2 = 0x15bf00;
            a1 = 0x15d720;
            a0 = 0x15e260;
            t1 = lw(u32(t1));
            v1 = 0x1002e;
            sw(u32(v0), u32(t0));
            sw(u32(v0), u32(a3));
            sw(u32(v0) + 4, 0);
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            sb(u32(v0) + 0xe, 0);
            sb(u32(v0) + 0xf, 0);
            sw(u32(v0) + 0x10, 0);
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
            sw(u32(v0) + 0x1c, u32(t1));
        }
        t9 = lw(u32(s0) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s0) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a6b98))return;
    L_3a6b98:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a6bc0[]={
    {0x3a6bd0,0x3ee110},
    {0x3a6bf0,0x2bff10},
    {0x3a6c70,0},
};
}
// mod003::fn_3a6bc0 (mod003 3a6bc0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a6bc0,"mod003::fn_3a6bc0",0x27bdffe0u,kSites_3a6bc0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a6bc0:break;
    case 0x3a6bd0:goto L_3a6bd0;
    case 0x3a6bf0:goto L_3a6bf0;
    case 0x3a6c70:goto L_3a6c70;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a6bd0))return;
L_3a6bd0:;
    s0 = v0;
    if(s0 == 0){
        v0 = 1;
    }else{
        a0 = 0x1c;
        if(call.guest(0x2bff10,0x3a6bf0))return;
    L_3a6bf0:;
        a0 = 0x160000;
        if(v0 != 0){
            v1 = 0x160000;
            a0 = 0x15bee0;
            a2 = 0x160000;
            sw(u32(v0), u32(a0));
            v1 = 0x15bef0;
            sw(u32(v0), u32(v1));
            a1 = 0x160000;
            sw(u32(v0) + 4, 0);
            a0 = 0x160000;
            a2 = 0x15bf00;
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            v1 = 0x10000;
            sb(u32(v0) + 0xe, 0);
            a1 = 0x15d720;
            sb(u32(v0) + 0xf, 0);
            a0 = 0x15e160;
            sw(u32(v0) + 0x10, 0);
            v1 = 0x10036;
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
        }
        t9 = lw(u32(s0) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s0) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a6c70))return;
    L_3a6c70:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a6c90[]={
    {0x3a6cb4,0x3ee110},
    {0x3a6d44,0x2bff10},
    {0x3a6dd0,0},
};
}
// mod003::fn_3a6c90 (mod003 3a6c90): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a6c90,"mod003::fn_3a6c90",0x27bdffc0u,kSites_3a6c90)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a6c90:break;
    case 0x3a6cb4:goto L_3a6cb4;
    case 0x3a6d44:goto L_3a6d44;
    case 0x3a6dd0:goto L_3a6dd0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x40);
    sd(u32(sp) + 0x30, ra);
    call.save128(u32(sp) + 0x20, 17);
    call.save128(u32(sp) + 0x10, 16);
    s1 = a0;
    sw(u32(sp) + 8, fu[22]);
    sw(u32(sp) + 4, fu[21]);
    sw(u32(sp), fu[20]);
    if(call.guest(0x3ee110,0x3a6cb4))return;
L_3a6cb4:;
    s0 = v0;
    if(s0 == 0){
        v0 = 1;
    }else{
        v1 = lw(u32(s1) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s1) + 0x604, u32(v0));
        v0 = lw(u32(v1));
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
        v1 = 0x40c90000;
        v0 = 0x43b40000;
        a0 = 0x40c90fdb;
        fu[1] = u32(a0);
        v1 = lw(u32(s1) + 0x604);
        fu[0] = u32(v0);
        fu[1] = bozo::fmul(ctx, fu[1], fu[2]);
        a0 = 0x28;
        v0 = sx32(u32(v1) + 4);
        sw(u32(s1) + 0x604, u32(v0));
        v0 = lw(u32(s1) + 0x604);
        fu[21] = lwu(u32(v1));
        fu[20] = lwu(u32(v0));
        fu[22] = bozo::fdiv(ctx, fu[1], fu[0]);
        if(call.guest(0x2bff10,0x3a6d44))return;
    L_3a6d44:;
        a0 = 0x160000;
        if(v0 != 0){
            v1 = 0x160000;
            a0 = 0x15bee0;
            a2 = 0x160000;
            sw(u32(v0), u32(a0));
            v1 = 0x15bef0;
            sw(u32(v0), u32(v1));
            a1 = 0x160000;
            sw(u32(v0) + 4, 0);
            a0 = 0x160000;
            a2 = 0x15bf00;
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            v1 = 0x10000;
            sb(u32(v0) + 0xe, 0);
            a1 = 0x15d720;
            sb(u32(v0) + 0xf, 0);
            a0 = 0x15e180;
            sw(u32(v0) + 0x10, 0);
            v1 = 0x1002d;
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
            sw(u32(v0) + 0x1c, fu[22]);
            sw(u32(v0) + 0x20, fu[21]);
            sw(u32(v0) + 0x24, fu[20]);
        }
        t9 = lw(u32(s0) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s0) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a6dd0))return;
    L_3a6dd0:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x30);
    call.load128(u32(sp) + 0x20, 17);
    fu[22] = lwu(u32(sp) + 8);
    call.load128(u32(sp) + 0x10, 16);
    fu[21] = lwu(u32(sp) + 4);
    fu[20] = lwu(u32(sp));
    sp = sx32(u32(sp) + 0x40);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a6e00[]={
    {0x3a6e10,0x3ee110},
    {0x3a6e40,0x2bff10},
    {0x3a6ec0,0},
};
}
// mod003::fn_3a6e00 (mod003 3a6e00): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a6e00,"mod003::fn_3a6e00",0x27bdffe0u,kSites_3a6e00)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a6e00:break;
    case 0x3a6e10:goto L_3a6e10;
    case 0x3a6e40:goto L_3a6e40;
    case 0x3a6ec0:goto L_3a6ec0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a6e10))return;
L_3a6e10:;
    s0 = v0;
    if(s0 != 0){
        v0 = lw(u32(s0) + 0x18);
        v0 = v0 & 4;
        if(v0 != 0) goto L_3a6e38;
    }
    v0 = 1;
    goto L_3a6ec8;
L_3a6e38:;
    a0 = 0x1c;
    if(call.guest(0x2bff10,0x3a6e40))return;
L_3a6e40:;
    a0 = 0x160000;
    if(v0 != 0){
        v1 = 0x160000;
        a0 = 0x15bee0;
        a2 = 0x160000;
        sw(u32(v0), u32(a0));
        v1 = 0x15bef0;
        sw(u32(v0), u32(v1));
        a1 = 0x160000;
        sw(u32(v0) + 4, 0);
        a0 = 0x160000;
        a2 = 0x15bf00;
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        v1 = 0x10000;
        sb(u32(v0) + 0xe, 0);
        a1 = 0x15d720;
        sb(u32(v0) + 0xf, 0);
        a0 = 0x15e280;
        sw(u32(v0) + 0x10, 0);
        v1 = 0x10032;
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
    }
    t9 = lw(u32(s0) + 0x168);
    a1 = v0;
    a0 = sx32(u32(s0) + 0x158);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3a6ec0))return;
L_3a6ec0:;
    v0 = 1;
L_3a6ec8:;
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a6ee0[]={
    {0x3a6ef8,0x3ee110},
    {0x3a6f28,0x2bff10},
    {0x3a6fe0,0},
};
}
// mod003::fn_3a6ee0 (mod003 3a6ee0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a6ee0,"mod003::fn_3a6ee0",0x27bdffd0u,kSites_3a6ee0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a6ee0:break;
    case 0x3a6ef8:goto L_3a6ef8;
    case 0x3a6f28:goto L_3a6f28;
    case 0x3a6fe0:goto L_3a6fe0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    s1 = a0;
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a6ef8))return;
L_3a6ef8:;
    s0 = v0;
    if(s0 != 0){
        v0 = lw(u32(s0) + 0x18);
        v0 = v0 & 4;
        if(v0 != 0) goto L_3a6f20;
    }
    v0 = 1;
    goto L_3a6fe8;
L_3a6f20:;
    a0 = 0x20;
    if(call.guest(0x2bff10,0x3a6f28))return;
L_3a6f28:;
    if(v0 != 0){
        v1 = lw(u32(s1) + 0x604);
        v1 = lw(u32(v1));
        a0 = sx32(u32(v1) >> 1);
        if(s64(v1) >= 0){
            fu[0] = u32(v1);
            fu[0] = bozo::ps2f::fromInt(fu[0]);
        }else{
            v1 = v1 & 1;
            a0 = a0 | v1;
            fu[0] = u32(a0);
            fu[0] = bozo::ps2f::fromInt(fu[0]);
            fu[0] = bozo::fadd(ctx, fu[0], fu[0]);
        }
        a0 = 0x160000;
        v1 = 0x160000;
        a0 = 0x15bee0;
        a2 = 0x160000;
        sw(u32(v0), u32(a0));
        v1 = 0x15bef0;
        sw(u32(v0), u32(v1));
        a1 = 0x160000;
        sw(u32(v0) + 4, 0);
        a0 = 0x160000;
        a2 = 0x15bf00;
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        v1 = 0x10000;
        sb(u32(v0) + 0xe, 0);
        a1 = 0x15d720;
        sb(u32(v0) + 0xf, 0);
        a0 = 0x15e4c0;
        sw(u32(v0) + 0x10, 0);
        v1 = 0x10011;
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
        sw(u32(v0) + 0x1c, fu[0]);
    }
    a0 = lw(u32(s0) + 0x480);
    a1 = v0;
    t9 = lw(u32(a0) + 0x10);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3a6fe0))return;
L_3a6fe0:;
    v0 = 1;
L_3a6fe8:;
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a7000[]={
    {0x3a7010,0x3ee110},
    {0x3a7040,0x2bff10},
    {0x3a70c0,0},
};
}
// mod003::fn_3a7000 (mod003 3a7000): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a7000,"mod003::fn_3a7000",0x27bdffe0u,kSites_3a7000)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a7000:break;
    case 0x3a7010:goto L_3a7010;
    case 0x3a7040:goto L_3a7040;
    case 0x3a70c0:goto L_3a70c0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a7010))return;
L_3a7010:;
    s0 = v0;
    if(s0 != 0){
        v0 = lw(u32(s0) + 0x18);
        v0 = v0 & 4;
        if(v0 != 0) goto L_3a7038;
    }
    v0 = 1;
    goto L_3a70c8;
L_3a7038:;
    a0 = 0x1c;
    if(call.guest(0x2bff10,0x3a7040))return;
L_3a7040:;
    a0 = 0x160000;
    if(v0 != 0){
        v1 = 0x160000;
        a0 = 0x15bee0;
        a2 = 0x160000;
        sw(u32(v0), u32(a0));
        v1 = 0x15bef0;
        sw(u32(v0), u32(v1));
        a1 = 0x160000;
        sw(u32(v0) + 4, 0);
        a0 = 0x160000;
        a2 = 0x15bf00;
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        v1 = 0x10000;
        sb(u32(v0) + 0xe, 0);
        a1 = 0x15d720;
        sb(u32(v0) + 0xf, 0);
        a0 = 0x15e2a0;
        sw(u32(v0) + 0x10, 0);
        v1 = 0x1002a;
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
    }
    t9 = lw(u32(s0) + 0x168);
    a1 = v0;
    a0 = sx32(u32(s0) + 0x158);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3a70c0))return;
L_3a70c0:;
    v0 = 1;
L_3a70c8:;
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a70e0[]={
    {0x3a7104,0x3ee110},
    {0x3a7148,0x2bff10},
    {0x3a71c8,0},
};
}
// mod003::fn_3a70e0 (mod003 3a70e0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a70e0,"mod003::fn_3a70e0",0x27bdffb0u,kSites_3a70e0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a70e0:break;
    case 0x3a7104:goto L_3a7104;
    case 0x3a7148:goto L_3a7148;
    case 0x3a71c8:goto L_3a71c8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x50);
    sd(u32(sp) + 0x40, ra);
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    s3 = a1;
    call.save128(u32(sp) + 0x10, 17);
    s2 = a0;
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a7104))return;
L_3a7104:;
    s1 = v0;
    if(s1 != 0){
        v0 = lw(u32(s1) + 0x18);
        v0 = v0 & 4;
        if(v0 != 0) goto L_3a7128;
    }
    v0 = 1;
    goto L_3a71d0;
L_3a7128:;
    s0 = 0;
    if(s3 != 0){
        v1 = lw(u32(s2) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s2) + 0x604, u32(v0));
        s0 = lw(u32(v1));
    }
    a0 = 0x20;
    if(call.guest(0x2bff10,0x3a7148))return;
L_3a7148:;
    a0 = 0x160000;
    if(v0 != 0){
        v1 = 0x160000;
        a0 = 0x15bee0;
        a2 = 0x160000;
        sw(u32(v0), u32(a0));
        v1 = 0x15bef0;
        sw(u32(v0), u32(v1));
        a1 = 0x160000;
        sw(u32(v0) + 4, 0);
        a0 = 0x160000;
        a2 = 0x15bf00;
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a2));
        v1 = 0x10000;
        sb(u32(v0) + 0xe, 0);
        a1 = 0x15d720;
        sb(u32(v0) + 0xf, 0);
        a0 = 0x15e2c0;
        sw(u32(v0) + 0x10, 0);
        v1 = 0x10024;
        sw(u32(v0), u32(a1));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(a0));
        sw(u32(v0) + 0x18, u32(v1));
        sw(u32(v0) + 0x1c, u32(s0));
    }
    t9 = lw(u32(s1) + 0x168);
    a1 = v0;
    a0 = sx32(u32(s1) + 0x158);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3a71c8))return;
L_3a71c8:;
    v0 = 1;
L_3a71d0:;
    ra = ld(u32(sp) + 0x40);
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x50);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a71f0[]={
    {0x3a722c,0x3ee110},
    {0x3a7260,0},
    {0x3a72b0,0},
    {0x3a72d8,0},
    {0x3a7330,0x2bff10},
    {0x3a73d0,0x2bff10},
    {0x3a7468,0},
};
}
// mod003::fn_3a71f0 (mod003 3a71f0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a71f0,"mod003::fn_3a71f0",0x27bdff70u,kSites_3a71f0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a71f0:break;
    case 0x3a722c:goto L_3a722c;
    case 0x3a7260:goto L_3a7260;
    case 0x3a72b0:goto L_3a72b0;
    case 0x3a72d8:goto L_3a72d8;
    case 0x3a7330:goto L_3a7330;
    case 0x3a73d0:goto L_3a73d0;
    case 0x3a7468:goto L_3a7468;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x90);
    sd(u32(sp) + 0x80, ra);
    call.save128(u32(sp) + 0x70, 22);
    call.save128(u32(sp) + 0x60, 21);
    call.save128(u32(sp) + 0x50, 20);
    call.save128(u32(sp) + 0x40, 19);
    call.save128(u32(sp) + 0x30, 18);
    call.save128(u32(sp) + 0x20, 17);
    call.save128(u32(sp) + 0x10, 16);
    s1 = a1;
    sw(u32(sp) + 8, fu[22]);
    s0 = a0;
    sw(u32(sp) + 4, fu[21]);
    sw(u32(sp), fu[20]);
    if(call.guest(0x3ee110,0x3a722c))return;
L_3a722c:;
    s6 = v0;
    if(s6 != 0){
        v0 = lw(u32(s6) + 0x18);
        v0 = v0 & 4;
        if(v0 != 0) goto L_3a7250;
    }
    v0 = 1;
    goto L_3a7480;
L_3a7250:;
    t9 = lw(u32(s6));
    t9 = lw(u32(t9) + 0x2c);
    a0 = s6;
    if(call.guest(u32(t9),0x3a7260))return;
L_3a7260:;
    if(v0 == 0){
        v0 = lbu(u32(s6) + 0x7c7);
        v0 = v0 << 57;
        v0 = v0 >> 63;
        v1 = 0x3f800000;
        if(v0 != 0) goto L_3a7288;
        v0 = 0;
        sw(u32(s0) + 0x14, u32(v1));
        goto L_3a7480;
    }
L_3a7288:;
    a0 = lw(u32(s6) + 0x480);
    v1 = 0x3f800000;
    if(a0 == 0){
        v0 = 0;
        sw(u32(s0) + 0x14, u32(v1));
    }else{
        t9 = lw(u32(a0) + 0x10);
        t9 = lw(u32(t9) + 0x38);
        if(call.guest(u32(t9),0x3a72b0))return;
    L_3a72b0:;
        v0 = 0xffffffffcccc0000ull;
        v0 = 0xffffffffcccccccdull;
        bozo::multu(ctx->hi, ctx->lo, u32(v0), u32(s1));
        v0 = ctx->hi;
        s1 = sx32(u32(v0) >> 2);
        at = 0 < s1 ? 1 : 0;
        s5 = 0;
        if(at != 0){
            for(;;){
            L_3a72d8:;
                v1 = lw(u32(s0) + 0x604);
                v0 = sx32(u32(v1) + 4);
                sw(u32(s0) + 0x604, u32(v0));
                s4 = lw(u32(v1));
                v1 = lw(u32(s0) + 0x604);
                v0 = sx32(u32(v1) + 4);
                sw(u32(s0) + 0x604, u32(v0));
                s3 = lw(u32(v1));
                v1 = lw(u32(s0) + 0x604);
                v0 = sx32(u32(v1) + 4);
                sw(u32(s0) + 0x604, u32(v0));
                fu[22] = lwu(u32(v1));
                v1 = lw(u32(s0) + 0x604);
                v0 = sx32(u32(v1) + 4);
                sw(u32(s0) + 0x604, u32(v0));
                fu[21] = lwu(u32(v1));
                v1 = lw(u32(s0) + 0x604);
                v0 = sx32(u32(v1) + 4);
                sw(u32(s0) + 0x604, u32(v0));
                fu[20] = lwu(u32(v1));
                a0 = 0x38;
                if(call.guest(0x2bff10,0x3a7330))return;
            L_3a7330:;
                s2 = v0;
                if(v0 != 0){
                    v0 = 0x160000;
                    v1 = 0x160000;
                    v0 = 0x15bee0;
                    a2 = 0x160000;
                    sw(u32(s2), u32(v0));
                    v1 = 0x15bef0;
                    sw(u32(s2), u32(v1));
                    v0 = 0x160000;
                    sw(u32(s2) + 4, 0);
                    a1 = 0x160000;
                    v0 = 0x15bf00;
                    sw(u32(s2) + 8, 0);
                    sw(u32(s2), u32(v0));
                    a0 = 0x20000;
                    sb(u32(s2) + 0xe, 0);
                    v1 = 0x160000;
                    sb(u32(s2) + 0xf, 0);
                    a2 = 0x15d720;
                    sw(u32(s2) + 0x10, 0);
                    a1 = 0x15dda0;
                    sw(u32(s2), u32(a2));
                    v1 = 0x161010;
                    sw(u32(s2) + 0x18, 0);
                    v0 = 0x20001;
                    sw(u32(s2), u32(a1));
                    sw(u32(s2) + 0x18, u32(a0));
                    sw(u32(s2), u32(v1));
                    sw(u32(s2) + 0x18, u32(v0));
                    sw(u32(s2) + 0x24, u32(s4));
                    sw(u32(s2) + 0x1c, u32(s3));
                    sw(u32(s2) + 0x28, fu[22]);
                    sw(u32(s2) + 0x2c, fu[21]);
                    sw(u32(s2) + 0x30, fu[20]);
                    sw(u32(s2) + 0x34, 0);
                    sw(u32(s2) + 0x20, 0);
                }
                a0 = 0x24;
                if(call.guest(0x2bff10,0x3a73d0))return;
            L_3a73d0:;
                a0 = 0x160000;
                if(v0 != 0){
                    v1 = 0x160000;
                    a0 = 0x15bee0;
                    a3 = 0x160000;
                    sw(u32(v0), u32(a0));
                    v1 = 0x15bef0;
                    sw(u32(v0), u32(v1));
                    a0 = 0x160000;
                    sw(u32(v0) + 4, 0);
                    a2 = 0x160000;
                    a0 = 0x15bf00;
                    sw(u32(v0) + 8, 0);
                    sw(u32(v0), u32(a0));
                    v1 = 0x10000;
                    sb(u32(v0) + 0xe, 0);
                    a1 = 0x10024;
                    sb(u32(v0) + 0xf, 0);
                    a3 = 0x15d720;
                    sw(u32(v0) + 0x10, 0);
                    a2 = 0x15de80;
                    sw(u32(v0), u32(a3));
                    v1 = -2;
                    sw(u32(v0) + 0x18, 0);
                    a0 = 0;
                    sw(u32(v0), u32(a2));
                    sw(u32(v0) + 0x18, u32(a1));
                    sw(u32(v0) + 0x1c, u32(s2));
                    a1 = lbu(u32(v0) + 0x20);
                    v1 = a1 & v1;
                    v1 = v1 | a0;
                    sb(u32(v0) + 0x20, u32(v1));
                }
                t9 = lw(u32(s6) + 0x168);
                a1 = v0;
                a0 = sx32(u32(s6) + 0x158);
                t9 = lw(u32(t9) + 0x24);
                a2 = -1;
                if(call.guest(u32(t9),0x3a7468))return;
            L_3a7468:;
                s5 = sx32(u32(s5) + 1);
                v0 = s5 < s1 ? 1 : 0;
                if(v0 == 0)break;
                if(call.checkpoint(32,0x3a72d8)){call.left=true;return;}
            }
        }
        v0 = 1;
    }
L_3a7480:;
    ra = ld(u32(sp) + 0x80);
    call.load128(u32(sp) + 0x70, 22);
    fu[22] = lwu(u32(sp) + 8);
    call.load128(u32(sp) + 0x60, 21);
    fu[21] = lwu(u32(sp) + 4);
    call.load128(u32(sp) + 0x50, 20);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x40, 19);
    call.load128(u32(sp) + 0x30, 18);
    call.load128(u32(sp) + 0x20, 17);
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0x90);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a74c0[]={
    {0x3a74f0,0x3ee110},
    {0x3a7560,0x2bff10},
    {0x3a75f0,0},
};
}
// mod003::fn_3a74c0 (mod003 3a74c0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a74c0,"mod003::fn_3a74c0",0x27bdff80u,kSites_3a74c0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a74c0:break;
    case 0x3a74f0:goto L_3a74f0;
    case 0x3a7560:goto L_3a7560;
    case 0x3a75f0:goto L_3a75f0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x80);
    sd(u32(sp) + 0x70, ra);
    call.save128(u32(sp) + 0x60, 21);
    call.save128(u32(sp) + 0x50, 20);
    s5 = a0;
    call.save128(u32(sp) + 0x40, 19);
    s4 = a1;
    call.save128(u32(sp) + 0x30, 18);
    call.save128(u32(sp) + 0x20, 17);
    call.save128(u32(sp) + 0x10, 16);
    sw(u32(sp), fu[20]);
    if(call.guest(0x3ee110,0x3a74f0))return;
L_3a74f0:;
    s3 = v0;
    if(s3 == 0){
        v0 = 1;
    }else{
        v1 = lw(u32(s5) + 0x604);
        fu[20] = 0;
        at = s4 < 4 ? 1 : 0;
        v0 = sx32(u32(v1) + 4);
        sw(u32(s5) + 0x604, u32(v0));
        s2 = lw(u32(v1));
        v1 = lw(u32(s5) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s5) + 0x604, u32(v0));
        s1 = lw(u32(v1));
        v1 = lw(u32(s5) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s5) + 0x604, u32(v0));
        v0 = lw(u32(v1));
        s0 = 0 < v0 ? 1 : 0;
        if(at == 0){
            v1 = lw(u32(s5) + 0x604);
            v0 = sx32(u32(v1) + 4);
            sw(u32(s5) + 0x604, u32(v0));
            fu[20] = lwu(u32(v1));
        }
        a0 = 0x2c;
        if(call.guest(0x2bff10,0x3a7560))return;
    L_3a7560:;
        a0 = 0x160000;
        if(v0 != 0){
            v1 = 0x160000;
            a0 = 0x15bee0;
            a2 = 0x160000;
            sw(u32(v0), u32(a0));
            v1 = 0x15bef0;
            sw(u32(v0), u32(v1));
            a1 = 0x160000;
            sw(u32(v0) + 4, 0);
            a0 = 0x160000;
            a2 = 0x15bf00;
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            v1 = 0x10000;
            sb(u32(v0) + 0xe, 0);
            a1 = 0x15d720;
            sb(u32(v0) + 0xf, 0);
            a0 = 0x15e100;
            sw(u32(v0) + 0x10, 0);
            v1 = 0x10025;
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
            sw(u32(v0) + 0x1c, u32(s2));
            sw(u32(v0) + 0x20, u32(s1));
            sb(u32(v0) + 0x28, u32(s0));
            sw(u32(v0) + 0x24, fu[20]);
        }
        t9 = lw(u32(s3) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s3) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a75f0))return;
    L_3a75f0:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x70);
    call.load128(u32(sp) + 0x60, 21);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x50, 20);
    call.load128(u32(sp) + 0x40, 19);
    call.load128(u32(sp) + 0x30, 18);
    call.load128(u32(sp) + 0x20, 17);
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0x80);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a7620[]={
    {0x3a7658,0x3ee110},
    {0x3a7770,0x2bff10},
    {0x3a7808,0},
};
}
// mod003::fn_3a7620 (mod003 3a7620): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a7620,"mod003::fn_3a7620",0x27bdff80u,kSites_3a7620)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a7620:break;
    case 0x3a7658:goto L_3a7658;
    case 0x3a7770:goto L_3a7770;
    case 0x3a7808:goto L_3a7808;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x80);
    sd(u32(sp) + 0x70, ra);
    call.save128(u32(sp) + 0x60, 21);
    call.save128(u32(sp) + 0x50, 20);
    s5 = a0;
    call.save128(u32(sp) + 0x40, 19);
    s4 = a1;
    call.save128(u32(sp) + 0x30, 18);
    call.save128(u32(sp) + 0x20, 17);
    call.save128(u32(sp) + 0x10, 16);
    sw(u32(sp) + 8, fu[22]);
    sw(u32(sp) + 4, fu[21]);
    sw(u32(sp), fu[20]);
    if(call.guest(0x3ee110,0x3a7658))return;
L_3a7658:;
    s3 = v0;
    if(s3 == 0){
        v0 = 1;
    }else{
        v0 = lw(u32(s3) + 0x18);
        v0 = v0 & 0x20;
        {const bool c=v0 != 0; v0 = 1;
            if(!c){
                goto L_3a7810;
            }
        }
        v1 = lw(u32(s5) + 0x604);
        fu[22] = 0;
        at = s4 < 2 ? 1 : 0;
        s1 = 0;
        s0 = 0;
        fu[21] = fu[22];
        v0 = sx32(u32(v1) + 4);
        sw(u32(s5) + 0x604, u32(v0));
        s2 = lw(u32(v1));
        fu[20] = fu[22];
        if(at == 0){
            v1 = lw(u32(s5) + 0x604);
            v0 = sx32(u32(v1) + 4);
            sw(u32(s5) + 0x604, u32(v0));
            v0 = lw(u32(v1));
            v1 = sx32(u32(v0) >> 1);
            if(s64(v0) >= 0){
                fu[0] = u32(v0);
                fu[22] = bozo::ps2f::fromInt(fu[0]);
            }else{
                v0 = v0 & 1;
                v1 = v1 | v0;
                fu[0] = u32(v1);
                fu[22] = bozo::ps2f::fromInt(fu[0]);
                fu[22] = bozo::fadd(ctx, fu[22], fu[22]);
            }
            v1 = lw(u32(s5) + 0x604);
            v0 = sx32(u32(v1) + 4);
            sw(u32(s5) + 0x604, u32(v0));
            fu[21] = lwu(u32(v1));
            v1 = lw(u32(s5) + 0x604);
            v0 = sx32(u32(v1) + 4);
            sw(u32(s5) + 0x604, u32(v0));
            v0 = lw(u32(v1));
            v1 = sx32(u32(v0) >> 1);
            if(s64(v0) >= 0){
                fu[0] = u32(v0);
                fu[20] = bozo::ps2f::fromInt(fu[0]);
            }else{
                v0 = v0 & 1;
                v1 = v1 | v0;
                fu[0] = u32(v1);
                fu[20] = bozo::ps2f::fromInt(fu[0]);
                fu[20] = bozo::fadd(ctx, fu[20], fu[20]);
            }
            at = s4 < 5 ? 1 : 0;
            v0 = 0xffffffffaaaa0000ull;
            if(at != 0) goto L_3a7768;
            v1 = sx32(u32(s4) - 4);
            v0 = 0xffffffffaaaaaaabull;
            s0 = lw(u32(s5) + 0x604);
            bozo::multu(ctx->hi, ctx->lo, u32(v0), u32(v1));
            v0 = ctx->hi;
            s1 = sx32(u32(v0) >> 1);
        }
    L_3a7768:;
        a0 = 0x34;
        if(call.guest(0x2bff10,0x3a7770))return;
    L_3a7770:;
        a0 = 0x160000;
        if(v0 != 0){
            v1 = 0x160000;
            a0 = 0x15bee0;
            a2 = 0x160000;
            sw(u32(v0), u32(a0));
            v1 = 0x15bef0;
            sw(u32(v0), u32(v1));
            a1 = 0x160000;
            sw(u32(v0) + 4, 0);
            a0 = 0x160000;
            a2 = 0x15bf00;
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            v1 = 0x10000;
            sb(u32(v0) + 0xe, 0);
            a1 = 0x15d720;
            sb(u32(v0) + 0xf, 0);
            a0 = 0x15e340;
            sw(u32(v0) + 0x10, 0);
            v1 = 0x10023;
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
            sw(u32(v0) + 0x1c, u32(s2));
            sw(u32(v0) + 0x20, fu[22]);
            sw(u32(v0) + 0x24, fu[21]);
            sw(u32(v0) + 0x28, fu[20]);
            sw(u32(v0) + 0x2c, u32(s1));
            sw(u32(v0) + 0x30, u32(s0));
        }
        t9 = lw(u32(s3) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s3) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a7808))return;
    L_3a7808:;
        v0 = 1;
    }
L_3a7810:;
    ra = ld(u32(sp) + 0x70);
    call.load128(u32(sp) + 0x60, 21);
    fu[22] = lwu(u32(sp) + 8);
    call.load128(u32(sp) + 0x50, 20);
    fu[21] = lwu(u32(sp) + 4);
    call.load128(u32(sp) + 0x40, 19);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x30, 18);
    call.load128(u32(sp) + 0x20, 17);
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0x80);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a7840[]={
    {0x3a785c,0x3ee110},
    {0x3a78ac,0x2bff10},
    {0x3a7958,0},
};
}
// mod003::fn_3a7840 (mod003 3a7840): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a7840,"mod003::fn_3a7840",0x27bdffc0u,kSites_3a7840)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a7840:break;
    case 0x3a785c:goto L_3a785c;
    case 0x3a78ac:goto L_3a78ac;
    case 0x3a7958:goto L_3a7958;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x40);
    sd(u32(sp) + 0x30, ra);
    call.save128(u32(sp) + 0x20, 17);
    call.save128(u32(sp) + 0x10, 16);
    s1 = a0;
    sw(u32(sp), fu[20]);
    if(call.guest(0x3ee110,0x3a785c))return;
L_3a785c:;
    s0 = v0;
    if(s0 == 0){
        v0 = 1;
    }else{
        s1 = lw(u32(s1) + 0x604);
        v0 = lw(u32(s1) + 0xc);
        v1 = sx32(u32(v0) >> 1);
        if(s64(v0) >= 0){
            fu[0] = u32(v0);
            fu[20] = bozo::ps2f::fromInt(fu[0]);
        }else{
            v0 = v0 & 1;
            v1 = v1 | v0;
            fu[0] = u32(v1);
            fu[20] = bozo::ps2f::fromInt(fu[0]);
            fu[20] = bozo::fadd(ctx, fu[20], fu[20]);
        }
        a0 = 0x50;
        if(call.guest(0x2bff10,0x3a78ac))return;
    L_3a78ac:;
        if(v0 != 0){
            fu[0] = lwu(u32(s1) + 8);
            t1 = 0x160000;
            fu[1] = lwu(u32(s1) + 4);
            t0 = 0x160000;
            fu[2] = lwu(u32(s1));
            t1 = 0x15bee0;
            a3 = 0x160000;
            a2 = 0x160000;
            a1 = 0x160000;
            a0 = 0x10000;
            t0 = 0x15bef0;
            a3 = 0x15bf00;
            a2 = 0x15d720;
            a1 = 0x15e360;
            a0 = 0x10022;
            v1 = 0x3f800000;
            sw(u32(v0), u32(t1));
            sw(u32(v0), u32(t0));
            sw(u32(v0) + 4, 0);
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a3));
            sb(u32(v0) + 0xe, 0);
            sb(u32(v0) + 0xf, 0);
            sw(u32(v0) + 0x10, 0);
            sw(u32(v0), u32(a2));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, u32(a0));
            sw(u32(v0) + 0x20, fu[2]);
            sw(u32(v0) + 0x24, fu[1]);
            sw(u32(v0) + 0x28, fu[0]);
            sw(u32(v0) + 0x2c, u32(v1));
            sw(u32(v0) + 0x40, fu[20]);
            sw(u32(v0) + 0x44, 0);
        }
        t9 = lw(u32(s0) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s0) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a7958))return;
    L_3a7958:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x30);
    call.load128(u32(sp) + 0x20, 17);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0x40);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a7980[]={
    {0x3a79a8,0x3ee110},
    {0x3a7a78,0x2bff10},
    {0x3a7b08,0},
};
}
// mod003::fn_3a7980 (mod003 3a7980): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a7980,"mod003::fn_3a7980",0x27bdff90u,kSites_3a7980)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a7980:break;
    case 0x3a79a8:goto L_3a79a8;
    case 0x3a7a78:goto L_3a7a78;
    case 0x3a7b08:goto L_3a7b08;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x70);
    sd(u32(sp) + 0x50, ra);
    call.save128(u32(sp) + 0x40, 19);
    call.save128(u32(sp) + 0x30, 18);
    s3 = a0;
    call.save128(u32(sp) + 0x20, 17);
    s2 = a1;
    call.save128(u32(sp) + 0x10, 16);
    sw(u32(sp), fu[20]);
    if(call.guest(0x3ee110,0x3a79a8))return;
L_3a79a8:;
    s1 = v0;
    if(s1 == 0){
        v0 = 1;
    }else{
        v1 = lw(u32(s3) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s3) + 0x604, u32(v0));
        s0 = lw(u32(v1));
        v1 = lw(u32(s3) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s3) + 0x604, u32(v0));
        v0 = lw(u32(v1));
        v1 = sx32(u32(v0) >> 1);
        if(s64(v0) >= 0){
            fu[0] = u32(v0);
            fu[1] = bozo::ps2f::fromInt(fu[0]);
        }else{
            v0 = v0 & 1;
            v1 = v1 | v0;
            fu[0] = u32(v1);
            fu[1] = bozo::ps2f::fromInt(fu[0]);
            fu[1] = bozo::fadd(ctx, fu[1], fu[1]);
        }
        v0 = 0x42700000;
        sw(u32(sp) + 0x60, 0);
        fu[0] = u32(v0);
        a1 = sx32(u32(sp) + 0x64);
        sw(u32(a1), 0);
        a0 = sx32(u32(sp) + 0x68);
        fu[20] = bozo::fdiv(ctx, fu[1], fu[0]);
        sw(u32(a0), 0);
        at = s2 < 3 ? 1 : 0;
        sw(u32(sp) + 0x6c, 0);
        if(at == 0){
            v1 = lw(u32(s3) + 0x604);
            v0 = sx32(u32(v1) + 4);
            sw(u32(s3) + 0x604, u32(v0));
            fu[0] = lwu(u32(v1));
            sw(u32(sp) + 0x60, fu[0]);
            v1 = lw(u32(s3) + 0x604);
            v0 = sx32(u32(v1) + 4);
            sw(u32(s3) + 0x604, u32(v0));
            fu[0] = lwu(u32(v1));
            sw(u32(a1), fu[0]);
            v0 = lw(u32(s3) + 0x604);
            fu[0] = lwu(u32(v0));
            sw(u32(a0), fu[0]);
        }
        a0 = 0x40;
        if(call.guest(0x2bff10,0x3a7a78))return;
    L_3a7a78:;
        a0 = 0x160000;
        if(v0 != 0){
            v1 = 0x160000;
            a0 = 0x15bee0;
            a2 = 0x160000;
            sw(u32(v0), u32(a0));
            v1 = 0x15bef0;
            sw(u32(v0), u32(v1));
            a1 = 0x160000;
            sw(u32(v0) + 4, 0);
            a0 = 0x160000;
            a2 = 0x15bf00;
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            v1 = 0x10000;
            sb(u32(v0) + 0xe, 0);
            a1 = 0x15d720;
            sb(u32(v0) + 0xf, 0);
            a0 = 0x15e380;
            sw(u32(v0) + 0x10, 0);
            v1 = 0x10021;
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
            sw(u32(v0) + 0x1c, u32(s0));
            sw(u32(v0) + 0x20, fu[20]);
            call.load128(u32(sp) + 0x60, 3);
            call.save128(u32(v0) + 0x30, 3);
        }
        t9 = lw(u32(s1) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s1) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a7b08))return;
    L_3a7b08:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x50);
    call.load128(u32(sp) + 0x40, 19);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x30, 18);
    call.load128(u32(sp) + 0x20, 17);
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0x70);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a7b30[]={
    {0x3a7b58,0x3ee110},
    {0x3a7bfc,0x2bff10},
    {0x3a7d30,0x2bff10},
    {0x3a7dd0,0},
};
}
// mod003::fn_3a7b30 (mod003 3a7b30): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a7b30,"mod003::fn_3a7b30",0x27bdffa0u,kSites_3a7b30)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a7b30:break;
    case 0x3a7b58:goto L_3a7b58;
    case 0x3a7bfc:goto L_3a7bfc;
    case 0x3a7d30:goto L_3a7d30;
    case 0x3a7dd0:goto L_3a7dd0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x60);
    sd(u32(sp) + 0x40, ra);
    call.save128(u32(sp) + 0x30, 18);
    call.save128(u32(sp) + 0x20, 17);
    s2 = a0;
    call.save128(u32(sp) + 0x10, 16);
    s1 = a1;
    sw(u32(sp) + 4, fu[21]);
    sw(u32(sp), fu[20]);
    if(call.guest(0x3ee110,0x3a7b58))return;
L_3a7b58:;
    s0 = v0;
    if(s0 == 0){
        v0 = 1;
    }else{
        v0 = 2;
        {const bool c=s1 != v0; v0 = 0x40000000; if(c){goto L_3a7c88;}}
        a0 = lw(u32(s2) + 0x604);
        fu[2] = u32(v0);
        v0 = 0x40490000;
        v1 = 0x40490fdb;
        v0 = 0x43b40000;
        fu[0] = u32(v0);
        fu[1] = u32(v1);
        v0 = sx32(u32(a0) + 4);
        sw(u32(s2) + 0x604, u32(v0));
        fu[3] = lwu(u32(a0));
        v0 = lw(u32(s2) + 0x604);
        fu[3] = bozo::ps2f::fromInt(fu[3]);
        v0 = lw(u32(v0));
        fu[2] = bozo::fmul(ctx, fu[2], fu[3]);
        fu[1] = bozo::fmul(ctx, fu[1], fu[2]);
        fu[21] = bozo::fdiv(ctx, fu[1], fu[0]);
        if(s64(v0) >= 0){
            fu[0] = u32(v0);
            fu[20] = bozo::ps2f::fromInt(fu[0]);
        }else{
            v1 = sx32(u32(v0) >> 1);
            v0 = v0 & 1;
            v1 = v1 | v0;
            fu[0] = u32(v1);
            fu[20] = bozo::ps2f::fromInt(fu[0]);
            fu[20] = bozo::fadd(ctx, fu[20], fu[20]);
        }
        a0 = 0x50;
        if(call.guest(0x2bff10,0x3a7bfc))return;
    L_3a7bfc:;
        a0 = 0x160000;
        if(v0 != 0){
            v1 = 0x160000;
            a0 = 0x15bee0;
            a3 = 0x160000;
            sw(u32(v0), u32(a0));
            v1 = 0x15bef0;
            sw(u32(v0), u32(v1));
            a0 = 0x160000;
            sw(u32(v0) + 4, 0);
            a2 = 0x160000;
            a0 = 0x15bf00;
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a0));
            v1 = 0x10000;
            sb(u32(v0) + 0xe, 0);
            a1 = 0x10020;
            sb(u32(v0) + 0xf, 0);
            a3 = 0x15d720;
            sw(u32(v0) + 0x10, 0);
            a2 = 0x15e3a0;
            sw(u32(v0), u32(a3));
            v1 = -2;
            sw(u32(v0) + 0x18, 0);
            a0 = 0;
            sw(u32(v0), u32(a2));
            sw(u32(v0) + 0x18, u32(a1));
            sw(u32(v0) + 0x1c, fu[21]);
            sw(u32(v0) + 0x20, fu[20]);
            a1 = lbu(u32(v0) + 0x40);
            v1 = a1 & v1;
            v1 = v1 | a0;
            sb(u32(v0) + 0x40, u32(v1));
        }
        goto L_3a7db8;
    L_3a7c88:;
        v1 = lw(u32(s2) + 0x604);
        a0 = sx32(u32(sp) + 0x5c);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s2) + 0x604, u32(v0));
        fu[0] = lwu(u32(v1));
        sw(u32(sp) + 0x50, fu[0]);
        v1 = lw(u32(s2) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s2) + 0x604, u32(v0));
        fu[0] = lwu(u32(v1));
        sw(u32(sp) + 0x54, fu[0]);
        v1 = lw(u32(s2) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s2) + 0x604, u32(v0));
        fu[0] = lwu(u32(v1));
        sw(u32(sp) + 0x58, fu[0]);
        sw(u32(a0), 0);
        v1 = lw(u32(s2) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s2) + 0x604, u32(v0));
        v0 = lw(u32(v1));
        v1 = sx32(u32(v0) >> 1);
        if(s64(v0) >= 0){
            fu[0] = u32(v0);
            fu[20] = bozo::ps2f::fromInt(fu[0]);
        }else{
            v0 = v0 & 1;
            v1 = v1 | v0;
            fu[0] = u32(v1);
            fu[20] = bozo::ps2f::fromInt(fu[0]);
            fu[20] = bozo::fadd(ctx, fu[20], fu[20]);
        }
        at = s1 < 5 ? 1 : 0;
        if(at == 0){
            v1 = lw(u32(s2) + 0x604);
            v0 = sx32(u32(v1) + 4);
            sw(u32(s2) + 0x604, u32(v0));
            fu[0] = lwu(u32(v1));
            sw(u32(a0), fu[0]);
        }
        a0 = 0x50;
        if(call.guest(0x2bff10,0x3a7d30))return;
    L_3a7d30:;
        a0 = 0x160000;
        if(v0 != 0){
            v1 = 0x160000;
            a0 = 0x15bee0;
            a3 = 0x160000;
            sw(u32(v0), u32(a0));
            v1 = 0x15bef0;
            sw(u32(v0), u32(v1));
            a0 = 0x160000;
            sw(u32(v0) + 4, 0);
            a2 = 0x160000;
            a0 = 0x15bf00;
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a0));
            v1 = 0x10000;
            sb(u32(v0) + 0xe, 0);
            a1 = 0x10020;
            sb(u32(v0) + 0xf, 0);
            a3 = 0x15d720;
            sw(u32(v0) + 0x10, 0);
            a2 = 0x15e3a0;
            sw(u32(v0), u32(a3));
            v1 = -2;
            sw(u32(v0) + 0x18, 0);
            a0 = 1;
            sw(u32(v0), u32(a2));
            sw(u32(v0) + 0x18, u32(a1));
            call.load128(u32(sp) + 0x50, 5);
            call.save128(u32(v0) + 0x30, 5);
            sw(u32(v0) + 0x20, fu[20]);
            a1 = lbu(u32(v0) + 0x40);
            v1 = a1 & v1;
            v1 = v1 | a0;
            sb(u32(v0) + 0x40, u32(v1));
        }
    L_3a7db8:;
        t9 = lw(u32(s0) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s0) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a7dd0))return;
    L_3a7dd0:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x40);
    call.load128(u32(sp) + 0x30, 18);
    fu[21] = lwu(u32(sp) + 4);
    call.load128(u32(sp) + 0x20, 17);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0x60);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a7e00[]={
    {0x3a7e18,0x3ee110},
    {0x3a7e38,0x2bff10},
    {0x3a7f00,0},
};
}
// mod003::fn_3a7e00 (mod003 3a7e00): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a7e00,"mod003::fn_3a7e00",0x27bdffd0u,kSites_3a7e00)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a7e00:break;
    case 0x3a7e18:goto L_3a7e18;
    case 0x3a7e38:goto L_3a7e38;
    case 0x3a7f00:goto L_3a7f00;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    s1 = a0;
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a7e18))return;
L_3a7e18:;
    s0 = v0;
    if(s0 == 0){
        v0 = 1;
    }else{
        a0 = 0x20;
        if(call.guest(0x2bff10,0x3a7e38))return;
    L_3a7e38:;
        if(v0 != 0){
            v1 = lw(u32(s1) + 0x604);
            v1 = lw(u32(v1));
            a0 = sx32(u32(v1) >> 1);
            if(s64(v1) >= 0){
                fu[0] = u32(v1);
                fu[1] = bozo::ps2f::fromInt(fu[0]);
            }else{
                v1 = v1 & 1;
                a0 = a0 | v1;
                fu[0] = u32(a0);
                fu[1] = bozo::ps2f::fromInt(fu[0]);
                fu[1] = bozo::fadd(ctx, fu[1], fu[1]);
            }
            a0 = 0x42c80000;
            v1 = 0x160000;
            fu[0] = u32(a0);
            v1 = 0x15bee0;
            sw(u32(v0), u32(v1));
            a1 = 0x160000;
            fu[0] = bozo::fdiv(ctx, fu[1], fu[0]);
            a0 = 0x160000;
            a0 = 0x15bef0;
            v1 = 0x160000;
            sw(u32(v0), u32(a0));
            v1 = 0x15bf00;
            sw(u32(v0) + 4, 0);
            a0 = 0x160000;
            sw(u32(v0) + 8, 0);
            a1 = 0x15d720;
            sw(u32(v0), u32(v1));
            a0 = 0x15e3c0;
            sb(u32(v0) + 0xe, 0);
            v1 = 0x10000;
            sb(u32(v0) + 0xf, 0);
            v1 = 0x1001f;
            sw(u32(v0) + 0x10, 0);
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
            sw(u32(v0) + 0x1c, fu[0]);
        }
        t9 = lw(u32(s0) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s0) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a7f00))return;
    L_3a7f00:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a7f20[]={
    {0x3a7f38,0x3ee110},
    {0x3a7f58,0x2bff10},
    {0x3a8000,0},
};
}
// mod003::fn_3a7f20 (mod003 3a7f20): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a7f20,"mod003::fn_3a7f20",0x27bdffd0u,kSites_3a7f20)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a7f20:break;
    case 0x3a7f38:goto L_3a7f38;
    case 0x3a7f58:goto L_3a7f58;
    case 0x3a8000:goto L_3a8000;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    s1 = a0;
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a7f38))return;
L_3a7f38:;
    s0 = v0;
    if(s0 == 0){
        v0 = 1;
    }else{
        a0 = 0x30;
        if(call.guest(0x2bff10,0x3a7f58))return;
    L_3a7f58:;
        if(v0 != 0){
            t1 = lw(u32(s1) + 0x604);
            t0 = 0x160000;
            a3 = 0x160000;
            a2 = 0x160000;
            a1 = 0x160000;
            a0 = 0x160000;
            v1 = 0x10000;
            t0 = 0x15bee0;
            a3 = 0x15bef0;
            a2 = 0x15bf00;
            a1 = 0x15d720;
            a0 = 0x15e3e0;
            fu[2] = lwu(u32(t1) + 8);
            v1 = 0x1001e;
            fu[1] = lwu(u32(t1) + 4);
            fu[0] = lwu(u32(t1));
            fu[2] = bozo::ps2f::fromInt(fu[2]);
            sw(u32(v0), u32(t0));
            sw(u32(v0), u32(a3));
            sw(u32(v0) + 4, 0);
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            fu[0] = bozo::ps2f::fromInt(fu[0]);
            sb(u32(v0) + 0xe, 0);
            sb(u32(v0) + 0xf, 0);
            sw(u32(v0) + 0x10, 0);
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            fu[1] = bozo::ps2f::fromInt(fu[1]);
            sw(u32(v0) + 0x18, u32(v1));
            sw(u32(v0) + 0x20, fu[0]);
            sw(u32(v0) + 0x24, fu[1]);
            sw(u32(v0) + 0x28, fu[2]);
        }
        t9 = lw(u32(s0) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s0) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a8000))return;
    L_3a8000:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a8020[]={
    {0x3a8038,0x3ee110},
    {0x3a8058,0x2bff10},
    {0x3a80e8,0},
};
}
// mod003::fn_3a8020 (mod003 3a8020): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a8020,"mod003::fn_3a8020",0x27bdffd0u,kSites_3a8020)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a8020:break;
    case 0x3a8038:goto L_3a8038;
    case 0x3a8058:goto L_3a8058;
    case 0x3a80e8:goto L_3a80e8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    s1 = a0;
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a8038))return;
L_3a8038:;
    s0 = v0;
    if(s0 == 0){
        v0 = 1;
    }else{
        a0 = 0x20;
        if(call.guest(0x2bff10,0x3a8058))return;
    L_3a8058:;
        if(v0 != 0){
            t1 = lw(u32(s1) + 0x604);
            t0 = 0x160000;
            a3 = 0x160000;
            a2 = 0x160000;
            a1 = 0x160000;
            a0 = 0x160000;
            v1 = 0x10000;
            t0 = 0x15bee0;
            a3 = 0x15bef0;
            a2 = 0x15bf00;
            a1 = 0x15d720;
            a0 = 0x15e400;
            t1 = lw(u32(t1));
            v1 = 0x1001d;
            sw(u32(v0), u32(t0));
            sw(u32(v0), u32(a3));
            sw(u32(v0) + 4, 0);
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            sb(u32(v0) + 0xe, 0);
            sb(u32(v0) + 0xf, 0);
            sw(u32(v0) + 0x10, 0);
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
            sw(u32(v0) + 0x1c, u32(t1));
        }
        t9 = lw(u32(s0) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s0) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a80e8))return;
    L_3a80e8:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a8110[]={
    {0x3a8148,0x3ee110},
    {0x3a81d0,0x2bff10},
    {0x3a8350,0x2bff10},
    {0x3a84e0,0x2bff10},
    {0x3a8680,0x2bff10},
    {0x3a8720,0},
};
}
// mod003::fn_3a8110 (mod003 3a8110): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a8110,"mod003::fn_3a8110",0x27bdff50u,kSites_3a8110)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a8110:break;
    case 0x3a8148:goto L_3a8148;
    case 0x3a81d0:goto L_3a81d0;
    case 0x3a8350:goto L_3a8350;
    case 0x3a84e0:goto L_3a84e0;
    case 0x3a8680:goto L_3a8680;
    case 0x3a8720:goto L_3a8720;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0xb0);
    sd(u32(sp) + 0x70, ra);
    call.save128(u32(sp) + 0x60, 21);
    call.save128(u32(sp) + 0x50, 20);
    call.save128(u32(sp) + 0x40, 19);
    call.save128(u32(sp) + 0x30, 18);
    s3 = a0;
    call.save128(u32(sp) + 0x20, 17);
    s2 = a1;
    call.save128(u32(sp) + 0x10, 16);
    sw(u32(sp) + 8, fu[22]);
    sw(u32(sp) + 4, fu[21]);
    sw(u32(sp), fu[20]);
    if(call.guest(0x3ee110,0x3a8148))return;
L_3a8148:;
    s1 = v0;
    if(s1 == 0){
        v0 = 1;
    }else{
        v0 = lw(u32(s1) + 0x18);
        v0 = v0 & 8;
        {const bool c=v0 != 0; v0 = 1;
            if(!c){
                goto L_3a8728;
            }
        }
        a0 = lw(u32(s3) + 0x604);
        v0 = 2;
        v1 = sx32(u32(a0) + 4);
        sw(u32(s3) + 0x604, u32(v1));
        s0 = lw(u32(a0));
        v1 = s0 & 0xff;
        {const bool c=v1 == v0; v0 = 7; if(c){goto L_3a8568;}}
        if(v1 != v0){
            v0 = 1;
            {const bool c=v1 == v0; v0 = 8; if(c){goto L_3a83d8;}}
            if(v1 != v0){
                if(v1 != 0){
                    goto L_3a8708;
                }
                a0 = 0x70;
                if(call.guest(0x2bff10,0x3a81d0))return;
            L_3a81d0:;
                a0 = 0x160000;
                if(v0 != 0){
                    v1 = 0x160000;
                    a0 = 0x15bee0;
                    a2 = 0x160000;
                    sw(u32(v0), u32(a0));
                    v1 = 0x15bef0;
                    sw(u32(v0), u32(v1));
                    a1 = 0x160000;
                    sw(u32(v0) + 4, 0);
                    a0 = 0x160000;
                    a2 = 0x15bf00;
                    sw(u32(v0) + 8, 0);
                    sw(u32(v0), u32(a2));
                    v1 = 0x10000;
                    sb(u32(v0) + 0xe, 0);
                    a1 = 0x15d720;
                    sb(u32(v0) + 0xf, 0);
                    a0 = 0x15e420;
                    sw(u32(v0) + 0x10, 0);
                    v1 = 0x1001c;
                    sw(u32(v0), u32(a1));
                    sw(u32(v0) + 0x18, 0);
                    sw(u32(v0), u32(a0));
                    sw(u32(v0) + 0x18, u32(v1));
                    sw(u32(v0) + 0x40, u32(s0));
                }
                s4 = v0;
                goto L_3a8708;
            }
            v0 = sx32(u32(s0) >> 8);
            s5 = 0;
            s4 = 0;
            v0 = v0 & 0xff;
            if(s2 != 0){
                a0 = lw(u32(s3) + 0x604);
                v0 = v0 & 0xff;
                v1 = sx32(u32(a0) + 4);
                sw(u32(s3) + 0x604, u32(v1));
                fu[20] = lwu(u32(a0));
                if(v0 == 0){
                    v0 = s2 < 2 ? 1 : 0;
                    if(v0 != 0) goto L_3a8348;
                    v1 = lw(u32(s3) + 0x604);
                    v0 = sx32(u32(v1) + 4);
                    sw(u32(s3) + 0x604, u32(v0));
                    s5 = lw(u32(v1));
                    goto L_3a8348;
                }
                v1 = lw(u32(s3) + 0x604);
                v0 = sx32(u32(v1) + 4);
                sw(u32(s3) + 0x604, u32(v0));
                fu[0] = lwu(u32(v1));
                fu[0] = bozo::ps2f::fromInt(fu[0]);
                sw(u32(sp) + 0xa0, fu[0]);
                v1 = lw(u32(s3) + 0x604);
                v0 = sx32(u32(v1) + 4);
                sw(u32(s3) + 0x604, u32(v0));
                fu[0] = lwu(u32(v1));
                fu[0] = bozo::ps2f::fromInt(fu[0]);
                sw(u32(sp) + 0xa4, fu[0]);
                v1 = lw(u32(s3) + 0x604);
                v0 = sx32(u32(v1) + 4);
                sw(u32(s3) + 0x604, u32(v0));
                fu[0] = lwu(u32(v1));
                fu[0] = bozo::ps2f::fromInt(fu[0]);
                sw(u32(sp) + 0xa8, fu[0]);
                v1 = lw(u32(s3) + 0x604);
                v0 = sx32(u32(v1) + 4);
                sw(u32(s3) + 0x604, u32(v0));
                v0 = lw(u32(v1));
                v1 = sx32(u32(v0) >> 1);
                if(s64(v0) >= 0){
                    fu[0] = u32(v0);
                    fu[0] = bozo::ps2f::fromInt(fu[0]);
                }else{
                    v0 = v0 & 1;
                    v1 = v1 | v0;
                    fu[0] = u32(v1);
                    fu[0] = bozo::ps2f::fromInt(fu[0]);
                    fu[0] = bozo::fadd(ctx, fu[0], fu[0]);
                }
                sw(u32(sp) + 0xac, fu[0]);
                v1 = lw(u32(s3) + 0x604);
                v0 = sx32(u32(v1) + 4);
                sw(u32(s3) + 0x604, u32(v0));
                s5 = lw(u32(v1));
                v1 = lw(u32(s3) + 0x604);
                v0 = sx32(u32(v1) + 4);
                sw(u32(s3) + 0x604, u32(v0));
                s4 = lw(u32(v1));
            }else{
                v0 = 0x3f800000;
                fu[20] = u32(v0);
            }
        L_3a8348:;
            a0 = 0x70;
            if(call.guest(0x2bff10,0x3a8350))return;
        L_3a8350:;
            a0 = 0x160000;
            if(v0 != 0){
                v1 = 0x160000;
                a0 = 0x15bee0;
                a2 = 0x160000;
                sw(u32(v0), u32(a0));
                v1 = 0x15bef0;
                sw(u32(v0), u32(v1));
                a1 = 0x160000;
                sw(u32(v0) + 4, 0);
                a0 = 0x160000;
                a2 = 0x15bf00;
                sw(u32(v0) + 8, 0);
                sw(u32(v0), u32(a2));
                v1 = 0x10000;
                sb(u32(v0) + 0xe, 0);
                a1 = 0x15d720;
                sb(u32(v0) + 0xf, 0);
                a0 = 0x15e420;
                sw(u32(v0) + 0x10, 0);
                v1 = 0x1001c;
                sw(u32(v0), u32(a1));
                sw(u32(v0) + 0x18, 0);
                sw(u32(v0), u32(a0));
                sw(u32(v0) + 0x18, u32(v1));
                sw(u32(v0) + 0x40, u32(s0));
                sw(u32(v0) + 0x44, fu[20]);
                call.load128(u32(sp) + 0xa0, 3);
                call.save128(u32(v0) + 0x20, 3);
                sw(u32(v0) + 0x5c, u32(s5));
                sw(u32(v0) + 0x60, u32(s4));
            }
            s4 = v0;
            goto L_3a8708;
        }
    L_3a83d8:;
        v1 = lw(u32(s3) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s3) + 0x604, u32(v0));
        fu[20] = lwu(u32(v1));
        v1 = lw(u32(s3) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s3) + 0x604, u32(v0));
        fu[0] = lwu(u32(v1));
        fu[0] = bozo::ps2f::fromInt(fu[0]);
        sw(u32(sp) + 0x90, fu[0]);
        v1 = lw(u32(s3) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s3) + 0x604, u32(v0));
        fu[0] = lwu(u32(v1));
        fu[0] = bozo::ps2f::fromInt(fu[0]);
        sw(u32(sp) + 0x94, fu[0]);
        v1 = lw(u32(s3) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s3) + 0x604, u32(v0));
        fu[0] = lwu(u32(v1));
        fu[0] = bozo::ps2f::fromInt(fu[0]);
        sw(u32(sp) + 0x98, fu[0]);
        v1 = lw(u32(s3) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s3) + 0x604, u32(v0));
        v0 = lw(u32(v1));
        v1 = sx32(u32(v0) >> 1);
        if(s64(v0) >= 0){
            fu[0] = u32(v0);
            fu[0] = bozo::ps2f::fromInt(fu[0]);
        }else{
            v0 = v0 & 1;
            v1 = v1 | v0;
            fu[0] = u32(v1);
            fu[0] = bozo::ps2f::fromInt(fu[0]);
            fu[0] = bozo::fadd(ctx, fu[0], fu[0]);
        }
        v0 = 0xffffffffc1f00000ull;
        at = s2 < 7 ? 1 : 0;
        fu[22] = 0;
        fu[21] = u32(v0);
        sw(u32(sp) + 0x9c, fu[0]);
        if(at == 0){
            v1 = lw(u32(s3) + 0x604);
            v0 = sx32(u32(v1) + 4);
            sw(u32(s3) + 0x604, u32(v0));
            v0 = lw(u32(v1));
            v1 = sx32(u32(v0) >> 1);
            if(s64(v0) >= 0){
                fu[0] = u32(v0);
                fu[22] = bozo::ps2f::fromInt(fu[0]);
            }else{
                v0 = v0 & 1;
                v1 = v1 | v0;
                fu[0] = u32(v1);
                fu[22] = bozo::ps2f::fromInt(fu[0]);
                fu[22] = bozo::fadd(ctx, fu[22], fu[22]);
            }
            at = s2 < 8 ? 1 : 0;
            if(at != 0) goto L_3a84d8;
            v0 = lw(u32(s3) + 0x604);
            fu[0] = lwu(u32(v0));
            fu[21] = bozo::ps2f::fromInt(fu[0]);
        }
    L_3a84d8:;
        a0 = 0x70;
        if(call.guest(0x2bff10,0x3a84e0))return;
    L_3a84e0:;
        a0 = 0x160000;
        if(v0 != 0){
            v1 = 0x160000;
            a0 = 0x15bee0;
            a2 = 0x160000;
            sw(u32(v0), u32(a0));
            v1 = 0x15bef0;
            sw(u32(v0), u32(v1));
            a1 = 0x160000;
            sw(u32(v0) + 4, 0);
            a0 = 0x160000;
            a2 = 0x15bf00;
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            v1 = 0x10000;
            sb(u32(v0) + 0xe, 0);
            a1 = 0x15d720;
            sb(u32(v0) + 0xf, 0);
            a0 = 0x15e420;
            sw(u32(v0) + 0x10, 0);
            v1 = 0x1001c;
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
            sw(u32(v0) + 0x40, u32(s0));
            sw(u32(v0) + 0x44, fu[20]);
            call.load128(u32(sp) + 0x90, 3);
            call.save128(u32(v0) + 0x20, 3);
            sw(u32(v0) + 0x54, fu[22]);
            sw(u32(v0) + 0x58, fu[21]);
        }
        s4 = v0;
        goto L_3a8708;
    L_3a8568:;
        v1 = lw(u32(s3) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s3) + 0x604, u32(v0));
        fu[22] = lwu(u32(v1));
        v1 = lw(u32(s3) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s3) + 0x604, u32(v0));
        s4 = lw(u32(v1));
        v1 = lw(u32(s3) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s3) + 0x604, u32(v0));
        v0 = lw(u32(v1));
        v1 = sx32(u32(v0) >> 1);
        if(s64(v0) >= 0){
            fu[0] = u32(v0);
            fu[21] = bozo::ps2f::fromInt(fu[0]);
        }else{
            v0 = v0 & 1;
            v1 = v1 | v0;
            fu[0] = u32(v1);
            fu[21] = bozo::ps2f::fromInt(fu[0]);
            fu[21] = bozo::fadd(ctx, fu[21], fu[21]);
        }
        v0 = 0x7f7f0000;
        sw(u32(sp) + 0x80, 0);
        a1 = sx32(u32(sp) + 0x84);
        v0 = 0x7f7fffff;
        sw(u32(a1), 0);
        a0 = sx32(u32(sp) + 0x88);
        sw(u32(a0), 0);
        fu[20] = u32(v0);
        at = s2 < 5 ? 1 : 0;
        sw(u32(sp) + 0x8c, 0);
        if(at == 0){
            v1 = lw(u32(s3) + 0x604);
            v0 = sx32(u32(v1) + 4);
            sw(u32(s3) + 0x604, u32(v0));
            v0 = lw(u32(v1));
            v1 = sx32(u32(v0) >> 1);
            if(s64(v0) >= 0){
                fu[0] = u32(v0);
                fu[20] = bozo::ps2f::fromInt(fu[0]);
            }else{
                v0 = v0 & 1;
                v1 = v1 | v0;
                fu[0] = u32(v1);
                fu[20] = bozo::ps2f::fromInt(fu[0]);
                fu[20] = bozo::fadd(ctx, fu[20], fu[20]);
            }
            at = s2 < 6 ? 1 : 0;
            if(at != 0) goto L_3a8678;
            v1 = lw(u32(s3) + 0x604);
            v0 = sx32(u32(v1) + 4);
            sw(u32(s3) + 0x604, u32(v0));
            fu[0] = lwu(u32(v1));
            sw(u32(sp) + 0x80, fu[0]);
            v1 = lw(u32(s3) + 0x604);
            v0 = sx32(u32(v1) + 4);
            sw(u32(s3) + 0x604, u32(v0));
            fu[0] = lwu(u32(v1));
            sw(u32(a1), fu[0]);
            v1 = lw(u32(s3) + 0x604);
            v0 = sx32(u32(v1) + 4);
            sw(u32(s3) + 0x604, u32(v0));
            fu[0] = lwu(u32(v1));
            sw(u32(a0), fu[0]);
        }
    L_3a8678:;
        a0 = 0x70;
        if(call.guest(0x2bff10,0x3a8680))return;
    L_3a8680:;
        a0 = 0x160000;
        if(v0 != 0){
            v1 = 0x160000;
            a0 = 0x15bee0;
            a2 = 0x160000;
            sw(u32(v0), u32(a0));
            v1 = 0x15bef0;
            sw(u32(v0), u32(v1));
            a1 = 0x160000;
            sw(u32(v0) + 4, 0);
            a0 = 0x160000;
            a2 = 0x15bf00;
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            v1 = 0x10000;
            sb(u32(v0) + 0xe, 0);
            a1 = 0x15d720;
            sb(u32(v0) + 0xf, 0);
            a0 = 0x15e420;
            sw(u32(v0) + 0x10, 0);
            v1 = 0x1001c;
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
            sw(u32(v0) + 0x40, u32(s0));
            sw(u32(v0) + 0x44, fu[22]);
            sw(u32(v0) + 0x48, u32(s4));
            sw(u32(v0) + 0x4c, fu[21]);
            sw(u32(v0) + 0x50, fu[20]);
            call.load128(u32(sp) + 0x80, 3);
            call.save128(u32(v0) + 0x30, 3);
        }
        s4 = v0;
    L_3a8708:;
        t9 = lw(u32(s1) + 0x168);
        a1 = s4;
        a0 = sx32(u32(s1) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a8720))return;
    L_3a8720:;
        v0 = 1;
    }
L_3a8728:;
    ra = ld(u32(sp) + 0x70);
    call.load128(u32(sp) + 0x60, 21);
    fu[22] = lwu(u32(sp) + 8);
    call.load128(u32(sp) + 0x50, 20);
    fu[21] = lwu(u32(sp) + 4);
    call.load128(u32(sp) + 0x40, 19);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x30, 18);
    call.load128(u32(sp) + 0x20, 17);
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0xb0);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a8760[]={
    {0x3a8780,0x3ee110},
    {0x3a87d0,0x2bff10},
    {0x3a8850,0},
};
}
// mod003::fn_3a8760 (mod003 3a8760): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a8760,"mod003::fn_3a8760",0x27bdffc0u,kSites_3a8760)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a8760:break;
    case 0x3a8780:goto L_3a8780;
    case 0x3a87d0:goto L_3a87d0;
    case 0x3a8850:goto L_3a8850;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x40);
    sd(u32(sp) + 0x30, ra);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    s2 = a0;
    call.save128(u32(sp), 16);
    s0 = a1;
    if(call.guest(0x3ee110,0x3a8780))return;
L_3a8780:;
    s1 = v0;
    if(s1 == 0){
        v0 = 1;
    }else{
        v0 = lw(u32(s1) + 0x18);
        v0 = v0 & 0x2108;
        {const bool c=v0 != 0; v0 = 1;
            if(!c){
                goto L_3a8858;
            }
        }
        if(s0 != 0){
            v0 = lw(u32(s2) + 0x604);
            s0 = lw(u32(v0));
        }else{
            s0 = 1;
        }
        a0 = 0x20;
        if(call.guest(0x2bff10,0x3a87d0))return;
    L_3a87d0:;
        a0 = 0x160000;
        if(v0 != 0){
            v1 = 0x160000;
            a0 = 0x15bee0;
            a2 = 0x160000;
            sw(u32(v0), u32(a0));
            v1 = 0x15bef0;
            sw(u32(v0), u32(v1));
            a1 = 0x160000;
            sw(u32(v0) + 4, 0);
            a0 = 0x160000;
            a2 = 0x15bf00;
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            v1 = 0x10000;
            sb(u32(v0) + 0xe, 0);
            a1 = 0x15d720;
            sb(u32(v0) + 0xf, 0);
            a0 = 0x15e440;
            sw(u32(v0) + 0x10, 0);
            v1 = 0x1001b;
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
            sw(u32(v0) + 0x1c, u32(s0));
        }
        t9 = lw(u32(s1) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s1) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a8850))return;
    L_3a8850:;
        v0 = 1;
    }
L_3a8858:;
    ra = ld(u32(sp) + 0x30);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x40);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a8870[]={
    {0x3a8888,0x3ee110},
    {0x3a88c0,0x2bff10},
    {0x3a8950,0},
};
}
// mod003::fn_3a8870 (mod003 3a8870): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a8870,"mod003::fn_3a8870",0x27bdffd0u,kSites_3a8870)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a8870:break;
    case 0x3a8888:goto L_3a8888;
    case 0x3a88c0:goto L_3a88c0;
    case 0x3a8950:goto L_3a8950;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    s1 = a0;
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a8888))return;
L_3a8888:;
    s0 = v0;
    if(s0 == 0){
        v0 = 1;
    }else{
        v0 = lw(u32(s0) + 0x18);
        v0 = v0 & 8;
        {const bool c=v0 != 0; v0 = 1;
            if(!c){
                goto L_3a8958;
            }
        }
        a0 = 0x20;
        if(call.guest(0x2bff10,0x3a88c0))return;
    L_3a88c0:;
        if(v0 != 0){
            t1 = lw(u32(s1) + 0x604);
            t0 = 0x160000;
            a3 = 0x160000;
            a2 = 0x160000;
            a1 = 0x160000;
            a0 = 0x160000;
            v1 = 0x10000;
            t0 = 0x15bee0;
            a3 = 0x15bef0;
            a2 = 0x15bf00;
            a1 = 0x15d720;
            a0 = 0x15e2e0;
            t1 = lw(u32(t1));
            v1 = 0x10029;
            sw(u32(v0), u32(t0));
            sw(u32(v0), u32(a3));
            sw(u32(v0) + 4, 0);
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            sb(u32(v0) + 0xe, 0);
            sb(u32(v0) + 0xf, 0);
            sw(u32(v0) + 0x10, 0);
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
            sb(u32(v0) + 0x1c, u32(t1));
        }
        t9 = lw(u32(s0) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s0) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a8950))return;
    L_3a8950:;
        v0 = 1;
    }
L_3a8958:;
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a8970[]={
    {0x3a8998,0x3ee110},
    {0x3a89d0,0x2bff10},
    {0x3a8a60,0x118520},
    {0x3a8a78,0x132c88},
    {0x3a8ab8,0},
};
}
// mod003::fn_3a8970 (mod003 3a8970): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a8970,"mod003::fn_3a8970",0x27bdffa0u,kSites_3a8970)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a8970:break;
    case 0x3a8998:goto L_3a8998;
    case 0x3a89d0:goto L_3a89d0;
    case 0x3a8a60:goto L_3a8a60;
    case 0x3a8a78:goto L_3a8a78;
    case 0x3a8ab8:goto L_3a8ab8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x60);
    sd(u32(sp) + 0x50, ra);
    call.save128(u32(sp) + 0x40, 20);
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    s3 = a0;
    call.save128(u32(sp) + 0x10, 17);
    s2 = a1;
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a8998))return;
L_3a8998:;
    s1 = v0;
    if(s1 == 0){
        v0 = 1;
    }else{
        v0 = lw(u32(s1) + 0x18);
        v0 = v0 & 0x2108;
        {const bool c=v0 != 0; v0 = 1;
            if(!c){
                goto L_3a8ac0;
            }
        }
        a0 = 0x24;
        if(call.guest(0x2bff10,0x3a89d0))return;
    L_3a89d0:;
        s0 = v0;
        if(v0 != 0){
            v1 = 0x160000;
            v0 = 0x160000;
            v1 = 0x15bee0;
            a1 = 0x160000;
            sw(u32(s0), u32(v1));
            v0 = 0x15bef0;
            sw(u32(s0), u32(v0));
            a0 = 0x160000;
            sw(u32(s0) + 4, 0);
            v1 = 0x160000;
            a1 = 0x15bf00;
            sw(u32(s0) + 8, 0);
            sw(u32(s0), u32(a1));
            v0 = 0x10000;
            sb(u32(s0) + 0xe, 0);
            a0 = 0x15d720;
            sb(u32(s0) + 0xf, 0);
            v1 = 0x15e300;
            sw(u32(s0) + 0x10, 0);
            v0 = 0x1001a;
            sw(u32(s0), u32(a0));
            sw(u32(s0) + 0x18, 0);
            sw(u32(s0), u32(v1));
            sw(u32(s0) + 0x18, u32(v0));
            sw(u32(s0) + 0x1c, 0);
            sw(u32(s0) + 0x20, 0);
        }
        at = 0x490000;
        v0 = lw(0x48e048);   // the field manager
        a2 = 0;
        s4 = lw(u32(s3) + 0x604);
        a0 = lw(u32(v0) + 0x74);
        s3 = sx32(u32(s2) << 2);
        a1 = s3;
        if(call.guest(0x118520,0x3a8a60))return;   // the file found by name
    L_3a8a60:;
        sw(u32(s0) + 0x1c, u32(v0));
        a0 = lw(u32(s0) + 0x1c);
        a1 = s4;
        if(a0 != 0){
            a2 = s3;
            if(call.guest(0x132c88,0x3a8a78))return;
        L_3a8a78:;
            v0 = 0x66660000;
            v1 = sx32(u32(s2) >> 31);
            v0 = 0x66666667;
            bozo::mult(ctx->hi, ctx->lo, u32(v0), u32(s2));
            v0 = ctx->hi;
            v0 = sx32(static_cast<uint32_t>(s32(v0) >> 2));
            v0 = sx32(u32(v0) + u32(v1));
            sw(u32(s0) + 0x20, u32(v0));
        }
        t9 = lw(u32(s1) + 0x168);
        a1 = s0;
        a0 = sx32(u32(s1) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a8ab8))return;
    L_3a8ab8:;
        v0 = 1;
    }
L_3a8ac0:;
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
constexpr vp2s::decomp::Site kSites_3a8ae0[]={
    {0x3a8b08,0x3ee110},
    {0x3a8b80,0x2bff10},
    {0x3a8b98,0x389030,true},
    {0x3a8bb0,0},
};
}
// mod003::fn_3a8ae0 (mod003 3a8ae0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a8ae0,"mod003::fn_3a8ae0",0x27bdffa0u,kSites_3a8ae0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a8ae0:break;
    case 0x3a8b08:goto L_3a8b08;
    case 0x3a8b80:goto L_3a8b80;
    case 0x3a8b98:goto L_3a8b98;
    case 0x3a8bb0:goto L_3a8bb0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x60);
    sd(u32(sp) + 0x50, ra);
    call.save128(u32(sp) + 0x40, 19);
    call.save128(u32(sp) + 0x30, 18);
    call.save128(u32(sp) + 0x20, 17);
    s2 = a0;
    call.save128(u32(sp) + 0x10, 16);
    s1 = a1;
    sw(u32(sp), fu[20]);
    if(call.guest(0x3ee110,0x3a8b08))return;
L_3a8b08:;
    s0 = v0;
    if(s0 == 0){
        v0 = 1;
    }else{
        v0 = lw(u32(s0) + 0x18);
        v0 = v0 & 0x2108;
        {const bool c=v0 != 0; v0 = 1;
            if(!c){
                goto L_3a8bb8;
            }
        }
        fu[20] = 0;
        s3 = 0;
        if(s1 != 0){
            v1 = lw(u32(s2) + 0x604);
            v0 = sx32(u32(v1) + 4);
            sw(u32(s2) + 0x604, u32(v0));
            s3 = lbu(u32(v1));
        }
        at = s1 < 2 ? 1 : 0;
        if(at == 0){
            v1 = lw(u32(s2) + 0x604);
            v0 = sx32(u32(v1) + 4);
            sw(u32(s2) + 0x604, u32(v0));
            fu[20] = lwu(u32(v1));
        }
        a0 = 0x28;
        if(call.guest(0x2bff10,0x3a8b80))return;
    L_3a8b80:;
        s1 = v0;
        if(v0 != 0){
            a1 = s3;
            a0 = s1;
            fu[12] = fu[20];
            if(call.direct(0x389030,0x3a8b98))return;
        }
    L_3a8b98:;
        t9 = lw(u32(s0) + 0x168);
        a1 = s1;
        a0 = sx32(u32(s0) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a8bb0))return;
    L_3a8bb0:;
        v0 = 1;
    }
L_3a8bb8:;
    ra = ld(u32(sp) + 0x50);
    call.load128(u32(sp) + 0x40, 19);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x30, 18);
    call.load128(u32(sp) + 0x20, 17);
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0x60);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a8be0[]={
    {0x3a8bf0,0x3ee110},
    {0x3a8c18,0},
    {0x3a8c38,0},
};
}
// mod003::fn_3a8be0 (mod003 3a8be0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a8be0,"mod003::fn_3a8be0",0x27bdffe0u,kSites_3a8be0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a8be0:break;
    case 0x3a8bf0:goto L_3a8bf0;
    case 0x3a8c18:goto L_3a8c18;
    case 0x3a8c38:goto L_3a8c38;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a8bf0))return;
L_3a8bf0:;
    s0 = v0;
    if(s0 == 0){
        v0 = 1;
    }else{
        t9 = lw(u32(s0));
        t9 = lw(u32(t9) + 0x90);
        a0 = s0;
        if(call.guest(u32(t9),0x3a8c18))return;
    L_3a8c18:;
        sw(u32(s0) + 0x294, 0);
        a0 = lw(u32(s0) + 0x270);
        if(a0 != 0){
            t9 = lw(u32(a0) + 0x10);
            t9 = lw(u32(t9) + 0x44);
            if(call.guest(u32(t9),0x3a8c38))return;
        }
    L_3a8c38:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a8d50[]={
    {0x3a8d74,0x2bff10},
    {0x3a8e20,0},
    {0x3a8e90,0},
    {0x3a8ec8,0},
    {0x3a8ee8,0},
};
}
// mod003::fn_3a8d50 (mod003 3a8d50): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a8d50,"mod003::fn_3a8d50",0x27bdffb0u,kSites_3a8d50)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a8d50:break;
    case 0x3a8d74:goto L_3a8d74;
    case 0x3a8e20:goto L_3a8e20;
    case 0x3a8e90:goto L_3a8e90;
    case 0x3a8ec8:goto L_3a8ec8;
    case 0x3a8ee8:goto L_3a8ee8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x50);
    sd(u32(sp) + 0x40, ra);
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    s3 = a0;
    call.save128(u32(sp) + 0x10, 17);
    a0 = 0x20;
    call.save128(u32(sp), 16);
    if(call.guest(0x2bff10,0x3a8d74))return;
L_3a8d74:;
    s2 = v0;
    if(v0 != 0){
        v1 = 0x160000;
        v0 = 0x160000;
        v1 = 0x15bee0;
        a1 = 0x160000;
        sw(u32(s2), u32(v1));
        v0 = 0x15bef0;
        sw(u32(s2), u32(v0));
        a0 = 0x160000;
        sw(u32(s2) + 4, 0);
        v1 = 0x160000;
        a1 = 0x15bf00;
        sw(u32(s2) + 8, 0);
        sw(u32(s2), u32(a1));
        a0 = 0x15ef40;
        sb(u32(s2) + 0xe, 0);
        v1 = 0x15f730;
        sb(u32(s2) + 0xf, 0);
        v0 = 0xa3;
        sw(u32(s2) + 0x10, 0);
        sw(u32(s2), u32(a0));
        sw(u32(s2) + 0x18, 0);
        sw(u32(s2), u32(v1));
        sw(u32(s2) + 0x18, u32(v0));
    }
    v0 = lw(u32(s3) + 0x604);
    v0 = lw(u32(v0));
    v1 = sx32(u32(v0) >> 1);
    if(s64(v0) >= 0){
        fu[0] = u32(v0);
        fu[0] = bozo::ps2f::fromInt(fu[0]);
    }else{
        v0 = v0 & 1;
        v1 = v1 | v0;
        fu[0] = u32(v1);
        fu[0] = bozo::ps2f::fromInt(fu[0]);
        fu[0] = bozo::fadd(ctx, fu[0], fu[0]);
    }
    sw(u32(s2) + 0x1c, fu[0]);
    at = 0x490000;
    v0 = lw(0x48e048);   // the field manager
    s1 = lw(u32(v0) + 4);
    s0 = s1;
L_3a8e20:;
    s0 = lw(u32(s0) + 8);
    if(s1 != s0){
        v0 = lw(u32(s0) + 0x18);
        v0 = v0 & 8;
        if(v0 == 0){if(call.checkpoint(32,0x3a8e20)){call.left=true;return;} goto L_3a8e20;}
        v1 = lbu(u32(s0) + 0x7c7);
        v0 = v1 << 57;
        v0 = v0 >> 63;
        {const bool c=v0 != 0; v0 = 1;
            if(!c){
            }else{
                v0 = v1 << 56;
                v0 = v0 >> 63;
                {const bool c=v0 == 0; v0 = 1;
                    if(!c){
                        goto L_3a8e78;
                    }
                }
                v0 = 0;
            }
        }
    L_3a8e78:;
        if(v0 == 0){if(call.checkpoint(32,0x3a8e20)){call.left=true;return;} goto L_3a8e20;}
        t9 = lw(u32(s0) + 0x168);
        t9 = lw(u32(t9) + 0x3c);
        a0 = sx32(u32(s0) + 0x158);
        if(call.guest(u32(t9),0x3a8e90))return;
    L_3a8e90:;
        if(v0 == 0){if(call.checkpoint(32,0x3a8e20)){call.left=true;return;} goto L_3a8e20;}
        v0 = 1;
    }else{
        v0 = 0;
    }
    if(v0 != 0){
        t9 = lw(u32(s3) + 0x54c);
        a1 = s2;
        a0 = sx32(u32(s3) + 0x53c);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a8ec8))return;
    L_3a8ec8:;
        v0 = 0x3f800000;
        sw(u32(s3) + 0x14, u32(v0));
    }else{
        t9 = lw(u32(s2));
        t9 = lw(u32(t9) + 0x10);
        a0 = s2;
        if(call.guest(u32(t9),0x3a8ee8))return;
    }
L_3a8ee8:;
    ra = ld(u32(sp) + 0x40);
    call.load128(u32(sp) + 0x30, 19);
    v0 = 1;
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x50);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a8f10[]={
    {0x3a8f24,0x3ee110},
    {0x3a8fa8,0},
};
}
// mod003::fn_3a8f10 (mod003 3a8f10): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a8f10,"mod003::fn_3a8f10",0x27bdffe0u,kSites_3a8f10)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a8f10:break;
    case 0x3a8f24:goto L_3a8f24;
    case 0x3a8fa8:goto L_3a8fa8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    s0 = a0;
    if(call.guest(0x3ee110,0x3a8f24))return;
L_3a8f24:;
    if(v0 == 0){
        v0 = 1;
    }else{
        v1 = lw(u32(v0) + 0x18);
        v1 = v1 & 8;
        a1 = 1;
        if(v1 != 0){
            a0 = lbu(u32(v0) + 0x7c7);
            v1 = a0 << 57;
            v1 = v1 >> 63;
            if(v1 != 0){
                v1 = a0 << 56;
                v1 = v1 >> 63;
                if(v1 != 0){
                    goto L_3a8f88;
                }
                a1 = 0;
            }
        L_3a8f88:;
            a1 = a1 & 0xff;
        }
        if(a1 != 0){
            t9 = lw(u32(v0) + 0x168);
            t9 = lw(u32(t9) + 0x3c);
            a0 = sx32(u32(v0) + 0x158);
            if(call.guest(u32(t9),0x3a8fa8))return;
        L_3a8fa8:;
            v1 = 0x3f800000;
            if(v0 == 0) goto L_3a8fc0;
            v0 = 0;
            sw(u32(s0) + 0x14, u32(v1));
            goto L_3a8fc8;
        }
    L_3a8fc0:;
        v0 = 1;
    }
L_3a8fc8:;
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a8fe0[]={
    {0x3a8ff0,0x3ee110},
    {0x3a9014,0x384860,true},
};
}
// mod003::fn_3a8fe0 (mod003 3a8fe0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a8fe0,"mod003::fn_3a8fe0",0x27bdfff0u,kSites_3a8fe0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a8fe0:break;
    case 0x3a8ff0:goto L_3a8ff0;
    case 0x3a9014:goto L_3a9014;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    sd(u32(sp), ra);
    if(call.guest(0x3ee110,0x3a8ff0))return;
L_3a8ff0:;
    if(v0 == 0){
        v0 = 1;
    }else{
        a1 = v0;
        at = 0x490000;
        v0 = lw(0x48e048);   // the field manager
        a0 = lw(u32(v0) + 4);
        if(call.direct(0x384860,0x3a9014))return;
    L_3a9014:;
        v0 = 1;
    }
    ra = ld(u32(sp));
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a9030[]={
    {0x3a9040,0x3ee110},
    {0x3a9060,0x2bff10},
    {0x3a90e0,0},
};
}
// mod003::fn_3a9030 (mod003 3a9030): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a9030,"mod003::fn_3a9030",0x27bdffe0u,kSites_3a9030)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a9030:break;
    case 0x3a9040:goto L_3a9040;
    case 0x3a9060:goto L_3a9060;
    case 0x3a90e0:goto L_3a90e0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a9040))return;
L_3a9040:;
    s0 = v0;
    if(s0 == 0){
        v0 = 1;
    }else{
        a0 = 0x1c;
        if(call.guest(0x2bff10,0x3a9060))return;
    L_3a9060:;
        a0 = 0x160000;
        if(v0 != 0){
            v1 = 0x160000;
            a0 = 0x15bee0;
            a2 = 0x160000;
            sw(u32(v0), u32(a0));
            v1 = 0x15bef0;
            sw(u32(v0), u32(v1));
            a1 = 0x160000;
            sw(u32(v0) + 4, 0);
            a0 = 0x160000;
            a2 = 0x15bf00;
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            v1 = 0x10000;
            sb(u32(v0) + 0xe, 0);
            a1 = 0x15d720;
            sb(u32(v0) + 0xf, 0);
            a0 = 0x15e460;
            sw(u32(v0) + 0x10, 0);
            v1 = 0x10014;
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
        }
        t9 = lw(u32(s0) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s0) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a90e0))return;
    L_3a90e0:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a9100[]={
    {0x3a9124,0x3ee110},
    {0x3a9194,0x2bff10},
    {0x3a91b0,0x389b50,true},
    {0x3a91c8,0},
};
}
// mod003::fn_3a9100 (mod003 3a9100): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a9100,"mod003::fn_3a9100",0x27bdffb0u,kSites_3a9100)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a9100:break;
    case 0x3a9124:goto L_3a9124;
    case 0x3a9194:goto L_3a9194;
    case 0x3a91b0:goto L_3a91b0;
    case 0x3a91c8:goto L_3a91c8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x50);
    sd(u32(sp) + 0x40, ra);
    call.save128(u32(sp) + 0x30, 18);
    call.save128(u32(sp) + 0x20, 17);
    call.save128(u32(sp) + 0x10, 16);
    s1 = a0;
    sw(u32(sp) + 4, fu[21]);
    sw(u32(sp), fu[20]);
    if(call.guest(0x3ee110,0x3a9124))return;
L_3a9124:;
    s0 = v0;
    if(s0 == 0){
        v0 = 1;
    }else{
        v1 = lw(u32(s1) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s1) + 0x604, u32(v0));
        fu[21] = lwu(u32(v1));
        v1 = lw(u32(s1) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s1) + 0x604, u32(v0));
        v0 = lw(u32(s1) + 0x604);
        v0 = lw(u32(v0));
        s2 = lw(u32(v1));
        if(s64(v0) >= 0){
            fu[0] = u32(v0);
            fu[20] = bozo::ps2f::fromInt(fu[0]);
        }else{
            v1 = sx32(u32(v0) >> 1);
            v0 = v0 & 1;
            v1 = v1 | v0;
            fu[0] = u32(v1);
            fu[20] = bozo::ps2f::fromInt(fu[0]);
            fu[20] = bozo::fadd(ctx, fu[20], fu[20]);
        }
        a0 = 0x30;
        if(call.guest(0x2bff10,0x3a9194))return;
    L_3a9194:;
        s1 = v0;
        if(v0 != 0){
            fu[12] = fu[21];
            a1 = s2;
            fu[13] = fu[20];
            a0 = s1;
            if(call.direct(0x389b50,0x3a91b0))return;
        }
    L_3a91b0:;
        t9 = lw(u32(s0) + 0x168);
        a1 = s1;
        a0 = sx32(u32(s0) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a91c8))return;
    L_3a91c8:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x40);
    call.load128(u32(sp) + 0x30, 18);
    fu[21] = lwu(u32(sp) + 4);
    call.load128(u32(sp) + 0x20, 17);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0x50);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a91f0[]={
    {0x3a9200,0x3ee110},
    {0x3a9220,0x2bff10},
    {0x3a92a0,0},
};
}
// mod003::fn_3a91f0 (mod003 3a91f0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a91f0,"mod003::fn_3a91f0",0x27bdffe0u,kSites_3a91f0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a91f0:break;
    case 0x3a9200:goto L_3a9200;
    case 0x3a9220:goto L_3a9220;
    case 0x3a92a0:goto L_3a92a0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a9200))return;
L_3a9200:;
    s0 = v0;
    if(s0 == 0){
        v0 = 1;
    }else{
        a0 = 0x1c;
        if(call.guest(0x2bff10,0x3a9220))return;
    L_3a9220:;
        a0 = 0x160000;
        if(v0 != 0){
            v1 = 0x160000;
            a0 = 0x15bee0;
            a2 = 0x160000;
            sw(u32(v0), u32(a0));
            v1 = 0x15bef0;
            sw(u32(v0), u32(v1));
            a1 = 0x160000;
            sw(u32(v0) + 4, 0);
            a0 = 0x160000;
            a2 = 0x15bf00;
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            v1 = 0x10000;
            sb(u32(v0) + 0xe, 0);
            a1 = 0x15d720;
            sb(u32(v0) + 0xf, 0);
            a0 = 0x15e4a0;
            sw(u32(v0) + 0x10, 0);
            v1 = 0x10012;
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
        }
        t9 = lw(u32(s0) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s0) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a92a0))return;
    L_3a92a0:;
        a1 = lbu(u32(s0) + 0x119);
        v1 = -5;
        a0 = 4;
        v0 = 1;
        v1 = a1 & v1;
        v1 = v1 | a0;
        sb(u32(s0) + 0x119, u32(v1));
    }
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a92d0[]={
    {0x3a92e8,0x3ee110},
    {0x3a9308,0x2bff10},
    {0x3a93c0,0},
};
}
// mod003::fn_3a92d0 (mod003 3a92d0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a92d0,"mod003::fn_3a92d0",0x27bdffd0u,kSites_3a92d0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a92d0:break;
    case 0x3a92e8:goto L_3a92e8;
    case 0x3a9308:goto L_3a9308;
    case 0x3a93c0:goto L_3a93c0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    s1 = a0;
    call.save128(u32(sp), 16);
    if(call.guest(0x3ee110,0x3a92e8))return;
L_3a92e8:;
    s0 = v0;
    if(s0 == 0){
        v0 = 1;
    }else{
        a0 = 0x20;
        if(call.guest(0x2bff10,0x3a9308))return;
    L_3a9308:;
        if(v0 != 0){
            v1 = lw(u32(s1) + 0x604);
            v1 = lw(u32(v1));
            a0 = sx32(u32(v1) >> 1);
            if(s64(v1) >= 0){
                fu[0] = u32(v1);
                fu[0] = bozo::ps2f::fromInt(fu[0]);
            }else{
                v1 = v1 & 1;
                a0 = a0 | v1;
                fu[0] = u32(a0);
                fu[0] = bozo::ps2f::fromInt(fu[0]);
                fu[0] = bozo::fadd(ctx, fu[0], fu[0]);
            }
            a0 = 0x160000;
            v1 = 0x160000;
            a0 = 0x15bee0;
            a2 = 0x160000;
            sw(u32(v0), u32(a0));
            v1 = 0x15bef0;
            sw(u32(v0), u32(v1));
            a1 = 0x160000;
            sw(u32(v0) + 4, 0);
            a0 = 0x160000;
            a2 = 0x15bf00;
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            v1 = 0x10000;
            sb(u32(v0) + 0xe, 0);
            a1 = 0x15d720;
            sb(u32(v0) + 0xf, 0);
            a0 = 0x15e4c0;
            sw(u32(v0) + 0x10, 0);
            v1 = 0x10011;
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
            sw(u32(v0) + 0x1c, fu[0]);
        }
        t9 = lw(u32(s0) + 0x168);
        a1 = v0;
        a0 = sx32(u32(s0) + 0x158);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a93c0))return;
    L_3a93c0:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a95e0[]={
    {0x3a9640,0x134d18},
    {0x3a964c,0x2bff10},
    {0x3a965c,0x41de30,true},
    {0x3a9670,0x42aad0,true},
    {0x3a9690,0},
};
}
// mod003::fn_3a95e0 (mod003 3a95e0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a95e0,"mod003::fn_3a95e0",0x27bdffb0u,kSites_3a95e0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a95e0:break;
    case 0x3a9640:goto L_3a9640;
    case 0x3a964c:goto L_3a964c;
    case 0x3a965c:goto L_3a965c;
    case 0x3a9670:goto L_3a9670;
    case 0x3a9690:goto L_3a9690;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x50);
    at = 0x490000;
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    v0 = lw(0x48e048);   // the field manager
    v0 = lw(u32(v0) + 8);
    v0 = lw(u32(v0) + 0xc4);
    a1 = a0;
    if(v0 != 0){
        fu[1] = lwu(u32(v0) + 0x114);
        fu[0] = 0;
        bozo::fcompare(ctx, bozo::ps2f::le(fu[1], fu[0]));
        if(!bozo::fcond(ctx)) goto L_3a9698;
        v1 = lw(u32(a1) + 0x604);
        a0 = sx32(u32(sp) + 0x30);
        v0 = sx32(u32(v1) + 4);
        sw(u32(a1) + 0x604, u32(v0));
        s1 = lw(u32(v1));
        a1 = lw(u32(a1) + 0x604);
        a2 = 0x10;
        if(call.guest(0x134d18,0x3a9640))return;
    L_3a9640:;
        a0 = 0x490;
        sb(u32(sp) + 0x40, 0);
        if(call.guest(0x2bff10,0x3a964c))return;
    L_3a964c:;
        s0 = v0;
        if(v0 != 0){
            a0 = s0;
            if(call.direct(0x41de30,0x3a965c))return;
        L_3a965c:;
        }
        a0 = s0;
        a1 = sx32(u32(sp) + 0x30);
        sw(u32(s0) + 0x14, u32(s1));
        if(call.direct(0x42aad0,0x3a9670))return;
    L_3a9670:;
        at = 0x490000;
        a1 = s0;
        v0 = lw(0x48e048);   // the field manager
        a0 = lw(u32(v0) + 4);
        t9 = lw(u32(a0) + 0x10);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a9690))return;
    L_3a9690:;
        v0 = 1;
        goto L_3a96a8;
    }
L_3a9698:;
    v0 = 0x3f800000;
    sw(u32(a1) + 0x14, u32(v0));
    v0 = 0;
L_3a96a8:;
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x50);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a96c0[]={
    {0x3a9710,0},
    {0x3a9778,0x2bff10},
    {0x3a9788,0x3687d0,true},
    {0x3a97a4,0x368610,true},
    {0x3a97b4,0x373a80,true},
    {0x3a97e8,0},
    {0x3a9800,0},
};
}
// mod003::fn_3a96c0 (mod003 3a96c0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a96c0,"mod003::fn_3a96c0",0x27bdff90u,kSites_3a96c0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a96c0:break;
    case 0x3a9710:goto L_3a9710;
    case 0x3a9778:goto L_3a9778;
    case 0x3a9788:goto L_3a9788;
    case 0x3a97a4:goto L_3a97a4;
    case 0x3a97b4:goto L_3a97b4;
    case 0x3a97e8:goto L_3a97e8;
    case 0x3a9800:goto L_3a9800;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x70);
    at = 0x490000;
    sd(u32(sp) + 0x60, ra);
    call.save128(u32(sp) + 0x50, 20);
    call.save128(u32(sp) + 0x40, 19);
    call.save128(u32(sp) + 0x30, 18);
    call.save128(u32(sp) + 0x20, 17);
    call.save128(u32(sp) + 0x10, 16);
    s1 = a0;
    sw(u32(sp) + 4, fu[21]);
    sw(u32(sp), fu[20]);
    v0 = lw(0x48e048);   // the field manager
    v0 = lw(u32(v0) + 8);
    a0 = lw(u32(v0) + 0xc4);
    if(a0 != 0){
        t9 = lw(u32(a0));
        t9 = lw(u32(t9) + 0x2c);
        if(call.guest(u32(t9),0x3a9710))return;
    L_3a9710:;
        if(v0 != 0) goto L_3a9728;
    }
    v0 = 0x3f800000;
    sw(u32(s1) + 0x14, u32(v0));
    v0 = 0;
    goto L_3a9808;
L_3a9728:;
    v1 = lw(u32(s1) + 0x604);
    a0 = 0x660;
    v0 = sx32(u32(v1) + 4);
    sw(u32(s1) + 0x604, u32(v0));
    s0 = lw(u32(v1));
    v1 = lw(u32(s1) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s1) + 0x604, u32(v0));
    fu[21] = lwu(u32(v1));
    v1 = lw(u32(s1) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s1) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    v1 = lw(u32(s1) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s1) + 0x604, u32(v0));
    s4 = lw(u32(v1));
    s3 = lw(u32(s1) + 0x604);
    fu[20] = bozo::ps2f::fromInt(fu[0]);
    if(call.guest(0x2bff10,0x3a9778))return;
L_3a9778:;
    s2 = v0;
    if(v0 != 0){
        a0 = s2;
        if(call.direct(0x3687d0,0x3a9788))return;
    }
L_3a9788:;
    a1 = s3;
    fu[12] = fu[21];
    a2 = s4;
    fu[13] = fu[20];
    a0 = s2;
    sw(u32(s2) + 0x14, u32(s0));
    if(call.direct(0x368610,0x3a97a4))return;
L_3a97a4:;
    if(v0 != 0){
        if(call.direct(0x373a80,0x3a97b4))return;
    L_3a97b4:;
        v1 = 0x3f800000;
        if(v0 == 0){
            v0 = 1;
            sw(u32(s1) + 0x14, u32(v1));
            goto L_3a9808;
        }
        at = 0x490000;
        v0 = lw(0x48e048);   // the field manager
        a1 = s2;
        a0 = lw(u32(v0) + 4);
        t9 = lw(u32(a0) + 0x10);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a97e8))return;
    L_3a97e8:;
    }else{
        t9 = lw(u32(s2));
        t9 = lw(u32(t9) + 0x10);
        a0 = s2;
        if(call.guest(u32(t9),0x3a9800))return;
    }
L_3a9800:;
    v0 = 1;
L_3a9808:;
    ra = ld(u32(sp) + 0x60);
    call.load128(u32(sp) + 0x50, 20);
    fu[21] = lwu(u32(sp) + 4);
    call.load128(u32(sp) + 0x40, 19);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x30, 18);
    call.load128(u32(sp) + 0x20, 17);
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0x70);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3a9830[]={
    {0x3a98a0,0x134d18},
    {0x3a98c8,0x2bff10},
    {0x3a98d8,0x42bd30,true},
    {0x3a98e4,0x42aad0,true},
    {0x3a9928,0},
};
}
// mod003::fn_3a9830 (mod003 3a9830): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3a9830,"mod003::fn_3a9830",0x27bdff90u,kSites_3a9830)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3a9830:break;
    case 0x3a98a0:goto L_3a98a0;
    case 0x3a98c8:goto L_3a98c8;
    case 0x3a98d8:goto L_3a98d8;
    case 0x3a98e4:goto L_3a98e4;
    case 0x3a9928:goto L_3a9928;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x70);
    at = 0x490000;
    sd(u32(sp) + 0x40, ra);
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    s3 = a0;
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    v0 = lw(0x48e048);   // the field manager
    v0 = lw(u32(v0) + 8);
    v0 = lw(u32(v0) + 0xc4);
    s0 = a1;
    if(v0 != 0){
        fu[1] = lwu(u32(v0) + 0x114);
        fu[0] = 0;
        bozo::fcompare(ctx, bozo::ps2f::le(fu[1], fu[0]));
        if(!bozo::fcond(ctx)) goto L_3a9930;
        v1 = lw(u32(s3) + 0x604);
        a0 = sx32(u32(sp) + 0x50);
        a2 = 0x10;
        v0 = sx32(u32(v1) + 4);
        sw(u32(s3) + 0x604, u32(v0));
        s2 = lw(u32(v1));
        a1 = lw(u32(s3) + 0x604);
        s1 = 0;
        if(call.guest(0x134d18,0x3a98a0))return;
    L_3a98a0:;
        at = s0 < 6 ? 1 : 0;
        sb(u32(sp) + 0x60, 0);
        if(at == 0){
            v0 = lw(u32(s3) + 0x604);
            v0 = sx32(u32(v0) + 0x10);
            sw(u32(s3) + 0x604, u32(v0));
            v0 = lw(u32(s3) + 0x604);
            s1 = lw(u32(v0));
        }
        a0 = 0x400;
        if(call.guest(0x2bff10,0x3a98c8))return;
    L_3a98c8:;
        s0 = v0;
        if(v0 != 0){
            a0 = s0;
            if(call.direct(0x42bd30,0x3a98d8))return;
        }
    L_3a98d8:;
        a0 = s0;
        a1 = sx32(u32(sp) + 0x50);
        if(call.direct(0x42aad0,0x3a98e4))return;
    L_3a98e4:;
        v0 = s1 & 1;
        sw(u32(s0) + 0x14, u32(s2));
        if(v0 != 0){
            a0 = lbu(u32(s0) + 0x3f4);
            v0 = -5;
            v1 = 4;
            v0 = a0 & v0;
            v0 = v0 | v1;
            sb(u32(s0) + 0x3f4, u32(v0));
        }
        at = 0x490000;
        v0 = lw(0x48e048);   // the field manager
        a1 = s0;
        a0 = lw(u32(v0) + 4);
        t9 = lw(u32(a0) + 0x10);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3a9928))return;
    L_3a9928:;
        v0 = 1;
        goto L_3a9940;
    }
L_3a9930:;
    v0 = 0x3f800000;
    sw(u32(s3) + 0x14, u32(v0));
    v0 = 0;
L_3a9940:;
    ra = ld(u32(sp) + 0x40);
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x70);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3aa180[]={
    {0x3aa1b8,0x383950,true},
    {0x3aa1f0,0x2bff10},
    {0x3aa200,0x3ceb10,true},
    {0x3aa244,0x3a9b70},
    {0x3aa25c,0},
};
}
// mod003::fn_3aa180 (mod003 3aa180): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3aa180,"mod003::fn_3aa180",0x27bdffb0u,kSites_3aa180)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3aa180:break;
    case 0x3aa1b8:goto L_3aa1b8;
    case 0x3aa1f0:goto L_3aa1f0;
    case 0x3aa200:goto L_3aa200;
    case 0x3aa244:goto L_3aa244;
    case 0x3aa25c:goto L_3aa25c;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x50);
    at = 0x490000;
    sd(u32(sp) + 0x40, ra);
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    s3 = a0;
    call.save128(u32(sp) + 0x10, 17);
    s2 = a1;
    call.save128(u32(sp), 16);
    v0 = lw(u32(a0) + 0x604);
    v1 = lw(0x48e048);   // the field manager
    a0 = lw(u32(v1) + 4);
    a1 = lw(u32(v0) + 4);
    if(call.direct(0x383950,0x3aa1b8))return;
L_3aa1b8:;
    s1 = v0;
    if(s1 != 0){
        fu[1] = lwu(u32(s1) + 0x114);
        fu[0] = 0;
        bozo::fcompare(ctx, bozo::ps2f::le(fu[1], fu[0]));
        v1 = 0x3f800000;
        if(bozo::fcond(ctx)) goto L_3aa1e8;
        v0 = 0;
        sw(u32(s3) + 0x14, u32(v1));
        goto L_3aa290;
    }
L_3aa1e8:;
    a0 = 0x4b0;
    if(call.guest(0x2bff10,0x3aa1f0))return;
L_3aa1f0:;
    s0 = v0;
    if(v0 != 0){
        a0 = s0;
        if(call.direct(0x3ceb10,0x3aa200))return;
    L_3aa200:;
        v0 = 0x160000;
        v1 = 0x20000;
        v0 = 0x15f750;
        sw(u32(s0), u32(v0));
        a0 = lw(u32(s0) + 0x18);
        v0 = 0x8080000;
        v0 = 0x808000e;
        v1 = a0 | v1;
        sw(u32(s0) + 0x18, u32(v1));
        v1 = lw(u32(s0) + 0x2bc);
        v0 = v1 | v0;
        sw(u32(s0) + 0x2bc, u32(v0));
    }
    a2 = s2;
    a3 = s1;
    a0 = s3;
    a1 = s0;
    if(call.guest(0x3a9b70,0x3aa244))return;
L_3aa244:;
    if(v0 == 0){
        t9 = lw(u32(s0));
        t9 = lw(u32(t9) + 0x10);
        a0 = s0;
        if(call.guest(u32(t9),0x3aa25c))return;
    L_3aa25c:;
    }
    v0 = lb(u32(s3) + 0x68c);
    v0 = sx32(u32(v0) + 1);
    sb(u32(s3) + 0x68c, u32(v0));
    v0 = lb(u32(s3) + 0x68c);
    at = s64(v0) < 4ll ? 1u : 0u;
    if(at == 0){
        sb(u32(s3) + 0x68c, 0);
        v0 = 0x3f800000;
        sw(u32(s3) + 0x14, u32(v0));
    }
    v0 = 1;
L_3aa290:;
    ra = ld(u32(sp) + 0x40);
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x50);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3aa2b0[]={
    {0x3aa2e8,0x383950,true},
    {0x3aa320,0x2bff10},
    {0x3aa330,0x43a220,true},
    {0x3aa344,0x3a9b70},
    {0x3aa35c,0},
};
}
// mod003::fn_3aa2b0 (mod003 3aa2b0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3aa2b0,"mod003::fn_3aa2b0",0x27bdffb0u,kSites_3aa2b0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3aa2b0:break;
    case 0x3aa2e8:goto L_3aa2e8;
    case 0x3aa320:goto L_3aa320;
    case 0x3aa330:goto L_3aa330;
    case 0x3aa344:goto L_3aa344;
    case 0x3aa35c:goto L_3aa35c;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x50);
    at = 0x490000;
    sd(u32(sp) + 0x40, ra);
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    s3 = a1;
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    v0 = lw(u32(a0) + 0x604);
    s0 = a0;
    v1 = lw(0x48e048);   // the field manager
    a0 = lw(u32(v1) + 4);
    a1 = lw(u32(v0) + 4);
    if(call.direct(0x383950,0x3aa2e8))return;
L_3aa2e8:;
    s2 = v0;
    if(s2 != 0){
        fu[1] = lwu(u32(s2) + 0x114);
        fu[0] = 0;
        bozo::fcompare(ctx, bozo::ps2f::le(fu[1], fu[0]));
        v1 = 0x3f800000;
        if(bozo::fcond(ctx)) goto L_3aa318;
        v0 = 0;
        sw(u32(s0) + 0x14, u32(v1));
        goto L_3aa390;
    }
L_3aa318:;
    a0 = 0x7d0;
    if(call.guest(0x2bff10,0x3aa320))return;
L_3aa320:;
    s1 = v0;
    if(v0 != 0){
        a0 = s1;
        if(call.direct(0x43a220,0x3aa330))return;
    }
L_3aa330:;
    a2 = s3;
    a3 = s2;
    a0 = s0;
    a1 = s1;
    if(call.guest(0x3a9b70,0x3aa344))return;
L_3aa344:;
    if(v0 == 0){
        t9 = lw(u32(s1));
        t9 = lw(u32(t9) + 0x10);
        a0 = s1;
        if(call.guest(u32(t9),0x3aa35c))return;
    L_3aa35c:;
    }
    v0 = lb(u32(s0) + 0x68c);
    v0 = sx32(u32(v0) + 1);
    sb(u32(s0) + 0x68c, u32(v0));
    v0 = lb(u32(s0) + 0x68c);
    at = s64(v0) < 4ll ? 1u : 0u;
    if(at == 0){
        sb(u32(s0) + 0x68c, 0);
        v0 = 0x3f800000;
        sw(u32(s0) + 0x14, u32(v0));
    }
    v0 = 1;
L_3aa390:;
    ra = ld(u32(sp) + 0x40);
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x50);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3abbd0[]={
    {0x3abc00,0},
    {0x3abc38,0},
    {0x3abc48,0x120540},
};
}
// mod003::fn_3abbd0 (mod003 3abbd0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3abbd0,"mod003::fn_3abbd0",0x27bdffb0u,kSites_3abbd0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3abbd0:break;
    case 0x3abc00:goto L_3abc00;
    case 0x3abc38:goto L_3abc38;
    case 0x3abc48:goto L_3abc48;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x50);
    at = 0x490000;
    sd(u32(sp) + 0x40, ra);
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    v0 = lw(0x48e048);   // the field manager
    v1 = lw(u32(a0) + 0x604);
    s3 = lw(u32(v0) + 0x2c);
    s2 = lw(u32(v1));
    s0 = lw(u32(s3) + 8);
L_3abc00:;
    v0 = 0 < s0 ? 1 : 0;
    v0 = v0 ^ 1;
    s1 = s0;
    if(v0 == 0){
        if(s3 == s0) goto L_3abc50;
        v0 = lw(u32(s1) + 0x18);
        s0 = lw(u32(s0) + 8);
        if(s2 != v0){if(call.checkpoint(32,0x3abc00)){call.left=true;return;} goto L_3abc00;}
        t9 = lw(u32(s3) + 0x10);
        a0 = s3;
        t9 = lw(u32(t9) + 0x1c);
        a1 = s1;
        if(call.guest(u32(t9),0x3abc38))return;
    L_3abc38:;
        at = 0x360000;
        a0 = lw(0x35dda8);
        a1 = s1;
        if(call.guest(0x120540,0x3abc48))return;
    L_3abc48:;
        if(call.checkpoint(32,0x3abc00)){call.left=true;return;}
        goto L_3abc00;
    }
L_3abc50:;
    ra = ld(u32(sp) + 0x40);
    call.load128(u32(sp) + 0x30, 19);
    v0 = 1;
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x50);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3abc70[]={
    {0x3abec8,0x2bff10},
    {0x3abf14,0x3aa770,true},
    {0x3abf38,0},
};
}
// mod003::fn_3abc70 (mod003 3abc70): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3abc70,"mod003::fn_3abc70",0x27bdff10u,kSites_3abc70)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3abc70:break;
    case 0x3abec8:goto L_3abec8;
    case 0x3abf14:goto L_3abf14;
    case 0x3abf38:goto L_3abf38;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0xf0);
    v0 = 0x3f800000;
    sd(u32(sp) + 0x80, ra);
    call.save128(u32(sp) + 0x70, 22);
    call.save128(u32(sp) + 0x60, 21);
    call.save128(u32(sp) + 0x50, 20);
    call.save128(u32(sp) + 0x40, 19);
    call.save128(u32(sp) + 0x30, 18);
    call.save128(u32(sp) + 0x20, 17);
    call.save128(u32(sp) + 0x10, 16);
    a2 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a2) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    s5 = lw(u32(a2));
    a2 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a2) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    fu[0] = lwu(u32(a2));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0xe0, fu[0]);
    a2 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a2) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    fu[0] = lwu(u32(a2));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0xe4, fu[0]);
    a2 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a2) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    fu[0] = lwu(u32(a2));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0xec, u32(v0));
    sw(u32(sp) + 0xe8, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0xd0, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0xd4, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0xd8, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(u32(v1));
    s1 = 0;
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
    v1 = 0x40c90000;
    v0 = 0x43b40000;
    v1 = 0x40c90fdb;
    fu[1] = u32(v1);
    fu[0] = u32(v0);
    fu[1] = bozo::fmul(ctx, fu[1], fu[2]);
    fu[0] = bozo::fdiv(ctx, fu[1], fu[0]);
    sw(u32(sp) + 0xdc, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(u32(v1));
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
    v1 = 0x40c90000;
    v0 = 0x43b40000;
    v1 = 0x40c90fdb;
    fu[1] = u32(v1);
    fu[0] = u32(v0);
    fu[1] = bozo::fmul(ctx, fu[1], fu[2]);
    fu[0] = bozo::fdiv(ctx, fu[1], fu[0]);
    sw(u32(sp) + 0xc0, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(u32(v1));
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
    v1 = 0x40c90000;
    v0 = 0x43b40000;
    v1 = 0x40c90fdb;
    at = a1 < 0xe ? 1 : 0;
    fu[1] = u32(v1);
    fu[0] = u32(v0);
    fu[1] = bozo::fmul(ctx, fu[1], fu[2]);
    fu[0] = bozo::fdiv(ctx, fu[1], fu[0]);
    sw(u32(sp) + 0xc4, fu[0]);
    a2 = lw(u32(a0) + 0x604);
    v1 = lw(u32(a2));
    v0 = sx32(u32(a2) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    s3 = v1 << 40;
    v0 = lw(u32(a2));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v0) >> 24);
    s6 = v0 & 0xff;
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    s2 = lw(u32(v1));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    s4 = lw(u32(v1));
    s3 = s3 >> 40;
    if(at == 0){
        v1 = lw(u32(a0) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(a0) + 0x604, u32(v0));
        s1 = lw(u32(v1));
    }
    a0 = 0xb0;
    if(call.guest(0x2bff10,0x3abec8))return;
L_3abec8:;
    s0 = v0;
    if(v0 != 0){
        call.load128(u32(sp) + 0xc0, 12);
        a1 = s5;
        call.load128(u32(sp) + 0xd0, 3);
        t1 = s2;
        call.load128(u32(sp) + 0xe0, 2);
        t2 = s4;
        t3 = s3;
        a0 = s0;
        a2 = sx32(u32(sp) + 0xb0);
        a3 = sx32(u32(sp) + 0xa0);
        t0 = sx32(u32(sp) + 0x90);
        call.save128(u32(sp) + 0x90, 12);
        call.save128(u32(sp) + 0xa0, 3);
        call.save128(u32(sp) + 0xb0, 2);
        sd(u32(sp), s6);
        sd(u32(sp) + 8, s1);
        if(call.direct(0x3aa770,0x3abf14))return;
    L_3abf14:;
    }
    at = 0x490000;
    v0 = lw(0x48e048);   // the field manager
    a1 = s0;
    a0 = lw(u32(v0) + 0x2c);
    t9 = lw(u32(a0) + 0x10);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3abf38))return;
L_3abf38:;
    ra = ld(u32(sp) + 0x80);
    v0 = 1;
    call.load128(u32(sp) + 0x70, 22);
    call.load128(u32(sp) + 0x60, 21);
    call.load128(u32(sp) + 0x50, 20);
    call.load128(u32(sp) + 0x40, 19);
    call.load128(u32(sp) + 0x30, 18);
    call.load128(u32(sp) + 0x20, 17);
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0xf0);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3abf70[]={
    {0x3ac14c,0x2bff10},
    {0x3ac184,0x3aabd0,true},
    {0x3ac1a8,0},
};
}
// mod003::fn_3abf70 (mod003 3abf70): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3abf70,"mod003::fn_3abf70",0x27bdff60u,kSites_3abf70)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3abf70:break;
    case 0x3ac14c:goto L_3ac14c;
    case 0x3ac184:goto L_3ac184;
    case 0x3ac1a8:goto L_3ac1a8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0xa0);
    v0 = 0x3f800000;
    sd(u32(sp) + 0x50, ra);
    call.save128(u32(sp) + 0x40, 20);
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    a1 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a1) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    s0 = lw(u32(a1));
    a1 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a1) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    fu[0] = lwu(u32(a1));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0x90, fu[0]);
    a1 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a1) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    fu[0] = lwu(u32(a1));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0x94, fu[0]);
    a1 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a1) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    fu[0] = lwu(u32(a1));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0x9c, u32(v0));
    sw(u32(sp) + 0x98, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(u32(v1));
    v1 = sx32(u32(v0) >> 1);
    if(s64(v0) >= 0){
        fu[0] = u32(v0);
        fu[0] = bozo::ps2f::fromInt(fu[0]);
    }else{
        v0 = v0 & 1;
        v1 = v1 | v0;
        fu[0] = u32(v1);
        fu[0] = bozo::ps2f::fromInt(fu[0]);
        fu[0] = bozo::fadd(ctx, fu[0], fu[0]);
    }
    sw(u32(sp) + 0x80, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(u32(v1));
    v1 = sx32(u32(v0) >> 1);
    if(s64(v0) >= 0){
        fu[0] = u32(v0);
        fu[0] = bozo::ps2f::fromInt(fu[0]);
    }else{
        v0 = v0 & 1;
        v1 = v1 | v0;
        fu[0] = u32(v1);
        fu[0] = bozo::ps2f::fromInt(fu[0]);
        fu[0] = bozo::fadd(ctx, fu[0], fu[0]);
    }
    sw(u32(sp) + 0x84, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(u32(v1));
    v1 = sx32(u32(v0) >> 1);
    if(s64(v0) >= 0){
        fu[0] = u32(v0);
        fu[0] = bozo::ps2f::fromInt(fu[0]);
    }else{
        v0 = v0 & 1;
        v1 = v1 | v0;
        fu[0] = u32(v1);
        fu[0] = bozo::ps2f::fromInt(fu[0]);
        fu[0] = bozo::fadd(ctx, fu[0], fu[0]);
    }
    sw(u32(sp) + 0x88, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(u32(v1));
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
    v1 = 0x40000000;
    v0 = 0x40490000;
    fu[1] = u32(v1);
    v0 = 0x40490fdb;
    fu[0] = u32(v0);
    fu[1] = bozo::fmul(ctx, fu[1], fu[2]);
    v0 = 0x43b40000;
    fu[1] = bozo::fmul(ctx, fu[0], fu[1]);
    fu[0] = u32(v0);
    fu[0] = bozo::fdiv(ctx, fu[1], fu[0]);
    sw(u32(sp) + 0x8c, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    s2 = lbu(u32(v1));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(u32(a0) + 0x604);
    s3 = lw(u32(v1));
    s4 = lw(u32(v0));
    a0 = 0xc0;
    if(call.guest(0x2bff10,0x3ac14c))return;
L_3ac14c:;
    s1 = v0;
    if(v0 != 0){
        call.load128(u32(sp) + 0x80, 3);
        a1 = s0;
        call.load128(u32(sp) + 0x90, 2);
        t0 = s2;
        t1 = s3;
        t2 = s4;
        a0 = s1;
        a2 = sx32(u32(sp) + 0x70);
        a3 = sx32(u32(sp) + 0x60);
        call.save128(u32(sp) + 0x60, 3);
        call.save128(u32(sp) + 0x70, 2);
        if(call.direct(0x3aabd0,0x3ac184))return;
    L_3ac184:;
    }
    at = 0x490000;
    v0 = lw(0x48e048);   // the field manager
    a1 = s1;
    a0 = lw(u32(v0) + 0x2c);
    t9 = lw(u32(a0) + 0x10);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3ac1a8))return;
L_3ac1a8:;
    ra = ld(u32(sp) + 0x50);
    v0 = 1;
    call.load128(u32(sp) + 0x40, 20);
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0xa0);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3ac1d0[]={
    {0x3ac3b0,0x2bff10},
    {0x3ac3f0,0x3aada0,true},
    {0x3ac410,0},
};
}
// mod003::fn_3ac1d0 (mod003 3ac1d0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3ac1d0,"mod003::fn_3ac1d0",0x27bdff30u,kSites_3ac1d0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3ac1d0:break;
    case 0x3ac3b0:goto L_3ac3b0;
    case 0x3ac3f0:goto L_3ac3f0;
    case 0x3ac410:goto L_3ac410;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0xd0);
    v0 = 0x3f800000;
    sd(u32(sp) + 0x80, ra);
    call.save128(u32(sp) + 0x70, 22);
    call.save128(u32(sp) + 0x60, 21);
    call.save128(u32(sp) + 0x50, 20);
    call.save128(u32(sp) + 0x40, 19);
    call.save128(u32(sp) + 0x30, 18);
    call.save128(u32(sp) + 0x20, 17);
    call.save128(u32(sp) + 0x10, 16);
    a2 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a2) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    s5 = lw(u32(a2));
    a2 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a2) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    fu[0] = lwu(u32(a2));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0xc0, fu[0]);
    a2 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a2) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    fu[0] = lwu(u32(a2));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0xc4, fu[0]);
    a2 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a2) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    fu[0] = lwu(u32(a2));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0xcc, u32(v0));
    sw(u32(sp) + 0xc8, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0xb0, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0xb4, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(u32(v1));
    s1 = 0;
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
    v1 = 0x40c90000;
    v0 = 0x43b40000;
    v1 = 0x40c90fdb;
    fu[1] = u32(v1);
    fu[0] = u32(v0);
    fu[1] = bozo::fmul(ctx, fu[1], fu[2]);
    fu[0] = bozo::fdiv(ctx, fu[1], fu[0]);
    sw(u32(sp) + 0xb8, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(u32(v1));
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
    v1 = 0x40c90000;
    v0 = 0x43b40000;
    v1 = 0x40c90fdb;
    at = a1 < 0xc ? 1 : 0;
    fu[1] = u32(v1);
    fu[0] = u32(v0);
    fu[1] = bozo::fmul(ctx, fu[1], fu[2]);
    fu[0] = bozo::fdiv(ctx, fu[1], fu[0]);
    sw(u32(sp) + 0xbc, fu[0]);
    a2 = lw(u32(a0) + 0x604);
    v1 = lw(u32(a2));
    v0 = sx32(u32(a2) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    s3 = v1 << 40;
    v0 = lw(u32(a2));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v0) >> 24);
    s6 = v0 & 0xff;
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    s2 = lw(u32(v1));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    s4 = lw(u32(v1));
    s3 = s3 >> 40;
    if(at == 0){
        v1 = lw(u32(a0) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(a0) + 0x604, u32(v0));
        s1 = lw(u32(v1));
    }
    a0 = 0x70;
    if(call.guest(0x2bff10,0x3ac3b0))return;
L_3ac3b0:;
    s0 = v0;
    if(v0 != 0){
        call.load128(u32(sp) + 0xb0, 3);
        a1 = s5;
        call.load128(u32(sp) + 0xc0, 2);
        t0 = s2;
        t1 = s4;
        t2 = s3;
        t3 = s6;
        a0 = s0;
        a2 = sx32(u32(sp) + 0xa0);
        a3 = sx32(u32(sp) + 0x90);
        call.save128(u32(sp) + 0x90, 3);
        call.save128(u32(sp) + 0xa0, 2);
        sd(u32(sp), s1);
        if(call.direct(0x3aada0,0x3ac3f0))return;
    }
L_3ac3f0:;
    at = 0x490000;
    v0 = lw(0x48e048);   // the field manager
    a1 = s0;
    a0 = lw(u32(v0) + 0x2c);
    t9 = lw(u32(a0) + 0x10);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3ac410))return;
L_3ac410:;
    ra = ld(u32(sp) + 0x80);
    v0 = 1;
    call.load128(u32(sp) + 0x70, 22);
    call.load128(u32(sp) + 0x60, 21);
    call.load128(u32(sp) + 0x50, 20);
    call.load128(u32(sp) + 0x40, 19);
    call.load128(u32(sp) + 0x30, 18);
    call.load128(u32(sp) + 0x20, 17);
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0xd0);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3ac440[]={
    {0x3ac51c,0x2bff10},
    {0x3ac554,0x3ab060,true},
    {0x3ac578,0},
};
}
// mod003::fn_3ac440 (mod003 3ac440): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3ac440,"mod003::fn_3ac440",0x27bdff60u,kSites_3ac440)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3ac440:break;
    case 0x3ac51c:goto L_3ac51c;
    case 0x3ac554:goto L_3ac554;
    case 0x3ac578:goto L_3ac578;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0xa0);
    v0 = 0x3f800000;
    sd(u32(sp) + 0x50, ra);
    call.save128(u32(sp) + 0x40, 20);
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    a1 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a1) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    s0 = lw(u32(a1));
    a1 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a1) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    fu[0] = lwu(u32(a1));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0x90, fu[0]);
    a1 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a1) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    fu[0] = lwu(u32(a1));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0x94, fu[0]);
    a1 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a1) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    fu[0] = lwu(u32(a1));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0x9c, u32(v0));
    sw(u32(sp) + 0x98, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0x80, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0x84, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    s2 = lbu(u32(v1));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(u32(a0) + 0x604);
    s3 = lw(u32(v1));
    s4 = lw(u32(v0));
    a0 = 0x80;
    if(call.guest(0x2bff10,0x3ac51c))return;
L_3ac51c:;
    s1 = v0;
    if(v0 != 0){
        call.load128(u32(sp) + 0x80, 3);
        a1 = s0;
        call.load128(u32(sp) + 0x90, 2);
        t0 = s2;
        t1 = s3;
        t2 = s4;
        a0 = s1;
        a2 = sx32(u32(sp) + 0x70);
        a3 = sx32(u32(sp) + 0x60);
        call.save128(u32(sp) + 0x60, 3);
        call.save128(u32(sp) + 0x70, 2);
        if(call.direct(0x3ab060,0x3ac554))return;
    L_3ac554:;
    }
    at = 0x490000;
    v0 = lw(0x48e048);   // the field manager
    a1 = s1;
    a0 = lw(u32(v0) + 0x2c);
    t9 = lw(u32(a0) + 0x10);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3ac578))return;
L_3ac578:;
    ra = ld(u32(sp) + 0x50);
    v0 = 1;
    call.load128(u32(sp) + 0x40, 20);
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0xa0);
    return;
}

// mod003::fn_3ad0d0 (mod003 3ad0d0): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3ad0d0,"mod003::fn_3ad0d0",leaf,v0,0x8c830604u)
{
    VP2S_LIFTED_NAMES;
    v1 = lw(u32(a0) + 0x604);
    at = 0x360000;
    v0 = 1;
    v1 = lw(u32(v1));
    v1 = v1 & 1;
    v1 = 0 < v1 ? 1 : 0;
    sb(0x3590e0, u32(v1));
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3ad0f0[]={
    {0x3ad140,0},
    {0x3ad184,0x1ff000},
    {0x3ad18c,0x2bedb0},
    {0x3ad19c,0},
    {0x3ad1bc,0x1ff000},
    {0x3ad1c4,0x2bedb0},
    {0x3ad1d4,0},
    {0x3ad200,0},
    {0x3ad230,0x1ff300},
    {0x3ad238,0x2bedb0},
    {0x3ad248,0},
};
}
// mod003::fn_3ad0f0 (mod003 3ad0f0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3ad0f0,"mod003::fn_3ad0f0",0x27bdffb0u,kSites_3ad0f0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3ad0f0:break;
    case 0x3ad140:goto L_3ad140;
    case 0x3ad184:goto L_3ad184;
    case 0x3ad18c:goto L_3ad18c;
    case 0x3ad19c:goto L_3ad19c;
    case 0x3ad1bc:goto L_3ad1bc;
    case 0x3ad1c4:goto L_3ad1c4;
    case 0x3ad1d4:goto L_3ad1d4;
    case 0x3ad200:goto L_3ad200;
    case 0x3ad230:goto L_3ad230;
    case 0x3ad238:goto L_3ad238;
    case 0x3ad248:goto L_3ad248;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x50);
    v0 = 0xffffffff80000000ull;
    sd(u32(sp) + 0x40, ra);
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    a1 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a1) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    s1 = lw(u32(a1));
    v0 = s1 & v0;
    if(v0 != 0){
        s0 = s1 << 33;
        s3 = 0;
        s1 = 0x360000;
        s0 = s0 >> 33;
        s1 = 0x358fe0;
        for(;;){
        L_3ad140:;
            s2 = lw(u32(s1));
            if(s2 != 0){
                v1 = lhu(u32(s2) + 0x6c);
                v0 = 0x4042;
                {const bool c=v1 == v0; v0 = 0x4041; if(c){goto L_3ad1a8;}}
                if(v1 != v0){
                    goto L_3ad1d8;
                }
                v0 = lw(u32(s2) + 0x244);
                a0 = s2;
                if(s0 != v0) goto L_3ad1d8;
                if(call.guest(0x1ff000,0x3ad184))return;
            L_3ad184:;
                a0 = s2;
                if(call.guest(0x2bedb0,0x3ad18c))return;
            L_3ad18c:;
                t9 = lw(u32(s2));
                t9 = lw(u32(t9) + 0x10);
                a0 = s2;
                if(call.guest(u32(t9),0x3ad19c))return;
            L_3ad19c:;
                goto L_3ad1d8;
            L_3ad1a8:;
                v0 = lw(u32(s2) + 0x254);
                a0 = s2;
                if(s0 != v0) goto L_3ad1d8;
                if(call.guest(0x1ff000,0x3ad1bc))return;
            L_3ad1bc:;
                a0 = s2;
                if(call.guest(0x2bedb0,0x3ad1c4))return;
            L_3ad1c4:;
                t9 = lw(u32(s2));
                t9 = lw(u32(t9) + 0x10);
                a0 = s2;
                if(call.guest(u32(t9),0x3ad1d4))return;
            L_3ad1d4:;
            }
        L_3ad1d8:;
            s3 = sx32(u32(s3) + 1);
            v0 = s64(s3) < 64ll ? 1u : 0u;
            s1 = sx32(u32(s1) + 4);
            if(v0 == 0)break;
            if(call.checkpoint(32,0x3ad140)){call.left=true;return;}
        }
    }else{
        s2 = 0x360000;
        s0 = 0;
        s2 = 0x358e60;
        for(;;){
        L_3ad200:;
            s3 = lw(u32(s2));
            if(s3 != 0){
                v1 = lhu(u32(s3) + 0x6c);
                v0 = 0x4040;
                if(v1 != v0) goto L_3ad248;
                v0 = lw(u32(s3) + 0x274);
                a0 = s3;
                if(s1 != v0) goto L_3ad248;
                if(call.guest(0x1ff300,0x3ad230))return;
            L_3ad230:;
                a0 = s3;
                if(call.guest(0x2bedb0,0x3ad238))return;
            L_3ad238:;
                t9 = lw(u32(s3));
                t9 = lw(u32(t9) + 0x10);
                a0 = s3;
                if(call.guest(u32(t9),0x3ad248))return;
            }
        L_3ad248:;
            s0 = sx32(u32(s0) + 1);
            v0 = s64(s0) < 64ll ? 1u : 0u;
            s2 = sx32(u32(s2) + 4);
            if(v0 == 0)break;
            if(call.checkpoint(32,0x3ad200)){call.left=true;return;}
        }
    }
    ra = ld(u32(sp) + 0x40);
    call.load128(u32(sp) + 0x30, 19);
    v0 = 1;
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x50);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3ad280[]={
    {0x3ad318,0x1ff160},
    {0x3ad338,0},
    {0x3ad37c,0},
    {0x3ad3a4,0},
    {0x3ad3c8,0x1ff1b0},
    {0x3ad3e0,0},
    {0x3ad410,0},
};
}
// mod003::fn_3ad280 (mod003 3ad280): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3ad280,"mod003::fn_3ad280",0x27bdff90u,kSites_3ad280)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3ad280:break;
    case 0x3ad318:goto L_3ad318;
    case 0x3ad338:goto L_3ad338;
    case 0x3ad37c:goto L_3ad37c;
    case 0x3ad3a4:goto L_3ad3a4;
    case 0x3ad3c8:goto L_3ad3c8;
    case 0x3ad3e0:goto L_3ad3e0;
    case 0x3ad410:goto L_3ad410;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x70);
    v1 = 0x3f800000;
    sd(u32(sp) + 0x50, ra);
    t0 = sx32(u32(sp) + 0x64);
    call.save128(u32(sp) + 0x40, 20);
    a3 = sx32(u32(sp) + 0x68);
    call.save128(u32(sp) + 0x30, 19);
    v0 = 0xffffffff80000000ull;
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    a2 = lw(u32(a0) + 0x604);
    a1 = sx32(u32(a2) + 4);
    sw(u32(a0) + 0x604, u32(a1));
    s4 = lw(u32(a2));
    sw(u32(sp) + 0x60, 0);
    v0 = s4 & v0;
    sw(u32(t0), 0);
    sw(u32(a3), 0);
    sw(u32(sp) + 0x6c, u32(v1));
    a1 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a1) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    fu[0] = lwu(u32(a1));
    sw(u32(sp) + 0x60, fu[0]);
    a1 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a1) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    fu[0] = lwu(u32(a1));
    sw(u32(t0), fu[0]);
    a1 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a1) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    fu[0] = lwu(u32(a1));
    sw(u32(a3), fu[0]);
    if(v0 != 0){
        if(call.guest(0x1ff160,0x3ad318))return;
    L_3ad318:;
        s3 = v0;
        at = 0ll < s64(s3) ? 1u : 0u;
        s2 = 0;
        if(at == 0) goto L_3ad420;
        s0 = s4 << 33;
        s1 = 0x360000;
        s0 = s0 >> 33;
        s1 = 0x358fe0;
        for(;;){
        L_3ad338:;
            a0 = lw(u32(s1));
            v0 = 0x4042;
            v1 = lhu(u32(a0) + 0x6c);
            {const bool c=v1 == v0; v0 = 0x4041; if(c){goto L_3ad388;}}
            if(v1 != v0){
                goto L_3ad3a8;
            }
            v0 = lw(u32(a0) + 0x244);
            if(s0 != v0) goto L_3ad3a8;
            t9 = lw(u32(a0));
            t9 = lw(u32(t9) + 0x20);
            a1 = sx32(u32(sp) + 0x60);
            if(call.guest(u32(t9),0x3ad37c))return;
        L_3ad37c:;
            goto L_3ad3a8;
        L_3ad388:;
            v0 = lw(u32(a0) + 0x254);
            if(s0 == v0){
                t9 = lw(u32(a0));
                t9 = lw(u32(t9) + 0x20);
                a1 = sx32(u32(sp) + 0x60);
                if(call.guest(u32(t9),0x3ad3a4))return;
            L_3ad3a4:;
            }
        L_3ad3a8:;
            s2 = sx32(u32(s2) + 1);
            v0 = s64(s2) < s64(s3) ? 1u : 0u;
            s1 = sx32(u32(s1) + 4);
            if(v0 == 0)break;
            if(call.checkpoint(32,0x3ad338)){call.left=true;return;}
        }
    }else{
        if(call.guest(0x1ff1b0,0x3ad3c8))return;
    L_3ad3c8:;
        s0 = v0;
        at = 0ll < s64(s0) ? 1u : 0u;
        s2 = 0;
        if(at == 0) goto L_3ad420;
        s1 = 0x360000;
        s1 = 0x358e60;
        for(;;){
        L_3ad3e0:;
            a0 = lw(u32(s1));
            v0 = 0x4040;
            v1 = lhu(u32(a0) + 0x6c);
            if(v1 == v0){
                v0 = lw(u32(a0) + 0x274);
                if(s4 != v0) goto L_3ad410;
                t9 = lw(u32(a0));
                t9 = lw(u32(t9) + 0x20);
                a1 = sx32(u32(sp) + 0x60);
                if(call.guest(u32(t9),0x3ad410))return;
            }
        L_3ad410:;
            s2 = sx32(u32(s2) + 1);
            v0 = s64(s2) < s64(s0) ? 1u : 0u;
            s1 = sx32(u32(s1) + 4);
            if(v0 == 0)break;
            if(call.checkpoint(32,0x3ad3e0)){call.left=true;return;}
        }
    }
L_3ad420:;
    ra = ld(u32(sp) + 0x50);
    call.load128(u32(sp) + 0x40, 20);
    v0 = 1;
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x70);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3ad450[]={
    {0x3ad564,0x100ab0},
    {0x3ad574,0x2494c0},
    {0x3ad5cc,0},
    {0x3ad5e0,0},
    {0x3ad5f4,0x1ff0b0},
    {0x3ad610,0},
    {0x3ad624,0x100ab0},
    {0x3ad634,0x2494c0},
    {0x3ad68c,0},
    {0x3ad6a0,0},
    {0x3ad6bc,0x1ff0b0},
    {0x3ad6d8,0},
};
}
// mod003::fn_3ad450 (mod003 3ad450): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3ad450,"mod003::fn_3ad450",0x27bdffa0u,kSites_3ad450)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3ad450:break;
    case 0x3ad564:goto L_3ad564;
    case 0x3ad574:goto L_3ad574;
    case 0x3ad5cc:goto L_3ad5cc;
    case 0x3ad5e0:goto L_3ad5e0;
    case 0x3ad5f4:goto L_3ad5f4;
    case 0x3ad610:goto L_3ad610;
    case 0x3ad624:goto L_3ad624;
    case 0x3ad634:goto L_3ad634;
    case 0x3ad68c:goto L_3ad68c;
    case 0x3ad6a0:goto L_3ad6a0;
    case 0x3ad6bc:goto L_3ad6bc;
    case 0x3ad6d8:goto L_3ad6d8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x60);
    v0 = 0x3f800000;
    sd(u32(sp) + 0x30, ra);
    at = a1 < 0xb ? 1 : 0;
    call.save128(u32(sp) + 0x20, 17);
    call.save128(u32(sp) + 0x10, 16);
    sw(u32(sp) + 8, fu[22]);
    sw(u32(sp) + 4, fu[21]);
    sw(u32(sp), fu[20]);
    a2 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a2) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    fu[0] = lwu(u32(a2));
    sw(u32(sp) + 0x50, fu[0]);
    a2 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a2) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    fu[0] = lwu(u32(a2));
    sw(u32(sp) + 0x54, fu[0]);
    a2 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a2) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    fu[0] = lwu(u32(a2));
    sw(u32(sp) + 0x58, fu[0]);
    sw(u32(sp) + 0x5c, u32(v0));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    sw(u32(sp) + 0x40, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    sw(u32(sp) + 0x44, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    sw(u32(sp) + 0x48, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    sw(u32(sp) + 0x4c, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[22] = lwu(u32(v1));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[21] = lwu(u32(v1));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[20] = lwu(u32(v1));
    s1 = -1;
    if(at == 0){
        v0 = lw(u32(a0) + 0x604);
        s1 = lw(u32(v0));
    }
    fu[0] = 0;
    bozo::fcompare(ctx, bozo::ps2f::lt(fu[22], fu[0]));
    a0 = 0x250;
    if(!(!bozo::fcond(ctx))){
        a1 = 0;
        if(call.guest(0x100ab0,0x3ad564))return;   // operator new
    L_3ad564:;
        s0 = v0;
        if(v0 != 0){
            a0 = s0;
            if(call.guest(0x2494c0,0x3ad574))return;
        L_3ad574:;
            v1 = 0x150000;
            v0 = 0x150000;
            v1 = 0x1522f0;
            v0 = 0x152780;
            sw(u32(s0), u32(v1));
            a1 = 0x40a00000;
            sb(u32(s0) + 0x210, 0);
            v1 = 0x160000;
            sw(u32(s0) + 0x214, 0);
            a0 = -1;
            sw(u32(s0), u32(v0));
            v1 = 0x163c40;
            sw(u32(s0) + 0x240, u32(a1));
            v0 = 0x4041;
            sw(u32(s0) + 0x244, u32(a0));
            sw(u32(s0), u32(v1));
            sh(u32(s0) + 0x6c, u32(v0));
        }
        t9 = lw(u32(s0));
        a0 = s0;
        t9 = lw(u32(t9) + 0x20);
        a1 = sx32(u32(sp) + 0x50);
        if(call.guest(u32(t9),0x3ad5cc))return;
    L_3ad5cc:;
        t9 = lw(u32(s0));
        a0 = s0;
        t9 = lw(u32(t9) + 0x34);
        a1 = sx32(u32(sp) + 0x40);
        if(call.guest(u32(t9),0x3ad5e0))return;
    L_3ad5e0:;
        sw(u32(s0) + 0x214, fu[20]);
        a0 = s0;
        a1 = 1;
        sw(u32(s0) + 0x244, u32(s1));
        if(call.guest(0x1ff0b0,0x3ad5f4))return;
    L_3ad5f4:;
        at = 0x360000;
        a1 = s0;
        a0 = lw(0x35dde8);   // the scene table
        t9 = lw(u32(a0) + 0x10);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3ad610))return;
    L_3ad610:;
    }else{
        a0 = 0x260;
        a1 = 0;
        if(call.guest(0x100ab0,0x3ad624))return;   // operator new
    L_3ad624:;
        s0 = v0;
        if(v0 != 0){
            a0 = s0;
            if(call.guest(0x2494c0,0x3ad634))return;
        L_3ad634:;
            v1 = 0x150000;
            v0 = 0x150000;
            v1 = 0x1522f0;
            v0 = 0x152660;
            sw(u32(s0), u32(v1));
            a1 = 0x40a00000;
            sb(u32(s0) + 0x210, 0);
            v1 = 0x160000;
            sw(u32(s0) + 0x214, 0);
            a0 = -1;
            sw(u32(s0), u32(v0));
            v1 = 0x163bb0;
            sw(u32(s0) + 0x250, u32(a1));
            v0 = 0x4042;
            sw(u32(s0) + 0x254, u32(a0));
            sw(u32(s0), u32(v1));
            sh(u32(s0) + 0x6c, u32(v0));
        }
        t9 = lw(u32(s0));
        a0 = s0;
        t9 = lw(u32(t9) + 0x20);
        a1 = sx32(u32(sp) + 0x50);
        if(call.guest(u32(t9),0x3ad68c))return;
    L_3ad68c:;
        t9 = lw(u32(s0));
        a0 = s0;
        t9 = lw(u32(t9) + 0x34);
        a1 = sx32(u32(sp) + 0x40);
        if(call.guest(u32(t9),0x3ad6a0))return;
    L_3ad6a0:;
        sw(u32(s0) + 0x214, fu[20]);
        a0 = s0;
        sw(u32(s0) + 0x240, fu[22]);
        a1 = 1;
        sw(u32(s0) + 0x244, fu[21]);
        sw(u32(s0) + 0x254, u32(s1));
        if(call.guest(0x1ff0b0,0x3ad6bc))return;
    L_3ad6bc:;
        at = 0x360000;
        a1 = s0;
        a0 = lw(0x35dde8);   // the scene table
        t9 = lw(u32(a0) + 0x10);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3ad6d8))return;
    }
L_3ad6d8:;
    ra = ld(u32(sp) + 0x30);
    call.load128(u32(sp) + 0x20, 17);
    fu[22] = lwu(u32(sp) + 8);
    call.load128(u32(sp) + 0x10, 16);
    fu[21] = lwu(u32(sp) + 4);
    fu[20] = lwu(u32(sp));
    v0 = 1;
    sp = sx32(u32(sp) + 0x60);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3ad700[]={
    {0x3ad804,0x100ab0},
    {0x3ad814,0x2494c0},
    {0x3ad8b0,0},
    {0x3ad8c4,0},
    {0x3ad8f0,0x1ff3b0},
    {0x3ad90c,0},
};
}
// mod003::fn_3ad700 (mod003 3ad700): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3ad700,"mod003::fn_3ad700",0x27bdff60u,kSites_3ad700)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3ad700:break;
    case 0x3ad804:goto L_3ad804;
    case 0x3ad814:goto L_3ad814;
    case 0x3ad8b0:goto L_3ad8b0;
    case 0x3ad8c4:goto L_3ad8c4;
    case 0x3ad8f0:goto L_3ad8f0;
    case 0x3ad90c:goto L_3ad90c;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0xa0);
    v0 = 0x3f800000;
    sd(u32(sp) + 0x40, ra);
    at = a1 < 0xb ? 1 : 0;
    call.save128(u32(sp) + 0x30, 18);
    call.save128(u32(sp) + 0x20, 17);
    call.save128(u32(sp) + 0x10, 16);
    sw(u32(sp) + 8, fu[22]);
    sw(u32(sp) + 4, fu[21]);
    sw(u32(sp), fu[20]);
    a2 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a2) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    fu[0] = lwu(u32(a2));
    sw(u32(sp) + 0x90, fu[0]);
    a2 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a2) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    fu[0] = lwu(u32(a2));
    sw(u32(sp) + 0x94, fu[0]);
    a2 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a2) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    fu[0] = lwu(u32(a2));
    sw(u32(sp) + 0x98, fu[0]);
    sw(u32(sp) + 0x9c, u32(v0));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    sw(u32(sp) + 0x80, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    sw(u32(sp) + 0x84, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    sw(u32(sp) + 0x88, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    sw(u32(sp) + 0x8c, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[22] = lwu(u32(v1));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[21] = lwu(u32(v1));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[20] = lwu(u32(v1));
    s2 = -1;
    if(at == 0){
        v0 = lw(u32(a0) + 0x604);
        s2 = lw(u32(v0));
    }
    a0 = 0x280;
    a1 = 0;
    if(call.guest(0x100ab0,0x3ad804))return;   // operator new
L_3ad804:;
    s1 = v0;
    if(v0 != 0){
        a0 = s1;
        if(call.guest(0x2494c0,0x3ad814))return;
    L_3ad814:;
        v0 = 0x150000;
        v1 = 0x150000;
        v0 = 0x152380;
        v1 = 0x1528b0;
        sw(u32(s1), u32(v0));
        a0 = -1;
        sb(u32(s1) + 0x210, 0);
        v0 = 0x40a00000;
        sw(u32(s1), u32(v1));
        sw(u32(s1) + 0x270, u32(v0));
        v1 = 0x160000;
        v1 = 0x163d70;
        sw(u32(s1) + 0x274, u32(a0));
        v0 = 0x4040;
        sw(u32(s1), u32(v1));
        sh(u32(s1) + 0x6c, u32(v0));
    }
    a2 = 0x3f800000;
    sw(u32(sp) + 0x70, 0);
    v0 = 1;
    sw(u32(sp) + 0x74, 0);
    a0 = s1;
    sw(u32(sp) + 0x78, 0);
    a1 = sx32(u32(sp) + 0x90);
    sw(u32(sp) + 0x7c, u32(a2));
    call.load128(u32(sp) + 0x70, 3);
    call.save128(u32(s1) + 0x230, 3);
    sw(u32(sp) + 0x60, 0);
    sw(u32(sp) + 0x64, u32(a2));
    sw(u32(sp) + 0x6c, u32(a2));
    sw(u32(sp) + 0x68, 0);
    call.load128(u32(sp) + 0x60, 3);
    call.save128(u32(s1) + 0x240, 3);
    sb(u32(s1) + 0x210, u32(v0));
    sw(u32(s1) + 0x274, u32(s2));
    t9 = lw(u32(s1));
    t9 = lw(u32(t9) + 0x20);
    s0 = sx32(u32(s1) + 0x240);
    if(call.guest(u32(t9),0x3ad8b0))return;
L_3ad8b0:;
    t9 = lw(u32(s1));
    a0 = s1;
    t9 = lw(u32(t9) + 0x34);
    a1 = sx32(u32(sp) + 0x80);
    if(call.guest(u32(t9),0x3ad8c4))return;
L_3ad8c4:;
    sw(u32(s1) + 0x214, fu[20]);
    a1 = 1;
    sw(u32(s1) + 0x220, fu[22]);
    a0 = s1;
    call.load128(u32(s1) + 0x240, 2);
    call.save128(u32(sp) + 0x50, 2);
    sw(u32(sp) + 0x54, fu[21]);
    call.load128(u32(sp) + 0x50, 2);
    call.save128(u32(s0), 2);
    sb(u32(s1) + 0x50, u32(a1));
    if(call.guest(0x1ff3b0,0x3ad8f0))return;
L_3ad8f0:;
    at = 0x360000;
    a1 = s1;
    a0 = lw(0x35dde8);   // the scene table
    t9 = lw(u32(a0) + 0x10);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3ad90c))return;
L_3ad90c:;
    ra = ld(u32(sp) + 0x40);
    fu[22] = lwu(u32(sp) + 8);
    call.load128(u32(sp) + 0x30, 18);
    fu[21] = lwu(u32(sp) + 4);
    call.load128(u32(sp) + 0x20, 17);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x10, 16);
    v0 = 1;
    sp = sx32(u32(sp) + 0xa0);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3ad940[]={
    {0x3ad960,0x3e8f10,true},
};
}
// mod003::fn_3ad940 (mod003 3ad940): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3ad940,"mod003::fn_3ad940",0x27bdfff0u,kSites_3ad940)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3ad940:break;
    case 0x3ad960:goto L_3ad960;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    at = 0x490000;
    sd(u32(sp), ra);
    v0 = lw(u32(a0) + 0x604);
    v1 = lw(0x48e048);   // the field manager
    a0 = lw(u32(v1) + 0x50);
    a1 = lw(u32(v0));
    if(call.direct(0x3e8f10,0x3ad960))return;
L_3ad960:;
    ra = ld(u32(sp));
    v0 = 1;
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3ad970[]={
    {0x3ad98c,0x2bff10},
    {0x3adacc,0x3e8c50,true},
    {0x3adaec,0},
};
}
// mod003::fn_3ad970 (mod003 3ad970): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3ad970,"mod003::fn_3ad970",0x27bdffb0u,kSites_3ad970)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3ad970:break;
    case 0x3ad98c:goto L_3ad98c;
    case 0x3adacc:goto L_3adacc;
    case 0x3adaec:goto L_3adaec;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x50);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    s1 = a0;
    call.save128(u32(sp), 16);
    a0 = 0x60;
    if(call.guest(0x2bff10,0x3ad98c))return;
L_3ad98c:;
    s0 = v0;
    if(v0 != 0){
        v1 = 0x160000;
        v0 = 0x160000;
        v1 = 0x15bee0;
        a0 = 0x160000;
        sw(u32(s0), u32(v1));
        v0 = 0x15bef0;
        sw(u32(s0), u32(v0));
        v1 = 0x160000;
        sw(u32(s0) + 4, 0);
        a0 = 0x15bf00;
        sw(u32(s0) + 8, 0);
        v1 = 0x15fc20;
        sw(u32(s0), u32(a0));
        v0 = -1;
        sb(u32(s0) + 0xe, 0);
        sb(u32(s0) + 0xf, 0);
        sw(u32(s0) + 0x10, 0);
        sw(u32(s0), u32(v1));
        sw(u32(s0) + 0x40, 0);
        sw(u32(s0) + 0x44, u32(v0));
    }
    if(s0 != 0){
        v1 = lw(u32(s1) + 0x604);
        a0 = s0;
        a2 = sx32(u32(sp) + 0x40);
        a3 = sx32(u32(sp) + 0x30);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s1) + 0x604, u32(v0));
        a1 = lw(u32(v1));
        v1 = lw(u32(s1) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s1) + 0x604, u32(v0));
        fu[0] = lwu(u32(v1));
        sw(u32(sp) + 0x40, fu[0]);
        v1 = lw(u32(s1) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s1) + 0x604, u32(v0));
        fu[0] = lwu(u32(v1));
        sw(u32(sp) + 0x44, fu[0]);
        v1 = lw(u32(s1) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s1) + 0x604, u32(v0));
        fu[0] = lwu(u32(v1));
        sw(u32(sp) + 0x48, fu[0]);
        v1 = lw(u32(s1) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s1) + 0x604, u32(v0));
        fu[0] = lwu(u32(v1));
        sw(u32(sp) + 0x30, fu[0]);
        v1 = lw(u32(s1) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s1) + 0x604, u32(v0));
        fu[0] = lwu(u32(v1));
        sw(u32(sp) + 0x34, fu[0]);
        v1 = lw(u32(s1) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s1) + 0x604, u32(v0));
        fu[0] = lwu(u32(v1));
        sw(u32(sp) + 0x38, fu[0]);
        v1 = lw(u32(s1) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s1) + 0x604, u32(v0));
        fu[0] = lwu(u32(v1));
        sw(u32(sp) + 0x3c, fu[0]);
        v1 = lw(u32(s1) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s1) + 0x604, u32(v0));
        fu[12] = lwu(u32(v1));
        v1 = lw(u32(s1) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s1) + 0x604, u32(v0));
        v0 = lw(u32(s1) + 0x604);
        fu[13] = lwu(u32(v1));
        v0 = lw(u32(v0));
        v0 = v0 & 1;
        t0 = 0 < v0 ? 1 : 0;
        if(call.direct(0x3e8c50,0x3adacc))return;
    L_3adacc:;
        at = 0x490000;
        a1 = s0;
        v0 = lw(0x48e048);   // the field manager
        a0 = lw(u32(v0) + 0x50);
        t9 = lw(u32(a0) + 0x10);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3adaec))return;
    L_3adaec:;
    }
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    v0 = 1;
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x50);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3adb10[]={
    {0x3adc48,0x2bff10},
    {0x3adc58,0x2494c0},
    {0x3adcc8,0x2bff10},
    {0x3adcd8,0x2494c0},
    {0x3add58,0x2bff10},
    {0x3add68,0x2494c0},
    {0x3adddc,0x3cc820,true},
    {0x3ade00,0},
    {0x3ade1c,0},
    {0x3ade30,0},
};
}
// mod003::fn_3adb10 (mod003 3adb10): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3adb10,"mod003::fn_3adb10",0x27bdffa0u,kSites_3adb10)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3adb10:break;
    case 0x3adc48:goto L_3adc48;
    case 0x3adc58:goto L_3adc58;
    case 0x3adcc8:goto L_3adcc8;
    case 0x3adcd8:goto L_3adcd8;
    case 0x3add58:goto L_3add58;
    case 0x3add68:goto L_3add68;
    case 0x3adddc:goto L_3adddc;
    case 0x3ade00:goto L_3ade00;
    case 0x3ade1c:goto L_3ade1c;
    case 0x3ade30:goto L_3ade30;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x60);
    a1 = 0x3f800000;
    sd(u32(sp) + 0x30, ra);
    v1 = 2;
    call.save128(u32(sp) + 0x20, 16);
    sw(u32(sp) + 0x14, fu[25]);
    sw(u32(sp) + 0x10, fu[24]);
    sw(u32(sp) + 0xc, fu[23]);
    sw(u32(sp) + 8, fu[22]);
    sw(u32(sp) + 4, fu[21]);
    sw(u32(sp), fu[20]);
    a2 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(a2) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(u32(a2));
    a3 = lw(u32(a0) + 0x604);
    a2 = sx32(u32(a3) + 4);
    sw(u32(a0) + 0x604, u32(a2));
    fu[23] = lwu(u32(a3));
    a3 = lw(u32(a0) + 0x604);
    a2 = sx32(u32(a3) + 4);
    sw(u32(a0) + 0x604, u32(a2));
    fu[22] = lwu(u32(a3));
    a3 = lw(u32(a0) + 0x604);
    a2 = sx32(u32(a3) + 4);
    sw(u32(a0) + 0x604, u32(a2));
    fu[21] = lwu(u32(a3));
    a3 = lw(u32(a0) + 0x604);
    a2 = sx32(u32(a3) + 4);
    sw(u32(a0) + 0x604, u32(a2));
    fu[20] = lwu(u32(a3));
    a3 = lw(u32(a0) + 0x604);
    a2 = sx32(u32(a3) + 4);
    sw(u32(a0) + 0x604, u32(a2));
    fu[0] = lwu(u32(a3));
    sw(u32(sp) + 0x50, fu[0]);
    a3 = lw(u32(a0) + 0x604);
    a2 = sx32(u32(a3) + 4);
    sw(u32(a0) + 0x604, u32(a2));
    fu[0] = lwu(u32(a3));
    sw(u32(sp) + 0x54, fu[0]);
    a3 = lw(u32(a0) + 0x604);
    a2 = sx32(u32(a3) + 4);
    sw(u32(a0) + 0x604, u32(a2));
    fu[0] = lwu(u32(a3));
    sw(u32(sp) + 0x58, fu[0]);
    sw(u32(sp) + 0x5c, u32(a1));
    a2 = lw(u32(a0) + 0x604);
    a1 = sx32(u32(a2) + 4);
    sw(u32(a0) + 0x604, u32(a1));
    fu[0] = lwu(u32(a2));
    sw(u32(sp) + 0x40, fu[0]);
    a2 = lw(u32(a0) + 0x604);
    a1 = sx32(u32(a2) + 4);
    sw(u32(a0) + 0x604, u32(a1));
    fu[0] = lwu(u32(a2));
    sw(u32(sp) + 0x44, fu[0]);
    a2 = lw(u32(a0) + 0x604);
    a1 = sx32(u32(a2) + 4);
    sw(u32(a0) + 0x604, u32(a1));
    fu[0] = lwu(u32(a2));
    sw(u32(sp) + 0x48, fu[0]);
    a2 = lw(u32(a0) + 0x604);
    a1 = sx32(u32(a2) + 4);
    sw(u32(a0) + 0x604, u32(a1));
    fu[0] = lwu(u32(a2));
    sw(u32(sp) + 0x4c, fu[0]);
    if(v0 != v1){
        v1 = 1;
        if(v0 != v1){
            if(v0 != 0){
                goto L_3addc8;
            }
            a0 = 0x260;
            if(call.guest(0x2bff10,0x3adc48))return;
        L_3adc48:;
            s0 = v0;
            if(v0 != 0){
                a0 = s0;
                if(call.guest(0x2494c0,0x3adc58))return;
            L_3adc58:;
                v0 = 0x160000;
                a1 = 0x150000;
                v0 = 0x15fb90;
                at = 0x360000;
                sw(u32(s0), u32(v0));
                a1 = 0x1525d0;
                a2 = lw(0x358e38);
                v0 = 0x160000;
                v1 = -2;
                a0 = 0;
                v0 = 0x15fb00;
                sw(u32(s0) + 0x210, u32(a2));
                sw(u32(s0), u32(a1));
                a1 = lbu(u32(s0) + 0x250);
                v1 = a1 & v1;
                v1 = v1 | a0;
                sb(u32(s0) + 0x250, u32(v1));
                sw(u32(s0), u32(v0));
            }
            sw(u32(s0) + 0x220, fu[23]);
            sw(u32(s0) + 0x224, fu[22]);
            sw(u32(s0) + 0x244, fu[21]);
            sw(u32(s0) + 0x248, fu[20]);
            goto L_3addc8;
        }
        v0 = lw(u32(a0) + 0x604);
        fu[24] = lwu(u32(v0));
        a0 = 0x260;
        if(call.guest(0x2bff10,0x3adcc8))return;
    L_3adcc8:;
        s0 = v0;
        if(v0 != 0){
            a0 = s0;
            if(call.guest(0x2494c0,0x3adcd8))return;
        L_3adcd8:;
            v0 = 0x160000;
            a1 = 0x150000;
            v0 = 0x15fb90;
            at = 0x360000;
            sw(u32(s0), u32(v0));
            a1 = 0x152420;
            a2 = lw(0x358e38);
            v0 = 0x160000;
            v1 = -2;
            a0 = 0;
            v0 = 0x15fa70;
            sw(u32(s0) + 0x210, u32(a2));
            sw(u32(s0), u32(a1));
            a1 = lbu(u32(s0) + 0x250);
            v1 = a1 & v1;
            v1 = v1 | a0;
            sb(u32(s0) + 0x250, u32(v1));
            sw(u32(s0), u32(v0));
        }
        sw(u32(s0) + 0x220, fu[23]);
        sw(u32(s0) + 0x224, fu[22]);
        sw(u32(s0) + 0x228, fu[24]);
        sw(u32(s0) + 0x244, fu[21]);
        sw(u32(s0) + 0x248, fu[20]);
    }else{
        v1 = lw(u32(a0) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(a0) + 0x604, u32(v0));
        v0 = lw(u32(a0) + 0x604);
        fu[25] = lwu(u32(v1));
        fu[24] = lwu(u32(v0));
        a0 = 0x2a0;
        if(call.guest(0x2bff10,0x3add58))return;
    L_3add58:;
        s0 = v0;
        if(v0 != 0){
            a0 = s0;
            if(call.guest(0x2494c0,0x3add68))return;
        L_3add68:;
            v0 = 0x160000;
            a1 = 0x150000;
            v0 = 0x15fb90;
            at = 0x360000;
            sw(u32(s0), u32(v0));
            a1 = 0x152540;
            a2 = lw(0x358e38);
            v0 = 0x160000;
            v1 = -2;
            a0 = 0;
            v0 = 0x15f9e0;
            sw(u32(s0) + 0x210, u32(a2));
            sw(u32(s0), u32(a1));
            a1 = lbu(u32(s0) + 0x290);
            v1 = a1 & v1;
            v1 = v1 | a0;
            sb(u32(s0) + 0x290, u32(v1));
            sw(u32(s0), u32(v0));
        }
        sw(u32(s0) + 0x270, fu[23]);
        sw(u32(s0) + 0x274, fu[22]);
        sw(u32(s0) + 0x278, fu[25]);
        sw(u32(s0) + 0x27c, fu[24]);
        sw(u32(s0) + 0x284, fu[21]);
        sw(u32(s0) + 0x288, fu[20]);
    }
L_3addc8:;
    at = 0x490000;
    v0 = lw(0x48e048);   // the field manager
    a0 = lw(u32(v0) + 0x4c);
    a1 = s0;
    if(call.direct(0x3cc820,0x3adddc))return;
L_3adddc:;
    if(v0 == 0){
        if(s0 == 0) goto L_3ade30;
        t9 = lw(u32(s0));
        a0 = s0;
        t9 = lw(u32(t9) + 8);
        a1 = 1;
        if(call.guest(u32(t9),0x3ade00))return;
    L_3ade00:;
    }else{
        t9 = lw(u32(s0));
        a0 = s0;
        t9 = lw(u32(t9) + 0x20);
        a1 = sx32(u32(sp) + 0x50);
        if(call.guest(u32(t9),0x3ade1c))return;
    L_3ade1c:;
        t9 = lw(u32(s0));
        a0 = s0;
        t9 = lw(u32(t9) + 0x34);
        a1 = sx32(u32(sp) + 0x40);
        if(call.guest(u32(t9),0x3ade30))return;
    }
L_3ade30:;
    ra = ld(u32(sp) + 0x30);
    call.load128(u32(sp) + 0x20, 16);
    fu[25] = lwu(u32(sp) + 0x14);
    fu[24] = lwu(u32(sp) + 0x10);
    v0 = 1;
    fu[23] = lwu(u32(sp) + 0xc);
    fu[22] = lwu(u32(sp) + 8);
    fu[21] = lwu(u32(sp) + 4);
    fu[20] = lwu(u32(sp));
    sp = sx32(u32(sp) + 0x60);
    return;
}

// mod003::fn_3adec0 (mod003 3adec0): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3adec0,"mod003::fn_3adec0",leaf,v0,0x8c830604u)
{
    VP2S_LIFTED_NAMES;
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    a2 = lw(u32(a0) + 0x604);
    t0 = lw(u32(v1));
    a1 = lw(u32(a2));
    v1 = sx32(u32(a2) + 4);
    v0 = t0 & 1;
    sw(u32(a0) + 0x604, u32(v1));
    a3 = a1 << 40;
    v1 = lw(u32(a2));
    a3 = a3 >> 40;
    a1 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(v1) >> 24);
    a2 = v1 << 56;
    v1 = sx32(u32(a1) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    v1 = lw(u32(a0) + 0x604);
    fu[1] = lwu(u32(a1));
    fu[0] = lwu(u32(v1));
    { const bool c = v0 == 0; a2 = static_cast<uint64_t>(s64(a2) >> 56); if (c) { call.runOn(0x3adf68); return; } }
    at = 0x360000;
    a0 = t0 & 2;
    v0 = lw(0x35ddf8);   // the scene
    { const bool c = a0 == 0; a1 = lw(u32(v0) + 0x443c); if (c) { call.runOn(0x3adf58); return; } }
    v1 = t0 & 4;
    v0 = t0 & 8;
    v1 = 0 < v1 ? 1 : 0;
    v0 = 0 < v0 ? 1 : 0;
    sb(u32(a1) + 0xae, u32(v1));
    sb(u32(a1) + 0xad, u32(v0));
    sb(u32(a1) + 0xac, u32(a2));
    sw(u32(a1) + 0xa8, u32(a3));
    sw(u32(a1) + 0xa0, fu[1]);
    sw(u32(a1) + 0xa4, fu[0]);
    call.runOn(0x3adf58);
}

namespace {
constexpr vp2s::decomp::Site kSites_3adfc0[]={
    {0x3ae004,0},
    {0x3ae064,0x3e6310,true},
    {0x3ae078,0x390fd0,true},
};
}
// mod003::fn_3adfc0 (mod003 3adfc0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3adfc0,"mod003::fn_3adfc0",0x27bdffb0u,kSites_3adfc0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3adfc0:break;
    case 0x3ae004:goto L_3ae004;
    case 0x3ae064:goto L_3ae064;
    case 0x3ae078:goto L_3ae078;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x50);
    at = 0x490000;
    sd(u32(sp) + 0x40, ra);
    call.save128(u32(sp) + 0x30, 18);
    call.save128(u32(sp) + 0x20, 17);
    s2 = a0;
    call.save128(u32(sp) + 0x10, 16);
    sw(u32(sp), fu[20]);
    v0 = lw(0x48e048);   // the field manager
    v0 = lw(u32(v0) + 8);
    a0 = lw(u32(v0) + 0xc4);
    s1 = a1;
    if(a0 != 0){
        t9 = lw(u32(a0));
        t9 = lw(u32(t9) + 0x2c);
        if(call.guest(u32(t9),0x3ae004))return;
    L_3ae004:;
        if(v0 != 0) goto L_3ae020;
    }
    v0 = 0x3f800000;
    sw(u32(s2) + 0x14, u32(v0));
    v0 = 0;
    goto L_3ae080;
L_3ae020:;
    a1 = lw(u32(s2) + 0x604);
    at = s1 < 6 ? 1 : 0;
    v0 = sx32(u32(a1) + 0x10);
    sw(u32(s2) + 0x604, u32(v0));
    v1 = lw(u32(s2) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s2) + 0x604, u32(v0));
    fu[20] = lwu(u32(v1));
    s0 = 0;
    if(at == 0){
        v0 = lw(u32(s2) + 0x604);
        s0 = lw(u32(v0));
    }
    at = 0x490000;
    v0 = lw(0x48e048);   // the field manager
    v0 = lw(u32(v0) + 8);
    a0 = lw(u32(v0) + 0xc4);
    if(call.direct(0x3e6310,0x3ae064))return;
L_3ae064:;
    a0 = v0;
    if(v0 != 0){
        a1 = s0;
        fu[12] = fu[20];
        if(call.direct(0x390fd0,0x3ae078))return;
    }
L_3ae078:;
    v0 = 1;
L_3ae080:;
    ra = ld(u32(sp) + 0x40);
    call.load128(u32(sp) + 0x30, 18);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x20, 17);
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0x50);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3ae0a0[]={
    {0x3ae0e8,0},
    {0x3ae138,0x3e6310,true},
    {0x3ae14c,0x391090,true},
};
}
// mod003::fn_3ae0a0 (mod003 3ae0a0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3ae0a0,"mod003::fn_3ae0a0",0x27bdffa0u,kSites_3ae0a0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3ae0a0:break;
    case 0x3ae0e8:goto L_3ae0e8;
    case 0x3ae138:goto L_3ae138;
    case 0x3ae14c:goto L_3ae14c;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x60);
    at = 0x490000;
    sd(u32(sp) + 0x50, ra);
    call.save128(u32(sp) + 0x40, 19);
    call.save128(u32(sp) + 0x30, 18);
    call.save128(u32(sp) + 0x20, 17);
    call.save128(u32(sp) + 0x10, 16);
    s1 = a0;
    sw(u32(sp), fu[20]);
    v0 = lw(0x48e048);   // the field manager
    v0 = lw(u32(v0) + 8);
    s2 = lw(u32(v0) + 0xc4);
    s0 = a1;
    if(s2 != 0){
        t9 = lw(u32(s2));
        t9 = lw(u32(t9) + 0x2c);
        a0 = s2;
        if(call.guest(u32(t9),0x3ae0e8))return;
    L_3ae0e8:;
        if(v0 != 0) goto L_3ae100;
    }
    v0 = 0x3f800000;
    sw(u32(s1) + 0x14, u32(v0));
    v0 = 0;
    goto L_3ae158;
L_3ae100:;
    a1 = lw(u32(s1) + 0x604);
    at = s0 < 6 ? 1 : 0;
    v0 = sx32(u32(a1) + 0x10);
    sw(u32(s1) + 0x604, u32(v0));
    v1 = lw(u32(s1) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s1) + 0x604, u32(v0));
    fu[20] = lwu(u32(v1));
    s3 = 0;
    if(at == 0){
        v0 = lw(u32(s1) + 0x604);
        s3 = lw(u32(v0));
    }
    a0 = s2;
    if(call.direct(0x3e6310,0x3ae138))return;
L_3ae138:;
    a0 = v0;
    if(v0 != 0){
        a1 = s3;
        fu[12] = fu[20];
        if(call.direct(0x391090,0x3ae14c))return;
    L_3ae14c:;
    }
    v0 = 1;
L_3ae158:;
    ra = ld(u32(sp) + 0x50);
    call.load128(u32(sp) + 0x40, 19);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x30, 18);
    call.load128(u32(sp) + 0x20, 17);
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0x60);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3ae410[]={
    {0x3ae454,0x100ab0},
    {0x3ae4c4,0},
};
}
// mod003::fn_3ae410 (mod003 3ae410): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3ae410,"mod003::fn_3ae410",0x27bdffd0u,kSites_3ae410)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3ae410:break;
    case 0x3ae454:goto L_3ae454;
    case 0x3ae4c4:goto L_3ae4c4;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    v0 = 0x447a0000;
    sd(u32(sp) + 0x20, ra);
    at = a1 < 2 ? 1 : 0;
    call.save128(u32(sp) + 0x10, 16);
    sw(u32(sp), fu[20]);
    v1 = lw(u32(a0) + 0x604);
    fu[20] = u32(v0);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    s0 = lw(u32(v1));
    if(at == 0){
        v0 = lw(u32(a0) + 0x604);
        fu[20] = lwu(u32(v0));
    }
    a0 = 0x1c;
    a1 = 0;
    if(call.guest(0x100ab0,0x3ae454))return;   // operator new
L_3ae454:;
    a0 = 0x160000;
    if(v0 != 0){
        v1 = 0x160000;
        a0 = 0x15bee0;
        v1 = 0x15bef0;
        sw(u32(v0), u32(a0));
        sw(u32(v0), u32(v1));
        a0 = 0x160000;
        sw(u32(v0) + 4, 0);
        v1 = 0x160000;
        a0 = 0x15bf00;
        sw(u32(v0) + 8, 0);
        sw(u32(v0), u32(a0));
        v1 = 0x15f9c0;
        sb(u32(v0) + 0xe, 0);
        sb(u32(v0) + 0xf, 0);
        sw(u32(v0) + 0x10, 0);
        sw(u32(v0), u32(v1));
    }
    sw(u32(v0) + 0x14, u32(s0));
    sw(u32(v0) + 0x18, fu[20]);
    at = 0x360000;
    a0 = lw(0x35dde8);   // the scene table
    a1 = v0;
    t9 = lw(u32(a0) + 0x10);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3ae4c4))return;
L_3ae4c4:;
    ra = ld(u32(sp) + 0x20);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x10, 16);
    v0 = 1;
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3ae4e0[]={
    {0x3ae530,0x3e83f0,true},
    {0x3ae54c,0x265f00},
    {0x3ae564,0x3e5fe0,true},
    {0x3ae5a0,0x116530},
    {0x3ae5f8,0x10e030},
    {0x3ae640,0x10e030},
    {0x3ae668,0x10e030},
};
}
// mod003::fn_3ae4e0 (mod003 3ae4e0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3ae4e0,"mod003::fn_3ae4e0",0x27bdffc0u,kSites_3ae4e0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3ae4e0:break;
    case 0x3ae530:goto L_3ae530;
    case 0x3ae54c:goto L_3ae54c;
    case 0x3ae564:goto L_3ae564;
    case 0x3ae5a0:goto L_3ae5a0;
    case 0x3ae5f8:goto L_3ae5f8;
    case 0x3ae640:goto L_3ae640;
    case 0x3ae668:goto L_3ae668;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x40);
    at = 0x490000;
    sd(u32(sp) + 0x30, ra);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    v0 = lw(0x48e048);   // the field manager
    v0 = lw(u32(v0) + 8);
    s0 = lw(u32(v0) + 0xc4);
    v1 = 0x3f800000;
    if(s0 == 0){
        v0 = 0;
        sw(u32(a0) + 0x14, u32(v1));
    }else{
        v0 = lw(u32(a0) + 0x604);
        s2 = lw(u32(s0) + 0x2f4);
        s1 = lw(u32(v0));
        a0 = s0;
        a1 = s1 | s2;
        if(call.direct(0x3e83f0,0x3ae530))return;
    L_3ae530:;
        v0 = s2 & 8;
        {const bool c=v0 != 0; v0 = s1 & 8; if(c){goto L_3ae550;}}
        if(v0 != 0){
            a0 = lw(u32(s0) + 0x104);
            if(call.guest(0x265f00,0x3ae54c))return;
        L_3ae54c:;
        }
    L_3ae550:;
        v0 = s1 & 0x100;
        a0 = s0;
        if(v0 != 0){
            if(call.direct(0x3e5fe0,0x3ae564))return;
        L_3ae564:;
        }
        v0 = s1 & 0x800;
        if(v0 != 0){
            v0 = lw(u32(s0) + 0x104);
            at = 0x360000;
            a0 = lw(0x35de60);
            t0 = 0x7f;
            v1 = lw(u32(v0) + 0x98);
            v0 = sx32(u32(v1) >> 8);
            a1 = v1 & 0xff;
            a2 = v0 & 0xff;
            v0 = sx32(u32(v1) >> 16);
            a3 = v0 & 0xff;
            if(call.guest(0x116530,0x3ae5a0))return;
        L_3ae5a0:;
            at = 0x490000;
            v0 = -17;
            a0 = lw(0x48e048);   // the field manager
            v1 = 0x10;
            a1 = lw(u32(a0) + 8);
            a0 = lbu(u32(a1) + 0xd5);
            v0 = a0 & v0;
            v0 = v0 | v1;
            sb(u32(a1) + 0xd5, u32(v0));
        }
        v0 = 0x1000000;
        v0 = s1 & v0;
        at = 0x490000;
        if(v0 != 0){
            v0 = lw(0x48e048);   // the field manager
            fu[12] = 0;
            v0 = lw(u32(v0) + 0x14);
            at = 0x360000;
            a0 = lw(0x35ddb0);   // the sound player
            a1 = lw(u32(v0) + 0x320);
            fu[13] = fu[12];
            if(call.guest(0x10e030,0x3ae5f8))return;
        }
    L_3ae5f8:;
        v0 = 0x2000000;
        v0 = s1 & v0;
        at = 0x490000;
        if(v0 != 0){
            v0 = lw(0x48e048);   // the field manager
            v1 = lw(u32(v0) + 0x14);
            v0 = lbu(u32(v0) + 0xdf);
            v0 = v0 << 56;
            v0 = v0 >> 63;
            v1 = sx32(u32(v1) + 0x30);
            if(v0 != 0){
                at = 0x360000;
                v0 = 0x43480000;
                fu[12] = 0;
                a0 = lw(0x35ddb0);   // the sound player
                fu[13] = u32(v0);
                a1 = lw(u32(v1));
                if(call.guest(0x10e030,0x3ae640))return;
            L_3ae640:;
                goto L_3ae668;
            }
            a1 = lw(u32(v1));
            at = 0x360000;
            v0 = 0x43fa0000;
            fu[13] = u32(v0);
            v1 = 0x43960000;
            fu[12] = u32(v1);
            a0 = lw(0x35ddb0);   // the sound player
            if(call.guest(0x10e030,0x3ae668))return;
        }
    L_3ae668:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x30);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x40);
    return;
}

// mod003::fn_3ae690 (mod003 3ae690): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3ae690,"mod003::fn_3ae690",leaf,v0,0x8c830604u)
{
    VP2S_LIFTED_NAMES;
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v1 = lw(u32(v1));
    { const bool c = s64(v1) < 0; at = 0x490000ull; if (c) { call.runOn(0x3ae6b8); return; } }
    v0 = lw(u32(at) - 0x1fb8);
    v0 = lw(u32(v0) + 8);
    sw(u32(v0) + 0xc0, u32(v1));
    call.runOn(0x3ae6b8);
}

namespace {
constexpr vp2s::decomp::Site kSites_3ae6c0[]={
    {0x3ae76c,0x4215e0,true},
};
}
// mod003::fn_3ae6c0 (mod003 3ae6c0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3ae6c0,"mod003::fn_3ae6c0",0x27bdffe0u,kSites_3ae6c0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3ae6c0:break;
    case 0x3ae76c:goto L_3ae76c;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    at = 0x490000;
    sd(u32(sp), ra);
    v0 = lw(0x48e048);   // the field manager
    v1 = lw(u32(a0) + 0x604);
    a2 = lw(u32(v0) + 8);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(u32(v1));
    v1 = sx32(u32(v0) >> 1);
    if(s64(v0) >= 0){
        fu[0] = u32(v0);
        fu[12] = bozo::ps2f::fromInt(fu[0]);
    }else{
        v0 = v0 & 1;
        v1 = v1 | v0;
        fu[0] = u32(v1);
        fu[12] = bozo::ps2f::fromInt(fu[0]);
        fu[12] = bozo::fadd(ctx, fu[12], fu[12]);
    }
    at = a1 < 2 ? 1 : 0;
    if(at == 0){
        v1 = lw(u32(a0) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(a0) + 0x604, u32(v0));
        fu[0] = lwu(u32(v1));
        sw(u32(sp) + 0x10, fu[0]);
        v1 = lw(u32(a0) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(a0) + 0x604, u32(v0));
        fu[0] = lwu(u32(v1));
        sw(u32(sp) + 0x14, fu[0]);
        v0 = lw(u32(a0) + 0x604);
        fu[0] = lwu(u32(v0));
        sw(u32(sp) + 0x18, fu[0]);
    }else{
        call.load128(u32(a2) + 0x70, 2);
        call.save128(u32(sp) + 0x10, 2);
    }
    a0 = a2;
    a1 = sx32(u32(sp) + 0x10);
    if(call.direct(0x4215e0,0x3ae76c))return;
L_3ae76c:;
    ra = ld(u32(sp));
    v0 = 1;
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3ae780[]={
    {0x3ae7b8,0x3d4fe0,true},
    {0x3ae7e8,0x422040,true},
};
}
// mod003::fn_3ae780 (mod003 3ae780): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3ae780,"mod003::fn_3ae780",0x27bdffe0u,kSites_3ae780)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3ae780:break;
    case 0x3ae7b8:goto L_3ae7b8;
    case 0x3ae7e8:goto L_3ae7e8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    v0 = lbu(u32(a0) + 0x538);
    v0 = v0 & 1;
    s0 = a0;
    if(v0 == 0){
        v0 = 1;
    }else{
        a0 = 0x490000;
        a0 = 0x48e048;   // the field manager
        a1 = 0x10000;
        if(call.direct(0x3d4fe0,0x3ae7b8))return;
    L_3ae7b8:;
        if(v0 != 0){
            v0 = 1;
            goto L_3ae7f0;
        }
        at = 0x490000;
        v0 = lw(u32(s0) + 0x604);
        a2 = 0;
        v1 = lw(0x48e048);   // the field manager
        a1 = lw(u32(v0));
        a0 = lw(u32(v1) + 8);
        a3 = 0;
        if(call.direct(0x422040,0x3ae7e8))return;
    L_3ae7e8:;
        v0 = 1;
    }
L_3ae7f0:;
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3aecc0[]={
    {0x3aecdc,0x3ed810},
    {0x3aecf0,0x2bff10},
    {0x3aeda4,0},
    {0x3aede8,0x3aeb30,true},
};
}
// mod003::fn_3aecc0 (mod003 3aecc0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3aecc0,"mod003::fn_3aecc0",0x27bdffd0u,kSites_3aecc0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3aecc0:break;
    case 0x3aecdc:goto L_3aecdc;
    case 0x3aecf0:goto L_3aecf0;
    case 0x3aeda4:goto L_3aeda4;
    case 0x3aede8:goto L_3aede8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    a1 = 0x39;
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    s0 = a0;
    if(call.guest(0x3ed810,0x3aecdc))return;
L_3aecdc:;
    s1 = v0;
    a0 = 0x70;
    if(s1 == 0){
        if(call.guest(0x2bff10,0x3aecf0))return;
    L_3aecf0:;
        a0 = 0x160000;
        if(v0 != 0){
            v1 = 0x160000;
            a0 = 0x15bee0;
            a2 = 0x160000;
            sw(u32(v0), u32(a0));
            v1 = 0x15bef0;
            sw(u32(v0), u32(v1));
            a1 = 0x160000;
            sw(u32(v0) + 4, 0);
            a0 = 0x160000;
            a2 = 0x15bf00;
            sw(u32(v0) + 8, 0);
            sw(u32(v0), u32(a2));
            a1 = 0x15ef40;
            sb(u32(v0) + 0xe, 0);
            a0 = 0x15fc40;
            sb(u32(v0) + 0xf, 0);
            v1 = 0x39;
            sw(u32(v0) + 0x10, 0);
            at = 0x490000;
            sw(u32(v0), u32(a1));
            sw(u32(v0) + 0x18, 0);
            sw(u32(v0), u32(a0));
            sw(u32(v0) + 0x18, u32(v1));
            v1 = lw(0x48e048);   // the field manager
            v1 = lw(u32(v1) + 8);
            a0 = lw(u32(v1) + 0xc4);
            at = 0x360000;
            if(a0 != 0){
                v1 = lw(0x35de08);
                call.load128(u32(v1) + 0x310, 3);
                call.save128(u32(v0) + 0x20, 3);
                call.load128(u32(a0) + 0x140, 3);
                call.save128(u32(v0) + 0x30, 3);
            }
            sw(u32(v0) + 0x64, 0);
        }
        t9 = lw(u32(s0) + 0x54c);
        s1 = v0;
        a1 = v0;
        a0 = sx32(u32(s0) + 0x53c);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3aeda4))return;
    L_3aeda4:;
    }
    a1 = lw(u32(s0) + 0x604);
    v0 = lw(u32(a1) + 4);
    v1 = sx32(u32(v0) >> 1);
    if(s64(v0) >= 0){
        fu[0] = u32(v0);
        fu[12] = bozo::ps2f::fromInt(fu[0]);
    }else{
        v0 = v0 & 1;
        v1 = v1 | v0;
        fu[0] = u32(v1);
        fu[12] = bozo::ps2f::fromInt(fu[0]);
        fu[12] = bozo::fadd(ctx, fu[12], fu[12]);
    }
    a1 = lw(u32(a1));
    a0 = s1;
    if(call.direct(0x3aeb30,0x3aede8))return;
L_3aede8:;
    ra = ld(u32(sp) + 0x20);
    v0 = 1;
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3aee00[]={
    {0x3aee2c,0x3e60d0,true},
};
}
// mod003::fn_3aee00 (mod003 3aee00): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3aee00,"mod003::fn_3aee00",0x27bdffe0u,kSites_3aee00)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3aee00:break;
    case 0x3aee2c:goto L_3aee2c;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    at = 0x490000;
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    v1 = lw(0x48e048);   // the field manager
    s0 = a0;
    v0 = lw(u32(a0) + 0x604);
    v1 = lw(u32(v1) + 8);
    a0 = lw(u32(v1) + 0xc4);
    a1 = lw(u32(v0));
    if(call.direct(0x3e60d0,0x3aee2c))return;
L_3aee2c:;
    v1 = 0x3f800000;
    if(v0 != 0){
        v0 = 0;
        sw(u32(s0) + 0x14, u32(v1));
    }else{
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3aee60[]={
    {0x3aeed8,0x3e61b0,true},
};
}
// mod003::fn_3aee60 (mod003 3aee60): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3aee60,"mod003::fn_3aee60",0x27bdfff0u,kSites_3aee60)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3aee60:break;
    case 0x3aeed8:goto L_3aeed8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    v0 = 0xffffffffbf800000ull;
    sd(u32(sp), ra);
    fu[13] = u32(v0);
    v1 = lw(u32(a0) + 0x604);
    fu[12] = 0;
    at = a1 < 3 ? 1 : 0;
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    a3 = lw(u32(v1));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    a2 = lw(u32(v1));
    if(at == 0){
        v1 = lw(u32(a0) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(a0) + 0x604, u32(v0));
        fu[12] = lwu(u32(v1));
        v1 = lw(u32(a0) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(a0) + 0x604, u32(v0));
        fu[13] = lwu(u32(v1));
    }
    at = 0x490000;
    v0 = lw(0x48e048);   // the field manager
    v0 = lw(u32(v0) + 8);
    a0 = lw(u32(v0) + 0xc4);
    a1 = a3;
    if(call.direct(0x3e61b0,0x3aeed8))return;
L_3aeed8:;
    ra = ld(u32(sp));
    v0 = 1;
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3aeef0[]={
    {0x3aef2c,0x3d21f0,true},
};
}
// mod003::fn_3aeef0 (mod003 3aeef0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3aeef0,"mod003::fn_3aeef0",0x27bdfff0u,kSites_3aeef0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3aeef0:break;
    case 0x3aef2c:goto L_3aef2c;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    at = 0x490000;
    sd(u32(sp), ra);
    v0 = lw(0x48e048);   // the field manager
    v1 = lw(u32(a0) + 0x604);
    a1 = lw(u32(v0) + 8);
    a2 = lw(u32(a1) + 0xc4);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(u32(a0) + 0x604);
    a1 = lw(u32(v1));
    v0 = lw(u32(v0));
    a0 = a2;
    a2 = 0 < v0 ? 1 : 0;
    if(call.direct(0x3d21f0,0x3aef2c))return;
L_3aef2c:;
    ra = ld(u32(sp));
    v0 = 1;
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3aef40[]={
    {0x3aef64,0x3e69a0,true},
};
}
// mod003::fn_3aef40 (mod003 3aef40): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3aef40,"mod003::fn_3aef40",0x27bdfff0u,kSites_3aef40)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3aef40:break;
    case 0x3aef64:goto L_3aef64;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    at = 0x490000;
    sd(u32(sp), ra);
    v1 = lw(0x48e048);   // the field manager
    v0 = lw(u32(a0) + 0x604);
    v1 = lw(u32(v1) + 8);
    a0 = lw(u32(v1) + 0xc4);
    a1 = lhu(u32(v0));
    if(call.direct(0x3e69a0,0x3aef64))return;
L_3aef64:;
    ra = ld(u32(sp));
    v0 = 1;
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3aef80[]={
    {0x3aefc0,0},
    {0x3af014,0x41f0e0,true},
    {0x3af030,0x2bff10},
    {0x3af0c4,0x132e40},
    {0x3af36c,0x134d18},
    {0x3af37c,0x41efd0,true},
    {0x3af38c,0x420450,true},
};
}
// mod003::fn_3aef80 (mod003 3aef80): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3aef80,"mod003::fn_3aef80",0x27bdff40u,kSites_3aef80)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3aef80:break;
    case 0x3aefc0:goto L_3aefc0;
    case 0x3af014:goto L_3af014;
    case 0x3af030:goto L_3af030;
    case 0x3af0c4:goto L_3af0c4;
    case 0x3af36c:goto L_3af36c;
    case 0x3af37c:goto L_3af37c;
    case 0x3af38c:goto L_3af38c;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0xc0);
    at = 0x490000;
    sd(u32(sp) + 0x50, ra);
    call.save128(u32(sp) + 0x40, 20);
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    s3 = a0;
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    v0 = lw(0x48e048);   // the field manager
    v0 = lw(u32(v0) + 8);
    s0 = lw(u32(v0) + 0xc4);
    t9 = lw(u32(s0));
    t9 = lw(u32(t9) + 0x2c);
    a0 = s0;
    if(call.guest(u32(t9),0x3aefc0))return;
L_3aefc0:;
    if(v0 == 0){
        v1 = 0x3f800000;
        v0 = 0;
        sw(u32(s3) + 0x14, u32(v1));
    }else{
        s2 = lw(u32(s0) + 0x128);
        if(s2 == 0){
            v1 = 0x3f800000;
            v0 = 0;
            sw(u32(s3) + 0x14, u32(v1));
            goto L_3af390;
        }
        v1 = lw(u32(s3) + 0x604);
        a0 = s2;
        v0 = sx32(u32(v1) + 4);
        sw(u32(s3) + 0x604, u32(v0));
        s4 = lhu(u32(v1));
        a1 = s4;
        if(call.direct(0x41f0e0,0x3af014))return;
    L_3af014:;
        if(v0 != 0){
            v0 = 1;
            goto L_3af390;
        }
        a0 = 0xa0;
        if(call.guest(0x2bff10,0x3af030))return;
    L_3af030:;
        s1 = v0;
        if(v0 != 0){
            v0 = 0x160000;
            a3 = 0x160000;
            v0 = 0x15bee0;
            s0 = s1;
            sw(u32(s1), u32(v0));
            a3 = 0x164970;
            v0 = 0x160000;
            v1 = 3;
            v0 = 0x15bef0;
            a0 = sx32(u32(s0) + 0x40);
            sw(u32(s1), u32(v0));
            a1 = 0;
            v0 = 0x160000;
            sw(u32(s1) + 4, 0);
            v0 = 0x15bf00;
            sw(u32(s1) + 8, 0);
            sw(u32(s1), u32(v0));
            a2 = 0x14;
            sb(u32(s1) + 0xe, 0);
            v0 = -1;
            sb(u32(s1) + 0xf, 0);
            sw(u32(s1) + 0x10, 0);
            sw(u32(s1), u32(a3));
            sb(u32(s1) + 0x28, u32(v1));
            sb(u32(s1) + 0x2b, 0);
            sh(u32(s1) + 0x2c, 0);
            sh(u32(s1) + 0x2e, u32(v0));
            sw(u32(sp) + 0x60, 0);
            sw(u32(sp) + 0x64, 0);
            sw(u32(sp) + 0x68, 0);
            sw(u32(sp) + 0x6c, 0);
            call.load128(u32(sp) + 0x60, 2);
            call.save128(u32(s1) + 0x30, 2);
            call.save128(u32(sp) + 0x70, 2);
            if(call.guest(0x132e40,0x3af0c4))return;   // memset
        L_3af0c4:;
            sw(u32(s0) + 0x80, 0);
        }
        sh(u32(s1) + 0x6e, u32(s4));
        t6 = lw(u32(s3) + 0x604);
        a0 = 0;
        a3 = 0;
        v1 = sx32(u32(s1) + 0x60);
        t5 = lbu(u32(s1) + 0x6c);
        t4 = -16;
        t2 = -33;
        t3 = 0x20;
        t0 = -65;
        t1 = 0x40;
        a2 = -17;
        a1 = 0x60;
        t6 = lw(u32(t6));
        a0 = 0x3f800000;
        s0 = sx32(u32(s1) + 0x20);
        s4 = sx32(u32(s1) + 0x40);
        t4 = t5 & t4;
        t5 = t6 & 0xf;
        t4 = t4 | t5;
        sb(u32(s1) + 0x6c, u32(t4));
        t4 = lbu(u32(s1) + 0x6c);
        t2 = t4 & t2;
        t2 = t2 | t3;
        sb(u32(s1) + 0x6c, u32(t2));
        t2 = lbu(u32(s1) + 0x6c);
        t0 = t2 & t0;
        t0 = t0 | t1;
        sb(u32(s1) + 0x6c, u32(t0));
        t0 = lbu(u32(s1) + 0x6c);
        a2 = t0 & a2;
        a2 = a2 | a3;
        sb(u32(s1) + 0x6c, u32(a2));
        sh(u32(s1) + 0x2e, 0);
        a2 = lw(u32(s3) + 0x604);
        a2 = lw(u32(a2));
        a2 = sx32(u32(a2) >> 8);
        sb(u32(s1) + 0x2b, u32(a2));
        a2 = lw(u32(s3) + 0x604);
        a2 = lw(u32(a2));
        a2 = sx32(u32(a2) >> 16);
        a2 = a2 & 0xff;
        a2 = a2 ^ 0x24;
        sb(u32(s1) + 0x28, u32(a2));
        a2 = lw(u32(s3) + 0x604);
        a2 = lw(u32(a2));
        a2 = sx32(u32(a2) >> 16);
        a2 = a2 & 0xff;
        a2 = a2 ^ 0x24;
        sb(u32(s1) + 0x29, u32(a2));
        sb(u32(s1) + 0x2a, u32(a1));
        a1 = lw(u32(s3) + 0x604);
        a1 = sx32(u32(a1) + 4);
        sw(u32(s3) + 0x604, u32(a1));
        a2 = lw(u32(s3) + 0x604);
        a1 = sx32(u32(a2) + 4);
        sw(u32(s3) + 0x604, u32(a1));
        fu[0] = lwu(u32(a2));
        sw(u32(s1) + 0x40, fu[0]);
        a2 = lw(u32(s3) + 0x604);
        a1 = sx32(u32(a2) + 4);
        sw(u32(s3) + 0x604, u32(a1));
        fu[0] = lwu(u32(a2));
        fu[0] = bozo::ps2f::fromInt(fu[0]);
        sw(u32(sp) + 0xb0, fu[0]);
        a2 = lw(u32(s3) + 0x604);
        a1 = sx32(u32(a2) + 4);
        sw(u32(s3) + 0x604, u32(a1));
        fu[0] = lwu(u32(a2));
        fu[0] = bozo::ps2f::fromInt(fu[0]);
        sw(u32(sp) + 0xb4, fu[0]);
        a2 = lw(u32(s3) + 0x604);
        a1 = sx32(u32(a2) + 4);
        sw(u32(s3) + 0x604, u32(a1));
        fu[0] = lwu(u32(a2));
        fu[0] = bozo::ps2f::fromInt(fu[0]);
        sw(u32(sp) + 0xbc, u32(a0));
        sw(u32(sp) + 0xb8, fu[0]);
        a1 = lw(u32(s3) + 0x604);
        a0 = sx32(u32(a1) + 4);
        sw(u32(s3) + 0x604, u32(a0));
        a0 = lw(u32(a1));
        v0 = sx32(u32(v1) + 0xc);
        if(s64(a0) >= 0){
            fu[0] = u32(a0);
            fu[0] = bozo::ps2f::fromInt(fu[0]);
        }else{
            a1 = sx32(u32(a0) >> 1);
            a0 = a0 & 1;
            a1 = a1 | a0;
            fu[0] = u32(a1);
            fu[0] = bozo::ps2f::fromInt(fu[0]);
            fu[0] = bozo::fadd(ctx, fu[0], fu[0]);
        }
        sw(u32(sp) + 0xa0, fu[0]);
        a1 = lw(u32(s3) + 0x604);
        a0 = sx32(u32(a1) + 4);
        sw(u32(s3) + 0x604, u32(a0));
        a0 = lw(u32(a1));
        a1 = sx32(u32(a0) >> 1);
        if(s64(a0) >= 0){
            fu[0] = u32(a0);
            fu[0] = bozo::ps2f::fromInt(fu[0]);
            goto L_3af284;
            a1 = sx32(u32(a0) >> 1);
        }
        a0 = a0 & 1;
        a1 = a1 | a0;
        fu[0] = u32(a1);
        fu[0] = bozo::ps2f::fromInt(fu[0]);
        fu[0] = bozo::fadd(ctx, fu[0], fu[0]);
    L_3af284:;
        sw(u32(sp) + 0xa4, fu[0]);
        a1 = lw(u32(s3) + 0x604);
        a0 = sx32(u32(a1) + 4);
        sw(u32(s3) + 0x604, u32(a0));
        a0 = lw(u32(a1));
        a1 = sx32(u32(a0) >> 1);
        if(s64(a0) >= 0){
            fu[0] = u32(a0);
            fu[0] = bozo::ps2f::fromInt(fu[0]);
            goto L_3af2c8;
            a1 = sx32(u32(a0) >> 1);
        }
        a0 = a0 & 1;
        a1 = a1 | a0;
        fu[0] = u32(a1);
        fu[0] = bozo::ps2f::fromInt(fu[0]);
        fu[0] = bozo::fadd(ctx, fu[0], fu[0]);
    L_3af2c8:;
        sw(u32(sp) + 0xa8, fu[0]);
        a0 = 1;
        v0 = lbu(u32(v0));
        v0 = v0 & 0xf;
        if(v0 != a0){
            if(v0 != 0){
                goto L_3af330;
            }
            a0 = sx32(u32(sp) + 0xa0);
            v0 = sx32(u32(sp) + 0x90);
            if (!call.native(0x3af2f8)) { call.loadQuad(u32(a0), &ctx->vu0_vf[24]); }
            if (!call.native(0x3af2fc)) { bozo::vu0::mul(ctx, ctx->vu0_vf[24], ctx->vu0_vf[24], ctx->vu0_vf[24], 14); }
            if (!call.native(0x3af300)) { bozo::vu0::add(ctx, ctx->vu0_vf[25], ctx->vu0_vf[0], bozo::vu0::bc(ctx->vu0_vf[0], 3), 14); }
            if (!call.native(0x3af304)) { bozo::vu0::add(ctx, ctx->vu0_acc, ctx->vu0_vf[24], bozo::vu0::bc(ctx->vu0_vf[24], 1), 8); }
            if (!call.native(0x3af308)) { bozo::vu0::madd(ctx, ctx->vu0_vf[24], ctx->vu0_acc, ctx->vu0_vf[25], bozo::vu0::bc(ctx->vu0_vf[24], 2), 8); }
            if (!call.native(0x3af30c)) { ctx->vu0_q_bits = bozo::vu0::sqrt(ctx, ctx->vu0_vf[24].u[0]); }
            if (!call.native(0x3af310)) { /* vwaitq: Q is ready at once */ }
            if (!call.native(0x3af314)) { bozo::vu0::add(ctx, ctx->vu0_vf[24], ctx->vu0_vf[0], bozo::vu0::broadcast(ctx->vu0_q_bits), 8); }
            if (!call.native(0x3af318)) { call.storeQuad(u32(v0), &ctx->vu0_vf[24]); }
            fu[0] = lwu(u32(sp) + 0x90);
            sw(u32(sp) + 0xbc, fu[0]);
        }else{
            fu[0] = lwu(u32(sp) + 0xa0);
            sw(u32(sp) + 0xbc, fu[0]);
        }
    L_3af330:;
        call.load128(u32(sp) + 0xb0, 2);
        a0 = sx32(u32(s4) + 4);
        call.save128(u32(v1) + 0x10, 2);
        fu[0] = lwu(u32(sp) + 0xa0);
        sw(u32(v1), fu[0]);
        fu[0] = lwu(u32(sp) + 0xa4);
        sw(u32(v1) + 4, fu[0]);
        fu[0] = lwu(u32(sp) + 0xa8);
        sw(u32(v1) + 8, fu[0]);
        call.load128(u32(sp) + 0xb0, 2);
        call.save128(u32(s0) + 0x10, 2);
        call.save128(u32(sp) + 0x80, 2);
        a1 = lw(u32(s3) + 0x604);
        a2 = 0x10;
        if(call.guest(0x134d18,0x3af36c))return;
    L_3af36c:;
        sb(u32(s4) + 0x14, 0);
        a1 = lw(u32(s3) + 0x604);
        a0 = s1;
        if(call.direct(0x41efd0,0x3af37c))return;
    L_3af37c:;
        a0 = s2;
        a1 = s1;
        sw(u32(s0), 0);
        if(call.direct(0x420450,0x3af38c))return;
    L_3af38c:;
        v0 = 1;
    }
L_3af390:;
    ra = ld(u32(sp) + 0x50);
    call.load128(u32(sp) + 0x40, 20);
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0xc0);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3af560[]={
    {0x3af574,0x3ed810},
    {0x3af588,0x2bedb0},
    {0x3af598,0},
};
}
// mod003::fn_3af560 (mod003 3af560): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3af560,"mod003::fn_3af560",0x27bdffe0u,kSites_3af560)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3af560:break;
    case 0x3af574:goto L_3af574;
    case 0x3af588:goto L_3af588;
    case 0x3af598:goto L_3af598;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    a1 = 5;
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    if(call.guest(0x3ed810,0x3af574))return;
L_3af574:;
    s0 = v0;
    a0 = s0;
    if(s0 != 0){
        if(call.guest(0x2bedb0,0x3af588))return;
    L_3af588:;
        t9 = lw(u32(s0));
        t9 = lw(u32(t9) + 0x10);
        a0 = s0;
        if(call.guest(u32(t9),0x3af598))return;
    }
L_3af598:;
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    v0 = 1;
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3af5b0[]={
    {0x3af6a0,0x3edb80},
};
}
// mod003::fn_3af5b0 (mod003 3af5b0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3af5b0,"mod003::fn_3af5b0",0x27bdfff0u,kSites_3af5b0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3af5b0:break;
    case 0x3af6a0:goto L_3af6a0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    v0 = 0x3f800000;
    sd(u32(sp), ra);
    fu[15] = u32(v0);
    v1 = lw(u32(a0) + 0x604);
    fu[14] = 0;
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(u32(v1));
    v1 = sx32(u32(v0) >> 1);
    if(s64(v0) >= 0){
        fu[0] = u32(v0);
        fu[12] = bozo::ps2f::fromInt(fu[0]);
    }else{
        v0 = v0 & 1;
        v1 = v1 | v0;
        fu[0] = u32(v1);
        fu[12] = bozo::ps2f::fromInt(fu[0]);
        fu[12] = bozo::fadd(ctx, fu[12], fu[12]);
    }
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(u32(v1));
    v1 = sx32(u32(v0) >> 1);
    if(s64(v0) >= 0){
        fu[0] = u32(v0);
        fu[13] = bozo::ps2f::fromInt(fu[0]);
    }else{
        v0 = v0 & 1;
        v1 = v1 | v0;
        fu[0] = u32(v1);
        fu[13] = bozo::ps2f::fromInt(fu[0]);
        fu[13] = bozo::fadd(ctx, fu[13], fu[13]);
    }
    at = a1 < 3 ? 1 : 0;
    if(at == 0){
        v1 = lw(u32(a0) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(a0) + 0x604, u32(v0));
        v0 = lw(u32(v1));
        v1 = sx32(u32(v0) >> 1);
        if(s64(v0) >= 0){
            fu[0] = u32(v0);
            fu[14] = bozo::ps2f::fromInt(fu[0]);
        }else{
            v0 = v0 & 1;
            v1 = v1 | v0;
            fu[0] = u32(v1);
            fu[14] = bozo::ps2f::fromInt(fu[0]);
            fu[14] = bozo::fadd(ctx, fu[14], fu[14]);
        }
        at = a1 < 4 ? 1 : 0;
        if(at != 0) goto L_3af698;
        v0 = lw(u32(a0) + 0x604);
        fu[15] = lwu(u32(v0));
    }
L_3af698:;
    if(call.guest(0x3edb80,0x3af6a0))return;
L_3af6a0:;
    ra = ld(u32(sp));
    v0 = 1;
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3b1fc0[]={
    {0x3b2024,0},
    {0x3b2034,0x100ab0},
    {0x3b2044,0x466c80,true},
    {0x3b20a0,0x2f1980},
    {0x3b20dc,0x2f1980},
    {0x3b2100,0x4667d0,true},
    {0x3b211c,0x2f1b30},
};
}
// mod003::fn_3b1fc0 (mod003 3b1fc0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3b1fc0,"mod003::fn_3b1fc0",0x27bdffb0u,kSites_3b1fc0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3b1fc0:break;
    case 0x3b2024:goto L_3b2024;
    case 0x3b2034:goto L_3b2034;
    case 0x3b2044:goto L_3b2044;
    case 0x3b20a0:goto L_3b20a0;
    case 0x3b20dc:goto L_3b20dc;
    case 0x3b2100:goto L_3b2100;
    case 0x3b211c:goto L_3b211c;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x50);
    sd(u32(sp) + 0x40, ra);
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    s0 = lw(u32(v1));
    v0 = lw(u32(a0) + 0x60c);
    v1 = lw(u32(a0) + 0x604);
    s2 = lw(u32(v1));
    s3 = a0;
    if(v0 == 0){
        v0 = 1;
    }else{
        a0 = lw(u32(s3) + 0x620);
        if(a0 != 0){
            t9 = lw(u32(a0) + 0x10);
            t9 = lw(u32(t9) + 0xbc);
            if(call.guest(u32(t9),0x3b2024))return;
        L_3b2024:;
            sw(u32(s3) + 0x620, 0);
        }
        a0 = 0x2b0;
        a1 = 0;
        if(call.guest(0x100ab0,0x3b2034))return;   // operator new
    L_3b2034:;
        a0 = v0;
        if(v0 != 0){
            if(call.direct(0x466c80,0x3b2044))return;
        L_3b2044:;
        }
        sw(u32(s3) + 0x620, u32(v0));
        at = 0x490000;
        v1 = s0 & 1;
        v0 = lw(0x48e048);   // the field manager
        s1 = lw(u32(v0) + 0x28);
        v0 = lw(u32(s1) + 0x60c);
        s0 = 0 < v1 ? 1 : 0;
        if(s64(v0) <= 0){
            v1 = lw(u32(s1) + 0x600);
            if(v1 == 0) goto L_3b20e0;
            if(s64(v0) > 0) goto L_3b20e0;
            v0 = lw(u32(v1) + 4);
            at = 0x360000;
            if(v0 != 0){
                a1 = sx32(u32(v1) + u32(v0));
                a0 = lw(0x35e170);   // the display record
                a2 = 1;
                a3 = 11;
                t0 = 12;
                if(call.guest(0x2f1980,0x3b20a0))return;
            L_3b20a0:;
                sw(u32(s1) + 0x60c, u32(v0));
                goto L_3b20e0;
            }
            v0 = lbu(u32(s1) + 0x68e);
            v0 = v0 << 62;
            v0 = v0 >> 63;
            if(v0 == 0) goto L_3b20e0;
            a1 = lw(u32(s1) + 0x608);
            at = 0x360000;
            if(a1 == 0) goto L_3b20e0;
            a2 = 1;
            a0 = lw(0x35e170);   // the display record
            a3 = 11;
            t0 = 12;
            if(call.guest(0x2f1980,0x3b20dc))return;
        L_3b20dc:;
            sw(u32(s1) + 0x60c, u32(v0));
        }
    L_3b20e0:;
        a1 = lw(u32(s1) + 0x60c);
        a0 = lw(u32(s3) + 0x620);
        a2 = s2;
        a3 = s0;
        t1 = s0;
        t0 = 0;
        t2 = sx32(u32(s3) + 0x620);
        if(call.direct(0x4667d0,0x3b2100))return;
    L_3b2100:;
        a1 = lw(u32(s3) + 0x620);
        if(a1 != 0){
            a1 = sx32(u32(a1) + 0x20);
        }
        at = 0x360000;
        a0 = lw(0x35e170);   // the display record
        if(call.guest(0x2f1b30,0x3b211c))return;
    L_3b211c:;
        v0 = 1;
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
constexpr vp2s::decomp::Site kSites_3b2140[]={
    {0x3b2244,0x2bedb0},
    {0x3b2258,0},
    {0x3b227c,0x100ab0},
    {0x3b228c,0x3aff10,true},
    {0x3b22b8,0x311de0},
    {0x3b22e4,0x2f1b30},
    {0x3b2304,0x3afd10,true},
    {0x3b232c,0x3110e0},
    {0x3b2348,0},
    {0x3b2368,0x3afd10,true},
};
}
// mod003::fn_3b2140 (mod003 3b2140): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3b2140,"mod003::fn_3b2140",0x27bdffb0u,kSites_3b2140)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3b2140:break;
    case 0x3b2244:goto L_3b2244;
    case 0x3b2258:goto L_3b2258;
    case 0x3b227c:goto L_3b227c;
    case 0x3b228c:goto L_3b228c;
    case 0x3b22b8:goto L_3b22b8;
    case 0x3b22e4:goto L_3b22e4;
    case 0x3b2304:goto L_3b2304;
    case 0x3b232c:goto L_3b232c;
    case 0x3b2348:goto L_3b2348;
    case 0x3b2368:goto L_3b2368;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x50);
    sd(u32(sp) + 0x40, ra);
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    v0 = lw(u32(a0) + 0x60c);
    s3 = a0;
    if(v0 == 0){
        v0 = 1;
    }else{
        at = 0x490000;
        v0 = lw(0x48e048);   // the field manager
        v1 = lw(u32(v0) + 0x18);
        v0 = lbu(u32(v0) + 0xdf);
        v0 = v0 << 56;
        v0 = v0 >> 63;
        if(v0 == 0){
            v1 = lw(u32(v1) + 0x2bc);
            v0 = v1 & 2;
            v0 = 0 < v0 ? 1 : 0;
            {const bool c=v0 != 0; v0 = v1 & 0x100; if(c){goto L_3b21c0;}}
            v0 = 0 < v0 ? 1 : 0;
            v1 = 0x3f800000;
            if(v0 == 0) goto L_3b21c0;
            v0 = 0;
            sw(u32(s3) + 0x14, u32(v1));
            goto L_3b2388;
        }
    L_3b21c0:;
        v0 = 0xffffffffaaaa0000ull;
        a0 = lw(u32(s3) + 0x604);
        v1 = sx32(u32(a1) - 8);
        v0 = 0xffffffffaaaaaaabull;
        bozo::multu(ctx->hi, ctx->lo, u32(v0), u32(v1));
        v0 = sx32(u32(a0) + 4);
        sw(u32(s3) + 0x604, u32(v0));
        v1 = lw(u32(s3) + 0x604);
        v0 = ctx->hi;
        s1 = sx32(u32(v0) >> 1);
        at = s64(s1) < 2ll ? 1u : 0u;
        v0 = sx32(u32(v1) + 4);
        sw(u32(s3) + 0x604, u32(v0));
        v0 = lw(u32(s3) + 0x604);
        v0 = sx32(u32(v0) + 4);
        sw(u32(s3) + 0x604, u32(v0));
        v1 = lw(u32(s3) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s3) + 0x604, u32(v0));
        s2 = lw(u32(v1));
        v1 = lw(u32(s3) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s3) + 0x604, u32(v0));
        s0 = lw(u32(v1));
        if(at != 0){
            v0 = 1;
            goto L_3b2388;
        }
        v0 = lw(u32(s3) + 0x61c);
        a0 = sx32(u32(v0) + 0x20);
        if(v0 != 0){
            if(call.guest(0x2bedb0,0x3b2244))return;
        L_3b2244:;
            v0 = lw(u32(s3) + 0x61c);
            t9 = lw(u32(v0) + 0x20);
            t9 = lw(u32(t9) + 0x10);
            a0 = sx32(u32(v0) + 0x20);
            if(call.guest(u32(t9),0x3b2258))return;
        }
    L_3b2258:;
        v0 = s2 & 0x10;
        s2 = 0;
        v1 = 0x10000;
        s2 = 0x10000;
        if(v0 != 0){
            s2 = 0x10001;
        }
        a0 = 0x18d0;
        a1 = 0;
        if(call.guest(0x100ab0,0x3b227c))return;   // operator new
    L_3b227c:;
        a0 = v0;
        if(v0 != 0){
            if(call.direct(0x3aff10,0x3b228c))return;
        L_3b228c:;
        }
        sw(u32(s3) + 0x61c, u32(v0));
        a0 = lw(u32(s3) + 0x61c);
        fu[12] = 0;
        a3 = sx32(u32(s0) + 1);
        a2 = s2;
        a1 = s1;
        fu[13] = fu[12];
        fu[14] = fu[12];
        fu[15] = fu[12];
        if(call.guest(0x311de0,0x3b22b8))return;
    L_3b22b8:;
        v0 = lw(u32(s3) + 0x61c);
        v1 = sx32(u32(s3) + 0x61c);
        sw(u32(v0) + 0x1854, u32(v1));
        a1 = lw(u32(s3) + 0x61c);
        if(a1 != 0){
            a1 = sx32(u32(a1) + 0x20);
        }
        at = 0x360000;
        a0 = lw(0x35e170);   // the display record
        if(call.guest(0x2f1b30,0x3b22e4))return;
    L_3b22e4:;
        v0 = lw(u32(s3) + 0x604);
        a1 = 0;
        a0 = lw(u32(s3) + 0x61c);
        a2 = -1;
        a3 = lw(u32(v0));
        t0 = lw(u32(v0) + 4);
        t1 = 0;
        if(call.direct(0x3afd10,0x3b2304))return;
    L_3b2304:;
        v0 = lw(u32(s3) + 0x604);
        v0 = sx32(u32(v0) + 8);
        sw(u32(s3) + 0x604, u32(v0));
        v0 = lw(u32(s3) + 0x604);
        a2 = lw(u32(v0));
        if(a2 != 0){
            a1 = lw(u32(s3) + 0x60c);
            a0 = lw(u32(s3) + 0x61c);
            if(call.guest(0x3110e0,0x3b232c))return;
        L_3b232c:;
        }
        v0 = lw(u32(s3) + 0x604);
        at = 0ll < s64(s1) ? 1u : 0u;
        s0 = 0;
        v0 = sx32(u32(v0) + 4);
        sw(u32(s3) + 0x604, u32(v0));
        if(at != 0){
            for(;;){
            L_3b2348:;
                v0 = lw(u32(s3) + 0x604);
                a0 = lw(u32(s3) + 0x61c);
                a1 = lw(u32(s3) + 0x60c);
                t1 = lw(u32(v0));
                a3 = lw(u32(v0) + 4);
                t0 = lw(u32(v0) + 8);
                a2 = s0;
                if(call.direct(0x3afd10,0x3b2368))return;
            L_3b2368:;
                v1 = lw(u32(s3) + 0x604);
                s0 = sx32(u32(s0) + 1);
                v0 = s64(s0) < s64(s1) ? 1u : 0u;
                v1 = sx32(u32(v1) + 0xc);
                sw(u32(s3) + 0x604, u32(v1));
                if(v0 == 0)break;
                if(call.checkpoint(32,0x3b2348)){call.left=true;return;}
            }
        }
        v0 = 1;
    }
L_3b2388:;
    ra = ld(u32(sp) + 0x40);
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x50);
    return;
}

// mod003::fn_3b23b0 (mod003 3b23b0): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3b23b0,"mod003::fn_3b23b0",leaf,v0,0x8c820604u)
{
    VP2S_LIFTED_NAMES;
    v0 = lw(u32(a0) + 0x604);
    at = a1 < 2 ? 1 : 0;
    a3 = lw(u32(v0));
    { const bool c = at != 0; a2 = 0; if (c) { call.runOn(0x3b23d8); return; } }
    v0 = sx32(u32(v0) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(u32(a0) + 0x604);
    a2 = lw(u32(v0));
    call.runOn(0x3b23d8);
}

namespace {
constexpr vp2s::decomp::Site kSites_3b26b0[]={
    {0x3b26fc,0},
    {0x3b2740,0},
    {0x3b2780,0},
};
}
// mod003::fn_3b26b0 (mod003 3b26b0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3b26b0,"mod003::fn_3b26b0",0x27bdffe0u,kSites_3b26b0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3b26b0:break;
    case 0x3b26fc:goto L_3b26fc;
    case 0x3b2740:goto L_3b2740;
    case 0x3b2780:goto L_3b2780;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    v0 = lw(u32(a0) + 0x604);
    s0 = a0;
    a1 = lw(u32(a0) + 0x610);
    a0 = lh(u32(v0));
    if(a1 != 0){
        v0 = lh(u32(a1) + 0x5a8);
        v1 = a0 << 48;
        v1 = static_cast<uint64_t>(s64(v1) >> 48);
        if(v1 != v0) goto L_3b2708;
        if(a1 == 0) goto L_3b2788;
        t9 = lw(u32(a1) + 0x20);
        t9 = lw(u32(t9) + 0x10);
        a0 = sx32(u32(a1) + 0x20);
        if(call.guest(u32(t9),0x3b26fc))return;
    L_3b26fc:;
        sw(u32(s0) + 0x610, 0);
        goto L_3b2788;
    }
L_3b2708:;
    a1 = lw(u32(s0) + 0x614);
    if(a1 != 0){
        v0 = lh(u32(a1) + 0x768);
        v1 = a0 << 48;
        v1 = static_cast<uint64_t>(s64(v1) >> 48);
        if(v1 != v0) goto L_3b2748;
        if(a1 == 0) goto L_3b2788;
        t9 = lw(u32(a1) + 0x20);
        t9 = lw(u32(t9) + 0x10);
        a0 = sx32(u32(a1) + 0x20);
        if(call.guest(u32(t9),0x3b2740))return;
    L_3b2740:;
        sw(u32(s0) + 0x614, 0);
        goto L_3b2788;
    }
L_3b2748:;
    a1 = lw(u32(s0) + 0x618);
    if(a1 != 0){
        v0 = lh(u32(a1) + 0x6a8);
        v1 = a0 << 48;
        v1 = static_cast<uint64_t>(s64(v1) >> 48);
        if(v1 != v0) goto L_3b2788;
        if(a1 == 0) goto L_3b2788;
        t9 = lw(u32(a1) + 0x20);
        t9 = lw(u32(t9) + 0x10);
        a0 = sx32(u32(a1) + 0x20);
        if(call.guest(u32(t9),0x3b2780))return;
    L_3b2780:;
        sw(u32(s0) + 0x618, 0);
    }
L_3b2788:;
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    v0 = 1;
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3b31f0[]={
    {0x3b3224,0x100ab0},
    {0x3b3234,0x47cef0,true},
};
}
// mod003::fn_3b31f0 (mod003 3b31f0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3b31f0,"mod003::fn_3b31f0",0x27bdffd0u,kSites_3b31f0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3b31f0:break;
    case 0x3b3224:goto L_3b3224;
    case 0x3b3234:goto L_3b3234;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    v0 = 0x10000;
    sd(u32(sp) + 0x20, ra);
    a1 = 0;
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    s1 = a0;
    a2 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a2) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    s0 = lw(u32(a2));
    a0 = 0x168ec;
    if(call.guest(0x100ab0,0x3b3224))return;   // operator new
L_3b3224:;
    { const bool c = v0 == 0; a0 = v0; if (c) { call.runOn(0x3b3238); return; } }
    if(call.direct(0x47cef0,0x3b3234))return;
L_3b3234:;
    call.runOn(0x3b3238);
}

// mod003::fn_3b6150 (mod003 3b6150): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3b6150,"mod003::fn_3b6150",leaf,v0,0x8c830604u)
{
    VP2S_LIFTED_NAMES;
    v1 = lw(u32(a0) + 0x604);
    at = 0x360000;
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    a1 = lh(u32(v1));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(u32(v1));
    a3 = lw(0x35ec18);   // the inventory
    { const bool c = s64(a1) <= 0; a2 = 0; if (c) { call.runOn(0x3b6190); return; } }
    at = s64(a1) < 101ll ? 1u : 0u;
    { const bool c = at == 0; if (c) { call.runOn(0x3b6190); return; } }
    a2 = 1;
    call.runOn(0x3b6190);
}

// mod003::fn_3b61d0 (mod003 3b61d0): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3b61d0,"mod003::fn_3b61d0",leaf,v0,0x9082068eu)
{
    VP2S_LIFTED_NAMES;
    v0 = lbu(u32(a0) + 0x68e);
    v0 = v0 << 61;
    v0 = v0 >> 63;
    { const bool c = v0 == 0; v1 = 0x3f800000; if (c) { call.runOn(0x3b61f0); return; } }
    v0 = 0;
    sw(u32(a0) + 0x14, u32(v1)); call.runOn(0x3b61f8); return;
    call.runOn(0x3b61f0);
}

namespace {
constexpr vp2s::decomp::Site kSites_3b6200[]={
    {0x3b6244,0x3b3280},
    {0x3b627c,0x100ab0},
    {0x3b628c,0x3b66b0,true},
    {0x3b62b8,0x3b65d0,true},
    {0x3b62c0,0x3b0220,true},
    {0x3b6344,0x100ab0},
    {0x3b6374,0x3d4fe0,true},
    {0x3b6488,0x2f1980},
    {0x3b64c4,0x2f1980},
    {0x3b64ec,0x3c7f40,true},
    {0x3b6514,0},
};
}
// mod003::fn_3b6200 (mod003 3b6200): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3b6200,"mod003::fn_3b6200",0x27bdff80u,kSites_3b6200)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3b6200:break;
    case 0x3b6244:goto L_3b6244;
    case 0x3b627c:goto L_3b627c;
    case 0x3b628c:goto L_3b628c;
    case 0x3b62b8:goto L_3b62b8;
    case 0x3b62c0:goto L_3b62c0;
    case 0x3b6344:goto L_3b6344;
    case 0x3b6374:goto L_3b6374;
    case 0x3b6488:goto L_3b6488;
    case 0x3b64c4:goto L_3b64c4;
    case 0x3b64ec:goto L_3b64ec;
    case 0x3b6514:goto L_3b6514;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x80);
    sd(u32(sp) + 0x70, ra);
    call.save128(u32(sp) + 0x60, 22);
    call.save128(u32(sp) + 0x50, 21);
    call.save128(u32(sp) + 0x40, 20);
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    s2 = a1;
    call.save128(u32(sp), 16);
    s1 = a0;
    v0 = lw(u32(a0) + 0x604);
    s0 = lw(u32(v0) + 4);
    s3 = lw(u32(v0) + 8);
    a1 = lw(u32(v0));
    a2 = s0;
    if(call.guest(0x3b3280,0x3b6244))return;
L_3b6244:;
    sw(u32(s1) + 0x424, u32(v0));
    v0 = s3 & 2;
    if(v0 == 0){
        at = s2 < 4 ? 1 : 0;
        if(s64(s0) <= 0) goto L_3b6520;
        s0 = 0;
        if(at == 0){
            v0 = lw(u32(s1) + 0x604);
            s0 = lw(u32(v0) + 0xc);
        }
        a0 = 0x900;
        a1 = 0;
        if(call.guest(0x100ab0,0x3b627c))return;   // operator new
    L_3b627c:;
        s2 = v0;
        if(v0 != 0){
            a0 = s2;
            if(call.direct(0x3b66b0,0x3b628c))return;
        L_3b628c:;
            v0 = 0x160000;
            v1 = 0x160000;
            v0 = 0x1607b0;
            v1 = 0x1607cc;
            sw(u32(s2) + 0x10, u32(v0));
            a0 = sx32(u32(s2) + 0x690);
            v0 = 0x160000;
            sw(u32(s2) + 0x20, u32(v1));
            v0 = 0x160848;
            sw(u32(s2) + 0xb0, u32(v0));
            if(call.direct(0x3b65d0,0x3b62b8))return;
        L_3b62b8:;
            a0 = sx32(u32(s2) + 0x7c4);
            if(call.direct(0x3b0220,0x3b62c0))return;
        L_3b62c0:;
            sw(u32(s2) + 0x8e0, 0);
            v0 = 0;
            t3 = lbu(u32(s2) + 0x8f9);
            t1 = -3;
            t2 = 0;
            a3 = -5;
            t0 = 0;
            a1 = -9;
            a2 = 0;
            a0 = 0;
            v1 = -17;
            v0 = -1;
            t1 = t3 & t1;
            t1 = t1 | t2;
            sb(u32(s2) + 0x8f9, u32(t1));
            t1 = lbu(u32(s2) + 0x8f9);
            a3 = t1 & a3;
            a3 = a3 | t0;
            sb(u32(s2) + 0x8f9, u32(a3));
            a3 = lbu(u32(s2) + 0x8f9);
            a1 = a3 & a1;
            a1 = a1 | a2;
            sb(u32(s2) + 0x8f9, u32(a1));
            a1 = lbu(u32(s2) + 0x8f9);
            v1 = a1 & v1;
            v1 = v1 | a0;
            sb(u32(s2) + 0x8f9, u32(v1));
            sb(u32(s2) + 0x8f8, u32(v0));
            sw(u32(s2) + 0x8f0, u32(v0));
        }
        a0 = 8;
        a1 = 0;
        if(call.guest(0x100ab0,0x3b6344))return;   // operator new
    L_3b6344:;
        s4 = v0;
        if(v0 != 0){
            v1 = 0x160000;
            v0 = 0x160000;
            v1 = 0x15d4b0;
            a0 = 0x490000;
            v0 = 0x15ffe0;
            sw(u32(s4), u32(v1));
            a0 = 0x48e048;   // the field manager
            sw(u32(s4), u32(v0));
            a1 = 0x200;
            if(call.direct(0x3d4fe0,0x3b6374))return;
        L_3b6374:;
            v1 = 0 < v0 ? 1 : 0;
            a1 = -2;
            v0 = lbu(u32(s4) + 4);
            v1 = v1 ^ 1;
            v1 = v1 & 1;
            v0 = v0 & a1;
            v0 = v0 | v1;
            sb(u32(s4) + 4, u32(v0));
            v0 = lbu(u32(s4) + 4);
            v0 = v0 & 1;
            at = 0x490000;
            if(v0 != 0){
                v1 = 1;
                v0 = lw(0x48e048);   // the field manager
                a0 = lw(u32(v0) + 0x28);
                v0 = lbu(u32(a0) + 0x538);
                v0 = v0 & a1;
                v0 = v0 | v1;
                sb(u32(a0) + 0x538, u32(v0));
            }
            at = 0x490000;
            a0 = lw(0x48e048);   // the field manager
            v0 = -5;
            v1 = 4;
            a1 = lw(u32(a0) + 0x28);
            a0 = lbu(u32(a1) + 0x68e);
            v0 = a0 & v0;
            v0 = v0 | v1;
            sb(u32(a1) + 0x68e, u32(v0));
        }
        if(s2 != 0){
            if(s4 != 0) goto L_3b6400;
        }
        v0 = 1;
        goto L_3b6528;
    L_3b6400:;
        v1 = lw(u32(s1) + 0x604);
        v0 = 0xffffffff80000000ull;
        v1 = lw(u32(v1));
        v0 = v1 & v0;
        s5 = 0;
        if(v0 != 0){
            s6 = 0x7f;
        }else{
            v0 = sx32(u32(s3) >> 24);
            s5 = v1 << 48;
            s6 = v0 << 56;
            s5 = static_cast<uint64_t>(s64(s5) >> 48);
            s6 = static_cast<uint64_t>(s64(s6) >> 56);
        }
        at = 0x490000;
        v0 = lw(0x48e048);   // the field manager
        s3 = lw(u32(v0) + 0x28);
        v0 = lw(u32(s3) + 0x60c);
        if(s64(v0) <= 0){
            v1 = lw(u32(s3) + 0x600);
            if(v1 == 0) goto L_3b64c8;
            if(s64(v0) > 0) goto L_3b64c8;
            v0 = lw(u32(v1) + 4);
            at = 0x360000;
            if(v0 != 0){
                a1 = sx32(u32(v1) + u32(v0));
                a0 = lw(0x35e170);   // the display record
                a2 = 1;
                a3 = 11;
                t0 = 12;
                if(call.guest(0x2f1980,0x3b6488))return;
            L_3b6488:;
                sw(u32(s3) + 0x60c, u32(v0));
                goto L_3b64c8;
            }
            v0 = lbu(u32(s3) + 0x68e);
            v0 = v0 << 62;
            v0 = v0 >> 63;
            if(v0 == 0) goto L_3b64c8;
            a1 = lw(u32(s3) + 0x608);
            at = 0x360000;
            if(a1 == 0) goto L_3b64c8;
            a2 = 1;
            a0 = lw(0x35e170);   // the display record
            a3 = 11;
            t0 = 12;
            if(call.guest(0x2f1980,0x3b64c4))return;
        L_3b64c4:;
            sw(u32(s3) + 0x60c, u32(v0));
        }
    L_3b64c8:;
        a3 = lw(u32(s3) + 0x60c);
        t1 = 1;
        a1 = s5;
        a2 = s4;
        t0 = s0;
        t2 = s6;
        a0 = s2;
        t3 = 1;
        if(call.direct(0x3c7f40,0x3b64ec))return;
    L_3b64ec:;
        if(s2 != 0){
            s2 = sx32(u32(s2) + 0x20);
        }
        at = 0x360000;
        a0 = lw(0x35ddf8);   // the scene
        a1 = s2;
        t9 = lw(u32(a0) + 0x10);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3b6514))return;
    L_3b6514:;
        v0 = 0x3f800000;
        sw(u32(s1) + 0x14, u32(v0));
    }
L_3b6520:;
    v0 = 1;
L_3b6528:;
    ra = ld(u32(sp) + 0x70);
    call.load128(u32(sp) + 0x60, 22);
    call.load128(u32(sp) + 0x50, 21);
    call.load128(u32(sp) + 0x40, 20);
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x80);
    return;
}

// mod003::fn_3b6830 (mod003 3b6830): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3b6830,"mod003::fn_3b6830",leaf,v0,0x03e00008u)
{
    VP2S_LIFTED_NAMES;
    v0 = 1;
    return;
}

// mod003::fn_3b6840 (mod003 3b6840): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3b6840,"mod003::fn_3b6840",leaf,v0,0xac800424u)
{
    VP2S_LIFTED_NAMES;
    sw(u32(a0) + 0x424, 0);
    v0 = 1;
    return;
}

// mod003::fn_3b6850 (mod003 3b6850): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3b6850,"mod003::fn_3b6850",leaf,v0,0xac800424u)
{
    VP2S_LIFTED_NAMES;
    sw(u32(a0) + 0x424, 0);
    v0 = 1;
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bb260[]={
    {0x3bb298,0x3b34e0},
};
}
// mod003::fn_3bb260 (mod003 3bb260): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bb260,"mod003::fn_3bb260",0x27bdfff0u,kSites_3bb260)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bb260:break;
    case 0x3bb298:goto L_3bb298;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    at = a1 < 2 ? 1 : 0;
    sd(u32(sp), ra);
    fu[12] = 0;
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v1 = lw(u32(v1));
    if(at == 0){
        v0 = lw(u32(a0) + 0x604);
        fu[0] = lwu(u32(v0));
        fu[12] = bozo::ps2f::fromInt(fu[0]);
    }
    a1 = v1;
    if(call.guest(0x3b34e0,0x3bb298))return;
L_3bb298:;
    ra = ld(u32(sp));
    v0 = 1;
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bb530[]={
    {0x3bb554,0x3b4bd0},
};
}
// mod003::fn_3bb530 (mod003 3bb530): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bb530,"mod003::fn_3bb530",0x27bdfff0u,kSites_3bb530)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bb530:break;
    case 0x3bb554:goto L_3bb554;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    sd(u32(sp), ra);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(u32(a0) + 0x604);
    a2 = lw(u32(v0));
    a1 = lw(u32(v1));
    if(call.guest(0x3b4bd0,0x3bb554))return;
L_3bb554:;
    ra = ld(u32(sp));
    v0 = 1;
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bb570[]={
    {0x3bb5d4,0x3b5290},
};
}
// mod003::fn_3bb570 (mod003 3bb570): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bb570,"mod003::fn_3bb570",0x27bdfff0u,kSites_3bb570)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bb570:break;
    case 0x3bb5d4:goto L_3bb5d4;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    at = a1 < 2 ? 1 : 0;
    sd(u32(sp), ra);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    t0 = lw(u32(v1));
    a2 = 0;
    if(at == 0){
        v1 = lw(u32(a0) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(a0) + 0x604, u32(v0));
        a2 = lw(u32(v1));
    }
    at = s64(t0) < 70ll ? 1u : 0u;
    if(s64(t0) > 0){
        if(at != 0) goto L_3bb5c0;
    }
    v0 = 1;
    goto L_3bb5d8;
L_3bb5c0:;
    v0 = a2 & 1;
    a3 = 0 < v0 ? 1 : 0;
    if (!call.native(0x3bb5c8)) { a1 = t0; }
    a2 = 0;
    if(call.guest(0x3b5290,0x3bb5d4))return;
L_3bb5d4:;
    v0 = 1;
L_3bb5d8:;
    ra = ld(u32(sp));
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bb5f0[]={
    {0x3bb654,0x3b5d50},
    {0x3bb798,0x2f8750},
    {0x3bb7a4,0x2f6180},
    {0x3bb7a8,0},
    {0x3bb7b4,0x2f5290},
    {0x3bb7c8,0},
    {0x3bb7d4,0x2f4490},
    {0x3bb7e8,0},
    {0x3bb7f4,0x2f3ef0},
    {0x3bb810,0x2f8700},
    {0x3bb8dc,0x3b4b60,true},
    {0x3bb8f0,0x3b4b50,true},
    {0x3bb940,0x3b4b50,true},
    {0x3bb9b0,0x3b4b60,true},
    {0x3bb9c0,0x3b4ae0,true},
};
}
// mod003::fn_3bb5f0 (mod003 3bb5f0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bb5f0,"mod003::fn_3bb5f0",0x27bdffc0u,kSites_3bb5f0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bb5f0:break;
    case 0x3bb654:goto L_3bb654;
    case 0x3bb798:goto L_3bb798;
    case 0x3bb7a4:goto L_3bb7a4;
    case 0x3bb7a8:goto L_3bb7a8;
    case 0x3bb7b4:goto L_3bb7b4;
    case 0x3bb7c8:goto L_3bb7c8;
    case 0x3bb7d4:goto L_3bb7d4;
    case 0x3bb7e8:goto L_3bb7e8;
    case 0x3bb7f4:goto L_3bb7f4;
    case 0x3bb810:goto L_3bb810;
    case 0x3bb8dc:goto L_3bb8dc;
    case 0x3bb8f0:goto L_3bb8f0;
    case 0x3bb940:goto L_3bb940;
    case 0x3bb9b0:goto L_3bb9b0;
    case 0x3bb9c0:goto L_3bb9c0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x40);
    at = a1 < 2 ? 1 : 0;
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    a2 = lw(u32(v1));
    s0 = 0;
    if(at == 0){
        v1 = lw(u32(a0) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(a0) + 0x604, u32(v0));
        s0 = lw(u32(v1));
    }
    at = s64(a2) < 70ll ? 1u : 0u;
    if(s64(a2) > 0){
        if(at != 0) goto L_3bb648;
    }
    v0 = 1;
    goto L_3bba50;
L_3bb648:;
    a1 = a2;
    a2 = 0;
    if(call.guest(0x3b5d50,0x3bb654))return;
L_3bb654:;
    s1 = v0;
    if(s1 != 0){
        if(s0 == 0) goto L_3bba48;
        a1 = lhu(u32(s1) + 0x62);
        v1 = lw(u32(s1) + 0x30);
        a0 = lw(u32(s1) + 4);
        v0 = lw(u32(s1) + 0x1c);
        a2 = lw(u32(s1) + 0x14);
        v1 = sx32(u32(a1) + u32(v1));
        v1 = a0 ^ v1;
        v0 = v0 ^ v1;
        {const bool c=a2 == v0; v0 = 0;
            if(!c){
            }else{
                v0 = 0x6cdf0000;
                v0 = 0x6cdf397e;
                v0 = a0 ^ v0;
            }
        }
        at = 0x3b9a0000;
        at = 0x3b9ac9ff;
        at = s64(v0) < s64(at) ? 1u : 0u;
        if(at != 0){
            a1 = lhu(u32(s1) + 0x62);
            a3 = sx32(u32(v0) + u32(s0));
            a0 = lw(u32(s1) + 0x30);
            v1 = lw(u32(s1) + 4);
            v0 = lw(u32(s1) + 0x1c);
            a2 = lw(u32(s1) + 0x14);
            a0 = sx32(u32(a1) + u32(a0));
            v1 = v1 ^ a0;
            v0 = v0 ^ v1;
            if(a2 != v0){
                if(a2 != v0) goto L_3bb790;
                v0 = a1 ^ 0xa9c3;
                v0 = v0 | 0x20;
                v0 = v0 ^ 0xa9c3;
                sh(u32(s1) + 0x62, u32(v0));
                a1 = lhu(u32(s1) + 0x62);
                a0 = lw(u32(s1) + 0x30);
                v1 = lw(u32(s1) + 4);
                v0 = lw(u32(s1) + 0x1c);
                a0 = sx32(u32(a1) + u32(a0));
                v1 = v1 ^ a0;
                v0 = v0 ^ v1;
                sw(u32(s1) + 0x14, u32(v0));
            }else{
                a3 = sx32(u32(a3) + 0x75e9);
                v1 = 0x75e9;
                v0 = s64(a3) < 30185ll ? 1u : 0u;
                if (v0 != 0) a3 = v1;
                v0 = 0x3b9b0000;
                a0 = 0x3b9b3fe8;
                v0 = 0x3b9b0000;
                v1 = 0x3b9b3fe9;
                v1 = s64(a3) < s64(v1) ? 1u : 0u;
                v0 = 0x6cdf0000;
                v1 = v1 & 0xff;
                v0 = 0x6cdf397e;
                if (v1 == 0) a3 = a0;
                a3 = sx32(u32(a3) - 0x75e9);
                v0 = a3 ^ v0;
                sw(u32(s1) + 4, u32(v0));
                a1 = lhu(u32(s1) + 0x62);
                a0 = lw(u32(s1) + 0x30);
                v1 = lw(u32(s1) + 4);
                v0 = lw(u32(s1) + 0x1c);
                a1 = a1 & 0xffff;
                a0 = sx32(u32(a1) + u32(a0));
                v1 = v1 ^ a0;
                v0 = v0 ^ v1;
                sw(u32(s1) + 0x14, u32(v0));
            }
        L_3bb790:;
            a0 = sx32(u32(sp) + 0x3c);
            if(call.guest(0x2f8750,0x3bb798))return;
        L_3bb798:;
            a0 = sx32(u32(sp) + 0x3c);
            a1 = s1;
            if(call.guest(0x2f6180,0x3bb7a4))return;
        L_3bb7a4:;
            for(;;){
            L_3bb7a8:;
                a0 = sx32(u32(sp) + 0x3c);
                a1 = s1;
                if(call.guest(0x2f5290,0x3bb7b4))return;
            L_3bb7b4:;
                if(v0 == 0)break;
                if(call.checkpoint(32,0x3bb7a8)){call.left=true;return;}
            }
            for(;;){
            L_3bb7c8:;
                a0 = sx32(u32(sp) + 0x3c);
                a1 = s1;
                if(call.guest(0x2f4490,0x3bb7d4))return;
            L_3bb7d4:;
                if(v0 == 0)break;
                if(call.checkpoint(32,0x3bb7c8)){call.left=true;return;}
            }
            for(;;){
            L_3bb7e8:;
                a0 = sx32(u32(sp) + 0x3c);
                a1 = s1;
                if(call.guest(0x2f3ef0,0x3bb7f4))return;
            L_3bb7f4:;
                if(v0 == 0)break;
                if(call.checkpoint(32,0x3bb7e8)){call.left=true;return;}
            }
            a0 = sx32(u32(sp) + 0x3c);
            a1 = -1;
            if(call.guest(0x2f8700,0x3bb810))return;
        }
    L_3bb810:;
        v0 = lw(u32(s1) + 0x10);
        v1 = lw(u32(s1) + 8);
        a0 = lw(u32(s1) + 0xc);
        a2 = lw(u32(s1) + 0x1c);
        a1 = lw(u32(s1) + 0x18);
        v0 = sx32(u32(v0) + 0x1d9);
        v1 = sx32(u32(v1) + u32(a0));
        v0 = v0 ^ v1;
        v0 = a2 ^ v0;
        if(a1 != v0){
            a0 = lhu(u32(s1) + 0x62);
            v1 = lw(u32(s1) + 0x30);
            v0 = lw(u32(s1) + 4);
            a1 = lw(u32(s1) + 0x14);
            v1 = sx32(u32(a0) + u32(v1));
            v0 = v0 ^ v1;
            v0 = a2 ^ v0;
            {const bool c=a1 != v0; v0 = a0 ^ 0xa9c3;
                if(!c){
                    v0 = v0 | 0x20;
                    v0 = v0 ^ 0xa9c3;
                    sh(u32(s1) + 0x62, u32(v0));
                    a1 = lhu(u32(s1) + 0x62);
                    a0 = lw(u32(s1) + 0x30);
                    v1 = lw(u32(s1) + 4);
                    v0 = lw(u32(s1) + 0x1c);
                    a0 = sx32(u32(a1) + u32(a0));
                    v1 = v1 ^ a0;
                    v0 = v0 ^ v1;
                    sw(u32(s1) + 0x14, u32(v0));
                }
            }
            s0 = 0;
        }else{
            v0 = 0x7db90000;
            v0 = 0x7db9fc97;
            s0 = a0 ^ v0;
        }
        v1 = lw(u32(s1) + 0x10);
        a1 = lw(u32(s1) + 8);
        a0 = lw(u32(s1) + 0xc);
        v0 = lw(u32(s1) + 0x1c);
        a2 = lw(u32(s1) + 0x18);
        v1 = sx32(u32(v1) + 0x1d9);
        a0 = sx32(u32(a1) + u32(a0));
        v1 = v1 ^ a0;
        v0 = v0 ^ v1;
        a0 = s1;
        if(a2 != v0){
            a1 = 0x20;
            if(call.direct(0x3b4b60,0x3bb8dc))return;
        L_3bb8dc:;
        }else{
            a0 = s1;
            if(call.direct(0x3b4b50,0x3bb8f0))return;
        L_3bb8f0:;
            v1 = 1;
            if(v0 == v1){
                s0 = sx32(u32(s0) + 0x2105);
                v0 = 0x10000;
                v1 = s64(s0) < 8453ll ? 1u : 0u;
                a1 = 0x2105;
                a0 = v1 & 0xff;
                v1 = 0x18095;
                if (a0 != 0) s0 = a1;
                v0 = 0x10000;
                v0 = 0x18096;
                v0 = s64(s0) < s64(v0) ? 1u : 0u;
                v0 = v0 & 0xff;
                if (v0 == 0) s0 = v1;
                s0 = sx32(u32(s0) - 0x2105);
            }else{
                a0 = s1;
                if(call.direct(0x3b4b50,0x3bb940))return;
            L_3bb940:;
                v1 = 2;
                if(v0 != v1) goto L_3bb980;
                s0 = sx32(u32(s0) + 0x1a1b);
                v0 = 0x5f50000;
                v1 = s64(s0) < 6683ll ? 1u : 0u;
                a1 = 0x1a1b;
                a0 = v1 & 0xff;
                v1 = 0x5f5fb1a;
                if (a0 != 0) s0 = a1;
                v0 = 0x5f50000;
                v0 = 0x5f5fb1b;
                v0 = s64(s0) < s64(v0) ? 1u : 0u;
                v0 = v0 & 0xff;
                if (v0 == 0) s0 = v1;
                s0 = sx32(u32(s0) - 0x1a1b);
            }
        L_3bb980:;
            v1 = lw(u32(s1) + 0xc);
            v0 = 0x7db90000;
            v0 = 0x7db9fc97;
            v0 = v1 ^ v0;
            at = s64(v0) < s64(s0) ? 1u : 0u;
            if(at != 0){
                s0 = v0;
            }
            a0 = s1;
            if(s0 == 0){
                a1 = 0x20;
                if(call.direct(0x3b4b60,0x3bb9b0))return;
            }
        L_3bb9b0:;
            a0 = s1;
            if(s0 != 0){
                a1 = -33;
                if(call.direct(0x3b4ae0,0x3bb9c0))return;
            }
        L_3bb9c0:;
            v0 = 0x1c6f0000;
            v0 = 0x1c6f7603;
            v0 = s0 ^ v0;
            sw(u32(s1) + 0x10, u32(v0));
            v1 = lw(u32(s1) + 0x10);
            a1 = lw(u32(s1) + 8);
            a0 = lw(u32(s1) + 0xc);
            v0 = lw(u32(s1) + 0x1c);
            v1 = sx32(u32(v1) + 0x1d9);
            a0 = sx32(u32(a1) + u32(a0));
            v1 = v1 ^ a0;
            v0 = v0 ^ v1;
            sw(u32(s1) + 0x18, u32(v0));
        }
        a1 = lhu(u32(s1) + 0x62);
        a0 = lw(u32(s1) + 0x30);
        v1 = lw(u32(s1) + 4);
        v0 = lw(u32(s1) + 0x1c);
        a2 = lw(u32(s1) + 0x14);
        a0 = sx32(u32(a1) + u32(a0));
        v1 = v1 ^ a0;
        v0 = v0 ^ v1;
        {const bool c=a2 != v0; v0 = 0xa9c3; if(c){goto L_3bba48;}}
        sh(u32(s1) + 0x62, u32(v0));
        a1 = lhu(u32(s1) + 0x62);
        a0 = lw(u32(s1) + 0x30);
        v1 = lw(u32(s1) + 4);
        v0 = lw(u32(s1) + 0x1c);
        a0 = sx32(u32(a1) + u32(a0));
        v1 = v1 ^ a0;
        v0 = v0 ^ v1;
        sw(u32(s1) + 0x14, u32(v0));
    }
L_3bba48:;
    v0 = 1;
L_3bba50:;
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x40);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bbd20[]={
    {0x3bbd40,0x1118e0},
};
}
// mod003::fn_3bbd20 (mod003 3bbd20): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bbd20,"mod003::fn_3bbd20",0x27bdffe0u,kSites_3bbd20)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bbd20:break;
    case 0x3bbd40:goto L_3bbd40;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    at = 0x360000;
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    s0 = a0;
    a0 = lw(0x35ddb0);   // the sound player
    a1 = -1;
    if(call.guest(0x1118e0,0x3bbd40))return;
L_3bbd40:;
    at = 0x360000;
    if(v0 != 0){
        v1 = lw(0x35ddb0);   // the sound player
        v0 = lbu(u32(v1) + 0x370);
        if(v0 != 0){
            v1 = 1;
        }else{
            v0 = lw(u32(v1) + 0x38);
            if(s64(v0) >= 0){
                v1 = lw(u32(v1) + 0x3bc);
                goto L_3bbd78;
            }
            v1 = 0;
        }
    L_3bbd78:;
        v0 = lw(u32(s0) + 0x604);
        v0 = lw(u32(v0));
        at = v1 < v0 ? 1 : 0;
        if(at == 0) goto L_3bbda0;
        v1 = 0x3f800000;
        v0 = 0;
        sw(u32(s0) + 0x14, u32(v1));
        goto L_3bbda8;
    }
L_3bbda0:;
    v0 = 1;
L_3bbda8:;
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bbdc0[]={
    {0x3bbde4,0x3efef0,true},
};
}
// mod003::fn_3bbdc0 (mod003 3bbdc0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bbdc0,"mod003::fn_3bbdc0",0x27bdfff0u,kSites_3bbdc0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bbdc0:break;
    case 0x3bbde4:goto L_3bbde4;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    at = 0x490000;
    sd(u32(sp), ra);
    v0 = lw(u32(a0) + 0x604);
    v1 = lw(0x48e048);   // the field manager
    a1 = lw(u32(v0));
    a0 = lw(u32(v1) + 0x48);
    a2 = 0;
    if(call.direct(0x3efef0,0x3bbde4))return;
L_3bbde4:;
    ra = ld(u32(sp));
    v0 = 1;
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bbe00[]={
    {0x3bbe18,0x3f01b0,true},
};
}
// mod003::fn_3bbe00 (mod003 3bbe00): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bbe00,"mod003::fn_3bbe00",0x27bdfff0u,kSites_3bbe00)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bbe00:break;
    case 0x3bbe18:goto L_3bbe18;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    at = 0x490000;
    sd(u32(sp), ra);
    v0 = lw(0x48e048);   // the field manager
    a0 = lw(u32(v0) + 0x48);
    if(call.direct(0x3f01b0,0x3bbe18))return;
L_3bbe18:;
    ra = ld(u32(sp));
    v0 = 1;
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bbe30[]={
    {0x3bbe50,0x3f0180,true},
};
}
// mod003::fn_3bbe30 (mod003 3bbe30): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bbe30,"mod003::fn_3bbe30",0x27bdffe0u,kSites_3bbe30)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bbe30:break;
    case 0x3bbe50:goto L_3bbe50;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    at = 0x490000;
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    v0 = lw(0x48e048);   // the field manager
    s0 = a0;
    a0 = lw(u32(v0) + 0x48);
    if(call.direct(0x3f0180,0x3bbe50))return;
L_3bbe50:;
    v1 = 0x3f800000;
    if(v0 == 0){
        v0 = 0;
        sw(u32(s0) + 0x14, u32(v1));
    }else{
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bbe80[]={
    {0x3bbea0,0x3f0250,true},
};
}
// mod003::fn_3bbe80 (mod003 3bbe80): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bbe80,"mod003::fn_3bbe80",0x27bdfff0u,kSites_3bbe80)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bbe80:break;
    case 0x3bbea0:goto L_3bbea0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    at = 0x490000;
    sd(u32(sp), ra);
    v0 = lw(u32(a0) + 0x604);
    v1 = lw(0x48e048);   // the field manager
    a0 = lw(u32(v1) + 0x48);
    a1 = lw(u32(v0));
    if(call.direct(0x3f0250,0x3bbea0))return;
L_3bbea0:;
    ra = ld(u32(sp));
    v0 = 1;
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bbeb0[]={
    {0x3bbee0,0x39d6c0,true},
};
}
// mod003::fn_3bbeb0 (mod003 3bbeb0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bbeb0,"mod003::fn_3bbeb0",0x27bdfff0u,kSites_3bbeb0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bbeb0:break;
    case 0x3bbee0:goto L_3bbee0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    at = 0x490000;
    sd(u32(sp), ra);
    a2 = 3;
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(0x48e048);   // the field manager
    a1 = lw(u32(v1));
    a0 = lw(u32(v0) + 0x24);
    a3 = 0;
    if(call.direct(0x39d6c0,0x3bbee0))return;
L_3bbee0:;
    ra = ld(u32(sp));
    v0 = 1;
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bbef0[]={
    {0x3bbf78,0x39d700,true},
    {0x3bbfc0,0},
    {0x3bbfe0,0},
};
}
// mod003::fn_3bbef0 (mod003 3bbef0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bbef0,"mod003::fn_3bbef0",0x27bdffb0u,kSites_3bbef0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bbef0:break;
    case 0x3bbf78:goto L_3bbf78;
    case 0x3bbfc0:goto L_3bbfc0;
    case 0x3bbfe0:goto L_3bbfe0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x50);
    at = 0x490000;
    sd(u32(sp) + 0x40, ra);
    v0 = -65;
    call.save128(u32(sp) + 0x30, 19);
    v1 = 0x40;
    call.save128(u32(sp) + 0x20, 18);
    s3 = a0;
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    a2 = lw(0x48e048);   // the field manager
    t0 = lw(u32(a2) + 0x68);
    at = a1 < 2 ? 1 : 0;
    a2 = lbu(u32(t0) + 0x24);
    v0 = a2 & v0;
    v0 = v0 | v1;
    sb(u32(t0) + 0x24, u32(v0));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    s2 = lw(u32(v1));
    a3 = 0;
    if(at == 0){
        v1 = lw(u32(s3) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s3) + 0x604, u32(v0));
        a3 = lw(u32(v1));
    }
    at = 0x490000;
    v0 = lw(0x48e048);   // the field manager
    a1 = s2;
    a0 = lw(u32(v0) + 0x24);
    a2 = 3;
    if(call.direct(0x39d700,0x3bbf78))return;
L_3bbf78:;
    v1 = v0 & 0xff;
    v0 = 0xfe;
    if(v1 != v0){
        v0 = 0xff;
        {const bool c=v1 == v0; v0 = 5;
            if(!c){
                if(v1 != v0){
                    goto L_3bc008;
                }
                v0 = 1;
                goto L_3bc020;
            }
        }
        at = 0x490000;
        v0 = lw(0x48e048);   // the field manager
        s1 = lw(u32(v0) + 0x20);
        s0 = sx32(u32(s1) + 0x14);
        for(;;){
        L_3bbfc0:;
            s0 = lw(u32(s0) + 8);
            v0 = sx32(u32(s1) + 0x14);
            if(v0 == s0) goto L_3bc018;
            t9 = lw(u32(s0));
            t9 = lw(u32(t9) + 0x28);
            a0 = s0;
            if(call.guest(u32(t9),0x3bbfe0))return;
        L_3bbfe0:;
            v1 = v0 & 0xff;
            v0 = 3;
            if(v1 != v0){if(call.checkpoint(32,0x3bbfc0)){call.left=true;return;} goto L_3bbfc0;}
            v0 = lw(u32(s0) + 0x38);
            v1 = 0x3f800000;
            if(s2 == v0)break;
            if(call.checkpoint(32,0x3bbfc0)){call.left=true;return;}
        }
        v0 = 0;
        sw(u32(s3) + 0x14, u32(v1));
        goto L_3bc020;
    L_3bc008:;
        v0 = 0x3f800000;
        sw(u32(s3) + 0x14, u32(v0));
        v0 = 0;
        goto L_3bc020;
    }
L_3bc018:;
    v0 = 1;
L_3bc020:;
    ra = ld(u32(sp) + 0x40);
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x50);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bc040[]={
    {0x3bc088,0x2bff10},
    {0x3bc098,0x3a3b90,true},
    {0x3bc0d8,0},
    {0x3bc10c,0},
};
}
// mod003::fn_3bc040 (mod003 3bc040): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bc040,"mod003::fn_3bc040",0x27bdffc0u,kSites_3bc040)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bc040:break;
    case 0x3bc088:goto L_3bc088;
    case 0x3bc098:goto L_3bc098;
    case 0x3bc0d8:goto L_3bc0d8;
    case 0x3bc10c:goto L_3bc10c;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x40);
    at = a1 < 2 ? 1 : 0;
    sd(u32(sp) + 0x30, ra);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    s1 = lw(u32(v1));
    s0 = 0;
    if(at == 0){
        v1 = lw(u32(a0) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(a0) + 0x604, u32(v0));
        s0 = lw(u32(v1));
    }
    a0 = 0x4c;
    if(call.guest(0x2bff10,0x3bc088))return;
L_3bc088:;
    s2 = v0;
    if(v0 != 0){
        a0 = s2;
        if(call.direct(0x3a3b90,0x3bc098))return;
    L_3bc098:;
        v1 = 0x160000;
        v0 = 0x160000;
        v1 = 0x15f2d0;
        v0 = 0x15f2fc;
        sw(u32(s2), u32(v1));
        sw(u32(s2) + 0x18, u32(v0));
        v1 = 3;
        v0 = -1;
        sb(u32(s2) + 0x14, u32(v1));
        sw(u32(s2) + 0x48, u32(v0));
    }
    t9 = lw(u32(s2));
    a1 = s1;
    a2 = s0;
    t9 = lw(u32(t9) + 0x50);
    a0 = s2;
    if(call.guest(u32(t9),0x3bc0d8))return;
L_3bc0d8:;
    if(v0 == 0){
        v0 = 1;
    }else{
        at = 0x490000;
        v0 = lw(0x48e048);   // the field manager
        a1 = s2;
        a2 = -1;
        v0 = lw(u32(v0) + 0x20);
        t9 = lw(u32(v0) + 0x24);
        t9 = lw(u32(t9) + 0x24);
        a0 = sx32(u32(v0) + 0x14);
        if(call.guest(u32(t9),0x3bc10c))return;
    L_3bc10c:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x30);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x40);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bc130[]={
    {0x3bc1a0,0x3f0d50,true},
};
}
// mod003::fn_3bc130 (mod003 3bc130): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bc130,"mod003::fn_3bc130",0x27bdfff0u,kSites_3bc130)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bc130:break;
    case 0x3bc1a0:goto L_3bc1a0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    sd(u32(sp), ra);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(u32(a0) + 0x604);
    v0 = lw(u32(v0));
    fu[1] = lwu(u32(v1));
    if(s64(v0) >= 0){
        fu[0] = u32(v0);
        fu[13] = bozo::ps2f::fromInt(fu[0]);
    }else{
        v1 = sx32(u32(v0) >> 1);
        v0 = v0 & 1;
        v1 = v1 | v0;
        fu[0] = u32(v1);
        fu[13] = bozo::ps2f::fromInt(fu[0]);
        fu[13] = bozo::fadd(ctx, fu[13], fu[13]);
    }
    v0 = 0x42c80000;
    at = 0x490000;
    fu[0] = u32(v0);
    v1 = lw(0x48e048);   // the field manager
    fu[12] = bozo::fdiv(ctx, fu[1], fu[0]);
    a0 = lw(u32(v1) + 0x48);
    if(call.direct(0x3f0d50,0x3bc1a0))return;
L_3bc1a0:;
    ra = ld(u32(sp));
    v0 = 1;
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bc1b0[]={
    {0x3bc210,0x3f0ca0,true},
};
}
// mod003::fn_3bc1b0 (mod003 3bc1b0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bc1b0,"mod003::fn_3bc1b0",0x27bdfff0u,kSites_3bc1b0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bc1b0:break;
    case 0x3bc210:goto L_3bc210;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    at = 0x490000;
    sd(u32(sp), ra);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    a1 = lw(u32(v1));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    a2 = lw(u32(v1));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    a3 = lw(u32(v1));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    t0 = lw(u32(v1));
    v0 = lw(u32(a0) + 0x604);
    v1 = lw(0x48e048);   // the field manager
    a0 = lw(u32(v1) + 0x48);
    t1 = lw(u32(v0));
    if(call.direct(0x3f0ca0,0x3bc210))return;
L_3bc210:;
    ra = ld(u32(sp));
    v0 = 1;
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bc220[]={
    {0x3bc250,0x3f0d00,true},
};
}
// mod003::fn_3bc220 (mod003 3bc220): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bc220,"mod003::fn_3bc220",0x27bdfff0u,kSites_3bc220)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bc220:break;
    case 0x3bc250:goto L_3bc250;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    at = 0x490000;
    sd(u32(sp), ra);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    a1 = lw(u32(v1));
    v0 = lw(u32(a0) + 0x604);
    v1 = lw(0x48e048);   // the field manager
    a0 = lw(u32(v1) + 0x48);
    a2 = lw(u32(v0));
    if(call.direct(0x3f0d00,0x3bc250))return;
L_3bc250:;
    ra = ld(u32(sp));
    v0 = 1;
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bc260[]={
    {0x3bc2e8,0x2bff10},
    {0x3bc440,0x3efe00,true},
    {0x3bc460,0},
};
}
// mod003::fn_3bc260 (mod003 3bc260): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bc260,"mod003::fn_3bc260",0x27bdff70u,kSites_3bc260)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bc260:break;
    case 0x3bc2e8:goto L_3bc2e8;
    case 0x3bc440:goto L_3bc440;
    case 0x3bc460:goto L_3bc460;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x90);
    sd(u32(sp) + 0x80, ra);
    call.save128(u32(sp) + 0x70, 23);
    call.save128(u32(sp) + 0x60, 22);
    call.save128(u32(sp) + 0x50, 21);
    call.save128(u32(sp) + 0x40, 20);
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    s6 = lw(u32(v1));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    s5 = lw(u32(v1));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    s4 = lw(u32(v1));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    s3 = lw(u32(v1));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(u32(a0) + 0x604);
    s2 = lw(u32(v1));
    s1 = lw(u32(v0));
    a0 = 0x60;
    if(call.guest(0x2bff10,0x3bc2e8))return;
L_3bc2e8:;
    s0 = v0;
    if(v0 != 0){
        v1 = 0x160000;
        t9 = 0;
        v1 = 0x15bee0;
        v0 = 0x160000;
        sw(u32(s0), u32(v1));
        v0 = 0x15bef0;
        sw(u32(s0), u32(v0));
        a1 = 0x160000;
        sw(u32(s0) + 4, 0);
        a0 = 0x160000;
        a1 = 0x15bf00;
        sw(u32(s0) + 8, 0);
        sw(u32(s0), u32(a1));
        a0 = 0x162210;
        sb(u32(s0) + 0xe, 0);
        v1 = -1;
        sb(u32(s0) + 0xf, 0);
        v0 = 1;
        sw(u32(s0) + 0x10, 0);
        t8 = -2;
        sw(u32(s0), u32(a0));
        t6 = -3;
        sw(u32(s0) + 0x28, u32(v1));
        t7 = 0;
        sw(u32(s0) + 0x1c, u32(v0));
        t4 = -9;
        s7 = lbu(u32(s0) + 0x58);
        v0 = 0x160000;
        t5 = 0;
        t2 = -17;
        t3 = 0;
        a2 = -5;
        t1 = 0;
        a3 = -33;
        t0 = 0;
        a0 = -65;
        a1 = 0;
        v0 = 0x160050;
        t8 = s7 & t8;
        v1 = 0x20;
        t8 = t8 | t9;
        sb(u32(s0) + 0x58, u32(t8));
        t8 = lbu(u32(s0) + 0x58);
        t6 = t8 & t6;
        t6 = t6 | t7;
        sb(u32(s0) + 0x58, u32(t6));
        t6 = lbu(u32(s0) + 0x58);
        t4 = t6 & t4;
        t4 = t4 | t5;
        sb(u32(s0) + 0x58, u32(t4));
        t4 = lbu(u32(s0) + 0x58);
        t2 = t4 & t2;
        t2 = t2 | t3;
        sb(u32(s0) + 0x58, u32(t2));
        t2 = lbu(u32(s0) + 0x58);
        a2 = t2 & a2;
        a2 = a2 | t1;
        sb(u32(s0) + 0x58, u32(a2));
        a2 = lbu(u32(s0) + 0x58);
        a2 = a2 & a3;
        a2 = a2 | t0;
        sb(u32(s0) + 0x58, u32(a2));
        a2 = lbu(u32(s0) + 0x58);
        a0 = a2 & a0;
        a0 = a0 | a1;
        sb(u32(s0) + 0x58, u32(a0));
        sw(u32(s0) + 0x20, 0);
        sw(u32(s0) + 0x50, 0);
        sw(u32(s0) + 0x24, 0);
        sw(u32(s0) + 0x54, 0);
        sw(u32(s0), u32(v0));
        v0 = lbu(u32(s0) + 0x58);
        v0 = v0 & a3;
        v0 = v0 | v1;
        sb(u32(s0) + 0x58, u32(v0));
    }
    a1 = s6;
    a2 = s5;
    a3 = s4;
    t0 = s3;
    t1 = s2;
    t2 = s1;
    a0 = s0;
    if(call.direct(0x3efe00,0x3bc440))return;
L_3bc440:;
    at = 0x490000;
    a1 = s0;
    v0 = lw(0x48e048);   // the field manager
    a0 = lw(u32(v0) + 0x48);
    t9 = lw(u32(a0));
    t9 = lw(u32(t9) + 0x58);
    a2 = -1;
    if(call.guest(u32(t9),0x3bc460))return;
L_3bc460:;
    ra = ld(u32(sp) + 0x80);
    v0 = 1;
    call.load128(u32(sp) + 0x70, 23);
    call.load128(u32(sp) + 0x60, 22);
    call.load128(u32(sp) + 0x50, 21);
    call.load128(u32(sp) + 0x40, 20);
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x90);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bc490[]={
    {0x3bc510,0x2bff10},
    {0x3bc520,0x3741e0,true},
    {0x3bc59c,0x3eef80},
    {0x3bc5bc,0},
};
}
// mod003::fn_3bc490 (mod003 3bc490): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bc490,"mod003::fn_3bc490",0x27bdff80u,kSites_3bc490)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bc490:break;
    case 0x3bc510:goto L_3bc510;
    case 0x3bc520:goto L_3bc520;
    case 0x3bc59c:goto L_3bc59c;
    case 0x3bc5bc:goto L_3bc5bc;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x80);
    sd(u32(sp) + 0x70, ra);
    call.save128(u32(sp) + 0x60, 22);
    call.save128(u32(sp) + 0x50, 21);
    s6 = a0;
    call.save128(u32(sp) + 0x40, 20);
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    s5 = lw(u32(v1));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    s4 = lw(u32(v1));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    s3 = lw(u32(v1));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    s2 = lw(u32(v1));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    s1 = lw(u32(v1));
    a0 = 0x78;
    if(call.guest(0x2bff10,0x3bc510))return;
L_3bc510:;
    s0 = v0;
    if(v0 != 0){
        a0 = s0;
        if(call.direct(0x3741e0,0x3bc520))return;
    L_3bc520:;
        v0 = 0x160000;
        a3 = 0;
        v0 = 0x162180;
        a2 = -2;
        sw(u32(s0), u32(v0));
        a0 = -3;
        t0 = lbu(u32(s0) + 0x75);
        a1 = 0;
        v0 = -33;
        v1 = 0x20;
        a2 = t0 & a2;
        a2 = a2 | a3;
        sb(u32(s0) + 0x75, u32(a2));
        a2 = lbu(u32(s0) + 0x75);
        a0 = a2 & a0;
        a0 = a0 | a1;
        sb(u32(s0) + 0x75, u32(a0));
        a0 = lbu(u32(s0) + 0x58);
        v0 = a0 & v0;
        v0 = v0 | v1;
        sb(u32(s0) + 0x58, u32(v0));
    }
    a3 = lw(u32(s6) + 0x604);
    a1 = s5;
    t0 = s4;
    t1 = s3;
    t2 = s2;
    t3 = s1;
    a0 = s0;
    a2 = 0;
    if(call.guest(0x3eef80,0x3bc59c))return;
L_3bc59c:;
    at = 0x490000;
    a1 = s0;
    v0 = lw(0x48e048);   // the field manager
    a0 = lw(u32(v0) + 0x48);
    t9 = lw(u32(a0));
    t9 = lw(u32(t9) + 0x58);
    a2 = -1;
    if(call.guest(u32(t9),0x3bc5bc))return;
L_3bc5bc:;
    ra = ld(u32(sp) + 0x70);
    v0 = 1;
    call.load128(u32(sp) + 0x60, 22);
    call.load128(u32(sp) + 0x50, 21);
    call.load128(u32(sp) + 0x40, 20);
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x80);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bc5f0[]={
    {0x3bc610,0x2bff10},
    {0x3bc620,0x3bc8b0,true},
    {0x3bc630,0},
    {0x3bc638,0x37cc80,true},
    {0x3bc750,0x3ef230,true},
    {0x3bc770,0},
};
}
// mod003::fn_3bc5f0 (mod003 3bc5f0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bc5f0,"mod003::fn_3bc5f0",0x27bdffa0u,kSites_3bc5f0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bc5f0:break;
    case 0x3bc610:goto L_3bc610;
    case 0x3bc620:goto L_3bc620;
    case 0x3bc630:goto L_3bc630;
    case 0x3bc638:goto L_3bc638;
    case 0x3bc750:goto L_3bc750;
    case 0x3bc770:goto L_3bc770;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x60);
    sd(u32(sp) + 0x30, ra);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    s1 = a0;
    call.save128(u32(sp), 16);
    a0 = 0x2a0;
    if(call.guest(0x2bff10,0x3bc610))return;
L_3bc610:;
    s0 = v0;
    if(v0 != 0){
        a0 = s0;
        if(call.direct(0x3bc8b0,0x3bc620))return;
    L_3bc620:;
        v0 = 0x160000;
        s2 = sx32(u32(s0) + 0x280);
        v0 = 0x1621b0;
        sw(u32(s0), u32(v0));
        for(;;){
        L_3bc630:;
            a0 = s2;
            if(call.direct(0x37cc80,0x3bc638))return;
        L_3bc638:;
            s2 = sx32(u32(s2) + 0x10);
            v0 = sx32(u32(s0) + 0x2a0);
            if(s2 == v0)break;
            if(call.checkpoint(32,0x3bc630)){call.left=true;return;}
        }
    }
    v0 = 1;
    if(s0 != 0){
        v1 = lw(u32(s1) + 0x604);
        a0 = s0;
        a2 = sx32(u32(sp) + 0x50);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s1) + 0x604, u32(v0));
        a1 = lw(u32(v1));
        v1 = lw(u32(s1) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s1) + 0x604, u32(v0));
        t0 = lw(u32(v1));
        v1 = lw(u32(s1) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s1) + 0x604, u32(v0));
        fu[0] = lwu(u32(v1));
        fu[0] = bozo::ps2f::fromInt(fu[0]);
        sw(u32(sp) + 0x50, fu[0]);
        v1 = lw(u32(s1) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s1) + 0x604, u32(v0));
        fu[0] = lwu(u32(v1));
        fu[0] = bozo::ps2f::fromInt(fu[0]);
        sw(u32(sp) + 0x54, fu[0]);
        v1 = lw(u32(s1) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s1) + 0x604, u32(v0));
        fu[0] = lwu(u32(v1));
        fu[0] = bozo::ps2f::fromInt(fu[0]);
        sw(u32(sp) + 0x58, fu[0]);
        v1 = lw(u32(s1) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s1) + 0x604, u32(v0));
        fu[0] = lwu(u32(v1));
        fu[0] = bozo::ps2f::fromInt(fu[0]);
        sw(u32(sp) + 0x40, fu[0]);
        v1 = lw(u32(s1) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s1) + 0x604, u32(v0));
        fu[0] = lwu(u32(v1));
        fu[0] = bozo::ps2f::fromInt(fu[0]);
        sw(u32(sp) + 0x44, fu[0]);
        v1 = lw(u32(s1) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s1) + 0x604, u32(v0));
        fu[0] = lwu(u32(v1));
        fu[0] = bozo::ps2f::fromInt(fu[0]);
        sw(u32(sp) + 0x48, fu[0]);
        v1 = lw(u32(s1) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s1) + 0x604, u32(v0));
        t1 = lw(u32(v1));
        v1 = lw(u32(s1) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s1) + 0x604, u32(v0));
        t2 = lw(u32(v1));
        v1 = lw(u32(s1) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s1) + 0x604, u32(v0));
        t3 = lw(u32(v1));
        a3 = sx32(u32(sp) + 0x40);
        if(call.direct(0x3ef230,0x3bc750))return;
    L_3bc750:;
        at = 0x490000;
        a1 = s0;
        v0 = lw(0x48e048);   // the field manager
        a0 = lw(u32(v0) + 0x48);
        t9 = lw(u32(a0));
        t9 = lw(u32(t9) + 0x58);
        a2 = -1;
        if(call.guest(u32(t9),0x3bc770))return;
    L_3bc770:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x30);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x60);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bc920[]={
    {0x3bc9e0,0x2bff10},
    {0x3bc9f0,0x374410,true},
    {0x3bca38,0x3ef260,true},
    {0x3bca58,0},
};
}
// mod003::fn_3bc920 (mod003 3bc920): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bc920,"mod003::fn_3bc920",0x27bdff80u,kSites_3bc920)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bc920:break;
    case 0x3bc9e0:goto L_3bc9e0;
    case 0x3bc9f0:goto L_3bc9f0;
    case 0x3bca38:goto L_3bca38;
    case 0x3bca58:goto L_3bca58;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x80);
    v0 = 0x3f800000;
    sd(u32(sp) + 0x60, ra);
    call.save128(u32(sp) + 0x50, 21);
    call.save128(u32(sp) + 0x40, 20);
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    a1 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a1) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    s5 = lw(u32(a1));
    a1 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a1) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    s4 = lw(u32(a1));
    a1 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a1) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    fu[0] = lwu(u32(a1));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0x70, fu[0]);
    a1 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a1) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    fu[0] = lwu(u32(a1));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0x74, fu[0]);
    a1 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a1) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    fu[0] = lwu(u32(a1));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0x7c, u32(v0));
    sw(u32(sp) + 0x78, fu[0]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    s3 = lw(u32(v1));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(u32(a0) + 0x604);
    s2 = lw(u32(v1));
    s1 = lw(u32(v0));
    a0 = 0x280;
    if(call.guest(0x2bff10,0x3bc9e0))return;
L_3bc9e0:;
    s0 = v0;
    if(v0 != 0){
        a0 = s0;
        if(call.direct(0x374410,0x3bc9f0))return;
    L_3bc9f0:;
        v0 = 0x160000;
        v1 = 0x20;
        v0 = 0x160020;
        sw(u32(s0), u32(v0));
        a0 = lbu(u32(s0) + 0x58);
        v0 = -33;
        v0 = a0 & v0;
        v0 = v0 | v1;
        sb(u32(s0) + 0x58, u32(v0));
    }
    a1 = s5;
    a3 = s4;
    t0 = s3;
    t1 = s2;
    t2 = s1;
    a0 = s0;
    a2 = sx32(u32(sp) + 0x70);
    if(call.direct(0x3ef260,0x3bca38))return;
L_3bca38:;
    at = 0x490000;
    a1 = s0;
    v0 = lw(0x48e048);   // the field manager
    a0 = lw(u32(v0) + 0x48);
    t9 = lw(u32(a0));
    t9 = lw(u32(t9) + 0x58);
    a2 = -1;
    if(call.guest(u32(t9),0x3bca58))return;
L_3bca58:;
    ra = ld(u32(sp) + 0x60);
    v0 = 1;
    call.load128(u32(sp) + 0x50, 21);
    call.load128(u32(sp) + 0x40, 20);
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x80);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bca80[]={
    {0x3bcaf0,0x3f1a60},
};
}
// mod003::fn_3bca80 (mod003 3bca80): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bca80,"mod003::fn_3bca80",0x27bdfff0u,kSites_3bca80)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bca80:break;
    case 0x3bcaf0:goto L_3bcaf0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    at = 0x490000;
    sd(u32(sp), ra);
    v1 = lw(u32(a0) + 0x604);
    v0 = lw(0x48e048);   // the field manager
    a0 = lw(u32(v0) + 0x48);
    v0 = lw(u32(a0) + 0x178);
    t0 = lw(u32(v1));
    if(s64(v0) >= 0){
        a3 = lbu(u32(a0) + 0x1a9);
        v0 = 0;
        a1 = -3;
        a2 = 0;
        v0 = -5;
        v1 = 4;
        a1 = a3 & a1;
        a1 = a1 | a2;
        sb(u32(a0) + 0x1a9, u32(a1));
        a1 = lbu(u32(a0) + 0x1a9);
        v0 = a1 & v0;
        v0 = v0 | v1;
        sb(u32(a0) + 0x1a9, u32(v0));
        sw(u32(a0) + 0x184, u32(t0));
    }else{
        a1 = -1;
        a2 = 0x3c;
        a3 = 0;
        if(call.guest(0x3f1a60,0x3bcaf0))return;   // FieldObject::setState
    }
L_3bcaf0:;
    ra = ld(u32(sp));
    v0 = 1;
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bcb00[]={
    {0x3bcb2c,0x10d560},
};
}
// mod003::fn_3bcb00 (mod003 3bcb00): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bcb00,"mod003::fn_3bcb00",0x27bdffe0u,kSites_3bcb00)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bcb00:break;
    case 0x3bcb2c:goto L_3bcb2c;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    at = 0x490000;
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    v0 = lw(0x48e048);   // the field manager
    s0 = lw(u32(v0) + 0x48);
    v0 = lw(u32(s0) + 0x174);
    at = 0x360000;
    if(s64(v0) >= 0){
        a0 = lw(0x35ddb0);   // the sound player
        if(call.guest(0x10d560,0x3bcb2c))return;
    L_3bcb2c:;
    }
    v1 = lw(u32(s0) + 0x174);
    v0 = 1;
    sw(u32(s0) + 0x178, u32(v1));
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bcb50[]={
    {0x3bcbac,0x3f1a60},
};
}
// mod003::fn_3bcb50 (mod003 3bcb50): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bcb50,"mod003::fn_3bcb50",0x27bdfff0u,kSites_3bcb50)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bcb50:break;
    case 0x3bcbac:goto L_3bcbac;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    sd(u32(sp), ra);
    v0 = lw(u32(a0) + 0x604);
    v0 = lw(u32(v0));
    v1 = sx32(u32(v0) >> 1);
    if(s64(v0) >= 0){
        fu[0] = u32(v0);
        fu[0] = bozo::ps2f::fromInt(fu[0]);
    }else{
        v0 = v0 & 1;
        v1 = v1 | v0;
        fu[0] = u32(v1);
        fu[0] = bozo::ps2f::fromInt(fu[0]);
        fu[0] = bozo::fadd(ctx, fu[0], fu[0]);
    }
    at = 0x490000;
    a1 = -1;
    v0 = lw(0x48e048);   // the field manager
    fu[0] = bozo::ps2f::toInt(fu[0]);
    a0 = lw(u32(v0) + 0x48);
    a2 = sx32(fu[0]);
    a3 = 0;
    if(call.guest(0x3f1a60,0x3bcbac))return;   // FieldObject::setState
L_3bcbac:;
    at = 0x490000;
    a0 = -1;
    v1 = lw(0x48e048);   // the field manager
    v0 = 1;
    v1 = lw(u32(v1) + 0x48);
    sw(u32(v1) + 0x17c, u32(a0));
    ra = ld(u32(sp));
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bcbd0[]={
    {0x3bcc48,0x3f1a60},
};
}
// mod003::fn_3bcbd0 (mod003 3bcbd0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bcbd0,"mod003::fn_3bcbd0",0x27bdfff0u,kSites_3bcbd0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bcbd0:break;
    case 0x3bcc48:goto L_3bcc48;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    v0 = -1;
    sd(u32(sp), ra);
    a1 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a1) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    a1 = lw(u32(a1));
    if(a1 == v0){
        a1 = -2;
    }
    v0 = lw(u32(a0) + 0x604);
    v0 = lw(u32(v0));
    v1 = sx32(u32(v0) >> 1);
    if(s64(v0) >= 0){
        fu[0] = u32(v0);
        fu[0] = bozo::ps2f::fromInt(fu[0]);
    }else{
        v0 = v0 & 1;
        v1 = v1 | v0;
        fu[0] = u32(v1);
        fu[0] = bozo::ps2f::fromInt(fu[0]);
        fu[0] = bozo::fadd(ctx, fu[0], fu[0]);
    }
    at = 0x490000;
    v0 = lw(0x48e048);   // the field manager
    fu[0] = bozo::ps2f::toInt(fu[0]);
    a0 = lw(u32(v0) + 0x48);
    a3 = sx32(fu[0]);
    a2 = 0;
    if(call.guest(0x3f1a60,0x3bcc48))return;   // FieldObject::setState
L_3bcc48:;
    ra = ld(u32(sp));
    v0 = 1;
    sp = sx32(u32(sp) + 0x10);
    return;
}

// mod003::fn_3bcdc0 (mod003 3bcdc0): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3bcdc0,"mod003::fn_3bcdc0",leaf,v0,0x8c850604u)
{
    VP2S_LIFTED_NAMES;
    a1 = lw(u32(a0) + 0x604);
    at = 0x490000;
    v0 = 1;
    v1 = sx32(u32(a1) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    a2 = lw(u32(a1));
    a1 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a1) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    v1 = lw(0x48e048);   // the field manager
    a0 = lw(u32(a1));
    v1 = lw(u32(v1) + 0x58);
    sw(u32(v1) + 0x18, u32(a2));
    sw(u32(v1) + 0x14, u32(a0));
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bce00[]={
    {0x3bce1c,0x2bff10},
    {0x3bce7c,0x100b30},
};
}
// mod003::fn_3bce00 (mod003 3bce00): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bce00,"mod003::fn_3bce00",0x27bdffd0u,kSites_3bce00)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bce00:break;
    case 0x3bce1c:goto L_3bce1c;
    case 0x3bce7c:goto L_3bce7c;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    s1 = a0;
    call.save128(u32(sp), 16);
    a0 = 0x10;
    if(call.guest(0x2bff10,0x3bce1c))return;
L_3bce1c:;
    s0 = v0;
    if(v0 != 0){
        v1 = 0x160000;
        v0 = 0x160000;
        v1 = 0x15d4b0;
        v0 = 0x160080;
        sw(u32(s0), u32(v1));
        sw(u32(s0), u32(v0));
        sw(u32(s0) + 8, 0);
    }
    v1 = lw(u32(s1) + 0x604);
    at = 0x490000;
    v0 = sx32(u32(v1) + 4);
    sw(u32(s1) + 0x604, u32(v0));
    v0 = lw(u32(s1) + 0x604);
    v1 = lw(u32(v1));
    v0 = lw(u32(v0));
    sw(u32(s0) + 8, u32(v0));
    sw(u32(s0) + 0xc, u32(v1));
    s1 = lw(0x48e048);   // the field manager
    a0 = lw(u32(s1) + 0x54);
    if(a0 != 0){
        if(call.guest(0x100b30,0x3bce7c))return;
    L_3bce7c:;
        sw(u32(s1) + 0x54, 0);
    }
    at = 0x490000;
    v1 = lw(0x48e048);   // the field manager
    v0 = 1;
    sw(u32(v1) + 0x54, u32(s0));
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bceb0[]={
    {0x3bced0,0x100ab0},
    {0x3bcf74,0x442490,true},
    {0x3bcf94,0},
};
}
// mod003::fn_3bceb0 (mod003 3bceb0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bceb0,"mod003::fn_3bceb0",0x27bdffd0u,kSites_3bceb0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bceb0:break;
    case 0x3bced0:goto L_3bced0;
    case 0x3bcf74:goto L_3bcf74;
    case 0x3bcf94:goto L_3bcf94;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    a1 = 0;
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    s1 = a0;
    call.save128(u32(sp), 16);
    a0 = 0x20;
    if(call.guest(0x100ab0,0x3bced0))return;   // operator new
L_3bced0:;
    s0 = v0;
    if(v0 != 0){
        v0 = 0x160000;
        v1 = 0x160000;
        v0 = 0x15bee0;
        a3 = 0x160000;
        sw(u32(s0), u32(v0));
        v1 = 0x15bef0;
        sw(u32(s0), u32(v1));
        v0 = 0x160000;
        sw(u32(s0) + 4, 0);
        a1 = 0;
        v0 = 0x15bf00;
        sw(u32(s0) + 8, 0);
        sw(u32(s0), u32(v0));
        a3 = 0x165580;
        sb(u32(s0) + 0xe, 0);
        a2 = 0x42480000;
        sb(u32(s0) + 0xf, 0);
        a0 = -2;
        sw(u32(s0) + 0x10, 0);
        v0 = -3;
        sw(u32(s0), u32(a3));
        v1 = 0;
        sw(u32(s0) + 0x18, u32(a2));
        a2 = lbu(u32(s0) + 0x1d);
        a0 = a2 & a0;
        a0 = a0 | a1;
        sb(u32(s0) + 0x1d, u32(a0));
        a0 = lbu(u32(s0) + 0x1d);
        v0 = a0 & v0;
        v0 = v0 | v1;
        sb(u32(s0) + 0x1d, u32(v0));
        sw(u32(s0) + 0x14, 0);
    }
    v0 = 0x42480000;
    fu[12] = u32(v0);
    a0 = s0;
    a1 = 0;
    a2 = 0;
    a3 = 0;
    if(call.direct(0x442490,0x3bcf74))return;
L_3bcf74:;
    at = 0x360000;
    if(v0 != 0){
        a1 = s0;
        a0 = lw(0x35dde8);   // the scene table
        t9 = lw(u32(a0) + 0x10);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3bcf94))return;
    L_3bcf94:;
    }
    v0 = 0x3f800000;
    sw(u32(s1) + 0x14, u32(v0));
    ra = ld(u32(sp) + 0x20);
    v0 = 1;
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bcfc0[]={
    {0x3bcfe8,0},
    {0x3bd02c,0},
};
}
// mod003::fn_3bcfc0 (mod003 3bcfc0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bcfc0,"mod003::fn_3bcfc0",0x27bdffc0u,kSites_3bcfc0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bcfc0:break;
    case 0x3bcfe8:goto L_3bcfe8;
    case 0x3bd02c:goto L_3bd02c;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x40);
    at = 0x490000;
    sd(u32(sp) + 0x30, ra);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    s2 = a0;
    call.save128(u32(sp), 16);
    v0 = lw(0x48e048);   // the field manager
    s1 = lw(u32(v0) + 4);
    s0 = s1;
L_3bcfe8:;
    s0 = lw(u32(s0) + 8);
    if(s1 != s0){
        v1 = lw(u32(s0) + 0x18);
        v0 = 0x40000;
        v0 = v1 & v0;
        if(v0 == 0){if(call.checkpoint(32,0x3bcfe8)){call.left=true;return;} goto L_3bcfe8;}
        v0 = lw(u32(s2) + 0x604);
        a0 = s0;
        t9 = lw(u32(s0));
        a2 = 1;
        v0 = lw(u32(v0));
        t9 = lw(u32(t9) + 0x38);
        v0 = v0 & 1;
        a1 = 0 < v0 ? 1 : 0;
        if(call.guest(u32(t9),0x3bd02c))return;
    L_3bd02c:;
        if(call.checkpoint(32,0x3bcfe8)){call.left=true;return;}
        goto L_3bcfe8;
    }
    ra = ld(u32(sp) + 0x30);
    call.load128(u32(sp) + 0x20, 18);
    v0 = 1;
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x40);
    return;
}

// mod003::fn_3bd060 (mod003 3bd060): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3bd060,"mod003::fn_3bd060",leaf,v0,0x3c010049u)
{
    VP2S_LIFTED_NAMES;
    at = 0x490000;
    a0 = lw(u32(a0) + 0x604);
    v1 = lw(0x48e048);   // the field manager
    v0 = 1;
    a2 = lw(u32(a0) + 4);
    a1 = lw(u32(v1) + 0x34);
    v1 = lw(u32(a0));
    sw(u32(a1) + 0x24, u32(v1));
    sw(u32(a1) + 0x20, u32(a2));
    return;
}

// mod003::fn_3bd090 (mod003 3bd090): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3bd090,"mod003::fn_3bd090",leaf,v0,0x3c010049u)
{
    VP2S_LIFTED_NAMES;
    at = 0x490000;
    a0 = lw(u32(a0) + 0x604);
    v1 = lw(0x48e048);   // the field manager
    v0 = 1;
    a2 = lw(u32(a0) + 4);
    a1 = lw(u32(v1) + 0x34);
    v1 = lw(u32(a0));
    sw(u32(a1) + 0x1c, u32(v1));
    sw(u32(a1) + 0x18, u32(a2));
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bd0c0[]={
    {0x3bd0e4,0x2bff10},
    {0x3bd0f4,0x39fc10,true},
    {0x3bd1ac,0},
    {0x3bd1d4,0},
};
}
// mod003::fn_3bd0c0 (mod003 3bd0c0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bd0c0,"mod003::fn_3bd0c0",0x27bdffa0u,kSites_3bd0c0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bd0c0:break;
    case 0x3bd0e4:goto L_3bd0e4;
    case 0x3bd0f4:goto L_3bd0f4;
    case 0x3bd1ac:goto L_3bd1ac;
    case 0x3bd1d4:goto L_3bd1d4;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x60);
    sd(u32(sp) + 0x30, ra);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    s2 = a0;
    s1 = a1;
    a0 = 0x510;
    call.save128(u32(sp), 16);
    if(call.guest(0x2bff10,0x3bd0e4))return;
L_3bd0e4:;
    s0 = v0;
    if(v0 != 0){
        a0 = s0;
        if(call.direct(0x39fc10,0x3bd0f4))return;
    L_3bd0f4:;
    }
    v1 = lw(u32(s2) + 0x604);
    at = s1 < 8 ? 1 : 0;
    v0 = sx32(u32(v1) + 4);
    sw(u32(s2) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    sw(u32(sp) + 0x50, fu[0]);
    v1 = lw(u32(s2) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s2) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    sw(u32(sp) + 0x54, fu[0]);
    v1 = lw(u32(s2) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s2) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    sw(u32(sp) + 0x58, fu[0]);
    v1 = lw(u32(s2) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s2) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    sw(u32(sp) + 0x40, fu[0]);
    v1 = lw(u32(s2) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s2) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    sw(u32(sp) + 0x44, fu[0]);
    v1 = lw(u32(s2) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s2) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    sw(u32(sp) + 0x48, fu[0]);
    v1 = lw(u32(s2) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s2) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    sw(u32(sp) + 0x4c, fu[0]);
    if(at == 0){
        v0 = lw(u32(s2) + 0x604);
        v0 = sx32(u32(v0) + 4);
        sw(u32(s2) + 0x604, u32(v0));
    }
    t9 = lw(u32(s0));
    a0 = s0;
    t9 = lw(u32(t9) + 0x48);
    a1 = sx32(u32(sp) + 0x50);
    if(call.guest(u32(t9),0x3bd1ac))return;
L_3bd1ac:;
    call.load128(u32(sp) + 0x40, 2);
    at = 0x490000;
    a1 = s0;
    call.save128(u32(s0) + 0xb0, 2);
    v0 = lw(0x48e048);   // the field manager
    a0 = lw(u32(v0) + 4);
    t9 = lw(u32(a0) + 0x10);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x3bd1d4))return;
L_3bd1d4:;
    ra = ld(u32(sp) + 0x30);
    v0 = 1;
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x60);
    return;
}

// mod003::fn_3bd1f0 (mod003 3bd1f0): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3bd1f0,"mod003::fn_3bd1f0",leaf,v0,0x8c840604u)
{
    VP2S_LIFTED_NAMES;
    a0 = lw(u32(a0) + 0x604);
    at = 0x490000;
    a1 = lw(0x48e048);   // the field manager
    v1 = -2;
    v0 = 1;
    a2 = lw(u32(a0));
    a0 = lbu(u32(a1) + 0xdf);
    a2 = 0 < a2 ? 1 : 0;
    v1 = a0 & v1;
    v1 = v1 | a2;
    sb(u32(a1) + 0xdf, u32(v1));
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bd430[]={
    {0x3bd4b0,0x3d6030,true},
};
}
// mod003::fn_3bd430 (mod003 3bd430): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bd430,"mod003::fn_3bd430",0x27bdfff0u,kSites_3bd430)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bd430:break;
    case 0x3bd4b0:goto L_3bd4b0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    at = a1 < 2 ? 1 : 0;
    sd(u32(sp), ra);
    fu[13] = 0;
    v1 = lw(u32(a0) + 0x604);
    a2 = 0;
    fu[14] = fu[13];
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[12] = lwu(u32(v1));
    fu[15] = fu[13];
    if(at == 0){
        v1 = lw(u32(a0) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(a0) + 0x604, u32(v0));
        a2 = lbu(u32(v1));
        v1 = lw(u32(a0) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(a0) + 0x604, u32(v0));
        fu[13] = lwu(u32(v1));
        v1 = lw(u32(a0) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(a0) + 0x604, u32(v0));
        fu[14] = lwu(u32(v1));
        v1 = lw(u32(a0) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(a0) + 0x604, u32(v0));
        fu[15] = lwu(u32(v1));
    }
    at = 0x490000;
    a0 = lw(0x48e048);   // the field manager
    a1 = a2;
    if(call.direct(0x3d6030,0x3bd4b0))return;
L_3bd4b0:;
    ra = ld(u32(sp));
    v0 = 1;
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bd4c0[]={
    {0x3bd4ec,0x3d61f0,true},
};
}
// mod003::fn_3bd4c0 (mod003 3bd4c0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bd4c0,"mod003::fn_3bd4c0",0x27bdfff0u,kSites_3bd4c0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bd4c0:break;
    case 0x3bd4ec:goto L_3bd4ec;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    at = 0x490000;
    sd(u32(sp), ra);
    fu[12] = 0;
    v1 = lw(u32(a0) + 0x604);
    v0 = lw(0x48e048);   // the field manager
    fu[0] = lwu(u32(v1));
    at = 0x490000;
    sw(u32(v0) + 0xa8, fu[0]);
    a0 = lw(0x48e048);   // the field manager
    if(call.direct(0x3d61f0,0x3bd4ec))return;
L_3bd4ec:;
    ra = ld(u32(sp));
    v0 = 1;
    sp = sx32(u32(sp) + 0x10);
    return;
}

// mod003::fn_3bd500 (mod003 3bd500): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3bd500,"mod003::fn_3bd500",leaf,v0,0x8c840604u)
{
    VP2S_LIFTED_NAMES;
    a0 = lw(u32(a0) + 0x604);
    at = 0x490000;
    a1 = lw(0x48e048);   // the field manager
    v1 = -2;
    v0 = 1;
    a0 = lw(u32(a0));
    a2 = lw(u32(a1) + 0x34);
    a0 = a0 & 1;
    a1 = 0 < a0 ? 1 : 0;
    a0 = lbu(u32(a2) + 0x59);
    a1 = 0 < a1 ? 1 : 0;
    v1 = a0 & v1;
    v1 = v1 | a1;
    sb(u32(a2) + 0x59, u32(v1));
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bd540[]={
    {0x3bd59c,0x383950,true},
    {0x3bd5d0,0x2bff10},
    {0x3bd5e0,0x3c9e30,true},
    {0x3bd6e8,0x3c9d10},
    {0x3bd704,0},
    {0x3bd730,0},
    {0x3bd754,0},
    {0x3bd764,0x396d40,true},
    {0x3bd784,0},
};
}
// mod003::fn_3bd540 (mod003 3bd540): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bd540,"mod003::fn_3bd540",0x27bdff90u,kSites_3bd540)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bd540:break;
    case 0x3bd59c:goto L_3bd59c;
    case 0x3bd5d0:goto L_3bd5d0;
    case 0x3bd5e0:goto L_3bd5e0;
    case 0x3bd6e8:goto L_3bd6e8;
    case 0x3bd704:goto L_3bd704;
    case 0x3bd730:goto L_3bd730;
    case 0x3bd754:goto L_3bd754;
    case 0x3bd764:goto L_3bd764;
    case 0x3bd784:goto L_3bd784;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x70);
    at = 0x490000;
    sd(u32(sp) + 0x50, ra);
    call.save128(u32(sp) + 0x40, 19);
    call.save128(u32(sp) + 0x30, 18);
    s3 = a0;
    call.save128(u32(sp) + 0x20, 17);
    call.save128(u32(sp) + 0x10, 16);
    sw(u32(sp), fu[20]);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    s2 = lw(u32(v1));
    v0 = lw(0x48e048);   // the field manager
    v1 = lw(u32(a0) + 0x604);
    v1 = lw(u32(v1));
    a0 = lw(u32(v0) + 4);
    v0 = sx32(u32(v1) >> 16);
    v0 = v0 & 0xff;
    v0 = sx32(u32(v0) + 0x7fff);
    s1 = sx32(u32(v0) + 0x7801);
    a1 = s1;
    if(call.direct(0x383950,0x3bd59c))return;
L_3bd59c:;
    if(v0 != 0){
        fu[1] = lwu(u32(v0) + 0x114);
        fu[0] = 0;
        bozo::fcompare(ctx, bozo::ps2f::le(fu[1], fu[0]));
        v1 = 0x3f800000;
        if(bozo::fcond(ctx)) goto L_3bd5c8;
        v0 = 0;
        sw(u32(s3) + 0x14, u32(v1));
        goto L_3bd788;
    }
L_3bd5c8:;
    a0 = 0x820;
    if(call.guest(0x2bff10,0x3bd5d0))return;
L_3bd5d0:;
    s0 = v0;
    if(v0 != 0){
        a0 = s0;
        if(call.direct(0x3c9e30,0x3bd5e0))return;
    }
L_3bd5e0:;
    a0 = lw(u32(s3) + 0x604);
    v1 = 0x43b40000;
    v0 = 0x40c90000;
    fu[0] = u32(v1);
    v0 = 0x40c90fdb;
    fu[1] = u32(v0);
    t2 = 0;
    t3 = 0;
    v1 = lw(u32(a0));
    v0 = sx32(u32(a0) + 4);
    sw(u32(s3) + 0x604, u32(v0));
    v0 = sx32(u32(v1) >> 24);
    t1 = v0 & 0xff;
    v1 = lw(u32(s3) + 0x604);
    v0 = lh(u32(a0));
    fu[2] = u32(v0);
    fu[2] = bozo::ps2f::fromInt(fu[2]);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s3) + 0x604, u32(v0));
    a1 = lw(u32(v1));
    fu[2] = bozo::fdiv(ctx, fu[2], fu[0]);
    v1 = lw(u32(s3) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s3) + 0x604, u32(v0));
    a3 = lw(u32(v1));
    v1 = lw(u32(s3) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s3) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0x60, fu[0]);
    v1 = lw(u32(s3) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s3) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0x64, fu[0]);
    v1 = lw(u32(s3) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s3) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    fu[0] = bozo::ps2f::fromInt(fu[0]);
    sw(u32(sp) + 0x68, fu[0]);
    v1 = lw(u32(s3) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s3) + 0x604, u32(v0));
    a2 = lw(u32(v1));
    v1 = lw(u32(s3) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(s3) + 0x604, u32(v0));
    t0 = lw(u32(v1));
    v0 = t0 & 8;
    fu[20] = bozo::fmul(ctx, fu[1], fu[2]);
    if(v0 != 0){
        v1 = lw(u32(s3) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s3) + 0x604, u32(v0));
        t2 = lw(u32(v1));
        v1 = lw(u32(s3) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s3) + 0x604, u32(v0));
        t3 = lw(u32(v1));
    }
    a0 = s0;
    if(call.guest(0x3c9d10,0x3bd6e8))return;
L_3bd6e8:;
    sw(u32(s0) + 0x14, u32(s2));
    a0 = s0;
    sw(u32(s0) + 0x498, u32(s1));
    t9 = lw(u32(s0));
    t9 = lw(u32(t9) + 0x20);
    a1 = s1;
    if(call.guest(u32(t9),0x3bd704))return;
L_3bd704:;
    if(v0 == 0){
        if(s0 != 0){
            if(s0 == 0) goto L_3bd730;
            t9 = lw(u32(s0));
            a0 = s0;
            t9 = lw(u32(t9) + 8);
            a1 = 1;
            if(call.guest(u32(t9),0x3bd730))return;
        }
    L_3bd730:;
        v0 = 0x3f800000;
        sw(u32(s3) + 0x14, u32(v0));
        v0 = 1;
    }else{
        t9 = lw(u32(s0));
        a0 = s0;
        t9 = lw(u32(t9) + 0x48);
        a1 = sx32(u32(sp) + 0x60);
        if(call.guest(u32(t9),0x3bd754))return;
    L_3bd754:;
        fu[13] = 0;
        a0 = s0;
        fu[12] = fu[20];
        if(call.direct(0x396d40,0x3bd764))return;
    L_3bd764:;
        at = 0x490000;
        a1 = s0;
        v0 = lw(0x48e048);   // the field manager
        a0 = lw(u32(v0) + 4);
        t9 = lw(u32(a0) + 0x10);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3bd784))return;
    L_3bd784:;
        v0 = 1;
    }
L_3bd788:;
    ra = ld(u32(sp) + 0x50);
    call.load128(u32(sp) + 0x40, 19);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x30, 18);
    call.load128(u32(sp) + 0x20, 17);
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0x70);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bd810[]={
    {0x3bd898,0x3edc60},
};
}
// mod003::fn_3bd810 (mod003 3bd810): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bd810,"mod003::fn_3bd810",0x27bdfff0u,kSites_3bd810)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bd810:break;
    case 0x3bd898:goto L_3bd898;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    at = a1 < 3 ? 1 : 0;
    sd(u32(sp), ra);
    fu[13] = 0;
    a2 = lw(u32(a0) + 0x604);
    v1 = lbu(u32(a2));
    v0 = sx32(u32(a2) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    a3 = 0 < v1 ? 1 : 0;
    v0 = lw(u32(a2));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v0) >> 8);
    a2 = v0 & 0xff;
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    fu[0] = lwu(u32(v1));
    fu[12] = bozo::ps2f::fromInt(fu[0]);
    if(at == 0){
        v0 = lw(u32(a0) + 0x604);
        v0 = lw(u32(v0));
        v1 = sx32(u32(v0) >> 1);
        if(s64(v0) >= 0){
            fu[0] = u32(v0);
            fu[13] = bozo::ps2f::fromInt(fu[0]);
        }else{
            v0 = v0 & 1;
            v1 = v1 | v0;
            fu[0] = u32(v1);
            fu[13] = bozo::ps2f::fromInt(fu[0]);
            fu[13] = bozo::fadd(ctx, fu[13], fu[13]);
        }
    }
    a1 = a3;
    if(call.guest(0x3edc60,0x3bd898))return;
L_3bd898:;
    ra = ld(u32(sp));
    v0 = 1;
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bd8b0[]={
    {0x3bd920,0x3d3480,true},
};
}
// mod003::fn_3bd8b0 (mod003 3bd8b0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bd8b0,"mod003::fn_3bd8b0",0x27bdffe0u,kSites_3bd8b0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bd8b0:break;
    case 0x3bd920:goto L_3bd920;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    v1 = 0;
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    s0 = a0;
    if(a1 != 0){
        v0 = lw(u32(s0) + 0x604);
        v1 = lw(u32(v0));
    }
    v0 = -1;
    if(v1 == v0){
        v0 = lw(u32(s0) + 0x674);
        v1 = 0x3f800000;
        if(v0 == 0) goto L_3bd938;
        v0 = 0;
        sw(u32(s0) + 0x14, u32(v1));
        goto L_3bd940;
    }
    v0 = sx32(u32(v1) << 2);
    v0 = sx32(u32(v0) + u32(s0));
    a0 = lw(u32(v0) + 0x5e0);
    v0 = 1;
    if(a0 == 0){
        goto L_3bd940;
    }
    if(call.direct(0x3d3480,0x3bd920))return;
L_3bd920:;
    v1 = 0x3f800000;
    if(v0 != 0){
        v0 = 0;
        sw(u32(s0) + 0x14, u32(v1));
        goto L_3bd940;
    }
L_3bd938:;
    v0 = 1;
L_3bd940:;
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bd950[]={
    {0x3bda28,0},
    {0x3bda78,0x3edda0},
};
}
// mod003::fn_3bd950 (mod003 3bd950): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bd950,"mod003::fn_3bd950",0x27bdffd0u,kSites_3bd950)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bd950:break;
    case 0x3bda28:goto L_3bda28;
    case 0x3bda78:goto L_3bda78;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    fu[13] = 0;
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    s1 = a0;
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    a2 = lw(u32(v1));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    a3 = lw(u32(v1));
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(u32(v1));
    fu[14] = fu[13];
    if(s64(v0) >= 0){
        fu[0] = u32(v0);
        fu[12] = bozo::ps2f::fromInt(fu[0]);
    }else{
        v1 = sx32(u32(v0) >> 1);
        v0 = v0 & 1;
        v1 = v1 | v0;
        fu[0] = u32(v1);
        fu[12] = bozo::ps2f::fromInt(fu[0]);
        fu[12] = bozo::fadd(ctx, fu[12], fu[12]);
    }
    v1 = lw(u32(s1) + 0x604);
    at = a1 < 5 ? 1 : 0;
    t0 = lw(u32(v1));
    v0 = sx32(u32(v1) + 4);
    sw(u32(s1) + 0x604, u32(v0));
    a0 = sx32(u32(t0) >> 8);
    v0 = t0 & 0xff;
    a0 = a0 & 0xff;
    s0 = v0 << 56;
    t1 = a0 << 56;
    v0 = lw(u32(v1));
    s0 = static_cast<uint64_t>(s64(s0) >> 56);
    t1 = static_cast<uint64_t>(s64(t1) >> 56);
    v1 = sx32(u32(t0) >> 16);
    v0 = sx32(u32(v0) >> 24);
    t4 = v1 & 0xff;
    t2 = v0 & 0xff;
    if(at == 0){
        t3 = lw(u32(s1) + 0x604);
        at = a1 < 5 ? 1 : 0;
        t0 = 4;
        if(at != 0) goto L_3bda68;
        v1 = 4;
        a0 = 5;
        for(;;){
        L_3bda28:;
            if(t0 != a0){
                if(t0 != v1){
                    goto L_3bda58;
                }
                fu[13] = lwu(u32(t3));
                t3 = sx32(u32(t3) + 4);
            }else{
                fu[14] = lwu(u32(t3));
                t3 = sx32(u32(t3) + 4);
            }
        L_3bda58:;
            t0 = sx32(u32(t0) + 1);
            v0 = t0 < a1 ? 1 : 0;
            if(v0 == 0)break;
            if(call.checkpoint(32,0x3bda28)){call.left=true;return;}
        }
    }
L_3bda68:;
    a1 = t4;
    a0 = s1;
    t0 = s0;
    if(call.guest(0x3edda0,0x3bda78))return;
L_3bda78:;
    at = 0x490000;
    v1 = lw(0x48e048);   // the field manager
    v1 = lw(u32(v1) + 0x58);
    v1 = lbu(u32(v1) + 0x20);
    v1 = v1 & 1;
    if(v1 != 0){
        a1 = lbu(u32(v0) + 0xf5);
        v1 = -2;
        a0 = 1;
        v1 = a1 & v1;
        v1 = v1 | a0;
        sb(u32(v0) + 0xf5, u32(v1));
    }
    v1 = s0 << 56;
    v1 = static_cast<uint64_t>(s64(v1) >> 56);
    v0 = 3;
    {const bool c=v1 != v0; v0 = 0x40a00000;
        if(!c){
            sw(u32(s1) + 0x14, u32(v0));
        }
    }
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    v0 = 1;
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bfb50[]={
    {0x3bfb7c,0x10c3d0},
};
}
// mod003::fn_3bfb50 (mod003 3bfb50): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bfb50,"mod003::fn_3bfb50",0x27bdffe0u,kSites_3bfb50)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bfb50:break;
    case 0x3bfb7c:goto L_3bfb7c;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    v1 = lw(u32(a0) + 0x604);
    s0 = a0;
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(u32(s0) + 0x604);
    a1 = lw(u32(v0));
    a0 = lw(u32(v1));
    if(call.guest(0x10c3d0,0x3bfb7c))return;
L_3bfb7c:;
    sw(u32(s0) + 0x424, u32(v0));
    ra = ld(u32(sp) + 0x10);
    v0 = 1;
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bfba0[]={
    {0x3bfbc8,0x3ed6a0},
};
}
// mod003::fn_3bfba0 (mod003 3bfba0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bfba0,"mod003::fn_3bfba0",0x27bdffd0u,kSites_3bfba0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bfba0:break;
    case 0x3bfbc8:goto L_3bfbc8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    s1 = a0;
    v0 = lw(u32(a0) + 0x604);
    s0 = lw(u32(v0));
    v0 = s0 & 0xffff;
    a1 = sx32(u32(v0) + 0x2000);
    if(call.guest(0x3ed6a0,0x3bfbc8))return;   // Script::value
L_3bfbc8:;
    v1 = 0x40000;
    v1 = s0 & v1;
    if(v1 != 0){
        v0 = 0 < v0 ? 1 : 0;
        v0 = v0 ^ 1;
        v0 = v0 & 0xff;
    }
    v1 = 0x30000;
    a0 = s0 & v1;
    v1 = 0x20000;
    {const bool c=a0 == v1; v1 = 0x10000;
        if(!c){
            if(a0 != v1){
                if(a0 != 0){
                    goto L_3bfc40;
                }
                sw(u32(s1) + 0x424, u32(v0));
                goto L_3bfc40;
            }
            v1 = lw(u32(s1) + 0x424);
            v0 = v1 & v0;
            sw(u32(s1) + 0x424, u32(v0));
        }else{
            v1 = lw(u32(s1) + 0x424);
            v0 = v1 | v0;
            sw(u32(s1) + 0x424, u32(v0));
        }
    }
L_3bfc40:;
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    v0 = 1;
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bfc60[]={
    {0x3bfc88,0x3ed500},
};
}
// mod003::fn_3bfc60 (mod003 3bfc60): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bfc60,"mod003::fn_3bfc60",0x27bdfff0u,kSites_3bfc60)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bfc60:break;
    case 0x3bfc88:goto L_3bfc88;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    sd(u32(sp), ra);
    v1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(u32(a0) + 0x604);
    v1 = lw(u32(v1));
    a2 = lw(u32(v0));
    a1 = sx32(u32(v1) + 0x2000);
    if(call.guest(0x3ed500,0x3bfc88))return;   // Script::setVariable
L_3bfc88:;
    ra = ld(u32(sp));
    v0 = 1;
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3bfca0[]={
    {0x3bfd50,0x3ed6a0},
    {0x3bfe28,0x3ed6a0},
    {0x3c05f8,0x3ed500},
    {0x3c0678,0x3ed500},
    {0x3c06f8,0x3ed500},
};
}
// mod003::fn_3bfca0 (mod003 3bfca0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3bfca0,"mod003::fn_3bfca0",0x27bdff90u,kSites_3bfca0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3bfca0:break;
    case 0x3bfd50:goto L_3bfd50;
    case 0x3bfe28:goto L_3bfe28;
    case 0x3c05f8:goto L_3c05f8;
    case 0x3c0678:goto L_3c0678;
    case 0x3c06f8:goto L_3c06f8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x70);
    v0 = 15;
    sd(u32(sp) + 0x50, ra);
    call.save128(u32(sp) + 0x40, 19);
    call.save128(u32(sp) + 0x30, 18);
    call.save128(u32(sp) + 0x20, 17);
    call.save128(u32(sp) + 0x10, 16);
    sw(u32(sp) + 4, fu[21]);
    sw(u32(sp), fu[20]);
    v1 = lw(u32(a0) + 0x604);
    s2 = lw(u32(v1));
    s3 = a0;
    if(s2 != v0){
        v0 = 0x10;
        if(s2 == v0) goto L_3bfdc8;
        v0 = 0x13;
        if(s2 == v0) goto L_3bfdc8;
        v0 = 0x14;
        if(s2 == v0) goto L_3bfdc8;
        v1 = lw(u32(s3) + 0x1c);
        a2 = 0x100;
        v0 = 0x40000000;
        a1 = sx32(u32(a2) - u32(v1));
        a1 = sx32(u32(a1) << 2);
        v1 = sx32(u32(v1) - 1);
        a1 = sx32(u32(a1) + u32(s3));
        s0 = lw(u32(a1) + 0x20);
        sw(u32(s3) + 0x1c, u32(v1));
        v0 = s0 & v0;
        v1 = lw(u32(s3) + 0x1c);
        v1 = sx32(u32(a2) - u32(v1));
        v1 = sx32(u32(v1) << 2);
        v1 = sx32(u32(v1) + u32(s3));
        v1 = lw(u32(v1) + 0x20);
        sw(u32(sp) + 0x6c, u32(v1));
        v1 = lw(u32(s3) + 0x1c);
        v1 = sx32(u32(v1) - 1);
        sw(u32(s3) + 0x1c, u32(v1));
        if(v0 == 0){
            a1 = lw(u32(sp) + 0x6c);
            if(call.guest(0x3ed6a0,0x3bfd50))return;   // Script::value
        L_3bfd50:;
            sw(u32(sp) + 0x6c, u32(v0));
        }
        v0 = s0 & 1;
        if(v0 != 0){
            fu[20] = lwu(u32(sp) + 0x6c);
            goto L_3bfdc8;
        }
        v0 = 0xffffffff80000000ull;
        v0 = s0 & v0;
        if(v0 != 0){
            v0 = lw(u32(sp) + 0x6c);
            v1 = sx32(u32(v0) >> 1);
            if(s64(v0) >= 0){
                fu[0] = u32(v0);
                fu[20] = bozo::ps2f::fromInt(fu[0]);
                goto L_3bfdb4;
                v1 = sx32(u32(v0) >> 1);
            }
            v0 = v0 & 1;
            v1 = v1 | v0;
            fu[0] = u32(v1);
            fu[20] = bozo::ps2f::fromInt(fu[0]);
            fu[20] = bozo::fadd(ctx, fu[20], fu[20]);
        L_3bfdb4:;
            goto L_3bfdc8;
        }
        fu[0] = lwu(u32(sp) + 0x6c);
        fu[20] = bozo::ps2f::fromInt(fu[0]);
    }
L_3bfdc8:;
    v1 = lw(u32(s3) + 0x1c);
    a1 = 0x100;
    v0 = 0x11;
    a0 = sx32(u32(a1) - u32(v1));
    a0 = sx32(u32(a0) << 2);
    v1 = sx32(u32(v1) - 1);
    a0 = sx32(u32(a0) + u32(s3));
    s1 = lw(u32(a0) + 0x20);
    sw(u32(s3) + 0x1c, u32(v1));
    v1 = lw(u32(s3) + 0x1c);
    a0 = sx32(u32(a1) - u32(v1));
    a0 = sx32(u32(a0) << 2);
    v1 = sx32(u32(v1) - 1);
    a0 = sx32(u32(a0) + u32(s3));
    s0 = lw(u32(a0) + 0x20);
    sw(u32(s3) + 0x1c, u32(v1));
    if(s2 != v0){
        v0 = 0x40000000;
        v0 = s1 & v0;
        if(v0 == 0){
            a0 = s3;
            a1 = s0;
            if(call.guest(0x3ed6a0,0x3bfe28))return;   // Script::value
        L_3bfe28:;
            sw(u32(sp) + 0x68, u32(v0));
        }else{
            sw(u32(sp) + 0x68, u32(s0));
        }
        v0 = s1 & 1;
        if(v0 != 0){
            fu[21] = lwu(u32(sp) + 0x68);
            goto L_3bfea8;
        }
        v0 = 0xffffffff80000000ull;
        v0 = s1 & v0;
        if(v0 != 0){
            v0 = lw(u32(sp) + 0x68);
            v1 = sx32(u32(v0) >> 1);
            if(s64(v0) >= 0){
                fu[0] = u32(v0);
                fu[21] = bozo::ps2f::fromInt(fu[0]);
                goto L_3bfe94;
                v1 = sx32(u32(v0) >> 1);
            }
            v0 = v0 & 1;
            v1 = v1 | v0;
            fu[0] = u32(v1);
            fu[21] = bozo::ps2f::fromInt(fu[0]);
            fu[21] = bozo::fadd(ctx, fu[21], fu[21]);
        L_3bfe94:;
            goto L_3bfea8;
        }
        fu[0] = lwu(u32(sp) + 0x68);
        fu[21] = bozo::ps2f::fromInt(fu[0]);
    }
L_3bfea8:;
    at = s2 < 0x15 ? 1 : 0;
    if(at != 0){
        v1 = 0x490000;
        v0 = sx32(u32(s2) << 2);
        v1 = 0x48d4d0;
        v0 = sx32(u32(v0) + u32(v1));
        v0 = lw(u32(v0));
        { const uint32_t target = u32(v0); switch (target) { case 0x3bfed0: goto L_3bfed0; case 0x3bfed8: goto L_3bfed8; case 0x3bfee0: goto L_3bfee0; case 0x3bfee8: goto L_3bfee8; case 0x3bff00: goto L_3bff00; case 0x3bff50: goto L_3bff50; case 0x3bffa0: goto L_3bffa0; case 0x3bfff0: goto L_3bfff0; case 0x3c0040: goto L_3c0040; case 0x3c0090: goto L_3c0090; case 0x3c00e0: goto L_3c00e0; case 0x3c01a0: goto L_3c01a0; case 0x3c0260: goto L_3c0260; case 0x3c0320: goto L_3c0320; case 0x3c03f8: goto L_3c03f8; case 0x3c04d0: goto L_3c04d0; case 0x3c0558: goto L_3c0558; case 0x3c05e8: goto L_3c05e8; case 0x3c05d8: goto L_3c05d8; case 0x3c0600: goto L_3c0600; case 0x3c0680: goto L_3c0680; default: break; } bozo_call_indirect(rdram, ctx, rt, target); return; }
    L_3bfed0:;
        fu[21] = bozo::fadd(ctx, fu[21], fu[20]);
        goto L_3c0700;
    L_3bfed8:;
        fu[21] = bozo::fsub(ctx, fu[21], fu[20]);
        goto L_3c0700;
    L_3bfee0:;
        fu[21] = bozo::fmul(ctx, fu[21], fu[20]);
        goto L_3c0700;
    L_3bfee8:;
        fu[21] = bozo::fdiv(ctx, fu[21], fu[20]);
        goto L_3c0700;
    L_3bff00:;
        bozo::fcompare(ctx, bozo::ps2f::le(fu[21], fu[20]));
        v0 = 1;
        if(!(!bozo::fcond(ctx))){
            v0 = 0;
        }
        v0 = v0 & 0xff;
        v1 = sx32(u32(v0) >> 1);
        if(s64(v0) >= 0){
            fu[0] = u32(v0);
            fu[21] = bozo::ps2f::fromInt(fu[0]);
            goto L_3bff44;
            v1 = sx32(u32(v0) >> 1);
        }
        v0 = v0 & 1;
        v1 = v1 | v0;
        fu[0] = u32(v1);
        fu[21] = bozo::ps2f::fromInt(fu[0]);
        fu[21] = bozo::fadd(ctx, fu[21], fu[21]);
    L_3bff44:;
        goto L_3c0700;
    L_3bff50:;
        bozo::fcompare(ctx, bozo::ps2f::lt(fu[21], fu[20]));
        v0 = 1;
        if(!(bozo::fcond(ctx))){
            v0 = 0;
        }
        v0 = v0 & 0xff;
        v1 = sx32(u32(v0) >> 1);
        if(s64(v0) >= 0){
            fu[0] = u32(v0);
            fu[21] = bozo::ps2f::fromInt(fu[0]);
            goto L_3bff94;
            v1 = sx32(u32(v0) >> 1);
        }
        v0 = v0 & 1;
        v1 = v1 | v0;
        fu[0] = u32(v1);
        fu[21] = bozo::ps2f::fromInt(fu[0]);
        fu[21] = bozo::fadd(ctx, fu[21], fu[21]);
    L_3bff94:;
        goto L_3c0700;
    L_3bffa0:;
        bozo::fcompare(ctx, bozo::ps2f::lt(fu[21], fu[20]));
        v0 = 1;
        if(!(!bozo::fcond(ctx))){
            v0 = 0;
        }
        v0 = v0 & 0xff;
        v1 = sx32(u32(v0) >> 1);
        if(s64(v0) >= 0){
            fu[0] = u32(v0);
            fu[21] = bozo::ps2f::fromInt(fu[0]);
            goto L_3bffe4;
            v1 = sx32(u32(v0) >> 1);
        }
        v0 = v0 & 1;
        v1 = v1 | v0;
        fu[0] = u32(v1);
        fu[21] = bozo::ps2f::fromInt(fu[0]);
        fu[21] = bozo::fadd(ctx, fu[21], fu[21]);
    L_3bffe4:;
        goto L_3c0700;
    L_3bfff0:;
        bozo::fcompare(ctx, bozo::ps2f::le(fu[21], fu[20]));
        v0 = 1;
        if(!(bozo::fcond(ctx))){
            v0 = 0;
        }
        v0 = v0 & 0xff;
        v1 = sx32(u32(v0) >> 1);
        if(s64(v0) >= 0){
            fu[0] = u32(v0);
            fu[21] = bozo::ps2f::fromInt(fu[0]);
            goto L_3c0034;
            v1 = sx32(u32(v0) >> 1);
        }
        v0 = v0 & 1;
        v1 = v1 | v0;
        fu[0] = u32(v1);
        fu[21] = bozo::ps2f::fromInt(fu[0]);
        fu[21] = bozo::fadd(ctx, fu[21], fu[21]);
    L_3c0034:;
        goto L_3c0700;
    L_3c0040:;
        bozo::fcompare(ctx, bozo::ps2f::eq(fu[21], fu[20]));
        v0 = 1;
        if(!(bozo::fcond(ctx))){
            v0 = 0;
        }
        v0 = v0 & 0xff;
        v1 = sx32(u32(v0) >> 1);
        if(s64(v0) >= 0){
            fu[0] = u32(v0);
            fu[21] = bozo::ps2f::fromInt(fu[0]);
            goto L_3c0084;
            v1 = sx32(u32(v0) >> 1);
        }
        v0 = v0 & 1;
        v1 = v1 | v0;
        fu[0] = u32(v1);
        fu[21] = bozo::ps2f::fromInt(fu[0]);
        fu[21] = bozo::fadd(ctx, fu[21], fu[21]);
    L_3c0084:;
        goto L_3c0700;
    L_3c0090:;
        bozo::fcompare(ctx, bozo::ps2f::eq(fu[21], fu[20]));
        v0 = 1;
        if(!(!bozo::fcond(ctx))){
            v0 = 0;
        }
        v0 = v0 & 0xff;
        v1 = sx32(u32(v0) >> 1);
        if(s64(v0) >= 0){
            fu[0] = u32(v0);
            fu[21] = bozo::ps2f::fromInt(fu[0]);
            goto L_3c00d4;
            v1 = sx32(u32(v0) >> 1);
        }
        v0 = v0 & 1;
        v1 = v1 | v0;
        fu[0] = u32(v1);
        fu[21] = bozo::ps2f::fromInt(fu[0]);
        fu[21] = bozo::fadd(ctx, fu[21], fu[21]);
    L_3c00d4:;
        goto L_3c0700;
    L_3c00e0:;
        v0 = 0x4f000000;
        fu[0] = u32(v0);
        bozo::fcompare(ctx, bozo::ps2f::le(fu[0], fu[21]));
        if(!(bozo::fcond(ctx))){
            fu[21] = bozo::ps2f::toInt(fu[21]);
            a0 = sx32(fu[21]);
            v0 = 0x4f000000;
        }else{
            fu[21] = bozo::fsub(ctx, fu[21], fu[0]);
            v0 = 0xffffffff80000000ull;
            fu[21] = bozo::ps2f::toInt(fu[21]);
            a0 = sx32(fu[21]);
            a0 = a0 | v0;
            v0 = 0x4f000000;
        }
        fu[0] = u32(v0);
        bozo::fcompare(ctx, bozo::ps2f::le(fu[0], fu[20]));
        if(!(bozo::fcond(ctx))){
            fu[20] = bozo::ps2f::toInt(fu[20]);
            v1 = sx32(fu[20]);
            v0 = a0 & v1;
        }else{
            fu[20] = bozo::fsub(ctx, fu[20], fu[0]);
            v0 = 0xffffffff80000000ull;
            fu[20] = bozo::ps2f::toInt(fu[20]);
            v1 = sx32(fu[20]);
            v1 = v1 | v0;
            v0 = a0 & v1;
        }
        if(s64(v0) >= 0){
            fu[0] = u32(v0);
            fu[21] = bozo::ps2f::fromInt(fu[0]);
        }else{
            v1 = sx32(u32(v0) >> 1);
            v0 = v0 & 1;
            v1 = v1 | v0;
            fu[0] = u32(v1);
            fu[21] = bozo::ps2f::fromInt(fu[0]);
            fu[21] = bozo::fadd(ctx, fu[21], fu[21]);
        }
        goto L_3c0700;
    L_3c01a0:;
        v0 = 0x4f000000;
        fu[0] = u32(v0);
        bozo::fcompare(ctx, bozo::ps2f::le(fu[0], fu[21]));
        if(!(bozo::fcond(ctx))){
            fu[21] = bozo::ps2f::toInt(fu[21]);
            a0 = sx32(fu[21]);
            v0 = 0x4f000000;
        }else{
            fu[21] = bozo::fsub(ctx, fu[21], fu[0]);
            v0 = 0xffffffff80000000ull;
            fu[21] = bozo::ps2f::toInt(fu[21]);
            a0 = sx32(fu[21]);
            a0 = a0 | v0;
            v0 = 0x4f000000;
        }
        fu[0] = u32(v0);
        bozo::fcompare(ctx, bozo::ps2f::le(fu[0], fu[20]));
        if(!(bozo::fcond(ctx))){
            fu[20] = bozo::ps2f::toInt(fu[20]);
            v1 = sx32(fu[20]);
            v0 = a0 | v1;
        }else{
            fu[20] = bozo::fsub(ctx, fu[20], fu[0]);
            v0 = 0xffffffff80000000ull;
            fu[20] = bozo::ps2f::toInt(fu[20]);
            v1 = sx32(fu[20]);
            v1 = v1 | v0;
            v0 = a0 | v1;
        }
        if(s64(v0) >= 0){
            fu[0] = u32(v0);
            fu[21] = bozo::ps2f::fromInt(fu[0]);
        }else{
            v1 = sx32(u32(v0) >> 1);
            v0 = v0 & 1;
            v1 = v1 | v0;
            fu[0] = u32(v1);
            fu[21] = bozo::ps2f::fromInt(fu[0]);
            fu[21] = bozo::fadd(ctx, fu[21], fu[21]);
        }
        goto L_3c0700;
    L_3c0260:;
        v0 = 0x4f000000;
        fu[0] = u32(v0);
        bozo::fcompare(ctx, bozo::ps2f::le(fu[0], fu[21]));
        if(!(bozo::fcond(ctx))){
            fu[21] = bozo::ps2f::toInt(fu[21]);
            a0 = sx32(fu[21]);
            v0 = 0x4f000000;
        }else{
            fu[21] = bozo::fsub(ctx, fu[21], fu[0]);
            v0 = 0xffffffff80000000ull;
            fu[21] = bozo::ps2f::toInt(fu[21]);
            a0 = sx32(fu[21]);
            a0 = a0 | v0;
            v0 = 0x4f000000;
        }
        fu[0] = u32(v0);
        bozo::fcompare(ctx, bozo::ps2f::le(fu[0], fu[20]));
        if(!(bozo::fcond(ctx))){
            fu[20] = bozo::ps2f::toInt(fu[20]);
            v1 = sx32(fu[20]);
            v0 = a0 ^ v1;
        }else{
            fu[20] = bozo::fsub(ctx, fu[20], fu[0]);
            v0 = 0xffffffff80000000ull;
            fu[20] = bozo::ps2f::toInt(fu[20]);
            v1 = sx32(fu[20]);
            v1 = v1 | v0;
            v0 = a0 ^ v1;
        }
        if(s64(v0) >= 0){
            fu[0] = u32(v0);
            fu[21] = bozo::ps2f::fromInt(fu[0]);
        }else{
            v1 = sx32(u32(v0) >> 1);
            v0 = v0 & 1;
            v1 = v1 | v0;
            fu[0] = u32(v1);
            fu[21] = bozo::ps2f::fromInt(fu[0]);
            fu[21] = bozo::fadd(ctx, fu[21], fu[21]);
        }
        goto L_3c0700;
    L_3c0320:;
        v0 = 0x4f000000;
        fu[0] = u32(v0);
        bozo::fcompare(ctx, bozo::ps2f::le(fu[0], fu[21]));
        a0 = 0;
        if(!(bozo::fcond(ctx))){
            fu[21] = bozo::ps2f::toInt(fu[21]);
            v1 = sx32(fu[21]);
        }else{
            fu[21] = bozo::fsub(ctx, fu[21], fu[0]);
            v0 = 0xffffffff80000000ull;
            fu[21] = bozo::ps2f::toInt(fu[21]);
            v1 = sx32(fu[21]);
            v1 = v1 | v0;
        }
        if(v1 != 0){
            v0 = 0x4f000000;
            fu[0] = u32(v0);
            bozo::fcompare(ctx, bozo::ps2f::le(fu[0], fu[20]));
            if(!(bozo::fcond(ctx))){
                fu[20] = bozo::ps2f::toInt(fu[20]);
                v1 = sx32(fu[20]);
            }else{
                fu[20] = bozo::fsub(ctx, fu[20], fu[0]);
                v0 = 0xffffffff80000000ull;
                fu[20] = bozo::ps2f::toInt(fu[20]);
                v1 = sx32(fu[20]);
                v1 = v1 | v0;
            }
            if(v1 == 0) goto L_3c03b8;
            a0 = 1;
        }
    L_3c03b8:;
        v0 = a0 & 0xff;
        v1 = sx32(u32(v0) >> 1);
        if(s64(v0) >= 0){
            fu[0] = u32(v0);
            fu[21] = bozo::ps2f::fromInt(fu[0]);
            goto L_3c03ec;
            v1 = sx32(u32(v0) >> 1);
        }
        v0 = v0 & 1;
        v1 = v1 | v0;
        fu[0] = u32(v1);
        fu[21] = bozo::ps2f::fromInt(fu[0]);
        fu[21] = bozo::fadd(ctx, fu[21], fu[21]);
    L_3c03ec:;
        goto L_3c0700;
    L_3c03f8:;
        v0 = 0x4f000000;
        fu[0] = u32(v0);
        bozo::fcompare(ctx, bozo::ps2f::le(fu[0], fu[21]));
        a0 = 1;
        if(!(bozo::fcond(ctx))){
            fu[21] = bozo::ps2f::toInt(fu[21]);
            v1 = sx32(fu[21]);
        }else{
            fu[21] = bozo::fsub(ctx, fu[21], fu[0]);
            v0 = 0xffffffff80000000ull;
            fu[21] = bozo::ps2f::toInt(fu[21]);
            v1 = sx32(fu[21]);
            v1 = v1 | v0;
        }
        if(v1 == 0){
            v0 = 0x4f000000;
            fu[0] = u32(v0);
            bozo::fcompare(ctx, bozo::ps2f::le(fu[0], fu[20]));
            if(!(bozo::fcond(ctx))){
                fu[20] = bozo::ps2f::toInt(fu[20]);
                v1 = sx32(fu[20]);
            }else{
                fu[20] = bozo::fsub(ctx, fu[20], fu[0]);
                v0 = 0xffffffff80000000ull;
                fu[20] = bozo::ps2f::toInt(fu[20]);
                v1 = sx32(fu[20]);
                v1 = v1 | v0;
            }
            if(v1 != 0) goto L_3c0490;
            a0 = 0;
        }
    L_3c0490:;
        v0 = a0 & 0xff;
        v1 = sx32(u32(v0) >> 1);
        if(s64(v0) >= 0){
            fu[0] = u32(v0);
            fu[21] = bozo::ps2f::fromInt(fu[0]);
            goto L_3c04c4;
            v1 = sx32(u32(v0) >> 1);
        }
        v0 = v0 & 1;
        v1 = v1 | v0;
        fu[0] = u32(v1);
        fu[21] = bozo::ps2f::fromInt(fu[0]);
        fu[21] = bozo::fadd(ctx, fu[21], fu[21]);
    L_3c04c4:;
        goto L_3c0700;
    L_3c04d0:;
        v0 = 0x4f000000;
        fu[0] = u32(v0);
        bozo::fcompare(ctx, bozo::ps2f::le(fu[0], fu[21]));
        if(!(bozo::fcond(ctx))){
            fu[21] = bozo::ps2f::toInt(fu[21]);
            v1 = sx32(fu[21]);
            v0 = 0 < v1 ? 1 : 0;
        }else{
            fu[21] = bozo::fsub(ctx, fu[21], fu[0]);
            v0 = 0xffffffff80000000ull;
            fu[21] = bozo::ps2f::toInt(fu[21]);
            v1 = sx32(fu[21]);
            v1 = v1 | v0;
            v0 = 0 < v1 ? 1 : 0;
        }
        v0 = v0 ^ 1;
        v0 = v0 & 0xff;
        if(s64(v0) >= 0){
            fu[0] = u32(v0);
            fu[21] = bozo::ps2f::fromInt(fu[0]);
        }else{
            v1 = sx32(u32(v0) >> 1);
            v0 = v0 & 1;
            v1 = v1 | v0;
            fu[0] = u32(v1);
            fu[21] = bozo::ps2f::fromInt(fu[0]);
            fu[21] = bozo::fadd(ctx, fu[21], fu[21]);
        }
        goto L_3c0700;
    L_3c0558:;
        v0 = 0x4f000000;
        fu[0] = u32(v0);
        bozo::fcompare(ctx, bozo::ps2f::le(fu[0], fu[21]));
        if(!(bozo::fcond(ctx))){
            fu[21] = bozo::ps2f::toInt(fu[21]);
            v1 = sx32(fu[21]);
            v0 = ~(v1 | 0);
        }else{
            fu[21] = bozo::fsub(ctx, fu[21], fu[0]);
            v0 = 0xffffffff80000000ull;
            fu[21] = bozo::ps2f::toInt(fu[21]);
            v1 = sx32(fu[21]);
            v1 = v1 | v0;
            v0 = ~(v1 | 0);
        }
        if(s64(v0) >= 0){
            fu[0] = u32(v0);
            fu[21] = bozo::ps2f::fromInt(fu[0]);
        }else{
            v1 = sx32(u32(v0) >> 1);
            v0 = v0 & 1;
            v1 = v1 | v0;
            fu[0] = u32(v1);
            fu[21] = bozo::ps2f::fromInt(fu[0]);
            fu[21] = bozo::fadd(ctx, fu[21], fu[21]);
        }
        goto L_3c0700;
    L_3c05d8:;
        fu[21] = bozo::fsqrt(ctx, fu[21]);
        goto L_3c0700;
    L_3c05e8:;
        a2 = lw(u32(sp) + 0x6c);
        a0 = s3;
        a1 = s0;
        if(call.guest(0x3ed500,0x3c05f8))return;   // Script::setVariable
    L_3c05f8:;
        v0 = 1;
        goto L_3c07b8;
    L_3c0600:;
        v1 = 0x3f800000;
        fu[0] = u32(v1);
        v0 = s1 & 1;
        fu[21] = bozo::fadd(ctx, fu[21], fu[0]);
        if(v0 != 0){
            v0 = lw(u32(sp) + 0x6c);
            sw(u32(v0), fu[21]);
        }else{
            v0 = 0x4f000000;
            fu[0] = u32(v0);
            bozo::fcompare(ctx, bozo::ps2f::le(fu[0], fu[21]));
            if(!(bozo::fcond(ctx))){
                fu[21] = bozo::ps2f::toInt(fu[21]);
                v1 = sx32(fu[21]);
                sw(u32(sp) + 0x6c, u32(v1));
            }else{
                fu[21] = bozo::fsub(ctx, fu[21], fu[0]);
                v0 = 0xffffffff80000000ull;
                fu[21] = bozo::ps2f::toInt(fu[21]);
                v1 = sx32(fu[21]);
                v1 = v1 | v0;
                sw(u32(sp) + 0x6c, u32(v1));
            }
        }
        a2 = lw(u32(sp) + 0x6c);
        a0 = s3;
        a1 = s0;
        if(call.guest(0x3ed500,0x3c0678))return;   // Script::setVariable
    L_3c0678:;
        v0 = 1;
        goto L_3c07b8;
    L_3c0680:;
        v1 = 0x3f800000;
        fu[0] = u32(v1);
        v0 = s1 & 1;
        fu[21] = bozo::fsub(ctx, fu[21], fu[0]);
        if(v0 != 0){
            v0 = lw(u32(sp) + 0x6c);
            sw(u32(v0), fu[21]);
        }else{
            v0 = 0x4f000000;
            fu[0] = u32(v0);
            bozo::fcompare(ctx, bozo::ps2f::le(fu[0], fu[21]));
            if(!(bozo::fcond(ctx))){
                fu[21] = bozo::ps2f::toInt(fu[21]);
                v1 = sx32(fu[21]);
                sw(u32(sp) + 0x6c, u32(v1));
            }else{
                fu[21] = bozo::fsub(ctx, fu[21], fu[0]);
                v0 = 0xffffffff80000000ull;
                fu[21] = bozo::ps2f::toInt(fu[21]);
                v1 = sx32(fu[21]);
                v1 = v1 | v0;
                sw(u32(sp) + 0x6c, u32(v1));
            }
        }
        a2 = lw(u32(sp) + 0x6c);
        a0 = s3;
        a1 = s0;
        if(call.guest(0x3ed500,0x3c06f8))return;   // Script::setVariable
    L_3c06f8:;
        v0 = 1;
        goto L_3c07b8;
    }
L_3c0700:;
    v1 = lw(u32(s3) + 0x1c);
    v0 = s1 & 1;
    v1 = sx32(u32(v1) + 1);
    sw(u32(s3) + 0x1c, u32(v1));
    if(v0 != 0){
        v1 = lw(u32(s3) + 0x1c);
        v0 = 0x100;
        v0 = sx32(u32(v0) - u32(v1));
        v0 = sx32(u32(v0) << 2);
        v0 = sx32(u32(s3) + u32(v0));
        sw(u32(v0) + 0x20, fu[21]);
    }else{
        v0 = 0x4f000000;
        fu[0] = u32(v0);
        bozo::fcompare(ctx, bozo::ps2f::le(fu[0], fu[21]));
        if(!(bozo::fcond(ctx))){
            fu[21] = bozo::ps2f::toInt(fu[21]);
            a0 = sx32(fu[21]);
            v1 = lw(u32(s3) + 0x1c);
        }else{
            fu[21] = bozo::fsub(ctx, fu[21], fu[0]);
            v0 = 0xffffffff80000000ull;
            fu[21] = bozo::ps2f::toInt(fu[21]);
            a0 = sx32(fu[21]);
            a0 = a0 | v0;
            v1 = lw(u32(s3) + 0x1c);
        }
        v0 = 0x100;
        v0 = sx32(u32(v0) - u32(v1));
        v0 = sx32(u32(v0) << 2);
        v0 = sx32(u32(v0) + u32(s3));
        sw(u32(v0) + 0x20, u32(a0));
    }
    a0 = lw(u32(s3) + 0x1c);
    v0 = 0x40000000;
    v1 = 0x100;
    a1 = s1 | v0;
    v0 = 1;
    a0 = sx32(u32(a0) + 1);
    sw(u32(s3) + 0x1c, u32(a0));
    a0 = lw(u32(s3) + 0x1c);
    v1 = sx32(u32(v1) - u32(a0));
    v1 = sx32(u32(v1) << 2);
    v1 = sx32(u32(v1) + u32(s3));
    sw(u32(v1) + 0x20, u32(a1));
L_3c07b8:;
    ra = ld(u32(sp) + 0x50);
    call.load128(u32(sp) + 0x40, 19);
    fu[21] = lwu(u32(sp) + 4);
    call.load128(u32(sp) + 0x30, 18);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x20, 17);
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0x70);
    return;
}

// mod003::fn_3c07e0 (mod003 3c07e0): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3c07e0,"mod003::fn_3c07e0",leaf,v0,0x8c83001cu)
{
    VP2S_LIFTED_NAMES;
    v1 = lw(u32(a0) + 0x1c);
    a3 = 0x100;
    a1 = 0x40000000;
    v0 = 1;
    v1 = sx32(u32(v1) + 1);
    sw(u32(a0) + 0x1c, u32(v1));
    a2 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a2) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    v1 = lw(u32(a0) + 0x1c);
    a2 = lw(u32(a2));
    v1 = sx32(u32(a3) - u32(v1));
    v1 = sx32(u32(v1) << 2);
    v1 = sx32(u32(v1) + u32(a0));
    sw(u32(v1) + 0x20, u32(a2));
    v1 = lw(u32(a0) + 0x1c);
    v1 = sx32(u32(v1) + 1);
    sw(u32(a0) + 0x1c, u32(v1));
    a2 = lw(u32(a0) + 0x604);
    v1 = lw(u32(a0) + 0x1c);
    a2 = lw(u32(a2));
    v1 = sx32(u32(a3) - u32(v1));
    v1 = sx32(u32(v1) << 2);
    v1 = sx32(u32(v1) + u32(a0));
    a0 = a2 | a1;
    sw(u32(v1) + 0x20, u32(a0));
    return;
}

// mod003::fn_3c0850 (mod003 3c0850): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3c0850,"mod003::fn_3c0850",leaf,v0,0x8c83001cu)
{
    VP2S_LIFTED_NAMES;
    v1 = lw(u32(a0) + 0x1c);
    a2 = 0x100;
    v0 = 1;
    v1 = sx32(u32(v1) + 1);
    sw(u32(a0) + 0x1c, u32(v1));
    a1 = lw(u32(a0) + 0x604);
    v1 = sx32(u32(a1) + 4);
    sw(u32(a0) + 0x604, u32(v1));
    v1 = lw(u32(a0) + 0x1c);
    a1 = lw(u32(a1));
    v1 = sx32(u32(a2) - u32(v1));
    v1 = sx32(u32(v1) << 2);
    v1 = sx32(u32(v1) + u32(a0));
    sw(u32(v1) + 0x20, u32(a1));
    v1 = lw(u32(a0) + 0x1c);
    v1 = sx32(u32(v1) + 1);
    sw(u32(a0) + 0x1c, u32(v1));
    a1 = lw(u32(a0) + 0x604);
    v1 = lw(u32(a0) + 0x1c);
    a1 = lw(u32(a1));
    v1 = sx32(u32(a2) - u32(v1));
    v1 = sx32(u32(v1) << 2);
    v1 = sx32(u32(v1) + u32(a0));
    sw(u32(v1) + 0x20, u32(a1));
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3c08c0[]={
    {0x3c0930,0x3ed190},
    {0x3c094c,0x3ed190},
};
}
// mod003::fn_3c08c0 (mod003 3c08c0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3c08c0,"mod003::fn_3c08c0",0x27bdfff0u,kSites_3c08c0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3c08c0:break;
    case 0x3c0930:goto L_3c0930;
    case 0x3c094c:goto L_3c094c;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    v1 = sx32(u32(a1) + 1);
    sd(u32(sp), ra);
    a1 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(a1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    v0 = lw(u32(a1));
    a1 = lw(u32(a0) + 0x604);
    a2 = sx32(u32(v0) << 8);
    v0 = sx32(u32(a1) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    a3 = lw(u32(a0) + 0x604);
    a1 = lw(u32(a1));
    v0 = sx32(u32(a3) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    t0 = lw(u32(a3));
    v0 = lw(u32(a0) + 0x18);
    a3 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(v0) + u32(v1));
    a3 = lw(u32(a3));
    sw(u32(a0) + 0x18, u32(v0));
    v0 = lw(u32(a0) + 0x424);
    t0 = sx32(u32(t0) << 8);
    if(v0 != 0){
        a3 = 0;
        if(a1 == 0) goto L_3c0950;
        if(call.guest(0x3ed190,0x3c0930))return;
    L_3c0930:;
    }else{
        a1 = a3;
        if(a3 == 0) goto L_3c0950;
        a2 = t0;
        a3 = 0;
        if(call.guest(0x3ed190,0x3c094c))return;
    L_3c094c:;
    }
L_3c0950:;
    ra = ld(u32(sp));
    v0 = 0;
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3c0960[]={
    {0x3c099c,0x3ed190},
};
}
// mod003::fn_3c0960 (mod003 3c0960): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3c0960,"mod003::fn_3c0960",0x27bdfff0u,kSites_3c0960)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3c0960:break;
    case 0x3c099c:goto L_3c099c;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    v1 = sx32(u32(a1) + 1);
    sd(u32(sp), ra);
    a3 = 0;
    a2 = lw(u32(a0) + 0x604);
    v0 = sx32(u32(a2) + 4);
    sw(u32(a0) + 0x604, u32(v0));
    a1 = lw(u32(a0) + 0x604);
    v0 = lw(u32(a0) + 0x18);
    a2 = lw(u32(a2));
    a1 = lw(u32(a1));
    v0 = sx32(u32(v0) + u32(v1));
    a2 = sx32(u32(a2) << 8);
    sw(u32(a0) + 0x18, u32(v0));
    if(call.guest(0x3ed190,0x3c099c))return;
L_3c099c:;
    ra = ld(u32(sp));
    v0 = 0;
    sp = sx32(u32(sp) + 0x10);
    return;
}

// mod003::fn_3c09b0 (mod003 3c09b0): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3c09b0,"mod003::fn_3c09b0",leaf,v0,0x8c830604u)
{
    VP2S_LIFTED_NAMES;
    v1 = lw(u32(a0) + 0x604);
    v0 = 0;
    v1 = lw(u32(v1));
    sw(u32(a0) + 0x18, u32(v1));
    return;
}

// mod003::fn_3c09d0 (mod003 3c09d0): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3c09d0,"mod003::fn_3c09d0",leaf,v0,0x8c820424u)
{
    VP2S_LIFTED_NAMES;
    v0 = lw(u32(a0) + 0x424);
    { const bool c = v0 == 0; if (c) { call.runOn(0x3c09f0); return; } }
    v1 = lw(u32(a0) + 0x604);
    v0 = 0;
    v1 = lw(u32(v1));
    sw(u32(a0) + 0x18, u32(v1)); call.runOn(0x3c09f8); return;
    call.runOn(0x3c09f0);
}

namespace {
constexpr vp2s::decomp::Site kSites_3c0a00[]={
    {0x3c0ac0,0x384890,true},
    {0x3c0ad8,0},
    {0x3c0af4,0},
};
}
// mod003::fn_3c0a00 (mod003 3c0a00): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3c0a00,"mod003::fn_3c0a00",0x27bdfff0u,kSites_3c0a00)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3c0a00:break;
    case 0x3c0ac0:goto L_3c0ac0;
    case 0x3c0ad8:goto L_3c0ad8;
    case 0x3c0af4:goto L_3c0af4;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    a2 = sx32(u32(a0) + 0x420);
    sd(u32(sp), ra);
    a3 = 0x100;
    t0 = lw(u32(a0) + 0x1c);
    a1 = 3;
    v0 = lw(u32(a0) + 0x420);
    t0 = sx32(u32(t0) << 2);
    a2 = sx32(u32(a2) - u32(t0));
    v1 = v0 & 0xff;
    fu[0] = lwu(u32(a2));
    sw(u32(a0) + 0x14, fu[0]);
    a2 = lw(u32(a0) + 0x1c);
    a2 = sx32(u32(a2) - 1);
    sw(u32(a0) + 0x1c, u32(a2));
    a2 = lw(u32(a0) + 0x1c);
    a2 = sx32(u32(a3) - u32(a2));
    a2 = sx32(u32(a2) << 2);
    a2 = sx32(u32(a2) + u32(a0));
    a2 = lw(u32(a2) + 0x20);
    sw(u32(a0) + 0x420, u32(a2));
    a2 = lw(u32(a0) + 0x1c);
    a2 = sx32(u32(a2) - 1);
    sw(u32(a0) + 0x1c, u32(a2));
    a2 = lw(u32(a0) + 0x1c);
    a2 = sx32(u32(a3) - u32(a2));
    a2 = sx32(u32(a2) << 2);
    a2 = sx32(u32(a2) + u32(a0));
    a2 = lw(u32(a2) + 0x20);
    sw(u32(a0) + 0x18, u32(a2));
    a2 = lw(u32(a0) + 0x1c);
    a2 = sx32(u32(a2) - 1);
    sw(u32(a0) + 0x1c, u32(a2));
    if(v1 == a1){
        v1 = lbu(u32(a0) + 0x420);
        if(v1 == a1) goto L_3c0af8;
        v1 = lw(u32(a0) + 0x680);
        v0 = sx32(u32(v0) >> 16);
        a1 = v0 & 0xffff;
        at = 0x490000;
        v0 = -2;
        v0 = v1 & v0;
        sw(u32(a0) + 0x680, u32(v0));
        v0 = lw(0x48e048);   // the field manager
        a0 = lw(u32(v0) + 4);
        a2 = 2;
        if(call.direct(0x384890,0x3c0ac0))return;
    L_3c0ac0:;
        if(v0 != 0){
            t9 = lw(u32(v0));
            t9 = lw(u32(t9) + 0x78);
            a0 = v0;
            if(call.guest(u32(t9),0x3c0ad8))return;
        }
    L_3c0ad8:;
        at = 0x490000;
        v0 = lw(0x48e048);   // the field manager
        a0 = lw(u32(v0) + 0x18);
        t9 = lw(u32(a0));
        t9 = lw(u32(t9) + 0x78);
        if(call.guest(u32(t9),0x3c0af4))return;
    L_3c0af4:;
    }
L_3c0af8:;
    ra = ld(u32(sp));
    v0 = 0;
    sp = sx32(u32(sp) + 0x10);
    return;
}

// mod003::fn_3c0b40 (mod003 3c0b40): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3c0b40,"mod003::fn_3c0b40",leaf,v0,0x8c820604u)
{
    VP2S_LIFTED_NAMES;
    v0 = lw(u32(a0) + 0x604);
    v0 = lw(u32(v0));
    { const bool c = s64(v0) < 0; v1 = sx32(u32(v0) >> 1); if (c) { call.runOn(0x3c0b5c); return; } }
    fu[0] = u32(v0);
    fu[0] = bozo::ps2f::fromInt(fu[0]); call.runOn(0x3c0b74); return;
    call.runOn(0x3c0b5c);
}

// mod003::fn_3c0b80 (mod003 3c0b80): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3c0b80,"mod003::fn_3c0b80",leaf,v0,0x9087068eu)
{
    VP2S_LIFTED_NAMES;
    a3 = lbu(u32(a0) + 0x68e);
    a1 = -2;
    a2 = 1;
    v1 = 0x3f800000;
    v0 = 0;
    a1 = a3 & a1;
    a1 = a1 | a2;
    sb(u32(a0) + 0x68e, u32(a1));
    sw(u32(a0) + 0x14, u32(v1));
    return;
}

// mod003::fn_3c0be0 (mod003 3c0be0): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3c0be0,"mod003::fn_3c0be0",leaf,v0,0x03e00008u)
{
    VP2S_LIFTED_NAMES;
    v0 = 1;
    return;
}

// mod003::fn_3c0bf0 (mod003 3c0bf0): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3c0bf0,"mod003::fn_3c0bf0",leaf,v0,0x03e00008u)
{
    VP2S_LIFTED_NAMES;
    v0 = 1;
    return;
}

// mod003::fn_3c0c00 (mod003 3c0c00): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3c0c00,"mod003::fn_3c0c00",leaf,v0,0x03e00008u)
{
    VP2S_LIFTED_NAMES;
    v0 = 1;
    return;
}

// mod003::fn_3c0c10 (mod003 3c0c10): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3c0c10,"mod003::fn_3c0c10",leaf,v0,0x10a00003u)
{
    VP2S_LIFTED_NAMES;
    { const bool c = a1 == 0; a2 = 0; if (c) { call.runOn(0x3c0c20); return; } }
    v0 = lw(u32(a0) + 0x604);
    a2 = lw(u32(v0));
    call.runOn(0x3c0c20);
}

namespace {
constexpr vp2s::decomp::Site kSites_3c0d50[]={
    {0x3c0d90,0x100c90},
    {0x3c0da0,0x100ab0},
    {0x3c0db0,0x42ef10,true},
    {0x3c0dbc,0x100c90},
    {0x3c0df0,0},
    {0x3c0e38,0x42ee70,true},
};
}
// mod003::fn_3c0d50 (mod003 3c0d50): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3c0d50,"mod003::fn_3c0d50",0x27bdffc0u,kSites_3c0d50)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3c0d50:break;
    case 0x3c0d90:goto L_3c0d90;
    case 0x3c0da0:goto L_3c0da0;
    case 0x3c0db0:goto L_3c0db0;
    case 0x3c0dbc:goto L_3c0dbc;
    case 0x3c0df0:goto L_3c0df0;
    case 0x3c0e38:goto L_3c0e38;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x40);
    sd(u32(sp) + 0x30, ra);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    s1 = a0;
    v0 = lw(u32(a0) + 0x678);
    s0 = a1;
    if(v0 != 0){
        v0 = 1;
    }else{
        at = 0x490000;
        v0 = lw(0x48e048);   // the field manager
        a0 = lw(u32(v0) + 0x78);
        if(call.guest(0x100c90,0x3c0d90))return;
    L_3c0d90:;
        s2 = v0;
        a0 = 0x40;
        a1 = 0;
        if(call.guest(0x100ab0,0x3c0da0))return;   // operator new
    L_3c0da0:;
        a0 = v0;
        if(v0 != 0){
            if(call.direct(0x42ef10,0x3c0db0))return;
        }
    L_3c0db0:;
        sw(u32(s1) + 0x678, u32(v0));
        a0 = s2;
        if(call.guest(0x100c90,0x3c0dbc))return;
    L_3c0dbc:;
        a1 = lw(u32(s1) + 0x678);
        v1 = 0x3f800000;
        if(a1 == 0){
            v0 = 1;
            sw(u32(s1) + 0x14, u32(v1));
            goto L_3c0e48;
        }
        at = 0x360000;
        a0 = lw(0x35dde8);   // the scene table
        t9 = lw(u32(a0) + 0x10);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3c0df0))return;
    L_3c0df0:;
        v1 = lw(u32(s1) + 0x604);
        at = s0 < 3 ? 1 : 0;
        v0 = sx32(u32(v1) + 4);
        sw(u32(s1) + 0x604, u32(v0));
        a1 = lw(u32(v1));
        v1 = lw(u32(s1) + 0x604);
        v0 = sx32(u32(v1) + 4);
        sw(u32(s1) + 0x604, u32(v0));
        a2 = lw(u32(v1));
        a3 = 0;
        if(at == 0){
            v1 = lw(u32(s1) + 0x604);
            v0 = sx32(u32(v1) + 4);
            sw(u32(s1) + 0x604, u32(v0));
            a3 = lw(u32(v1));
        }
        a0 = lw(u32(s1) + 0x678);
        if(call.direct(0x42ee70,0x3c0e38))return;
    L_3c0e38:;
        v1 = 0x40000000;
        v0 = 1;
        sw(u32(s1) + 0x14, u32(v1));
    }
L_3c0e48:;
    ra = ld(u32(sp) + 0x30);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x40);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3c1ad0[]={
    {0x3c1b18,0x3ee110},
    {0x3c1b48,0x2bff10},
    {0x3c1b58,0x43b270,true},
    {0x3c1c2c,0},
};
}
// mod003::fn_3c1ad0 (mod003 3c1ad0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3c1ad0,"mod003::fn_3c1ad0",0x27bdffd0u,kSites_3c1ad0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3c1ad0:break;
    case 0x3c1b18:goto L_3c1b18;
    case 0x3c1b48:goto L_3c1b48;
    case 0x3c1b58:goto L_3c1b58;
    case 0x3c1c2c:goto L_3c1c2c;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    at = 0x490000;
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    v0 = lw(0x48e048);   // the field manager
    v1 = lw(u32(v0) + 0x94);
    v0 = v1 & 3;
    if(s64(v1) < 0){
        if(v0 == 0) goto L_3c1b00;
        v0 = sx32(u32(v0) - 4);
    }
L_3c1b00:;
    if(v0 != 0){
        v0 = 1;
    }else{
        if(call.guest(0x3ee110,0x3c1b18))return;
    L_3c1b18:;
        s1 = v0;
        if(s1 != 0){
            v0 = lw(u32(s1) + 0x18);
            v0 = v0 & 8;
            if(v0 != 0) goto L_3c1b40;
        }
        v0 = 1;
        goto L_3c1c38;
    L_3c1b40:;
        a0 = 0xd0;
        if(call.guest(0x2bff10,0x3c1b48))return;
    L_3c1b48:;
        s0 = v0;
        if(v0 != 0){
            a0 = s0;
            if(call.direct(0x43b270,0x3c1b58))return;
        L_3c1b58:;
            v0 = 0x160000;
            v1 = 0x160000;
            v0 = 0x15c2e0;
            a0 = -17;
            sw(u32(s0), u32(v0));
            a1 = 0x10;
            a2 = lbu(u32(s0) + 0x20);
            v1 = 0x15e870;
            v0 = 14;
            a0 = a2 & a0;
            a0 = a0 | a1;
            sb(u32(s0) + 0x20, u32(a0));
            sw(u32(s0), u32(v1));
            sw(u32(s0) + 0x14, u32(v0));
            sw(u32(s0) + 0xc0, 0);
        }
        if(s0 != 0){
            call.load128(u32(s1) + 0xa0, 12);
            v0 = 0x3c750000;
            a3 = 0x3c75c28f;
            v1 = 0x18800000;
            a1 = 0x40000000;
            a2 = 0x40800000;
            t3 = 0x41f00000;
            t2 = 0x42200000;
            t1 = 0xffffffffc2700000ull;
            t0 = 0x3f800000;
            a0 = 0xffffffffc2c80000ull;
            v1 = 0x18808080;
            call.save128(u32(s0) + 0x70, 12);
            v0 = 1;
            sw(u32(s0) + 0x90, u32(a1));
            at = 0x490000;
            sw(u32(s0) + 0x94, u32(a2));
            a1 = s0;
            sw(u32(s0) + 0x98, u32(t3));
            a2 = -1;
            sw(u32(s0) + 0x9c, u32(t3));
            sw(u32(s0) + 0xa0, u32(t2));
            sw(u32(s0) + 0xa4, u32(t1));
            sw(u32(s0) + 0xa8, u32(t0));
            sw(u32(s0) + 0xac, u32(a3));
            sw(u32(s0) + 0xb0, u32(a0));
            sw(u32(s0) + 0xb4, 0);
            sw(u32(s0) + 0xb8, u32(v1));
            sw(u32(s0) + 0xbc, u32(v0));
            v0 = lw(0x48e048);   // the field manager
            v0 = lw(u32(v0) + 0x44);
            t9 = lw(u32(v0) + 0x24);
            t9 = lw(u32(t9) + 0x24);
            a0 = sx32(u32(v0) + 0x14);
            if(call.guest(u32(t9),0x3c1c2c))return;
        L_3c1c2c:;
        }
        v0 = 1;
    }
L_3c1c38:;
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

// mod003::fn_3c1c50 (mod003 3c1c50): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3c1c50,"mod003::fn_3c1c50",leaf,v0,0x8c830428u)
{
    VP2S_LIFTED_NAMES;
    v1 = lw(u32(a0) + 0x428);
    at = 0x490000;
    v0 = 1;
    sb(0x48c578, u32(v1));
    return;
}

// mod003::fn_3c2120 (mod003 3c2120): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3c2120,"mod003::fn_3c2120",leaf,v0,0x3c010049u)
{
    VP2S_LIFTED_NAMES;
    at = 0x490000;
    v0 = 1;
    v1 = lw(0x48e04c);   // the pad state
    v1 = lbu(u32(v1) + 2);
    v1 = v1 << 59;
    v1 = v1 >> 62;
    v1 = v1 & 0xff;
    sw(u32(a0) + 0x424, u32(v1));
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3c3d40[]={
    {0x3c3dd0,0x410df0,true},
    {0x3c3e18,0x411670,true},
};
}
// mod003::fn_3c3d40 (mod003 3c3d40): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3c3d40,"mod003::fn_3c3d40",0x27bdff70u,kSites_3c3d40)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3c3d40:break;
    case 0x3c3dd0:goto L_3c3dd0;
    case 0x3c3e18:goto L_3c3e18;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x90);
    at = 0x490000;
    sd(u32(sp) + 0x10, ra);
    v1 = 0x41200000;
    call.save128(u32(sp), 16);
    v0 = 0x3f800000;
    a0 = lw(0x48e048);   // the field manager
    s0 = lw(u32(a0) + 0x18);
    sw(u32(sp) + 0x88, u32(v1));
    v1 = sx32(u32(s0) + 0xb0);
    sw(u32(sp) + 0x8c, u32(v0));
    sw(u32(sp) + 0x80, 0);
    sw(u32(sp) + 0x84, 0);
    if (!call.native(0x3c3d74)) { call.loadQuad(u32(v1), &ctx->vu0_vf[5]); }
    if (!call.native(0x3c3d7c)) { ctx->pc = 0x3c3d7c; bozo_vu0_callms(rdram, ctx, rt, 0x720); }
    v0 = 0x3f800000;
    fu[1] = 0;
    fu[0] = u32(v0);
    sw(u32(sp) + 0x70, fu[1]);
    sw(u32(sp) + 0x7c, fu[0]);
    fu[1] = 0;
    fu[0] = 0;
    sw(u32(sp) + 0x74, fu[1]);
    sw(u32(sp) + 0x78, fu[0]);
    if (!call.native(0x3c3dac)) { t1 = ctx->vi[0] & 0xFFFFu; }
    v0 = sx32(u32(sp) + 0x40);
    if (!call.native(0x3c3db4)) { call.storeQuad(u32(v0), &ctx->vu0_vf[8]); }
    if (!call.native(0x3c3db8)) { call.storeQuad(u32(v0) + 0x10, &ctx->vu0_vf[9]); }
    if (!call.native(0x3c3dbc)) { call.storeQuad(u32(v0) + 0x20, &ctx->vu0_vf[10]); }
    a0 = sx32(u32(sp) + 0x40);
    a1 = sx32(u32(sp) + 0x80);
    a2 = sx32(u32(sp) + 0x80);
    if(call.direct(0x410df0,0x3c3dd0))return;
L_3c3dd0:;
    fu[3] = lwu(u32(sp) + 0x80);
    a0 = s0;
    fu[2] = lwu(u32(s0) + 0xa0);
    a1 = sx32(u32(sp) + 0x80);
    fu[1] = lwu(u32(sp) + 0x84);
    fu[0] = lwu(u32(sp) + 0x88);
    fu[2] = bozo::fadd(ctx, fu[3], fu[2]);
    sw(u32(sp) + 0x80, fu[2]);
    fu[2] = lwu(u32(s0) + 0xa4);
    fu[1] = bozo::fadd(ctx, fu[1], fu[2]);
    sw(u32(sp) + 0x84, fu[1]);
    fu[1] = lwu(u32(s0) + 0xa8);
    fu[0] = bozo::fadd(ctx, fu[0], fu[1]);
    sw(u32(sp) + 0x88, fu[0]);
    call.load128(u32(sp) + 0x80, 2);
    call.save128(u32(sp) + 0x20, 2);
    call.save128(u32(sp) + 0x30, 2);
    if(call.direct(0x411670,0x3c3e18))return;
L_3c3e18:;
    ra = ld(u32(sp) + 0x10);
    v0 = 1;
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x90);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3c3e30[]={
    {0x3c3e5c,0x46e760},
    {0x3c3e78,0x3ee110},
    {0x3c3f00,0x46e760},
};
}
// mod003::fn_3c3e30 (mod003 3c3e30): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3c3e30,"mod003::fn_3c3e30",0x27bdffc0u,kSites_3c3e30)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3c3e30:break;
    case 0x3c3e5c:goto L_3c3e5c;
    case 0x3c3e78:goto L_3c3e78;
    case 0x3c3f00:goto L_3c3f00;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x40);
    at = 0x490000;
    sd(u32(sp) + 0x30, ra);
    call.save128(u32(sp) + 0x20, 17);
    call.save128(u32(sp) + 0x10, 16);
    s1 = a0;
    sw(u32(sp), fu[20]);
    v0 = lw(0x48e048);   // the field manager
    a0 = lw(u32(v0) + 0x70);
    a1 = 14;
    if(call.guest(0x46e760,0x3c3e5c))return;
L_3c3e5c:;
    if(v0 != 0){
        v0 = 1;
    }else{
        a0 = s1;
        if(call.guest(0x3ee110,0x3c3e78))return;
    L_3c3e78:;
        s0 = v0;
        if(s0 != 0){
            v1 = lw(u32(s0) + 0x18);
            v0 = v1 & 8;
            if(v0 != 0) goto L_3c3ea0;
        }
        v0 = 1;
        goto L_3c3f68;
    L_3c3ea0:;
        v0 = lw(u32(s0) + 0x2bc);
        v0 = v0 & 0x102;
        v0 = 0 < v0 ? 1 : 0;
        {const bool c=v0 == 0; v0 = 1;
            if(!c){
                goto L_3c3f68;
            }
        }
        v0 = v1 & 0x10;
        if(v0 != 0){
            v0 = lbu(u32(s0) + 0x915);
            v0 = v0 << 62;
            v0 = v0 >> 63;
            {const bool c=v0 == 0; v0 = 1; if(c){goto L_3c3ee8;}}
            goto L_3c3f68;
        }
    L_3c3ee8:;
        at = 0x490000;
        v0 = lw(0x48e048);   // the field manager
        fu[20] = lwu(u32(s1) + 0x428);
        a0 = lw(u32(v0) + 0x70);
        a1 = 15;
        if(call.guest(0x46e760,0x3c3f00))return;
    L_3c3f00:;
        if(v0 != 0){
            v0 = 0x3fe00000;
            fu[0] = u32(v0);
            fu[20] = bozo::fmul(ctx, fu[20], fu[0]);
        }
        fu[0] = 0;
        bozo::fcompare(ctx, bozo::ps2f::le(fu[20], fu[0]));
        v0 = sx32(u32(s0) + 0x2d4);
        if(!(bozo::fcond(ctx))){
            fu[0] = lwu(u32(v0));
            bozo::fcompare(ctx, bozo::ps2f::lt(fu[0], fu[20]));
            if(!bozo::fcond(ctx)) goto L_3c3f60;
            sw(u32(v0), fu[20]);
        }else{
            fu[0] = lwu(u32(v0));
            bozo::fcompare(ctx, bozo::ps2f::le(fu[0], fu[20]));
            if(bozo::fcond(ctx)) goto L_3c3f60;
            sw(u32(v0), fu[20]);
        }
    L_3c3f60:;
        v0 = 1;
        sw(u32(s0) + 0x200, fu[20]);
    }
L_3c3f68:;
    ra = ld(u32(sp) + 0x30);
    call.load128(u32(sp) + 0x20, 17);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0x40);
    return;
}

// mod003::fn_3c3f80 (mod003 3c3f80): lifted by tools/vp2_decomp_lift.py
VP2S_ROUTINE(0x3c3f80,"mod003::fn_3c3f80",leaf,v0,0x03e00008u)
{
    VP2S_LIFTED_NAMES;
    v0 = 1;
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3c4380[]={
    {0x3c43a8,0x2bff10},
    {0x3c43b8,0x38ec20,true},
    {0x3c441c,0},
    {0x3c443c,0},
    {0x3c4450,0x3ee110},
    {0x3c446c,0x3c41b0,true},
};
}
// mod003::fn_3c4380 (mod003 3c4380): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3c4380,"mod003::fn_3c4380",0x27bdffc0u,kSites_3c4380)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3c4380:break;
    case 0x3c43a8:goto L_3c43a8;
    case 0x3c43b8:goto L_3c43b8;
    case 0x3c441c:goto L_3c441c;
    case 0x3c443c:goto L_3c443c;
    case 0x3c4450:goto L_3c4450;
    case 0x3c446c:goto L_3c446c;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x40);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    v0 = lw(u32(a0) + 0x440);
    v0 = v0 & 1;
    s1 = a0;
    if(v0 != 0){
        a0 = 0x4c0;
        if(call.guest(0x2bff10,0x3c43a8))return;
    L_3c43a8:;
        s0 = v0;
        if(v0 != 0){
            a0 = s0;
            if(call.direct(0x38ec20,0x3c43b8))return;
        }
    L_3c43b8:;
        if(s0 == 0) goto L_3c4470;
        v0 = lw(u32(s1) + 0x440);
        v0 = v0 & 2;
        at = 0x490000;
        if(v0 != 0){
            v0 = lw(0x48e048);   // the field manager
            v0 = lw(u32(v0) + 0x18);
            call.load128(u32(v0) + 0x810, 2);
            call.save128(u32(sp) + 0x30, 2);
        }else{
            fu[0] = lwu(u32(s1) + 0x428);
            sw(u32(sp) + 0x30, fu[0]);
            fu[0] = lwu(u32(s1) + 0x42c);
            sw(u32(sp) + 0x34, fu[0]);
            fu[0] = lwu(u32(s1) + 0x430);
            sw(u32(sp) + 0x38, fu[0]);
        }
        v0 = 0x3f800000;
        sw(u32(sp) + 0x3c, u32(v0));
        a0 = s0;
        t9 = lw(u32(s0));
        t9 = lw(u32(t9) + 0x48);
        a1 = sx32(u32(sp) + 0x30);
        if(call.guest(u32(t9),0x3c441c))return;
    L_3c441c:;
        at = 0x490000;
        a1 = s0;
        v0 = lw(0x48e048);   // the field manager
        a0 = lw(u32(v0) + 4);
        t9 = lw(u32(a0) + 0x10);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3c443c))return;
    L_3c443c:;
    }else{
        if(call.guest(0x3ee110,0x3c4450))return;
    L_3c4450:;
        a1 = v0;
        a0 = s1;
        v0 = lw(u32(s1) + 0x440);
        v0 = v0 & 4;
        v0 = 0 < v0 ? 1 : 0;
        a2 = v0 ^ 1;
        if(call.direct(0x3c41b0,0x3c446c))return;
    L_3c446c:;
    }
L_3c4470:;
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    v0 = 1;
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x40);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3c4540[]={
    {0x3c455c,0x2bff10},
    {0x3c456c,0x43b270,true},
    {0x3c4748,0},
};
}
// mod003::fn_3c4540 (mod003 3c4540): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3c4540,"mod003::fn_3c4540",0x27bdff80u,kSites_3c4540)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3c4540:break;
    case 0x3c455c:goto L_3c455c;
    case 0x3c456c:goto L_3c456c;
    case 0x3c4748:goto L_3c4748;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x80);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    s1 = a0;
    call.save128(u32(sp), 16);
    a0 = 0xd0;
    if(call.guest(0x2bff10,0x3c455c))return;
L_3c455c:;
    s0 = v0;
    if(v0 != 0){
        a0 = s0;
        if(call.direct(0x43b270,0x3c456c))return;
    L_3c456c:;
        v0 = 0x160000;
        v1 = 0x160000;
        v0 = 0x15c2e0;
        a0 = -17;
        sw(u32(s0), u32(v0));
        a1 = 0x10;
        a2 = lbu(u32(s0) + 0x20);
        v1 = 0x15e870;
        v0 = 14;
        a0 = a2 & a0;
        a0 = a0 | a1;
        sb(u32(s0) + 0x20, u32(a0));
        sw(u32(s0), u32(v1));
        sw(u32(s0) + 0x14, u32(v0));
        sw(u32(s0) + 0xc0, 0);
    }
    v0 = 1;
    if(s0 != 0){
        v0 = 0x3f800000;
        fu[0] = lwu(u32(s1) + 0x428);
        a0 = sx32(u32(s0) + 0x80);
        sw(u32(sp) + 0x70, fu[0]);
        fu[0] = lwu(u32(s1) + 0x42c);
        sw(u32(sp) + 0x74, fu[0]);
        fu[0] = lwu(u32(s1) + 0x430);
        sw(u32(sp) + 0x78, fu[0]);
        sw(u32(sp) + 0x7c, u32(v0));
        fu[0] = lwu(u32(s1) + 0x434);
        call.load128(u32(sp) + 0x70, 2);
        sw(u32(sp) + 0x60, fu[0]);
        fu[0] = lwu(u32(s1) + 0x438);
        sw(u32(sp) + 0x64, fu[0]);
        fu[0] = lwu(u32(s1) + 0x43c);
        sw(u32(sp) + 0x68, fu[0]);
        fu[0] = lwu(u32(s1) + 0x440);
        sw(u32(sp) + 0x6c, fu[0]);
        fu[0] = lwu(u32(s1) + 0x444);
        sw(u32(sp) + 0x30, fu[0]);
        fu[0] = lwu(u32(s1) + 0x448);
        sw(u32(sp) + 0x34, fu[0]);
        fu[0] = lwu(u32(s1) + 0x44c);
        sw(u32(sp) + 0x38, fu[0]);
        fu[0] = lwu(u32(s1) + 0x450);
        sw(u32(sp) + 0x40, fu[0]);
        fu[0] = lwu(u32(s1) + 0x454);
        sw(u32(sp) + 0x44, fu[0]);
        fu[0] = lwu(u32(s1) + 0x458);
        sw(u32(sp) + 0x48, fu[0]);
        fu[0] = lwu(u32(s1) + 0x45c);
        sw(u32(sp) + 0x4c, fu[0]);
        v1 = lw(u32(s1) + 0x460);
        sw(u32(sp) + 0x58, u32(v1));
        fu[0] = lwu(u32(s1) + 0x464);
        sw(u32(sp) + 0x3c, fu[0]);
        v1 = lw(u32(s1) + 0x468);
        sw(u32(sp) + 0x5c, u32(v1));
        fu[0] = lwu(u32(s1) + 0x46c);
        sw(u32(sp) + 0x50, fu[0]);
        fu[0] = lwu(u32(s1) + 0x470);
        sw(u32(sp) + 0x54, fu[0]);
        call.save128(u32(s0) + 0x70, 2);
        call.load128(u32(sp) + 0x60, 2);
        call.save128(u32(s0) + 0x80, 2);
        if (!call.native(0x3c466c)) { call.loadQuad(u32(a0), &ctx->vu0_vf[5]); }
        if (!call.native(0x3c4674)) { ctx->pc = 0x3c4674; bozo_vu0_callms(rdram, ctx, rt, 0x720); }
        fu[0] = 0;
        a1 = sx32(u32(s0) + 0x60);
        fu[1] = 0;
        v0 = sx32(u32(s0) + 0x60);
        sw(u32(a1), fu[0]);
        a0 = sx32(u32(s0) + 0x60);
        fu[0] = 0;
        v1 = sx32(u32(s0) + 0x60);
        sw(u32(v0) + 4, fu[1]);
        v0 = 0x3f800000;
        sw(u32(a0) + 8, fu[0]);
        fu[0] = u32(v0);
        sw(u32(v1) + 0xc, fu[0]);
        if (!call.native(0x3c46b0)) { t1 = ctx->vi[0] & 0xFFFFu; }
        v0 = sx32(u32(s0) + 0x30);
        if (!call.native(0x3c46b8)) { call.storeQuad(u32(v0), &ctx->vu0_vf[8]); }
        if (!call.native(0x3c46bc)) { call.storeQuad(u32(v0) + 0x10, &ctx->vu0_vf[9]); }
        if (!call.native(0x3c46c0)) { call.storeQuad(u32(v0) + 0x20, &ctx->vu0_vf[10]); }
        at = 0x490000;
        a1 = s0;
        fu[0] = lwu(u32(sp) + 0x30);
        sw(u32(s0) + 0x90, fu[0]);
        fu[0] = lwu(u32(sp) + 0x34);
        sw(u32(s0) + 0x94, fu[0]);
        fu[0] = lwu(u32(sp) + 0x38);
        sw(u32(s0) + 0x98, fu[0]);
        fu[0] = lwu(u32(sp) + 0x3c);
        sw(u32(s0) + 0x9c, fu[0]);
        fu[0] = lwu(u32(sp) + 0x40);
        sw(u32(s0) + 0xa0, fu[0]);
        fu[0] = lwu(u32(sp) + 0x44);
        sw(u32(s0) + 0xa4, fu[0]);
        fu[0] = lwu(u32(sp) + 0x48);
        sw(u32(s0) + 0xa8, fu[0]);
        fu[0] = lwu(u32(sp) + 0x4c);
        sw(u32(s0) + 0xac, fu[0]);
        fu[0] = lwu(u32(sp) + 0x50);
        sw(u32(s0) + 0xb0, fu[0]);
        fu[0] = lwu(u32(sp) + 0x54);
        sw(u32(s0) + 0xb4, fu[0]);
        v0 = lw(u32(sp) + 0x58);
        sw(u32(s0) + 0xb8, u32(v0));
        v0 = lw(u32(sp) + 0x5c);
        sw(u32(s0) + 0xbc, u32(v0));
        v0 = lw(0x48e048);   // the field manager
        v0 = lw(u32(v0) + 0x44);
        a0 = sx32(u32(v0) + 0x14);
        t9 = lw(u32(a0) + 0x10);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3c4748))return;
    L_3c4748:;
        v0 = 1;
    }
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x80);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3c4770[]={
    {0x3c4780,0x2bff10},
    {0x3c482c,0},
};
}
// mod003::fn_3c4770 (mod003 3c4770): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3c4770,"mod003::fn_3c4770",0x27bdfff0u,kSites_3c4770)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3c4770:break;
    case 0x3c4780:goto L_3c4780;
    case 0x3c482c:goto L_3c482c;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    sd(u32(sp), ra);
    a0 = 0x24;
    if(call.guest(0x2bff10,0x3c4780))return;
L_3c4780:;
    v1 = 0x160000;
    if(v0 != 0){
        a0 = 0x160000;
        v1 = 0x15bee0;
        a2 = 0x160000;
        sw(u32(v0), u32(v1));
        a0 = 0x15bef0;
        sw(u32(v0), u32(a0));
        v1 = 0x160000;
        sw(u32(v0) + 4, 0);
        v1 = 0x15bf00;
        sw(u32(v0) + 8, 0);
        a2 = 0x160090;
        sw(u32(v0), u32(v1));
        a0 = -2;
        sb(u32(v0) + 0xe, 0);
        v1 = 0x160000;
        sb(u32(v0) + 0xf, 0);
        a1 = 0;
        sw(u32(v0) + 0x10, 0);
        v1 = 0x160d10;
        sw(u32(v0), u32(a2));
        a2 = lbu(u32(v0) + 0x1c);
        a0 = a2 & a0;
        a0 = a0 | a1;
        sb(u32(v0) + 0x1c, u32(a0));
        sw(u32(v0) + 0x18, 0);
        sw(u32(v0), u32(v1));
        sw(u32(v0) + 0x20, 0);
    }
    if(v0 == 0){
        v0 = 1;
    }else{
        a1 = v0;
        at = 0x490000;
        a2 = -1;
        v0 = lw(0x48e048);   // the field manager
        v0 = lw(u32(v0) + 0x3c);
        t9 = lw(u32(v0) + 0x24);
        t9 = lw(u32(t9) + 0x24);
        a0 = sx32(u32(v0) + 0x14);
        if(call.guest(u32(t9),0x3c482c))return;
    L_3c482c:;
        v0 = 1;
    }
    ra = ld(u32(sp));
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3c48d0[]={
    {0x3c4910,0x145870},
};
}
// mod003::fn_3c48d0 (mod003 3c48d0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3c48d0,"mod003::fn_3c48d0",0x27bdfff0u,kSites_3c48d0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3c48d0:break;
    case 0x3c4910:goto L_3c4910;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    sd(u32(sp), ra);
    v0 = lw(u32(a0) + 0x604);
    v1 = lw(u32(v0));
    v0 = v1 < 0x1d ? 1 : 0;
    {const bool c=v0 != 0; v0 = sx32(u32(v1) << 1);
        if(!c){
            v0 = 1;
        }else{
            a1 = 0;
            v1 = sx32(u32(v0) + u32(v1));
            v0 = 0x490000;
            v1 = sx32(u32(v1) << 2);
            v0 = 0x48e070;
            t9 = sx32(u32(v0) + u32(v1));
            if(call.guest(0x145870,0x3c4910))return;
        }
    }
L_3c4910:;
    ra = ld(u32(sp));
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3ee150[]={
    {0x3ee174,0x3d4fe0,true},
    {0x3ee184,0x3ecee0,true},
    {0x3ee18c,0x3eca40,true},
    {0x3ee1c0,0x383290,true},
    {0x3ee1ec,0},
    {0x3ee1f8,0},
    {0x3ee230,0},
    {0x3ee2a8,0x145870},
    {0x3ee2e0,0x3d4fe0,true},
    {0x3ee2f0,0},
    {0x3ee3b8,0},
};
}
// mod003::fn_3ee150 (mod003 3ee150): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3ee150,"mod003::fn_3ee150",0x27bdffd0u,kSites_3ee150)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3ee150:break;
    case 0x3ee174:goto L_3ee174;
    case 0x3ee184:goto L_3ee184;
    case 0x3ee18c:goto L_3ee18c;
    case 0x3ee1c0:goto L_3ee1c0;
    case 0x3ee1ec:goto L_3ee1ec;
    case 0x3ee1f8:goto L_3ee1f8;
    case 0x3ee230:goto L_3ee230;
    case 0x3ee2a8:goto L_3ee2a8;
    case 0x3ee2e0:goto L_3ee2e0;
    case 0x3ee2f0:goto L_3ee2f0;
    case 0x3ee3b8:goto L_3ee3b8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    a1 = 0x109;
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    s0 = a0;
    a0 = 0x490000;
    a0 = 0x48e048;   // the field manager
    if(call.direct(0x3d4fe0,0x3ee174))return;
L_3ee174:;
    a0 = s0;
    if(v0 == 0){
        a1 = 1;
        if(call.direct(0x3ecee0,0x3ee184))return;
    L_3ee184:;
        a0 = s0;
        if(call.direct(0x3eca40,0x3ee18c))return;
    L_3ee18c:;
    }
    at = 0x490000;
    a0 = lw(0x48e048);   // the field manager
    v1 = lw(u32(a0) + 8);
    v1 = lbu(u32(v1) + 0x5a);
    v1 = v1 & 1;
    if(v1 == 0){
        a0 = lw(u32(a0) + 4);
        if(a0 != 0){
            if(call.direct(0x383290,0x3ee1c0))return;
        L_3ee1c0:;
        }else{
            goto L_3ee3b8;
        }
        v0 = lw(u32(s0) + 0x600);
        if(v0 != 0){
            t9 = lw(u32(s0));
            t9 = lw(u32(t9) + 0x1c);
            a0 = s0;
            if(call.guest(u32(t9),0x3ee1ec))return;
        L_3ee1ec:;
            if(v0 == 0) goto L_3ee2d0;
            for(;;){
            L_3ee1f8:;
                fu[1] = lwu(u32(s0) + 0x14);
                fu[0] = 0;
                bozo::fcompare(ctx, bozo::ps2f::le(fu[1], fu[0]));
                v0 = 1;
                if(!(!bozo::fcond(ctx))){
                    v0 = 0;
                }
                v0 = v0 ^ 1;
                if(v0 == 0){
                    t9 = lw(u32(s0));
                    t9 = lw(u32(t9) + 0x20);
                    a0 = s0;
                    if(call.guest(u32(t9),0x3ee230))return;
                L_3ee230:;
                    fu[1] = lwu(u32(s0) + 0x14);
                    fu[0] = bozo::fsub(ctx, fu[1], fu[0]);
                    sw(u32(s0) + 0x14, fu[0]);
                    goto L_3ee2d0;
                }
                a2 = lbu(u32(s0) + 0x68e);
                v1 = -2;
                v0 = 0x490000;
                a1 = 0;
                v0 = 0x48e2c0;   // the script op table
                a0 = s0;
                v1 = a2 & v1;
                v1 = v1 | a1;
                sb(u32(s0) + 0x68e, u32(v1));
                a1 = lw(u32(s0) + 0x18);
                v1 = lw(u32(s0) + 0x600);
                a1 = sx32(u32(a1) << 2);
                v1 = sx32(u32(v1) + u32(a1));
                v1 = sx32(u32(v1) + 0x20);
                sw(u32(s0) + 0x604, u32(v1));
                a1 = lw(u32(s0) + 0x604);
                v1 = sx32(u32(a1) + 4);
                sw(u32(s0) + 0x604, u32(v1));
                if (!call.native(0x3ee288)) { s1 = lw(u32(a1)); }
                a2 = sx32(u32(s1) >> 8);
                a1 = s1 & 0xff;
                v1 = sx32(u32(a2) << 1);
                v1 = sx32(u32(v1) + u32(a2));
                v1 = sx32(u32(v1) << 2);
                t9 = sx32(u32(v0) + u32(v1));
                if(call.guest(0x145870,0x3ee2a8))return;
            L_3ee2a8:;
                if(v0 == 0){if(call.checkpoint(32,0x3ee1f8)){call.left=true;return;} goto L_3ee1f8;}
                v0 = lw(u32(s0) + 0x18);
                v1 = s1 & 0xff;
                v0 = sx32(u32(v0) + 1);
                sw(u32(s0) + 0x18, u32(v0));
                v0 = lw(u32(s0) + 0x18);
                v0 = sx32(u32(v0) + u32(v1));
                sw(u32(s0) + 0x18, u32(v0));
                if(call.checkpoint(32,0x3ee1f8)){call.left=true;return;}
            }
        }
    L_3ee2d0:;
        a0 = 0x490000;
        a0 = 0x48e048;   // the field manager
        a1 = 0x2008;
        if(call.direct(0x3d4fe0,0x3ee2e0))return;
    L_3ee2e0:;
        a0 = 0;
        if(v0 == 0){
            v1 = s0;
            for(;;){
            L_3ee2f0:;
                at = 0x360000;
                a2 = lw(0x35e170);   // the display record
                v0 = sx32(u32(a0) << 2);
                a3 = lw(u32(v1) + 0x428);
                a0 = sx32(u32(a0) + 8);
                a1 = s64(a0) < 32ll ? 1u : 0u;
                a2 = sx32(u32(a2) + u32(v0));
                at = 0x360000;
                sw(u32(a2) + 0x868, u32(a3));
                a2 = lw(0x35e170);   // the display record
                a3 = lw(u32(v1) + 0x42c);
                a2 = sx32(u32(a2) + u32(v0));
                at = 0x360000;
                sw(u32(a2) + 0x86c, u32(a3));
                a2 = lw(0x35e170);   // the display record
                a3 = lw(u32(v1) + 0x430);
                a2 = sx32(u32(a2) + u32(v0));
                at = 0x360000;
                sw(u32(a2) + 0x870, u32(a3));
                a2 = lw(0x35e170);   // the display record
                a3 = lw(u32(v1) + 0x434);
                a2 = sx32(u32(a2) + u32(v0));
                at = 0x360000;
                sw(u32(a2) + 0x874, u32(a3));
                a2 = lw(0x35e170);   // the display record
                a3 = lw(u32(v1) + 0x438);
                a2 = sx32(u32(a2) + u32(v0));
                at = 0x360000;
                sw(u32(a2) + 0x878, u32(a3));
                a2 = lw(0x35e170);   // the display record
                a3 = lw(u32(v1) + 0x43c);
                a2 = sx32(u32(a2) + u32(v0));
                at = 0x360000;
                sw(u32(a2) + 0x87c, u32(a3));
                a2 = lw(0x35e170);   // the display record
                a3 = lw(u32(v1) + 0x440);
                a2 = sx32(u32(a2) + u32(v0));
                at = 0x360000;
                sw(u32(a2) + 0x880, u32(a3));
                a2 = lw(0x35e170);   // the display record
                a3 = lw(u32(v1) + 0x444);
                v0 = sx32(u32(a2) + u32(v0));
                v1 = sx32(u32(v1) + 0x20);
                sw(u32(v0) + 0x884, u32(a3));
                if(a1 == 0)break;
                if(call.checkpoint(32,0x3ee2f0)){call.left=true;return;}
            }
        }
        t9 = lw(u32(s0) + 0x54c);
        t9 = lw(u32(t9) + 0x20);
        a0 = sx32(u32(s0) + 0x53c);
        if(call.guest(u32(t9),0x3ee3b8))return;
    }
L_3ee3b8:;
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_2bedb0[]={
    {0x2beddc,0},
};
}
// mod001::fn_2bedb0 (mod001 2bedb0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x2bedb0,"mod001::fn_2bedb0",0x27bdffe0u,kSites_2bedb0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x2bedb0:break;
    case 0x2beddc:goto L_2beddc;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    s0 = a0;
    a0 = lw(u32(a0) + 0x10);
    if(a0 != 0){
        t9 = lw(u32(a0) + 0x10);
        t9 = lw(u32(t9) + 0x1c);
        a1 = s0;
        if(call.guest(u32(t9),0x2beddc))return;
    L_2beddc:;
    }
    sw(u32(s0) + 0x10, 0);
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_2bff10[]={
    {0x2bff38,0x118520},
    {0x2bff48,0x100cb0},
    {0x2bff58,0x118520},
};
}
// mod001::fn_2bff10 (mod001 2bff10): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x2bff10,"mod001::fn_2bff10",0x27bdffe0u,kSites_2bff10)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x2bff10:break;
    case 0x2bff38:goto L_2bff38;
    case 0x2bff48:goto L_2bff48;
    case 0x2bff58:goto L_2bff58;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    at = 0x360000;
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    s0 = a0;
    a0 = lw(0x35e008);
    a1 = s0;
    if(a0 != 0){
        a2 = 0;
        if(call.guest(0x118520,0x2bff38))return;   // the file found by name
    L_2bff38:;
    }else{
        if(call.guest(0x100cb0,0x2bff48))return;   // the default heap
    L_2bff48:;
        a1 = s0;
        a0 = v0;
        a2 = 0;
        if(call.guest(0x118520,0x2bff58))return;   // the file found by name
    }
L_2bff58:;
    if(v0 == 0){
        v0 = 0;
    }
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_379cb0[]={
    {0x379ccc,0},
};
}
// mod003::fn_379cb0 (mod003 379cb0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x379cb0,"mod003::fn_379cb0",0x27bdfff0u,kSites_379cb0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x379cb0:break;
    case 0x379ccc:goto L_379ccc;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    sd(u32(sp), ra);
    a0 = lw(u32(a0) + 4);
    t9 = lw(u32(a0) + 0x10);
    t9 = lw(u32(t9) + 0x24);
    a2 = -1;
    if(call.guest(u32(t9),0x379ccc))return;
L_379ccc:;
    ra = ld(u32(sp));
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3ed0f0[]={
    {0x3ed118,0},
    {0x3ed13c,0},
    {0x3ed15c,0},
    {0x3ed17c,0},
};
}
// mod003::fn_3ed0f0 (mod003 3ed0f0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3ed0f0,"mod003::fn_3ed0f0",0x27bdffe0u,kSites_3ed0f0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3ed0f0:break;
    case 0x3ed118:goto L_3ed118;
    case 0x3ed13c:goto L_3ed13c;
    case 0x3ed15c:goto L_3ed15c;
    case 0x3ed17c:goto L_3ed17c;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    v1 = lw(u32(a0) + 0x610);
    s0 = a0;
    if(v1 != 0){
        t9 = lw(u32(v1) + 0x20);
        t9 = lw(u32(t9) + 0x10);
        a0 = sx32(u32(v1) + 0x20);
        if(call.guest(u32(t9),0x3ed118))return;
    L_3ed118:;
        sw(u32(s0) + 0x610, 0);
    }
    v1 = lw(u32(s0) + 0x614);
    if(v1 != 0){
        t9 = lw(u32(v1) + 0x20);
        t9 = lw(u32(t9) + 0x10);
        a0 = sx32(u32(v1) + 0x20);
        if(call.guest(u32(t9),0x3ed13c))return;
    L_3ed13c:;
        sw(u32(s0) + 0x614, 0);
    }
    v1 = lw(u32(s0) + 0x618);
    if(v1 != 0){
        t9 = lw(u32(v1) + 0x20);
        t9 = lw(u32(t9) + 0x10);
        a0 = sx32(u32(v1) + 0x20);
        if(call.guest(u32(t9),0x3ed15c))return;
    L_3ed15c:;
        sw(u32(s0) + 0x618, 0);
    }
    v1 = lw(u32(s0) + 0x61c);
    if(v1 != 0){
        t9 = lw(u32(v1) + 0x20);
        t9 = lw(u32(t9) + 0x10);
        a0 = sx32(u32(v1) + 0x20);
        if(call.guest(u32(t9),0x3ed17c))return;
    L_3ed17c:;
        sw(u32(s0) + 0x61c, 0);
    }
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3ed190[]={
    {0x3ed200,0x384890,true},
};
}
// mod003::fn_3ed190 (mod003 3ed190): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3ed190,"mod003::fn_3ed190",0x27bdffb0u,kSites_3ed190)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3ed190:break;
    case 0x3ed200:goto L_3ed200;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x50);
    sd(u32(sp) + 0x40, ra);
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    s3 = a0;
    call.save128(u32(sp) + 0x10, 17);
    s2 = a1;
    s1 = a2;
    call.save128(u32(sp), 16);
    v1 = sx32(u32(s1) >> 8);
    a0 = v1 & 0xff;
    v1 = 2;
    s0 = a3;
    if(a0 == v1){
        at = 0x490000;
        v0 = sx32(u32(s1) >> 16);
        a1 = v0 & 0xffff;
        v0 = 0xffff;
        v1 = lw(0x48e048);
        if(a1 == v0){
            v0 = lw(u32(s3) + 0x420);
            v0 = sx32(u32(v0) >> 16);
            a1 = v0 & 0xffff;
        }
        a0 = lw(u32(v1) + 4);
        a2 = 2;
        if(call.direct(0x384890,0x3ed200))return;
    L_3ed200:;
        if(v0 == 0) goto L_3ed2e8;
    }
    a0 = s1 & 0xff;
    v1 = 3;
    if(a0 == v1){
        v1 = lw(u32(s3) + 0x680);
        v1 = v1 | 1;
        sw(u32(s3) + 0x680, u32(v1));
    }
    a3 = lw(u32(s3) + 0x1c);
    v1 = sx32(u32(s2) - 0x20);
    a0 = sx32(u32(s1) >> 16);
    a1 = sx32(u32(v1) >> 2);
    t1 = 0x100;
    a2 = sx32(u32(s3) + 0x420);
    v1 = 0xffff;
    a0 = a0 & 0xffff;
    a3 = sx32(u32(a3) + 1);
    sw(u32(s3) + 0x1c, u32(a3));
    a3 = lw(u32(s3) + 0x1c);
    t0 = lw(u32(s3) + 0x18);
    a3 = sx32(u32(t1) - u32(a3));
    a3 = sx32(u32(a3) << 2);
    a3 = sx32(u32(a3) + u32(s3));
    sw(u32(a3) + 0x20, u32(t0));
    a3 = lw(u32(s3) + 0x1c);
    a3 = sx32(u32(a3) + 1);
    sw(u32(s3) + 0x1c, u32(a3));
    a3 = lw(u32(s3) + 0x1c);
    t0 = lw(u32(s3) + 0x420);
    a3 = sx32(u32(t1) - u32(a3));
    a3 = sx32(u32(a3) << 2);
    a3 = sx32(u32(a3) + u32(s3));
    sw(u32(a3) + 0x20, u32(t0));
    a3 = lw(u32(s3) + 0x1c);
    a3 = sx32(u32(a3) + 1);
    sw(u32(s3) + 0x1c, u32(a3));
    a3 = lw(u32(s3) + 0x1c);
    fu[0] = lwu(u32(s3) + 0x14);
    a3 = sx32(u32(a3) << 2);
    a2 = sx32(u32(a2) - u32(a3));
    sw(u32(a2), fu[0]);
    a2 = lw(u32(s3) + 0x18);
    sw(u32(s3) + 0x67c, u32(a2));
    sw(u32(s3) + 0x18, u32(a1));
    if(a0 == v1){
        a1 = lw(u32(s3) + 0x420);
        a0 = 0xffffffffffff0000ull;
        v1 = s1 & 0xffff;
        a0 = a1 & a0;
        v1 = a0 | v1;
        sw(u32(s3) + 0x420, u32(v1));
    }else{
        sw(u32(s3) + 0x420, u32(s1));
    }
    sw(u32(s3) + 0x684, u32(s0));
    sw(u32(s3) + 0x14, 0);
L_3ed2e8:;
    ra = ld(u32(sp) + 0x40);
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x50);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3ed810[]={
    {0x3ed818,0},
};
}
// mod003::fn_3ed810 (mod003 3ed810): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3ed810,"mod003::fn_3ed810",0x2482053cu,kSites_3ed810)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3ed810:break;
    case 0x3ed818:goto L_3ed818;
    default:std::abort();
    }
    v0 = sx32(u32(a0) + 0x53c);
    a0 = v0;
L_3ed818:;
    v0 = lw(u32(v0) + 8);
    if(a0 != v0){
        v1 = lw(u32(v0) + 0x18);
        if(a1 != v1){if(call.checkpoint(32,0x3ed818)){call.left=true;return;} goto L_3ed818;}
    }else{
        v0 = 0;
    }
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3ed850[]={
    {0x3ed868,0x3eff30,true},
};
}
// mod003::fn_3ed850 (mod003 3ed850): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3ed850,"mod003::fn_3ed850",0x27bdfff0u,kSites_3ed850)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3ed850:break;
    case 0x3ed868:goto L_3ed868;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    at = 0x490000;
    sd(u32(sp), ra);
    v0 = lw(0x48e048);   // the field manager
    a0 = lw(u32(v0) + 0x48);
    if(call.direct(0x3eff30,0x3ed868))return;
L_3ed868:;
    ra = ld(u32(sp));
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3ed880[]={
    {0x3ed898,0x3d4fe0,true},
};
}
// mod003::fn_3ed880 (mod003 3ed880): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3ed880,"mod003::fn_3ed880",0x27bdfff0u,kSites_3ed880)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3ed880:break;
    case 0x3ed898:goto L_3ed898;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    a0 = 0x490000;
    sd(u32(sp), ra);
    a0 = 0x48e048;   // the field manager
    a1 = 0x10;
    if(call.direct(0x3d4fe0,0x3ed898))return;
L_3ed898:;
    ra = ld(u32(sp));
    v0 = 0 < v0 ? 1 : 0;
    v0 = v0 ^ 1;
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3ed8b0[]={
    {0x3ed8e4,0x3d4fe0,true},
};
}
// mod003::fn_3ed8b0 (mod003 3ed8b0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3ed8b0,"mod003::fn_3ed8b0",0x27bdfff0u,kSites_3ed8b0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3ed8b0:break;
    case 0x3ed8e4:goto L_3ed8e4;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    at = 0x490000;
    sd(u32(sp), ra);
    v0 = lw(0x48e048);   // the field manager
    v0 = lw(u32(v0) + 8);
    a0 = 0x490000;
    if(v0 == 0){
        v0 = 0;
    }else{
        v0 = 0x140000;
        a0 = 0x48e048;   // the field manager
        a1 = 0x14391f;
        if(call.direct(0x3d4fe0,0x3ed8e4))return;
    L_3ed8e4:;
        v0 = 0 < v0 ? 1 : 0;
        v0 = v0 ^ 1;
    }
    ra = ld(u32(sp));
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3ed900[]={
    {0x3ed92c,0x3f05d0,true},
};
}
// mod003::fn_3ed900 (mod003 3ed900): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3ed900,"mod003::fn_3ed900",0x0005163cu,kSites_3ed900)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3ed900:break;
    case 0x3ed92c:goto L_3ed92c;
    default:std::abort();
    }
    v0 = a1 << 56;
    sp = sx32(u32(sp) - 0x10);
    v0 = static_cast<uint64_t>(s64(v0) >> 56);
    sd(u32(sp), ra);
    if(s64(v0) < 0){
        v0 = -1;
    }else{
        at = 0x490000;
        v0 = lw(0x48e048);   // the field manager
        a0 = lw(u32(v0) + 0x48);
        if(call.direct(0x3f05d0,0x3ed92c))return;
    }
L_3ed92c:;
    ra = ld(u32(sp));
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3ed940[]={
    {0x3ed968,0x3f0740,true},
    {0x3ed978,0x1101b0},
    {0x3ed994,0},
};
}
// mod003::fn_3ed940 (mod003 3ed940): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3ed940,"mod003::fn_3ed940",0x27bdffd0u,kSites_3ed940)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3ed940:break;
    case 0x3ed968:goto L_3ed968;
    case 0x3ed978:goto L_3ed978;
    case 0x3ed994:goto L_3ed994;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    at = 0x490000;
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    s1 = a0;
    v0 = lw(0x48e048);   // the field manager
    a0 = lw(u32(v0) + 0x48);
    s0 = a2;
    if(call.direct(0x3f0740,0x3ed968))return;
L_3ed968:;
    at = 0x360000;
    if(s0 != 0){
        a0 = lw(0x35ddb0);   // the sound player
        if(call.guest(0x1101b0,0x3ed978))return;
    L_3ed978:;
        v1 = lw(u32(s1) + 0x610);
        if(v1 != 0){
            t9 = lw(u32(v1) + 0x20);
            t9 = lw(u32(t9) + 0x10);
            a0 = sx32(u32(v1) + 0x20);
            if(call.guest(u32(t9),0x3ed994))return;
        L_3ed994:;
        }
        sw(u32(s1) + 0x610, 0);
    }
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3ed9c0[]={
    {0x3ed9f0,0x384890,true},
    {0x3eda14,0x432d30,true},
};
}
// mod003::fn_3ed9c0 (mod003 3ed9c0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3ed9c0,"mod003::fn_3ed9c0",0x27bdffd0u,kSites_3ed9c0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3ed9c0:break;
    case 0x3ed9f0:goto L_3ed9f0;
    case 0x3eda14:goto L_3eda14;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    at = 0x490000;
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 16);
    sw(u32(sp), fu[20]);
    s0 = a1;
    v0 = lw(0x48e048);   // the field manager
    a1 = a2;
    fu[20] = fu[12];
    a0 = lw(u32(v0) + 4);
    a2 = 8;
    if(call.direct(0x384890,0x3ed9f0))return;
L_3ed9f0:;
    a0 = v0;
    if(a0 != 0){
        v1 = lw(u32(a0) + 0x18);
        v1 = v1 & 8;
        a1 = s0;
        if(v1 == 0) goto L_3eda18;
        fu[12] = fu[20];
        if(call.direct(0x432d30,0x3eda14))return;
    L_3eda14:;
    }
L_3eda18:;
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 16);
    fu[20] = lwu(u32(sp));
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3eda30[]={
    {0x3eda48,0},
};
}
// mod003::fn_3eda30 (mod003 3eda30): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3eda30,"mod003::fn_3eda30",0x8c820600u,kSites_3eda30)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3eda30:break;
    case 0x3eda48:goto L_3eda48;
    default:std::abort();
    }
    v0 = lw(u32(a0) + 0x600);
    v1 = -4;
    v1 = a1 & v1;
    v0 = sx32(u32(v0) + u32(v1));
    a0 = 6;
L_3eda48:;
    v1 = lw(u32(v0));
    a1 = sx32(u32(v1) >> 8);
    if(a1 != 0){
        if(a1 == a0) goto L_3eda88;
        if(a1 == a2){
            goto L_3eda90;
        }
        v1 = v1 & 0xff;
        v1 = sx32(u32(v1) + 1);
        v1 = sx32(u32(v1) << 2);
        v0 = sx32(u32(v0) + u32(v1));
        if(call.checkpoint(32,0x3eda48)){call.left=true;return;}
        goto L_3eda48;
    }
L_3eda88:;
    v0 = 0;
L_3eda90:;
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3edaa0[]={
    {0x3edab8,0},
};
}
// mod003::fn_3edaa0 (mod003 3edaa0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3edaa0,"mod003::fn_3edaa0",0x8c820600u,kSites_3edaa0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3edaa0:break;
    case 0x3edab8:goto L_3edab8;
    default:std::abort();
    }
    v0 = lw(u32(a0) + 0x600);
    v1 = -4;
    v1 = a1 & v1;
    t1 = sx32(u32(v0) + u32(v1));
    a0 = 6;
    v1 = 0x3a;
L_3edab8:;
    v0 = lw(u32(t1));
    a1 = sx32(u32(v0) >> 8);
    if(a1 != 0){
        if(a1 == a0) goto L_3edaf8;
        if(a1 == v1){
            goto L_3edb00;
        }
        v0 = v0 & 0xff;
        v0 = sx32(u32(v0) + 1);
        v0 = sx32(u32(v0) << 2);
        t1 = sx32(u32(t1) + u32(v0));
        if(call.checkpoint(32,0x3edab8)){call.left=true;return;}
        goto L_3edab8;
    }
L_3edaf8:;
    t1 = 0;
L_3edb00:;
    if(t1 != 0){
        if(a3 != 0){
            v0 = lw(u32(t1) + 4);
            sw(u32(a3), u32(v0));
        }
        t1 = sx32(u32(t1) + 8);
        if(t0 != 0){
            v0 = lw(u32(t1));
            sw(u32(t0), u32(v0));
        }
        if(a2 != 0){
            fu[0] = lwu(u32(t1) + 4);
            v0 = sx32(u32(t1) + 4);
            v0 = sx32(u32(v0) + 8);
            fu[0] = bozo::ps2f::fromInt(fu[0]);
            sw(u32(a2), fu[0]);
            fu[0] = lwu(u32(t1) + 8);
            fu[0] = bozo::ps2f::fromInt(fu[0]);
            sw(u32(a2) + 4, fu[0]);
            fu[0] = lwu(u32(v0));
            fu[0] = bozo::ps2f::fromInt(fu[0]);
            sw(u32(a2) + 8, fu[0]);
        }
        v0 = 1;
    }else{
        v0 = 0;
    }
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3edb80[]={
    {0x3edbc0,0},
    {0x3edbf8,0x2bff10},
    {0x3edc08,0x393470,true},
    {0x3edc20,0},
    {0x3edc38,0x393390,true},
};
}
// mod003::fn_3edb80 (mod003 3edb80): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3edb80,"mod003::fn_3edb80",0x27bdffc0u,kSites_3edb80)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3edb80:break;
    case 0x3edbc0:goto L_3edbc0;
    case 0x3edbf8:goto L_3edbf8;
    case 0x3edc08:goto L_3edc08;
    case 0x3edc20:goto L_3edc20;
    case 0x3edc38:goto L_3edc38;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x40);
    sd(u32(sp) + 0x30, ra);
    call.save128(u32(sp) + 0x20, 17);
    call.save128(u32(sp) + 0x10, 16);
    s1 = a0;
    sw(u32(sp) + 0xc, fu[23]);
    s0 = sx32(u32(s1) + 0x53c);
    sw(u32(sp) + 8, fu[22]);
    sw(u32(sp) + 4, fu[21]);
    sw(u32(sp), fu[20]);
    fu[23] = fu[12];
    fu[22] = fu[13];
    fu[21] = fu[14];
    fu[20] = fu[15];
    v0 = 5;
    a0 = s0;
L_3edbc0:;
    s0 = lw(u32(s0) + 8);
    if(a0 != s0){
        v1 = lw(u32(s0) + 0x18);
        if(v1 != v0){if(call.checkpoint(32,0x3edbc0)){call.left=true;return;} goto L_3edbc0;}
    }else{
        s0 = 0;
    }
    a0 = 0x70;
    if(s0 == 0){
        if(call.guest(0x2bff10,0x3edbf8))return;
    L_3edbf8:;
        s0 = v0;
        if(v0 != 0){
            a0 = s0;
            if(call.direct(0x393470,0x3edc08))return;
        }
    L_3edc08:;
        t9 = lw(u32(s1) + 0x54c);
        a1 = s0;
        a0 = sx32(u32(s1) + 0x53c);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3edc20))return;
    }
L_3edc20:;
    a0 = s0;
    fu[12] = fu[23];
    fu[13] = fu[22];
    fu[14] = fu[21];
    fu[15] = fu[20];
    if(call.direct(0x393390,0x3edc38))return;
L_3edc38:;
    ra = ld(u32(sp) + 0x30);
    fu[23] = lwu(u32(sp) + 0xc);
    call.load128(u32(sp) + 0x20, 17);
    fu[22] = lwu(u32(sp) + 8);
    call.load128(u32(sp) + 0x10, 16);
    fu[21] = lwu(u32(sp) + 4);
    fu[20] = lwu(u32(sp));
    sp = sx32(u32(sp) + 0x40);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3edc60[]={
    {0x3edca0,0},
    {0x3edcd8,0x2bff10},
    {0x3edd44,0x3cce00,true},
    {0x3edd60,0},
    {0x3edd78,0x3ccdb0,true},
};
}
// mod003::fn_3edc60 (mod003 3edc60): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3edc60,"mod003::fn_3edc60",0x27bdffa0u,kSites_3edc60)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3edc60:break;
    case 0x3edca0:goto L_3edca0;
    case 0x3edcd8:goto L_3edcd8;
    case 0x3edd44:goto L_3edd44;
    case 0x3edd60:goto L_3edd60;
    case 0x3edd78:goto L_3edd78;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x60);
    sd(u32(sp) + 0x50, ra);
    call.save128(u32(sp) + 0x40, 19);
    call.save128(u32(sp) + 0x30, 18);
    s3 = a0;
    call.save128(u32(sp) + 0x20, 17);
    s2 = a1;
    call.save128(u32(sp) + 0x10, 16);
    s1 = a2;
    sw(u32(sp) + 4, fu[21]);
    s0 = sx32(u32(s3) + 0x53c);
    sw(u32(sp), fu[20]);
    fu[21] = fu[12];
    fu[20] = fu[13];
    v0 = 4;
    a0 = s0;
L_3edca0:;
    s0 = lw(u32(s0) + 8);
    if(a0 != s0){
        v1 = lw(u32(s0) + 0x18);
        if(v1 != v0){if(call.checkpoint(32,0x3edca0)){call.left=true;return;} goto L_3edca0;}
    }else{
        s0 = 0;
    }
    a0 = 0x30;
    if(s0 == 0){
        if(call.guest(0x2bff10,0x3edcd8))return;
    L_3edcd8:;
        s0 = v0;
        if(v0 != 0){
            v0 = 0x160000;
            a1 = 0x160000;
            v0 = 0x15bee0;
            v1 = 0x160000;
            sw(u32(s0), u32(v0));
            a1 = 0x15ef40;
            v0 = 0x160000;
            v1 = 0x160e80;
            v0 = 0x15bef0;
            a0 = s0;
            sw(u32(s0), u32(v0));
            v0 = 0x160000;
            sw(u32(s0) + 4, 0);
            v0 = 0x15bf00;
            sw(u32(s0) + 8, 0);
            sw(u32(s0), u32(v0));
            sb(u32(s0) + 0xe, 0);
            v0 = 4;
            sb(u32(s0) + 0xf, 0);
            sw(u32(s0) + 0x10, 0);
            sw(u32(s0), u32(a1));
            sw(u32(s0) + 0x18, 0);
            sw(u32(s0), u32(v1));
            sw(u32(s0) + 0x18, u32(v0));
            if(call.direct(0x3cce00,0x3edd44))return;
        L_3edd44:;
        }
        t9 = lw(u32(s3) + 0x54c);
        a1 = s0;
        a0 = sx32(u32(s3) + 0x53c);
        t9 = lw(u32(t9) + 0x24);
        a2 = -1;
        if(call.guest(u32(t9),0x3edd60))return;
    }
L_3edd60:;
    a0 = s0;
    a1 = s2;
    a2 = s1;
    fu[12] = fu[21];
    fu[13] = fu[20];
    if(call.direct(0x3ccdb0,0x3edd78))return;
L_3edd78:;
    ra = ld(u32(sp) + 0x50);
    fu[21] = lwu(u32(sp) + 4);
    call.load128(u32(sp) + 0x40, 19);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x30, 18);
    call.load128(u32(sp) + 0x20, 17);
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0x60);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3edda0[]={
    {0x3ede34,0x2bedb0},
    {0x3ede48,0},
    {0x3ede58,0x2bff10},
    {0x3ede68,0x3d3360,true},
    {0x3ede98,0},
    {0x3edec4,0},
    {0x3edf24,0x2bff10},
    {0x3edf34,0x3d4b90,true},
    {0x3edf80,0},
    {0x3ee050,0},
    {0x3ee078,0},
    {0x3ee0c4,0},
};
}
// mod003::fn_3edda0 (mod003 3edda0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3edda0,"mod003::fn_3edda0",0x27bdff30u,kSites_3edda0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3edda0:break;
    case 0x3ede34:goto L_3ede34;
    case 0x3ede48:goto L_3ede48;
    case 0x3ede58:goto L_3ede58;
    case 0x3ede68:goto L_3ede68;
    case 0x3ede98:goto L_3ede98;
    case 0x3edec4:goto L_3edec4;
    case 0x3edf24:goto L_3edf24;
    case 0x3edf34:goto L_3edf34;
    case 0x3edf80:goto L_3edf80;
    case 0x3ee050:goto L_3ee050;
    case 0x3ee078:goto L_3ee078;
    case 0x3ee0c4:goto L_3ee0c4;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0xd0);
    v0 = t0 << 56;
    sd(u32(sp) + 0xa0, ra);
    v0 = static_cast<uint64_t>(s64(v0) >> 56);
    call.save128(u32(sp) + 0x90, 30);
    v1 = 3;
    call.save128(u32(sp) + 0x80, 23);
    fp = t2;
    call.save128(u32(sp) + 0x70, 22);
    s7 = t1;
    call.save128(u32(sp) + 0x60, 21);
    s6 = t0;
    call.save128(u32(sp) + 0x50, 20);
    s5 = a0;
    call.save128(u32(sp) + 0x40, 19);
    s4 = a1;
    call.save128(u32(sp) + 0x30, 18);
    s3 = a2;
    call.save128(u32(sp) + 0x20, 17);
    s2 = a3;
    call.save128(u32(sp) + 0x10, 16);
    sw(u32(sp) + 8, fu[22]);
    sw(u32(sp) + 4, fu[21]);
    sw(u32(sp), fu[20]);
    sw(u32(sp) + 0xb0, u32(v0));
    fu[22] = fu[12];
    v0 = 1;
    sb(u32(sp) + 0xc0, u32(v0));
    fu[21] = fu[13];
    v0 = lw(u32(sp) + 0xb0);
    fu[20] = fu[14];
    if(v0 == v1){
        a0 = lw(u32(s5) + 0x674);
        if(a0 != 0){
            if(call.guest(0x2bedb0,0x3ede34))return;
        L_3ede34:;
            a0 = lw(u32(s5) + 0x674);
            t9 = lw(u32(a0));
            t9 = lw(u32(t9) + 0x10);
            if(call.guest(u32(t9),0x3ede48))return;
        L_3ede48:;
            sw(u32(s5) + 0x674, 0);
        }
        a0 = 0xab0;
        if(call.guest(0x2bff10,0x3ede58))return;
    L_3ede58:;
        s0 = v0;
        if(v0 != 0){
            a0 = s0;
            if(call.direct(0x3d3360,0x3ede68))return;
        }
    L_3ede68:;
        sw(u32(s5) + 0x674, u32(s0));
        a0 = lw(u32(s5) + 0x674);
        a1 = s3;
        a2 = s2;
        a3 = s6;
        fu[12] = fu[22];
        t0 = s7;
        fu[13] = fu[21];
        t9 = lw(u32(a0));
        t9 = lw(u32(t9) + 0x94);
        fu[14] = fu[20];
        if(call.guest(u32(t9),0x3ede98))return;
    L_3ede98:;
        if(v0 != 0){
            s0 = lw(u32(s5) + 0x674);
        }else{
            a0 = lw(u32(s5) + 0x674);
            if(a0 != 0){
                t9 = lw(u32(a0));
                t9 = lw(u32(t9) + 0x10);
                if(call.guest(u32(t9),0x3edec4))return;
            L_3edec4:;
                sw(u32(s5) + 0x674, 0);
            }
            v0 = 0;
            goto L_3ee0d0;
        }
        a1 = fp & 0xff;
        a0 = a1 & 1;
        v0 = 0xff0000;
        if(a0 != 0){
            v0 = 0xfffda2;
            sw(u32(s0) + 0xc0, u32(v0));
        }
        v1 = a1 & 2;
        v0 = 0xff0000;
        if(v1 == 0) goto L_3edfb0;
        v0 = 0xffff6e;
        sw(u32(s0) + 0xc0, u32(v0));
    }else{
        v0 = s4 & 0xff;
        v0 = sx32(u32(v0) << 2);
        v0 = sx32(u32(v0) + u32(s5));
        s0 = sx32(u32(v0) + 0x5e0);
        v0 = lw(u32(v0) + 0x5e0);
        a0 = 0x100;
        if(v0 == 0){
            if(call.guest(0x2bff10,0x3edf24))return;
        L_3edf24:;
            s1 = v0;
            if(v0 != 0){
                a0 = s1;
                if(call.direct(0x3d4b90,0x3edf34))return;
            L_3edf34:;
            }
            sw(u32(s0), u32(s1));
            v0 = lw(u32(s0));
            sb(u32(v0) + 0xf1, u32(s4));
        }else{
            sb(u32(sp) + 0xc0, 0);
        }
        s0 = lw(u32(s0));
        a1 = s3;
        a2 = s2;
        fu[12] = fu[22];
        a3 = s6;
        t0 = s7;
        fu[13] = fu[21];
        fu[14] = fu[20];
        t9 = lw(u32(s0));
        t9 = lw(u32(t9) + 0x94);
        a0 = s0;
        if(call.guest(u32(t9),0x3edf80))return;
    L_3edf80:;
        a1 = fp & 0xff;
        a0 = a1 & 1;
        v0 = 0xff0000;
        if(a0 != 0){
            v0 = 0xfffd98;
            sw(u32(s0) + 0xc0, u32(v0));
        }
        v1 = a1 & 2;
        v0 = 0xff0000;
        if(v1 == 0) goto L_3edfb0;
        v0 = 0xffff64;
        sw(u32(s0) + 0xc0, u32(v0));
    }
L_3edfb0:;
    v0 = 10;
    if(a0 != 0){
        sb(u32(s0) + 0xf0, u32(v0));
    }
    v0 = 11;
    if(v1 != 0){
        sb(u32(s0) + 0xf0, u32(v0));
    }
    v0 = a1 & 4;
    if(v0 != 0){
        a0 = lbu(u32(s0) + 0xf5);
        v0 = -3;
        v1 = 2;
        v0 = a0 & v0;
        v0 = v0 | v1;
        sb(u32(s0) + 0xf5, u32(v0));
    }else{
        a0 = lbu(u32(s0) + 0xf5);
        v1 = 0;
        v0 = -3;
        v1 = 0;
        v0 = a0 & v0;
        v0 = v0 | v1;
        sb(u32(s0) + 0xf5, u32(v0));
    }
    v0 = lbu(u32(sp) + 0xc0);
    if(v0 != 0){
        v0 = lw(u32(sp) + 0xb0);
        v1 = 3;
        at = 0x360000;
        if(v0 == v1){
            a2 = s0;
            a0 = lw(0x35ddf8);   // the scene
            a3 = -1;
            t9 = lw(u32(a0) + 0x10);
            t9 = lw(u32(t9) + 0x2c);
            a1 = a0;
            if(call.guest(u32(t9),0x3ee050))return;
        L_3ee050:;
            goto L_3ee0c8;
        }
        at = 0x360000;
        v0 = s4 & 0xff;
        a0 = sx32(u32(v0) - 1);
        a1 = lw(0x35ddf8);
        if(s64(a0) >= 0){
            v0 = sx32(u32(a0) << 2);
            v1 = sx32(u32(s5) + u32(v0));
            for(;;){
            L_3ee078:;
                v0 = lw(u32(v1) + 0x5e0);
                v0 = 0 < v0 ? 1 : 0;
                v0 = v0 ^ 1;
                {const bool c=v0 != 0; v0 = sx32(u32(a0) << 2);
                    if(!c){
                        v0 = sx32(u32(v0) + u32(s5));
                        a1 = lw(u32(v0) + 0x5e0);
                        goto L_3ee0a8;
                    }
                }
                a0 = sx32(u32(a0) - 1);
                v1 = sx32(u32(v1) - 4);
                if(s64(a0) < 0)break;
                if(call.checkpoint(32,0x3ee078)){call.left=true;return;}
            }
        }
    L_3ee0a8:;
        at = 0x360000;
        a0 = lw(0x35ddf8);   // the scene
        a2 = s0;
        t9 = lw(u32(a0) + 0x10);
        t9 = lw(u32(t9) + 0x2c);
        a3 = -1;
        if(call.guest(u32(t9),0x3ee0c4))return;
    L_3ee0c4:;
    }
L_3ee0c8:;
    v0 = s0;
L_3ee0d0:;
    ra = ld(u32(sp) + 0xa0);
    call.load128(u32(sp) + 0x90, 30);
    fu[22] = lwu(u32(sp) + 8);
    call.load128(u32(sp) + 0x80, 23);
    fu[21] = lwu(u32(sp) + 4);
    call.load128(u32(sp) + 0x70, 22);
    fu[20] = lwu(u32(sp));
    call.load128(u32(sp) + 0x60, 21);
    call.load128(u32(sp) + 0x50, 20);
    call.load128(u32(sp) + 0x40, 19);
    call.load128(u32(sp) + 0x30, 18);
    call.load128(u32(sp) + 0x20, 17);
    call.load128(u32(sp) + 0x10, 16);
    sp = sx32(u32(sp) + 0xd0);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3ee110[]={
    {0x3ee138,0x384890,true},
};
}
// mod003::fn_3ee110 (mod003 3ee110): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3ee110,"mod003::fn_3ee110",0x27bdfff0u,kSites_3ee110)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3ee110:break;
    case 0x3ee138:goto L_3ee138;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x10);
    at = 0x490000;
    sd(u32(sp), ra);
    a2 = -1;
    v0 = lw(u32(a0) + 0x420);
    v1 = lw(0x48e048);   // the field manager
    v0 = sx32(u32(v0) >> 16);
    a0 = lw(u32(v1) + 4);
    a1 = v0 & 0xffff;
    if(call.direct(0x384890,0x3ee138))return;
L_3ee138:;
    ra = ld(u32(sp));
    sp = sx32(u32(sp) + 0x10);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3ee3d0[]={
    {0x3ee3f0,0},
    {0x3ee404,0x2bedb0},
    {0x3ee418,0},
    {0x3ee444,0x2bedb0},
    {0x3ee458,0},
    {0x3ee47c,0},
    {0x3ee488,0x3b1f80,true},
    {0x3ee494,0x3ecee0,true},
    {0x3ee49c,0x2bedb0},
    {0x3ee4ac,0x120540},
};
}
// mod003::fn_3ee3d0 (mod003 3ee3d0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3ee3d0,"mod003::fn_3ee3d0",0x27bdffc0u,kSites_3ee3d0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3ee3d0:break;
    case 0x3ee3f0:goto L_3ee3f0;
    case 0x3ee404:goto L_3ee404;
    case 0x3ee418:goto L_3ee418;
    case 0x3ee444:goto L_3ee444;
    case 0x3ee458:goto L_3ee458;
    case 0x3ee47c:goto L_3ee47c;
    case 0x3ee488:goto L_3ee488;
    case 0x3ee494:goto L_3ee494;
    case 0x3ee49c:goto L_3ee49c;
    case 0x3ee4ac:goto L_3ee4ac;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x40);
    sd(u32(sp) + 0x30, ra);
    call.save128(u32(sp) + 0x20, 18);
    call.save128(u32(sp) + 0x10, 17);
    s2 = a0;
    call.save128(u32(sp), 16);
    s1 = 0;
    s0 = s2;
    for(;;){
    L_3ee3f0:;
        a0 = lw(u32(s0) + 0x5e0);
        if(a0 != 0){
            if(call.guest(0x2bedb0,0x3ee404))return;
        L_3ee404:;
            a0 = lw(u32(s0) + 0x5e0);
            t9 = lw(u32(a0));
            t9 = lw(u32(t9) + 0x10);
            if(call.guest(u32(t9),0x3ee418))return;
        L_3ee418:;
            sw(u32(s0) + 0x5e0, 0);
        }
        s1 = sx32(u32(s1) + 1);
        v0 = s64(s1) < 8ll ? 1u : 0u;
        s0 = sx32(u32(s0) + 4);
        if(v0 == 0)break;
        if(call.checkpoint(32,0x3ee3f0)){call.left=true;return;}
    }
    a0 = lw(u32(s2) + 0x674);
    if(a0 != 0){
        if(call.guest(0x2bedb0,0x3ee444))return;
    L_3ee444:;
        a0 = lw(u32(s2) + 0x674);
        t9 = lw(u32(a0));
        t9 = lw(u32(t9) + 0x10);
        if(call.guest(u32(t9),0x3ee458))return;
    L_3ee458:;
        sw(u32(s2) + 0x674, 0);
    }
    a0 = lw(u32(s2) + 0x678);
    if(a0 != 0){
        t9 = lw(u32(a0));
        t9 = lw(u32(t9) + 0x10);
        if(call.guest(u32(t9),0x3ee47c))return;
    L_3ee47c:;
        sw(u32(s2) + 0x678, 0);
    }
    a0 = s2;
    if(call.direct(0x3b1f80,0x3ee488))return;
L_3ee488:;
    a0 = s2;
    a1 = 0;
    if(call.direct(0x3ecee0,0x3ee494))return;
L_3ee494:;
    a0 = s2;
    if(call.guest(0x2bedb0,0x3ee49c))return;
L_3ee49c:;
    at = 0x360000;
    a0 = lw(0x35dda8);
    a1 = s2;
    if(call.guest(0x120540,0x3ee4ac))return;
L_3ee4ac:;
    ra = ld(u32(sp) + 0x30);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x40);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3ee4d0[]={
    {0x3ee50c,0x2f1970},
    {0x3ee52c,0},
    {0x3ee54c,0},
    {0x3ee56c,0},
    {0x3ee58c,0},
    {0x3ee5a0,0},
    {0x3ee5a8,0x3ece10,true},
    {0x3ee650,0x2f1980},
    {0x3ee68c,0x2f1980},
    {0x3ee6fc,0x3b1f80,true},
};
}
// mod003::fn_3ee4d0 (mod003 3ee4d0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3ee4d0,"mod003::fn_3ee4d0",0x27bdffb0u,kSites_3ee4d0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3ee4d0:break;
    case 0x3ee50c:goto L_3ee50c;
    case 0x3ee52c:goto L_3ee52c;
    case 0x3ee54c:goto L_3ee54c;
    case 0x3ee56c:goto L_3ee56c;
    case 0x3ee58c:goto L_3ee58c;
    case 0x3ee5a0:goto L_3ee5a0;
    case 0x3ee5a8:goto L_3ee5a8;
    case 0x3ee650:goto L_3ee650;
    case 0x3ee68c:goto L_3ee68c;
    case 0x3ee6fc:goto L_3ee6fc;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x50);
    sd(u32(sp) + 0x40, ra);
    call.save128(u32(sp) + 0x30, 19);
    call.save128(u32(sp) + 0x20, 18);
    s3 = a0;
    call.save128(u32(sp) + 0x10, 17);
    s2 = a1;
    call.save128(u32(sp), 16);
    s1 = a2;
    a1 = lw(u32(a0) + 0x60c);
    s0 = a3;
    if(s64(a1) > 0){
        at = 0x360000;
        a0 = lw(0x35e170);   // the display record
        if(call.guest(0x2f1970,0x3ee50c))return;
    L_3ee50c:;
        sw(u32(s3) + 0x60c, 0);
    }
    v0 = lw(u32(s3) + 0x610);
    if(v0 != 0){
        t9 = lw(u32(v0) + 0x20);
        t9 = lw(u32(t9) + 0x10);
        a0 = sx32(u32(v0) + 0x20);
        if(call.guest(u32(t9),0x3ee52c))return;
    L_3ee52c:;
        sw(u32(s3) + 0x610, 0);
    }
    v0 = lw(u32(s3) + 0x614);
    if(v0 != 0){
        t9 = lw(u32(v0) + 0x20);
        t9 = lw(u32(t9) + 0x10);
        a0 = sx32(u32(v0) + 0x20);
        if(call.guest(u32(t9),0x3ee54c))return;
    L_3ee54c:;
        sw(u32(s3) + 0x614, 0);
    }
    v0 = lw(u32(s3) + 0x618);
    if(v0 != 0){
        t9 = lw(u32(v0) + 0x20);
        t9 = lw(u32(t9) + 0x10);
        a0 = sx32(u32(v0) + 0x20);
        if(call.guest(u32(t9),0x3ee56c))return;
    L_3ee56c:;
        sw(u32(s3) + 0x618, 0);
    }
    v0 = lw(u32(s3) + 0x61c);
    if(v0 != 0){
        t9 = lw(u32(v0) + 0x20);
        t9 = lw(u32(t9) + 0x10);
        a0 = sx32(u32(v0) + 0x20);
        if(call.guest(u32(t9),0x3ee58c))return;
    L_3ee58c:;
        sw(u32(s3) + 0x61c, 0);
    }
    t9 = lw(u32(s3) + 0x54c);
    t9 = lw(u32(t9) + 0x38);
    a0 = sx32(u32(s3) + 0x53c);
    if(call.guest(u32(t9),0x3ee5a0))return;
L_3ee5a0:;
    a0 = s3;
    if(call.direct(0x3ece10,0x3ee5a8))return;
L_3ee5a8:;
    sw(u32(s3) + 0x600, 0);
    v0 = -2;
    sw(u32(s3) + 0x608, 0);
    v1 = 0;
    a0 = lbu(u32(s3) + 0x68e);
    v0 = a0 & v0;
    v0 = v0 | v1;
    sb(u32(s3) + 0x68e, u32(v0));
    if(s1 != 0){
        sw(u32(s3) + 0x608, u32(s1));
        v0 = -3;
        a0 = lbu(u32(s3) + 0x68e);
        v1 = 2;
        v0 = a0 & v0;
        v0 = v0 | v1;
        sb(u32(s3) + 0x68e, u32(v0));
    }else{
        a0 = lbu(u32(s3) + 0x68e);
        v0 = -3;
        v1 = 0;
        v0 = a0 & v0;
        v0 = v0 | v1;
        sb(u32(s3) + 0x68e, u32(v0));
    }
    if(s2 != 0){
        sw(u32(s3) + 0x600, u32(s2));
        v1 = lw(u32(s3) + 0x600);
        if(v1 == 0) goto L_3ee690;
        v0 = lw(u32(s3) + 0x60c);
        if(s64(v0) > 0) goto L_3ee690;
        v0 = lw(u32(v1) + 4);
        at = 0x360000;
        if(v0 != 0){
            a1 = sx32(u32(v1) + u32(v0));
            a0 = lw(0x35e170);   // the display record
            a2 = 1;
            a3 = 11;
            t0 = 12;
            if(call.guest(0x2f1980,0x3ee650))return;
        L_3ee650:;
            sw(u32(s3) + 0x60c, u32(v0));
            goto L_3ee690;
        }
        v0 = lbu(u32(s3) + 0x68e);
        v0 = v0 << 62;
        v0 = v0 >> 63;
        if(v0 == 0) goto L_3ee690;
        a1 = lw(u32(s3) + 0x608);
        at = 0x360000;
        if(a1 == 0) goto L_3ee690;
        a2 = 1;
        a0 = lw(0x35e170);   // the display record
        a3 = 11;
        t0 = 12;
        if(call.guest(0x2f1980,0x3ee68c))return;
    L_3ee68c:;
        sw(u32(s3) + 0x60c, u32(v0));
    }
L_3ee690:;
    if(s0 == 0){
        sw(u32(s3) + 0x14, 0);
        v0 = -2;
        sw(u32(s3) + 0x1c, 0);
        v1 = 0;
        sw(u32(s3) + 0x18, 0);
        a0 = lbu(u32(s3) + 0x538);
        v0 = a0 & v0;
        v0 = v0 | v1;
        sb(u32(s3) + 0x538, u32(v0));
        sw(u32(s3) + 0x420, 0);
    }
    call.save128(u32(s3) + 0x5c0, 0);
    call.save128(u32(s3) + 0x5d0, 0);
    v0 = 0;
    sw(u32(s3) + 0x688, 0);
    v1 = 0;
    sw(u32(s3) + 0x680, 0);
    v0 = -5;
    a1 = lbu(u32(s3) + 0x68e);
    a0 = s3;
    v0 = a1 & v0;
    v0 = v0 | v1;
    sb(u32(s3) + 0x68e, u32(v0));
    sw(u32(s3) + 0x684, 0);
    sb(u32(s3) + 0x68d, 0);
    if(call.direct(0x3b1f80,0x3ee6fc))return;
L_3ee6fc:;
    ra = ld(u32(sp) + 0x40);
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x50);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3ee720[]={
    {0x3ee770,0},
    {0x3ee794,0},
    {0x3ee7b4,0},
    {0x3ee7d4,0},
    {0x3ee7ec,0x2f1970},
    {0x3ee800,0},
    {0x3ee81c,0x2bfd80},
    {0x3ee848,0x2bedb0},
    {0x3ee880,0x100b30},
};
}
// mod003::fn_3ee720 (mod003 3ee720): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3ee720,"mod003::fn_3ee720",0x27bdffd0u,kSites_3ee720)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3ee720:break;
    case 0x3ee770:goto L_3ee770;
    case 0x3ee794:goto L_3ee794;
    case 0x3ee7b4:goto L_3ee7b4;
    case 0x3ee7d4:goto L_3ee7d4;
    case 0x3ee7ec:goto L_3ee7ec;
    case 0x3ee800:goto L_3ee800;
    case 0x3ee81c:goto L_3ee81c;
    case 0x3ee848:goto L_3ee848;
    case 0x3ee880:goto L_3ee880;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    s1 = a0;
    s0 = a1;
    if(s1 != 0){
        v1 = 0x160000;
        v0 = 0x160000;
        v1 = 0x1620e0;
        v0 = 0x162104;
        sw(u32(s1), u32(v1));
        sw(u32(s1) + 0x54c, u32(v0));
        v0 = lw(u32(s1) + 0x610);
        if(v0 != 0){
            t9 = lw(u32(v0) + 0x20);
            t9 = lw(u32(t9) + 0x10);
            a0 = sx32(u32(v0) + 0x20);
            if(call.guest(u32(t9),0x3ee770))return;
        L_3ee770:;
            sw(u32(s1) + 0x610, 0);
        }
        v0 = lw(u32(s1) + 0x614);
        if(v0 != 0){
            t9 = lw(u32(v0) + 0x20);
            t9 = lw(u32(t9) + 0x10);
            a0 = sx32(u32(v0) + 0x20);
            if(call.guest(u32(t9),0x3ee794))return;
        L_3ee794:;
            sw(u32(s1) + 0x614, 0);
        }
        v0 = lw(u32(s1) + 0x618);
        if(v0 != 0){
            t9 = lw(u32(v0) + 0x20);
            t9 = lw(u32(t9) + 0x10);
            a0 = sx32(u32(v0) + 0x20);
            if(call.guest(u32(t9),0x3ee7b4))return;
        L_3ee7b4:;
            sw(u32(s1) + 0x618, 0);
        }
        v0 = lw(u32(s1) + 0x61c);
        if(v0 != 0){
            t9 = lw(u32(v0) + 0x20);
            t9 = lw(u32(t9) + 0x10);
            a0 = sx32(u32(v0) + 0x20);
            if(call.guest(u32(t9),0x3ee7d4))return;
        L_3ee7d4:;
            sw(u32(s1) + 0x61c, 0);
        }
        a1 = lw(u32(s1) + 0x60c);
        at = 0x360000;
        if(s64(a1) > 0){
            a0 = lw(0x35e170);   // the display record
            if(call.guest(0x2f1970,0x3ee7ec))return;
        L_3ee7ec:;
            sw(u32(s1) + 0x60c, 0);
        }
        t9 = lw(u32(s1) + 0x54c);
        t9 = lw(u32(t9) + 0x38);
        a0 = sx32(u32(s1) + 0x53c);
        if(call.guest(u32(t9),0x3ee800))return;
    L_3ee800:;
        a0 = sx32(u32(s1) + 0x53c);
        v0 = 0x160000;
        if(a0 != 0){
            a1 = 0;
            v0 = 0x15d330;
            sw(u32(s1) + 0x54c, u32(v0));
            if(call.guest(0x2bfd80,0x3ee81c))return;
        L_3ee81c:;
        }
        v0 = 0x160000;
        if(s1 != 0){
            v0 = 0x15f1b0;
            sw(u32(s1), u32(v0));
            if(s1 == 0) goto L_3ee868;
            v0 = 0x160000;
            a0 = s1;
            v0 = 0x15bf00;
            sw(u32(s1), u32(v0));
            if(call.guest(0x2bedb0,0x3ee848))return;
        L_3ee848:;
            v0 = 0x160000;
            if(s1 == 0) goto L_3ee868;
            v0 = 0x15bef0;
            sw(u32(s1), u32(v0));
            if(s1 == 0) goto L_3ee868;
            v0 = 0x160000;
            v0 = 0x15bee0;
            sw(u32(s1), u32(v0));
        }
    L_3ee868:;
        v0 = s0 << 48;
        v0 = static_cast<uint64_t>(s64(v0) >> 48);
        a0 = s1;
        if(s64(v0) <= 0) goto L_3ee880;
        if(call.guest(0x100b30,0x3ee880))return;
    }
L_3ee880:;
    v0 = s1;
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3ee8a0[]={
    {0x3ee950,0x2bfe10},
    {0x3ee9c8,0x3e8fb0,true},
    {0x3eea04,0x132e40},
    {0x3eea14,0x132e40},
    {0x3eea48,0x3c0e60,true},
    {0x3eea50,0},
    {0x3eea5c,0x100ab0},
    {0x3eea70,0x4491a0,true},
    {0x3eea94,0x2f1b30},
    {0x3eeab8,0},
    {0x3eeac4,0x100ab0},
    {0x3eead4,0x449d00,true},
    {0x3eeb1c,0x2f1b30},
};
}
// mod003::fn_3ee8a0 (mod003 3ee8a0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3ee8a0,"mod003::fn_3ee8a0",0x27bdffb0u,kSites_3ee8a0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3ee8a0:break;
    case 0x3ee950:goto L_3ee950;
    case 0x3ee9c8:goto L_3ee9c8;
    case 0x3eea04:goto L_3eea04;
    case 0x3eea14:goto L_3eea14;
    case 0x3eea48:goto L_3eea48;
    case 0x3eea50:goto L_3eea50;
    case 0x3eea5c:goto L_3eea5c;
    case 0x3eea70:goto L_3eea70;
    case 0x3eea94:goto L_3eea94;
    case 0x3eeab8:goto L_3eeab8;
    case 0x3eeac4:goto L_3eeac4;
    case 0x3eead4:goto L_3eead4;
    case 0x3eeb1c:goto L_3eeb1c;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x50);
    v0 = 0x160000;
    sd(u32(sp) + 0x40, ra);
    v1 = 0x160000;
    call.save128(u32(sp) + 0x30, 19);
    a3 = 0x160000;
    call.save128(u32(sp) + 0x20, 18);
    v0 = 0x15bee0;
    call.save128(u32(sp) + 0x10, 17);
    v1 = 0x15bef0;
    call.save128(u32(sp), 16);
    s3 = a0;
    sw(u32(a0), u32(v0));
    a3 = 0x15f1b0;
    sw(u32(a0), u32(v1));
    v0 = 0x160000;
    sw(u32(a0) + 4, 0);
    a2 = 0;
    v0 = 0x15bf00;
    sw(u32(a0) + 8, 0);
    sw(u32(a0), u32(v0));
    a1 = -2;
    sb(u32(a0) + 0xe, 0);
    v0 = -3;
    sb(u32(a0) + 0xf, 0);
    v1 = 0;
    sw(u32(a0) + 0x10, 0);
    s0 = sx32(u32(s3) + 0x53c);
    sw(u32(a0), u32(a3));
    sw(u32(a0) + 0x14, 0);
    sw(u32(a0) + 0x1c, 0);
    sw(u32(a0) + 0x18, 0);
    sw(u32(a0) + 0x420, 0);
    sw(u32(a0) + 0x424, 0);
    a3 = lbu(u32(a0) + 0x538);
    a1 = a3 & a1;
    a1 = a1 | a2;
    sb(u32(a0) + 0x538, u32(a1));
    a1 = lbu(u32(a0) + 0x538);
    v0 = a1 & v0;
    v0 = v0 | v1;
    sb(u32(a0) + 0x538, u32(v0));
    a0 = s0;
    if(call.guest(0x2bfe10,0x3ee950))return;
L_3ee950:;
    v0 = 0x160000;
    v1 = 0x160000;
    v0 = 0x15d330;
    v1 = 0x1620e0;
    sw(u32(s0) + 0x10, u32(v0));
    a1 = -2;
    v0 = 0x160000;
    sw(u32(s3), u32(v1));
    v0 = 0x162104;
    a2 = 0;
    sw(u32(s3) + 0x54c, u32(v0));
    v1 = 0;
    sw(u32(s3) + 0x600, 0);
    v0 = -3;
    sw(u32(s3) + 0x60c, 0);
    a0 = s3;
    sw(u32(s3) + 0x610, 0);
    sw(u32(s3) + 0x614, 0);
    sw(u32(s3) + 0x618, 0);
    sw(u32(s3) + 0x61c, 0);
    sw(u32(s3) + 0x608, 0);
    a3 = lbu(u32(s3) + 0x68e);
    a1 = a3 & a1;
    a1 = a1 | a2;
    sb(u32(s3) + 0x68e, u32(a1));
    a1 = lbu(u32(s3) + 0x68e);
    v0 = a1 & v0;
    v0 = v0 | v1;
    sb(u32(s3) + 0x68e, u32(v0));
    if(call.direct(0x3e8fb0,0x3ee9c8))return;
L_3ee9c8:;
    sw(u32(s3) + 0x5e0, 0);
    a0 = sx32(u32(s3) + 0x624);
    sw(u32(s3) + 0x5e4, 0);
    a1 = 0;
    sw(u32(s3) + 0x5e8, 0);
    a2 = 0x28;
    sw(u32(s3) + 0x5ec, 0);
    sw(u32(s3) + 0x5f0, 0);
    sw(u32(s3) + 0x5f4, 0);
    sw(u32(s3) + 0x5f8, 0);
    sw(u32(s3) + 0x5fc, 0);
    sw(u32(s3) + 0x674, 0);
    sw(u32(s3) + 0x620, 0);
    sw(u32(s3) + 0x678, 0);
    if(call.guest(0x132e40,0x3eea04))return;   // memset
L_3eea04:;
    a0 = sx32(u32(s3) + 0x64c);
    a1 = 0;
    a2 = 0x28;
    if(call.guest(0x132e40,0x3eea14))return;   // memset
L_3eea14:;
    sw(u32(s3) + 0x680, 0);
    v0 = 0;
    sb(u32(s3) + 0x68c, 0);
    v1 = 0;
    a1 = lbu(u32(s3) + 0x68e);
    v0 = -5;
    a0 = s3;
    v0 = a1 & v0;
    v0 = v0 | v1;
    sb(u32(s3) + 0x68e, u32(v0));
    sw(u32(s3) + 0x684, 0);
    sb(u32(s3) + 0x68d, 0);
    if(call.direct(0x3c0e60,0x3eea48))return;
L_3eea48:;
    s2 = 0;
    s0 = 0;
    for(;;){
    L_3eea50:;
        a0 = 0x2a0;
        a1 = 0;
        if(call.guest(0x100ab0,0x3eea5c))return;   // operator new
    L_3eea5c:;
        s1 = v0;
        a0 = s1;
        if(s1 != 0){
            if(call.direct(0x4491a0,0x3eea70))return;
        L_3eea70:;
            s1 = v0;
        }
        sw(u32(s1) + 0x298, u32(s2));
        a1 = s1;
        if(s1 != 0){
            a1 = sx32(u32(a1) + 0x20);
        }
        at = 0x360000;
        a0 = lw(0x35e170);   // the display record
        if(call.guest(0x2f1b30,0x3eea94))return;
    L_3eea94:;
        v0 = sx32(u32(s3) + u32(s0));
        s2 = sx32(u32(s2) + 1);
        sw(u32(v0) + 0x624, u32(s1));
        v0 = s64(s2) < 2ll ? 1u : 0u;
        s0 = sx32(u32(s0) + 0x14);
        if(v0 == 0)break;
        if(call.checkpoint(32,0x3eea50)){call.left=true;return;}
    }
    s2 = 0;
    s0 = 0;
    for(;;){
    L_3eeab8:;
        a0 = 0x290;
        a1 = 0;
        if(call.guest(0x100ab0,0x3eeac4))return;   // operator new
    L_3eeac4:;
        s1 = v0;
        if(v0 != 0){
            a0 = s1;
            if(call.direct(0x449d00,0x3eead4))return;
        L_3eead4:;
            v1 = 0x160000;
            v0 = 0x160000;
            v1 = 0x165d30;
            v0 = 0x165d4c;
            sw(u32(s1) + 0x10, u32(v1));
            v1 = 0x160000;
            sw(u32(s1) + 0x20, u32(v0));
            v1 = 0x165dc8;
            v0 = 0x4016;
            sw(u32(s1) + 0xb0, u32(v1));
            sh(u32(s1) + 0x8c, u32(v0));
        }
        a1 = s1;
        if(s1 != 0){
            a1 = sx32(u32(a1) + 0x20);
        }
        at = 0x360000;
        a0 = lw(0x35e170);   // the display record
        if(call.guest(0x2f1b30,0x3eeb1c))return;
    L_3eeb1c:;
        v0 = sx32(u32(s3) + u32(s0));
        s2 = sx32(u32(s2) + 1);
        sw(u32(v0) + 0x64c, u32(s1));
        v0 = s64(s2) < 2ll ? 1u : 0u;
        s0 = sx32(u32(s0) + 0x14);
        if(v0 == 0)break;
        if(call.checkpoint(32,0x3eeab8)){call.left=true;return;}
    }
    v0 = s3;
    ra = ld(u32(sp) + 0x40);
    call.load128(u32(sp) + 0x30, 19);
    call.load128(u32(sp) + 0x20, 18);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x50);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3eeb60[]={
    {0x3eebc4,0x2ef4d0},
    {0x3eebd4,0x2f3320},
    {0x3eec0c,0x2f0de0},
    {0x3eec18,0x2ecdd0},
    {0x3eec30,0x100b30},
};
}
// mod003::fn_3eeb60 (mod003 3eeb60): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3eeb60,"mod003::fn_3eeb60",0x27bdffd0u,kSites_3eeb60)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3eeb60:break;
    case 0x3eebc4:goto L_3eebc4;
    case 0x3eebd4:goto L_3eebd4;
    case 0x3eec0c:goto L_3eec0c;
    case 0x3eec18:goto L_3eec18;
    case 0x3eec30:goto L_3eec30;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    s1 = a0;
    s0 = a1;
    if(s1 != 0){
        v1 = 0x160000;
        v0 = 0x160000;
        v1 = 0x165e30;
        v0 = 0x165e4c;
        sw(u32(s1) + 0x10, u32(v1));
        v1 = 0x160000;
        sw(u32(s1) + 0x20, u32(v0));
        v1 = 0x165ec8;
        v0 = sx32(u32(s1) + 0x230);
        sw(u32(s1) + 0xb0, u32(v1));
        if(v0 != 0){
            v0 = 0x160000;
            a0 = sx32(u32(s1) + 0x270);
            v0 = 0x165e00;
            sw(u32(s1) + 0x230, u32(v0));
            if(a0 != 0){
                a1 = 0;
                if(call.guest(0x2ef4d0,0x3eebc4))return;
            L_3eebc4:;
            }
            a0 = sx32(u32(s1) + 0x230);
            a1 = 0;
            if(call.guest(0x2f3320,0x3eebd4))return;
        L_3eebd4:;
        }
        v0 = 0x160000;
        if(s1 != 0){
            v1 = 0x160000;
            v0 = 0x165f00;
            v1 = 0x165f1c;
            sw(u32(s1) + 0x10, u32(v0));
            a0 = sx32(u32(s1) + 0x108);
            v0 = 0x160000;
            sw(u32(s1) + 0x20, u32(v1));
            v0 = 0x165f98;
            a1 = -1;
            sw(u32(s1) + 0xb0, u32(v0));
            if(call.guest(0x2f0de0,0x3eec0c))return;
        L_3eec0c:;
            a0 = s1;
            a1 = 0;
            if(call.guest(0x2ecdd0,0x3eec18))return;
        }
    L_3eec18:;
        v0 = s0 << 48;
        v0 = static_cast<uint64_t>(s64(v0) >> 48);
        a0 = s1;
        if(s64(v0) <= 0) goto L_3eec30;
        if(call.guest(0x100b30,0x3eec30))return;
    }
L_3eec30:;
    v0 = s1;
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3eeca0[]={
    {0x3eece8,0x384890,true},
    {0x3eecfc,0x2bedb0},
    {0x3eed0c,0},
    {0x3eed28,0},
    {0x3eed50,0x266e30},
    {0x3eed98,0x266e30},
    {0x3eedd0,0x3ef620,true},
};
}
// mod003::fn_3eeca0 (mod003 3eeca0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3eeca0,"mod003::fn_3eeca0",0x27bdffd0u,kSites_3eeca0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3eeca0:break;
    case 0x3eece8:goto L_3eece8;
    case 0x3eecfc:goto L_3eecfc;
    case 0x3eed0c:goto L_3eed0c;
    case 0x3eed28:goto L_3eed28;
    case 0x3eed50:goto L_3eed50;
    case 0x3eed98:goto L_3eed98;
    case 0x3eedd0:goto L_3eedd0;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    v0 = lbu(u32(a0) + 0x75);
    v0 = v0 << 62;
    v0 = v0 >> 63;
    s0 = a0;
    if(v0 == 0){
        v0 = lbu(u32(s0) + 0x58);
        v0 = v0 & 1;
        at = 0x490000;
        if(v0 != 0) goto L_3eedc8;
        a1 = lw(u32(s0) + 0x60);
        v0 = lw(0x48e048);   // the field manager
        a0 = lw(u32(v0) + 4);
        a2 = -1;
        if(call.direct(0x384890,0x3eece8))return;
    L_3eece8:;
        s1 = v0;
        a0 = s0;
        if(s1 == 0){
            if(call.guest(0x2bedb0,0x3eecfc))return;
        L_3eecfc:;
            t9 = lw(u32(s0));
            t9 = lw(u32(t9) + 0x10);
            a0 = s0;
            if(call.guest(u32(t9),0x3eed0c))return;
        L_3eed0c:;
            goto L_3eedd0;
        }
        t9 = lw(u32(s1));
        t9 = lw(u32(t9) + 0x2c);
        a0 = s1;
        if(call.guest(u32(t9),0x3eed28))return;
    L_3eed28:;
        if(v0 == 0) goto L_3eedd0;
        v1 = lb(u32(s0) + 0x64);
        if(v1 != 0){
            a0 = lw(u32(s1) + 0x104);
            a1 = sx32(u32(s0) + 0x64);
            if(a0 == 0) goto L_3eedd0;
            if(call.guest(0x266e30,0x3eed50))return;
        L_3eed50:;
            sw(u32(s0) + 0x5c, u32(v0));
            v1 = lw(u32(s0) + 0x5c);
            if(v1 != 0) goto L_3eedb0;
            goto L_3eedd0;
        }
        v0 = lw(u32(s1) + 0x18);
        v0 = v0 & 0x100;
        if(v0 != 0){
            v0 = lw(u32(s1) + 0x3d0);
            sw(u32(s0) + 0x5c, u32(v0));
        }else{
            a0 = lw(u32(s1) + 0x104);
            a1 = 0x490000;
            a1 = 0x48d678;
            if(call.guest(0x266e30,0x3eed98))return;
        L_3eed98:;
            sw(u32(s0) + 0x5c, u32(v0));
            v0 = lw(u32(s0) + 0x5c);
            if(v0 != 0) goto L_3eedb0;
            v0 = lw(u32(s1) + 0x108);
            sw(u32(s0) + 0x5c, u32(v0));
        }
    L_3eedb0:;
        a0 = lbu(u32(s0) + 0x75);
        v0 = -3;
        v1 = 2;
        v0 = a0 & v0;
        v0 = v0 | v1;
        sb(u32(s0) + 0x75, u32(v0));
    }
L_3eedc8:;
    a0 = s0;
    if(call.direct(0x3ef620,0x3eedd0))return;
L_3eedd0:;
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3eedf0[]={
    {0x3eee30,0x132c88},
    {0x3eee48,0x132e40},
};
}
// mod003::fn_3eedf0 (mod003 3eedf0): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3eedf0,"mod003::fn_3eedf0",0x27bdffe0u,kSites_3eedf0)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3eedf0:break;
    case 0x3eee30:goto L_3eee30;
    case 0x3eee48:goto L_3eee48;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    sw(u32(a0) + 0x14, u32(a1));
    s0 = a0;
    v0 = lw(u32(a2) + 0x14);
    sw(u32(a0) + 0x60, u32(v0));
    sw(u32(a0) + 0x18, u32(t0));
    sw(u32(a0) + 0x2c, u32(t1));
    sw(u32(a0) + 0x30, u32(t2));
    sw(u32(a0) + 0x34, u32(t3));
    if(a3 != 0){
        a1 = a3;
        a0 = sx32(u32(s0) + 0x64);
        a2 = 0x10;
        if(call.guest(0x132c88,0x3eee30))return;
    L_3eee30:;
    }else{
        a0 = sx32(u32(s0) + 0x64);
        a1 = 0;
        a2 = 0x10;
        if(call.guest(0x132e40,0x3eee48))return;   // memset
    }
L_3eee48:;
    sb(u32(s0) + 0x74, 0);
    a1 = lbu(u32(s0) + 0x75);
    v1 = -2;
    a0 = 1;
    v1 = a1 & v1;
    v1 = v1 | a0;
    sb(u32(s0) + 0x75, u32(v1));
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3eee80[]={
    {0x3eeee0,0x266e30},
    {0x3eeef8,0x2bedb0},
    {0x3eef08,0},
    {0x3eef30,0x3ef620,true},
};
}
// mod003::fn_3eee80 (mod003 3eee80): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3eee80,"mod003::fn_3eee80",0x27bdffe0u,kSites_3eee80)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3eee80:break;
    case 0x3eeee0:goto L_3eeee0;
    case 0x3eeef8:goto L_3eeef8;
    case 0x3eef08:goto L_3eef08;
    case 0x3eef30:goto L_3eef30;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x20);
    sd(u32(sp) + 0x10, ra);
    call.save128(u32(sp), 16);
    v1 = lbu(u32(a0) + 0x75);
    v1 = v1 << 62;
    v1 = v1 >> 63;
    s0 = a0;
    if(v1 == 0){
        v1 = lw(u32(s0) + 0x5c);
        if(v1 == 0){
            v1 = lb(u32(s0) + 0x64);
            at = 0x490000;
            if(v1 == 0) goto L_3eef10;
            v1 = lw(0x48e048);   // the field manager
            v1 = lw(u32(v1) + 8);
            v1 = lw(u32(v1) + 0xc4);
            if(v1 == 0) goto L_3eef30;
            a0 = lw(u32(v1) + 0x104);
            a1 = sx32(u32(s0) + 0x64);
            if(a0 == 0) goto L_3eef30;
            if(call.guest(0x266e30,0x3eeee0))return;
        L_3eeee0:;
            sw(u32(s0) + 0x5c, u32(v0));
            v0 = lw(u32(s0) + 0x5c);
            a0 = s0;
            if(v0 != 0) goto L_3eef10;
            if(call.guest(0x2bedb0,0x3eeef8))return;
        L_3eeef8:;
            t9 = lw(u32(s0));
            t9 = lw(u32(t9) + 0x10);
            a0 = s0;
            if(call.guest(u32(t9),0x3eef08))return;
        L_3eef08:;
            goto L_3eef30;
        }
    L_3eef10:;
        a0 = lbu(u32(s0) + 0x75);
        v0 = -3;
        v1 = 2;
        v0 = a0 & v0;
        v0 = v0 | v1;
        sb(u32(s0) + 0x75, u32(v0));
    }
    a0 = s0;
    if(call.direct(0x3ef620,0x3eef30))return;
L_3eef30:;
    ra = ld(u32(sp) + 0x10);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x20);
    return;
}

namespace {
constexpr vp2s::decomp::Site kSites_3eef80[]={
    {0x3eefc0,0x132c88},
    {0x3eefd8,0x132e40},
};
}
// mod003::fn_3eef80 (mod003 3eef80): lifted by tools/vp2_decomp_lift.py
VP2S_RESUMABLE(0x3eef80,"mod003::fn_3eef80",0x27bdffd0u,kSites_3eef80)
{
    VP2S_LIFTED_NAMES;
    switch(call.resumedAt){
    case 0x3eef80:break;
    case 0x3eefc0:goto L_3eefc0;
    case 0x3eefd8:goto L_3eefd8;
    default:std::abort();
    }
    sp = sx32(u32(sp) - 0x30);
    sd(u32(sp) + 0x20, ra);
    call.save128(u32(sp) + 0x10, 17);
    call.save128(u32(sp), 16);
    s1 = a0;
    sw(u32(a0) + 0x14, u32(a1));
    s0 = a2;
    sw(u32(a0) + 0x18, u32(t0));
    sw(u32(a0) + 0x2c, u32(t1));
    sw(u32(a0) + 0x30, u32(t2));
    sw(u32(a0) + 0x34, u32(t3));
    if(a3 != 0){
        a1 = a3;
        a0 = sx32(u32(s1) + 0x64);
        a2 = 0x10;
        if(call.guest(0x132c88,0x3eefc0))return;
    L_3eefc0:;
    }else{
        a0 = sx32(u32(s1) + 0x64);
        a1 = 0;
        a2 = 0x10;
        if(call.guest(0x132e40,0x3eefd8))return;   // memset
    }
L_3eefd8:;
    sb(u32(s1) + 0x74, 0);
    sw(u32(s1) + 0x5c, u32(s0));
    v1 = -2;
    a1 = lbu(u32(s1) + 0x75);
    a0 = 1;
    v1 = a1 & v1;
    v1 = v1 | a0;
    sb(u32(s1) + 0x75, u32(v1));
    ra = ld(u32(sp) + 0x20);
    call.load128(u32(sp) + 0x10, 17);
    call.load128(u32(sp), 16);
    sp = sx32(u32(sp) + 0x30);
    return;
}
