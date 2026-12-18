#!/usr/bin/env python3
"""win_savetables.py : extrai do hl.dll as tabelas TYPEDESCRIPTION (DEFINE_FIELD: tipo, nome*, offset, tamanho, flags; 20 bytes)
e imprime 'offset nome tipo tam' agrupadas por tabela contigua. Da offsets/nomes de campos NO LAYOUT DO WINDOWS.
Uso: python3 tools/win_savetables.py > docs/win_savefields.txt"""
import struct,re
d=open('original/dlls/hl.dll','rb').read()
B=0x10000000
def cstr_at_va(va):
    o=va-B
    if not (0<o<len(d)): return None
    e=d.find(b'\0',o)
    s=d[o:e]
    return s.decode() if 1<=len(s)<=48 and re.fullmatch(rb'[A-Za-z_][\w\[\]]*',s) else None
def ok(o):
    if o+16>len(d): return False
    ft,np,off,sz,fl=struct.unpack_from('<IIIHH',d,o)
    n=cstr_at_va(np)
    return n is not None and 0<=ft<=20 and off<0x4000 and 0<sz<2000 and fl<0x2000
o=0xb9000; end=0xea000; tabs=[]; cur=[]
while o<min(end,len(d)-16):
    if ok(o):
        ft,np,off,sz,fl=struct.unpack_from('<IIIHH',d,o)
        cur.append((o,cstr_at_va(np),ft,off,sz)); o+=16
    else:
        if len(cur)>=1: tabs.append(cur)
        cur=[]; o+=4
if cur: tabs.append(cur)
n=0
for t in tabs:
    if len(t)<2: continue
    n+=1
    print(f'# tabela @{B+t[0][0]:#x} ({len(t)} campos)')
    prev=-1
    for o,nm,ft,off,sz in t:
        if off<prev: print('  --- (offset recomeca: provavel outra classe)')
        prev=off; print(f'  {off:#06x} {nm} tipo={ft} n={sz}')
