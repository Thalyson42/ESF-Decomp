#!/usr/bin/env python3
"""Compara pares literais de RANDOM_FLOAT(a,b) do fonte com a ordem dos pushes no asm (1o push = arg2)."""
import re,glob,struct,sys,collections
d=open('original/linuxdlls/hl_i386.so','rb').read()
def cf(x):
    o=0x213adc-x; return round(struct.unpack('<f',d[o:o+4])[0],4)
funcs={}; cur=None
for l in open('/tmp/all.asm'):
    m=re.match(r'^[0-9a-f]+ <(.*)>:$',l)
    if m: cur=m.group(1); funcs[cur]=[]; continue
    if cur: funcs[cur].append(l.rstrip('\n'))
asmpairs={}
for fn,lines in funcs.items():
    res=[]; loads=[]
    for l in lines:
        m=re.search(r'fld +DWORD PTR \[ebx-0x([0-9a-f]+)\]',l)
        if m: loads.append(('c',cf(int(m.group(1),16))))
        elif re.search(r'fld |fadd|fmul|fsub',l) and 'ebx-0x' not in l: loads.append(('v',None))
        if 'eax+0x16c]' in l and 'mov' in l:
            consts=[x for x in loads[-4:]]
            pass
        if re.search(r'call +eax',l):
            pend=[x for x in loads[-2:]]
            if len(pend)==2 and pend[0][0]=='c' and pend[1][0]=='c':
                # carregou 1o arg2 depois arg1
                res.append((pend[1][1],pend[0][1]))
            loads=[]
    asmpairs[fn]=res
bad=0
for f in sorted(glob.glob('src/*/*.cpp')):
    cls=meth=None
    for ln,l in enumerate(open(f),1):
        m=re.match(r'^[A-Za-z].*?\b([A-Za-z0-9_]+)::([A-Za-z0-9_~]+)\(',l)
        if m: cls,meth=m.group(1),m.group(2)
        for a,b in re.findall(r'RANDOM_FLOAT\(\s*(-?[0-9.]+)f?\s*,\s*(-?[0-9.]+)f?\s*\)',l):
            if not cls: continue
            a=round(float(a),4); b=round(float(b),4)
            cands=[k for k in asmpairs if re.match(r'^%s__\d*%s'%(re.escape(meth),re.escape(cls)),k)]
            allp=[p for k in cands for p in asmpairs[k]]
            if cands and (a,b) not in allp and (b,a) in allp:
                print(f"{f}:{ln} {cls}::{meth} RANDOM_FLOAT({a},{b}) -> asm tem ({b},{a})"); bad+=1
print("divergencias:",bad)
