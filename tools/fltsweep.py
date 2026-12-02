#!/usr/bin/env python3
"""Inverso do dblsweep: literal double no fonte (0.2) mas o asm so tem a constante DWORD (float) correspondente."""
import re,struct,sys,glob
sys.argv=[sys.argv[0]]
src=open('tools/dblsweep.py').read().split("files=sys.argv")[0]
exec(src)
for f in glob.glob('src/**/*.cpp',recursive=True):
    s=open(f,errors='replace').read()
    for m in re.finditer(r'^[A-Za-z_][^;{}\n]*?\b(\w+::~?\w+)\s*\([^;{]*\)\s*(?:const)?\s*\n?\{',s,re.M):
        name=m.group(1)
        i=m.end();depth=1
        while i<len(s) and depth: depth+=(s[i]==chr(123))-(s[i]==chr(125)); i+=1
        body=s[m.end():i]
        if name not in byname: continue
        lits=set(float(x) for x in re.findall(r'(?<![\w.])(\d+\.\d+)(?![\df\w])',body))
        lits={x for x in lits if struct.unpack('<f',struct.pack('<f',x))[0]!=x}
        if not lits: continue
        dc=set();fc=set()
        for a,e in byname[name]: dc|=dconsts(a,e); fc|=dconsts(a,e,'DWORD')
        hit=[x for x in lits if round(struct.unpack('<f',struct.pack('<f',x))[0],6) in fc and round(x,6) not in dc]
        if hit: print(f,name,sorted(hit))
