#!/usr/bin/env python3
"""Acha literais float (0.8f) no fonte cujo valor aparece como constante QWORD (double) no asm da mesma funcao.
Uso: tools/dblsweep.py [arquivos .cpp...]  (usa /tmp/all.asm e o .so original)"""
import re,subprocess,struct,sys,glob,bisect
so='original/linuxdlls/hl_i386.so'
d=open(so,'rb').read()
G=0x213adc
syms=[]
for l in subprocess.run(['nm','-C','--defined-only',so],capture_output=True,text=True).stdout.splitlines():
    p=l.split(' ',2)
    if len(p)==3 and p[1] in 'Tt': syms.append((int(p[0],16),p[2]))
syms.sort()
addrs=[a for a,_ in syms]
byname={}
for i,(a,n) in enumerate(syms):
    base=re.sub(r'\(.*','',n)
    mm=re.match(r'^(\w+?)__(\d+)(.*)$',base)
    if mm and mm.group(3)[:int(mm.group(2))].isidentifier() and len(mm.group(3))>=int(mm.group(2)):
        base=mm.group(3)[:int(mm.group(2))]+'::'+mm.group(1)
    end=syms[i+1][0] if i+1<len(syms) else a+0x1000
    byname.setdefault(base,[]).append((a,end))
asm={}
cur=None
for l in open('/tmp/all.asm'):
    m=re.match(r'\s*([0-9a-f]+):\t[0-9a-f ]+\t(.*)',l)
    if m:
        asm.setdefault('x',[]).append((int(m.group(1),16),m.group(2)))
code=asm['x']; caddr=[a for a,_ in code]
def dconsts(a,e,w='QWORD'):
    out=set()
    i=bisect.bisect_left(caddr,a)
    while i<len(code) and code[i][0]<e:
        m=re.search(w+r' PTR \[ebx([-+]0x[0-9a-f]+)\]',code[i][1])
        if m and not code[i][1].startswith(('fistp','fstp','fst ')):
            off=int(m.group(1),16); p=G+off
            if 0<p<len(d)-8:
                v=struct.unpack('<d',d[p:p+8])[0] if w=='QWORD' else struct.unpack('<f',d[p:p+4])[0]
                out.add(round(v,6))
        i+=1
    return out
files=sys.argv[1:] or glob.glob('src/**/*.cpp',recursive=True)
for f in files:
    s=open(f,errors='replace').read()
    for m in re.finditer(r'^[A-Za-z_][^;{}\n]*?\b(\w+::~?\w+)\s*\([^;{]*\)\s*(?:const)?\s*\n?\{',s,re.M):
        name=m.group(1)
        i=m.end(); depth=1
        while i<len(s) and depth:
            depth+= (s[i]=='{')-(s[i]=='}'); i+=1
        body=s[m.end():i]
        if name not in byname: continue
        lits=set(float(x) for x in re.findall(r'(?<![\w.])(\d+\.\d+)f\b',body))
        if not lits: continue
        dc=set(); fc=set()
        for a,e in byname[name]: dc|=dconsts(a,e); fc|=dconsts(a,e,'DWORD')
        hit=sorted(x for x in lits if round(x,6) in dc and abs(x-round(float(struct.unpack('<f',struct.pack('<f',x))[0]),6))>1e-9 or round(x,6) in dc and x not in (0.5,0.25,0.75,1.5,2.0))
        # so interessa se float != double (ex 0.8, 0.1) ; valores exatos em float sao inofensivos
        hit=[x for x in hit if struct.unpack('<f',struct.pack('<f',x))[0]!=x]
        hit=[x for x in hit if round(struct.unpack('<f',struct.pack('<f',x))[0],6) not in fc]
        if hit: print(f,name,hit)

if '--rev' in sys.argv: pass
