# Pendentes que exigem leitura do assembly (30/11/2026)

O decompilado não basta para estes itens. Método: `tools/annotate_asm.py <ini> <fim>` (endereços do `nm`, sem 0x) e `objdump -d -M intel`; comparar com nosso código e marcar [OK] / corrigir.

## 1. Switches por tabela de saltos (decompilado só mostra `goto *`)
- [x] CBaseMonster::StartTask (0x112a90, 5573 bytes) — tabela em 0x112ad0 lida com tools/jumptable.py (30/11): 89 tasks (mesmo enum do SDK, nenhuma task nova do ESF); as 11 tasks sem tratamento (GET_PATH_TO_LEADER, CROUCH, STAND, GUARD, STEP_*, DODGE_*, FIND_LATERAL_COVER_FROM_ENEMY) são exatamente as que nosso switch não trata; agrupamento de casos idêntico. Conferência por chamadas (30/11): lista de chamadas de cada caso (original via asm, nosso via fonte) bate; conferidos em detalhe no asm: DIE (GetDeathActivity virtual +0x1cc, deadflag=1, sem TaskComplete), SOUND_* (virtuais +0x1e8/+0x1e4/+0x1ec/+0x1f0, depois TaskComplete), STOP_MOVING (GetStoppedActivity virtual +0x130), TURN_*/FACE_IDEAL. Também conferidos no asm (30/11): STRAFE_PATH (m_Route[0]=+0x194, v_right, dot>0 → ACT 12 STRAFE_RIGHT senão 11), MOVE_TO_TARGET_RANGE, WALK/RUN_TO_TARGET (ACT 3/4, MoveToTarget(act, 2.0), TaskComplete inline). GET_PATH_TO_ENEMY_LKP/ENEMY/ENEMY_CORPSE/SPOT conferidos (m_vecEnemyLKP +0x250, m_vecMoveGoal +0x220, MF_TO_LOCATION 0x40, MF_TO_ENEMY 2, BuildNearestRoute virtual +0x18c, recuo do corpse 64). FIND_*COVER* conferidos (FindCover virtual +0x190, CoverRadius +0x198, PBestSound +0x1b4; ordem min/max de distância; m_flMoveWaitFinished = time + flData; FindLateralCover não virtual). WAIT_FOR_SCRIPT (m_pCine +0x2a4, m_iszIdle +0x2a8, m_iszPlay +0x2ac, StartSequence virtual +0x1fc), PLAY_SCRIPT, ENABLE_SCRIPT, PLANT_ON_SCRIPT, FACE_SCRIPT, SUGGEST_STATE, SET/CLEAR_FAIL_SCHEDULE e o default ("No StartTask entry for %d") também conferidos. Casos pequenos conferidos no asm (1/12): TURN_LEFT/RIGHT, REMEMBER/FORGET, FIND_HINTNODE, STORE/CLEAR_LASTPOSITION, CLEAR_HINTNODE, SET_ACTIVITY, SUGGEST_STATE, WAIT (m_flWaitFinished = time + data), WAIT_RANDOM (RANDOM_FLOAT(0.1, data)), WAIT_PVS (nada), ataques melee/range/reload/special (ACT 0x1c..0x20, 0x3c, 0x3d), FACE_* (HINTNODE/LASTPOSITION/TARGET/ENEMY/IDEAL/ROUTE). StartTask FECHADO.
- [x] CBaseMonster::RunTask (0x112120) — corpo de todos os casos conferido no asm (30/11). Única divergência real: MOVE_TO_TARGET_RANGE usa Length() 3D (não Length2D do SDK) — CORRIGIDO em AI_BaseNPC_Schedule.cpp. Resto igual: yaw_speed +0xb0, ChangeYaw virtual +0xf8, m_flWaitFinished +0x16c, constantes 0.5/190/270/255, DIE (deadflag 2, SetSize ±4, ShouldFadeOnDeath virtual +0xf4, InsertSound(8,origin,384,30)), NOTURN com m_Activity=0, WAIT_FOR_SCRIPT (m_iDelay +0x2c4, m_startTime +0x2c8), WAIT_INDEFINITE cai no default.
- [x] CTalkMonster::StartTask (0x124cd0) e RunTask (0x125170) — conferidos no asm (30/11), idênticos ao SDK. Tabelas: StartTask ids 78..104 (78=PLAY_SCRIPT zera m_hTalkTarget e delega à base; talk tasks 91..104), RunTask ids 89..104. Constantes lidas no binário: yaw_speed 60, 180/360/45, RANDOM_FLOAT(2.8,3.2) e (2,2.5), VOL 1.0 / ATTN 0.8, TLK_STARE_DIST 128, FlYawDiff<10; offsets m_hTalkTarget +0x310, m_szGrp[TLK_STOP] +0x2cc / [TLK_NOSHOOT] +0x2d0, m_nSpeak +0x2ac, m_vecLastPosition +0x238.
  Como fazer: ler a tabela de saltos em .rodata (relocs R_386_32 / offsets relativos à GOT, base 0x213adc), listar o alvo de cada caso e comparar com o switch do SDK; casos acima do último task do SDK 2.3 são específicos do ESF.

## 2. Falta conferir EMIT_SOUND_DYN
- [x] CBaseMonster::Killed — conferido (30/11): som "common/null.wav" canal 1 (CHAN_WEAPON), vol 1.0, atten 0.8; idêntico ao SDK; nosso EMIT_SOUND chama EMIT_SOUND_DYN. Fechado.

## 3. Funções do SDK que o compare marcou como divergentes sem explicação de inline (conferir no asm se algo escapou)
- [x] CBaseMonster::Move — conferido (30/11) contra o decompilado inteiro: mesmas ramificações, constantes (200, 3.0, 0.2, 0.1), slots virtuais (ChangeYaw, CheckLocalMove, Stop, FTriangulate, ShouldAdvanceRoute, MoveExecute) e memória MOVE_FAILED; diferenças só de inline. Fechado.
- [x] CGameCounter::Use — conferido no asm (30/11): tabela de saltos OFF→-1, ON→+1, SET→(int)value, TOGGLE→+1; depois HitLimit/UseTargets(TOGGLE)/Remove/Reset como no SDK. Fechado.
- [x] CBeam::BeamInit, CLightning::BeamUpdateVars (setters inline no original; conferir valores/ordem) — conferido 1/12: ordem, offsets e lógica do swap batem com o asm (0xafc90, 0xb2470)
- [x] CBotManager::CreateBotPersonalities (0x1728e0) e CreateSuperbotSettings (0x140120) — conferidos contra o decompilado (30/11): mesma normalização de linha (tab→espaço, espaços repetidos colapsados, CR/LF), mesmas chaves na mesma ordem, faixas (percent 0..100, default_personality 0..8, ki_gain -1..1000, health_gain -1..250, powerlevel 650000..99999999, transparency -1 ou 1..255, laser 0..100), offsets (+3408+60*idx+2*k, sbot +4292 em blocos de 16) e fallback aleatório. Única diferença: nosso fgets limita a linha a 255 bytes (o original não tem limite, buffer overflow).
- [x] CChangeLevel::ChangeList (construtor de CSaveRestoreBuffer no original) — conferido 1/12 (0x12dfd0): fluxo, limite 512, offsets de LEVELLIST e flags batem com o SDK
- [x] CVoiceGameMgr::ClientCommand (0x18c2b0) — conferido (30/11): mesmas mensagens/ramos (vban com limite de 1 DWORD, VModEnable, índice inválido), strcasecmp, sscanf "%x"; igual ao SDK.
- [x] UTIL_HudMessage (0x132590) — conferido no asm (30/11): IsNetClient (virtual +0xa4), MSG_ONE/SVC_TEMPENTITY(23), TE_TEXTMESSAGE(29), FixedSigned16(x/y, 8192), FixedUnsigned16(…, 256) na ordem fadein/fadeout/hold, fxTime só com effect==2, mensagem truncada em 511; igual ao SDK (FixedSigned16/Unsigned16 são funções reais no original, inline aqui).
- [x] AngleVectors/AngleMatrix/AngleIMatrix (ordem yaw/pitch/roll, constante double pi/180, layout da matriz) e CBaseAnimating::SetSequenceBox (constantes 9999/-9999, ordem cos/sin) conferidos no asm 1/12: iguais. AngleVectorsTranspose não conferido item a item.

## 4. Valores perdidos no x87 (marcados [?] no código)
- [x] CFingerLaser::SecondaryAttack (0xbe010) — conferido no asm (30/11): iDmg = (int)(GetPowerRatio() * 15.0f * f); f = 1.0, 0.0 se o alvo é jogador em estado 3/4/5 (+0x3e4), 0.5 em outro estado != 0; RadiusDamage(iDmg, iDmg*2, 0, 0x800000); explosão MSG_ALL com (int)(iDmg*2.5), byte 3; próximo ataque = WeaponTimeBase + 0.3. Só mudou 15.0 → 15.0f.
- [ ] CPlayerMelee/CBasePlayer: constantes de comparações x87 listadas em docs/VERIFICAR.md.
- [x] CBasePlayer::Spawn — único [?] (pev+0x214) = pev->fov, confirmado por offsetof no SDK e no asm (0xfaff4) em 1/12.

## 5. Outliers do tools/size_ratio.py (podem esconder código faltando)
- [x] Outliers conferidos 1/12: AxisDir, AngularMoveDone, EntityFlagsSet, BufferRewind, FCanCheckAttacks, CBasePlatTrain::Precache (13 sons de movimento + 8 de parada, ordem e strings idênticas) = OK. LinearMoveDone CORRIGIDO (original sem teste de erro/retry do SDK posterior).

## 6. Já conferidos e fechados nesta triagem (não repetir)
ShootBigBang/ShootFinishingBuster, CEnvModel::Lift/RotateThink, CFuncTrackChange::HitBottom/HitTop, CLightning::StrikeThink, CFingerLaser::Primary/SecondaryAttack (fluxo), CChatClass::LetBotTaunt/LetBotWhine, CBotManager::CreateBot/CreateSuperBot, GetNearest/FurthestCollision, CBasePlayer::Killed, CMessage::Use/CBaseButton::TakeDamage/CBasePlayer::PlayerUse (sons).

## 7. Varredura float vs int (1/12)
- [x] Campos de jogador (+0x318,31c,724,72c,734,73c,774,988,3a4) corrigidos para float.
- [x] Varredura por classe (script ad hoc: fstp/fld em offsets de campos tipados int) em CBot, CBotManager, CPlayerMelee, CRock, CMagicAttack, CTelekinesis: sem divergências (os campos já usam float/acessores tipados; src/headers/*.h são referência gerada e desatualizada, não compilada).
- [ ] Não varridos: classes SDK (monstros/armas) cujos campos têm nome do SDK — risco baixo.

## 8. CPlayerMelee — comparações/constantes x87 (2/12)
- [x] Corrigidos lendo o asm: CanEXECombo (divisão INTEIRA), GetCurrentAnim (`end <= time`), HoldDirection (`stun < total`), CanSwitch (sem +12), HandlePrepunchAttack (clamp do stun total < 0 que faltava).
- [x] Conferidos OK: LetGoDirection, GetDmgPerPunch (2.0/0.5/1.2/5.0 e limites 1..5).
- [ ] Ainda com `[?]` em playermelee.cpp: linhas de vtables/HUD/Model_* (argumentos extras perdidos no decompilado), f_0d0/f_0d4 (nomes), DMG 0x2000000, UTIL_VecToAngles em MeleeStruggle, GetKiEfficiency (+0x40), PredictBlockRatio (sobrecarga), iBest (lixo).

## 9. Pendências gerais (registradas 2/12; não repetir no chat)
- [ ] AngleVectorsTranspose; PM_MakeJump / PM_PlayerSwoopMove (asm completo); ramos mortos de SenseSurrounding*; InitSkillDate (campos sem padrão).
- [ ] Constantes/comparações x87 de CBasePlayer; demais funções de CPlayerMelee (decompilado errou sentido de comparações com frequência).
- [ ] Varredura float vs int nas classes do SDK; salvar o script em tools/.
- [ ] Funções "SDK idênticas" podem ter acréscimos do SDK 2.3 ausentes no original (ESF usa SDK 2.0) — como LinearMoveDone.
- [ ] Build completa não rodada desde 1/12; .so não testado em servidor; bytes diferem (GCC 2.95 x g++ moderno).
- [ ] Compatibilidade glibc: __isoc23_* exigem glibc >= 2.38.
- [ ] Listas "ausentes" (718) e "extras" (505) do compare.
- [x] proximos-passos.md do Project atualizado (2/12).
- [ ] CPlayerMelee::EmitDamage: só conferido até o cálculo de dano e condições de saída (fim: direção do arremesso/StartToss não conferido).
- [x] 2/12: constantes (tools/constseq.py <símbolo>) conferidas em PushAwayOtherPlayers, MakeCreater, StopMelee, HandlePrepunchDefend, HandleGrabAttack/Defend (0.333333 é double no binário), LandRecoverDash, HandleWallStick, HandleRoll, EmitComboDamage: todas presentes no código. Sentido das comparações dessas funções NÃO conferido uma a uma (só GrabAttack/Defend).
- [x] 2/12: sentido das comparações (novo tools/cmpseq.py <símbolo>) conferido em HandleExeAttack, DeaccelerateToss, HandleWallStick, UpdateStruggleBar, ManageInvulnerability, EmitComboDamage, CanThrow, HandleRoll, HoldDirection, GetCurrentAnim, CanEXECombo, LetGoDirection, GetDmgPerPunch, GetPowerRatio.
- [x] ManageStruggleArrows, CheckStruggleArrows, SetPowerhitAnim conferidos (2/12).
- [x] Sentido das comparações conferido (tools/cmpseq.py) em 2/12: CBasePlayer::StartAscend, PreThink, WaterMove, TakeDamage, PostThink, PlayerDeathThink (corrigido: campo 0x14c é float), GetLowerBodyAnimation, GetUpperBodyAnimation, CSwoop::ManageSwoop, CBasePlayer::Swoop, CheckForObsticales (0.8/0.7 double), HandleGrabAttack, PushAwayOtherPlayers, UseKi, Jump, GetAuraDirection, UpdateOldPositions, Teleport (0.2 double), UpdatePlayerSound, CBot::BotChangeYaw/BotChangePitch/BotApproachAngle (simulado a mão), SenseSurroundingPlayers (limiares e multiplicadores), BotThink, BotSense, CBaseMonster::ChangeYaw, CNormalMovementTask::CheckFOV, SenseSurroundingAttacks, CBot::HeadToWaypoint, CBaseEntity::IsInWorld, CFuncRotating::SpinDown, CBotManager::BotFillThink, CNormalMovementTask::BotTurnAtWall, CSwoopTask::TaskThink, CCombatTask::TaskThink, CDrainEntsTask::TaskThink, CKickEnemyTask::TaskThink, CBeamJumpTask::TaskThink, CCombatTask::PrepareAttack, CBot::CheckForHuntEnemy, CBot::ChargeMeleeCombo, CBot::AvoidAttacksWhileSwoop, CNormalMovementTask::TaskThink, CBot::BotAim, CMagicAttack::SwatAway, CKiAttack::ShootCurvedKiAttack, CKiAttack::CurveThink, CChargeAttackTask::TaskThink, CShootScatterShotsTask::TaskThink, CFinishMeleeTask::TaskThink, CBlockTask::TaskThink, CSwoopTask::TaskThink, CLookAroundTask::TaskThink, CBot::BotCombatMovement, CBot::HeadToWaypoint, CPowerStruggleTask::TaskThink, CShootNonChargebleTask::TaskThink, CShootLaser1Task::TaskThink, CDrainEntsTask::DrainPlayer, CAbsorbHealthTask::ShootAbsorbHealthBeams, CControlFriezaDiscTask::TaskThink, CNormalJumpTask::TaskThink, CBot::FindWaypoint, CBot::CheckBotMiscThings, CBot::ManageEnemyList, CFinishMeleeTask::CheckObstacleToThrowAt, CFuncTrackTrain::OnControls, CControlBeamTask::TaskThink (corrigido: liberar o raio tambem encerra a tarefa), CKameTorpTask::TaskThink, CShootCandyTask::TaskThink, CHuntEnemyTask::TaskThink (dois acumuladores identicos = um so), LandRecoverDash/StartToss/StopMelee (sem compares de valor).
- [ ] Sentido das comparações ainda NÃO conferido (rodar tools/cmpseq.py): demais funções de CPlayerMelee/CBasePlayer.
- [x] 2/12: HandlePrepunchDefend corrigido (2º VecToAngles sobre a normal com z invertido → Anglefix); demais call-sites de UTIL_Model_MeleeStruggle_Anglefix conferidos (PrePunch, Charged, Struggle, Burst, KnockPreStruggle, WinStruggle). Sem conferir o vetor exato passado em Burst/KnockPre/PrePunch (edi) além de coerência.

- [x] Varredura float vs double (2/12): tools/dblsweep.py achou 32 literais float que o binario usa como double (QWORD) e foram convertidos. tools/fltsweep.py (inverso) so devolve ruido (literais double passados a parametros float, equivalentes).
- TraceHull: o original usa hull 1 (human_hull) em todos os pontos do ESF; o codigo usava head_hull (=3 no SDK). Corrigido em 8 arquivos; BotCombatMovement tambem passa dont_ignore_monsters (asm 0x17146e).
- BotAim/BotChange{Pitch,Yaw}: RESOLVIDO — retornam |atual-alvo| (st0 residual, asm 0x170492); +0xc28/+0xc2c guardam esse erro e HeadToWaypoint compara com 15.
- CLookAroundTask::TaskThink: o original soma 2*(local nao inicializado ebp-0x84) ao proximo instante (+0x4c); omitido (lixo de pilha, valor imprevisivel).
- TraceLine: WaypointFindNearest/WaypointFindReachable passam o flag igmon em variavel (nao imediato) no asm; conferir o valor real.

- [OK] strcheck/funcstrings: AddAllAttacks de todas as classes conferido; CSSJGoku sem weapon_spiritbomb; CMagicAttack::Spawn globalname = "magic_attack"; StrangleThink sem ALERT (string inexistente no asm).

- [OK] DefaultDeploy: o original tem 2 overloads. As 17 armas ESF chamam DefaultDeploy(char*) (0x138b10: CanDeploy, strcpy em player+0x9ac, nextattack +0.5, idle +1.0). O de 4 args (0x138bc0, ESF) não tem chamador no mod; falta conferir seu corpo contra o SDK (SendWeaponAnim virtual) -- ver sdk/weapons.cpp.
- DefaultDeploy 4 args (0x138bc0): diferenças do SDK -- SendWeaponAnim é virtual (vtable +0x13c) e não há `m_flLastFireTime = 0`; sem chamador no mod, só afeta fidelidade de sdk/weapons.cpp.
- [OK] GetWallJumpAnim (2 overloads): strings e limiar 0.8 conferidos com funcstrings/constseq.
- [OK] CBasePlayer::TakeDamage: seq. de constantes (0.75,0.5,0.25,255,2.333,1.167,3.5,8,4,12,75,250,50,-2) confere com constseq.
- [CORRIGIDO] TakeDamage: máscara de dano era ~(DMG_FALL-1) (0xffffffe0); o asm testa 0xffffc000 (DMG_TIMEBASED).
- [OK] CBasePlayer::PreThink: sequência de constantes (10,0.2,1000,3.5,70,20,5,0.0001,900,32,4,30) e flag 0x4000000 conferidas.
- [OK] CBasePlayer::Killed: constantes 10/300/-40/255/0.1 e classe 14 conferidas; PostThink: 350/2000/0.8/64/0.2.
- [OK] CHalfLifeMultiplay::PlayerSpawn conferido (fluxo, 0.1, slots +0xc/+0x10/+0x14 do personagem, f_750=-1).
- [CORRIGIDO] InitHUD: FIND_ENTITY_BY_STRING("classname","fog") é chamado antes do MESSAGE_BEGIN(gmsgFog) (antes estava depois).
- [OK] CHalfLifeMultiplay::Think: ramo de intermissão (mp_chattime 1/120, +0x48/+0x4c, 120.0) e constantes 60/120 conferidos.
- [CORRIGIDO] CHalfLifeTeamplay::Think / ClientCommand: teste de bot usava leitura crua de int em +0 (o vptr); o asm chama a vfunc +0xa4 (IsNetClient). Think do Teamplay conferido (0.75, 60, +0x90 maxClients, team==2, 'Good').
- [CORRIGIDO] ScoreInfo (Multiplay::InitHUD loop, Teamplay::ChangePlayerTeam): 4º short é pev->playerclass (+0x20c), não pev->team (+0x1ac). ChangePlayerTeam do Teamplay conferido.
- [OK] CHalfLifeTeamplay::InitHUD e ClientCommand (jointeam) conferidos: switch 1=Good, 2=Evil, 5=WeakestTeam, limite 10 s (+0x79c, double 10.0), bot usa short +0x1060. Pendente: nome do método na vtable +0x114 (3 args).
- [OK] IsValidFile (fopen "r") e FileIsOlder (sempre TRUE) conferidos com o asm.
- [OK] CShootLaser1Task::ManageEnemies: args de UTIL_IsValidPlayer (pushw) e RANDOM_FLOAT(+0x30,+0x34) conferidos.
- [CORRIGIDO] candy.cpp: a vítima/Buu usava flags |= 16 (FL_FLY?) mas o asm mexe no byte +0x1a5 bit 0x10 = FL_FROZEN (0x1000): WaitToBecomeCandy, ReleaseCandy, BecomeCandy. BecomeCandy: +0x118 |= 0x80 conferido.
- [OK] CCandyAttack::PrimaryAttack: constantes (500, 6, 0.5/0.25, 0x100000) e estados 3/4/5 conferidos; GetGunPosition vtable +0x1e0.
- [OK] SetAnimation(6) do arremesso de feijão (CSensuBean::SecondaryAttack 0x117af3).
- [OK] CShenlong::WishGrantThink: pulso de alpha (±60, 255, <0 reseta, +0.2 s) conferido.
- [OK] Varredura de movetype (pev+0x108): todos os stores imediatos do asm (2,3,4,5,12,13,14,15; 11 só em StartSwoop) têm correspondente no fonte; Explode/BlockStruggleThink/StopBlock usam 14/WALK conforme m_fFlying.
- [OK] UTIL_Model_Connect (5 chamadores em CPlayerMelee): tipos 9/11/9/11/11 e ordem (atacante,defensor) conferidos.
- [CORRIGIDO] HandlePrepunchAttack: MeleeText(iText,iArg) = (0,1) no 1º soco e (1,contador) nos seguintes (antes: (contador, 0/1) invertido). MakeCreater decal 36 conferido.
- [OK] MeleeText: todos os 26 call-sites do asm conferidos (HandlePrepunch corrigido; Swoop 15/16, EmitDamage 10/11/4, EmitComboDamage 3, SetupCombo 2, Struggle 12-16, Knock 17 batem).
- [OK] PredictBlockRatio: overload por chamador conferido (Retaliate usa exe; CheckStruggleArrows usa move,move).
- [CORRIGIDO] CheckStruggleArrows: empate esgotado chama StopMelee() (= StopMelee(1)), não StopMelee(0). Overloads/args de StopMelee conferidos em todos os chamadores.
- [OK] CBasePlayer::Swoop (player_swoop_hit.cpp): ramos de choque (struggle 9 / knock 12 / Blowback), caminho normal (SetMode 1, vecDir em +0x490, UseKi 35, Powerhit) conferidos com o asm. tools/callargs.py lista os push imediatos por chamada.
- [OK] CBasePlayer::Swoop variantes A (+0x400!=0) e B conferidas linha a linha: clash A = (tempo>min && !fim) / B = (tempo>min || fim); 'inimigo chega primeiro' A (&&) / B (||); A vai direto a BlowbackStruggle; ordem attack2/UseKi/0x380 em A e B; ramo B com 0x490/SetMode(1).
- [OK] UseKi: todas as 47 chamadas com imediato conferidas (asm vs fonte): custos idênticos (15/50/150/200/20/35/16/2/1/5/100/60/150/75/8/40/110/3/5...).
- [OK] SetAnimation: valores por arma (5=mão A, 6=mão B, 10 strangle, 9 swat, jump 2/3) conferidos entre asm e fonte (CKiBlast/Renzoku/KameTorpedo/FingerLaser/Dragonball/SpiritBomb etc.).
- [OK] EMIT_SOUND_DYN: contagens e pitch imediato por (classe,método) conferidos onde há fonte direto; os demais usam EmitClassSound/inlines.
- [OK] StopAniTrigger: 9 chamadas (ChargedAttack Holster/PrimaryAttack, FriezaDisc, KiBlast/ScatterShot Holster) conferidas.
- [OK] DrawChargeBar: 16 chamadas conferidas; SpiritBomb Primary = 100*c/90 (=c*10/9), Secondary = 100*c/45 (=c*20/9) pelo magic number 0xb60b60b7.
- Ferramenta tools/intsweep.py (triagem de imediatos inteiros do asm ausentes no fonte, por função): muito ruído (offsets de byte, flags); usar com filtro por classe (ex.: python3 tools/intsweep.py CAura).
- [OK] intsweep: CBigBangAttack::ShootBigBang (movetype 5, +0x2d0=6, clamp 9999, MSG_ALL=2) confere com ShootBallAttack em bigbang.cpp.
- [OK] intsweep: CAura::Create (renderfx 19, rendermode 2, movetype 12, +0x2a8, +0x508 swoop, canal 3) confere com aura.cpp.
- [CORRIGIDO] CFinalFlash::InitChargeSprite faltava rendermode=5 e renderfx=19 no sprite; EnableChargeSprite faltava renderfx=19 no jogador (asm bd5c0/bd760).
- [OK] intsweep: CGallitGun/CGenericBeam/CDeathBall::InitChargeSprite conferem com asm.
- [OK] intsweep: CKamehameha/CMasenko/CMouthblast::InitChargeSprite conferem (body 1/f_1f8, scale 0.1, framerate 10).
- [CORRIGIDO] CKameTorpedoAttack::DropTorpedo: origem = origem + v_forward*raio (havia '*0'); owner setado antes do classname (asm c9cd3/c9c56).
- [OK] intsweep: CKameTorpedoAttack::ChaseThink (0.6/0.4, team/teamplay, sem break) confere com asm.
- [CORRIGIDO] CKameTorpTask::ReactOnDanger: +0x38 e short (mov WORD no asm 1793ea/179407), nao int.
- [CORRIGIDO] CLookAroundTask: +0x48 e short (inc WORD) e +0x4c float; fonte usava int (asm 184016/1842a2). CKameTorpTask +0x2c/+0x1c int confere.
- [OK] tools/taskwidth.py: larguras TASKF(tipo,off) de todas as funcoes de task do bot conferem com o asm (so CLookAroundTask divergia, corrigido).
- [OK] intsweep: CKiAttack::ShootKiAttack confere (movetype 5, solid 1, 9999, 8.0/25.0/0.25, tipo 2, 70); owner movido p/ depois dos angles (asm cbe47).
- [OK] intsweep: CMagicAttack::Spawn, CPlayerBag (Spawn/Touch/CreateBag) conferem com asm.
- [OK] intsweep: CKiAttack::DrawExplosionFX (offsets 0x4c4, 0x590/0x594, 0x6a4) confere.
- [OK] intsweep: InitChargeSprite de PowerBeam/SpecialBeamCannon/SpiritBomb conferem.
- [CORRIGIDO] CSpiritBombAttack::CreateSpiritBomb faltava pev->dmg=0 (asm 1207c2). owner reposicionado conforme asm em CreateSpiritBomb/ShootSpiritBomb/CRock::CreateRock/ShootScatterShotAttack (antes marcado [?] nao visivel).
- [OK] intsweep: ShootScatterBeam/ShootScatterSplit conferem (ordem e imediatos). tools/asmops.sh criado.
- [CORRIGIDO] CShieldAtk::ShootShield gravava pev->fuser2 (+0x258); asm 0x1188f3 grava +0x144 = scale. CShield::CreateShield confere.
- [CORRIGIDO] SetupVisibility testava pev->iuser1; asm a1d0b usa +0x248 = iuser2. Demais usos de iuser1/iuser2 (espectador, ClientCommand, gamerules, updateclient) conferem com o asm.
- [CORRIGIDO] CBasePlayer::PreThink (regen de ki parado) testava f_364; asm f925f usa +0x360 (f_360, declarado em esf_extras.h). StartAscend testava f_34c; asm f1072 usa +0x350. tools/fieldsweep.py lista campos f_XXX do fonte ausentes no asm da funcao (ruidoso em funcoes de 1 linha).
- [CORRIGIDO] CDeathBall::GetItemInfo (faltava pszName e m_iId=17; havia linha f_1e0 espuria) e CSpecialBeamCannon::GetItemInfo (faltava pszName). tools/iteminfo.py compara ItemInfo de todas as armas: demais conferem.
- [CORRIGIDO] CControlledBeam::StartBeamJump chamava UTIL_Model_FixAngles(int) sem angulos; asm a7926 usa overload (int, Vector) com ang. Overloads de UTIL_Model_FixAngles/MeleeStruggle/Anglefix/Grab conferidos em todos os chamadores.
- [CORRIGIDO] CPlayerMelee: TakeDamage com bitsDamageType 0x400000 (asm push 0x400000) em Powerhit, InflictWallhitDmg e StartKnockPreStruggle; fonte passava 0.
- [CORRIGIDO] CPlayerMelee::EmitExplosionRocks: MESSAGE_BEGIN(MSG_PVS, SVC_TEMPENTITY, NULL, NULL) (asm 10bf6e push 0,0), fonte passava vecPos.
- [CORRIGIDO] CPlayerMelee::StartToss: contador f_000 usa o valor ANTES de StopThrow(1) (asm 1012f8 guarda em esi). Vtable +0x158/+0x104/+0xfc, +0xb0 e resto de StartToss conferidos.
- [OK] CPlayerMelee::StopThrow(int) e StartLay conferidos linha a linha com o asm (102f60 / 1027c0).
- [CORRIGIDO] Larguras de campos do CBot: +0xa18 short (era int/float em BotSense/GetSwoopLifeTime), +0xaac/+0x9e8/+0x9e0/+0xa08/+0xa20/+0x9fc char (BYTE no asm; fonte lia/gravava int em varios pontos), +0xaf8 short em CNormalJumpTask. tools/taskwidth.py agora checa BOTF e offsets ausentes.
- [CORRIGIDO] CBot::AddShootDelay: o binario descarta o RandomFloat (nada grava +0xb74 alem de Spawn=0); fonte gravava time+random. Efeito: o atraso de tiro nunca era aplicado no original.
- [CORRIGIDO] CBot::BotCombatMovement: bCanPitch usava +0x320, asm 171153 usa +0x334 (sete). CheckForHuntEnemy (+0x320, +0xd46, +0x1058) confere.
- [OK] CPlayerMelee::HandlePrepunchAttack: lado alternado das pedras (par +2.5 / impar -2.5 em v_right), vel -dir*75, args 5.0/10/6 conferem.
- [CORRIGIDO] CPlayerMelee::SimpleSwitch(pOther,stun,mode): ramo 'pOther e atacante' chama SimpleSwitch(this,...) com this duas vezes (asm 1035b4 push esi/push esi), nao pOther->SimpleSwitch(this). Bug original preservado. InitMelee e ManageMelee conferem.
- [CORRIGIDO] CPlayerMelee::Powerhit(3 args): chama a sobrecarga de 8 args (sem bAnim) com dano 10.5 se vitima+0x3a8 senao 7.0 (antes: bAnim=0, dano 0).
- [CORRIGIDO] StartGrabbedAttack: UTIL_Model_Grab(defensor, atacante) (ordem estava invertida). StartStruggleAttack MeleeStruggle(atacante, defensor) confere.
- [OK] playermelee: NewExeMovePost MotionBlur(ent, seq) e StartLandRecover FixAngles conferem.
- [OK] playermelee: SetupCombo CreateExeMove args conferem.
- [CORRIGIDO] CopyMoveToExe: contador de golpes e o membro f_0bc (+0xbc), incrementado a cada golpe e passado como status ao CreateExeMove (antes: variavel local, f_0bc ficava 0).
- [OK] playermelee: WinStruggle CreateExeMove confere.
- [OK] playermelee: CheckStunTime +0x13c; GetMeleeStrength(float)/CanLetGo usam vtable +0xc de m_pSkill (+0x180), tabela [1],[2].
- [OK] playermelee: HandlePrepunchAttack +0xd0 do defensor; StartKnockPreStruggle f_100=1; BlowbackStruggle f_080.
- [OK] playermelee: Powerhit +0x88/+0xa0 (arma); StopMelee f_140 papeis.
- [OK] playermelee: callback de skill vtable+8 em StopMelee; InitMelee slots do item (+0x12c, +0x158, +0x104, +0xfc). Obs: slots em syntax_check.sh sao so placeholders.
- [OK] playermelee: EmitDamage SpawnBodySlices(pev,false); Block DirectionsToFlags; CanUseTrunksSword (HasSword +0x4c, GetStartHealth +0x10, limiar 0.2).
- [CORRIGIDO] ContinueBlockStun: next fora de 0..2 retorna 1 sem zerar iAmt (asm 104e62); case 2 retorna 0. EmitExeSound bparams conferem.
- [CORRIGIDO] GetEnemyPrepunch: direcao frontal vem de CSwoop::GetCurrentDirection(player+0x504), nao de v_forward. [OK] SetComboMoves Classify (+0x34), Switch (GetStunTime*GetBlockRatio), MeleeFrameAdvance +0x5a0.
- [OK] playermelee: EmitDamage dano (GetDamage*GetPowerRatio, min 1); SetAtkBehindAndBlocking v_angle +0x74 e limiar -1.0; marcas SpawnBodySlices/Block/CanUseTrunksSword reaplicadas (sed anterior errou a linha).
- [CORRIGIDO] AddDirection: ligacao da lista de golpes era invertida (antigo+0x20=novo, novo+0x1c=antigo), agora consistente com RemoveDir/leitores. GetSkillValues: vptr em gamerules+0x44 e this=g_pGameRules (antes dupla desreferencia). [OK] AddAnimation +0x178, CanEXECombo +0x44, AddAnimationExe +0x34, CanInflictDamage.
- [OK] playermelee: todos os [?] restantes conferidos (GetThrowDirection iBest sem init no original; SendBlockFlash lista +0xb84/+0xb88; SetThrowAnim bStop; tabelas de skill vtable+0xc; SendPredictVars). playermelee.cpp agora sem [?] fora o cabecalho.
- [CORRIGIDO] CBot::LetBotPickAClass: IsValidClass chamada virtual via gamerules+0x44 slot 0x100 (antes: CGameRules base direto). tools/qcheck.py confere offsets das linhas [?] contra o asm da funcao; nenhum offset ausente alem dos ja resolvidos.
- [CORRIGIDO] bot_simple: BotCombatMovement (vecOrigin=EyePosition() virtual +0xd0, acumula a cada iteracao; dist = pev->origin - tr.vecEndPos); IsValidEnemy e BotFindEnemy: dx/dy = pAlvo->EyePosition() - GetGunPosition() (vtable +0xd0 = CBaseEntity::EyePosition, +0x1e0 = CBasePlayer::GetGunPosition, confirmados via relocacoes de __vt_). Metodo: readelf -rW + vt+slot. [OK] BotAim/BotThink RunPlayerMove/CheckStrafe/BotCanBeamJump/SetComboChargeButton/ShootHealthBeam.
- [METODO] tools/vslot.py <Classe> <offset|all>: resolve slot de vtable do original por relocacao (readelf -rW + nm __vt_). Base 0 = inicio do simbolo __vt_ (IsNetClient em +0xa4, IsAlive +0x8c, FVisible(Vector) +0xe4, EyePosition +0xd0, GetGunPosition(CBasePlayer) +0x1e0, Touch +0xb4, UpdateClientData +0x204). CGameRules: IsValidClass +0x100, GetMeleeSkillValues +0x108, ClientCommand +0x60, UpdateGameMode +0x38, UpdatePlayerStats +0xf0 (sem args). CBasePlayerItem: Deploy +0xfc, Holster +0x104, Drop +0x114, GetWeaponPtr +0x12c; CBasePlayerWeapon: RetireWeapon +0x14c, HolsterWhenMeleed +0x158. CBaseClass: AddAllAttacks +0x30, Classify +0x34, GetKiEfficiency +0x40, HasSword +0x4c. CBeamAttack::Remove +0x1fc.
- [CORRIGIDO] player.cpp PreThink: pEnt->Touch(this) (nao existe TouchedByPlayer; shim removido de syntax_check.sh). UpdatePowerLevels/GiveBaseItems eram CGameRules::UpdatePlayerStats() sem argumentos (player_esf, ctdb, gamerules_esf PlayerSpawn). spiritbomb: m_pBomb->Remove(). tasks_simple CDrainEntsTask e bot ShootHealthBeam: inicio do feixe = EyePosition().
- [PENDENTE] placeholders vfunc_12c/vfunc_item_28/vf_158/vf_104/vf_fc em syntax_check.sh devem virar GetWeaponPtr/HolsterWhenMeleed/Holster/Deploy reais (nomes confirmados acima).
- [CORRIGIDO] GetBestEscapeSwoopDir: removido UTIL_MakeVectors(v_angle) inicial (asm usa gpGlobals ja calculados); movetype==11 [OK]; AvoidAttacksWhileSwoop/FindWaypoint/ReachedGoalWP [OK]; CheckForHuntEnemy devolve FALSE com indices 0xffff.
- [CORRIGIDO] ChargeMeleeCombo: 2o RandomLong e (0,1) se iDir==2, senao (0,2). [OK] GetStunTime alvo +0x4a8+0x380.
- [CORRIGIDO] IsNull: asm usa overload CBaseEntity* (nao edict) em SearchGatheredSpot, SearchDragonBall, GetNearestHostileAttack, CountTorps, CShootCandyTask::TaskThink. CheckSBotStuff: soma de vida truncada p/ short antes de comparar.
- [CORRIGIDO] CBot::CreateInit: +0xba8 so e gravado se sSBot > 0.
- [OK] bot_simple.cpp: todos os [?] fechados (restou so um comentario de mascara de direcao em BotCombatMovement, bits 0x20/0x40).
- [FIX] util_esf: UTIL_GetAttackFromPlayerByName/GetLastAttackFromPlayer liam owner em this+0x198 em vez de pev->owner (asm 17f5c4/17f560); DBsAreActive/Gathered/PrintEntity conferem.
- [FIX] explodingattack BlockStruggleThink: velocidade do ataque vai para pev_jogador->vuser4 (+0x288), nao velocity (asm bc1f0..bc205).
- [DESVIO] chat.cpp ReadChatFile: original nao limita o tamanho da linha lida (overflow em szLine[84]); mantido limite n<78 por seguranca (asm 144c03).
- [FIX] AddEntEntTrail: ordem dos argumentos em ShootGuidedMagic/ShootBurningBeam estava errada (asm c7c8f..c7d46, 94b1d..94bd4): (entindex, iTrail1, s2,s3,s4,s5,s1, (int)(50*flScale), iTrail2|2, vecOrigin). CMagicAttack::SwatAway: raio usa pev->maxs.x (+0xe8), nao fuser1.
- [FIX] CDragonBall::SpreadThink/Spread: +0x74 guarda pev->origin.z (pev+0x10), nao ltime; compara origin.z < +0x74 (asm ae4cd, ae877).
- [FIX] CBasePlayer::StartFly: testava flags&0x400; o asm testa pev+0x1a7 bit 2 (0x4000000) (f0799).

## 2026-12-17 -- fechamento dos [?] em src/*.cpp
- Todos os [?] de src/*/*.cpp foram fechados (so restam as linhas de legenda nas primeiras 6 linhas e anotacoes de nome em include/*.h).
- [FIX] nesta rodada: owner solid (aura), HitTouch/AuraCheck (disco), Deploy do genericbeam (+0x1fc por cor), Spawn de CRock (gravity em pev), envmodel mins/maxs z, regeneration (+0x24c int), chargedattack (Enable ==, Grow >), renzoku (posicao inicial), destructodisc (avelocity.z), +0x1060 short, flag de waypoint byte, AddDirection, GetSkillValues, ContinueBlockStun, shieldattack (pev+0x1a5, f_37c).
- Desvios documentados (mantidos de proposito): chat (limite de linha), BotWaypointBeamTarget em servidor dedicado, guarda de enemy NULL em combo_ctor, guarda de pEntity em eyelaser, AddToTextString (o original grava no vptr, +0x200).
- Build completo: 146 objetos, 0 erros. Ainda ha ~718 simbolos do original sem equivalente nos objetos.
- Proximo: anotacoes [?] em include/*.h (playermelee.h, bot.h, player_esf_manual.h, swoop.h) e novas varreduras automaticas.

## 2026-12-17 (tarde) -- varreduras automaticas (passo 1)
- taskwidth.py: 28 achados -> 0 reais (falsos positivos: funcoes de uma linha, acesso via edict+0x80, indexados/lea). Ferramenta corrigida.
- fieldsweep.py: 16 achados -> 1 real. [FIX] CPlayerMelee::EmitDamage: flag em volta de StopMelee(0) e o campo +0xfc, nao +0xf4 (asm 103fda/103fef). Restantes (StartToss +0x0, Swoop m_Melee +0x80) sao falsos positivos; overloads StopMelee/StopThrow resolvidos na ferramenta.
- intsweep.py: 503 linhas de triagem, quase tudo ruido (offsets, mascaras ~bit). Amostra conferida (CanPlayForwardWalk: > -1.0f, ok). Nao varrido item a item.
- Build local sem -m32 (sem libs 32-bit neste ambiente): CXX_M="" tools/build_objects.sh; unico "erro" e o static assert de tamanho de ponteiro em globals_esf.cpp (esperado fora do -m32). SDK usado: ValveSoftware/halflife master em /home/claude/hlsdk.

## 2026-12-18 -- passo 3: 718 "ausentes" e 485 "extras" do build (tools/reconcile_names.py)
- Normalizando nomes GCC 2.95 para Classe::metodo, so 31 dos 718 tem equivalente nosso com outro nome (ex.: AddSentence, IsValidClass, UpdatePlayerStats definidos com asm()); o resto nao tem equivalente por nome.
- Residuo de 687: 316 runtime do compilador/libstdc++ (execute_cfa_insn, throw_helper, GetClassPtr<T>, destrutores estaticos `_._Classe`, TMultiChoice) = 41,6 KB; 280 membros de classes do SDK (inline/virtuais, 8 KB, vem do SDK no link); 76 overrides triviais de classes ESF (iItemSlot 12 B, Holster 7 B, Classify 12 B, Precache; 924 B no total); 15 funcoes livres (SetObjectCollisionBox, memfgets, VoiceServerDebug, Fix, FixupAngles, FixedSigned16/Unsigned16, PlatSpawnInsideTrigger = SDK/voice/util, + libstdc++).
- Nenhuma funcao ESF de tamanho relevante esta realmente faltando. Os "extras" (485) sao em sua maioria construtores, m_SaveData e tabelas estaticas sem simbolo equivalente por nome.
- Nao feito: conferir se o SDK usado no link bate com o do original para as 280 do SDK (ex.: CBaseMonster::BodyTarget 187 B, CBasePlayer::BodyTarget 168 B, CItemSuit::MyTouch 127 B).

## 2026-12-18 -- passo 4: outliers do tools/size_ratio.py
- size_ratio.py corrigido: comparava cada overload nosso com so o ultimo overload do original; agora soma overloads dos dois lados (falso outlier: CPlayerMelee::GetThrowAnimDirection 4.4 -> sumiu).
- Conferidos no asm, OK: pm_esf.cpp GetChaseOrigin 0x1919f0 (physent stride 0xe0 +0x24, constantes 28/112/4, ordem dos VectorMA/PM_TraceLine, normal +0x20); CPlayerMelee::AddMove 0x103220 (new 0x50, valor em +0xc+8i e flags em +0x8+8i, ligacao next +0x48/prev +0x4c, this+0x150).
- Demais outliers (ExtractBbox, UTIL_VarArgs, VectorTransform, CrossProduct, VectorMA, UTIL_LogPrintf: helpers inline/-O0 vs -O2; ratio 3-4 e esperado em funcoes pequenas) e PM_* / CPlayerMelee::Stop*Attack (2.6-3.0, so um pouco acima de 2.3): nao conferidos item a item.

## 2026-12-18 -- decisao: referencia unica passa a ser original/dlls/hl.dll (Windows, MSVC)
- Pedido do dono: o decomp e para Windows; usar UNICAMENTE o hl.dll. Tudo que foi conferido contra o hl_i386.so ate aqui (secoes acima) e referencia Linux e deve ser revalidado contra o hl.dll quando for ser dado como fechado para Windows.
- tools/win_exports.py: lista as 339 exports do hl.dll (VA, nome MSVC, Classe::metodo). Desassembly: `objdump -d -M intel original/dlls/hl.dll > /tmp/win.asm` (ImageBase 0x10000000, .text 0x10001000, 0xb7c60 bytes). So as exports tem nome; o resto exige achar funcao por RTTI/vtables/strings/constantes.
- ACHADO: layout de campos difere do Linux. Ex. CBaseButton: m_toggle_state +0x70 (Linux +0x80), m_vecPosition1 +0x8c (Linux +0x9c), m_vecAngle1 +0xa4, m_fRotating +0xf4, pev em +0x4 (vptr em +0x0). Offsets de entvars sao iguais (pev->speed +0x1f8, frame +0x130). Portanto offsets fixos/f_XXX de classes (derivados do Linux, ex. vptr do CGameRules +0x44, campos do CBasePlayer) nao valem para o hl.dll e precisam ser re-derivados do hl.dll.
- Conferido contra o hl.dll: CBaseButton::ButtonReturn (0x10009560) = src/server/sdk/buttons.cpp (toggle_state=TS_GOING_DOWN, SetMoveDone(ButtonBackHome), LinearMove/AngularMove conforme m_fRotating, frame=0). OK.

## 2026-12-18 -- hl.dll (Windows): varredura das exports e layout
- tools/winsweep.py: compara constantes (imediatos e floats/doubles de .rdata) do asm Windows das exports com os literais do nosso fonte. 84 funcoes com diferenca, quase tudo ruido (imediatos de loop/tamanho, double 30.0 vs -30.0 via fsin/fcos). Triagem de amostra: CRock::RotateThink (0x10070700) logica OK.
- ACHADO: CRock usa offsets crus do Linux (this+0x2dc fase, +0x2e0 instante); no hl.dll sao +0x2c8 / +0x2cc (deslocamento 0x14; CBaseButton desloca 0x10: varia por classe). Offsets crus tambem podem cair em cima de outros campos quando a classe e compilada com o layout real.
- Escala do problema (offsets derivados do Linux): ~884 BOTF + 222 TASKF (bot/tasks, acessam memoria do jogador/bot por offset cru), 34 `(char*)this+0x..`, 2509 usos de campos f_XXX nomeados pelo offset Linux (esses sao membros da classe; so o rotulo e Linux).
- tools/win_savetables.py -> docs/win_savefields.txt: 388 campos (nome, offset, tipo) das tabelas de save do hl.dll no layout Windows (ex.: m_toggle_state 0x70, m_vecPosition1 0x8c, m_fRotating 0xf4). Nao salva campos fora das save tables (ex.: CRock); esses so pelo asm.
- Proximo (se aprovado): trocar offsets crus de acesso a OUTRAS classes por campos nomeados com offset derivado do hl.dll, comecando pelas classes de jogador/arma.

## 2026-12-18 -- CBasePlayer no hl.dll: ancoras de offset (funcao de animacao 0x10037050, referencia as strings ref_control_/ref_charge2_/ref_charge_)
- Padding entre funcoes no hl.dll e `nop` (nao int3); tools/winsweep.py corrigido (72 funcoes com diferenca, quase so ruido: enums como TS_GOING_DOWN aparecem como inteiro no asm).
- Ancoras (offset no nosso fonte = Linux -> offset no hl.dll, this = ebp): f_334 0x334->0x320 (ref_charge_), PFI(0x338) 0x338->0x324 (ref_charge2_), f_33c 0x33c->0x328 (ref_control_), nome do ataque atual (strcat "ref_*_") 0x9ac->0x998, m_flSpeedMult 0x754->0x740, pev em +0x4 (vptr em +0x0), pev->movetype ==15 em [pev+0x108]. Em todas: deslocamento -0x14 em CBasePlayer. (CBaseButton: -0x10; CRock: -0x14.)
- Ainda NAO aplicado em codigo: so as ancoras acima foram vistas no hl.dll; converter os demais offsets de CBasePlayer por "-0x14" seria hipotese (nao conferida por funcao).

## 2026-12-18 -- CBasePlayer: offsets crus -> campos nomeados (conferidos no hl.dll)
- Regra confirmada em ~35 pontos do hl.dll: offset Windows = offset Linux - 0x14 em CBasePlayer (ex.: Linux 0x8f8/0x91c/0x938/0x93c/0x998/0x8dc -> 0x8e4/0x908/0x924/0x928/0x984/0x8c8 na funcao de spawn 0x10033a23..; 0x278=247 -> 0x264).
- Convertidos: todos os PFI/PFF de src/server/player_*.cpp (restam 0). Novos membros em include/esf_extras.h (ESF_PLAYER_UNNAMED); SDK: m_flFieldOfView, m_flNextAttack, m_HackedGunPos, m_iPlayerSound, m_pPowerStruggle.
- Build local: 146 objetos, 0 erros (ESF_SIZE_CHECK so em 32 bits).
- Ainda cru: PEI/PEF (entvars, independente de plataforma), `(char*)this+0x..` fora de CBasePlayer (aura, genericbeam, burningattack), BOTF/TASKF dos bots (~1100), m_Melee (embutido em CBasePlayer, +0x380 Linux).

## 2026-12-18 -- m_Melee/m_Swoop embutidos em CBasePlayer
- ACHADO: membros do jogador f_3a4, f_3a8, f_3e4, f_478, f_4c4 e f_508 NAO eram campos proprios: caem dentro dos objetos embutidos (m_Melee em +0x380..0x504, m_Swoop em +0x504). Eram duplicatas desalinhadas (a classe compilada tinha o campo solto e o campo dentro de m_Melee, em lugares diferentes). Mapeamento: f_3a4=m_Melee.f_024, f_3a8=m_Melee.m_fTossing (+0x28), f_3e4=m_Melee.m_iThrowState (+0x64), f_478=m_Melee.f_0f8, f_4c4=m_Melee.m_fInAdvMelee (+0x144), f_508=m_Swoop.f_04, offset cru +0x490 = m_Melee.m_vecDir (+0x110). Substituidos em todo src/server e removidos de esf_extras.h.
- hl.dll: dentro de m_Melee o deslocamento NAO e -0x14 (Linux 0x4c4 -> Windows 0x4b4, -0x10; m_Swoop continua -0x14: 0x504 -> 0x4f0). O layout interno de CPlayerMelee difere no Windows (provavel vptr/alinhamento); por isso e preciso usar os campos nomeados, nao offsets.
- Ainda cru, via macros de acesso por offset: MP (melee.cpp), PEI(p,off) (player_swoop_hit.cpp), PLI/OWNER_CLASS (swoop.cpp), ESF_PL_INT/ESF_PL_FLOAT (gamerules_esf.cpp), UE_INT/UE_FLOAT (util_esf.cpp, client_esf.cpp), PF (dragonball.cpp, ctdb.cpp), RP (regeneration.cpp), AP (aura.cpp), KI_* (kiattack.cpp), ESF_PL_I/F (player.cpp), GR_F; mais BOTF/TASKF dos bots.

## Gamerules: offsets conferidos no hl.dll
- `CHalfLifeMultiplay::Think` (0x10074bc0): `this+0x50` = ultimo allowspectator e `this+0x54` = ultimo characterlimit, ambos float, com chamada de vtable em `[vptr+0x30]` (slot 12). Mesmos offsets do Linux (vptr em +0), entao `ESF_GR_F(0x50/0x54)` ficam como estao.
- `ESF_GR_INT(0x58/0x5c)` (CHalfLifeTeamplay::ChangePlayerTeam): ainda nao conferidos no hl.dll.
- Macros de acesso cru removidas por nao terem mais uso: ESF_PL_I/F, ESF_PL_INT/FLOAT, ESF_ENT_RAW_INT, UE_INT/FLOAT, MP, AP, PLI, OWNER_CLASS, PFI (onde sem uso).

## Offsets crus restantes em src/server (apos esta rodada)
- Feitos: CKiAttack (hl.dll CurveThink 0x100037c0: curva +0x2c8, vel base +0x2d4, decay +0x2e0, tempo +0x2ec), CScatterAttack (campos nomeados), pm_esf.cpp (playermove_t por nome; static asserts de offset so em 32 bits).
- Pendente de conferir no hl.dll: `ESF_GR_INT(0x58/0x5c)` e `ESF_TP_F` da gamerules; ponteiro de vtable do jogador (`PL_VCALL`, +0x60 Linux; no Windows o vptr fica em +0); `util_esf.cpp` leitura em esfera +0x15c; bot `team` +0x1060.
- src/bot (BOTF/TASKF, ~1.100 usos): nao iniciado, depende de autorizacao do usuario.

## src/bot (esf_bot.dll e a referencia Windows; original/esf_bot/esf_bot.dll)
- BUG corrigido: `CBot` nao tinha campos proprios, mas o codigo usa ate o offset 0x1070 (Linux: `GetClassPtr<CBot>` 0x143c00 aloca 0x1074). `GetClassPtr<CBot>` alocava so sizeof(CBasePlayer) -> estouro de memoria. Agora `CBot::m_BotData[(0x1074-0x9e0)/4]` e `BOTF` mapeia offsets >= 0x9e0 para essa area (relativos, independentes do layout do CBasePlayer).
- 98 usos de `BOTF` com offset < 0x9e0 viraram campos nomeados de CBasePlayer (tipo igual).
- Pendente: o tamanho/offsets relativos da area do CBot no esf_bot.dll (Windows) ainda nao conferidos; ~727 `BOTF` restantes (campos proprios do CBot, sem nome) e `TASKF` (campos das tarefas: no Windows o vptr fica em +0, o que desloca os offsets).
- CBot no Windows (hl.dll): GetClassPtr<CBot> em 0x1007b890 aloca 0x1060 = 0x1074-0x14 (mesmo deslocamento do CBasePlayer); offsets da area do bot tambem aparecem com -0x14 (ex. 0xb58: 82 usos, 0x1054: 23). O bot e o mesmo codigo dentro do hl.dll e do esf_bot.dll.
- BUG corrigido: classes de tarefa (`CBaseTask` e derivadas) nao tinham campos, mas `TASKF` acessa +0x18..+0x4c: estouro de heap. `CBaseTask::m_TaskData` (0x38 bytes) cobre; `TASKF` relativo a ela. Os offsets das tarefas nao deslocam entre Linux e Windows (vptr + 5 membros = 0x18 nos dois).
- Acessos crus `(char*)bot + off` do src/bot convertidos: campos do CBot (>=0x9e0) via BOTF/area m_BotData; campos embutidos do jogador via `m_Melee`/`m_Swoop` (0x3e4 m_iThrowState, 0x478 f_0f8, 0x4c4 m_fInAdvMelee, 0x49c m_Mode, 0x41c f_09c, 0x480 f_100, 0x4a8 m_pDefender, 0x438 m_iPunchCount, 0x504 m_Swoop.m_iType); trilha de posicoes via f_6d4[i][]; BOT_P37C/P3E4/P770 viram membros.
- Restam: BOTF em CBotManager (`this+0x40/0xd84/0xf70`, classe separada com layout cru), `BOTF(pItem,...,0x88)` (CBasePlayerItem), structs de skill (platform-neutral), entvars (pev+off).
- CBotManager (objeto global, 0x10f8 bytes): o header declarava os campos sem os vazios entre eles, entao tudo depois de `f_03e` (0x3e) caia em offset errado no layout do compilador (ex.: `f_098` em 0x40, em cima da tabela de nomes) enquanto o codigo acessa por offset cru. Header agora tem paddings exatos e checagem de offset/tamanho (so em 32 bits). hl.dll confirma que os offsets do CBotManager sao iguais ao Linux (skills em +0xf70, stride 0x44: CreateSkillData 0x100787c4).
- CBot::Spawn conferida contra o hl.dll (vtable do CBot em 0x100d4528, slot 0 = 0x100774f0; ctor em 0x1007b840): ~25 escritas batem com os offsets do Linux menos 0x14 (ex. 0xae8->0xad4, 0x9f4 tempo->0x9e0, 0xb68->0xb54, 0x1068=33->0x1054=0x21, memset 0xb44->0xb30 (32 B), 0xa24->0xa10 (128 B)); ctor zera 0xb70/0xb74 (Linux 0xb84/0xb88, lista de tarefas). Confirma o deslocamento uniforme de -0x14 em toda a area do CBot.
- Corrigidos 3 `memset((char*)this + decimal)` em CBot::Spawn que usavam o offset cru do Linux (agora BOTF).
- Conferidas no hl.dll: `CBot::TakeDamage` (0x10093a80, chama CBasePlayer::TakeDamage 0x10039740; ultimo dano int em +0xaa8 e tempo em +0xaa4 = Linux 0xabc/0xab8 menos 0x14) e `CBotManager::Think` (~0x1007c744..0x1007c8a7: bot.cfg quando f_038 e [this+0x34] vencido -> 0x1007c050; waypoint on -> host; f_d2c vs sv_botskill -> ChangeBotSkill(1+skill) 0x10079ab0; loop 1..maxClients: IsNetClient()==0 e pev->flags&0x2000 -> BotPreThink 0x10079550 + BotThink 0x1007b400). `ChangePersoPercentSetting` (0x10079a00) confirma personalidades em +0xd50 stride 0x3c. Nenhuma divergencia.
- Nota: `f_038 = (int)fopen(...)` guarda FILE* num int; ok em 32 bits (alvo), truncaria em 64.
- Constantes das 33 tarefas do bot (GetNesserelyChecks/GetBotStatusChecks/GetBotSenseChecks/GetBotMiscChecks/TaskIdentify) comparadas com as vtables do hl.dll (slots que retornam constante): 32 batem; CBeamJumpTask tem GetBotSenseChecks nao trivial (implementada em tasks_simple.cpp), as demais constantes batem. Logica de TaskThink das tarefas ainda nao conferida funcao a funcao.
- Tarefas do bot no Windows: vtable do CNormalMovementTask em 0x100d7b4c (TaskThink 0x10092b40) e do CCombatTask em 0x100d7b24 (TaskThink 0x10088a60). Layout da tarefa no hl.dll: vptr +0, m_flDelay +4, m_iState +8, m_pBot +0xc, m_pEdict +0x10, m_pEnemy +0x14, dados a partir de +0x18 (mesmos offsets de TASKF). BotManager global em 0x100fa3d0 (flag f_d48 em 0x100fb118).
- CNormalMovementTask::TaskThink conferida inteira contra o hl.dll (campos do bot com -0x14: 0x1030->0x101c, 0xff4->0xfe0, 0xb20->0xb0c, 0xd88->0xd74, 0xd8c->0xd78, waypoint 0x1008/0xff8/0x1004 -> 0xff4/0xfe4/0xff0, modo 0x1068->0x1054=0x10, estado=2); sem divergencia.
- CCombatTask::TaskThink: inicio conferido (BOT_ENEMY 0xb58, atraso 0xb60, skill 0x9ec, esfera 0x74c, button|=1, vida<=69 e fuser4>150, +0xb90 short, +0xb94); resto da funcao ainda nao conferido.
- CCombatTask::TaskThink (0x10088a60) conferida inteira contra o hl.dll: skill em +0x9f0 (short==100 -> so melee), Kame Torpedo parado (edict+0x28c==2, button|=0x800), x1.5 se movetype 11 e dist<2500, x0.75 se skill+0x34==2 e vida<20, RANDOM_FLOAT(1,100), ataques 12 (CheckForCollide 0x20/250.0) e 3/21/30 (0x6/225.0), atraso do inimigo f_344 (+0x330), ToggleTurbo(1) se nenhum no alcance, PrepareAttack com eUse 0/2 (COMBO_USE_ALWAYS/RANDOM). Unica diferenca: o original monta a lista de candidatos com `operator new(8)` por item (lista ligada) e nos usamos array de 64; comportamento igual.
- CShootNonChargebleTask::TaskThink (0x10083110) e CChargeAttackTask::TaskThink (0x100837c0) conferidas contra o hl.dll sem divergencia: inimigo perdido ha <2 s (+0xb2c), atraso do tiro (+0xb64/+0xb78), fuser4>14, botao do ataque (+0xb68), ataques parados 16/22/12/15/13/24/19, velocidade do inimigo>550 (task +0x18/+0x1c), carga (+0x6bc ==100), heading<=74, ki<=124 com powered up (+0x310), ataques 7/10/33, ki>250 e carga<=10, proximo modo (+0x1054), sorteio com skill+0x2a (+0xb00), tempo+1.5 (+0xaa0).
- Tarefas pequenas conferidas contra o hl.dll sem divergencia: CAscendTask 0x1009cab0, CBlindedTask 0x1009cad0, CWallJumpTask 0x1009cb60, CRecoverMeleeTask 0x1009cba0, CJumpOffGroundTask 0x1009cbe0, CNormalJumpTask 0x1009cc30. Detalhe de layout: campos dentro do m_Melee deslocam -0x10 no Windows (m_Mode 0x49c->0x48c, m_iThrowState 0x3e4->0x3d4), enquanto os campos do CBasePlayer e do CBot deslocam -0x14.
- Enderecos de TaskThink (hl.dll, vtables 0x100d7xxx/0x100d4xxx): ChargeAttack 0x100837c0, ShootNonChargeble 0x10083110, ControlFriezaDisc 0x10083ac0, KameTorp 0x10085ba0, ShootCandy 0x100850d0, ShootScatterShots 0x100853a0, ControlBeam 0x10085550, HuntEnemy 0x10084cb0, DrainEnts 0x100862c0, Combo 0x1009cd70, WallJump 0x1009cb60, LookAround 0x1009dd10, RecoverHP 0x1009d790, Idle 0x1009d810, BeamJump 0x1009e060, DB 0x1009d930, ShootLaser1 0x1009ce70, AbsorbHealth 0x1009d9c0.
- Tarefas do bot conferidas contra o hl.dll (fase 2): PowerUp 0x1009d480, Teleport 0x1009ca00, Block 0x1009daf0 (corrigido: skill `> 159`, antes `> 15`), KickEnemy 0x1009d4f0, CounterMelee 0x10088780 (bate, tabela de saltos 0..8 conferida), Swoop 0x10089030 (corrigido: `TASKF(0x2c) = time + RANDOM_FLOAT(0.2,0.5)`, o fonte descartava o aleatorio e somava 0.2). `BOTF(pItem,int,0x88)` virou `pItem->m_iId` (no Windows o m_iId esta em +0x78, nao +0x88). Ferramentas novas: tools/task_vtables.py, taskcheck.py, rdata.py. Faltam: FinishMelee, PowerStruggle, Combo, ControlFriezaDisc, ControlBeam, LookAround, RecoverHP, KameTorp, Idle, BeamJump, ShootCandy, ShootScatterShots, DB, HuntEnemy, ShootLaser1, DrainEnts, AbsorbHealth.
- Fase 2 das tarefas do bot concluida: as 33 tarefas conferidas contra o hl.dll (constantes e TaskThink). Alem de PowerUp/Teleport/Block/KickEnemy/CounterMelee/Swoop (ver acima): FinishMelee 0x100880d0, PowerStruggle 0x1009d710, RecoverHP 0x1009d790, Idle 0x1009d810, DB 0x1009d930, AbsorbHealth 0x1009d9c0, LookAround 0x1009dd10, Combo 0x1009cd70, ShootLaser1 0x1009ce70, KameTorp 0x10085ba0, HuntEnemy 0x10084cb0, ShootCandy 0x100850d0 (parte do inimigo e constantes), ShootScatterShots 0x100853a0, ControlBeam 0x10085550, ControlFriezaDisc 0x10083ac0, BeamJump 0x1009e060, DrainEnts 0x100862c0 batem. Cobertura: a lógica ramo a ramo foi lida nas tarefas menores; nas longas (Swoop, ControlBeam, HuntEnemy, ShootCandy, DrainEnts) conferi condicoes principais, offsets e constantes, nao cada linha. Armadilha das ferramentas: ao filtrar o /tmp/win.asm por faixa de endereco, usar Python com int(addr,16) (awk compara strings numericas como numeros e erra); objdump quebra instrucoes longas em linha de continuacao.
- Funcoes do CBot conferidas no hl.dll sem divergencia: CBot::BotThink (0x1007b2a0..0x1007b83d; fase de entrada, morto/desejo CTDB via vtable do gamerules +0x58, candy 80/120, ordem Check*/BotSense/BotPerformTasks/BotAim, botoes 8/0x10/0x400/0x200, RunPlayerMove(forward=+0xd5c, side=+0xd54, up=+0xd58)) e CBot::HeadToWaypoint (0x100926b0: parada <75, afastando se > ultima dist, WaypointRouteFromTo 0x100a1ae0, laco FindWaypoint 4..0, ResetMoveSpeed quando c14/c18 > 15). Faltam: BotPreThink, CheckStrafe, CheckNecessarilyThings, BotSense, CheckBotInternalStatus, CheckBotMiscThings, BotAim, MakeTask/BotPerformTasks e o resto do CBotManager.
- CBot::BotPreThink (0x10079550) conferida no hl.dll; corrigido: CheckSBotStuff so roda se `short [bot+0xb90]` (Linux 0xba4) > 0; antes rodava sempre e com indice 0 lia a tabela do CBotManager uma posicao antes do inicio (fora dos limites).
- CBot::CheckNecessarilyThings (0x100a0410) conferida inteira no hl.dll: ordem e codigos de tarefa (11, 2, 18, 10, 20, 28, 21, 8, 4, 7, 9, 14, 15) batem. CBot::BotSense (0x10096920): conferida a primeira metade (selecao do perigo 1..5, ki < 300, pesos 0.001/2.0, d47/d46, melee 1.25/0.8, 175/350/400/225); a parte de inimigo voando e o resto nao foram lidos.
