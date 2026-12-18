#!/usr/bin/env python3
"""reconcile_names.py <BUILD_REPORT.md> : normaliza ausentes x extras do relatorio de build para 'Classe::metodo'
(nomes GCC 2.95 mangled viram Classe::metodo) e lista os ausentes que de fato nao tem equivalente nosso."""
import re,sys
rep=open(sys.argv[1]).read()
aus=rep.split('## Ausentes (todos')[1].split('## Definidos por nos')[0]
ext=rep.split('## Definidos por nos mas sem correspondente por nome no original')[1].split('## Erros de compilacao')[0]
def norm(n):
    n=n.strip()
    m=re.match(r'^(\w+?)__Q2(\d+)(\w+?)(\d+)(\w+?)(?:P|R|i|c|f|v|$)',n)
    if m:
        l1=int(m.group(2)); rest=n.split('__Q2',1)[1]
        k=len(str(l1)); c1=rest[k:k+l1]; r=rest[k+l1:]
        mm=re.match(r'(\d+)',r); l2=int(mm.group(1)); c2=r[len(mm.group(1)):][:l2]
        return f'{c1}::{c2}::{n.split("__Q2",1)[0]}'
    m=re.match(r'^(~?\w+?)__(?:C)?(\d+)',n)
    if m and '::' not in n:
        meth=m.group(1); rest=n[len(meth)+2:]
        if rest.startswith('C'): rest=rest[1:]
        mm=re.match(r'(\d+)',rest); L=int(mm.group(1)); k=len(mm.group(1))
        return f'{rest[k:k+L]}::{meth}'
    return n
A={}
for l in aus.split('\n'):
    if l.startswith('- '):
        n,s=l[2:].rsplit(' ',1); A[norm(n)]=(int(s),n)
E={norm(l[2:]) for l in ext.split('\n') if l.startswith('- ')}
res={k:v for k,v in A.items() if k not in E}
print(f'ausentes {len(A)}; com equivalente (mesmo nome normalizado) {len(A)-len(res)}; residuo {len(res)}')
for k,(s,n) in sorted(res.items(),key=lambda x:-x[1][0]): print(s,k[:110])
