#!/usr/bin/env python3
"""rdata.py ENDERECO... : le constantes float/double do hl.dll (VA)."""
import sys,struct
d=open('original/dlls/hl.dll','rb').read()
for a in sys.argv[1:]:
    v=int(a,16)-0x10000000
    print(a,'float',round(struct.unpack_from('<f',d,v)[0],6),'double',round(struct.unpack_from('<d',d,v)[0],6),'int',struct.unpack_from('<i',d,v)[0])
