#!/usr/bin/env python3
"""Compara literais de string de cada funcao da fonte com as strings que o assembly referencia."""
import re, subprocess, glob, bisect, collections, sys
SO='original/linuxdlls/hl_i386.so'; GOT=0x213adc
data=open(SO,'rb').read()
syms=sorted((int(l.split()[0],16),l.split()[2]) for l in subprocess.check_output(['nm',SO]).decode().split('\n') if len(l.split())==3 and l.split()[1] in 'TtW')
addrs=[a for a,_ in syms]
orig=collections.defaultdict(set)
cur=None
for l in subprocess.check_output(['objdump','-d','-M','intel',SO]).decode().split('\n'):
    m=re.match(r'^\s*([0-9a-f]+):.*lea\s+\w+,\[ebx-0x([0-9a-f]+)\]',l)
    if not m: continue
    off=GOT-int(m.group(2),16)
    s=data[off:off+80].split(b'\0')[0]
    if len(s)<2 or not all(32<=c<127 for c in s): continue
    i=bisect.bisect_right(addrs,int(m.group(1),16))-1
    n=syms[i][1]; mm=re.match(r'^(\w+?)__(\d+)(\w+)',n)
    key=(mm.group(3)+'::'+mm.group(1)) if mm else n
    orig[key].add(s.decode())
for f in sorted(glob.glob('src/**/*.cpp',recursive=True)):
    if '/sdk/' in f: continue
    fn=None; lit=collections.defaultdict(set)
    for l in open(f):
        m=re.match(r'^[A-Za-z_][^;]*?\b(\w+::~?\w+)\s*\(',l)
        if m and not l.startswith(' '): fn=m.group(1)
        elif re.match(r'^[A-Za-z_][^;]*?\b(\w+)\s*\([^;]*$',l) and not l.startswith(' ') and '::' not in l:
            m2=re.match(r'^[A-Za-z_][^;]*?\b(\w+)\s*\(',l); fn=m2.group(1) if m2 else fn
        if l.lstrip().startswith('//'): continue
        code=l.split('//')[0]
        for s in re.findall(r'"((?:[^"\\]|\\.)*)"',code):
            if len(s)>=2: lit[fn].add(s)
    for fn,ss in lit.items():
        if not fn: continue
        o=None
        for k in orig:
            if k==fn or k.endswith('::'+fn.split('::')[-1]) and k.split('::')[0]==fn.split('::')[0]:
                o=orig[k];break
        if o is None:
            for k in orig:
                if k.startswith(fn+'__') or k==fn: o=orig[k];break
        if o is None: continue
        bad=[s for s in ss if s not in o and not any(s==x for x in o)]
        if bad: print(f.split('/')[-1],fn,'fonte-so:',bad,'| asm:',sorted(o)[:8])
