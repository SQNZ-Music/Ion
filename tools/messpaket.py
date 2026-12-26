#!/usr/bin/env python3
"""Aufruf: messpaket.py AUSGABEORDNER A|B|C
Erzeugt Messsequenz (MIDI), Pruefsignal (WAV), Einzelpatches und Segmentliste."""
import json,subprocess,sys,os,struct,math,wave
import numpy as np
here=os.path.dirname(os.path.abspath(__file__)); out=sys.argv[1]; os.makedirs(out+'/Einzelpatches',exist_ok=True)
R=here+'/../render'; TB={p['id']:p for p in json.loads(subprocess.check_output([R,'--table']))}
INIT=subprocess.check_output([R,'--init'])
SR=48000
PART=sys.argv[2]
PK={'A':('osc','fm','sync','ring','noise'),'B':('filter','filterloud','selfosc'),'C':('depth','env','vel','lev','pan','lfo','uni','poly','drive','fx')}[PART]
NAME={'A':'Oszillatoren','B':'Filter','C':'Rest'}[PART]
def dec(b):
    o=bytearray()
    for k in range(0,len(b),8):
        g=b[k:k+8]; o+=bytes(x|(((g[0]>>(6-n))&1)<<7) for n,x in enumerate(g[1:]))
    return o
def enc(d):
    o=bytearray()
    for k in range(0,len(d),7):
        g=d[k:k+7]; o.append(sum(((x>>7)&1)<<(6-n) for n,x in enumerate(g))); o+=bytes(x&127 for x in g)
    return bytes(o)
def patch(name,**kw):
    d=dec(INIT[1:-1]); d[63:78]=name.encode()[:14].ljust(15,b'\0')
    for k,v in kw.items():
        p=TB[k]; assert p['min']<=v<=p['max'],(k,v); r=v-p['add']; o=p['off']
        if p['enc']==0: d[o]=(d[o]&~p['mask'])|((r<<p['shift'])&p['mask'])
        elif p['enc'] in(1,2): d[o]=r&255
        else: d[o:o+2]=struct.pack('>h',r)
    c=(-sum(struct.unpack_from('>78I',d,63)))&0xffffffff; struct.pack_into('>I',d,15,c)
    return b'\xf0'+enc(d)+b'\xf7'
B=dict(type1=0,amp_vel=0,amp_dec=0,amp_rel=20,uni_off=1,porta_off=1,drift=0,drive_type=0,fx_type=0,prog_lev=80,key1=0,key2=0,bend1=2)
X=dict(B,lev1=0,levx=100,balx=0)
ev=[];segs=[];t=1.0;ext=[]
def seg(name,p,dur,notes,sig=None,gap=0.35,**info):
    global t
    if info['kind'] not in('ref','level') and info['kind'] not in PK: return
    s=patch(name,**p); i=len(segs)+{'A':0,'B':100,'C':200}[PART]; ev.append((t,s)); (open(f'{out}/Einzelpatches/{PART}{i%100:03d}_{name}.syx','wb').write(s) if info['kind'] not in('ref','level') or PART=='A' else 0)
    t0=t+1.0
    for (dt,n,vel,l) in notes: ev.append((t0+dt,bytes([0x90,n,vel]))); ev.append((t0+dt+l,bytes([0x80,n,64])))
    if sig is not None: ext.append((t0+0.25,sig))
    segs.append(dict(i=i,name=name,patch=p,start=round(t0,4),dur=dur,notes=notes,sig=0.25 if sig is not None else None,**info)); t=t0+dur+gap
def cc(dt,n,v): ev.append((segs_t+dt,bytes([0xB0,n,v])))
SW=4.0
def sweep(a): return ('sweep',a)
def ramp(): return ('ramp',1)
tone=lambda a,d: ('tone',a)
def _sweep(a): 
    n=int(SW*SR); x=np.arange(n)/SR; k=math.log(1000); y=np.sin(2*np.pi*20*SW/k*(np.exp(x*k/SW)-1)); f=int(.01*SR); w=np.ones(n); w[:f]=np.linspace(0,1,f); w[-f//4:]=np.linspace(1,0,f//4); return a*y*w
def _ramp():
    n=int(4*SR); x=np.arange(n)/SR; return np.sin(2*np.pi*1000*x)*10**((-50+50*x/4)/20)
_tone=lambda a,d: a*np.sin(2*np.pi*1000*np.arange(int(d*SR))/SR)*np.minimum(1,np.minimum(np.arange(int(d*SR)),np.arange(int(d*SR))[::-1])/(.01*SR))
H=[(0,60,100,4.5)]
seg('Pegelton',X,8,[(0,60,100,8)],tone(10**(-6/20),7.5),kind='level')
seg('Bypass leise',X,4.8,[(0,60,100,4.6)],sweep(.1),kind='ref')
seg('Bypass laut',X,4.8,[(0,60,100,4.6)],sweep(.8),kind='ref')
N4=[(k*.9,n,100,.7) for k,n in enumerate((36,60,84,96))]
for w,nm,shs in((1,'TriSaw',(-100,-50,0,50,100)),(2,'Puls',(-100,-50,0,50,100)),(0,'Sinus',(-100,0,50,100))):
    for s in shs: seg(f'{nm} {s}',dict(B,wave1=w,shape1=s),3.7,N4,kind='osc')
seg('Saw Oktaven',dict(B),6,[(k*.7,n,100,.6) for k,n in enumerate((24,48,72,90,100,108,115,120))],kind='osc')
for ty in(0,1):
    for a in((50,100,250,500,1000) if ty==0 else (100,500)): seg(f'FM {"exp" if ty else "lin"} {a//10}',dict(B,wave1=0,shape1=0,wave2=0,shape2=0,fm_type=ty,fm_amt=a),2.7,[(0,48,100,1.2),(1.4,72,100,1.2)],kind='fm')
for h in(1,0):
    for s in(5,7): seg(f'Sync {"hard" if h else "soft"} {s}',dict(B,lev1=0,lev2=100,sync_off=0,sync_hard=h,semi2=s,fine2=200),2.5,[(0,48,100,2.3)],kind='sync')
seg('Ringmod',dict(B,lev1=0,levr=100,wave1=0,shape1=0,wave2=0,shape2=0,semi2=5),2,[(0,60,100,1.8)],kind='ring')
for z in(0,1): seg(f'Noise {z}',dict(B,lev1=0,levn=100,noise=z),4,[(0,60,100,3.8)],kind='noise')
FT=['','mg4lp','ob2lp','ob2bp','ob2hp','rp4lp','tb3lp','jp4lp','8pole','op4hp','8vedual','6polebp','warp','comb1','comb2','comb3','comb4','form1','form2','form3','bandlim']
for f in range(1,21):
    for r in(0,50,90): seg(f'{FT[f]} r{r}',dict(X,type1=f,freq1=579,res1=r),4.8,[(0,60,100,4.6)],sweep(.1),kind='filter',f=f,res=r)
for f in(1,2,5,6,7,8,9,16): seg(f'{FT[f]} laut',dict(X,type1=f,freq1=579,res1=50),4.8,[(0,60,100,4.6)],sweep(.8),kind='filterloud',f=f)
for c in(100,250,400,579,700,850,1000): seg(f'Eigen mg {c}',dict(X,levx=0,levn=1,type1=1,freq1=c,res1=100),1.6,[(0,60,100,1.5)],kind='selfosc',cut=c)
for f in(2,5,6,7,9): seg(f'Eigen {FT[f]}',dict(X,levx=0,levn=1,type1=f,freq1=579,res1=100),1.6,[(0,60,100,1.5)],kind='selfosc',cut=579,f=f)
O=dict(X,levx=0,levn=1,type1=1,freq1=400,res1=100)
seg('EnvAmt 50',dict(O,enva1=50,flt_sus=100,flt_dec=0),1.6,[(0,60,100,1.5)],kind='depth')
seg('EnvAmt 100',dict(O,enva1=100,freq1=200,flt_sus=50,flt_dec=0),1.6,[(0,60,100,1.5)],kind='depth')
seg('ModFrq 20',dict(O,m1_src=0,m1_dst=27,m1_ofs=200),1.6,[(0,60,100,1.5)],kind='depth')
seg('ModFrq 40',dict(O,m1_src=0,m1_dst=27,m1_ofs=400),1.6,[(0,60,100,1.5)],kind='depth')
seg('ModFrq Env 40',dict(O,m1_src=10,m1_dst=27,m1_lev=400,flt_sus=100,flt_dec=0),1.6,[(0,60,100,1.5)],kind='depth')
seg('Keytrack',dict(O,key1=100),3.6,[(0,36,100,1.0),(1.2,60,100,1.0),(2.4,84,100,1.0)],kind='depth')
for s in(0,1,2): seg(f'Huelle {s}',dict(B,wave1=2,shape1=0,amp_atk=150,amp_dec=150,amp_sus=40,amp_rel=130,amp_asl=s,amp_dsl=s,amp_rsl=s),2.6,[(0,84,100,1.5)],kind='env')
seg('Velocity',dict(B,amp_vel=100),4.2,[(k*.6,60,v,.5) for k,v in enumerate((8,24,48,72,96,112,127))],kind='vel')
for l in(25,50,75): seg(f'Osc Level {l}',dict(B,lev1=l),1.4,[(0,60,100,1.2)],kind='lev')
for l in(25,50,75): seg(f'Post Level {l}',dict(B,post1=l),1.4,[(0,60,100,1.2)],kind='lev')
for l in(20,40,60,100): seg(f'Prog Level {l}',dict(B,prog_lev=l),1.4,[(0,60,100,1.2)],kind='lev')
for q in(-100,-50,50,100): seg(f'Pan {q}',dict(B,pan1=q),1.4,[(0,60,100,1.2)],kind='pan')
seg('LFO Pitch',dict(B,wave1=0,shape1=0,lfo1_rate=600,m1_src=12,m1_dst=1,m1_lev=100),3,[(0,72,100,2.8)],kind='lfo')
seg('LFO schnell',dict(B,wave1=0,shape1=0,lfo1_rate=1000,m1_src=12,m1_dst=8,m1_lev=1000),2,[(0,72,100,1.8)],kind='lfo')
seg('Unison 100',dict(B,uni_off=0,uni_v=2,uni_det=100,wave1=0,shape1=0),4,[(0,72,100,3.8)],kind='uni')
seg('Zwei Stimmen',dict(B,wave1=0,shape1=0),2,[(0,60,100,1.8),(0,79,100,1.8)],kind='poly')
seg('Akkord 8',dict(B),2,[(0,n,100,1.8) for n in(48,52,55,59,62,65,69,72)],kind='poly')
DN=['','Compressor','Limiter','TubeOD','Distortion','TubeAmp','Fuzz']
for k in range(1,7): seg(DN[k],dict(X,drive_type=k,drive=50),4.8,[(0,60,100,4.6)],ramp(),kind='drive',f=k)
FX=['','SuperPhas','StringPhas','ThetaFl','ThruZero','Chorus']
for k in range(1,6): seg(FX[k],dict(X,fx_type=k,fx_mix=0,fx_a=50,fx_b=50,fx_c=70,fx_d=50,fx_e=1,fx_f=2 if k==1 else 1,fx_g=1),4.8,[(0,60,100,4.6)],sweep(.1),kind='fx',f=k)
T=t+1
gen=dict(sweep=_sweep,ramp=lambda a:_ramp(),tone=lambda a:_tone(a,7.5))
y=np.zeros(int(T*SR))
for a,(k,p) in ext: i=int(round(a*SR)); x=gen[k](p); y[i:i+len(x)]+=x
q=np.round(np.clip(y,-1,1)*8388607).astype('<i4').view('u1').reshape(-1,4)[:,:3]
w=wave.open(f'{out}/pruef_{PART}.wav','wb'); w.setnchannels(1); w.setsampwidth(3); w.setframerate(SR); w.writeframes(q.tobytes()); w.close()
# SMF Typ 0, 120 BPM, 480 PPQ -> 960 Ticks/s
def vl(n):
    o=[n&127]; n>>=7
    while n: o.append(n&127|128); n>>=7
    return bytes(o[::-1])
trk=b'\0\xff\x51\x03'+(500000).to_bytes(3,'big')+b'\0\xff\x58\x04\x04\x02\x18\x08'; last=0
for tm,m in sorted(ev,key=lambda e:e[0]):
    k=round(tm*960); trk+=vl(k-last); last=k; trk+= (b'\xf0'+vl(len(m)-1)+m[1:]) if m[0]==0xf0 else m
trk+=vl(960)+b'\xff\x2f\0'
open(f'{out}/Teil_{PART}_{NAME}.mid','wb').write(b'MThd'+struct.pack('>IHHH',6,0,1,480)+b'MTrk'+struct.pack('>I',len(trk))+trk)
json.dump(dict(part=PART,sr=SR,length=T,ext=[(round(a,6),k,p) for a,(k,p) in ext],segments=segs),open(f'{out}/segmente_{PART}.json','w'))
print(len(segs),'Segmente',round(T/60,2),'min')
