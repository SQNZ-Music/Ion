#!/usr/bin/env python3
"""Wertet eine Aufnahme aus: auswertung.py segmente_X.json aufnahme.wav ergebnis.json
Lage und Pegel werden am Startton (440 Hz, 2 s) erkannt. Aufnahme mit 48 kHz, WAV oder FLAC (braucht ffmpeg)."""
import sys, json, subprocess
import numpy as np
from scipy import signal
SR = 48000
S = json.load(open(sys.argv[1]))['segments']
x = np.frombuffer(subprocess.check_output(['ffmpeg', '-v', 'error', '-i', sys.argv[2], '-ar', str(SR), '-ac', '1', '-f', 'f32le', '-']), '<f4').astype(float)
w = SR//50
b = x[:len(x)//w*w].reshape(-1, w); t = np.arange(w)/SR; c = np.hanning(w)
g = 2*np.abs((b*c) @ np.exp(-2j*np.pi*440*t))/c.sum(); lv = np.sqrt((b**2).mean(1))
m = (g > 1e-3) & (g > 1.2*lv); run = 0; start = None        # fast reiner 440-Hz-Ton, mindestens 1,5 s
for k, v in enumerate(m):
    run = run+1 if v else 0
    if run == 75: start = k-74; break
if start is None: sys.exit('Startton nicht gefunden')
i0 = max(0, (start-2)*w); e = np.convolve(np.abs(x[i0:i0+4*w]), np.ones(96)/96, 'same'); on = (i0+int(np.argmax(e > .3*g[start+30])))/SR
off = on - S[0]['start']; print(f'Versatz {off:.3f} s')
db = lambda v: 20*np.log10(np.maximum(v, 1e-9)); F = np.geomspace(25, 21000, 118)
cut = lambda s, a, l: x[max(0, int((s['start']+off+a)*SR)):int((s['start']+off+a+l)*SR)]
def psd(y):
    f, p = signal.welch(y, SR, nperseg=8192); r = 2**(1/16)
    return np.array([np.sqrt(p[(f >= q/r-3) & (f <= q*r+3)].mean()) for q in F])
def peak(y):
    M = np.abs(np.fft.rfft(y*np.hanning(len(y)), 2**19)); k = int(np.argmax(M[200:]))+200; return k*SR/2**19
base = psd(cut(S[1], .2, 3.0)) if S[1]['kind'] == 'noise' else None
out = {}
for s in S[1:]:
    k = s['kind']; r = dict(kind=k)
    if k == 'noise': r['resp'] = db(psd(cut(s, .2, s['notes'][0][3]-.4))/base).round(2).tolist()
    elif k == 'self': y = cut(s, .7, .4); r.update(f=round(peak(y), 2), rms=round(float(db(y.std())), 2))
    elif k in ('ladder', 'drive'):
        r['stufen'] = []
        for a, n, v, l in s['notes']:
            y = cut(s, a+.18, .14); f0 = 440*2**((n-69)/12); W = np.hanning(len(y)); q = np.arange(len(y))/SR
            r['stufen'].append([round(float(db(2*abs(np.sum(y*W*np.exp(-2j*np.pi*f0*h*q)))/W.sum())), 1) for h in range(1, 11)])
    elif k == 'fx': y = cut(s, .1, s['notes'][0][3]-.3); f, _, Z = signal.stft(y, SR, nperseg=2048, noverlap=1024); r['rms'] = round(float(db(y.std())), 2); r['spek'] = [db(np.abs(Z[(f >= q/1.1) & (f <= q*1.1)]).mean(0)).round(1).tolist() for q in (125, 250, 500, 1000, 2000, 4000, 8000)]
    out[s['name']] = r
json.dump(dict(versatz=off, freqs=F.round(1).tolist(), startpegel=float(db(g[start+30])), seg=out), open(sys.argv[3], 'w')); print(len(out), 'Segmente')
