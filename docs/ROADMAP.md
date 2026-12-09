# Roadmap e plano de retomada

Revisão de 09/12/2026. A base da revisão é o commit
[836825e](https://github.com/Thalyson42/ESF-Decomp/commit/836825e814c8af83ff481ecef0c1aba206b72792)
da `main`, mais a atualização da ferramenta de offsets no branch de trabalho.

## O que já foi feito

| Frente | Estado e evidência |
|---|---|
| Inventário | Binários, símbolos, classes e exports catalogados. As strings dos binários dizem Beta 1.2.1. A relação com o pacote identificado como 1.2.3 continua aberta. [FINDINGS.md](FINDINGS.md) |
| Fonte e SDK | Servidor e bot embutido têm código recuperado. O catálogo de métodos contém 864 correspondências prováveis com o SDK. Os CSVs e as listas de revisão do SDK registram a heurística e as exceções, com ambiguidades no código e na documentação. [RECOVERED.md](RECOVERED.md) · [METODO.md](METODO.md) |
| Revisão estática | Tabelas de saltos e vários grupos de chamadas e offsets já foram conferidos. Os últimos commits da `main` passaram por tarefas do bot, ataques, `SetupVisibility`, `PreThink` e `StartAscend`. O `fieldsweep.py` passou a aceitar um binário ou um arquivo de assembly, sem depender de `/tmp/all.asm`. [PENDENTES_ASSEMBLY.md](PENDENTES_ASSEMBLY.md) |
| Compilação Linux | O commit [e04570e](https://github.com/Thalyson42/ESF-Decomp/commit/e04570ee97a7aea266b9088b744e0bc77d8066b5) registra 146 objetos e zero erros em 08/12/2026. O README também registra uma ligação anterior. O relatório versionado é anterior a essa compilação e o teste em servidor segue pendente. [BUILD_REPORT.md](BUILD_REPORT.md) |

## Ordem de retomada

1. **Fechar o diagnóstico estático de ligação e ABI.** A ferramenta de relatório
   agora lista todos os símbolos extras, incluindo os que ficavam após o limite de
   400 linhas. O `elf_requirements.py` lê `DT_NEEDED` e os requisitos de versão declarados
   em um ELF. A referência Linux em `original/` declara `GLIBC_2.0`, `GLIBC_2.1` e `GLIBC_2.3`.
   O relatório histórico aponta referências `__isoc23_*` nos objetos compilados.
   Falta medir os requisitos do artefato atual e compará-los com as bibliotecas
   do ambiente-alvo. [Método de checagem](METODO.md#requisitos-de-bibliotecas-em-elf)
2. **Registrar uma nova referência de compilação e ligação.** O registro precisa
   identificar commit, revisão do SDK, compilador, arquitetura, erros, duplicados
   e requisitos de versão do ELF. Comparar o relatório atualizado com a referência
   histórica de 718 nomes ausentes e 505 extras. A triagem por nome ignora argumentos
   e pode separar helpers que foram incorporados pelo compilador. Validar as
   divergências com evidência antes de tratá-las como código faltante.
   [Relatório histórico](BUILD_REPORT.md) · [Notas da comparação](COMPARE_NOTAS.md)
3. **Manter a fila de revisão estática.** Ainda há comparações x87 em `CBasePlayer` e
   `CPlayerMelee`, o trecho final de `EmitDamage`, movimento, campos de inicialização
   do bot e diferenças de versão do SDK. As notas de comparação de chamadas
   registram divergências explicadas por inline. Cruzar as listas antigas com os
   itens já fechados antes de reabrir um caso. [Checklist](PENDENTES_ASSEMBLY.md) ·
   [Ambiguidades](VERIFICAR.md)
4. **Validar o carregamento e o comportamento em servidor.** O histórico de
   compilação e a comparação por nome cobrem etapas anteriores. Falta evidência
   do carregamento e de execução no ambiente-alvo. A compilação Windows com
   MinGW/MSVC e a comparação em execução com o `hl.dll` também continuam sem
   confirmação no histórico versionado.
5. **Manter cliente e bot externo como frentes pendentes.** O inventário
   inclui `client.dll` e `esf_bot.dll`. O bot já presente em `src/bot/` faz parte do
   servidor. O `esf_bot.dll` é o ESF Bot 4.0, listado separadamente. [Inventário](FINDINGS.md)
