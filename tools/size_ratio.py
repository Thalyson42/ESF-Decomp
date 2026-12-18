#!/usr/bin/env python3
"""Ranqueia funcoes (dos .o de tools/build_objects.sh) pela razao tamanho-compilado / tamanho-original.
Razao ~2.3 e o normal (-O0 vs -O2); valores muito maiores indicam codigo do SDK onde o ESF tem outra versao.
uso: tools/size_ratio.py [pasta_dos_.o=/tmp/esf_obj] [so_arquivos_com_esta_substring=sdk] [minimo=45]"""
import subprocess, re, glob, sys
odir = sys.argv[1] if len(sys.argv) > 1 else '/tmp/esf_obj'
only = sys.argv[2] if len(sys.argv) > 2 else 'sdk'
mn = int(sys.argv[3]) if len(sys.argv) > 3 else 45
orig = {}
cls = None
for l in open('symbols/classes_methods.txt'):
    m = re.match(r'^(\w+)\s+\[', l)
    if m: cls = m.group(1); continue
    m = re.match(r'\s+[0-9a-f]+\s+(\d+)\s+(\S+)', l)
    if m and cls: orig[cls + '::' + m.group(2)] = orig.get(cls + '::' + m.group(2), 0) + int(m.group(1))   # soma overloads
for l in open('symbols/free_fns.txt'):
    p = l.split()
    if len(p) >= 3 and not p[2].startswith('__'): orig[re.split('__F', p[2])[0]] = orig.get(re.split('__F', p[2])[0], 0) + int(p[1])   # soma overloads
rows = []
ours = {}
for o in glob.glob(odir + '/*.o'):
    if only not in o: continue
    out = [l.split() for l in subprocess.run(['nm', '-S', '--defined-only', o], capture_output=True, text=True).stdout.splitlines()]
    out = [p for p in out if len(p) == 4 and p[2] in 'Tt']
    dm = subprocess.run(['c++filt'], input='\n'.join(p[3] for p in out), capture_output=True, text=True).stdout.splitlines()
    for p, d in zip(out, dm):
        k = re.sub(r'\(.*$', '', d)
        if k in orig and orig[k] >= mn:
            ours[k] = ours.get(k, 0) + int(p[1], 16)   # soma overloads nossos
for k, sz in ours.items(): rows.append((sz / orig[k], sz, orig[k], k))
for r in sorted(rows, reverse=True)[:60]:
    print('%.1f %d %d %s' % r)
