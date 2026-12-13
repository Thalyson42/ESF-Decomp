#!/usr/bin/env python3
"""uso: qmark.py arquivo linha 'nota' [linha 'nota' ...]  -- troca o 1o [?] da linha por [OK] nota (sem mudar numeracao)."""
import sys
f=sys.argv[1]; a=sys.argv[2:]
L=open(f).read().split('\n')
for i in range(0,len(a),2):
    n=int(a[i])-1; note=a[i+1]
    assert '[?]' in L[n], (n+1, L[n])
    L[n]=L[n].replace('[?]','[OK] '+note,1)
open(f,'w').write('\n'.join(L))
