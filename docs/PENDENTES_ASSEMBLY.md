# Pendentes que exigem leitura do assembly (30/11/2026)

O decompilado não basta para estes itens. Método: `tools/annotate_asm.py <ini> <fim>` (endereços do `nm`, sem 0x) e `objdump -d -M intel`; comparar com nosso código e marcar [OK] / corrigir.

## 1. Switches por tabela de saltos (decompilado só mostra `goto *`)
- [~] CBaseMonster::StartTask (0x112a90, 5573 bytes) — tabela em 0x112ad0 lida com tools/jumptable.py (30/11): 89 tasks (mesmo enum do SDK, nenhuma task nova do ESF); as 11 tasks sem tratamento (GET_PATH_TO_LEADER, CROUCH, STAND, GUARD, STEP_*, DODGE_*, FIND_LATERAL_COVER_FROM_ENEMY) são exatamente as que nosso switch não trata; agrupamento de casos idêntico. Conferência por chamadas (30/11): lista de chamadas de cada caso (original via asm, nosso via fonte) bate; conferidos em detalhe no asm: DIE (GetDeathActivity virtual +0x1cc, deadflag=1, sem TaskComplete), SOUND_* (virtuais +0x1e8/+0x1e4/+0x1ec/+0x1f0, depois TaskComplete), STOP_MOVING (GetStoppedActivity virtual +0x130), TURN_*/FACE_IDEAL. Também conferidos no asm (30/11): STRAFE_PATH (m_Route[0]=+0x194, v_right, dot>0 → ACT 12 STRAFE_RIGHT senão 11), MOVE_TO_TARGET_RANGE, WALK/RUN_TO_TARGET (ACT 3/4, MoveToTarget(act, 2.0), TaskComplete inline). GET_PATH_TO_ENEMY_LKP/ENEMY/ENEMY_CORPSE/SPOT conferidos (m_vecEnemyLKP +0x250, m_vecMoveGoal +0x220, MF_TO_LOCATION 0x40, MF_TO_ENEMY 2, BuildNearestRoute virtual +0x18c, recuo do corpse 64). FIND_*COVER* conferidos (FindCover virtual +0x190, CoverRadius +0x198, PBestSound +0x1b4; ordem min/max de distância; m_flMoveWaitFinished = time + flData; FindLateralCover não virtual). WAIT_FOR_SCRIPT (m_pCine +0x2a4, m_iszIdle +0x2a8, m_iszPlay +0x2ac, StartSequence virtual +0x1fc), PLAY_SCRIPT, ENABLE_SCRIPT, PLANT_ON_SCRIPT, FACE_SCRIPT, SUGGEST_STATE, SET/CLEAR_FAIL_SCHEDULE e o default ("No StartTask entry for %d") também conferidos. FALTA só: casos pequenos sem chamadas (REMEMBER/FORGET/STORE_LASTPOSITION/FACE_*/WAIT_RANDOM/SET_ACTIVITY/PLAY_SEQUENCE...) — conferir constantes se der tempo; o resto do StartTask está fechado.
- [x] CBaseMonster::RunTask (0x112120) — corpo de todos os casos conferido no asm (30/11). Única divergência real: MOVE_TO_TARGET_RANGE usa Length() 3D (não Length2D do SDK) — CORRIGIDO em AI_BaseNPC_Schedule.cpp. Resto igual: yaw_speed +0xb0, ChangeYaw virtual +0xf8, m_flWaitFinished +0x16c, constantes 0.5/190/270/255, DIE (deadflag 2, SetSize ±4, ShouldFadeOnDeath virtual +0xf4, InsertSound(8,origin,384,30)), NOTURN com m_Activity=0, WAIT_FOR_SCRIPT (m_iDelay +0x2c4, m_startTime +0x2c8), WAIT_INDEFINITE cai no default.
- [x] CTalkMonster::StartTask (0x124cd0) e RunTask (0x125170) — conferidos no asm (30/11), idênticos ao SDK. Tabelas: StartTask ids 78..104 (78=PLAY_SCRIPT zera m_hTalkTarget e delega à base; talk tasks 91..104), RunTask ids 89..104. Constantes lidas no binário: yaw_speed 60, 180/360/45, RANDOM_FLOAT(2.8,3.2) e (2,2.5), VOL 1.0 / ATTN 0.8, TLK_STARE_DIST 128, FlYawDiff<10; offsets m_hTalkTarget +0x310, m_szGrp[TLK_STOP] +0x2cc / [TLK_NOSHOOT] +0x2d0, m_nSpeak +0x2ac, m_vecLastPosition +0x238.
  Como fazer: ler a tabela de saltos em .rodata (relocs R_386_32 / offsets relativos à GOT, base 0x213adc), listar o alvo de cada caso e comparar com o switch do SDK; casos acima do último task do SDK 2.3 são específicos do ESF.

## 2. Falta conferir EMIT_SOUND_DYN
- [x] CBaseMonster::Killed — conferido (30/11): som "common/null.wav" canal 1 (CHAN_WEAPON), vol 1.0, atten 0.8; idêntico ao SDK; nosso EMIT_SOUND chama EMIT_SOUND_DYN. Fechado.

## 3. Funções do SDK que o compare marcou como divergentes sem explicação de inline (conferir no asm se algo escapou)
- [x] CBaseMonster::Move — conferido (30/11) contra o decompilado inteiro: mesmas ramificações, constantes (200, 3.0, 0.2, 0.1), slots virtuais (ChangeYaw, CheckLocalMove, Stop, FTriangulate, ShouldAdvanceRoute, MoveExecute) e memória MOVE_FAILED; diferenças só de inline. Fechado.
- [x] CGameCounter::Use — conferido no asm (30/11): tabela de saltos OFF→-1, ON→+1, SET→(int)value, TOGGLE→+1; depois HitLimit/UseTargets(TOGGLE)/Remove/Reset como no SDK. Fechado.
- [ ] CBeam::BeamInit, CLightning::BeamUpdateVars (setters inline no original; conferir valores/ordem)
- [x] CBotManager::CreateBotPersonalities (0x1728e0) e CreateSuperbotSettings (0x140120) — conferidos contra o decompilado (30/11): mesma normalização de linha (tab→espaço, espaços repetidos colapsados, CR/LF), mesmas chaves na mesma ordem, faixas (percent 0..100, default_personality 0..8, ki_gain -1..1000, health_gain -1..250, powerlevel 650000..99999999, transparency -1 ou 1..255, laser 0..100), offsets (+3408+60*idx+2*k, sbot +4292 em blocos de 16) e fallback aleatório. Única diferença: nosso fgets limita a linha a 255 bytes (o original não tem limite, buffer overflow).
- [ ] CChangeLevel::ChangeList (construtor de CSaveRestoreBuffer no original)
- [x] CVoiceGameMgr::ClientCommand (0x18c2b0) — conferido (30/11): mesmas mensagens/ramos (vban com limite de 1 DWORD, VModEnable, índice inválido), strcasecmp, sscanf "%x"; igual ao SDK.
- [x] UTIL_HudMessage (0x132590) — conferido no asm (30/11): IsNetClient (virtual +0xa4), MSG_ONE/SVC_TEMPENTITY(23), TE_TEXTMESSAGE(29), FixedSigned16(x/y, 8192), FixedUnsigned16(…, 256) na ordem fadein/fadeout/hold, fxTime só com effect==2, mensagem truncada em 511; igual ao SDK (FixedSigned16/Unsigned16 são funções reais no original, inline aqui).
- [ ] AngleMatrix/AngleVectors/AngleIMatrix/AngleVectorsTranspose, CBaseAnimating::SetSequenceBox (original chama cos/sin; nós usamos sincos/builtin?) — só checar se há diferença numérica.

## 4. Valores perdidos no x87 (marcados [?] no código)
- [ ] CFingerLaser::SecondaryAttack — fator de potência em iDmg ("perdeu-se no x87"); ler o asm.
- [ ] CPlayerMelee/CBasePlayer: constantes de comparações x87 listadas em docs/VERIFICAR.md.
- [ ] CBasePlayer::Spawn — [?] restantes (ver comentários em player_spawn.cpp).

## 5. Outliers do tools/size_ratio.py (podem esconder código faltando)
- [ ] CBasePlatTrain::Precache, CBaseToggle::AxisDir, LinearMoveDone, EntityFlagsSet, BufferRewind, FCanCheckAttacks.

## 6. Já conferidos e fechados nesta triagem (não repetir)
ShootBigBang/ShootFinishingBuster, CEnvModel::Lift/RotateThink, CFuncTrackChange::HitBottom/HitTop, CLightning::StrikeThink, CFingerLaser::Primary/SecondaryAttack (fluxo), CChatClass::LetBotTaunt/LetBotWhine, CBotManager::CreateBot/CreateSuperBot, GetNearest/FurthestCollision, CBasePlayer::Killed, CMessage::Use/CBaseButton::TakeDamage/CBasePlayer::PlayerUse (sons).
