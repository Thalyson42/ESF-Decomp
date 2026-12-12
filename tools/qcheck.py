#!/usr/bin/env python3
"""Para cada linha com [?] e um offset +0xNNN / f_NNN / 0xNNN, confere se o offset aparece no asm da funcao.
uso: tools/qcheck.py arquivo.cpp   (usa /tmp/all.asm)"""
import re,sys,collections
asm=open('/tmp/all.asm').read().split('\n')
funcs={};cur=None
for l in asm:
    m=re.match(r'^[0-9a-f]+ <(.+)>:$',l)
    if m: cur=m.group(1); funcs[cur]=[]
    elif cur: funcs[cur].append(l)
byname=collections.defaultdict(list)
for k in funcs:
    byname[k.split('__')[0]].append(k)
def asm_for(cls,fn):
    out=[]
    for k in byname.get(fn,[]):
        if re.search(r'__%d%s'%(len(cls),re.escape(cls)),k): out+=funcs[k]
    return '\n'.join(out)
src=open(sys.argv[1]).read().split('\n')
cur=None
for i,l in enumerate(src,1):
    m=re.match(r'^[A-Za-z_][\w \*&:<>,]*?\b(\w+)::(~?\w+)\(',l)
    if m: cur=(m.group(1),m.group(2))
    if '[?]' not in l or not cur: continue
    offs=set(int(x,16) for x in re.findall(r'\+0x([0-9a-f]{2,4})\b',l))|set(int(x,16) for x in re.findall(r'\bf_([0-9a-f]{2,4})\b',l))|set(int(x,16) for x in re.findall(r'(?:PEV_RAW_INT\(pev, |PL_I\()0x([0-9a-f]+)',l))
    if not offs: continue
    a=asm_for(*cur)
    if not a: print(f"{i}: ?? sem asm para {cur}"); continue
    miss=[hex(o) for o in offs if not re.search(r'\+0x%x\]'%o,a)]
    print(f"{i}: {cur[1]} {'FALTA '+','.join(miss) if miss else 'ok'}")
