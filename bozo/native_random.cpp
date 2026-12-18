#include "decomp/guest_bytes.h"
#include "native_cast.h"
#include "native_random.h"
#include "bozo/ee/dispatcher.h"
#include <stdexcept>
#include <cstdio>
#include <cstring>
#include <map>
#include <optional>
namespace vp2s {
bool nativeRandomSeed(uint8_t *,R5900Context *ctx,Runtime *rt,uint32_t pc){
    if(pc!=0x29e20c && pc!=0x29e210 && pc!=0x29e214)return false;
    auto *dispatcher=rt?vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services):nullptr;
    auto *owner=dispatcher?vp2s::nativeCast<RandomOwner>(&dispatcher->host()):nullptr;
    if(!ctx || !owner)throw std::runtime_error("native procedural random initialization requires per-run ownership");
    if(pc==0x29e20c){owner->proceduralRandom().seed(ctx->r[2].uw[0]);std::fprintf(stderr,"[vp2s:random] seeded %06x\n",owner->proceduralRandom().bits());}
    // Following initialization/read instructions are retired. The read has no
    // game-data output; no VU vector, random register or pipeline is retained.
    // Every procedural consumer remains guarded until lowered to this stream.
    return true;
}
// RNEXT.x vf31 (4b1f043c) advances the stream and puts it in vf31.x; the QMFC2(.I) that
// follows moves vf31 into a GPR. Each listed site's compiled code reads only that GPR's low
// word (mtc1), the random float in [1, 2); the other lanes are written 0 (RNEXT writes x only
// and those lanes are never read there).
//   mod028 4a45d8 / 4a45dc (v1): the angle 2 pi (r - 1) of a battle effect's random turn.
//   mod028 4a41b0 (the same effect spawn), nine more v1 pairs: its size 1 + (r - 1)/4, the
//   offset direction and length, and the turn vector (each v1 read only by an mtc1, checked offline).
bool nativeRandomNext(uint8_t *,R5900Context *ctx,Runtime *rt,uint32_t pc){
    struct Site{uint32_t next,move;unsigned reg;};
    // mod001 2439f0 (the general particle emitter's step, class 154810): its program opcodes 0x20..0x29
    // and the jitter (+132 = 1) draw this way; each QMFC2.I target (a0, a1 or v1) is read only by an
    // mtc1 before it is written again (checked offline over the whole function).
    // mod028 4a73b0 (constructor of battle class 173010, frame 72200): a0 = r, read only by the mtc1 at 4a7434;
    // +3d4 = 0.13865 + 0.17453 (r - 1). The branch at 4a7464 returns without reading a0. Four more
    // there: 4a75b4 (a0, mtc1 4a75e0, then a0 = s1): +a0 = 0.9 + 0.3 (r - 1); 4a77ec (v1, mtc1
    // 4a7800): sp+78 = 0.5 - (r - 1); 4a7894 / 4a78dc (v1, mtc1 4a78a8 / 4a78f0): +3d8 = 2 + 5 (r - 1),
    // +3dc = 0.5 + 3 (r - 1). No v1 reader follows any of them before it is written again.
    // mod028 4a7b0c (class 173010, frame 72240): a0 = r, mtc1 4a7be0 (then a0 = s3); int(-201.2 + 507.2 (r - 1)).
    // mod028 3e6b94's victory scatter (battle frame 75420): 3e6c90 / 3e6cc0 (v1, mtc1 3e6ca8 / 3e6cd4): sp+140 and
    // sp+140 again = 0.5 - (r - 1), then normalised with sp+144 = 0 (the normalize25 words); v1 is not read again.
    // mod028 48da30 (the victory's scatter, battle frame 75460): ten draws (a0, a1 or v1), each target read only by
    // the mtc1 after it before it is written again (checked over the function's listing).
    // mod028 48c380 (the victory's burst): 48c5d8 (a0, mtc1 48c5f4; a0 is written again at 48c648 before any read).
    // mod138 532e68 (battle 0x30's effect): four draws, v1 (532e70, mtc1 532e88), v1 (532ed8, mtc1 532ef8, then lui v1), a0 (532f90,
    // mtc1 532fa8), a0 (532fd8, mtc1 532ffc, then addiu a0); none of the targets is read otherwise before it is written again.
    // mod134 5336b8 (battles 0x1c / 0x32): two draws, v1 (5336d8, mtc1 5336fc, then lui v1 at 533708) and v1 (5337b4,
    // mtc1 5337d8, then lui v1 at 5337ec); no branch between, v1 is not read otherwise.
    // mod028 48d7e4 (battle 0x18 started with flags 0x0300, frame ~63400): v1 = r, read only by the mtc1 at 48d800
    // (f3 = r; sp+34 = sp+44 - 0.25 (r - 1)); v1 is not read again before the lui at 48d86c.
    // mod164 (slot 0x532200, battles 0xba / 0xbb): its 21 draws (532e70 is listed below with another module's); each target
    // is read only by the next mtc1 before it is written again or the code branches to where it is written first (a scan of
    // the module, the four branching ones checked by hand: 532d00, 533b80, 533e8c, 535f40; 533ffc's v1 waits across a call).
    // mod166 (slot 0x532200, field encounter 0xd7 on map 423) 5335dc: one draw, v1 (mtc1 533608 makes r - 1, then lui v1
    // at 53361c). mod211 (slot 0x53a380, the same encounter) 53b75c: the same draw (mtc1 53b788, lui v1 at 53b79c).
    // mod157 (slot 0x532200, scripted battle 0x73) 53373c / 533774 / 5337ac and mod139 (same slot, encounter 0x79) 532c48 /
    // 532c8c / 532d84: v1 each time, read only by one mtc1 before it is written again (strong-party sweep 2026-11-27).
    // mod028 4849b4 (a battle effect's jitter): three v1 draws (4849d8 / 4849f8 / 484a18), each read only by the mtc1 after it
    // (sp+10.. = r - 1); v1 is not read again before the +20 method call. mod028 495c70: three v1 draws (495c90 / 495cb8 /
    // 495ce0), each read only by the next mtc1 (r - 1.5), then v1 = s0+5d0 is written before any read.
    // mod028 48d510 (48d6a4) and 49cee0 (49db68 / 49dba8 / 49dbe8): v1 draws, each read only by the next mtc1 before calls
    // and later writes (checked over the listings).
    // mod068 (5273e0: six draws, 527e80: three), mod112, mod152, mod169, mod194, mod202, mod214 (field encounter effects): each
    // target (v1, or a1 before the object's +28 getter, which takes a0 only) is read only by the mtc1 after it before it is
    // written again or a call (checked over the listings).
    // mod047 5169a8 (map 468): s3 = r, read only by the mtc1 at 5169b8; the loop's head (lw 516930) or the epilogue
    // (lq 516ae0) writes s3 before any other read.
    static constexpr Site sites[]={{0x5169a8,0x5169ac,19},{0x5244b0,0x5244b4,4},{0x52760c,0x527610,3},{0x527730,0x527734,3},{0x527780,0x527784,3},{0x527858,0x52785c,3},{0x5278a0,0x5278a4,3},{0x5278e8,0x5278ec,3},{0x5288c4,0x5288c8,3},{0x5288fc,0x528900,3},{0x528934,0x528938,3},{0x5328a8,0x5328ac,5},{0x532910,0x532914,3},{0x533b28,0x533b2c,3},{0x533b58,0x533b5c,3},{0x533bb0,0x533bb4,3},{0x53aa28,0x53aa2c,5},{0x53aa90,0x53aa94,3},{0x53adc8,0x53adcc,3},{0x53ae0c,0x53ae10,3},{0x53af04,0x53af08,3},{0x53bca8,0x53bcac,3},{0x53bcd8,0x53bcdc,3},{0x53bd30,0x53bd34,3},{0x53dea8,0x53deac,5},{0x53df10,0x53df14,3},
        {0x48d6a4,0x48d6a8,3},{0x49db68,0x49db6c,3},{0x49dba8,0x49dbac,3},{0x49dbe8,0x49dbec,3},{0x4849d8,0x4849dc,3},{0x4849f8,0x4849fc,3},{0x484a18,0x484a1c,3},{0x495c90,0x495c94,3},{0x495cb8,0x495cbc,3},{0x495ce0,0x495ce4,3},
        {0x53373c,0x533740,3},{0x533774,0x533778,3},{0x5337ac,0x5337b0,3},{0x532c48,0x532c4c,3},{0x532c8c,0x532c90,3},{0x532d84,0x532d88,3},
        {0x5335dc,0x5335e0,3},{0x53b75c,0x53b760,3},{0x532d00,0x532d04,3},{0x532e9c,0x532ea0,3},{0x532ec8,0x532ecc,3},{0x532f20,0x532f24,3},{0x533aec,0x533af0,3},{0x533b34,0x533b38,3},{0x533b80,0x533b84,3},{0x533d18,0x533d1c,3},{0x533d48,0x533d4c,4},{0x533e60,0x533e64,4},{0x533e8c,0x533e90,4},{0x533fa4,0x533fa8,3},{0x533fd0,0x533fd4,3},{0x533ffc,0x534000,3},{0x534058,0x53405c,4},{0x5340c8,0x5340cc,5},{0x534128,0x53412c,4},{0x534174,0x534178,4},{0x5341fc,0x534200,4},{0x535f40,0x535f44,4},{0x48d7e4,0x48d7e8,3},{0x5336d8,0x5336dc,3},{0x5337b4,0x5337b8,3},{0x532e70,0x532e74,3},{0x532ed8,0x532edc,3},{0x532f90,0x532f94,4},{0x532fd8,0x532fdc,4},{0x48c5d8,0x48c5dc,4},{0x48dad8,0x48dadc,4},{0x48dd14,0x48dd18,5},{0x48ddf8,0x48ddfc,4},{0x48de24,0x48de28,4},{0x48de54,0x48de58,4},
        {0x48dee0,0x48dee4,3},{0x48dfb8,0x48dfbc,3},{0x48e064,0x48e068,4},{0x48e084,0x48e088,4},{0x48e0a4,0x48e0a8,4},
        // Pack overlays built in since ea5961b (2026-12-03; static audit 2026-12-11), 80 more pairs: mod051, 053, 064, 066,
        // 074, 079, 081, 083, 089, 094, 096, 098, 104, 109, 205, 239, 247, 250, 256, 258, 267. Each target is read only by
        // mtc1s before it is written again, a return (a0 / a1) or a call that does not take it (v1; mod258 541360's a1 goes
        // to the +28 getter, which takes a0 only, as mod112's): every path checked by a script over the module listings.
        {0x523a0c,0x523a10,3},{0x523b30,0x523b34,3},{0x523b80,0x523b84,3},{0x523c58,0x523c5c,3},{0x523ca0,0x523ca4,3},{0x523ce8,0x523cec,3},{0x524180,0x524184,4},{0x5244a4,0x5244a8,3},{0x5244dc,0x5244e0,3},{0x524514,0x524518,3},{0x524898,0x52489c,4},{0x524bbc,0x524bc0,3},{0x524bf4,0x524bf8,3},{0x524c2c,0x524c30,3},{0x524cc4,0x524cc8,3},{0x524cfc,0x524d00,3},{0x524d34,0x524d38,3},{0x527d80,0x527d84,4},{0x5280a4,0x5280a8,3},{0x5280b0,0x5280b4,4},{0x5280dc,0x5280e0,3},{0x528114,0x528118,3},{0x528498,0x52849c,4},{0x5287bc,0x5287c0,3},{0x5287f4,0x5287f8,3},{0x52882c,0x528830,3},{0x52b20c,0x52b210,3},{0x52b330,0x52b334,3},{0x52b380,0x52b384,3},{0x52b458,0x52b45c,3},{0x52b4a0,0x52b4a4,3},{0x52b4e8,0x52b4ec,3},{0x52b980,0x52b984,4},{0x52bca4,0x52bca8,3},{0x52bcb0,0x52bcb4,4},{0x52bcdc,0x52bce0,3},{0x52bd14,0x52bd18,3},{0x52c098,0x52c09c,4},{0x52c3bc,0x52c3c0,3},{0x52c3f4,0x52c3f8,3},{0x52c42c,0x52c430,3},{0x52c4c4,0x52c4c8,3},{0x52c4fc,0x52c500,3},{0x52c534,0x52c538,3},{0x52ee0c,0x52ee10,3},{0x52ef30,0x52ef34,3},{0x52ef80,0x52ef84,3},{0x52f058,0x52f05c,3},{0x52f0a0,0x52f0a4,3},{0x52f0e8,0x52f0ec,3},{0x52f580,0x52f584,4},{0x52f8a4,0x52f8a8,3},{0x52f8b0,0x52f8b4,4},{0x52f8dc,0x52f8e0,3},{0x52f914,0x52f918,3},{0x52fc98,0x52fc9c,4},{0x52ffbc,0x52ffc0,3},{0x52fff4,0x52fff8,3},{0x53002c,0x530030,3},{0x5300c4,0x5300c8,3},{0x5300fc,0x530100,3},{0x530134,0x530138,3},{0x53b8bc,0x53b8c0,3},{0x53b8f4,0x53b8f8,3},{0x53b92c,0x53b930,3},{0x53e248,0x53e24c,3},{0x53e28c,0x53e290,3},{0x53e384,0x53e388,3},{0x53ebdc,0x53ebe0,3},{0x53ed3c,0x53ed40,3},{0x53ed74,0x53ed78,3},{0x53edac,0x53edb0,3},{0x53f128,0x53f12c,3},{0x53f158,0x53f15c,3},{0x53f1b0,0x53f1b4,3},{0x541328,0x54132c,5},{0x541390,0x541394,3},{0x5416c8,0x5416cc,3},{0x54170c,0x541710,3},{0x541804,0x541808,3},
        {0x3e6c90,0x3e6c94,3},{0x3e6cc0,0x3e6cc4,3},{0x4a45d8,0x4a45dc,3},{0x4a7bcc,0x4a7bd0,4},{0x4a741c,0x4a7420,4},{0x4a75b4,0x4a75b8,4},{0x4a77ec,0x4a77f0,3},{0x4a7894,0x4a7898,3},{0x4a78dc,0x4a78e0,3},
        {0x4a429c,0x4a42a0,3},{0x4a4350,0x4a4354,3},{0x4a437c,0x4a4380,3},{0x4a43a8,0x4a43ac,3},{0x4a43f4,0x4a43f8,3},{0x4a4470,0x4a4474,3},{0x4a449c,0x4a44a0,3},{0x4a44c8,0x4a44cc,3},{0x4a44f4,0x4a44f8,3},
        {0x243f2c,0x243f30,4},{0x243f6c,0x243f70,4},{0x243fb0,0x243fb4,4},{0x243ffc,0x244000,4},{0x24403c,0x244040,4},{0x244080,0x244084,4},{0x2440cc,0x2440d0,4},{0x24410c,0x244110,4},{0x244150,0x244154,4},{0x24419c,0x2441a0,4},{0x2441dc,0x2441e0,4},{0x244220,0x244224,4},{0x24426c,0x244270,4},{0x2442ac,0x2442b0,4},{0x2442f0,0x2442f4,4},{0x24433c,0x244340,4},{0x24437c,0x244380,4},{0x2443c0,0x2443c4,4},{0x24440c,0x244410,5},{0x24444c,0x244450,5},{0x244490,0x244494,5},{0x2444d4,0x2444d8,5},{0x244524,0x244528,5},{0x244564,0x244568,5},{0x2445a8,0x2445ac,5},{0x2445ec,0x2445f0,5},{0x24464c,0x244650,4},{0x2446a4,0x2446a8,4},{0x2446e4,0x2446e8,4},{0x244b70,0x244b74,3},{0x244ba8,0x244bac,3},{0x244be0,0x244be4,3},{0x244c18,0x244c1c,3}};
    // mod059 (slot 0x523200, the final battle on event map 533) 5244b0: a0 = r, read only by the mtc1 at 5244c8
    // (+1250 += 0.02 (r - 1)); the code then branches to the epilogue 524520, which does not read a0.
    // mod001 2961a0, the general emitter's step compiled again for class 1585f0 (battle 0x1c): the same draws,
    // each pair 527a8 higher, with the same readers (see nativeProgramEmitter).
    // mod003 40d1b0, the same step for the field classes 162330 / 163fa0: each pair 1c97c0 higher.
    // mod047 (slot 0x514080, chapter 4's snowfield map 468): the same step at 51bee0, every pair 2d84f0 higher.
    const auto canonical=pc>=0x243f2c+0x527a8 && pc<=0x244c1c+0x527a8?pc-0x527a8:pc>=0x243f2c+0x1c97c0 && pc<=0x244c1c+0x1c97c0?pc-0x1c97c0:
        pc>=0x243f2c+0x2d84f0 && pc<=0x244c1c+0x2d84f0?pc-0x2d84f0:pc;
    const Site *site=nullptr;bool move=false;
    for(const auto &s:sites){if(canonical==s.next)site=&s;else if(canonical==s.move){site=&s;move=true;}}    if(!site || !rt)return false;
    uint32_t word=0;if(const auto *p=guestBytes(rt,pc,4))std::memcpy(&word,p,4);
    if(word!=(move?(0x4820f801u|site->reg<<16):0x4b1f043cu))return false;   // another overlay at these addresses
    auto *dispatcher=vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services);
    auto *owner=dispatcher?vp2s::nativeCast<RandomOwner>(&dispatcher->host()):nullptr;
    if(!ctx || !owner)throw std::runtime_error("native procedural random draw requires per-run ownership");
    static std::map<const Runtime *,std::optional<float>> drawn;auto &value=drawn[rt];
    if(!move){value=owner->proceduralRandom().next();return true;}
    if(!value)throw std::runtime_error("native procedural random move without its draw");
    uint32_t bits;std::memcpy(&bits,&*value,4);ctx->r[site->reg].uw[0]=bits;ctx->r[site->reg].uw[1]=ctx->r[site->reg].uw[2]=ctx->r[site->reg].uw[3]=0;
    value.reset();return true;
}
}
