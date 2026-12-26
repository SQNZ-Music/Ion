// Offline renderer: plays an SMF (notes, CC, SysEx patches) through the engine, optional
// stereo WAV as external input, writes 32-bit float WAV. Also: "render --table" prints the parameter table.
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <chrono>
#include "../src/Engine.h"
using namespace kation;
typedef std::vector<uint8_t> Bytes;
static Bytes slurp(const char* p){ std::ifstream f(p,std::ios::binary); return Bytes((std::istreambuf_iterator<char>(f)),{}); }
struct Ev{ double t; Bytes d; };
static uint32_t be(const uint8_t*p,int n){ uint32_t v=0; while(n--) v=v<<8|*p++; return v; }
static std::vector<Ev> readMid(const Bytes& b){
    std::vector<std::pair<uint64_t,Bytes>> raw; int div=be(&b[12],2),nt=be(&b[10],2); size_t p=14; double tempo=500000;
    for(int t=0;t<nt;++t){ size_t len=be(&b[p+4],4),q=p+8,end=q+len; p=end; uint64_t tick=0; uint8_t rs=0;
        auto vl=[&]{ uint32_t v=0; uint8_t c; do{c=b[q++]; v=v<<7|(c&127);}while(c&128); return v; };
        while(q<end){ tick+=vl(); uint8_t s=b[q]; if(s&128) ++q; else s=rs;
            if(s==0xFF){ uint8_t ty=b[q++]; uint32_t l=vl(); if(ty==0x51) tempo=be(&b[q],3); q+=l; }
            else if(s==0xF0){ uint32_t l=vl(); Bytes d{0xF0}; d.insert(d.end(),&b[q],&b[q]+l); q+=l; raw.push_back({tick,d}); }
            else { rs=s; int n=((s&0xF0)==0xC0||(s&0xF0)==0xD0)?1:2; Bytes d{s}; for(int i=0;i<n;++i) d.push_back(b[q++]); raw.push_back({tick,d}); } } }
    std::stable_sort(raw.begin(),raw.end(),[](auto&a,auto&c){return a.first<c.first;}); std::vector<Ev> e; for(auto&r:raw) e.push_back({r.first*tempo/1e6/div,r.second}); return e; }
static bool readWav(const char* f,std::vector<float>& L,std::vector<float>& R,int& sr){ Bytes b=slurp(f); if(b.size()<44) return false; size_t p=12; int ch=0,bits=0,fmt=0;
    auto le=[&](size_t o,int n){ uint32_t v=0; for(int i=n-1;i>=0;--i) v=v<<8|b[o+i]; return v; };
    while(p+8<=b.size()){ uint32_t l=le(p+4,4); if(!memcmp(&b[p],"fmt ",4)){ fmt=le(p+8,2); ch=le(p+10,2); sr=le(p+12,4); bits=le(p+22,2); }
        if(!memcmp(&b[p],"data",4)){ size_t B=bits/8,n=std::min<size_t>(l,b.size()-p-8)/(B*ch); L.resize(n);R.resize(n); for(size_t i=0;i<n;++i) for(int c=0;c<2;++c){ size_t o=p+8+(i*ch+std::min(c,ch-1))*B; float v; if(fmt==3||(bits==32&&fmt!=1)) memcpy(&v,&b[o],4); else v=(int32_t)(le(o,B)<<(32-bits))/2147483648.f; (c?R:L)[i]=v; } return true; }
        p+=8+l+(l&1); } return false; }
int main(int c,char**a){
    if(c>1&&!strcmp(a[1],"--table")){ printf("["); for(int i=0;i<kNumPatch;++i){ auto&p=kParams[i]; printf("%s{\"id\":\"%s\",\"name\":\"%s\",\"enc\":%d,\"off\":%d,\"mask\":%d,\"shift\":%d,\"add\":%d,\"min\":%d,\"max\":%d,\"def\":%d}",i?",":"",p.id,p.name,p.enc,p.off,p.mask,p.shift,p.add,p.min,p.max,p.def);} puts("]"); return 0; }
    if(c>1&&!strcmp(a[1],"--init")){ auto e=patchToSyx(Patch()); fwrite(&e[0],1,e.size(),stdout); return 0; }
    if(c<4){ puts("render in.mid|patch.syx out.wav seconds [sr] [ext.wav]"); return 1; }
    int sr=c>4?atoi(a[4]):48000; size_t n=(size_t)(atof(a[3])*sr); std::vector<float> xl,xr; int xs=0; bool ext=c>5&&readWav(a[5],xl,xr,xs); if(ext&&xs!=sr){ puts("sample rate mismatch"); return 1; }
    xl.resize(n+512);xr.resize(n+512); auto ev=readMid(slurp(a[1])); static Engine e; e.setSampleRate(sr); std::vector<float> L(n),R(n);
    size_t k=0; auto t0=std::chrono::steady_clock::now();
    for(size_t i=0;i<n;){ size_t nx=std::min(n,i+256); while(k<ev.size()&&(size_t)(ev[k].t*sr)<=i){ auto&d=ev[k++].d; int s=d[0]&0xF0;
            if(d[0]==0xF0){ auto p=parseSyx(&d[0],d.size()); if(!p.empty()) for(int q=0;q<kNumPatch;++q) e.setParam(q,p[0].v[q]); }
            else if(s==0x90) e.noteOn(d[1],d[2]); else if(s==0x80) e.noteOff(d[1],d[2]); else if(s==0xB0) e.cc(d[1],d[2]); else if(s==0xE0) e.bend(d[1]|d[2]<<7); }
        if(k<ev.size()) nx=std::min(nx,std::max(i+1,(size_t)(ev[k].t*sr))); e.process(&xl[i],&xr[i],&L[i],&R[i],nx-i); i=nx; }
    double el=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count(); fprintf(stderr,"%.1fs audio in %.2fs\n",(double)n/sr,el);
    FILE*f=fopen(a[2],"wb"); uint32_t dl=n*8,rl=36+dl,fl=16,br=sr*8; uint16_t fm=3,ch=2,ba=8,bi=32; uint32_t srr=sr; fwrite("RIFF",1,4,f);fwrite(&rl,4,1,f);fwrite("WAVEfmt ",1,8,f);fwrite(&fl,4,1,f);fwrite(&fm,2,1,f);fwrite(&ch,2,1,f);fwrite(&srr,4,1,f);fwrite(&br,4,1,f);fwrite(&ba,2,1,f);fwrite(&bi,2,1,f);fwrite("data",1,4,f);fwrite(&dl,4,1,f);
    std::vector<float> o(2*n); for(size_t i=0;i<n;++i){o[2*i]=L[i];o[2*i+1]=R[i];} fwrite(&o[0],4,2*n,f); fclose(f); return 0; }
