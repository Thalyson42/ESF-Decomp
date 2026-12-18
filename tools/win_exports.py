#!/usr/bin/env python3
"""win_exports.py : lista (endereco VA, nome MSVC, Classe::metodo) das exports de original/dlls/hl.dll.
Uso: python3 tools/win_exports.py > /tmp/win_exports.txt ; python3 tools/win_exports.py <substr> filtra."""
import struct,sys,re
d=open('original/dlls/hl.dll','rb').read()
pe=struct.unpack_from('<I',d,0x3c)[0]
nsec=struct.unpack_from('<H',d,pe+6)[0]; osz=struct.unpack_from('<H',d,pe+20)[0]
base=struct.unpack_from('<I',d,pe+24+28)[0]
expRVA=struct.unpack_from('<I',d,pe+24+96)[0]
secs=[]
for i in range(nsec):
    o=pe+24+osz+i*40
    vs,va,rs,ro=struct.unpack_from('<IIII',d,o+8); secs.append((va,vs,ro,rs))
def off(rva):
    for va,vs,ro,rs in secs:
        if va<=rva<va+max(vs,rs): return rva-va+ro
e=off(expRVA)
nfun,nnam,aFun,aNam,aOrd=struct.unpack_from('<IIIII',d,e+20)
ordbase=struct.unpack_from('<I',d,e+16)[0]
def cstr(o):
    return d[o:d.index(b'\0',o)].decode()
def pretty(n):
    m=re.match(r'^\?(\w+)@(\w+)@@',n)
    if m: return f'{m.group(2)}::{m.group(1)}'
    m=re.match(r'^\?(\w+)@@',n)
    return m.group(1) if m else n
flt=sys.argv[1] if len(sys.argv)>1 else ''
for i in range(nnam):
    nm=cstr(off(struct.unpack_from('<I',d,off(aNam)+4*i)[0]))
    ordn=struct.unpack_from('<H',d,off(aOrd)+2*i)[0]
    rva=struct.unpack_from('<I',d,off(aFun)+4*ordn)[0]
    if flt in nm: print(f'{base+rva:08x} {nm} {pretty(nm)}')
