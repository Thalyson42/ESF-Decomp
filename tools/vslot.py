#!/usr/bin/env python3
"""Resolve slot de vtable por relocacao. uso: tools/vslot.py CBasePlayer 0x8c [0x204 ...]  (ou 'CBasePlayer all')"""
import subprocess,sys,re
so='original/linuxdlls/hl_i386.so'
nm=subprocess.run(['nm','--defined-only',so],capture_output=True,text=True).stdout.split('\n')
vts={}
for l in nm:
    p=l.split()
    if len(p)==3 and p[2].startswith('__vt_'):
        vts[p[2]]=int(p[0],16)
rel={}
for l in subprocess.run(['readelf','-rW',so],capture_output=True,text=True).stdout.split('\n'):
    p=l.split()
    if len(p)>=5 and re.match(r'^[0-9a-f]+$',p[0]):
        rel[int(p[0],16)]=p[4]
cls=sys.argv[1]
key=[k for k in vts if re.match(r'__vt_\d+'+cls+r'$',k)]
if not key: print('sem vtable',cls,[k for k in vts if cls in k][:5]); sys.exit(1)
vt=vts[key[0]]
if sys.argv[2]=='all':
    for o in range(0,0x300,4):
        if vt+o in rel: print(hex(o),rel[vt+o])
else:
    for a in sys.argv[2:]:
        o=int(a,16); print(hex(o),rel.get(vt+o))
