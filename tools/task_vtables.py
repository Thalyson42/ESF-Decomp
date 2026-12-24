#!/usr/bin/env python3
"""task_vtables.py : para cada tarefa do bot (src/bot/tasks_consts.cpp) acha a vtable no hl.dll pelas 5 constantes
(GetNesserelyChecks, GetBotStatusChecks, GetBotSenseChecks, GetBotMiscChecks, TaskIdentify) e imprime o endereco do TaskThink (slot 5)."""
import re,struct
d=open('original/dlls/hl.dll','rb').read()
tri={}
for m in re.finditer(rb'\xb8(....)\xc3',d[0x1000:0xb8000],re.S): tri[0x10001000+m.start()]=struct.unpack('<I',m.group(1))[0]
for m in re.finditer(rb'\x33\xc0\xc3',d[0x1000:0xb8000]): tri[0x10001000+m.start()]=0
src=open('src/bot/tasks_consts.cpp').read()
T={}
for m in re.finditer(r'int (C\w+Task)::(GetNesserelyChecks|GetBotStatusChecks|GetBotSenseChecks|GetBotMiscChecks|TaskIdentify)\(void\) \{ return (-?\d+); \}',src):
    T.setdefault(m.group(1),{})[m.group(2)]=int(m.group(3))
for name,v in T.items():
    key=(v.get('GetNesserelyChecks'),v.get('GetBotStatusChecks'),v.get('GetBotSenseChecks'),v.get('GetBotMiscChecks'),v.get('TaskIdentify'))
    hits=[]
    for off in range(0xb8000,len(d)-64,4):
        w=[struct.unpack_from('<I',d,off+4*i)[0] for i in range(0,8)]
        if all(x in tri for x in (w[1],w[2],w[3],w[4],w[6])) and tuple(tri[x] for x in (w[1],w[2],w[3],w[4],w[6]))==key and 0x10001000<=w[5]<0x100b8000:
            hits.append((hex(0x10000000+off),hex(w[5])))
    print(name,key,hits if hits else 'NAO ACHADA (Sense nao trivial?)')
