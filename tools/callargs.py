#!/usr/bin/env python3
"""callargs.py <sym-substr> : lista, por funcao chamadora, os 'push' imediatos antes de cada call ao simbolo.
Uso: python3 tools/callargs.py SetMode__12CPlayerMelee   (usa /tmp/all.asm)"""
import re,sys
pat=sys.argv[1]
L=open('/tmp/all.asm').read().split('\n')
cur=None
for i,l in enumerate(L):
    m=re.match(r'[0-9a-f]+ <(.*)>:',l)
    if m: cur=m.group(1)
    if 'call' in l and pat in l and '@plt' in l:
        p=[]; j=i-1
        while j>i-12:
            t=L[j].split('\t')[-1].strip()
            if t.startswith('call') or t.startswith('ret'): break
            if t.startswith('push'): p.append(t.split()[-1])
            j-=1
        print(cur.split('@')[0], l.split()[-1], p[::-1])
