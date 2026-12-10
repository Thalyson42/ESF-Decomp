#!/usr/bin/env python3
"""Compara ItemInfo (GetItemInfo) do fonte com os imediatos do asm, por classe."""
import re,glob
F={0:'iSlot',4:'iPosition',0xc:'iMaxAmmo1',0x14:'iMaxAmmo2',0x1c:'iMaxClip',0x20:'iId',0x24:'iFlags',0x28:'iWeight'}
asm=open('/tmp/all.asm').read().split('\n')
cur=None;A={}
for l in asm:
    m=re.match(r'^[0-9a-f]+ <GetItemInfo__\d+(C\w+)P8ItemInfo>:$',l)
    if m: cur=m.group(1);A[cur]={};continue
    if re.match(r'^[0-9a-f]+ <',l): cur=None
    if cur:
        m=re.search(r'DWORD PTR \[e[a-z]+(?:\+0x([0-9a-f]+))?\],(0x[0-9a-f]+)',l)
        if m:
            o=int(m.group(1) or '0',16);v=int(m.group(2),16)
            if v>=0x80000000: v-=1<<32
            if o in F: A[cur][F[o]]=v
for f in sorted(glob.glob('src/server/*.cpp')):
    t=open(f).read()
    for m in re.finditer(r'(C\w+)::GetItemInfo\(ItemInfo \*\w+\)\s*\{(.*?)\n\}',t,re.S):
        c,b=m.groups()
        if c not in A: continue
        S={}
        for k,v in re.findall(r'(i\w+)\s*=\s*(-?\w+)\s*;',b):
            if k in F.values():
                try: S[k]=int(v,0)
                except: pass
        for k in set(S)|set(A[c]):
            if S.get(k)!=A[c].get(k): print(f"{f}: {c} {k} fonte={S.get(k)} asm={A[c].get(k)}")
