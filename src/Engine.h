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
constexpr float kLadderClip     = 5.7f;   // measured: hard limit at the ladder input, from the level of the self-oscillation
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
    inline void runSat(float x,float g,float k){ run(x,g,k); a=clampf(a,-24.f,24.f); }
};
struct Ladder { // zero-delay 4-pole ladder, saturating input stage
    float s[4]={}; float y[4]={}, u=0;
    void reset(){ for(float&q:s)q=0; }
    inline void run(float x,float G,float k,float clip){
        // G = g/(1+g)
        float G2=G*G, g1=1.f-G;
        float S=g1*(G2*G*s[0]+G2*s[1]+G*s[2]+s[3]);
        u=(x-k*S)/(1.f+k*G2*G2);
        u=clampf(u,-clip,clip);
        float z=u; for(int i=0;i<4;++i){ float v=(z-s[i])*G; y[i]=v+s[i]; s[i]=y[i]+v; z=y[i]; }
    }
};
// Laws and constants below were fitted to recordings of an Ion (noise through every type).
struct Filter {
    Ladder l1; Svf v[6]; float ap[8][4]={}, st[8]={}, fb[4]={}, lpz=0; int apw=0;
    static constexpr int N=8192; std::array<float,N> buf; int w=0;
    Filter(){ reset(); }
    void reset(){ l1.reset(); for(auto&q:v)q.reset(); memset(ap,0,sizeof ap); memset(fb,0,sizeof fb); for(float&q:st)q=0; lpz=0; buf.fill(0); w=0; }
    float delayRead(float d) const { d=clampf(d,1.f,N-3.f); int i=(int)d; float f=d-i; float a=buf[(w-i)&(N-1)], b=buf[(w-i-1)&(N-1)]; return a+f*(b-a); }
    struct Co { int type; float g,G,k,r,fc,sr,gain,lp,d1,d2,d3,b2,b3; float fg[6],fk[6],fa[6]; int nf, m; };
    static float gOf(float f,float sr){ return std::tan(kPi*clampf(f,8.f,sr*0.45f)/sr); }
    static float ip(float x,float a,float b,float c){ // log-frequency through the three measured cutoffs 212 Hz, 1 kHz, 4.4 kHz
        a=std::log2(a); b=std::log2(b); c=std::log2(c); return fastpow2(x<0.566f? b+(x-0.566f)*(b-a)/0.224f : b+(x-0.566f)*(c-b)/0.216f); }

    static float apSr(float k,float sr){ if(std::fabs(sr-48000.f)<1.f) return k; float t=std::tan(std::min(1.5f,std::atan((1+k)/(1-k))*48000.f/sr)); return (t-1)/(t+1); } // all-pass coefficient measured at 48 kHz
    static void design(Co& c,int type,float fc,float res,float sr){
        c.type=type; float r=c.r=clampf(res,0.f,1.f); c.sr=sr; c.gain=1; c.nf=0; float k=0, m=1;
        float p=clampf(std::log(std::max(fc,20.f)/20.f)/6.907755f,0.f,1.02f), raw=p*1023.f; // position on the cutoff scale
        switch(type){
            case F_MG: k=4.41f*r; if(fc>5500.f) k=std::min(k,3.9f); m=1.f+1.55e-5f*fc; c.gain=3.f; break;
            case F_OBLP: case F_OBBP: case F_OBHP: k=1.27f-1.22f*r; break;
            case F_RP: k=0.1f+3.8f*std::pow(r,1.3f); m=1.18f-0.16f*r; c.gain=(1.f+k)*(0.89f+0.6f*r*r*r); break;
            case F_TB: k=8.02f*r; m=0.58f; c.gain=7.6f; break;
            case F_JP: k=0.2f+0.4f*r+2.1f*r*r; m=1.08f; c.gain=1.f+k; break;
            case F_8POLE: k=0.07f+0.3f*r+1.5f*r*r; m=1.239f+1.24f*r-0.19f*r*r; c.gain=1.f+k; break;
            case F_OPHP: k=0.7f*r+3.28f*r*r; m=0.394f+0.5f*r+0.11f*r*r; c.gain=1.27f*(1.f+k); break;
            case F_8VE: c.nf=2; for(int i=0;i<2;++i){ c.fg[i]=gOf(fc*(i?1.f:0.5f),sr); c.fk[i]=0.36f*std::pow(1.f-r,1.25f)+0.001f; } c.gain=1.58f; break;
            case F_6BP: c.nf=3; for(int i=0;i<3;++i){ c.fg[i]=gOf(fc*(i?1.358f-0.53f*r+0.15f*r*r:0.541f+0.6f*r-0.09f*r*r),sr); c.fk[i]=1.567f-1.04f*r; } c.gain=6.3f; break;
            case F_WARP: k=0.6f+0.3f*r; c.m=clampi((int)(sr/48000.f+0.5f),1,4); c.lp=apSr(std::min(0.f,-0.875f+0.00095f*raw),sr/c.m); break; // lp = all-pass coefficient
            case F_COMB1: case F_COMB2: { // two taps whose distances add up to 8.4 ms
                float a=clampf((r-0.4f)*2.f,0.f,1.f); c.d1=(8.5f+0.2009f*raw)*sr/48000.f; c.d2=(393.6f-0.2018f*raw)*sr/48000.f; c.d3=c.d2+2.5f*sr/48000.f; c.b2=0.41f*(1.f-a); c.b3=-0.33f*a; k=0; break; }
            case F_COMB3: case F_COMB4: c.d1=std::max(1.f,(392.f-0.4255f*raw)*sr/48000.f); k=0.92f*r; c.lp=1.f-std::exp(-2*kPi*8000.f/sr); break;
            case F_FORM1: case F_FORM2: case F_FORM3: {
                static const float P[3][5][3]={{{287,694,1594},{829,1896,4459},{1761,3498,7324},{0,0,0},{0,0,0}},
                                               {{88,220,548},{287,1099,3829},{621,1890,6352},{0,0,0},{0,0,0}},
                                               {{428,706,970},{1333,2186,3023},{2227,3636,5563},{3891,5317,8388},{5300,6996,11162}}};
                static const float A[3][5]={{1.25f,0.50f,0.28f,0,0},{0.63f,0.35f,0.31f,0,0},{0.70f,0.40f,0.22f,0.125f,0.14f}};
                int t=type-F_FORM1; c.nf=t==2?5:3; float q=0.67f*std::exp(-1.7f*r); for(int i=0;i<c.nf;++i){ c.fg[i]=gOf(ip(p,P[t][i][0],P[t][i][1],P[t][i][2]),sr); c.fk[i]=q; c.fa[i]=A[t][i]; } break; }
            case F_BAND: { // resonant 4-pole high-pass and low-pass, resonance pulls the edges together
                float lo=p-(0.199f+0.22f*(1.f-r)*(1.f-r)); static const float W[5]={2.5f,1.8f,1.15f,0.60f,0.2f}; float x=r*4.f; int i=std::min(3,(int)x); float hi=p+std::pow(std::max(0.f,1.f-p),2.08f)*(W[i]+(x-i)*(W[i+1]-W[i]));
                float q=0.7f*r+3.28f*r*r; c.fk[0]=q; c.fk[1]=0.2f+3.4f*std::pow(r,1.3f);
                c.fg[0]=gOf(20.f*std::pow(1000.f,std::max(lo,-0.2f))*(0.394f+0.5f*r+0.11f*r*r),sr); c.fg[1]=gOf(20.f*std::pow(1000.f,std::min(hi,1.05f))*(1.18f-0.16f*r),sr); c.fg[1]/=1.f+c.fg[1]; c.gain=0.53f*(1.f+c.fk[0])*(1.f+c.fk[1]); break; }
            default: break;
        }
        c.k=k; c.fc=clampf(fc*m,8.f,sr*0.45f); c.g=std::tan(kPi*c.fc/sr); c.G=c.g/(1.f+c.g);
    }
    inline float run(float x,const Co& c){
        switch(c.type){
            case F_BYPASS: return x;
            case F_MG: l1.run(x,c.G,c.k,cal::kLadderClip); return c.gain*l1.y[3];
            case F_OBLP: v[0].runSat(x,c.g,c.k); return v[0].lp;
            case F_OBBP: v[0].runSat(x,c.g,c.k); return v[0].bp;
            case F_OBHP: v[0].runSat(x,c.g,c.k); return v[0].hp;
            case F_RP: { // measured: strong even harmonics from a rectifying input stage
                float e=0.523f*(std::sqrt(x*x+0.02f)-0.1414f); lpz+=0.0005f*(e-lpz); l1.run(x+e-lpz,c.G,c.k,cal::kLadderClip);
                float y=c.gain*l1.y[3], q=y/(y>0?1.24f:1.9f); q*=q; return y/std::sqrt(std::sqrt(1.f+q*q)); }
            case F_JP: l1.run(x,c.G,c.k,cal::kLadderClip); return c.gain*l1.y[3];
            case F_TB: { Ladder&l=l1; float G=c.G,g1=1-G; float S=g1*(G*G*l.s[0]+G*l.s[1]+l.s[2]);
                float u=(x-c.k*S)/(1+c.k*G*G*G); u=clampf(u,-cal::kLadderClip,cal::kLadderClip); float z=u;
                for(int i=0;i<3;++i){ float q=(z-l.s[i])*G; l.y[i]=q+l.s[i]; l.s[i]=l.y[i]+q; z=l.y[i]; } return c.gain*z; }
            case F_8POLE: { float G=c.G,g1=1.f-G,S=0; for(int i=0;i<8;++i) S=G*S+g1*st[i]; float G2=G*G,G8=G2*G2; G8*=G8;
                float z=(x-c.k*S)/(1.f+c.k*G8); for(int i=0;i<8;++i){ float q=(z-st[i])*G,y=q+st[i]; st[i]=y+q; z=y; } return c.gain*z; }
            case F_OPHP: { Ladder&l=l1; float A=1.f/(1.f+c.g); float S=0; for(int i=0;i<4;++i) S=A*(S-l.s[i]);
                float A2=A*A; float z=(x-c.k*S)/(1.f+c.k*A2*A2); z=clampf(z,-cal::kLadderClip,cal::kLadderClip);
                for(int i=0;i<4;++i){ float h=(z-l.s[i])*A; l.s[i]+=2.f*c.g*h; z=h; } return c.gain*z; }
            case F_8VE: case F_6BP: { float z=x; for(int i=0;i<c.nf;++i){ v[i].runSat(z,c.fg[i],c.fk[i]); z=v[i].bp; } return c.gain*z; }
            case F_WARP: { // dry + 8 equal all-passes with feedback, one 48 kHz sample late; c.m keeps the 48 kHz response when oversampled
                int t=apw; if(++apw>=c.m) apw=0; float a=c.lp, z=x+c.k*fb[t];
                for(int i=0;i<8;++i){ float y=a*z+ap[i][t]; ap[i][t]=z-a*y; z=y; } fb[t]=clampf(z,-24.f,24.f); return 0.375f*(x+z); }
            case F_COMB1: case F_COMB2: { buf[w=(w+1)&(N-1)]=x; float d=0.48f*delayRead(c.d1)+c.b2*delayRead(c.d2)+c.b3*delayRead(c.d3); return 1.02f*(c.type==F_COMB1?x+d:x-d); }
            case F_COMB3: case F_COMB4: { float d=delayRead(c.d1-1.f); lpz+=c.lp*(d-lpz); d=c.type==F_COMB3?lpz:-lpz; float y=x+c.k*d; buf[w=(w+1)&(N-1)]=sat(y*0.1f)*10.f; return y+d; }
            case F_FORM1: case F_FORM2: case F_FORM3: { float y=0; for(int i=0;i<c.nf;++i){ v[i].run(x,c.fg[i],c.fk[i]); y+=v[i].bp*c.fa[i]; } return y; }
            case F_BAND: { float A=1.f/(1.f+c.fg[0]),S=0; for(int i=0;i<4;++i) S=A*(S-st[i]); float A2=A*A,z=(x-c.fk[0]*S)/(1.f+c.fk[0]*A2*A2);
                for(int i=0;i<4;++i){ float h=(z-st[i])*A; st[i]+=2.f*c.fg[0]*h; z=h; } l1.run(z,c.fg[1],c.fk[1],cal::kLadderClip); return c.gain*l1.y[3]; }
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
// Measured with a 130 Hz sine at five levels and drive 0, 50 and 100. Every type passes the signal
// unchanged at 0. Attack and release times come from 20 dB level steps.
struct Drive {
    float env=0,hpL=0,hpR=0,lpL=0,lpR=0;
    static float ip3(float a,float v0,float v50,float v100){ return a<0.5f? v0+(v50-v0)*2*a : v50+(v100-v50)*(2*a-1); }
    static float gainDb(bool lim,float amt,float lev){ // static curves, level in dB re one full-scale oscillator
        static const float X[5]={-20.6f,-13.9f,-7.8f,-3.5f,0.f};
        static const float G[2][2][5]={{{11.2f,10.5f,6.8f,5.2f,4.1f},{15.3f,12.5f,8.5f,6.6f,5.3f}},{{9.f,5.5f,3.1f,2.f,1.4f},{10.2f,6.4f,3.8f,2.5f,1.7f}}};
        auto g=[&](int a){ const float* q=G[lim][a]; if(lev<=X[0]) return std::min(a?24.f:lim?14.f:12.f,q[0]+(q[0]-q[1])/6.7f*(X[0]-lev)); if(lev>=0) return q[4]-lev*(lim?0.6f:0.35f);
            int i=0; while(lev>X[i+1]) ++i; return q[i]+(q[i+1]-q[i])*(lev-X[i])/(X[i+1]-X[i]); };
        return ip3(amt,0.f,g(0),g(1)); }
    void run(float& l,float& r,int type,float amt,float sr){
        if(type==0) return; float x=l*4.f,y=r*4.f; // 1.0 = one oscillator at full level, centred
        if(type<=2){ float in=std::max(std::fabs(x),std::fabs(y)); if(type==2) in*=in;
            float ca=1.f-std::exp(-1.f/(sr*(type==2?0.003f:0.035f))), cr=1.f-std::exp(-1.f/(sr*(type==2?0.007f:0.035f))); env+=(in>env?ca:cr)*(in-env);
            float e=type==2? std::sqrt(2.f*env) : env; float g=std::pow(10.f,0.05f*gainDb(type==2,amt,20.f*std::log10(e+1e-6f))); l*=g; r*=g; return; }
        // clean path plus or minus a saturated path
        float c,S,G,f=0; switch(type){
            case 3: c=1.f-0.1f*std::min(1.f,2*amt); S=1.29f; G=0.08f*std::pow(150.f,amt); break;                       // Tube Overdrive
            case 4: c=1.f+0.8f*std::min(1.f,2*amt); S=-1.5f; G= amt<0.5f? 1.88f*amt : 0.94f*std::pow(20.f,2*amt-1.f); break; // Distortion: saturated minus clean
            case 5: c=1.f+0.83f*std::min(1.f,2*amt); S=0.75f; G= amt<0.5f? amt : 0.5f*std::pow(50.f,2*amt-1.f); f=300.f; break; // Tube Amp: dull saturation
            default: c=1.f-0.4f*amt; S=1.65f; G= amt<0.5f? 1.45f*amt : 0.72f*std::pow(20.f,2*amt-1.f); break;          // Fuzz Pedal
        }
        float a=S*sat(G*x), b=S*sat(G*y); if(f>0){ float k=1.f-std::exp(-2*kPi*f/sr); lpL+=k*(a-lpL); lpR+=k*(b-lpR); a=lpL; b=lpR; }
        l=0.25f*(c*x+a); r=0.25f*(c*y+b);
    }
};

// ------------------------------------------------------------------ master effects (run at host rate)
struct Fx {
    static constexpr int N=32768; std::vector<float> bl,br; int w=0; float ph=0; float apL[4][64]={},apR[4][64]={}; float fL[4]={},fR[4]={},fbL=0,fbR=0; int pt=0;
    Fx():bl(N,0.f),br(N,0.f){}
    void reset(){ std::fill(bl.begin(),bl.end(),0.f); std::fill(br.begin(),br.end(),0.f); memset(apL,0,sizeof apL); memset(apR,0,sizeof apR); memset(fL,0,sizeof fL); memset(fR,0,sizeof fR); fbL=fbR=0; }
    static float rd(const std::vector<float>& b,int w,float d){ d=clampf(d,1.f,N-3.f); int i=(int)d; float f=d-i; float a=b[(w-i)&(N-1)],c=b[(w-i-1)&(N-1)]; return a+f*(c-a); }
    static float lim(float x){ return clampf(x,-8.f,8.f); }
    static float lerp(float dry,float half,float wet,float m){ return m<0.5f? dry+2*m*(half-dry) : half+(2*m-1)*(wet-half); } // dry, both, wet
    float fbs=0;
    void run(float& l,float& r,const int* v,float bpm,float sr,const float* mod){
        int type=v[pFxType]; if(type==0||type==6) return;
        float mix=clampf((v[pFxMix]+100)/200.f+mod[4],0,1), a=v[pFxA]/100.f+mod[0], b=clampf(v[pFxB]/100.f+mod[1],0.f,1.f), dep=clampf(v[pFxD]/100.f+mod[3],0.f,1.f);
        bool super=type==1; bool synced=(super?v[pFxG]:v[pFxF])==0;
        static const float mul[25]={16,12,10.6667f,8,6,5.3333f,4,3,2.6667f,2,1.5f,1.3333f,1,.75f,.6667f,.5f,.375f,.3333f,.25f,.1875f,.1667f,.125f,.09375f,.08333f,.0625f};
        float rate=synced? bpm/60.f*mul[clampi(v[pFxH],0,24)] : fxLfoHz(clampf(v[pFxC]+127*mod[2],0.f,127.f));
        ph+=rate/sr; if(ph>=1) ph-=1; float ph2=ph+0.25f; if(ph2>=1) ph2-=1;
        auto lf=[&](float p){ return v[pFxE]==0? std::sin(2*kPi*p) : 1.f-4.f*std::fabs(p-0.5f); };
        float m1=lf(ph),m2=lf(ph2); a=clampf(a,-0.97f,0.97f); float wl=l,wr=r;
        // Measured with modulation off at B = 0, 25, 50, 75, 100 and A = -90, 0, 50, 90 plus full depth.
        // Phasers: equal all-passes, coefficient linear in B and in the LFO.
        auto stages=[&](float x,float* z,int st,float k){ for(int i=0;i<st;++i){ float y=k*x+z[i]; z[i]=x-k*y; x=y; } return x; };
        int pm=clampi((int)(sr/48000.f+0.5f),1,4); if(++pt>=pm) pt=0; float ps=sr/pm; // all-passes keep their 48 kHz response at any rate
        float k0=-0.054f-0.868f*b, kL=Filter::apSr(clampf(k0+0.21f*dep*m1,-0.985f,0.3f),ps), kR=Filter::apSr(clampf(k0+0.21f*dep*m2,-0.985f,0.3f),ps);
        if(type==1){ static const int st[6]={4,8,16,32,48,64}; int n=st[clampi(v[pFxF],0,5)]; float q=0.1f+0.36f*a; // feedback goes around dry and wet
            float ul=l+q*fL[pt], ur=r+q*fR[pt], pl=lim(stages(ul,apL[pt],n,kL)), pr=lim(stages(ur,apR[pt],n,kR)); fL[pt]=pl; fR[pt]=pr; l=lerp(l,0.5f*(ul+pl),pl,mix); r=lerp(r,0.5f*(ur+pr),pr,mix); return; }
        if(type==2){ float t=a<0?-a/0.9f:0.f, q= a<0? 0.25f-0.5f*t : 0.25f+0.4f*a, d=1.22f-0.96f*t, g=1.04f+0.76f*t;
            float pl=lim(stages(l+q*fL[pt],apL[pt],16,kL)), pr=lim(stages(r+q*fR[pt],apR[pt],16,kR)); fL[pt]=pl; fR[pt]=pr; l=lerp(l,0.5f*(d*l+g*pl),g*pl,mix); r=lerp(r,0.5f*(d*r+g*pr),g*pr,mix); return; }
        w=(w+1)&(N-1); float ms=sr*0.001f;
        if(type==3){ // Theta Flanger: one tap of 9.24 ms at B = 100. The phase shifter inside it is only approximated.
            float x1=l+0.75f*a*fbL, y1=r+0.75f*a*fbR; bl[w]=lim(stages(x1,apL[pt],4,Filter::apSr(-0.8f+0.05f*m1,ps))); br[w]=lim(stages(y1,apR[pt],4,Filter::apSr(-0.8f+0.05f*m2,ps))); float d=0.02f+9.2f*b;
            fbL=rd(bl,w,ms*(d+2.2f*dep*m1)); fbR=rd(br,w,ms*(d+2.2f*dep*m2)); wl=0.85f*l+0.75f*fbL; wr=0.85f*r+0.75f*fbR; }
        else if(type==4){ // Thru Zero: moving tap minus a tap fixed at 5 ms
            bl[w]=lim(l+0.25f*a*fbL); br[w]=lim(r+0.25f*a*fbR); float d=0.02f+9.9f*b;
            float x1=rd(bl,w,ms*(d+2.2f*dep*m1)), y1=rd(br,w,ms*(d+2.2f*dep*m2)); fbL=x1; fbR=y1; wl=x1-rd(bl,w,ms*5.004f); wr=y1-rd(br,w,ms*5.004f); }
        else if(type==5){ // Chorus: three taps, the LFO only lengthens them
            bl[w]=lim(l+0.2f*a*fbL); br[w]=lim(r+0.2f*a*fbR); float d=4.583f+4.57f*b;
            auto taps=[&](const std::vector<float>& q,float m){ float e=0.417f*dep*(1+m); fbs=rd(q,w,ms*(d+e)); return 0.42f*(0.42f*rd(q,w,ms*(0.9045f*d+2.5f*e))+fbs+0.48f*rd(q,w,ms*(1.0455f*d+0.25f*e))); };
            wl=0.85f*l+taps(bl,m1); fbL=fbs; wr=0.85f*r+taps(br,m2); fbR=fbs; }
        else { float d=clampf((float)v[pFxA],1.f,80.f)*1.0025f, g=0.98f*clampf(v[pFxB]/100.f,0.f,1.f); wl=-rd(bl,w,ms*d); wr=-rd(br,w,ms*d); bl[w]=lim(l+g*wl); br[w]=lim(r+g*wr); } // Slap Back: A in ms, inverted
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
        Filter::design(x.c1,kFilterModel[v[pFType1]],f1,v[pRes1]/100.f+D[28],sr);
        float f2= v[pF2Mode]? f1*fastpow2(v[pF2Ofs]/100.f+D[31]*4.f) : fcalc(v[pFreq2],clampf(v[pEnvA2]/100.f+D[33],-1.f,1.f),v[pKey2]/100.f+D[34],D[31],4);
        Filter::design(x.c2,kFilterModel[v[pFType2]],f2,v[pRes2]/100.f+D[32],sr);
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
