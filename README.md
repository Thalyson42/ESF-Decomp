# ESF – Source Recovery (Half-Life mod "Earth's Special Forces")

Recuperação (engenharia reversa / decomp) do código-fonte C++ do mod ESF.


## Estado atual (01/12/2026)
| Módulo | Binário de origem | Estado |
|---|---|---|
| Servidor / gameplay (`hl_i386.so` com símbolos: 3.961 funções; `hl.dll`) | `linuxdlls/hl_i386.so` + `dlls/hl.dll` | **Recuperado** (~65 mil linhas em `src/server/`, 131 arquivos) e **bot embutido no servidor** (`CBotManager`, `CBot`, tarefas, combos, chat; ~12 mil linhas em `src/bot/`, 16 arquivos). Os **146 arquivos compilam e linkam** (`g++ -m32 -shared`, 0 erros, 0 símbolos duplicados; só sobram símbolos de libc/libstdc++). **Ainda não foi testado num servidor** e o binário gerado não é idêntico ao original (outro compilador: GCC 2.95 original x g++ moderno) |
| Bot externo (`esf_bot.dll`) | `esf_bot/esf_bot.dll` | Pendente (projeto separado, "ESF Bot 4.0") |
| Cliente (`client.dll`) | `cl_dlls/client.dll` | Pendente |
| `fmod.dll`, `esfdll.dll` | — | **Não fazem parte do mod** (biblioteca de áudio de terceiros e helper do instalador; ver docs/FINDINGS.md) |

Versão que as strings dos binários dizem ser: **"ESF Beta 1.2.1, Public Version"** (ver FINDINGS).

### O que já foi recuperado (servidor)
- **864 funções iguais ao HL SDK**, montadas por `tools/assemble_sdk.py` em `src/server/sdk/` (arquivos originais do SDK com só as funções que o ESF reproduz) + revisão das "parciais".
- **Reescrito à mão a partir do decomp** (marcadores `[OK]` = conferido no assembly, `[?]` = adivinhado):
  - `playermelee.cpp` – combate corpo a corpo (`CPlayerMelee`, 201/201 funções);
  - `player*.cpp` – `CBasePlayer` do ESF (Jump, PreThink/PostThink, TakeDamage, Killed, Spawn, power level, ki, transformações, wall jump, swoop, espectador...);
  - `gamerules_esf.cpp`, `esf_mods.cpp`, `client_esf.cpp`, `client_command.cpp` – regras de jogo, comandos de cliente e funções do SDK que o ESF alterou;
  - `classes.cpp` + `include/esf_classes.h` – `CBaseClass` e as 18 classes de personagem (Goku, Vegeta, Frieza, Cell, Buu, Gohan, Krillin, Piccolo, Trunks e formas);
  - ataques de ki e armas: `kamehameha`, `gallitgun`, `fingerlaser`, `spiritbomb`, `shieldattack`, `controlledweapon`, `magicattack`/`explodingattack`, `powerstruggle` etc.;
  - bot (`src/bot/`): gerenciador, personalidades/skills (`skill.cfg`), tarefas, combos, chat, waypoints, console.
- Resumo por classe em `docs/RECOVERED.md`.

### Verificação contra o assembly (em andamento)
Cada função está sendo conferida contra o desassemblado do `hl_i386.so`; o checklist está em `docs/PENDENTES_ASSEMBLY.md` e os pontos ambíguos em `docs/VERIFICAR.md`. Já conferidos e fechados: `CBaseMonster` (Killed/Move/RunTask), `CTalkMonster`, parsers de arquivo do bot, `DisconnectPlayer`, `BeamInit`/`BeamUpdateVars`, `ChangeList`, funções de ângulo, `SetSequenceBox`, `CBasePlatTrain::Precache`, entre outros. Correções reais já achadas por essa leitura: distância 3D em `RunTask`, constantes do `FingerLaser`, polaridade dos flags de `skill.cfg`, `LinearMoveDone` sem o retry do SDK posterior, e oito campos de jogador que são float (e truncavam o tempo).
O ESF usa um SDK mais antigo (2.0) que o de referência, então código idêntico ao SDK moderno pode ter acréscimos que o original não tem.

### Descobertas sobre o ESF (resumo)
Ki em `pev->fuser4`; times Good(2)/Evil(1); dano com flag `0x4000000` não empurra; sangramento só por CRUSH/SLASH/BLAST/MORTAR; sem lanterna; sem mensagens Damage/Geiger/Train/Battery/Ammo; stepsize 8; voo = movetype 11 (`BOUNCEMISSILE` renumerado para 16).

### Próximos passos
1. Terminar a verificação do assembly (itens abertos em `docs/PENDENTES_ASSEMBLY.md` e `docs/VERIFICAR.md`).
2. Testar carregar o `.so` num servidor e comparar as listas de funções "ausentes" (718) e "extras" (505) em relação ao original; resolver compatibilidade com glibc antiga (`__isoc23_*`).
3. `client.dll` e `esf_bot.dll`.

## Estrutura
- `original/` – binários do mod usados na recuperação
- `symbols/` – nomes de classes/métodos/endereços extraídos dos binários
- `src/server/` – código recuperado do servidor (arquivos à mão + `sdk/`); `src/bot/` – bot do servidor; `include/` – headers (classes ESF, campos do `CBasePlayer`)
- `decomp_raw/` – saída automática do angr (não compila; offsets `*(this+N)`), uma pasta por classe
- `tools/` – scripts (demangler do GCC 2.95, angr, `assemble_sdk.py`, `syntax_check.sh`, `build_objects.sh` = build completa + relatório de ligação, `compare_calls.py`, `jumptable.py`, `sync_header.py`, `gen_extras.py`)
- `docs/` – achados, roadmap e listas de verificação

Documentação: `docs/METODO.md` (pipeline), `docs/ROADMAP.md`, `docs/FINDINGS.md`, `docs/RECOVERED.md`, `docs/PENDENTES_ASSEMBLY.md`, `docs/VERIFICAR.md`.

Binários originais em `original/`.
