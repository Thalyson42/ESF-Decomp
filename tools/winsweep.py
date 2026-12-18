#!/usr/bin/env python3
"""winsweep.py [filtro] : para cada export do hl.dll com definicao no nosso fonte (src/**/*.cpp), compara
constantes: imediatos inteiros e floats/doubles (.rdata) do asm Windows x literais do corpo no fonte.
Lista, por funcao, o que existe no asm Windows e nao aparece no fonte (e vice-versa p/ floats). Ruido esperado.
Requer /tmp/win.asm (objdump -d -M intel original/dlls/hl.dll) e /tmp/win_exports.txt (tools/win_exports.py)."""
import re,sys,glob,struct,collections
flt=sys.argv[1] if len(sys.argv)>1 else ''
d=open('original/dlls/hl.dll','rb').read()
def rd(va,n):  # .rdata/.data/.text: VA -> offset (secoes: text 0x1000->0x1000, rdata 0xb9000, data 0xe3000)
    o=va-0x10000000
    return d[o:o+n] if 0<o<len(d) else b''
asm={}; order=[]
for l in open('/tmp/win.asm'):
    m=re.match(r'^\s*([0-9a-f]{8}):\t([0-9a-f ]+?)\s*\t(.*)$',l)
    if m:
        a=int(m.group(1),16); asm[a]=m.group(3).strip(); order.append(a)
idx={a:i for i,a in enumerate(order)}
ex={}
for l in open('/tmp/win_exports.txt'):
    p=l.split(); ex[int(p[0],16)]=(p[1],p[2])
exaddrs=set(ex)
def body(a):
    i=idx[a]; out=[]; cc=0
    while i<len(order):
        ad=order[i]
        if ad!=a and ad in exaddrs: break
        t=asm[ad]
        if t.startswith(('int3','nop')):
            cc+=1
            if cc>=2: break
        else: cc=0; out.append(t)
        i+=1
    return out
# fonte
src={}
for f in glob.glob('src/**/*.cpp',recursive=True):
    t=open(f,errors='ignore').read()
    for m in re.finditer(r'^[A-Za-z_][\w \*&:<>,]*?\b(\w+)::(~?\w+)\s*\([^;{]*\)\s*(?:const)?\s*\n?\{',t,re.M):
        s=m.end(); depth=1; i=s
        while i<len(t) and depth:
            depth+= (t[i]=='{')-(t[i]=='}'); i+=1
        src.setdefault(m.group(1)+'::'+m.group(2),(f,t[s:i]))
def lits(s):
    s=re.sub(r'//.*|/\*.*?\*/','',s,flags=re.S)
    ints=set(); fl=set()
    for x in re.findall(r'\b0x[0-9a-fA-F]+\b',s): ints.add(int(x,16))
    for x in re.findall(r'(?<![\w.])(\d+\.\d*|\.\d+)f?\b',s): fl.add(round(float(x),4))
    for x in re.findall(r'(?<![\w.x])(\d+)\b',s): ints.add(int(x))
    return ints,fl
n=0
for a,(mn,cn) in sorted(ex.items()):
    if flt not in cn or cn not in src or a not in idx: continue
    f,sb=src[cn]; si,sf=lits(sb)
    wi=set(); wf=set()
    for t in body(a):
        for m in re.finditer(r'(?:DWORD|QWORD) PTR ds:0x([0-9a-f]+)',t):
            va=int(m.group(1),16)
            if 0x100b9000<=va<0x100e3000:
                if t.startswith(('fld','fadd','fsub','fmul','fdiv','fcom','fsubr','fdivr')) or 'fld' in t.split()[0]:
                    sz=8 if 'QWORD' in t else 4
                    v=struct.unpack('<d' if sz==8 else '<f',rd(va,sz))[0]
                    wf.add(round(v,4))
        if t.startswith(('call','jmp','j')): continue
        for m in re.finditer(r',\s*(0x[0-9a-f]+|-?\d+)\s*$',t):
            v=m.group(1); v=int(v,16) if v.startswith('0x') else int(v)
            if v<0: v&=0xffffffff
            if 2<v<0x10000000 and 'esp' not in t.split(',')[0] and 'ebp' not in t.split(',')[0]: wi.add(v)
        m=re.match(r'push\s+(0x[0-9a-f]+|\d+)$',t)
        if m:
            v=int(m.group(1),0); 
            if 2<v<0x10000000: wi.add(v)
    mi=sorted(v for v in wi if v not in si and (v-0x100000000) not in si and ((~v)&0xffffffff) not in si)
    mf=sorted(v for v in wf if v not in sf and v not in si)
    if mi or mf:
        n+=1; print(f'{cn} @{a:#x} [{f.split("/")[-1]}] int:{[hex(v) if v>255 else v for v in mi][:12]} float:{mf[:8]}')
print('funcoes com diferenca:',n)
