#!/usr/bin/env python3
"""weapon_spawns.py : acha no hl.dll os Spawn das armas de ki (varre 'mov [reg+0x78],imm' = m_iId)
e extrai as constantes gravadas em +0xa0,+0xb0,+0xcc..+0xe0,+0x1e4..+0x1ec (offsets Windows).
Compara com os valores atribuidos em src/server/*.cpp (m_iId, m_iMaxCharge, m_iBeamSpeed, m_iKiCost,
m_iDmgPerCharge, f_0ec, f_1f4, f_1f8, f_1fc). Uso: python3 tools/weapon_spawns.py"""
import re,glob,struct
L=open('/tmp/win.asm').read().split('\n')
ins=[]
for l in L:
    m=re.match(r'^([0-9a-f]{8}):\t[0-9a-f ]+\t(.*)$',l)
    if m: ins.append((int(m.group(1),16),m.group(2).strip()))
def f(x): return struct.unpack('<f',struct.pack('<I',x&0xffffffff))[0]
WOFF={0xcc:'m_iMaxCharge',0xd0:'m_iBeamSpeed',0xd4:'m_iKiCost',0xd8:'m_iDmgPerCharge',0xdc:'f_0ec',0xe0:'m_flChargeSpeedMult',0x1e4:'f_1f4',0x1e8:'f_1f8',0x1ec:'f_1fc'}
wins=[]
i=0
while i<len(ins):
    a,t=ins[i]
    m=re.match(r'mov\s+DWORD PTR \[(e[a-z]{2})\+0x78\],0x([0-9a-f]+)$',t)
    if m:
        reg=m.group(1); wid=int(m.group(2),16)
        regs={}; vals={}
        for a2,t2 in ins[max(0,i-12):i+60]:
            mm=re.match(r'xor\s+(e[a-z]{2}),(e[a-z]{2})$',t2)
            if mm and mm.group(1)==mm.group(2): regs[mm.group(1)]=0
            mm=re.match(r'mov\s+(e[a-z]{2}),0x([0-9a-f]+)$',t2)
            if mm: regs[mm.group(1)]=int(mm.group(2),16)
            mm=re.match(r'mov\s+DWORD PTR \[%s\+0x([0-9a-f]+)\],(?:0x([0-9a-f]+)|(e[a-z]{2}))$'%reg,t2)
            if mm:
                off=int(mm.group(1),16); v=int(mm.group(2),16) if mm.group(2) else regs.get(mm.group(3))
                if off in WOFF and v is not None: vals[WOFF[off]]=v
        if 'm_iMaxCharge' in vals: wins.append((a,wid,vals))
    i+=1
# fonte
src={}
for p in glob.glob('src/server/*.cpp'):
    t=open(p,errors='ignore').read()
    for cm in re.finditer(r'void (C\w+)::Spawn\(void\)\s*\{(.*?)\n\}',t,re.S):
        body=cm.group(2)
        mid=re.search(r'm_iId\s*=\s*(\d+)',body)
        if not mid or 'm_iMaxCharge' not in body: continue
        v={}
        for k in ('m_iMaxCharge','m_iBeamSpeed','m_iKiCost','m_iDmgPerCharge','f_0ec','f_1fc','f_1f8'):
            mm=re.search(k+r'\s*=\s*(-?\d+)',body)
            if mm: v[k]=int(mm.group(1))
        for k in ('m_flChargeSpeedMult','f_1f4'):
            mm=re.search(k+r'\s*=\s*([-0-9.]+)f?',body)
            if mm: v[k]=float(mm.group(1))
        src[int(mid.group(1))]=(cm.group(1),v)
for a,wid,vals in wins:
    name,sv=src.get(wid,('?',{}))
    diffs=[]
    for k,v in vals.items():
        if k in ('m_flChargeSpeedMult','f_1f4'): v=round(f(v),4)
        if k in sv and abs(sv[k]-v)>1e-6: diffs.append(f'{k}: asm={v} fonte={sv[k]}')
        if k not in sv: diffs.append(f'{k}: asm={v} fonte=ausente')
    print(hex(a),'id',wid,name,'OK' if not diffs and sv else ('SEM FONTE' if not sv else 'DIFERE'),'; '.join(diffs))
