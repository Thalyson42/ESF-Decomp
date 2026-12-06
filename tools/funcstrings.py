#!/usr/bin/env python3
"""Lista as strings referenciadas (lea reg,[ebx-X]) por uma funcao. Uso: funcstrings.py <prefixo-simbolo>"""
import re, subprocess, sys
SO = 'original/linuxdlls/hl_i386.so'
GOT = 0x213adc
data = open(SO, 'rb').read()
nm = subprocess.check_output(['nm', SO]).decode().split('\n')
syms = []
for l in nm:
    p = l.split()
    if len(p) == 3 and p[1] in 'Tt':
        syms.append((int(p[0], 16), p[2]))
syms.sort()
def find(prefix):
    return [(a, n) for a, n in syms if n.startswith(prefix)]
for a, n in find(sys.argv[1]):
    i = [s[0] for s in syms].index(a)
    end = syms[i + 1][0] if i + 1 < len(syms) else a + 0x1000
    out = subprocess.check_output(['objdump', '-d', '-M', 'intel', '--start-address=%d' % a, '--stop-address=%d' % end, SO]).decode()
    print('==', n)
    for m in re.finditer(r'^\s*([0-9a-f]+):.*lea\s+\w+,\[ebx-0x([0-9a-f]+)\]', out, re.M):
        off = GOT - int(m.group(2), 16)
        s = data[off:off + 48].split(b'\0')[0]
        if len(s) >= 3 and all(32 <= c < 127 for c in s):
            print('  %s -> %s' % (m.group(1), s.decode()))
