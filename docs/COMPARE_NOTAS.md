# Notas sobre docs/COMPARE_CALLS.md (30/11/2026)

O diff estrutural gera falsos positivos por diferenças de inline entre GCC 2.95 e o g++ moderno:
- `sobra` com métodos pequenos da mesma classe (CGameCounter::CountUp etc., CBeam::Set*, TaskComplete/TaskFail, Instance/edict): o original os inlinou, nós chamamos de fato. Não é diferença de lógica.
- `falta` com HasConditions/SetConditions: no SDK são inline de header; no original são chamadas reais.
- GetNearestCollision/GetFurthestCollision: o original inlinou a sonda (MakeVectors/TraceHull/WrapAngles) dentro da função; aqui está em CollideProbe/CheckForCollide (collide_esf.cpp). Lógica conferida, [OK].
- CBaseMonster::StartTask/RunTask: switch de 89 casos por tabela de saltos; só dá para conferir lendo o assembly caso a caso (fica para o fim).

Divergências provavelmente reais (original chama algo que não chamamos, sem explicação de inline) — alvos da próxima rodada:
CBigBangAttack::ShootBigBang / CFinishingBusterAttack::ShootFinishingBuster (UTIL_SetOrigin, UTIL_SetSize, UTIL_VecToAngles), CEnvModel::Lift/RotateThink (MakeVectors, TraceLine, VecToAngles), CFingerLaser::PrimaryAttack/SecondaryAttack (BeamCreate, PointEntInit), CFuncTrackChange::HitBottom/HitTop (CPathTrack::Nearest), CLightning::StrikeThink (BeamDamage vs BeamDamageInstant), CChatClass::LetBotTaunt/LetBotWhine, CBaseMonster::Killed e CMessage::Use/CBaseButton::TakeDamage/CBasePlayer::PlayerUse (EMIT_SOUND_DYN), CBotManager::CreateBot/CreateSuperBot (ClientConnect/ClientPutInServer).

## Conferido em 30/11 (falsos positivos, lógica [OK])
- ShootBigBang / ShootFinishingBuster: o corpo comum está no template ShootBallAttack (bigbang.cpp); bate com o decompilado (movetype 5, solid 1, dmg<=9999, esfera 70/50, flare 2).
- CEnvModel::Lift / RotateThink: a mira (MakeVectors/TraceLine/VecToAngles) está em AimAtPlayer; o original inlinou. Bate.
Ainda a conferir de verdade: CFingerLaser::Primary/SecondaryAttack, CFuncTrackChange::HitBottom/HitTop, CLightning::StrikeThink, CChatClass::LetBot*, CBotManager::CreateBot/CreateSuperBot, e as chamadas EMIT_SOUND_DYN faltando (CBaseMonster::Killed, CMessage::Use, CBaseButton::TakeDamage, CBasePlayer::PlayerUse).
- CFuncTrackChange::HitBottom/HitTop: o original inlinou SetTrack (ppath = track->Nearest(origin)) e EnableUse; lógica igual ao SDK. Falso positivo.
- CLightning::StrikeThink: o original inlinou BeamDamageInstant (dmg=dmg; dmgtime=time-1; BeamDamage). Equivalente. Falso positivo.
- CFingerLaser::Primary/SecondaryAttack: BeamCreate/PointEntInit estão no helper MakeBeam (original inlinou). Falso positivo.
Conclusão: os alvos "reais" listados acima são, na maioria, inline vs. helper. O compare_calls só serve como triagem; restam CChatClass::LetBot*, CBotManager::CreateBot/CreateSuperBot e os EMIT_SOUND_DYN faltando.
