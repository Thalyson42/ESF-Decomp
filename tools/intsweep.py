#!/usr/bin/env python3
"""intsweep.py [filtro] : para cada funcao do fonte (Classe::Metodo) acha o simbolo no asm e lista
imediatos inteiros do asm (push/cmp/mov/imul/and/or/test/sub/add ..., fora de esp/ebp e de offsets entre [])
que NAO aparecem como literal no corpo da funcao do fonte. Ruido esperado; serve de triagem."""
import re,sys,glob,collections
flt=sys.argv[1] if len(sys.argv)>1 else ''
L=open('/tmp/all.asm').read().split('\n')
asm=collections.defaultdict(set); cur=None
def key(sym):
    m=re.match(r'([A-Za-z0-9_]+?)__(\d+)([A-Za-z0-9_]+)',sym)
    return (m.group(3)[:int(m.group(2))],m.group(1)) if m else None
for l in L:
    m=re.match(r'[0-9a-f]+ <([^@>]*)>:',l)
    if m: cur=key(m.group(1)); continue
    if not cur or '\t' not in l: continue
    t=l.split('\t')[-1].strip()
    mm=re.match(r'(push|cmp|mov|imul|and|or|test|sub|add|xor|shl|sar|shr)\s+(.*)',t)
    if not mm: continue
    ops=mm.group(2)
    if re.search(r'\b(ah|al|ax|dx|cx)\b',ops.split(',')[0]) and mm.group(1) in ('and','cmp','test','or','xor'): continue
    if ops.startswith(('esp','ebx')) : continue
    if 'esp' in ops.split(',')[0] or ops.startswith('ebp'): 
        if mm.group(1) in('add','sub'): continue
    last=ops.split(',')[-1].strip()
    if re.fullmatch(r'0x[0-9a-f]+',last):
        v=int(last,16)
        if v>=0x80000000: v-=1<<32
        if mm.group(1) in('add','sub') and ('esp' in ops or 'ebx' in ops): continue
        if mm.group(1) in ('shl','sar','shr'): continue
        asm[cur].add(v)
src={}; k=None
for f in glob.glob('src/**/*.cpp',recursive=True):
    if '/sdk/' in f: continue
    k=None
    for l in open(f,errors='ignore'):
        mm=re.match(r'^[A-Za-z].*?([A-Za-z0-9_]+)::([A-Za-z0-9_]+)\(',l)
        if mm: k=(mm.group(1),mm.group(2)); src.setdefault(k,set())
        if k:
            for n in re.findall(r'(?<![A-Za-z_0-9.])(0x[0-9a-fA-F]+|\d+)(?![A-Za-z_0-9.])',l.split('//')[0]):
                v=int(n,16) if n.lower().startswith('0x') else int(n)
                src[k].add(v); src[k].add(-v)
for k,v in sorted(asm.items()):
    if flt and flt not in k[0]+k[1]: continue
    if k not in src: continue
    miss=sorted(x for x in v if x not in src[k] and abs(x)>1 and abs(x)<0x10000000)
    if miss: print('%s::%s'%k, miss[:12])
