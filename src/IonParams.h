// Patch parameter table. Offsets are indices into the decoded 378-byte single
// patch dump (63-byte header + 315 bytes of patch data).
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>

namespace kation {

enum Enc : uint8_t { BITS, S8, U8, S16 };
enum Unit : uint8_t { U_NONE, U_PCT, U_PCT10, U_CENT, U_HZF, U_ENV, U_REL, U_LFO, U_FXLFO, U_PORTA, U_OCT100, U_SEMI, U_OCT, U_ENUM, U_BAL, U_PAN, U_FXMIX };

struct Param {
    const char* id; const char* name; uint8_t unit; uint8_t enc; uint16_t off;
    uint8_t mask, shift; int8_t add; // value = raw + add
    int16_t min, max, def; const char* items; // '|' separated
};

#define IT_ONOFF "On|Off"
#define IT_OFFON "Off|On"
#define IT_WAVE "Sine|Tri/Saw|Pulse"
// Order as stored in the patch, confirmed by measurement: the filters added with OS 1.03 come last.
// The menu of the instrument sorts them differently.
#define IT_FILT "Bypass|mg 4-pole LP|ob 2-pole LP|ob 2-pole BP|ob 2-pole HP|rp 4-pole LP|tb 3-pole LP|jp 4-pole LP|8-pole LP|8ve dual BP|6-pole BP|Phase Warp|Comb 1|Comb 2|Formant 1|Formant 2|Formant 3|Band Limit|op 4-pole HP|Comb 3|Comb 4"
enum FilterModel : uint8_t { F_BYPASS,F_MG,F_OBLP,F_OBBP,F_OBHP,F_RP,F_TB,F_JP,F_8POLE,F_OPHP,F_8VE,F_6BP,F_WARP,F_COMB1,F_COMB2,F_COMB3,F_COMB4,F_FORM1,F_FORM2,F_FORM3,F_BAND };
static const uint8_t kFilterModel[21]={F_BYPASS,F_MG,F_OBLP,F_OBBP,F_OBHP,F_RP,F_TB,F_JP,F_8POLE,F_8VE,F_6BP,F_WARP,F_COMB1,F_COMB2,F_FORM1,F_FORM2,F_FORM3,F_BAND,F_OPHP,F_COMB3,F_COMB4};
#define IT_SLOPE "Linear|Exp +|Exp -"
#define IT_LOOP "Decay|Zero|Hold|Off"
#define IT_RESET "Mono|Poly|Key Mono|Key Poly|Arp Mono|Leg Mono|Leg Poly"
#define IT_SYNC "x16|x12|x10 2/3|x8|x6|x5 1/3|x4|x3|x2 2/3|x2|x1 1/2|x1 1/3|x1|x3/4|x2/3|x1/2|x3/8|x1/3|x1/4|x3/16|x1/6|x1/8|x3/32|x1/12|x1/16"
#define IT_CC "CC1|CC2|CC3|CC4|CC7|CC8|CC9|CC10|CC11|CC12|CC13|CC14|CC15|CC16|CC17|CC18|CC19|CC20|CC21|CC22|CC23|CC24|CC25|CC26|CC27|CC28|CC29|CC30|CC31|CC66|CC67|CC68|CC69|CC70|CC71|CC72|CC73|CC74|CC75|CC76|CC77|CC78|CC79|CC80|CC81|CC82|CC83|CC84|CC85|CC86|CC87|CC88|CC89|CC90|CC91|CC92|CC93|CC94|CC95|CC102|CC103|CC104|CC105|CC106|CC107|CC108|CC109|CC110|CC111|CC112|CC113|CC114|CC115|CC116|CC117|CC118|CC119"
#define IT_SRC1 "Velocity|Release Vel|Key Track|M1 Wheel|M2 Wheel|Pitch Wheel|Sustain Pedal|Expr Pedal|Amp Env|Filter Env|Pitch/Mod Env|LFO1 Sine|LFO1 Cos|LFO1 Tri|LFO1 Cos-Tri|LFO1 Saw|LFO1 Cos-Saw|LFO1 Square|LFO1 Cos-Sqr|LFO2 Sine|LFO2 Cos|LFO2 Tri|LFO2 Cos-Tri|LFO2 Saw|LFO2 Cos-Saw|LFO2 Square|LFO2 Cos-Sqr"
#define IT_SRC2 "Voice Random|Global Random|Porta Level|Porta Effect|Tracking Gen|Step Track|Chan Pressure|Poly Aftertouch"
#define IT_MSRC "None|" IT_SRC1 "|S&H|" IT_SRC2 "|" IT_CC "|Key Track Ext"
#define IT_SHSRC IT_SRC1 "|" IT_SRC2 "|" IT_CC "|Key Track Ext"
#define IT_TRKSRC IT_SRC1 "|S&H|Voice Random|Global Random|Porta Level|Porta Effect|Chan Pressure|Poly Aftertouch|" IT_CC "|Key Track Ext"
#define IT_DST "None|Voice Pitch|Osc1 Pitch Full|Osc2 Pitch Full|Osc3 Pitch Full|Osc1 Pitch Nar|Osc2 Pitch Nar|Osc3 Pitch Nar|Osc1 Shape|Osc2 Shape|Osc3 Shape|FM Level|Osc1 Level|Osc2 Level|Osc3 Level|Ring Level|Noise Level|Ext Level|Osc1 Bal|Osc2 Bal|Osc3 Bal|Ring Bal|Noise Bal|Ext Bal|F1>F2 Level|Porta Time|Unison Detune|Flt1 Freq|Flt1 Res|Flt1 Env Amt|Flt1 Keytrack|Flt2 Freq|Flt2 Res|Flt2 Env Amt|Flt2 Keytrack|LFO1 Rate|LFO1 Amp|LFO2 Rate|LFO2 Amp|S&H Rate|S&H Smooth|S&H Amp|Flt1 Level|Flt2 Level|Pre Level|Flt1 Pan|Flt2 Pan|Pre Pan|Drive Level|Program Level|Main/Aux Bal|Pan|AmpEnv Ampl|AmpEnv Rate|AmpEnv Atk|AmpEnv Dec|AmpEnv S-Time|AmpEnv S-Lev|AmpEnv Rel|FltEnv Ampl|FltEnv Rate|FltEnv Atk|FltEnv Dec|FltEnv S-Time|FltEnv S-Lev|FltEnv Rel|P/M Env Ampl|P/M Env Rate|P/M Env Atk|P/M Env Dec|P/M Env S-Time|P/M Env S-Lev|P/M Env Rel|-|FX Mix|FX Param A|FX Param B|FX Param C|FX Param D|Voice Pitch Nar"

#define P_ENV(n, k, NM) \
 {n "_atk", NM " Attack", U_ENV, U8, 168+k, 0,0,0, 0,255,0, nullptr}, \
 {n "_dec", NM " Decay", U_ENV, U8, 171+k, 0,0,0, 0,255,(k==0?120:140), nullptr}, \
 {n "_sus", NM " Sustain", U_PCT, S8, 174+k, 0,0,0, (k==0?0:-100),100,(k==0?100:0), nullptr}, \
 {n "_stm", NM " Sus Time", U_ENV, S16, 177+2*k, 0,0,0, 0,256,256, nullptr}, \
 {n "_rel", NM " Release", U_REL, S16, 183+2*k, 0,0,0, 0,256,20, nullptr}, \
 {n "_vel", NM " Velocity", U_PCT, S8, 189+k, 0,0,0, 0,100,(k==0?100:0), nullptr}, \
 {n "_loop", NM " Loop", U_ENUM, BITS, 192+k, 3,0,0, 0,3,3, IT_LOOP}, \
 {n "_ped", NM " Pedal", U_ENUM, BITS, 192+k, 8,3,0, 0,1,1, IT_OFFON}, \
 {n "_rst", NM " Reset", U_ENUM, BITS, 192+k, 16,4,0, 0,1,0, "Reset|Legato"}, \
 {n "_free", NM " Freerun", U_ENUM, BITS, 192+k, 64,6,0, 0,1,0, IT_OFFON}, \
 {n "_asl", NM " Atk Slope", U_ENUM, BITS, 195+k, 3,0,0, 0,2,0, IT_SLOPE}, \
 {n "_dsl", NM " Dec Slope", U_ENUM, BITS, 195+k, 48,4,0, 0,2,1, IT_SLOPE}, \
 {n "_rsl", NM " Rel Slope", U_ENUM, BITS, 195+k, 192,6,0, 0,2,1, IT_SLOPE}

#define P_MOD(i, N) \
 {"m" N "_src", "Mod " N " Source", U_ENUM, U8, 229+i, 0,0,0, 0,114,0, IT_MSRC}, \
 {"m" N "_dst", "Mod " N " Dest", U_ENUM, U8, 241+i, 0,0,0, 0,79,0, IT_DST}, \
 {"m" N "_lev", "Mod " N " Level", U_PCT10, S16, 252+2*i, 0,0,0, -1000,1000,0, nullptr}, \
 {"m" N "_ofs", "Mod " N " Offset", U_PCT10, S16, 276+2*i, 0,0,0, -1000,1000,0, nullptr}

enum Pid {
 pPoly,pUniOff,pUniV,pUniDet,pPortaOff,pPortaType,pPortaTime,pPortaMode,pWheelMode,pDrift,
 pFine1,pFine2,pFine3,pShape1,pShape2,pShape3,pOct1,pOct2,pOct3,pSemi1,pSemi2,pSemi3,
 pWave1,pWave2,pWave3,pBend1,pBend2,pBend3,pSyncOff,pSyncTgt,pSyncHard,pFmAlg,pFmType,pFmAmt,
 pLev1,pLev2,pLev3,pLevR,pLevX,pLevN,pBal1,pBal2,pBal3,pBalR,pBalX,pBalN,pF1F2,pNoise,
 pFreq1,pFreq2,pRes1,pRes2,pEnvA1,pEnvA2,pKey1,pKey2,pF2Mode,pFType1,pFType2,pF2Ofs,
 pPostF1,pPostF2,pPostP,pPreSig,pF1Pol,pPan1,pPan2,pPanP,
 pDrive,pDriveType,pProgLev,
 pE1, pE2 = pE1+13, pE3 = pE2+13,
 pLfo1Rate = pE3+13,pLfo2Rate,pLfo1M1,pLfo2M1,pShIn,pShRate,pShReset,pShSmooth,
 pLfo1Off,pLfo2Off,pShOff,pLfo1Sync,pLfo2Sync,pShSync,pLfo1Reset,pLfo2Reset,
 pTempo,
 pM1, pTrkIn = pM1+48,pTrkN,pTrk0, pFxType = pTrk0+33,pFxMix,pFxA,pFxB,pFxC,pFxD,pFxE,pFxF,pFxG,pFxH,
 kNumPatch
};
enum EnvField { eAtk,eDec,eSus,eStm,eRel,eVel,eLoop,ePed,eRst,eFree,eAsl,eDsl,eRsl };

#define T(n,i) {"trk" #i, "Track Point " n, U_PCT, S8, 304+i, 0,0,0, -100,100, (int16_t)((i-16)*100/16), nullptr}
static const Param kParams[] = {
 {"poly","Poly Mode",U_ENUM,BITS,78,1,0,0,0,1,1,"Mono|Poly"},
 {"uni_off","Unison",U_ENUM,BITS,78,2,1,0,0,1,1,IT_ONOFF},
 {"uni_v","Unison Voices",U_ENUM,BITS,78,12,2,0,0,2,0,"2|4|8"},
 {"uni_det","Unison Detune",U_PCT,BITS,79,127,0,0,0,100,20,nullptr},
 {"porta_off","Portamento",U_ENUM,BITS,79,128,7,0,0,1,1,IT_ONOFF},
 {"porta_type","Porta Type",U_ENUM,BITS,78,192,6,0,0,3,0,"Fixed|Scaled|Gliss Fix|Gliss Scl"},
 {"porta_time","Porta Time",U_PORTA,U8,80,0,0,0,0,127,51,nullptr},
 {"porta_mode","Porta Mode",U_ENUM,U8,82,0,0,0,0,1,0,"Normal|Legato"},
 {"wheel_mode","Wheel Mode",U_ENUM,U8,81,0,0,0,0,1,0,"All|Held"},
 {"drift","Analog Drift",U_PCT,S8,83,0,0,0,0,100,0,nullptr},
 {"fine1","Osc1 Fine",U_CENT,S16,87,0,0,0,-999,999,0,nullptr},
 {"fine2","Osc2 Fine",U_CENT,S16,89,0,0,0,-999,999,0,nullptr},
 {"fine3","Osc3 Fine",U_CENT,S16,91,0,0,0,-999,999,0,nullptr},
 {"shape1","Osc1 Shape",U_PCT,S8,93,0,0,0,-100,100,100,nullptr},
 {"shape2","Osc2 Shape",U_PCT,S8,94,0,0,0,-100,100,100,nullptr},
 {"shape3","Osc3 Shape",U_PCT,S8,95,0,0,0,-100,100,100,nullptr},
 {"oct1","Osc1 Octave",U_OCT,BITS,96,7,0,-3,-3,3,0,nullptr},
 {"oct2","Osc2 Octave",U_OCT,BITS,100,7,0,-3,-3,3,0,nullptr},
 {"oct3","Osc3 Octave",U_OCT,BITS,101,7,0,-3,-3,3,0,nullptr},
 {"semi1","Osc1 Semi",U_SEMI,BITS,96,240,4,-7,-7,7,0,nullptr},
 {"semi2","Osc2 Semi",U_SEMI,BITS,100,240,4,-7,-7,7,0,nullptr},
 {"semi3","Osc3 Semi",U_SEMI,BITS,101,240,4,-7,-7,7,0,nullptr},
 {"wave1","Osc1 Wave",U_ENUM,BITS,97,3,0,0,0,2,1,IT_WAVE},
 {"wave2","Osc2 Wave",U_ENUM,BITS,98,48,4,0,0,2,1,IT_WAVE},
 {"wave3","Osc3 Wave",U_ENUM,BITS,98,192,6,0,0,2,1,IT_WAVE},
 {"bend1","Osc1 Bend",U_SEMI,BITS,97,60,2,0,0,12,2,nullptr},
 {"bend2","Osc2 Bend",U_SEMI,BITS,102,15,0,0,0,12,2,nullptr},
 {"bend3","Osc3 Bend",U_SEMI,BITS,102,240,4,0,0,12,2,nullptr},
 {"sync_off","Osc Sync",U_ENUM,BITS,97,64,6,0,0,1,1,IT_ONOFF},
 {"sync_tgt","Sync Slaves",U_ENUM,BITS,97,128,7,0,0,1,0,"Osc 2|Osc 2+3"},
 {"sync_hard","Sync Type",U_ENUM,BITS,98,1,0,0,0,1,1,"Soft|Hard"},
 {"fm_alg","FM Config",U_ENUM,BITS,98,12,2,0,0,2,2,"3>2>1|2+3>1|2>1"},
 {"fm_type","FM Type",U_ENUM,BITS,99,128,7,0,0,1,0,"Linear|Expo"},
 {"fm_amt","FM Level",U_PCT10,S16,103,0,0,0,0,1000,0,nullptr},
 {"lev1","Osc1 Level",U_PCT,S8,108,0,0,0,0,100,100,nullptr},
 {"lev2","Osc2 Level",U_PCT,S8,109,0,0,0,0,100,0,nullptr},
 {"lev3","Osc3 Level",U_PCT,S8,110,0,0,0,0,100,0,nullptr},
 {"levr","Ring Level",U_PCT,S8,111,0,0,0,0,100,0,nullptr},
 {"levx","Ext Level",U_PCT,S8,112,0,0,0,0,100,0,nullptr},
 {"levn","Noise Level",U_PCT,BITS,120,127,0,0,0,100,0,nullptr},
 {"bal1","Osc1 Balance",U_BAL,S8,113,0,0,0,-50,50,-50,nullptr},
 {"bal2","Osc2 Balance",U_BAL,S8,114,0,0,0,-50,50,-50,nullptr},
 {"bal3","Osc3 Balance",U_BAL,S8,115,0,0,0,-50,50,-50,nullptr},
 {"balr","Ring Balance",U_BAL,S8,116,0,0,0,-50,50,-50,nullptr},
 {"balx","Ext Balance",U_PCT,S8,117,0,0,0,-100,100,0,nullptr},
 {"baln","Noise Balance",U_BAL,S8,118,0,0,0,-50,50,-50,nullptr},
 {"f1f2","F1 > F2",U_PCT,S8,119,0,0,0,0,100,0,nullptr},
 {"noise","Noise Type",U_ENUM,BITS,120,128,7,0,0,1,1,"Pink|White"},
 {"freq1","Flt1 Freq",U_HZF,S16,126,0,0,0,0,1023,1023,nullptr},
 {"freq2","Flt2 Freq",U_HZF,S16,128,0,0,0,0,1023,1023,nullptr},
 {"res1","Flt1 Res",U_PCT,S8,130,0,0,0,0,100,0,nullptr},
 {"res2","Flt2 Res",U_PCT,S8,131,0,0,0,0,100,0,nullptr},
 {"enva1","Flt1 Env Amt",U_PCT,S8,132,0,0,0,-100,100,0,nullptr},
 {"enva2","Flt2 Env Amt",U_PCT,S8,133,0,0,0,-100,100,0,nullptr},
 {"key1","Flt1 Keytrack",U_PCT,S16,134,0,0,0,-100,200,100,nullptr},
 {"key2","Flt2 Keytrack",U_PCT,S16,136,0,0,0,-100,200,100,nullptr},
 {"f2mode","Flt2 Mode",U_ENUM,U8,138,0,0,0,0,1,0,"Absolute|Offset"},
 {"type1","Flt1 Type",U_ENUM,U8,139,0,0,0,0,20,1,IT_FILT},
 {"type2","Flt2 Type",U_ENUM,U8,140,0,0,0,0,20,0,IT_FILT},
 {"f2ofs","Flt2 Offset",U_OCT100,S16,141,0,0,0,-400,400,0,nullptr},
 {"post1","Flt1 Level",U_PCT,S8,146,0,0,0,0,100,100,nullptr},
 {"post2","Flt2 Level",U_PCT,S8,147,0,0,0,0,100,0,nullptr},
 {"postp","Pre Level",U_PCT,S8,148,0,0,0,0,100,0,nullptr},
 {"presig","Pre Signal",U_ENUM,U8,149,0,0,0,0,6,0,"Osc 1|Osc 2|Osc 3|F1 Input|F2 Input|Ring Mod|Noise"},
 {"f1pol","Flt1 Polarity",U_ENUM,U8,150,0,0,0,0,1,0,"Pos|Neg"},
 {"pan1","Flt1 Pan",U_PAN,S8,151,0,0,0,-100,100,0,nullptr},
 {"pan2","Flt2 Pan",U_PAN,S8,152,0,0,0,-100,100,0,nullptr},
 {"panp","Pre Pan",U_PAN,S8,153,0,0,0,-100,100,0,nullptr},
 {"drive","Drive Level",U_PCT,S8,159,0,0,0,0,100,0,nullptr},
 {"drive_type","Drive Type",U_ENUM,U8,160,0,0,0,0,6,0,"Bypass|Compressor|RMS Limiter|Tube Overdrive|Distortion|Tube Amp|Fuzz Pedal"},
 {"prog_lev","Program Level",U_PCT,S8,161,0,0,0,0,100,80,nullptr},
 P_ENV("amp",0,"Amp"), P_ENV("flt",1,"Filter"), P_ENV("pm",2,"P/M"),
 {"lfo1_rate","LFO1 Rate",U_LFO,S16,203,0,0,0,0,1023,560,nullptr},
 {"lfo2_rate","LFO2 Rate",U_LFO,S16,205,0,0,0,0,1023,400,nullptr},
 {"lfo1_m1","M1 > LFO1",U_PCT,S8,207,0,0,0,0,100,0,nullptr},
 {"lfo2_m1","M1 > LFO2",U_PCT,S8,208,0,0,0,0,100,0,nullptr},
 {"sh_in","S&H Input",U_ENUM,U8,209,0,0,0,0,112,27,IT_SHSRC},
 {"sh_rate","S&H Rate",U_LFO,S16,210,0,0,0,0,1023,560,nullptr},
 {"sh_reset","S&H Reset",U_ENUM,U8,212,0,0,0,0,6,0,IT_RESET},
 {"sh_smooth","S&H Smooth",U_PCT,BITS,213,254,1,0,0,100,0,nullptr},
 {"lfo1_off","LFO1 Sync",U_ENUM,BITS,213,1,0,0,0,1,1,IT_ONOFF},
 {"lfo2_off","LFO2 Sync",U_ENUM,BITS,214,4,2,0,0,1,1,IT_ONOFF},
 {"sh_off","S&H Sync",U_ENUM,BITS,214,64,6,0,0,1,1,IT_ONOFF},
 {"lfo1_sync","LFO1 Sync Rate",U_ENUM,U8,215,0,0,0,0,24,12,IT_SYNC},
 {"lfo2_sync","LFO2 Sync Rate",U_ENUM,U8,216,0,0,0,0,24,12,IT_SYNC},
 {"sh_sync","S&H Sync Rate",U_ENUM,U8,217,0,0,0,0,24,12,IT_SYNC},
 {"lfo1_reset","LFO1 Reset",U_ENUM,BITS,218,7,0,0,0,6,0,IT_RESET},
 {"lfo2_reset","LFO2 Reset",U_ENUM,BITS,218,112,4,0,0,6,0,IT_RESET},
 {"tempo","Tempo",U_PCT10,S16,223,0,0,0,500,2500,1200,nullptr},
 P_MOD(1,"1"),P_MOD(2,"2"),P_MOD(3,"3"),P_MOD(4,"4"),P_MOD(5,"5"),P_MOD(6,"6"),
 P_MOD(7,"7"),P_MOD(8,"8"),P_MOD(9,"9"),P_MOD(10,"10"),P_MOD(11,"11"),P_MOD(12,"12"),
 {"trk_in","Track Input",U_ENUM,U8,302,0,0,0,0,111,4,IT_TRKSRC},
 {"trk_n","Track Grid",U_ENUM,U8,303,0,0,0,0,1,1,"12 Points|16 Points"},
 T("-16",0),T("-15",1),T("-14",2),T("-13",3),T("-12",4),T("-11",5),T("-10",6),T("-9",7),T("-8",8),T("-7",9),T("-6",10),T("-5",11),T("-4",12),T("-3",13),T("-2",14),T("-1",15),T("0",16),
 T("+1",17),T("+2",18),T("+3",19),T("+4",20),T("+5",21),T("+6",22),T("+7",23),T("+8",24),T("+9",25),T("+10",26),T("+11",27),T("+12",28),T("+13",29),T("+14",30),T("+15",31),T("+16",32),
 {"fx_type","FX Type",U_ENUM,U8,342,0,0,0,0,7,0,"Bypass|Super Phaser|String Phaser|Theta Flanger|Thru Zero|Chorus|Vocoder (n/a)|Slap Back"},
 {"fx_mix","FX Mix",U_FXMIX,S8,343,0,0,0,-100,100,0,nullptr},
 {"fx_a","FX A",U_NONE,S8,344,0,0,0,-128,127,30,nullptr},
 {"fx_b","FX B",U_NONE,S8,345,0,0,0,-128,127,50,nullptr},
 {"fx_c","FX C",U_NONE,S8,346,0,0,0,-128,127,60,nullptr},
 {"fx_d","FX D",U_NONE,S8,347,0,0,0,-128,127,50,nullptr},
 {"fx_e","FX E",U_NONE,S8,348,0,0,0,-128,127,0,nullptr},
 {"fx_f","FX F",U_NONE,S8,349,0,0,0,-128,127,1,nullptr},
 {"fx_g","FX G",U_NONE,S8,350,0,0,0,-128,127,1,nullptr},
 {"fx_h","FX H",U_NONE,S8,351,0,0,0,-128,127,12,nullptr},
};
#undef T
static_assert(sizeof(kParams)/sizeof(kParams[0]) == kNumPatch, "param table / enum mismatch");

inline int clampi(int v,int a,int b){ return v<a?a:v>b?b:v; }

inline int getField(const uint8_t* d, const Param& p) {
    int v=0;
    switch (p.enc) {
        case BITS: v=(d[p.off]&p.mask)>>p.shift; break;
        case S8:   v=(int8_t)d[p.off]; break;
        case U8:   v=d[p.off]; break;
        case S16:  v=(int16_t)((d[p.off]<<8)|d[p.off+1]); break;
    }
    return clampi(v+p.add,p.min,p.max);
}
inline void setField(uint8_t* d, const Param& p, int v) {
    v=clampi(v,p.min,p.max)-p.add;
    switch (p.enc) {
        case BITS: d[p.off]=(uint8_t)((d[p.off]&~p.mask)|((v<<p.shift)&p.mask)); break;
        case S8: case U8: d[p.off]=(uint8_t)v; break;
        case S16: d[p.off]=(uint8_t)(v>>8); d[p.off+1]=(uint8_t)v; break;
    }
}

inline std::string itemAt(const char* items, int i) {
    const char* s=items; while(i-->0){ s=strchr(s,'|'); if(!s) return ""; ++s; }
    const char* e=strchr(s,'|'); return e?std::string(s,e):std::string(s);
}
inline float freqHz(float x){ return 20.f*std::pow(1000.f,x/1023.f); }
inline float envMs(float x){ return 0.5f*std::pow(60000.f,x/255.f); }
inline float relMs(float x){ return 2.f*std::pow(15000.f,x/255.f); }
inline float lfoHz(float x){ return 0.01f*std::pow(100000.f,x/1023.f); }
inline float fxLfoHz(float x){ return 0.01f*std::pow(480.f,x/127.f); }
inline float portaMs(float x){ return 10.f*std::pow(1000.f,x/127.f); }

inline std::string display(const Param& p,int v) {
    char b[48]; b[0]=0;
    auto ms=[&](float m){ if(m<1000) snprintf(b,sizeof b,m<10?"%.1f ms":"%.0f ms",m); else snprintf(b,sizeof b,"%.2f s",m/1000); };
    switch(p.unit){
        case U_ENUM: return itemAt(p.items,v);
        case U_PCT: snprintf(b,sizeof b,"%d %%",v); break;
        case U_PCT10: snprintf(b,sizeof b,(p.max==2500)?"%.1f":"%.1f %%",v*0.1); break;
        case U_CENT: snprintf(b,sizeof b,"%+.1f ct",v*0.1); break;
        case U_HZF: { float f=freqHz(v); snprintf(b,sizeof b,f<1000?"%.0f Hz":"%.2f kHz",f<1000?f:f/1000); break; }
        case U_ENV: if(v==256) return "Hold"; ms(envMs(v)); break;
        case U_REL: if(v==256) return "Hold"; ms(relMs(v)); break;
        case U_LFO: snprintf(b,sizeof b,"%.2f Hz",lfoHz(v)); break;
        case U_PORTA: ms(portaMs(v)); break;
        case U_OCT100: snprintf(b,sizeof b,"%+.2f oct",v*0.01); break;
        case U_SEMI: snprintf(b,sizeof b,p.min<0?"%+d":"%d",v); break;
        case U_OCT: snprintf(b,sizeof b,"%+d",v); break;
        case U_BAL: snprintf(b,sizeof b,"%d/%d",50-v,50+v); break;
        case U_PAN: if(v==0) return "Mitte"; snprintf(b,sizeof b,"%d %c",v<0?-v:v,v<0?'L':'R'); break;
        case U_FXMIX: snprintf(b,sizeof b,"%d/%d",(100-v)/2,(100+v)/2); break;
        default: snprintf(b,sizeof b,"%d",v);
    }
    return b;
}

struct Patch {
    uint8_t d[378];
    int v[kNumPatch];
    Patch(){ init(); }
    void init(){
        memset(d,0,sizeof d);
        d[1]=0x0e; d[2]=0x22; d[3]=1; d[4]=4; memcpy(d+7,"Q01SYNTH",8); memcpy(d+19,"1.06",4);
        d[53]=1; d[54]=0x3b;
        memset(d+356,(uint8_t)-100,6);
        for(int i=0;i<kNumPatch;++i){ v[i]=kParams[i].def; setField(d,kParams[i],v[i]); }
        d[220]=3<<5; d[221]=14; d[222]=1<<6; // arpeggiator off
        setName("Init");
    }
    void set(int i,int x){ v[i]=clampi(x,kParams[i].min,kParams[i].max); }
    void setName(const char* n){ memset(d+63,0,15); strncpy((char*)d+63,n,14); }
    std::string name() const { char b[16]; memcpy(b,d+63,15); b[14]=0; return b; }
    void readFields(){ for(int i=0;i<kNumPatch;++i) v[i]=getField(d,kParams[i]); }
    void writeFields(){ for(int i=0;i<kNumPatch;++i) setField(d,kParams[i],v[i]); }
};

// ---- SysEx codec: 7 data bytes per 8 MIDI bytes, first byte carries the MSBs, bit 6 first
inline std::vector<uint8_t> sysexDecode(const uint8_t* p,size_t n){
    std::vector<uint8_t> o; o.reserve(n*7/8+8);
    for(size_t k=0;k<n;k+=8) for(size_t j=1;j<8&&k+j<n;++j) o.push_back(p[k+j]|(((p[k]>>(7-j))&1)<<7));
    return o;
}
inline std::vector<uint8_t> sysexEncode(const uint8_t* p,size_t n){
    std::vector<uint8_t> o;
    for(size_t k=0;k<n;k+=7){ uint8_t m=0; for(size_t j=0;j<7;++j) if(k+j<n&&(p[k+j]&128)) m|=1<<(6-j);
        o.push_back(m); for(size_t j=0;j<7;++j) o.push_back(k+j<n?(p[k+j]&127):0); }
    return o;
}
inline uint32_t patchChecksum(const uint8_t* patch315){
    uint32_t s=0; for(int i=0;i<78;++i) s+=(uint32_t)patch315[4*i]<<24|patch315[4*i+1]<<16|patch315[4*i+2]<<8|patch315[4*i+3];
    return 0u-s;
}
inline std::vector<uint8_t> patchToSyx(const Patch& src){
    Patch q=src; q.writeFields();
    uint32_t c=patchChecksum(q.d+63); q.d[15]=c>>24; q.d[16]=c>>16; q.d[17]=c>>8; q.d[18]=c;
    auto e=sysexEncode(q.d,378); e.insert(e.begin(),0xF0); e.push_back(0xF7); return e;
}
// Parses every patch in a file or MIDI stream: single dumps, concatenated singles and bank dumps.
inline std::vector<Patch> parseSyx(const uint8_t* b,size_t n){
    std::vector<Patch> out; size_t i=0;
    while(i<n){
        if(b[i]!=0xF0){++i;continue;}
        size_t j=i+1; while(j<n&&b[j]!=0xF7&&b[j]!=0xF0)++j;
        if(j>=n||b[j]!=0xF7){ i=j; continue; }
        auto d=sysexDecode(b+i+1,j-i-1); i=j+1;
        if(d.size()<378||d[1]!=0x0e||d[2]!=0x22||d[3]!=1||memcmp(&d[7],"Q01SYNTH",8)) continue;
        size_t cnt=(d.size()-63)/315;
        for(size_t k=0;k<cnt&&k<128;++k){ Patch p; memcpy(p.d,&d[0],63); memcpy(p.d+63,&d[63+315*k],315); p.readFields(); out.push_back(p); }
    }
    return out;
}
} // namespace kation
