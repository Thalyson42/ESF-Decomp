#!/usr/bin/env python3
"""Para cada Classe::Metodo no fonte, lista campos f_XXX (offset hex) usados no fonte mas nunca acessados no asm da funcao."""
import re,sys,glob,collections
asm=open('/tmp/all.asm').read().split('\n')
syms={};cur=None
for l in asm:
    m=re.match(r'^[0-9a-f]+ <(.+)>:$',l)
    if m: cur=m.group(1); syms[cur]=[]; continue
    if cur: syms[cur].append(l)
def find(cls,meth):
    pre=meth+'__'+str(len(cls))+cls
    c=[s for s in syms if s.startswith(pre) and not s.endswith('@plt')]
    if c: return max(c,key=lambda s:len(syms[s]))   # overloads: usa o de corpo maior (ex.: StopMelee() delega a StopMelee(int))
files=sys.argv[1:] or sorted(glob.glob('src/server/*.cpp'))
for f in files:
    txt=open(f).read()
    for m in re.finditer(r'^[A-Za-z_][\w \*]*?\s+(C\w+)::(\w+)\([^;{]*\)\s*\n?\{',txt,re.M):
        cls,meth=m.group(1),m.group(2)
        end=txt.find('\n}\n',m.end()); body=txt[m.end():end]
        eol=txt.find('\n',m.start()); hdr=txt[m.start():eol]
        if '{' in hdr and '}' in hdr[hdr.find('{'):]: body=hdr[hdr.find('{'):]   # funcao de uma linha
        # remove comentarios
        body=re.sub(r'//.*','',body)
        use=set(int(x,16) for x in re.findall(r'\bf_([0-9a-f]{2,3})\b',body))
        if not use: continue
        s=find(cls,meth)
        if not s: continue
        acc=set()
        for l in syms[s]:
            for off in re.findall(r'\+0x([0-9a-f]+)\]',l): acc.add(int(off,16))
            for off in re.findall(r'add +e[a-z]+,0x([0-9a-f]+)$',l.split('\t')[-1]): acc.add(int(off,16))
        miss=sorted(use-acc)
        if miss: print(f"{f}: {cls}::{meth} fonte usa {[hex(x) for x in miss]} que o asm nao acessa")
