#!/usr/bin/env python3
"""Lista, em ordem, as constantes de ponto flutuante (ebx-X) usadas por uma função do .so.
uso: tools/constseq.py <simbolo-ou-inicio-hex> [tamanho-hex]"""
import re,subprocess,struct,sys
so='original/linuxdlls/hl_i386.so'
g=0x213adc
a=sys.argv[1]
if not re.fullmatch(r'[0-9a-fA-F]+',a) or len(a)<5:
    nm=subprocess.run(['nm','-n',so],capture_output=True,text=True).stdout.split('\n')
    for i,l in enumerate(nm):
        if l.endswith(' '+a) or (' '+a) in l and l.split()[-1].startswith(a):
            s=int(l.split()[0],16); e=int(nm[i+1].split()[0],16); break
else:
    s=int(a,16); e=s+int(sys.argv[2],16)
d=open(so,'rb').read()
out=subprocess.run(['objdump','-d','-M','intel','--start-address=%#x'%s,'--stop-address=%#x'%e,so],capture_output=True,text=True).stdout
res=[]
for l in out.split('\n'):
    m=re.search(r'\b(fld|fcomp?|fadd|fsubr?|fmul|fdivr?)\s+(DWORD|QWORD) PTR \[ebx-0x([0-9a-f]+)\]',l)
    if m:
        o=int(m.group(3),16); f='<d' if m.group(2)=='QWORD' else '<f'
        res.append('%s %.6g'%(m.group(1),struct.unpack(f,d[g-o:g-o+struct.calcsize(f)])[0]))
print(' | '.join(res))
