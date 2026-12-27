// Kation sound engine: 8-voice virtual analog after the documented structure of
// the instrument it is measured against. No firmware or DSP code was used.
// Everything marked CAL is an assumption to be calibrated against recordings,
// "measured" comes from recordings of an Ion with OS 1.06.
#pragma once
#include "IonParams.h"
#include <algorithm>
#include <array>

namespace kation {

namespace cal { // --- calibration constants (CAL unless noted) ---
constexpr float kFilterModOct   = 10.f;  // measured, octaves at 100 % filter frequency modulation
constexpr float kFilterEnvOct   = 10.f;  // measured, octaves at 100 % envelope amount
constexpr float kPitchFullOct   = 10.f;  // documented
constexpr float kPitchNarrowOct = 1.f;   // documented
constexpr float kFmIndex        = 32.f;  // documented, radians at 100 %
constexpr float kFmExpOct       = 6.f;   // documented
constexpr float kUnisonCents    = 100.f; // measured: +-100 cents at detune 100, evenly spaced
constexpr float kDriftCents     = 8.f;
constexpr float kExpCurve       = 4.158883f; // measured: 6 ln 2, a 64:1 exponential
constexpr float kVoiceGain      = 0.5f;
constexpr float kRingGain       = 0.5f;   // measured
constexpr float kNoiseGain      = 1.04f;  // measured, white
constexpr float kOscLpHz = 11330.f, kOscLpQ = 0.67f; // measured oscillator roll-off
constexpr float kOscMaxHz       = 5000.f; // pitches above are folded down by octaves (limit lies between 4.2 and 6.2 kHz)
constexpr float kLadderHeadroom = 0.03f;  // measured via the self-oscillation level of mg
}

constexpr float kPi=3.14159265358979f;
inline float clampf(float x,float a,float b){ return x<a?a:x>b?b:x; }
inline float sat(float x){ x=clampf(x,-3.f,3.f); return x*(27.f+x*x)/(27.f+9.f*x*x); } // tanh approx
inline float fastpow2(float x){ return std::exp2(x); }
inline float level(float x){ return (fastpow2(4.f*x)-1.f)*(1.f/15.f); } // measured: law of all level knobs, velocity and amp envelope

struct Rng { uint32_t s=0x12345678u; float bi(){ s^=s<<13; s^=s>>17; s^=s<<5; return (int32_t)s*(1.f/2147483648.f);} };

// ------------------------------------------------------------------ oscillator
// Event based: jumps get a polyBLEP, slope changes a polyBLAMP. One sample delay.
struct Osc {
    float ph=0, prevEff=0, y1=0; int dir=1; int wave=1; float shape=0;
    float corr0=0, corr1=0;
    bool wrapped=false; float wrapT=0; // fraction of sample *since* the wrap
    void reset(float p=0){ ph=p; prevEff=p; dir=1; y1=0; for(float&q:z) q=0; corr0=corr1=0; }
    static float sinShape(float p,float sh){
        float s=std::sin(2*kPi*p); float a=std::fabs(sh); if(a<0.001f) return s;
        float m=std::pow(std::fabs(s),1.f+4.f*a*a); return s<0?-m:m; // measured: sine .. sine^5
    }
    float naive(float p) const {
        switch(wave){
            case 0: return sinShape(p,shape);
            case 1: { float d=width_; return p<d? -1.f+2.f*p/d : 1.f-2.f*(p-d)/(1.f-d); }
            default: return p<width_?1.f:-1.f;
        }
    }
    float width_=0.5f;
    void blep(float t,float h){ // t: fraction since event, h: jump height
        corr0 += h*0.5f*(1.f-t)*0.f + h*0.5f*t*t;                 // sample before the event
        float u=1.f-t; corr1 += -h*0.5f*u*u;                      // sample after the event
    }
    void blamp(float t,float s){ // s: slope change per sample
        corr0 += s*t*t*t/6.f; float u=1.f-t; corr1 += s*u*u*u/6.f;
    }
    // inc: phase increment, pm: phase modulation in cycles, sync: master wrapped this sample
    float tick(float inc,float pm,bool pmOn,bool sync,float syncT,bool hard){
        corr0=corr1; corr1=0;
        float dt=clampf(std::fabs(inc),1e-6f,0.49f);
        if(wave==1) width_=clampf(0.5f+0.5f*shape,dt,1.f-dt);
        else if(wave==2) width_=clampf(0.5f+0.375f*shape,dt,1.f-dt); // measured: 12.5 % .. 87.5 %
        wrapped=false;
        float old=ph; ph+=inc*dir;
        if(ph>=1.f){ ph-=1.f; wrapped=true; wrapT=ph/dt; } else if(ph<0.f){ ph+=1.f; wrapped=true; wrapT=(1.f-ph)/dt; }
        wrapT=clampf(wrapT,0.f,1.f);
        if(!pmOn){
            float t; float a=old, b=ph;
            if(dir>0){
                if(wrapped) corner(0,wrapT,dt,1);
                bool crossed = wrapped ? (a<width_ || b>=width_) : (a<width_ && b>=width_);
                if(crossed){ t=(b>=width_? b-width_ : b+1.f-width_)/dt; corner(1,clampf(t,0,1),dt,1); }
            } else {
                if(wrapped) corner(0,wrapT,dt,-1);
                bool crossed = wrapped ? (a>=width_ || b<width_) : (a>=width_ && b<width_);
                if(crossed){ t=(b<width_? width_-b : width_-(b-1.f))/dt; corner(1,clampf(t,0,1),dt,-1); }
            }
        }
        if(sync){
            if(hard){ float before=naive(wrap(ph-syncT*inc*dir)); dir=1; ph=clampf(syncT*dt,0.f,0.999f);
                if(!pmOn) blep(syncT,naive(0.f)-before); }
            else if(dir<0){ float before=naive(wrap(ph-syncT*inc*dir)), s0=slope(ph,dt)*dir; dir=1; ph=clampf(syncT*dt,0.f,0.999f); // measured: every forward run starts at phase 0
                if(!pmOn){ blep(syncT,naive(0.f)-before); blamp(syncT,slope(ph,dt)-s0); } }
            else { float s0=slope(ph,dt)*dir; // soft: reverse direction, mirror the remaining travel
                ph=wrap(ph-2.f*syncT*inc*dir); dir=-dir; if(!pmOn) blamp(syncT,slope(ph,dt)*dir-s0); }
        }
        float y;
        if(pmOn){ float e=wrap(ph+pm); y=naive(e); prevEff=e; } else y=naive(ph);
        float out=y1+corr0; y1=y; return out;
    }
    // Measured: fixed roll-off, a steeper low-pass that closes with rising pitch (from about 1.5 kHz)
    // and a fade to a sine near the top. This is how the instrument avoids aliasing.
    struct Bq { float b0=1,b1=0,b2=0,a1=0,a2=0; static Bq lp(float f,float q,float sr){ float w=2*kPi*std::min(f,0.4f*sr)/sr,al=std::sin(w)/(2*q),c=std::cos(w),n=1.f/(1+al); Bq r; r.b0=r.b2=(1-c)*0.5f*n; r.b1=(1-c)*n; r.a1=-2*c*n; r.a2=(1-al)*n; return r; } };
    float z[6]={}; Bq h1,h2; bool hi=false; float mix=0;
    static float bq(float x,const Bq& c,float* z){ float y=c.b0*x+z[0]; z[0]=c.b1*x-c.a1*y+z[1]; z[1]=c.b2*x-c.a2*y; return y; }
    void setPitch(float hz,float sr){
        bool on=hz>1500.f&&wave!=0; if(on&&!hi) for(int i=2;i<6;++i) z[i]=0; hi=on; mix=0; if(!on) return;
        static const float X[5]={1500,2091,2635,3133,5000}, Y[5]={30000,8700,5500,4900,4900};
        int i=0; while(i<3&&hz>X[i+1]) ++i; float t=std::log(hz/X[i])/std::log(X[i+1]/X[i]); float fc=Y[i]*std::pow(Y[i+1]/Y[i],clampf(t,0.f,1.f));
        h1=Bq::lp(fc,0.541f,sr); h2=Bq::lp(fc,1.307f,sr); float m=clampf((hz-2700.f)/1300.f,0.f,1.f); mix=m*m*(3-2*m);
    }
    float finish(float x,const Bq& c,bool pm){
        if(wave==0) return x;
        float y=bq(x,c,z); if(!hi||pm) return y;
        y=bq(bq(y,h1,z+2),h2,z+4);
        if(mix>0.f){ float pk= wave==1? 0.25f+0.5f*width_ : 0.5f*width_; float amp= wave==1? 0.80f : 1.27f; y+=mix*(amp*std::cos(2*kPi*(ph-pk))-y); }
        return y; }
    float slope(float p,float dt) const {
        if(wave==0) return 2*kPi*dt*std::cos(2*kPi*p); if(wave==1) return p<width_?2*dt/width_:-2*dt/(1-width_); return 0; }
    void corner(int which,float t,float dt,int d){
        if(wave==2){ float h = which==0?2.f:-2.f; blep(t,h*d); }
        else if(wave==1){ float up=2*dt/width_, dn=-2*dt/(1-width_); float c=which==0?up-dn:dn-up; blamp(t,c); }
    }
    static float wrap(float p){ return p-std::floor(p); }
};

// ------------------------------------------------------------------ filters
struct Svf { // topology preserving state variable filter
    float a=0,b=0,lp=0,bp=0,hp=0;
    void reset(){ a=b=lp=bp=hp=0; }
    inline void run(float x,float g,float k){
        hp=(x-(g+k)*a-b)/(1.f+g*(g+k)); bp=g*hp+a; a=bp+g*hp; lp=g*bp+b; b=lp+g*bp;
    }
    inline void runSat(float x,float g,float k){ run(x,g,k); a=1.6f*sat(a/1.6f); }
};
struct Ladder { // zero-delay 4-pole ladder, saturating input stage
    float s[4]={}; float y[4]={}, u=0;
    void reset(){ for(float&q:s)q=0; }
    inline void run(float x,float G,float k,float drive){
        // G = g/(1+g)
        float G2=G*G, g1=1.f-G;
        float S=g1*(G2*G*s[0]+G2*s[1]+G*s[2]+s[3]);
        u=(x-k*S)/(1.f+k*G2*G2);
        u=sat(u*drive)/drive;
        float z=u; for(int i=0;i<4;++i){ float v=(z-s[i])*G; y[i]=v+s[i]; s[i]=y[i]+v; z=y[i]; }
    }
};
struct Filter {
    Ladder l1,l2; Svf v[5]; float ap[8]={}, fb=0, lpz=0, dcx=0, dcy=0;
    static constexpr int N=8192; std::array<float,N> buf; int w=0; int lastType=-1;
    Filter(){ reset(); }
    void reset(){ l1.reset(); l2.reset(); for(auto&q:v)q.reset(); for(float&q:ap)q=0; fb=lpz=dcx=dcy=0; buf.fill(0); w=0; }
    float delayRead(float d) const { d=clampf(d,1.f,N-3.f); int i=(int)d; float f=d-i; float a=buf[(w-i)&(N-1)], b=buf[(w-i-1)&(N-1)]; return a+f*(b-a); }
    struct Co { int type; float g,G,k,r,fc,sr; float g2; float fg[5],fk[5],fa[5]; int nf; };

    static void design(Co& c,int type,float fc,float res,float sr){
        c.type=type; c.r=clampf(res,0.f,1.f); c.sr=sr; c.fc=clampf(fc,8.f,sr*0.45f);
        c.g=std::tan(kPi*c.fc/sr); c.G=c.g/(1.f+c.g); c.nf=0;
        float r=c.r;
        if(type==6){ float f=c.fc*(1.f-0.42f*r); c.g=std::tan(kPi*f/sr); c.G=c.g/(1.f+c.g); } // 3 poles ring at sqrt(3) x fc
        switch(type){
            case 1: c.k=4.3f*r; fc*=1.f+1.55e-5f*fc; c.fc=clampf(fc,8.f,sr*0.45f); c.g=std::tan(kPi*c.fc/sr); c.G=c.g/(1.f+c.g); break; // measured: runs sharp towards the top
            case 2: case 3: case 4: c.k=1.42f*(1.f-r)*(1.f-r)+0.02f; break;
            case 5: c.k=4.05f*r; break;
            case 6: c.k=9.0f*r; break;                          // 3 poles need k=8
            case 7: c.k=4.1f*r; break;
            case 8: c.k=0.02f+0.98f*(1-r)*(1-r); break;
            case 9: c.k=4.15f*r; break;
            case 10: { float f2=clampf(c.fc*2,8.f,sr*0.45f); c.g2=std::tan(kPi*f2/sr); c.k=0.04f+1.0f*(1-r)*(1-r); break; }
            case 11: c.k=0.12f+1.3f*(1-r)*(1-r); break;
            case 12: c.k=0.97f*r; break;
            case 13: case 14: case 15: case 16: c.k=r; break;
            case 17: case 18: case 19: {
                // cutoff sweeps between two vowels, resonance narrows the bands
                float m=clampf(std::log2(fc/200.f)/5.f,0.f,1.f);
                static const float ah[3]={730,1090,2440}, oo[3]={300,870,2240}, oh[3]={570,840,2410}, ee[3]={270,2290,3010};
                static const float b0[5]={350,600,2400,2675,2950}, b1[5]={600,1040,2250,2450,2750};
                const float *A=type==17?oo:type==18?oh:b0, *B=type==17?ah:type==18?ee:b1; c.nf=type==19?5:3;
                for(int i=0;i<c.nf;++i){ float f=A[i]*std::pow(B[i]/A[i],m); c.fg[i]=std::tan(kPi*std::min(f,sr*0.45f)/sr);
                    float q=3.f+22.f*r; c.fk[i]=1.f/q; c.fa[i]=1.f/(1.f+0.6f*i); }
                break; }
            case 20: { float bw=0.2f+4.f*(1.f-r); float lo=clampf(c.fc*fastpow2(-bw*0.5f),8.f,sr*0.45f), hi=clampf(c.fc*fastpow2(bw*0.5f),8.f,sr*0.45f);
                c.g=std::tan(kPi*lo/sr); c.g2=std::tan(kPi*hi/sr); c.k=1.414f; break; }
            default: break;
        }
    }
    inline float run(float x,const Co& c){
        switch(c.type){
            case 0: return x;
            case 1: l1.run(x,c.G,c.k,cal::kLadderHeadroom); return l1.y[3];
            case 2: v[0].runSat(x,c.g,c.k); return v[0].lp;
            case 3: v[0].runSat(x,c.g,c.k); return v[0].bp;
            case 4: v[0].runSat(x,c.g,c.k); return v[0].hp;
            case 5: { x=clampf(1.5f*x,-1.f,1.f); l1.run(x,c.G,c.k,1.0f); return l1.y[3]*0.8f; }
            case 6: { // 3-pole ladder
                Ladder&l=l1; float G=c.G,g1=1-G; float S=g1*(G*G*l.s[0]+G*l.s[1]+l.s[2]);
                float u=(x-c.k*S)/(1+c.k*G*G*G); u=sat(u*0.9f)/0.9f; float z=u;
                for(int i=0;i<3;++i){ float q=(z-l.s[i])*G; l.y[i]=q+l.s[i]; l.s[i]=l.y[i]+q; z=l.y[i]; }
                return z*(1.f+0.25f*c.k*0.5f); }
            case 7: l1.run(x*(1.f+0.5f*c.k),c.G,c.k,0.5f); return l1.y[3]; // resonance keeps the bass level
            case 8: { // 8-pole: Butterworth-type cascade, last section carries the resonance
                static const float q[3]={1.9616f,1.6629f,1.1111f};
                v[0].run(x,c.g,q[0]); v[1].run(v[0].lp,c.g,q[1]); v[2].run(v[1].lp,c.g,q[2]); v[3].runSat(v[2].lp,c.g,0.39f*c.k+0.005f); return v[3].lp; }
            case 9: { // ladder transformed to a high-pass: 4 one-pole HPs in the loop
                Ladder&l=l1; float A=1.f/(1.f+c.g); float S=0; for(int i=0;i<4;++i) S=A*(S-l.s[i]); // loop with zero input
                float A2=A*A; float u=(x-c.k*S)/(1.f+c.k*A2*A2); u=sat(u*0.7f)/0.7f; float z=u;
                for(int i=0;i<4;++i){ float h=(z-l.s[i])*A; l.s[i]+=2.f*c.g*h; z=h; }
                return z; }
            case 10: v[0].runSat(x,c.g,c.k); v[1].runSat(x,c.g2,c.k); return v[0].bp+v[1].bp;
            case 11: { float n=c.k; v[0].run(x,c.g,c.k); v[1].run(v[0].bp*n,c.g,c.k); v[2].run(v[1].bp*n,c.g,c.k); return v[2].bp*std::sqrt(n); }
            case 12: { float in=x+c.k*sat(fb), z=in, a=(c.g-1.f)/(c.g+1.f);
                for(int i=0;i<8;++i){ float y=a*z+ap[i]; ap[i]=z-a*y; z=y; } fb=z; return 0.5f*(x+z); }
            case 13: case 14: { // resonant, dispersive comb: all-pass in the loop makes peaks inharmonic
                float d=delayRead(c.sr/c.fc); const float a=0.5f; for(int i=0;i<2;++i){ float y=a*d+ap[i]; ap[i]=d-a*y; d=y; }
                if(c.type==14){ lpz+=0.35f*(d-lpz); d=lpz; }
                float y=x+0.9f*c.k*d; buf[w=(w+1)&(N-1)]=sat(y*0.5f)*2.f; return 0.7f*(x+d); }
            case 15: case 16: { float d=delayRead(c.sr/c.fc); float s=c.type==15?1.f:-1.f;
                float in=x+s*1.02f*c.k*d; in= c.type==16?clampf(in,-1.2f,1.2f):sat(in*0.4f)*2.5f; buf[w=(w+1)&(N-1)]=in; return 0.7f*(x+s*d); }
            case 17: case 18: case 19: { float y=0; for(int i=0;i<c.nf;++i){ v[i].run(x,c.fg[i],c.fk[i]); y+=v[i].bp*c.fk[i]*c.fa[i]; } return y*2.f; }
            case 20: v[0].run(x,c.g,c.k); v[1].run(v[0].hp,c.g2,c.k); return v[1].lp;
        }
        return x;
    }
};

// ------------------------------------------------------------------ envelope
struct Env {
    enum St{IDLE,ATK,DEC,SUS,REL}; St st=IDLE; float lv=0,from=0,pos=0; float vel=1;
    static float curve(float t,int s){ // 0..1 -> 0..1; exp+ rises fast then flattens
        if(s==0) return t; const float k=cal::kExpCurve, n=1.f/(1.f-std::exp(-k));
        return s==1? (1.f-std::exp(-k*t))*n : (std::exp(k*(t-1.f))-std::exp(-k))*n;
    }
    void go(St s){ st=s; from=lv; pos=0; }
    struct Set { float a,d,s,st,r; int asl,dsl,rsl,loop; bool freerun; }; // rates in 1/s, st/r <0 = hold
    void gate(bool on,const Set& e){ if(!on && st!=IDLE && st!=REL){ if(e.loop==1) return; if(e.freerun && e.loop!=2) return; go(REL);} }
    void run(float dt,const Set& e,bool held){
        switch(st){
            case IDLE: lv=0; return;
            case ATK: pos+=dt*e.a; if(pos>=1){ lv=1; go(DEC); } else lv=from+(1-from)*curve(pos,e.asl); break;
            case DEC: pos+=dt*e.d; if(pos>=1){ lv=e.s; if(e.loop==0&&(held||e.freerun)) go(ATK); else go(SUS);} else lv=from+(e.s-from)*curve(pos,e.dsl); break;
            case SUS:
                if(!held && e.loop==1){ go(REL); break; }
                if(e.st<0){ lv=e.s; if(e.loop==1||e.loop==2){ go(ATK);} break; }
                pos+=dt*e.st; if(pos>=1){ lv=0; if(e.loop==1||e.loop==2) go(ATK); else if(!held) st=IDLE; else {pos=1;} } else lv=from*(1-curve(pos,e.rsl)); break;
            case REL: if(e.r<0) break; pos+=dt*e.r; if(pos>=1){ lv=0; if(e.loop==1) go(ATK); else st=IDLE; } else lv=from*(1-curve(pos,e.rsl)); break;
        }
    }
};
struct Lfo { float ph=0; };

inline float lfoShape(int k,float p){ // 0 sine 1 cos 2 tri 3 costri 4 saw 5 cossaw 6 sqr 7 cossqr
    if(k&1){ p+=0.25f; if(p>=1) p-=1; }
    switch(k>>1){ case 0: return std::sin(2*kPi*p); case 1: return p<.25f?4*p:p<.75f?2-4*p:4*p-4; case 2: return p<.5f?2*p:2*p-2; default: return p<.5f?1.f:-1.f; }
}

struct Global { // controller state shared by voices
    float m1=0,m2=0,wheel=0,sus=0,expr=1,press=0; float cc[128]={}; float polyAt[128]={};
    float rnd=0; float bpm=120; Lfo lfo[2]; float shPh=0, shVal=0; bool m2touched=false;
};
static const uint8_t kCcOrder[78]={1,2,3,4,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,66,67,68,69,70,71,72,73,74,75,76,77,78,79,80,81,82,83,84,85,86,87,88,89,90,91,92,93,94,95,102,103,104,105,106,107,108,109,110,111,112,113,114,115,116,117,118,119,0};

constexpr int kCtl=16; // engine samples per control step
enum { S_NONE=0,S_VEL,S_REL,S_KEY,S_M1,S_M2,S_PW,S_SUS,S_EXP,S_E1,S_E2,S_E3,S_LFO1,S_LFO2=S_LFO1+8,S_SH=S_LFO2+8,S_VR,S_GR,S_PL,S_PE,S_TG,S_ST,S_CP,S_PA,S_CC=37,S_KX=114 };

struct Voice {
    Osc o[3]; Filter f1,f2; Env e[3]; Lfo lfo[2]; float shPh=0,shOut=0,shTgt=0;
    int note=60; bool held=false,pedal=false,active=false; float vel=1,rel=0,rnd=0; uint64_t age=0;
    float pitch=60,target=60,portaFrom=60,portaPos=1; int uni=0; float uniPos=0;
    float drift[5]={},driftT[5]={}; Rng rng; float pk[7]={}; float b1=0,b2=0;
    float dst[80]={}; // summed modulation
    // smoothed audio parameters: current and per-sample step
    enum { A_L1,A_L2,A_L3,A_LR,A_LX,A_LN, A_1a,A_2a,A_3a,A_Ra,A_Na, A_1b,A_2b,A_3b,A_Rb,A_Nb, A_XLa,A_XRa,A_XLb,A_XRb, A_F12, A_G1L,A_G1R,A_G2L,A_G2R,A_GPL,A_GPR, A_FM, kA };
    float A[kA]={},dA[kA]={}; float inc[3]={},dinc[3]={}; bool fresh=true; float o1=0,o2=0,o3=0; bool wr1=false; float wt1=0;
    Filter::Co c1,c2; float outGain=1; float mainAux=0;

    float src(int s,const Global& g) const {
        if(s<=0) return 0; if(s>=S_CC&&s<S_KX) return g.cc[kCcOrder[s-S_CC]];
        if(s>=S_LFO1&&s<S_LFO1+8) return lfoShape(s-S_LFO1,lfo[0].ph)*lamp[0];
        if(s>=S_LFO2&&s<S_LFO2+8) return lfoShape(s-S_LFO2,lfo[1].ph)*lamp[1];
        switch(s){
            case S_VEL: return vel; case S_REL: return rel; case S_KEY: return (pitch-60)/60.f; case S_KX: return clampf((pitch-60)/36.f,-1.f,1.f);
            case S_M1: return g.m1; case S_M2: return g.m2; case S_PW: return g.wheel; case S_SUS: return g.sus; case S_EXP: return g.expr;
            case S_E1: return e[0].lv*e[0].vel; case S_E2: return e[1].lv*e[1].vel; case S_E3: return e[2].lv*e[2].vel;
            case S_SH: return shOut; case S_VR: return rnd; case S_GR: return g.rnd;
            case S_PL: return (pitch-60)/60.f; case S_PE: return clampf((target-pitch)/60.f,-1.f,1.f);
            case S_TG: return trk; case S_ST: return trkStep; case S_CP: return g.press; case S_PA: return g.polyAt[note&127];
        } return 0;
    }
    float lamp[2]={1,1}, trk=0, trkStep=0;
};

// ------------------------------------------------------------------ drive (one per part)
struct Drive {
    float env=0,g=1,hpL=0,hpR=0,lpL=0,lpR=0;
    void run(float& l,float& r,int type,float amt,float sr){
        if(type==0) return; float pre=std::pow(10.f,amt*2.f); // up to 40 dB (CAL)
        switch(type){
            case 1: case 2: {
                float x=std::max(std::fabs(l),std::fabs(r))*pre; float in= type==2? x*x : x;
                float ca=1.f-std::exp(-1.f/(sr*(type==2?0.010f:0.002f))), cr=1.f-std::exp(-1.f/(sr*0.12f));
                env+=(in>env?ca:cr)*(in-env); float lev=type==2?std::sqrt(env):env; const float th=0.25f; float ratio=type==2?0.95f:0.7f;
                float gr=lev>th?std::pow(lev/th,-ratio):1.f; l*=pre*gr; r*=pre*gr; break; }
            case 3: { auto t=[&](float x){ x=x*pre+0.15f; return x>0? x/(1+x) : sat(x);} ; float o=0.15f/1.15f; l=t(l)-o; r=t(r)-o; break; }
            case 4: { l=clampf(l*pre*2,-1.f,1.f)*0.7f; r=clampf(r*pre*2,-1.f,1.f)*0.7f; break; }
            case 5: { auto t=[&](float x){ x*=pre*1.5f; return sat(x+0.2f*x*x/(1+x*x)); }; float a=1.f-std::exp(-2*kPi*4500.f/sr);
                lpL+=a*(t(l)-lpL); lpR+=a*(t(r)-lpR); l=lpL; r=lpR; break; }
            case 6: { auto t=[&](float x){ x*=pre*8; return x>0.05f?0.6f*sat(x*2):x<-0.05f?-0.6f*sat(-x*2):x*0.3f; }; l=t(l); r=t(r); break; }
        }
        float a=2*kPi*10.f/sr; hpL+=a*(l-hpL); hpR+=a*(r-hpR); l-=hpL; r-=hpR;
    }
};

// ------------------------------------------------------------------ master effects (run at host rate)
struct Fx {
    static constexpr int N=32768; std::vector<float> bl,br; int w=0; float ph=0; float apL[64]={},apR[64]={}; float fbL=0,fbR=0;
    Fx():bl(N,0.f),br(N,0.f){}
    void reset(){ std::fill(bl.begin(),bl.end(),0.f); std::fill(br.begin(),br.end(),0.f); memset(apL,0,sizeof apL); memset(apR,0,sizeof apR); fbL=fbR=0; }
    static float rd(const std::vector<float>& b,int w,float d){ d=clampf(d,1.f,N-3.f); int i=(int)d; float f=d-i; float a=b[(w-i)&(N-1)],c=b[(w-i-1)&(N-1)]; return a+f*(c-a); }
    void run(float& l,float& r,const int* v,float bpm,float sr,const float* mod){
        int type=v[pFxType]; if(type==0||type==6) return;
        float mix=clampf((v[pFxMix]+100)/200.f+mod[4],0,1), a=v[pFxA]/100.f+mod[0], b=clampf(v[pFxB]/100.f+mod[1],0.f,1.f), dep=clampf(v[pFxD]/100.f+mod[3],0.f,1.f);
        bool super=type==1; bool synced=(super?v[pFxG]:v[pFxF])==0;
        static const float mul[25]={16,12,10.6667f,8,6,5.3333f,4,3,2.6667f,2,1.5f,1.3333f,1,.75f,.6667f,.5f,.375f,.3333f,.25f,.1875f,.1667f,.125f,.09375f,.08333f,.0625f};
        float rate=synced? bpm/60.f*mul[clampi(v[pFxH],0,24)] : fxLfoHz(clampf(v[pFxC]+127*mod[2],0.f,127.f));
        ph+=rate/sr; if(ph>=1) ph-=1; float ph2=ph+0.25f; if(ph2>=1) ph2-=1;
        auto lf=[&](float p){ return v[pFxE]==0? std::sin(2*kPi*p) : 1.f-4.f*std::fabs(p-0.5f); };
        float m1=lf(ph),m2=lf(ph2); a=clampf(a,-0.97f,0.97f); float wl=l,wr=r;
        auto phaser=[&](int st,float fcL,float fcR){ auto one=[&](float x,float* z,float& fb,float fc){ float t=std::tan(kPi*clampf(fc,20.f,sr*0.45f)/sr),k=(t-1)/(t+1); float y=x+a*sat(fb);
                for(int i=0;i<st;++i){ float q=k*y+z[i]; z[i]=y-k*q; y=q; } fb=y; return y; }; wl=one(l,apL,fbL,fcL); wr=one(r,apR,fbR,fcR); };
        float base=80.f*std::pow(100.f,b);
        if(type==1){ static const int st[6]={4,8,16,32,48,64}; phaser(st[clampi(v[pFxF],0,5)],base*fastpow2(2*dep*m1),base*fastpow2(2*dep*m2)); }
        else if(type==2) phaser(14,base*fastpow2(1.5f*dep*m1),base*fastpow2(1.5f*dep*m2));
        else { w=(w+1)&(N-1); float ms=sr*0.001f;
            if(type==3) { float k=a; a=0; phaser(32,base*fastpow2(dep*m1),base*fastpow2(dep*m2)); a=k; bl[w]=wl+a*fbL; br[w]=wr+a*fbR; float d=(0.3f+9.f*b); wl=rd(bl,w,ms*(d*(1+0.9f*dep*m1))); wr=rd(br,w,ms*(d*(1+0.9f*dep*m2))); fbL=sat(wl); fbR=sat(wr); }
            else if(type==4){ bl[w]=l+a*sat(fbL); br[w]=r+a*sat(fbR); float d=0.1f+10.f*b; float z=d; wl=rd(bl,w,ms*(d*(1+dep*m1)+0.05f)); wr=rd(br,w,ms*(d*(1+dep*m2)+0.05f)); fbL=wl; fbR=wr; l=rd(bl,w,ms*(z+0.05f)); r=rd(br,w,ms*(z+0.05f)); wl=-wl; wr=-wr; }
            else if(type==5){ bl[w]=l+a*sat(fbL); br[w]=r+a*sat(fbR); float d=5.f+20.f*b; wl=rd(bl,w,ms*(d+4.f*dep*m1)); wr=rd(br,w,ms*(d+4.f*dep*m2)); fbL=wl; fbR=wr; }
            else { float d=1.f+79.f*clampf(v[pFxA]/100.f,0.f,1.f), g=clampf(v[pFxB]/100.f,0.f,0.95f); wl=rd(bl,w,ms*d); wr=rd(br,w,ms*d); bl[w]=l+g*wl; br[w]=r+g*wr; }
        }
        l+=mix*(wl-l); r+=mix*(wr-r);
    }
};

struct Half { // 31-tap half-band decimator
    float z[32]={}; int p=0; static const float* h(){ static float c[16]; static bool init=false; if(!init){ for(int i=0;i<8;++i){ int n=2*i+1; float w=0.42f+0.5f*std::cos(kPi*n/16.f)+0.08f*std::cos(2*kPi*n/16.f); c[i]=std::sin(kPi*n/2.f)/(kPi*n)*w; } float s=0; for(int i=0;i<8;++i)s+=2*c[i]; for(int i=0;i<8;++i)c[i]*=0.5f/s; init=true;} return c; }
    void push(float x){ z[p=(p+1)&31]=x; }
    float get() const { const float* c=h(); float y=0.5f*z[(p-15)&31]; for(int i=0;i<8;++i){ int n=2*i+1; y+=c[i]*(z[(p-15-n)&31]+z[(p-15+n)&31]); } return y; }
};

// ------------------------------------------------------------------ engine
class Engine {
public:
    static constexpr int NV=8;
    int v[kNumPatch]; Global g; float outTrim=1.f;

    Engine(){ Patch p; memcpy(v,p.v,sizeof v); for(int i=0;i<NV;++i){ vo[i].rng.s=0x9E3779B9u*(i+1)|1; for(float&d:vo[i].driftT) d=vo[i].rng.bi(); } setSampleRate(48000); }
    void setSampleRate(double s){ hsr=(float)s; os=s<=50000?2:1; sr=hsr*os; oscLp=Osc::Bq::lp(cal::kOscLpHz,cal::kOscLpQ,sr); for(auto&x:vo){ kill(x);} fx.reset(); ctl=0; }
    void setParam(int i,int x){ if(i>=0&&i<kNumPatch) v[i]=clampi(x,kParams[i].min,kParams[i].max); }
    void panic(){ for(auto&x:vo) kill(x); nHeld=0; }
    int activeVoices() const { int n=0; for(auto&x:vo) n+=x.active; return n; }

    void noteOn(int n,int vel){
        if(vel==0){ noteOff(n,64); return; }
        g.rnd=grng.bi(); bool legato=nHeld>0; for(int i=0;i<nHeld;++i) if(heldN[i]==n){ rm(i); break; }
        if(nHeld<32) heldN[nHeld++]=(uint8_t)n;
        int cnt=v[pUniOff]?1:2<<v[pUniV]; bool mono=v[pPoly]==0;
        for(int l=0;l<2;++l){ int m=v[pLfo1Reset+l]; if(m==2||(m==5&&!legato)) g.lfo[l].ph=0; } if(v[pShReset]==2) g.shPh=1;
        if(mono){ bool any=false; for(int u=0;u<cnt;++u){ Voice& x=vo[u]; if(x.active&&x.held) any=true; }
            for(int u=0;u<cnt;++u) start(vo[u],n,vel,u,cnt,any&&legato);
        } else for(int u=0;u<cnt;++u) start(vo[alloc()],n,vel,u,cnt,false,legato);
        lastNote=(float)n;
    }
    void noteOff(int n,int rv){
        for(int i=0;i<nHeld;++i) if(heldN[i]==n){ rm(i); break; }
        if(v[pPoly]==0){
            bool cur=vo[0].active&&vo[0].held&&vo[0].note==n; if(!cur) return;
            if(nHeld>0){ int cnt=v[pUniOff]?1:2<<v[pUniV]; for(int u=0;u<cnt;++u) start(vo[u],heldN[nHeld-1],(int)(vo[u].vel*127+.5f),u,cnt,true); return; }
        }
        for(auto&x:vo) if(x.active&&x.held&&x.note==n){ x.rel=rv/127.f; x.held=false; if(g.sus>=0.5f) x.pedal=true; }
    }
    void cc(int c,int val){
        g.cc[c&127]=val/127.f;
        if(c==1) g.m1=val/127.f; else if(c==2) g.m2=val/127.f; else if(c==11||c==4) g.expr=val/127.f;
        else if(c==64){ g.sus=val/127.f; if(val<64) for(auto&x:vo) x.pedal=false; }
        else if(c==120||c==123){ if(c==120) panic(); else { for(auto&x:vo){x.held=false;x.pedal=false;} nHeld=0; } }
        else if(c==99) nm=val; else if(c==98) nl=val; else if(c==6) dm=val;
    }
    void bend(int x14){ g.wheel=(x14-8192)/8192.f; if(g.wheel>0.9998f) g.wheel=1; }
    void pressure(int x){ g.press=x/127.f; }
    void polyPressure(int n,int x){ g.polyAt[n&127]=x/127.f; }

    void process(const float* inL,const float* inR,float* L,float* R,int n){
        for(int i=0;i<n;++i){
            float xl=inL?inL[i]:0, xr=inR?inR[i]:0; float l=0,r=0;
            for(int k=0;k<os;++k){
                if(ctl==0) control(); ctl=(ctl+1)%kCtl;
                float a=pxl+(xl-pxl)*(k+1)/os, b=pxr+(xr-pxr)*(k+1)/os; l=r=0;
                for(auto&x:vo) if(x.active) voiceTick(x,a,b,l,r);
                drv.run(l,r,v[pDriveType],driveAmt,sr);
                if(os==2){ dL.push(l); dR.push(r); }
            }
            pxl=xl; pxr=xr; if(os==2){ l=dL.get(); r=dR.get(); }
            l*=progLev; r*=progLev;
            fx.run(l,r,v,g.bpm,hsr,fxMod);
            if(bad(l)||bad(r)){ panic(); fx.reset(); drv=Drive(); l=r=0; }
            L[i]=l*outTrim; R[i]=r*outTrim;
        }
    }
private:
    static bool bad(float f){ uint32_t u; memcpy(&u,&f,4); return (u&0x7f800000u)==0x7f800000u; }
    Voice vo[NV]; float hsr=48000,sr=96000; int os=2,ctl=0; uint64_t clock=0; uint8_t heldN[32]; int nHeld=0; float lastNote=60;
    Osc::Bq oscLp; Rng grng; Drive drv; Fx fx; Half dL,dR; float pxl=0,pxr=0,driveAmt=0,progLev=0.8f,fxMod[5]={}; int nm=0,nl=0,dm=0;

    void rm(int i){ for(;i<nHeld-1;++i) heldN[i]=heldN[i+1]; --nHeld; }
    void kill(Voice& x){ x.active=x.held=x.pedal=false; for(auto&e:x.e){e.st=Env::IDLE;e.lv=0;} x.f1.reset(); x.f2.reset(); x.fresh=true; }
    int alloc(){ int b=-1; uint64_t a=~0ull; for(int i=0;i<NV;++i) if(!vo[i].active&&vo[i].age<a){a=vo[i].age;b=i;} if(b>=0) return b;
        a=~0ull; for(int i=0;i<NV;++i) if(!vo[i].held&&!vo[i].pedal&&vo[i].age<a){a=vo[i].age;b=i;} if(b>=0) return b;
        a=~0ull; for(int i=0;i<NV;++i) if(vo[i].age<a){a=vo[i].age;b=i;} return b; }
    void start(Voice& x,int n,int vel,int u,int cnt,bool legato,bool anyHeld=false){
        bool was=x.active; float prev=was&&v[pPoly]==0?x.pitch:lastNote;
        if(!was){ x.f1.reset(); x.f2.reset(); x.fresh=true; }
        x.note=n; x.held=true; x.pedal=false; x.vel=vel/127.f; x.age=++clock; x.uni=u; x.uniPos=cnt>1? 2.f*u/(cnt-1)-1.f : 0.f;
        x.target=(float)n; bool glide=!v[pPortaOff]&&(v[pPortaMode]==0||legato||anyHeld);
        x.portaFrom=glide?prev:(float)n; x.portaPos=glide?0.f:1.f; x.pitch=x.portaFrom;
        if(!legato){ x.rnd=x.rng.bi(); for(int l=0;l<2;++l){ int m=v[pLfo1Reset+l]; if(m==3||m==6) x.lfo[l].ph=0; } if(v[pShReset]==3||v[pShReset]==6) x.shPh=1; }
        for(int k=0;k<3;++k){ int b=pE1+13*k; float vt=v[b+eVel]/100.f; if(!legato||v[b+eRst]==0) x.e[k].vel=1.f-vt*(1.f-x.vel);
            if(!legato||v[b+eRst]==0||!was) { if(!was) x.e[k].lv=0; x.e[k].go(Env::ATK); } }
        x.active=true;
    }
    static float glissQ(float p){ return std::floor(p+0.5f); }
    float lfoRate(int l,float mod) const { static const float mul[25]={16,12,10.6667f,8,6,5.3333f,4,3,2.6667f,2,1.5f,1.3333f,1,.75f,.6667f,.5f,.375f,.3333f,.25f,.1875f,.1667f,.125f,.09375f,.08333f,.0625f};
        int off=l==2?v[pShOff]:v[pLfo1Off+l]; if(!off) return g.bpm/60.f*mul[l==2?v[pShSync]:v[pLfo1Sync+l]]; return lfoHz(clampf((l==2?v[pShRate]:v[pLfo1Rate+l])+1023*mod,0.f,1023.f)); }

    void control(){
        float dt=kCtl/sr; bool first=true;
        for(int l=0;l<2;++l){ g.lfo[l].ph+=lfoRate(l,0)*dt; g.lfo[l].ph-=std::floor(g.lfo[l].ph); }
        g.shPh+=lfoRate(2,0)*dt; bool gTick=g.shPh>=1; if(gTick) g.shPh-=std::floor(g.shPh);
        for(auto& x:vo){ if(!x.active) continue; voiceControl(x,dt,gTick);
            if(first){ driveAmt=clampf(v[pDrive]/100.f+x.dst[48],0,1); progLev=v[pProgLev]/100.f; for(int k=0;k<4;++k) fxMod[k]=x.dst[75+k]; fxMod[4]=x.dst[74]; first=false; } }
        if(first){ driveAmt=v[pDrive]/100.f; progLev=v[pProgLev]/100.f; for(float&f:fxMod) f=0; }
    }
    float cl01(float a) const { return clampf(a,0.f,1.f); }

    void voiceControl(Voice& x,float dt,bool gTick){
        const float* D=x.dst; bool gate=x.held||x.pedal;
        // portamento
        if(x.portaPos<1){ float t=portaMs(clampf(v[pPortaTime]+127*D[25],0.f,127.f))*0.001f; int ty=v[pPortaType]; if(ty&1) t*=std::max(0.02f,std::fabs(x.target-x.portaFrom)/12.f);
            x.portaPos=std::min(1.f,x.portaPos+dt/t); x.pitch=x.portaFrom+(x.target-x.portaFrom)*x.portaPos; if(ty>=2) x.pitch=glissQ(x.pitch); } else x.pitch=x.target;
        // LFOs
        for(int l=0;l<2;++l){ int m=v[pLfo1Reset+l]; bool mono=m==0||m==2||m==4||m==5; if(mono&&D[35+2*l]==0) x.lfo[l].ph=g.lfo[l].ph; else { x.lfo[l].ph+=lfoRate(l,D[35+2*l])*dt; x.lfo[l].ph-=std::floor(x.lfo[l].ph);} 
            float m1=v[pLfo1M1+l]/100.f; x.lamp[l]=(1-m1+m1*g.m1)*clampf(1.f+D[36+2*l],0.f,2.f); }
        // tracking generator
        { int in=v[pTrkIn]; int s= in<27? in+1 : in==27? S_SH : in<=31? S_VR+(in-28) : in<=33? S_CP+(in-32) : in==111? S_KX : S_CC+(in-34);
          float p=clampf(x.src(s,g),-1.f,1.f); int half=v[pTrkN]?16:12; float q=p*half+16; int i=clampi((int)std::floor(q),0,31); float f=q-i;
          x.trk=(v[pTrk0+i]+(v[pTrk0+i+1]-v[pTrk0+i])*f)/100.f; x.trkStep=v[pTrk0+clampi((int)std::floor(q+0.5f),0,32)]/100.f; }
        // sample & hold
        { bool mono=v[pShReset]==0||v[pShReset]==2||v[pShReset]>=4; bool tick=gTick; if(!mono||D[39]!=0){ x.shPh+=lfoRate(2,D[39])*dt; tick=x.shPh>=1; if(tick) x.shPh-=std::floor(x.shPh);} 
          if(tick){ int in=v[pShIn]; int s= in<27? in+1 : in<=34? S_VR+(in-27) : in==112? S_KX : S_CC+(in-35); if(s==S_VR) x.shTgt=x.rng.bi(); else if(s==S_GR) x.shTgt=x.rng.bi(); else x.shTgt=x.src(s,g); }
          float sm=clampf(v[pShSmooth]/100.f+D[40],0.f,1.f); float per=1.f/std::max(0.01f,lfoRate(2,D[39])); float a=sm<0.01f?1.f:1.f-std::exp(-dt/(sm*sm*per)); x.shOut+=a*(x.shTgt*clampf(1.f+D[41],0.f,2.f)-x.shOut); }
        // envelopes
        for(int k=0;k<3;++k){ int b=pE1+13*k; const float* E=D+52+7*k; Env::Set s; float rate=fastpow2(-E[1]*8.f);
            auto T=[&](int f,float m){ return 1000.f/(envMs(clampf(v[b+f]+255*m,0.f,255.f))*rate); };
            s.a=T(eAtk,E[2]); s.d=T(eDec,E[3]); s.st=v[b+eStm]>=256?-1.f:T(eStm,E[4]); s.s=clampf(v[b+eSus]/100.f+E[5],k?-1.f:0.f,1.f);
            s.r=v[b+eRel]>=256?-1.f:1000.f/(relMs(clampf(v[b+eRel]+255*E[6],0.f,255.f))*rate); s.asl=v[b+eAsl]; s.dsl=v[b+eDsl]; s.rsl=v[b+eRsl]; s.loop=v[b+eLoop]; s.freerun=v[b+eFree]!=0;
            bool h=x.held||(x.pedal&&v[b+ePed]); if(!h) x.e[k].gate(false,s); x.e[k].run(dt,s,h); }
        if(x.e[0].st==Env::IDLE && !gate){ kill(x); return; }
        // modulation matrix
        float N[80]={}; for(int m=0;m<12;++m){ int s=v[pM1+4*m],d=v[pM1+4*m+1]; if(d==0||d==73||s==0) continue; // measured: without a source the offset has no effect either
            float a=x.src(s,g)*v[pM1+4*m+2]*0.001f+v[pM1+4*m+3]*0.001f; N[d]+=a; }
        memcpy(x.dst,N,sizeof N);
        // pitch
        float dr=v[pDrift]/100.f; for(int k=0;k<5;++k){ x.drift[k]+=(x.driftT[k]-x.drift[k])*dt*0.8f; if(std::fabs(x.driftT[k]-x.drift[k])<0.05f) x.driftT[k]=x.rng.bi(); }
        float uni=x.uniPos*clampf(v[pUniDet]/100.f+D[26],0.f,1.f)*cal::kUnisonCents/100.f; float common=x.pitch-69.f+uni+12.f*(cal::kPitchFullOct*D[1]+cal::kPitchNarrowOct*D[79]);
        float wheel=(v[pWheelMode]==0||x.held)?g.wheel:0.f;
        for(int i=0;i<3;++i){ float p=common+12.f*v[pOct1+i]+v[pSemi1+i]+v[pFine1+i]*0.001f+wheel*v[pBend1+i]+12.f*(cal::kPitchFullOct*D[2+i]+cal::kPitchNarrowOct*D[5+i])+dr*x.drift[i]*cal::kDriftCents/100.f;
            float hz=440.f*fastpow2(p/12.f); while(hz>cal::kOscMaxHz) hz*=0.5f; float inc=hz/sr;  if(x.fresh) x.inc[i]=inc; x.dinc[i]=(inc-x.inc[i])/kCtl;
            x.o[i].wave=v[pWave1+i]; x.o[i].shape=clampf(v[pShape1+i]/100.f+D[8+i],-1.f,1.f); x.o[i].setPitch(hz,sr); }
        // filters
        float ev=x.e[1].lv*x.e[1].vel; float kt=(x.pitch-60.f)/12.f;
        auto fcalc=[&](float base,float env,float key,float mod,int dk){ return freqHz(base)*fastpow2(env*ev*cal::kFilterEnvOct+key*kt+mod*cal::kFilterModOct+dr*x.drift[dk]*0.05f); };
        float f1=fcalc(v[pFreq1],clampf(v[pEnvA1]/100.f+D[29],-1.f,1.f),v[pKey1]/100.f+D[30],D[27],3);
        Filter::design(x.c1,v[pFType1],f1,v[pRes1]/100.f+D[28],sr);
        float f2= v[pF2Mode]? f1*fastpow2(v[pF2Ofs]/100.f+D[31]*4.f) : fcalc(v[pFreq2],clampf(v[pEnvA2]/100.f+D[33],-1.f,1.f),v[pKey2]/100.f+D[34],D[31],4);
        Filter::design(x.c2,v[pFType2],f2,v[pRes2]/100.f+D[32],sr);
        // mixers
        float T[Voice::kA];
        for(int i=0;i<3;++i) T[Voice::A_L1+i]=1.f;
        const int lv[6]={pLev1,pLev2,pLev3,pLevR,pLevX,pLevN}; const int ld[6]={12,13,14,15,17,16}; float L[6]; for(int i=0;i<6;++i) L[i]=level(cl01(v[lv[i]]/100.f+D[ld[i]]));
        auto bal=[&](int p,int d){ return clampf(v[p]/50.f+D[d],-1.f,1.f); };
        const int bp[5]={pBal1,pBal2,pBal3,pBalR,pBalN}; const int bd[5]={18,19,20,21,22}; const int li[5]={0,1,2,3,5};
        for(int i=0;i<5;++i){ float b=bal(bp[i],bd[i]); T[Voice::A_1a+i]=L[li[i]]*0.5f*(1-b); T[Voice::A_1b+i]=L[li[i]]*0.5f*(1+b); }
        float xb=clampf(v[pBalX]/100.f+D[23],-1.f,1.f); // centre: left to filter 1, right to filter 2
        T[Voice::A_XLa]=L[4]*(xb<=0?1.f:1.f-xb); T[Voice::A_XRa]=L[4]*(xb<0?-xb:0.f); T[Voice::A_XLb]=L[4]*(xb>0?xb:0.f); T[Voice::A_XRb]=L[4]*(xb>=0?1.f:1.f+xb);
        T[Voice::A_LR]=T[Voice::A_LX]=T[Voice::A_LN]=1; T[Voice::A_F12]=level(cl01(v[pF1F2]/100.f+D[24])); T[Voice::A_FM]=cl01(v[pFmAmt]/1000.f+D[11]);
        float amp=level(clampf(x.e[0].lv*x.e[0].vel*clampf(1.f+D[49],0.f,2.f)*clampf(1.f+D[52],0.f,2.f),0.f,1.2f))*cal::kVoiceGain; float gp=clampf(D[51],-1.f,1.f);
        // measured: linear pan, -6 dB in the centre
        auto pan=[&](int lvl,int dl,int pn,int dp,float sgn,int a){ float gl=level(cl01(v[lvl]/100.f+D[dl]))*amp*sgn, p=clampf(v[pn]/100.f+D[dp]+gp,-1.f,1.f); T[a]=gl*0.5f*(1.f-p); T[a+1]=gl*0.5f*(1.f+p); };
        pan(pPostF1,42,pPan1,45,v[pF1Pol]?-1.f:1.f,Voice::A_G1L); pan(pPostF2,43,pPan2,46,1.f,Voice::A_G2L); pan(pPostP,44,pPanP,47,1.f,Voice::A_GPL);
        for(int i=0;i<Voice::kA;++i){ if(x.fresh) x.A[i]=(i>=Voice::A_G1L&&i<=Voice::A_GPR)?0.f:T[i]; x.dA[i]=(T[i]-x.A[i])/kCtl; }
        x.fresh=false;
    }

    inline void voiceTick(Voice& x,float xl,float xr,float& L,float& R){
        float* A=x.A; for(int i=0;i<Voice::kA;++i) A[i]+=x.dA[i]; for(int i=0;i<3;++i) x.inc[i]+=x.dinc[i];
        const int alg=v[pFmAlg]; const bool fm=A[Voice::A_FM]>1e-5f, lin=v[pFmType]==0; float fmA=A[Voice::A_FM];
        auto osc=[&](int i,float m,bool on,bool sy){ float inc=x.inc[i],pm=0; bool pmOn=false; if(on){ if(lin){ pm=m*fmA*cal::kFmIndex/(2*kPi); pmOn=true; } else inc=std::min(inc*fastpow2(m*fmA*cal::kFmExpOct),0.45f); }
            return x.o[i].finish(x.o[i].tick(inc,pm,pmOn,sy,x.wt1,v[pSyncHard]!=0),oscLp,on); };
        bool sync=!v[pSyncOff];
        float n1=osc(0, alg==1? 0.5f*(x.o2+x.o3) : x.o2, fm, false); x.wr1=x.o[0].wrapped; x.wt1=x.o[0].wrapT;
        x.o3=osc(2,0,false,sync&&v[pSyncTgt]&&x.wr1);
        x.o2=osc(1,x.o3,fm&&alg==0,sync&&x.wr1); x.o1=n1;
        float ring=x.o1*x.o2*cal::kRingGain, ns=0;
        if(v[pLevN]||x.dst[16]!=0){ float w=x.rng.bi(); if(v[pNoise]) ns=w*cal::kNoiseGain; else { // Kellet pink
            float*p=x.pk; p[0]=.99886f*p[0]+w*.0555179f; p[1]=.99332f*p[1]+w*.0750759f; p[2]=.969f*p[2]+w*.153852f; p[3]=.8665f*p[3]+w*.3104856f; p[4]=.55f*p[4]+w*.5329522f; p[5]=-.7616f*p[5]-w*.016898f; ns=(p[0]+p[1]+p[2]+p[3]+p[4]+p[5]+p[6]+w*.5362f)*.364f; p[6]=w*.115926f; } }
        float a=x.o1*A[Voice::A_1a]+x.o2*A[Voice::A_2a]+x.o3*A[Voice::A_3a]+ring*A[Voice::A_Ra]+ns*A[Voice::A_Na]+xl*A[Voice::A_XLa]+xr*A[Voice::A_XRa];
        float b=x.o1*A[Voice::A_1b]+x.o2*A[Voice::A_2b]+x.o3*A[Voice::A_3b]+ring*A[Voice::A_Rb]+ns*A[Voice::A_Nb]+xl*A[Voice::A_XLb]+xr*A[Voice::A_XRb];
        float y1=x.f1.run(a+1e-18f,x.c1); float b2=b+y1*A[Voice::A_F12]; float y2=x.f2.run(b2+1e-18f,x.c2);
        float pre; switch(v[pPreSig]){ case 0: pre=x.o1; break; case 1: pre=x.o2; break; case 2: pre=x.o3; break; case 3: pre=a; break; case 4: pre=b2; break; case 5: pre=ring; break; default: pre=ns; }
        L+=y1*A[Voice::A_G1L]+y2*A[Voice::A_G2L]+pre*A[Voice::A_GPL]; R+=y1*A[Voice::A_G1R]+y2*A[Voice::A_G2R]+pre*A[Voice::A_GPR];
    }
};
} // namespace kation
