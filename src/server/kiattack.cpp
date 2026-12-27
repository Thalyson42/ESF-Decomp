// kiattack.cpp -- RECUPERADO de decomp_raw/CKiAttack (5 funcoes). [OK] valores do decompilado; [?] nomes de campos.
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "gamerules.h"
#include "weapons.h"
#include "player.h"
#include "effects.h"
#include "kiattack.h"

extern int gmsgFlare;
extern int gmsgExplosion;
#include "player.h"
#include "blob.h"

// campos extras de CKiAttack (curva): m_vecCurve, m_vecBaseVel, m_vecDecay, m_flCurveStart (hl.dll CurveThink 0x100037c0: +0x2c8/+0x2d4/+0x2e0/+0x2ec)

float CKiAttack::GetExplosionRadius(void)
{
    return 80.0f;                                                      // [OK]
}

CKiAttack *CKiAttack::ShootKiAttack(entvars_t *pevShooter, Vector vecOrigin, Vector vecVelocity, int iDamage,
                                    short sSpriteA, short sSpriteB, short sSpriteTrail)
{
    CKiAttack *p = GetClassPtr((CKiAttack *)NULL);                     // [OK]
    p->Spawn();                                                        // [OK] slot 0
    p->pev->movetype = MOVETYPE_FLY;                                   // [OK] 5
    p->pev->solid = SOLID_TRIGGER;                                     // [OK] 1
    SET_MODEL(ENT(p->pev), "sprites/null.spr");
    if (iDamage > 9999) iDamage = 9999;
    p->pev->dmg = (float)iDamage;                                      // [OK] +0x1e0
    UTIL_SetOrigin(p->pev, vecOrigin + vecVelocity.Normalize() * 8);   // [OK] 8.0 a frente
    float flRadius = 0.25f * 25.0f;                                    // [OK] 6.25
    UTIL_SetOrigin(p->pev, vecOrigin + vecVelocity.Normalize() * flRadius);   // [OK] (segunda chamada, mesmo padrao do ScatterShot)
    UTIL_SetSize(p->pev, Vector(-flRadius, -flRadius, -flRadius), Vector(flRadius, flRadius, flRadius));
    p->pev->velocity = vecVelocity;                                    // [OK]
    p->m_flSpeed = vecVelocity.Length();                               // [OK] +0x2a8
    p->pev->angles = UTIL_VecToAngles(vecVelocity);
    p->pev->owner = ENT(pevShooter);                                   // [OK] +0x198 (asm cbe47, depois dos angles)
    p->pev->classname = MAKE_STRING("kiblast");                        // [OK] string em 0x5a1008
    p->m_fVaporized = 0;                                               // [OK] +0x2c4
    p->m_fRemoveOnVaporize = 1;                                        // [OK] +0x2c8
    p->SetTouch(&CExplodingAttack::ExplodeTouch);                      // [OK]
    MESSAGE_BEGIN(MSG_ALL, gmsgFlare);                                 // [OK] tipo 2
        WRITE_LONG(ENTINDEX(ENT(p->pev)));
        WRITE_SHORT(sSpriteA);
        WRITE_SHORT(sSpriteB);
        WRITE_SHORT((int)(0.1 * 25.0));                                // [OK]
        WRITE_SHORT(sSpriteTrail);
        WRITE_SHORT(70);                                               // [OK]
        WRITE_COORD(vecOrigin.x);
        WRITE_COORD(vecOrigin.y);
        WRITE_COORD(vecOrigin.z);
    MESSAGE_END();
    p->SetThink(&CMagicAttack::NormalThink);                           // [OK]
    p->pev->nextthink = gpGlobals->time;                               // [OK] +0x104
    return p;
}

CKiAttack *CKiAttack::ShootCurvedKiAttack(entvars_t *pevShooter, Vector vecOrigin, Vector vecVelocity, int iDamage,
                                          short sSpriteA, short sSpriteB, short sSpriteTrail)
{
    CKiAttack *p = ShootKiAttack(pevShooter, vecOrigin, vecVelocity, iDamage, sSpriteA, sSpriteB, sSpriteTrail);   // [OK]
    float flAngle = RANDOM_FLOAT(10.0, 20.0) * 6.283185307179586 / 360.0;   // [OK] asm 0xcc063: desvio de 10..20 graus
    float flSideAmp = sin(flAngle) * p->m_flSpeed;                     // [OK] asm 0xcc0b7: componente lateral
    float flFwdAmp = cos(flAngle) * p->m_flSpeed;                      // [OK] asm 0xcc0da: componente para frente (reescala a velocidade)
    UTIL_MakeVectors(p->pev->angles);                                  // [OK]
    Vector vecRand = gpGlobals->v_right * RANDOM_FLOAT(-1, 1);         // [OK] asm 0xcc111/0xcc123: 1o sorteio com v_right (globalvars+0x40)
    vecRand = vecRand + gpGlobals->v_up * RANDOM_FLOAT(-1, 1);         // [OK] asm 0xcc157: 2o sorteio com v_up (globalvars+0x34)
    p->m_vecCurve = vecRand;                                             // [OK] +0x2dc (provisorio; asm 0xcc19a)
    p->m_vecCurve = p->m_vecCurve.Normalize() * flSideAmp;                 // [OK] asm 0xcc1bb-0xcc267: direcao unitaria * sin * velocidade
    // distancia livre a frente (ate 4096) define em quanto tempo o desvio se anula
    TraceResult tr;
    UTIL_TraceLine(p->pev->origin, p->pev->origin + vecVelocity.Normalize() * 4096, dont_ignore_monsters, NULL, &tr);   // [OK] asm 0xcc382: igmon=0
    float flDist = (tr.vecEndPos - p->pev->origin).Length();           // [OK] asm 0xcc39a
    float flVelLen = vecVelocity.Length();                             // [OK] velocidade ANTES de ser reescalada
    float flTime = 0.5 * flDist / flVelLen;                            // [OK] asm 0xcc447
    p->m_vecDecay = p->m_vecCurve * (1.0 / flTime);                        // [OK] +0x2f4
    p->SetThink(&CKiAttack::CurveThink);                               // [OK]
    p->pev->nextthink = gpGlobals->time;                               // [OK] asm 0xcc4d7
    vecVelocity = vecVelocity.Normalize() * flFwdAmp;                  // [OK] asm 0xcc577: o ARGUMENTO e reescalado (cos * velocidade)
    p->pev->velocity = vecVelocity + p->m_vecCurve;                      // [OK] asm 0xcc5d1
    p->m_flCurveStart = gpGlobals->time;                                 // [OK] +0x300
    p->m_vecBaseVel = vecVelocity;                                       // [OK] +0x2e8
    return p;
}

void CKiAttack::CurveThink(void)
{
    float dt = gpGlobals->time - m_flCurveStart;                   // [OK]
    pev->velocity = (m_vecBaseVel + m_vecCurve) - m_vecDecay * dt;   // [OK] o desvio lateral diminui linearmente
    // [OK] asm 0xcc714: o original copia pev->velocity para um local e nao usa (nada a fazer)
    CMagicAttack::NormalThink();                                       // [OK]
    pev->nextthink = gpGlobals->time + 0.05;                           // [OK] 0.05
}

void CKiAttack::DrawExplosionFX(int iRadius, Vector vecPos)
{
    MESSAGE_BEGIN(MSG_ALL, gmsgExplosion);                             // [OK] tipo 2
        WRITE_COORD(vecPos.x);
        WRITE_COORD(vecPos.y);
        WRITE_COORD(vecPos.z);
        WRITE_LONG(iRadius);
        WRITE_BYTE(4);                                                 // [OK]
    MESSAGE_END();
    if (strcmp(STRING(pev->classname), "kiblast"))                     // [OK] so para kiblast
        return;
    if (!pev->owner)
        return;
    CBaseEntity *pEnt = NULL;
    while ((pEnt = UTIL_FindEntityInSphere(pEnt, vecPos, (float)iRadius)) != NULL)   // [OK]
    {
        if (pEnt->IsPlayer() && ((CBasePlayer *)pEnt)->m_Melee.m_fInAdvMelee)   // [OK] campo nomeado (era +0x4c4 do Linux; no hl.dll muda de lugar)
            return;
    }
    // memoria das duas ultimas explosoes do dono: com duas a menos de 150 uma da outra e 1s de intervalo, cria uma "blob"
    CBasePlayer *pOwner = (CBasePlayer *)CBaseEntity::Instance(pev->owner);   // [OK] campos nomeados: f_590[2] (tempos) e f_6a4[2][3] (posicoes)
    float *pTime = pOwner->f_590;
    float (*pPos)[3] = pOwner->f_6a4;
    if (pTime[0] == -1.0f)
    {
        pTime[0] = gpGlobals->time;
        pPos[0][0] = vecPos.x;  pPos[0][1] = vecPos.y;  pPos[0][2] = vecPos.z;
    }
    else if (pTime[1] == -1.0f)
    {
        pTime[1] = gpGlobals->time;
        pPos[1][0] = vecPos.x;  pPos[1][1] = vecPos.y;  pPos[1][2] = vecPos.z;
    }
    else
    {
        pTime[0] = gpGlobals->time;                                    // [OK] as duas vagas cheias: recomeca na primeira
        pPos[0][0] = vecPos.x;  pPos[0][1] = vecPos.y;  pPos[0][2] = vecPos.z;
        pTime[1] = -1.0f;
    }
    if (pTime[0] == -1.0f || pTime[1] == -1.0f)
        return;
    if (1.0 > pTime[1] - pTime[0])                                     // [OK] menos de 1 segundo entre as duas
    {
        Vector d(pPos[0][0] - pPos[1][0], pPos[0][1] - pPos[1][1], pPos[0][2] - pPos[1][2]);
        if (d.Length() >= 150.0f)                                      // [OK] 150.0
            return;
        Vector mid((pPos[0][0] + pPos[1][0]) * 0.5, (pPos[0][1] + pPos[1][1]) * 0.5, (pPos[0][2] + pPos[1][2]) * 0.5);   // [OK] ponto medio
        CBlob::CreateBlob(pOwner, mid);                                // [OK]
        pTime[0] = -1.0f;                                              // [OK] limpa os dois tempos
        pTime[1] = -1.0f;
    }
}
