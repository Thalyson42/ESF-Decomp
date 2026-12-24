#!/usr/bin/env python3
"""taskcheck.py <Tarefa> <endereco_hl.dll>: compara os offsets do TaskThink no fonte (BOTF-0x14, TASKF/edict como estao)
com os deslocamentos usados no assembly do hl.dll (/tmp/win.asm). Mostra o que so existe de um lado."""
import re,sys,glob
name,addr=sys.argv[1],sys.argv[2].lower().replace('0x','')
fn=None
for f in glob.glob('src/bot/*.cpp'):
    s=open(f).read()
    m=re.search(r'\n(?:void|int|BOOL|float|short) '+name+r'::(\w+)\(',s)
    for m in re.finditer(r'\n(?:void|int|BOOL|float|short) '+name+r'::TaskThink\(void\)\s*\n\{',s):
        i=m.end(); d=1
        while d and i<len(s):
            d+= (s[i]=='{')-(s[i]=='}'); i+=1
        fn=s[m.start():i]
if fn is None: print('sem TaskThink no fonte'); sys.exit()
# asm
L=[l for l in open('/tmp/win.asm').read().split('\n') if re.match(r'^[0-9a-f]{8}:',l)]
idx=next(i for i,l in enumerate(L) if l.startswith(addr+':'))
body=[];pad=0
for l in L[idx:]:
    t=l.split('\t')[-1].strip()
    if t.startswith(('nop','int3')): 
        pad+=1
        if pad>=2 and body: break
        continue
    pad=0; body.append(l)
asm='\n'.join(body)
adisp=set(int(x,16) for x in re.findall(r'\+0x([0-9a-f]{2,4})\]',asm))
aimm=set(int(x,16) for x in re.findall(r'(?:push|cmp|mov|and|or|add|sub|test)\s+[^;\n]*?,?\s*0x([0-9a-f]+)\s*(?:$|\n|;)',asm,re.M))
src_off=set()
for m in re.finditer(r'BOTF\([^;]*?,\s*(0x[0-9a-f]+)\)',fn): src_off.add(int(m.group(1),16)-(0x14 if int(m.group(1),16)>=0x9e0 or True else 0))
for m in re.finditer(r'TASKF\([^,]+,\s*(0x[0-9a-f]+)\)',fn): src_off.add(int(m.group(1),16))
for m in re.finditer(r'\(char \*\)[^)]*\+\s*(0x[0-9a-f]+)\)',fn): src_off.add(int(m.group(1),16))
print(name,'asm',addr,'linhas',len(body),'| offsets fonte(-0x14):',sorted(hex(x) for x in src_off))
miss=[hex(x) for x in sorted(src_off) if x not in adisp and x+0x14 not in adisp]
print('  no fonte e ausentes do asm:',miss)
botdisp=sorted(hex(x) for x in adisp if x>=0x9cc)
srcset=set(src_off)
print('  no asm (>=0x9cc) e ausentes do fonte:',[hex(x) for x in sorted(adisp) if x>=0x9cc and x not in srcset])
print('  chamadas no asm:',len(re.findall(r'call',asm)),'| chamadas no fonte:',len(re.findall(r'\w+\(',fn)))
