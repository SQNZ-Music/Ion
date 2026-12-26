#!/usr/bin/env python3
"""Wertet eine Messaufnahme aus: python3 auswertung.py segmente_X.json pruef_X.wav aufnahme.wav out.json"""
import sys,json,wave,struct,numpy as np
from scipy import signal
def rd(f):
    b=open(f,'rb').read(); p=12
    while True:
        l=struct.unpack('<I',b[p+4:p+8])[0]
        if b[p:p+4]==b'fmt ': fm,ch,sr,_,_,bi=struct.unpack('<HHIIHH',b[p+8:p+24])
        if b[p:p+4]==b'data': d=b[p+8:p+8+l]; break
        p+=8+l+(l&1)
    if fm==3: x=np.frombuffer(d,'<f4').astype(float)
    elif bi==24: q=np.frombuffer(d[:len(d)//3*3],'u1').reshape(-1,3).astype(np.int32); x=((q[:,0]<<8|q[:,1]<<16|q[:,2]<<24)>>8)/8388608.
    elif bi==16: x=np.frombuffer(d,'<i2')/32768.
    else: x=np.frombuffer(d,'<i4')/2147483648.
    return x.reshape(-1,ch),sr
S=json.load(open(sys.argv[1])); ref,_=rd(sys.argv[2]); ref=ref[:,0]; rec,sr=rd(sys.argv[3]); assert sr==S['sr'],'Aufnahme muss 48 kHz haben'
if rec.shape[1]==1: rec=np.repeat(rec,2,1)
F=np.geomspace(20,20000,121)
def h1(x,y):
    n=2**int(np.ceil(np.log2(len(x)+len(y)))); X=np.fft.rfft(x,n);Y=np.fft.rfft(y,n); P=np.abs(X)**2; H=Y*np.conj(X)/(P+P.max()*1e-7); f=np.fft.rfftfreq(n,1/sr); m=np.abs(H)
    return np.array([np.sqrt(np.mean(m[(f>=a*2**(-1/24))&(f<=a*2**(1/24))]**2)) if ((f>=a*2**(-1/24))&(f<=a*2**(1/24))).any() else 0 for a in F])
b=[s for s in S['segments'] if s['kind']=='ref'][0]; a=int((b['start'])*sr); n=int(4.6*sr); r=ref[a:a+n]; y=rec[a:a+n+sr//2].sum(1)
c=signal.fftconvolve(y,r[::-1]); L=int(np.argmax(np.abs(c)))-(len(r)-1); print('Latenz',L,'Samples')
def cut(s,t,d): i=int((s['start']+t)*sr)+L; return rec[max(i,0):max(i,0)+int(d*sr)]
def freq(x):
    x=x*np.hanning(len(x)); n=2**19; m=np.abs(np.fft.rfft(x,n)); k=int(np.argmax(m[170:]))+170; q=np.log(m[k-1:k+2]+1e-30); return (k+.5*(q[0]-q[2])/(q[0]-2*q[1]+q[2]))*sr/n
db=lambda v:20*np.log10(np.maximum(v,1e-9)); out={}
H0={}
for s in S['segments']:
    k=s['kind']; m={}
    if s['sig'] is not None and k in('ref','filter','filterloud','fx'):
        i=int((s['start']+.2)*sr); x=ref[i:i+int(4.3*sr)]; y=cut(s,.2,4.6).mean(1); h=h1(x,y); lvl=k=='filterloud' or 'laut' in s['name']
        if k=='ref': H0[lvl]=h; m['resp']=db(h).round(2).tolist()
        else: m['resp']=(db(h)-db(H0[lvl])).round(2).tolist()
    elif k in('osc','fm','sync','ring'):
        m['notes']=[]
        for(t,nn,v,l) in s['notes']:
            y=cut(s,t+.1*l,l*.8).mean(1); f0=440*2**((nn-69)/12); w=y*np.blackman(len(y)); M=2*np.abs(np.fft.rfft(w))/np.blackman(len(y)).sum(); f=np.fft.rfftfreq(len(y),1/sr)
            hs=[]; mask=np.ones(len(f),bool)
            for q in range(1,41):
                if q*f0>sr/2-50: break
                z=np.abs(f-q*f0)<4*sr/len(y); hs.append(float(db(M[z].max()).round(1))); mask&=~z
            m['notes'].append(dict(note=nn,f=round(freq(y),3),rms=float(db(np.sqrt(np.mean(y**2))).round(2)),harm=hs,rest=float(db(np.sqrt(np.sum(M[mask&(f>30)]**2))).round(1))))
    elif k in('selfosc','depth'): m['f']=[round(freq(cut(s,t+l*.5,l*.45).mean(1)),2) for(t,_,_,l) in s['notes']]; m['rms']=float(db(cut(s,.7,.6).std()).round(1))
    elif k in('env','drive','level'):
        y=cut(s,0,s['dur']-.05).mean(1); w=int(.01*sr); m['env']=db(np.sqrt(np.convolve(y**2,np.ones(w)/w,'same'))[::w]).round(1).tolist()
    elif k in('vel','lev','pan','uni','poly'): m['rms']=[db(np.sqrt(np.mean(cut(s,t+.1,l*.7)**2,0))).round(2).tolist() for(t,_,_,l) in s['notes']]
    elif k=='noise': y=cut(s,.3,3).mean(1); f,p=signal.welch(y,sr,nperseg=8192); m['psd']=(10*np.log10(np.interp(F,f,p)+1e-20)).round(1).tolist()
    elif k=='lfo': y=cut(s,.2,s['dur']-.5).mean(1); a=signal.hilbert(y); fi=np.diff(np.unwrap(np.angle(a)))*sr/2/np.pi; fi=signal.medfilt(fi,31)[500:-500]; m['fmin']=float(fi.min());m['fmax']=float(fi.max());m['rate']=freq(fi-fi.mean())
    out[s['name']]=dict(kind=k,**m)
json.dump(dict(freqs=F.round(1).tolist(),latency=L,seg=out),open(sys.argv[4],'w')); print(len(out),'Segmente ausgewertet')
