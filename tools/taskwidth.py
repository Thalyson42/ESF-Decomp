#!/usr/bin/env python3
"""Compara larguras de TASKF(tipo, off) no fonte com os acessos [reg+off] no asm da mesma funcao."""
import re,sys,glob,collections
asm=open('/tmp/all.asm').read().split('\n')
syms={}
cur=None
for l in asm:
    m=re.match(r'^[0-9a-f]+ <(.+)>:$',l)
    if m: cur=m.group(1); syms[cur]=[]; continue
    if cur: syms[cur].append(l)
def mangle_find(cls,meth):
    pre=meth+'__'+str(len(cls))+cls
    for s in syms:
        if s.startswith(pre) and not s.endswith('@plt'): return s
W={'unsigned short':2,'unsigned char':1,'char':1,'short':2,'int':4,'float':4,'BOOL':4}
for f in sorted(glob.glob('src/bot/*.cpp')+glob.glob('src/server/*.cpp')):
    txt=open(f).read()
    for m in re.finditer(r'^[A-Za-z_][\w \*]*?\s+(C\w+)::(\w+)\([^;{]*\)\s*\n?\{',txt,re.M):
        cls,meth=m.group(1),m.group(2)
        # corpo ate proxima funcao
        end=txt.find('\n}\n',m.end()); body=txt[m.end():end]
        eol=txt.find('\n',m.start()); hdr=txt[m.start():eol]
        if hdr.rstrip().endswith('}') or '}' in hdr[hdr.find('{'):]: body=hdr[hdr.find('{'):]   # funcao de uma linha
        use=collections.defaultdict(set)
        for t,o in re.findall(r'TASKF\((\w+),\s*(0x[0-9a-f]+)\)',body): use[int(o,16)].add(W.get(t,4))
        for t,o in re.findall(r'\*\(((?:unsigned )?\w+) \*\)\(\(char \*\)[^+()]+\s*\+\s*(0x[0-9a-f]+)\)',body): use[int(o,16)].add(W.get(t.strip(),4))
        for t,o in re.findall(r'BOTF\([^,]+,\s*([\w \*]+?),\s*(0x[0-9a-f]+)\)',body): use[int(o,16)].add(W.get(t.strip(),4))
        if not use: continue
        s=mangle_find(cls,meth)
        if not s: continue
        acc=collections.defaultdict(set)
        for l in syms[s]:
            for sz,reg,off in re.findall(r'(BYTE|WORD|DWORD) PTR \[(e[a-z]+)\+0x([0-9a-f]+)\]',l):
                acc[int(off,16)].add({'BYTE':1,'WORD':2,'DWORD':4}[sz])
        for o,ws in use.items():
            if o not in acc and o+0x80 in acc: o2=o+0x80   # acesso via edict (pev = edict+0x80)
            else: o2=o
            if o2!=o and (ws & acc[o2]): continue
            if o2!=o: o=o2
            if o in acc and not (ws & acc[o]) :
                print(f"{f}: {cls}::{meth} +{o:#x} fonte={sorted(ws)} asm={sorted(acc[o])}")
            elif o not in acc and len(syms[s])<3000:
                print(f"{f}: {cls}::{meth} +{o:#x} ausente no asm (fonte={sorted(ws)})")
