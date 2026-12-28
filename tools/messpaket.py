#!/usr/bin/env python3
"""Erzeugt Messsequenzen (MIDI mit SysEx), Einzelpatches und Segmentlisten: messpaket.py ORDNER
Es wird kein Audioeingang gebraucht: Rauschen und Oszillatoren des Geraets sind das Testsignal."""
import json, subprocess, sys, os, struct
here = os.path.dirname(os.path.abspath(__file__)); out = sys.argv[1]
R = here + '/../render'; TB = {p['id']: p for p in json.loads(subprocess.check_output([R, '--table']))}
INIT = subprocess.check_output([R, '--init'])

def dec(b):
    o = bytearray()
    for k in range(0, len(b), 8):
        g = b[k:k+8]; o += bytes(x | (((g[0] >> (6-n)) & 1) << 7) for n, x in enumerate(g[1:]))
    return o
def enc(d):
    o = bytearray()
    for k in range(0, len(d), 7):
        g = d[k:k+7]; o.append(sum(((x >> 7) & 1) << (6-n) for n, x in enumerate(g))); o += bytes(x & 127 for x in g)
    return bytes(o)
def patch(name, **kw):
    d = dec(INIT[1:-1]); d[63:78] = name.encode()[:14].ljust(15, b'\0')
    for k, v in kw.items():
        p = TB[k]; assert p['min'] <= v <= p['max'], (k, v); r = v - p['add']; o = p['off']
        if p['enc'] == 0: d[o] = (d[o] & ~p['mask']) | ((r << p['shift']) & p['mask'])
        elif p['enc'] in (1, 2): d[o] = r & 255
        else: d[o:o+2] = struct.pack('>h', r)
    c = (-sum(struct.unpack_from('>78I', d, 63))) & 0xffffffff; struct.pack_into('>I', d, 15, c)
    return b'\xf0' + enc(d) + b'\xf7'

# Grundpatch: leise (Program Level 20), damit resonante Filter die Aufnahme nicht uebersteuern
B = dict(type1=0, amp_vel=0, amp_dec=0, amp_rel=20, uni_off=1, porta_off=1, drift=0, drive_type=0, fx_type=0, prog_lev=20, key1=0, key2=0)
N = dict(B, lev1=0, levn=100, noise=1)                                                     # weisses Rauschen
V = dict(B, wave1=0, shape1=0, lev1=0, m1_src=1, m1_dst=12, m1_lev=1000)                   # Sinus, Pegel ueber Velocity
LAD = [(k*.45, 48, v, .4) for k, v in enumerate((16, 40, 64, 90, 110, 127))]
FT = ['Bypass', 'mg4lp', 'ob2lp', 'ob2bp', 'ob2hp', 'rp4lp', 'tb3lp', 'jp4lp', '8pole', '8vedual', '6polebp', 'warp', 'comb1', 'comb2', 'form1', 'form2', 'form3', 'bandlim', 'op4hp', 'comb3', 'comb4']

def build(tag, title, S, gap=.8, start=2.0):
    ev, segs, t = [], [], .1
    S = [('Startton', dict(B, wave1=0, shape1=0), [(0, 69, 100, start)], dict(kind='start'))] + S
    for i, (name, p, notes, info) in enumerate(S):
        s = patch(name, **p); ev.append((t, s)); open(f'{out}/Einzelpatches/{tag}{i:03d}_{name}.syx', 'wb').write(s)
        if i == 0:  # am Anfang mehrfach senden: manche DAW verschluckt das erste SysEx oder startet erst bei Takt 2
            ev += [(2.5, s), (4.5, s)]; t = 5.2
        t0 = t + gap; end = max(a + l for a, _, _, l in notes)
        for a, n, v, l in notes: ev += [(t0+a, bytes([0x90, n, v])), (t0+a+l, bytes([0x80, n, 64]))]
        segs.append(dict(i=i, name=name, patch=p, start=round(t0, 4), notes=notes, **info)); t = t0 + end + .2
    def vl(n):
        o = [n & 127]; n >>= 7
        while n: o.append(n & 127 | 128); n >>= 7
        return bytes(o[::-1])
    trk = b'\0\xff\x51\x03' + (500000).to_bytes(3, 'big') + b'\0\xff\x58\x04\x04\x02\x18\x08'; last = 0  # 120 BPM, 960 Ticks/s
    for tm, m in sorted(ev, key=lambda e: e[0]):
        k = round(tm*960); trk += vl(k-last); last = k; trk += (b'\xf0' + vl(len(m)-1) + m[1:]) if m[0] == 0xf0 else m
    trk += vl(960) + b'\xff\x2f\0'
    open(f'{out}/Teil_{tag}_{title}.mid', 'wb').write(b'MThd' + struct.pack('>IHHH', 6, 0, 1, 480) + b'MTrk' + struct.pack('>I', len(trk)) + trk)
    json.dump(dict(part=tag, length=round(t+1, 2), segments=segs), open(f'{out}/segmente_{tag}.json', 'w'))
    print(f'Teil {tag} {title}: {len(segs)} Segmente, {int(t+1)//60}:{int(t+1)%60:02d} min')

os.makedirs(out + '/Einzelpatches', exist_ok=True)
T = lambda l: [(0, 60, 100, l)]
F = [('Bypass', N, T(3.5), dict(kind='noise', f=0, res=0, cut=0))]
for f in range(1, 21):
    for r in (0, 50, 90): F.append((f'{FT[f]} r{r}', dict(N, type1=f, freq1=579, res1=r), T(2.4), dict(kind='noise', f=f, res=r, cut=579)))
for f in range(12, 21):
    for c in (350, 800): F.append((f'{FT[f]} f{c}', dict(N, type1=f, freq1=c, res1=60), T(2.0), dict(kind='noise', f=f, res=60, cut=c)))
E = dict(B, lev1=0, levn=1)
for f in (1, 5, 6, 7, 9):
    for r in (85, 92, 96, 100): F.append((f'{FT[f]} e{r}', dict(E, type1=f, freq1=579, res1=r), T(1.3), dict(kind='self', f=f, res=r, cut=579)))
for c in (850, 900, 950, 1000): F.append((f'mg e100 {c}', dict(E, type1=1, freq1=c, res1=100), T(1.3), dict(kind='self', f=1, res=100, cut=c)))
for f in (2, 3, 4, 8, 16): F.append((f'{FT[f]} e100', dict(E, type1=f, freq1=579, res1=100), T(1.3), dict(kind='self', f=f, res=100, cut=579)))
build('B', 'Filter', F)

D = [('Leiter Bypass', V, LAD, dict(kind='ladder', f=0))]
for f in (1, 2, 5, 6, 7, 8, 9, 15, 16): D.append((f'{FT[f]} Leiter', dict(V, type1=f, freq1=400, res1=60), LAD, dict(kind='ladder', f=f)))
DN = ['', 'Compressor', 'Limiter', 'TubeOD', 'Distortion', 'TubeAmp', 'Fuzz']
for k in range(1, 7):
    for a in (0, 50, 100): D.append((f'{DN[k]} {a}', dict(V, drive_type=k, drive=a), LAD, dict(kind='drive', f=k, amt=a)))
FX = ['', 'SuperPhas', 'StringPhas', 'ThetaFl', 'ThruZero', 'Chorus', '', 'SlapBack']
G = dict(N, prog_lev=40, fx_a=50, fx_b=50, fx_c=60, fx_d=50, fx_e=1, fx_f=1, fx_g=1)
for k in (1, 2, 3, 4, 5, 7):
    for m in (0, 100): D.append((f'{FX[k]} m{m}', dict(G, fx_type=k, fx_mix=m, fx_f=2 if k == 1 else 1), T(4.0), dict(kind='fx', f=k, mix=m)))
D.append(('SlapBack Klick', dict(B, prog_lev=40, amp_sus=0, amp_dec=60, fx_type=7, fx_mix=0, fx_a=50, fx_b=50), T(2.0), dict(kind='fx', f=7, mix=-1)))
build('D', 'Drive_Effekte', D)

# Teil E: Nachmessung. Nach einem Patch spielt der Ion die erste Note rund 0,35 s zu spaet, daher laengere Pausen.
S = lambda l: [(0, 48, 100, l)]
X = []
for f in (1, 5, 7, 2):                                                                     # warum mg, rp, jp in Teil D leiser waren
    q = dict(type1=f, freq1=400, prog_lev=50); O = dict(B, wave1=0, shape1=0, lev1=100)
    for r in (0, 60): X.append((f'{FT[f]} fest r{r}', dict(O, **q, res1=r), S(1.2), dict(kind='tone', f=f, res=r, fix=1)))
    X.append((f'{FT[f]} velo r60', dict(V, **q, res1=60), [(0, 48, 127, .8), (1.0, 48, 64, .6), (1.8, 48, 127, .6)], dict(kind='tone', f=f, res=60, fix=0)))
    X.append((f'{FT[f]} noise r60', dict(N, **dict(q, prog_lev=100), res1=60), T(1.8), dict(kind='noise', f=f, res=60, cut=400)))
X.append(('Bypass fest', dict(B, wave1=0, shape1=0, lev1=100, prog_lev=50), S(1.2), dict(kind='tone', f=0, res=0, fix=1)))
X.append(('Bypass noise', dict(N, prog_lev=50), T(3.0), dict(kind='noise', f=0, res=0, cut=0)))
for c, r in ((579, 0), (579, 25), (579, 50), (579, 75), (579, 100), (100, 50), (350, 0), (350, 50), (350, 100), (800, 0), (800, 50), (800, 100), (950, 50)):
    X.append((f'warp f{c} r{r}', dict(N, type1=11, freq1=c, res1=r, prog_lev=40), T(2.0), dict(kind='noise', f=11, res=r, cut=c)))
# Pegelsprung um 20 dB durch LFO-Rechteck mit etwa 0,7 Hz: Attack und Release
P = dict(B, wave1=0, shape1=0, lev1=67, m1_src=18, m1_dst=12, m1_lev=330, lfo1_rate=377, lfo1_reset=1, prog_lev=30)
X.append(('Sprung Bypass', P, [(0, 72, 100, 3.2)], dict(kind='step', f=0, amt=0)))
for k in (1, 2):
    for a in (25, 50, 100): X.append((f'{DN[k]} Sprung{a}', dict(P, drive_type=k, drive=a), [(0, 72, 100, 3.2)], dict(kind='step', f=k, amt=a)))
FXN = dict(N, prog_lev=60, fx_mix=0, fx_a=0, fx_b=50, fx_c=60, fx_d=0, fx_e=1, fx_f=1, fx_g=1)
def fx(k, l=1.8, **kw):
    q = dict(FXN, fx_type=k); q.update(fx_f=2 if k == 1 else 1); q.update(kw)
    X.append((FX[k][:7] + ' ' + ''.join(f'{a[3]}{v}' for a, v in kw.items()), q, T(l), dict(kind='fx', f=k, set={a: q[a] for a in q if a[:3] == 'fx_'})))
for k in (1, 2, 3, 4, 5):
    for b in (0, 25, 50, 75, 100): fx(k, fx_b=b)                                           # Regler B, Modulation aus
    for a in (-90, 50, 90): fx(k, fx_a=a)                                                # Feedback
    fx(k, 3.6, fx_d=100, fx_c=90)                                                          # voller Hub
for v in (0, 1, 3, 4, 5): fx(1, fx_f=v)                                                    # Stufenzahl Super Phaser
for c in (40, 75, 110): fx(5, 4.0, fx_d=100, fx_c=c)                                       # LFO-Tempo
K = dict(B, prog_lev=60, lev1=100, amp_sus=0, amp_dec=60, fx_type=7, fx_mix=0, fx_f=1, fx_g=1)
for a, b in ((20, 0), (20, 50), (20, 100), (80, 50), (1, 50)):
    X.append((f'Slap a{a} b{b}', dict(K, fx_a=a, fx_b=b), T(1.6), dict(kind='slap', f=7, a=a, b=b)))
X.append(('Endton', dict(B, wave1=0, shape1=0), [(0, 69, 100, 2.0)], dict(kind='start')))
B0 = B; B = dict(B, prog_lev=50)                                                            # Start- und Pegelton lauter als in Teil B und D
X[-1] = ('Endton', dict(B, wave1=0, shape1=0), *X[-1][2:])
build('E', 'Nachmessung', X, gap=1.25)
build('P', 'Pegelton', [], start=12.0)
os.remove(f'{out}/segmente_P.json')
import base64
f = lambda n: base64.b64encode(open(f'{out}/{n}', 'rb').read()).decode()
h = open(here + '/sender.html', encoding='utf-8').read()
h = h.replace('__B__', f('Teil_B_Filter.mid')).replace('__D__', f('Teil_D_Drive_Effekte.mid')).replace('__E__', f('Teil_E_Nachmessung.mid')).replace('__P__', f('Teil_P_Pegelton.mid'))
open(out + '/Ion_Sender.html', 'w', encoding='utf-8').write(h)
