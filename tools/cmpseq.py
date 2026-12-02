#!/usr/bin/env python3
"""Mostra cada comparação x87 (fcom/fcomp + fnstsw + and ah,M + jcc) de uma função e a condição em que o SALTO é tomado,
em termos de 'st0 OP operando'. uso: tools/cmpseq.py <simbolo>"""
import re,subprocess,sys,struct
so='original/linuxdlls/hl_i386.so'; g=0x213adc
nm=subprocess.run(['nm','-n',so],capture_output=True,text=True).stdout.split('\n')
sym=sys.argv[1]
for i,l in enumerate(nm):
    p=l.split()
    if len(p)==3 and p[2].startswith(sym):
        s=int(p[0],16); e=int(nm[i+1].split()[0],16); break
d=open(so,'rb').read()
lines=subprocess.run(['objdump','-d','-M','intel','--start-address=%#x'%s,'--stop-address=%#x'%e,so],capture_output=True,text=True).stdout.split('\n')
ins=[]
for l in lines:
    m=re.match(r'\s*([0-9a-f]+):\t(?:[0-9a-f]{2} )+\s*\t?(.*)',l)
    if m: ins.append((m.group(1),m.group(2).strip()))
# conditions: (mask, cmpval or None, jcc) -> text
def cond(mask,cv,jcc):
    t={ (0x45,None,'je'):'st0 > op', (0x45,None,'jne'):'st0 <= op (ou NaN)',
        (0x45,1,'jne'):'st0 >= op', (0x45,1,'je'):'st0 < op',
        (0x45,0x40,'je'):'st0 == op', (0x45,0x40,'jne'):'st0 != op',
        (0x05,None,'je'):'st0 >= op', (0x05,None,'jne'):'st0 < op (ou NaN)',
        (0x44,None,'je'):'st0 != op', (0x44,None,'jne'):'st0 == op',
        (0x45,'dec40','jb'):'st0 <= op', (0x45,'dec40','jae'):'st0 > op',
        (0x45,'dec40','jbe'):'?', }
    return t.get((mask,cv,jcc),'?(%s %s %s)'%(hex(mask),cv,jcc))
for k,(a,t) in enumerate(ins):
    m=re.match(r'(fucomp?p?|fcomp?)\s+(.*)',t)
    if not m: continue
    op=m.group(2)
    mm=re.search(r'DWORD PTR \[ebx-0x([0-9a-f]+)\]',op) ; q=re.search(r'QWORD PTR \[ebx-0x([0-9a-f]+)\]',op)
    if mm: o=int(mm.group(1),16); op='%g'%struct.unpack('<f',d[g-o:g-o+4])[0]
    if q: o=int(q.group(1),16); op='%g'%struct.unpack('<d',d[g-o:g-o+8])[0]
    mask=cv=jcc=None; dec=False
    for a2,t2 in ins[k+1:k+9]:
        x=re.match(r'and\s+ah,0x([0-9a-f]+)',t2)
        if x: mask=int(x.group(1),16); continue
        if t2.startswith('dec ah'): dec=True; continue
        y=re.match(r'cmp\s+ah,0x([0-9a-f]+)',t2)
        if y: cv=int(y.group(1),16); continue
        z=re.match(r'(je|jne|jb|jae|jbe|ja)\s+([0-9a-f]+)',t2)
        if z: jcc=z.group(1); tgt=z.group(2); break
    if mask is None: print(a,t,'-> (sem and ah)'); continue
    if dec and cv==0x40: cv='dec40'
    print('%s  %-28s salta p/ %s se %s'%(a,t[:28],tgt,cond(mask,cv,jcc).replace('op',op)))
