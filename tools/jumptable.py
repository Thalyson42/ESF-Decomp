#!/usr/bin/env python3
"""Le uma tabela de saltos GCC2 PIC: destino = ebx - tabela[i]. Uso: jumptable.py <vaddr_tabela> <n> [ebx=0x213adc]"""
import struct, sys
so = open('original/linuxdlls/hl_i386.so', 'rb').read()
tab = int(sys.argv[1], 16); n = int(sys.argv[2]); ebx = int(sys.argv[3], 16) if len(sys.argv) > 3 else 0x213adc
for i in range(n):
    v = struct.unpack_from('<I', so, tab + 4 * i)[0]
    print(i, hex((ebx - v) & 0xffffffff))
