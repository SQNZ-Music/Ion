#!/usr/bin/env python3
"""Traegt die Pruefsignale aus segmente_*.json in die Anleitung ein: anleitung.py ORDNER"""
import json, re, sys
d = sys.argv[1]
seg = {}
for p in 'ABC':
    j = json.load(open(f'{d}/segmente_{p}.json'))
    seg[p] = dict(len=round(j['length'], 4), ext=j['ext'])
f = f'{d}/Anleitung.html'
s = open(f, encoding='utf-8').read()
s, n = re.subn(r'const S=\{.*?\},SR=48000;', lambda _: 'const S=' + json.dumps(seg) + ',SR=48000;', s, count=1, flags=re.S)
assert n == 1, 'Platzhalter nicht gefunden'
for p in 'ABC':
    t = seg[p]['len']
    s = re.sub(rf'(<td>{p}</td><td>[^<]*</td><td>)[^<]*', lambda m: m.group(1) + f'{int(t // 60)}:{int(t % 60):02d} min', s)
open(f, 'w', encoding='utf-8').write(s)
