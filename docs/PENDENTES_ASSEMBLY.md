# Pendentes que exigem leitura do assembly (30/11/2026)

O decompilado não basta para estes itens. Método: `tools/annotate_asm.py <ini> <fim>` (endereços do `nm`, sem 0x) e `objdump -d -M intel`; comparar com nosso código e marcar [OK] / corrigir.

## 1. Switches por tabela de saltos (decompilado só mostra `goto *`)
- [ ] CBaseMonster::StartTask (0x112a90, 5573 bytes) — 89 casos (task 1..89), "No StartTask entry for %d".
- [ ] CBaseMonster::RunTask (0x112120, 2272 bytes) — 89 casos.
- [ ] CTalkMonster::StartTask (0x124cd0, 1175 bytes) e CTalkMonster::RunTask (0x125170, 1308 bytes) — só os casos ESF; o resto delega à CBaseMonster.
  Como fazer: ler a tabela de saltos em .rodata (relocs R_386_32 / offsets relativos à GOT, base 0x213adc), listar o alvo de cada caso e comparar com o switch do SDK; casos acima do último task do SDK 2.3 são específicos do ESF.

## 2. Falta conferir EMIT_SOUND_DYN
- [x] CBaseMonster::Killed — conferido (30/11): som "common/null.wav" canal 1 (CHAN_WEAPON), vol 1.0, atten 0.8; idêntico ao SDK; nosso EMIT_SOUND chama EMIT_SOUND_DYN. Fechado.

## 3. Funções do SDK que o compare marcou como divergentes sem explicação de inline (conferir no asm se algo escapou)
- [x] CBaseMonster::Move — conferido (30/11) contra o decompilado inteiro: mesmas ramificações, constantes (200, 3.0, 0.2, 0.1), slots virtuais (ChangeYaw, CheckLocalMove, Stop, FTriangulate, ShouldAdvanceRoute, MoveExecute) e memória MOVE_FAILED; diferenças só de inline. Fechado.
- [x] CGameCounter::Use — conferido no asm (30/11): tabela de saltos OFF→-1, ON→+1, SET→(int)value, TOGGLE→+1; depois HitLimit/UseTargets(TOGGLE)/Remove/Reset como no SDK. Fechado.
- [ ] CBeam::BeamInit, CLightning::BeamUpdateVars (setters inline no original; conferir valores/ordem)
- [ ] CBotManager::CreateBotPersonalities / CreateSuperbotSettings (fgetc/strcat no original; nosso lado usa fgets) — conferir o parser linha a linha
- [ ] CChangeLevel::ChangeList (construtor de CSaveRestoreBuffer no original)
- [ ] CVoiceGameMgr::ClientCommand (VoiceServerDebug, sscanf)
- [ ] UTIL_HudMessage (FixedSigned16/FixedUnsigned16 no original — inline aqui?)
- [ ] AngleMatrix/AngleVectors/AngleIMatrix/AngleVectorsTranspose, CBaseAnimating::SetSequenceBox (original chama cos/sin; nós usamos sincos/builtin?) — só checar se há diferença numérica.

## 4. Valores perdidos no x87 (marcados [?] no código)
- [ ] CFingerLaser::SecondaryAttack — fator de potência em iDmg ("perdeu-se no x87"); ler o asm.
- [ ] CPlayerMelee/CBasePlayer: constantes de comparações x87 listadas em docs/VERIFICAR.md.
- [ ] CBasePlayer::Spawn — [?] restantes (ver comentários em player_spawn.cpp).

## 5. Outliers do tools/size_ratio.py (podem esconder código faltando)
- [ ] CBasePlatTrain::Precache, CBaseToggle::AxisDir, LinearMoveDone, EntityFlagsSet, BufferRewind, FCanCheckAttacks.

## 6. Já conferidos e fechados nesta triagem (não repetir)
ShootBigBang/ShootFinishingBuster, CEnvModel::Lift/RotateThink, CFuncTrackChange::HitBottom/HitTop, CLightning::StrikeThink, CFingerLaser::Primary/SecondaryAttack (fluxo), CChatClass::LetBotTaunt/LetBotWhine, CBotManager::CreateBot/CreateSuperBot, GetNearest/FurthestCollision, CBasePlayer::Killed, CMessage::Use/CBaseButton::TakeDamage/CBasePlayer::PlayerUse (sons).
