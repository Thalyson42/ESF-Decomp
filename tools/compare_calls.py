#!/usr/bin/env python3
"""Comparacao ESTRUTURAL (nivel 1): para cada funcao presente nos dois lados, compara o CONJUNTO de funcoes chamadas.
uso: tools/compare_calls.py <pasta_dos_.o> <saida.md> [original.so]
- Chaves: "Classe::metodo" / "funcao_livre" (sem argumentos), como em link_report.py.
- So conta alvos que existem no outro lado (original: simbolos conhecidos + libc), para ignorar inlines (GCC 2.95 inlina, g++ -O0 nao).
- Nao prova igualdade; aponta onde a leitura do asm provavelmente divergiu (chamada faltando/sobrando)."""
import re, subprocess, sys, glob, os, collections
odir, out = sys.argv[1], sys.argv[2]
so = sys.argv[3] if len(sys.argv) > 3 else 'original/linuxdlls/hl_i386.so'

IGN = re.compile(r'^(__op[A-Za-z0-9_]*__7EHANDLE|__as__7EHANDLE|__rf__7EHANDLE|EHANDLE::|sqrt|sqrtf|strcmp|strcpy|strlen|memset|memcpy|_end|__strto|__assert_fail|GetClassPtr__H|__x86|__throw|__cp_|__start_cp|__check_eh|__builtin|_\._|terminate|__rethrow|__pure_virtual|__eh|__get_eh|__sjthrow|__gxx|__cxa|_Unwind|__stack_chk|_GLOBAL)')
def norm_lib(n):
    n = re.sub(r'@.*$', '', n); n = re.sub(r'\+0x[0-9a-f]+$', '', n)
    return n

# ---- mapa mangled original -> chave
omap = {}; osize = {}
cls = None
for l in open('symbols/classes_methods.txt'):
    m = re.match(r'^(\w+)\s+\[', l)
    if m: cls = m.group(1); continue
    m = re.match(r'\s+[0-9a-f]+\s+(\d+)\s+(\S+)\s+\((\S+)\)', l)
    if m and cls:
        omap[m.group(3)] = cls + '::' + m.group(2)
for l in open('symbols/free_fns.txt'):
    p = l.split()
    if len(p) >= 3 and not p[2].startswith('__'):
        omap[p[2]] = re.split(r'__F', p[2])[0]
okeys = set(omap.values())

def okey(sym):
    sym = norm_lib(sym)
    if sym in omap: return omap[sym]
    m = re.match(r'^__(\d+)(.*)$', sym)
    if m:                                   # construtor GCC2: __<len><Nome><args>
        n = m.group(2)[:int(m.group(1))]; return n + '::' + n
    return sym    # libc / C linkage

# ---- original: objdump
def parse_dis(text, label_re, call_re):
    funcs = collections.defaultdict(set); cur = None
    for l in text.splitlines():
        m = label_re.match(l)
        if m: cur = m.group(1); continue
        if cur:
            m = call_re.search(l)
            if m: funcs[cur].add(m.group(1))
    return funcs
dis = subprocess.run(['objdump', '-d', '--no-show-raw-insn', so], capture_output=True, text=True).stdout
ofun = parse_dis(dis, re.compile(r'^[0-9a-f]+ <([^>]+)>:'), re.compile(r'\bcall\s+[0-9a-f]+ <([^>]+)>'))
ocalls = {}
for sym, tg in ofun.items():
    if sym not in omap: continue
    ocalls.setdefault(omap[sym], set()).update(okey(t) for t in tg if not IGN.match(norm_lib(t)))

# ---- nosso: objdump -dr por .o
def key_ours(d):
    d = re.sub(r'^(non-virtual thunk to |virtual thunk to )', '', d)
    d = re.sub(r'\(.*$', '', d); d = re.sub(r'<[^<>]*>', '', d)
    return d.split(' ')[-1] if ' ' in d else d
ncalls = {}
allsyms = set()
raw = {}
for o in sorted(glob.glob(os.path.join(odir, '*.o'))):
    t = subprocess.run(['objdump', '-dr', '--no-show-raw-insn', o], capture_output=True, text=True).stdout
    cur = None
    for l in t.splitlines():
        m = re.match(r'^[0-9a-f]+ <([^>]+)>:', l)
        if m:
            if m.group(1).startswith('.'): continue      # rotulos locais (.L123)
            cur = m.group(1); raw.setdefault(cur, set()); allsyms.add(cur); continue
        m = re.search(r'R_386_(?:PLT32|PC32)\s+(\S+)', l)
        if m and cur: raw[cur].add(m.group(1)); allsyms.add(m.group(1))
dm = dict(zip(sorted(allsyms), subprocess.run(['c++filt'], input='\n'.join(sorted(allsyms)), capture_output=True, text=True).stdout.splitlines()))
def nk(s):
    s = re.sub(r'\+0x[0-9a-f]+$', '', s)
    return key_ours(dm.get(s, s))
for sym, tg in raw.items():
    if sym.startswith('.') or sym.startswith('_ZT'): continue
    k = nk(sym)
    ncalls.setdefault(k, set()).update(nk(t) for t in tg if not IGN.match(t))

known_lib = lambda k: ('::' not in k and k not in okeys)
rows = []
for k in sorted(set(ocalls) & set(ncalls)):
    o, n = ocalls[k], ncalls[k]
    # so alvos comparaveis: chaves do original ou libc
    miss = {x for x in o - n if x in ncalls or x in okeys or known_lib(x)}   # original chama e nos nao
    extra = {x for x in n - o if x in okeys or x in ocalls}                   # nos chamamos algo conhecido que o original nao chama
    miss = {x for x in miss if x not in n and x != k}
    extra = {x for x in extra if x != k}
    if miss or extra:
        rows.append((len(miss) + len(extra), k, sorted(miss), sorted(extra)))
rows.sort(key=lambda r: -r[0])
tot = len(set(ocalls) & set(ncalls))
with open(out, 'w') as f:
    f.write(f'# Comparacao estrutural de chamadas (tools/compare_calls.py)\n\n- funcoes comparadas: {tot}; com divergencia: {len(rows)}\n\n')
    f.write('Formato: funcao -- falta (original chama, nos nao) | sobra (nos chamamos, original nao)\n\n')
    for s, k, miss, extra in rows:
        f.write(f'- `{k}` -- falta: {", ".join(miss) or "-"} | sobra: {", ".join(extra) or "-"}\n')
print(f'comparadas={tot} divergentes={len(rows)}')
