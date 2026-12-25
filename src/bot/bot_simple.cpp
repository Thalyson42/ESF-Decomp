// bot_simple.cpp -- CBot: funcoes pequenas. RECUPERADO de decomp_raw/CBot. Campos do CBot por offset (BOTF).
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "gamerules.h"
#include "esf_classes.h"
#include "bot.h"
#include "esf_util.h"

extern int  UTIL_EntDir(CBaseEntity *pEnt, Vector vecPos);                     // [OK] 0x17c4c0 UTIL_EntDir__FP11CBaseEntityG6Vector
extern void StartTurboFor(CBasePlayer *p);

int CBot::GetHealth(void) { return (int)pev->health; }                        // [OK]
int CBot::GetKi(void)     { return (int)pev->fuser4; }                        // [OK] ki = fuser4
void CBot::SetHealth(int iHealth) { pev->health = (float)iHealth; }
void CBot::SetKi(int iKi)         { pev->fuser4 = (float)iKi; }
BOOL CBot::IsNetClient(void) { return FALSE; }                                // [OK]
BOOL CBot::IsSuperBot(void)  { return BOTF(this, short, 0xba4) > 0; }        // [OK] (setg)

float CBot::GetDistance(Vector vecPos) { return (vecPos - pev->origin).Length(); }   // [OK]

BOOL CBot::EnemyIsInList(CBasePlayer *pPlayer)
{
    for (int i = 0; i < 4; i++)                                               // [OK] 4 entradas de 8 bytes a partir de +0xb48
        if (BOTF(this, CBasePlayer *, 0xb48 + 8 * i) == pPlayer)
            return TRUE;
    return FALSE;
}

BOOL CBot::EntIsInFOV(CBaseEntity *pEnt) { return EntIsInFieldOfView(this, pEnt); }   // [OK]
BOOL CBot::EntHeadsToBot(CBaseEntity *pEnt) { return (short)UTIL_GetHeadingPercentage(this, (CBasePlayer *)pEnt) > 64; }   // [OK] (a0, a1) como no decompilado

BOOL CBot::AttackIsBeam(bot_weapon_info_s *pAttack)
{
    return pAttack->iAttack == 10 ? 0 : pAttack->fBeam;                       // [OK] +0x47
}

BOOL CBot::BotCanAscend(void)
{
    // todas as condicoes devem valer [OK] (lidas do assembly)
    if (*((unsigned char *)pev + 0x1a7) & 4)
        return FALSE;
    if (pev->health < 5.0f)
        return FALSE;
    if (((CBasePlayer *)(this))->f_364 || ((CBasePlayer *)(this))->f_334 || ((CBasePlayer *)(this))->f_330 || ((CBasePlayer *)(this))->m_fPoweredUp
        || ((CBasePlayer *)(this))->m_fBlocking || ((CBasePlayer *)(this))->f_340 || ((CBasePlayer *)(this))->f_770 || ((CBasePlayer *)(this))->f_37c
        || ((CBasePlayer *)(this))->m_Melee.f_0f8 || ((CBasePlayer *)(this))->f_6bc)
        return FALSE;
    if (!IsAlive())                                                           // [OK] vtable +0x8c = IsAlive (relocacao)
        return FALSE;
    if (((CBasePlayer *)(this))->f_33c && !((CBasePlayer *)(this))->m_fInPowerStruggle)
        return FALSE;
    if (((CBasePlayer *)(this))->f_350)
        return FALSE;
    if (pev->fuser4 < 100.0f)
        return FALSE;
    return (double)m_iPowerLevel >= (double)m_pClass->GetTransFormPowerLevel();   // [OK] PL >= PL de transformacao
}

void CBot::SetIdealAngles(Vector vecAngles) { BOTF(this, Vector, 0xc10) = vecAngles; }   // [OK]

void CBot::AimToVec(Vector vecTarget)
{
    BOTF(this, Vector, 0xc10) = GetAimAngles(vecTarget);                      // [OK]
}

Vector CBot::GetAimAngles(Vector vecTarget)
{
    Vector vecAng = UTIL_VecToAngles(vecTarget - pev->origin);                // [OK]
    vecAng = WrapAngles(vecAng);
    return vecAng;
}

void CBot::SetSkill(unsigned char ucLevel, bot_skill_s *pSkill)
{
    BOTF(this, char, 0x9fc) = ucLevel;                                        // [OK]
    BOTF(this, bot_skill_s *, 0xa00) = pSkill;
}

void CBot::DeleteCombos(void)
{
    if (BOTF(this, CBotCombo *, 0x1070))
    {
        delete BOTF(this, CBotCombo *, 0x1070);                               // [OK] _._9CBotCombo(p, 3)
        BOTF(this, CBotCombo *, 0x1070) = NULL;
    }
}

void CBot::MakeCombo(EComboType type)
{
    DeleteCombos();                                                           // [OK] apaga o combo anterior
    MakeTask(12);
    BOTF(this, CBotCombo *, 0x1070) = new CBotCombo(this, type);              // [OK] __builtin_new(24)
}

CBasePlayer *CBot::GetBestEnemyFromList(void)
{
    ManageEnemyList();
    CBasePlayer *pBest = BOTF(this, CBasePlayer *, 0xb48);                    // [OK] primeiro da lista
    if (pBest)
    {
        AimAtEnemy(pBest);
        BOTF(this, float, 0xb40) = gpGlobals->time;
        return pBest;
    }
    return NULL;
}

void CBot::ResetMoveSpeed(void)
{
    BOTF(this, Vector, 0xd68) = g_vecZero;                                    // [OK] memset(+0x d68, 0, 12)
    pev->button &= ~0x8;                                                      // [OK]
    pev->button &= ~0x10;
    pev->button &= ~0x200;
    pev->button &= ~0x400;
    pev->button &= ~0x2;
    pev->button &= ~0x4;
}

void CBot::ToggleTurbo(short fOn)
{
    if (!fOn)
        StopTurbo();                                                          // [OK]
    else if (!((CBasePlayer *)(this))->m_fPoweredUp)
        StartTurbo();
}

int CBot::ClassifyAttack(const char *sz)
{
    if (!strcmp(sz, "kiblast") || !strcmp(sz, "scattershot") || !strcmp(sz, "renzoku"))
        return 1;
    if (!strcmp(sz, "blueattack") || !strcmp(sz, "burningattack") || !strcmp(sz, "greenattack")
        || !strcmp(sz, "purpleattack") || !strcmp(sz, "yellowattack"))
        return 2;
    if (!strcmp(sz, "masenko") || !strcmp(sz, "powerbeam"))
        return 3;
    if (!strcmp(sz, "kamehameha") || !strcmp(sz, "gallitgun") || !strcmp(sz, "mouthblast") || !strcmp(sz, "finalflash"))
        return 4;
    if (!strcmp(sz, "bigbang") || !strcmp(sz, "finishingbuster") || !strcmp(sz, "Spirit Bomb")
        || !strcmp(sz, "Special Beam Cannon") || !strcmp(sz, "Death Ball") || !strcmp(sz, "shieldattack")
        || !strcmp(sz, "Kame Torpedo") || !strcmp(sz, "Scattering Beam"))
        return 5;
    if (!strcmp(sz, "Destructo Disc") || !strcmp(sz, "Frieza Disc"))
        return 6;
    return !strcmp(sz, "rock") ? 7 : 8;                                       // [OK]
}

int CBot::TakeDamage(entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType)
{
    int iRet = CBasePlayer::TakeDamage(pevInflictor, pevAttacker, flDamage, bitsDamageType);
    if (iRet)
    {
        BOTF(this, int, 0xabc) = (int)flDamage;                               // [OK] ultimo dano recebido
        BOTF(this, float, 0xab8) = gpGlobals->time;                           // e quando
    }
    return iRet;
}

void CBot::Touch(CBaseEntity *pOther)
{
    BOTF(this, CBaseEntity *, 0xac0) = pOther;                                // [OK] ultimo tocado
    CBaseEntity::Touch(pOther);                                               // [OK] asm 13d340..13d36b: CBaseEntity::Touch inline (m_pfnTouch)
}

void CBot::AddShootDelay(void)
{
    float *pSkill = BOTF(this, float *, 0xa00);
    // [CORRIGIDO] asm 1537be: o original chama RandomFloat e DESCARTA o resultado (fstp st(0), nenhuma gravacao em +0xb74;
    // so Spawn zera +0xb74). O retorno do binario e [[this+0xa04]+0x34], valor sem uso (funcao sem return no original).
    (void)RANDOM_FLOAT(pSkill[0x28 / 4], pSkill[0x2c / 4]);
}

void CBot::SetSwoopButton(void)
{
    if (*(int *)((char *)pev + 0x108) != 11)                                  // [OK] asm 171708: cmp [pev+0x108],0xb
        return;
    int iDir;
    switch (m_Swoop.m_iType)                                                  // [OK] tabela de saltos lida do binario
    {
    case 0:  iDir = 0x20; break;
    case 1:  iDir = 0x40; break;
    case 2:  iDir = 0x2;  break;
    case 3:  iDir = 0x4;  break;
    case 5:  iDir = 0x8;  break;
    default: iDir = 0x10; break;                                              // tipo 4 e invalidos
    }
    SetMoveDir(iDir);
}

void CBot::GoToAnPreviousLocation(void)
{
    // 5 posicoes recentes (16 bytes: pos + instante) a partir de +0x6d4; percorre do mais novo ao mais antigo [OK]
    for (int i = 4; i >= 0; i--)
    {
        char *pEntry = (char *)((CBasePlayer *)this)->f_6d4 + i * 16;
        if (gpGlobals->time - 15.0f < *(float *)(pEntry + 12) && CanReachPoint(*(Vector *)pEntry))
        {
            int iDir = UTIL_EntDir(this, *(Vector *)pEntry);                  // [OK] asm 171817 (Vector por valor)
            ResetMoveSpeed();
            SetMoveDir(iDir);
        }
    }
}

// ---- CBot::BotThink e CheckNecessarilyThings ----
extern char BotManager[];   // [OK] objeto global CBotManager (0x10f8 bytes, ver globals_esf.cpp)
#define g_pBotManager ((char *)BotManager)
#define BM_MSEC()   ((unsigned char)g_pBotManager[0xd38])          // [OK] (int)BotManager+3384 & 0xff

void CBot::BotThink(void)
{
    edict_t *pEdict = pev->pContainingEntity;                      // [OK] pev+0x208
    if (BOTF(this, char, 0x9e8))                                   // fase de entrada: escolhe time/classe
    {
        if (BOTF(this, float, 0x9e4) <= gpGlobals->time)
        {
            if (BOTF(this, int, 0x9ec) == 1)      LetBotJoinTeam();
            else if (BOTF(this, int, 0x9ec) == 2) LetBotPickAClass();
            BOTF(this, float, 0x9e4) = gpGlobals->time + 0.15f;
        }
        g_engfuncs.pfnRunPlayerMove(pEdict, pev->v_angle, (float)GetMaxSpeed(), 0, 0, (unsigned short)pev->button, 0, BM_MSEC());   // [OK] asm 13ce55..13ce96: (edict, &v_angle, GetMaxSpeed, 0, 0, button&0xffff, 0, msec)
        return;
    }

    if (pev->health < 1.0f || *(int *)((char *)pev + 0x170) || ((CBasePlayer *)(this))->f_328)
    {
        if (RANDOM_LONG(1, 100) > 50)
            pev->button = 1;                                       // [OK] morto: clica para renascer
    }
    else if (((CBasePlayer *)(this))->f_348)
    {
        const char *szWish = NULL;
        switch (RANDOM_LONG(1, 3))
        {
        case 1: szWish = "immortality"; break;
        case 2: szWish = "strength";    break;
        case 3: szWish = "friendship";  break;
        }
        g_pGameRules->ClientCommand(this, szWish);   // [OK] g_pGameRules->vtable+0x60 = ClientCommand(CBasePlayer*, const char*): o bot "pede" o desejo ao CTDB
    }
    else
    {
        CBaseEntity *pObj = BOTF(this, CBaseEntity *, 0x728);
        if (pObj && ((CBasePlayer *)(pObj))->f_364)
            MakeCandy(pev->health < 80.0f ? "cookie" : pev->health < 120.0f ? "chocolate" : "donut");   // [OK]
        if (BOTF(this, float, 0xab4) < gpGlobals->time && BOTF(this, float, 0xab4) > 0.0f)
        {
            ToggleTurbo(0);
            BOTF(this, float, 0xab4) = 0;
        }
        BOTF(this, float, 0xd70) = (float)GetMaxSpeed();           // frente = velocidade maxima por padrao
        CheckNecessarilyThings();
        BotSense();
        CheckBotInternalStatus();
        CheckBotMiscThings();
        if (!BOTF(this, CBaseTask *, 0x1064))
            MakeTask(6);                                           // [OK] sem tarefa: movimento normal
        BotPerformTasks();
        BotAim();
        if (!g_pBotManager[0xd48])
            memset((&BOTF(this, char, 0xd68)), 0, 12);
        if (*(int *)((char *)pev + 0x108) == 11 && BOTF(this, float, 0xbfc) != 0.0f)
        {
            if (g_pBotManager[0xd48]) SetSwoopButton();
            else                      ResetMoveSpeed();
        }
        float flMax = (float)GetMaxSpeed();
        if (flMax < BOTF(this, float, 0xd68)) BOTF(this, float, 0xd68) = flMax;
        if (flMax < BOTF(this, float, 0xd70)) BOTF(this, float, 0xd70) = flMax;
        if (BOTF(this, float, 0xd70) > 0)      pev->button |= 0x8;
        else if (BOTF(this, float, 0xd70) < 0) pev->button |= 0x10;
        if (BOTF(this, float, 0xd68) > 0)      pev->button |= 0x400;
        else if (BOTF(this, float, 0xd68) < 0) pev->button |= 0x200;
        BOTF(this, float, 0xd84) = BOTF(this, float, 0xd70);
        pev->maxspeed = (float)GetMaxSpeed();
        g_engfuncs.pfnRunPlayerMove(pEdict, pev->v_angle, BOTF(this, float, 0xd70), BOTF(this, float, 0xd68),
                                    BOTF(this, float, 0xd6c), (unsigned short)pev->button, 0, BM_MSEC());
        BOTF(this, float, 0xd68) = 0;
        BOTF(this, float, 0xd6c) = 0;
        BOTF(this, int, 0xaa4) = 0;
        BOTF(this, int, 0xaa8) = 0;
        return;
    }
    g_engfuncs.pfnRunPlayerMove(pEdict, pev->v_angle, 0, 0, 0, (unsigned short)pev->button, 0, BM_MSEC());   // [OK]
}

// Decide a tarefa necessaria pelo estado do jogador (codigos de tarefa: ver ETaskId em tasks.h).
void CBot::CheckNecessarilyThings(void)
{
    CBaseTask *pTask = BOTF(this, CBaseTask *, 0x1064);
    int iCur = pTask ? pTask->TaskIdentify() : -1;
    int iNew = -1;
    if (((CBasePlayer *)(this))->m_fBlocking && (!pTask || iCur != 2))
        StopBlock();
    BOOL fFreeState = FALSE;                                       // vai para o bloco "L581a82" (sem estado de luta)
    if (((CBasePlayer *)(this))->f_344)
        iNew = 11;                                                 // cego
    else if (((CBasePlayer *)(this))->m_fBlockStruggling)
        iNew = 2;                                                  // bloqueio
    else
    {
        BOOL fSkipWall = (pTask && iCur == 18);
        if (!fSkipWall && (((CBasePlayer *)(this))->f_6c8 || (((CBasePlayer *)(this))->f_37c && ((CBasePlayer *)(this))->m_Melee.m_iThrowState == 3)))
            iNew = 18;                                             // wall jump
        else if (((CBasePlayer *)(this))->f_770)
            iNew = 10;                                             // ascender
        else if (g_pBotManager[0xd4b] || ((CBasePlayer *)(this))->f_364)
            iNew = 20;                                             // parado: ocioso
        else if (!((CBasePlayer *)(this))->f_37c)
            fFreeState = TRUE;
        else
        {
            int iMelee = ((CBasePlayer *)(this))->m_Melee.m_Mode;
            int iSt = ((CBasePlayer *)(this))->m_Melee.m_iThrowState;
            if (iSt == 4)                                          iNew = 20;
            else if (iMelee == 2)                                  iNew = 2;
            else if (iSt == 5)                                     iNew = 28;
            else if (iMelee == 6 || (iSt && iSt != 3))             iNew = 21;
            else if (iMelee == 1)                                  iNew = 8;
            else if ((unsigned)(iMelee - 3) > 1 && iMelee != 7 && iMelee != 8 && iMelee != 11 && iMelee != 9 && iMelee != 10)
            {
                if (*(int *)((char *)pev + 0x108) != 11)
                    fFreeState = TRUE;
                else if (pTask && iCur == 12)
                    fFreeState = TRUE;
                else
                    iNew = 7;                                      // swoop
            }
            else
            {
                if (pTask && iCur == 8)
                    return;
                iNew = 4;                                          // contra-melee
            }
        }
    }
    if (fFreeState)
    {
        if (((CBasePlayer *)(this))->m_fInPowerStruggle || ((CBasePlayer *)(this))->m_fInBlockStruggle)
            iNew = 9;                                              // power struggle
        else
        {
            if (((CBasePlayer *)(this))->f_330 && (!pTask || (iCur != 0 && iCur != 12)))
                StopPowerUp();
            if (!((CBasePlayer *)(this))->f_33c)
                return;
            if (((CBasePlayer *)(this))->m_fInBlockStruggle)
                return;
            CBasePlayerItem *pItem = BOTF(this, CBasePlayerItem *, 0x968);
            if (pItem->m_iId == 10)
                iNew = 14;
            else
            {
                if (!pTask) { MakeTask(15); return; }
                if (iCur == 15 || iCur == 22)
                    return;
                iNew = 15;
            }
        }
    }
    MakeTask(iNew);
}

// ---- CBot::CheckBotInternalStatus / CheckBotMiscThings ----
// A tarefa atual diz quais verificacoes valem (GetBotStatusChecks / GetBotMiscChecks); sem tarefa, todas valem.
#define SKILL_S(b, off) (*(short *)(BOTF(b, char *, 0xa04) + (off)))

void CBot::CheckBotInternalStatus(void)
{
    CBaseTask *pTask = BOTF(this, CBaseTask *, 0x1064);
    int iMask = pTask ? pTask->GetBotStatusChecks() : 0;
    BOOL fAll = !pTask;
    short sAggr = BOTF(this, short, 0xa18);                          // [OK] asm 181d45: cmp WORD [this+0xa18] (lido varias vezes; sem escrita entre eles)

    // 4: carregar poder (PowerUp)
    if (((iMask & 4) || fAll) && BotCanPowerUp())
    {
        int iKi = (int)pev->fuser4;
        if (iKi <= 999 && BOTF(this, float, 0xb10) <= gpGlobals->time && !((CBasePlayer *)(this))->f_330)
        {
            int iThr = 750;
            CBasePlayer *pEnemy = BOT_ENEMY(this);
            if (pEnemy && (pEnemy->pev->origin - pev->origin).Length() < 1250.0f)
            {
                int iLevel = *(int *)(BOTF(this, char *, 0xa04) + 0x34);
                if (iLevel == 1) iThr = 750; else if (iLevel == 0) iThr = 700; else if (iLevel == 2) iThr = 800;
            }
            if (BOTF(this, char, 0x9fc))
                iThr -= BOTF(this, char, 0x9fc) * 80;
            if (sAggr > 59)
            {
                iThr = 20;
                if (sAggr <= 99) iThr = 100;
            }
            if (iKi <= iThr)
            {
                if (iKi > 225 && sAggr > 59 && RANDOM_LONG(1, 100) <= SKILL_S(this, 0x26))
                {
                    MakeCombo((EComboType)37);
                    return;
                }
                if (!BotShouldFallDown())
                {
                    MakeTask(0);
                    StartPowerUp();
                    return;
                }
                MakeCombo((EComboType)8);
                return;
            }
        }
    }
    // 2: voar / pousar
    if ((iMask & 2) || fAll)
    {
        if (BOTF(this, float, 0xa14) < gpGlobals->time)
        {
            BOTF(this, char, 0xa10) = (RANDOM_LONG(1, 100) <= SKILL_S(this, 0x2c)) ? 1 : 0;
            BOTF(this, float, 0xa14) = RANDOM_FLOAT(15.0f, 30.0f) + gpGlobals->time;   // [OK] asm 181ea0..181eca: RandomFloat(15,30)+time
        }
        if (((CBasePlayer *)(this))->m_fFlying)
        {
            if (!BOTF(this, char, 0xa10))
                StopFly();
        }
        else if (BOTF(this, char, 0xa10))
            StartFly();
    }
    // 8: ascender
    if (((iMask & 8) || fAll) && BOTF(this, float, 0xb18) <= gpGlobals->time && BotCanAscend())
    {
        BOTF(this, float, 0xb18) = gpGlobals->time + 0.5f;
        short sChance;
        if (!sAggr || BOTF(this, int, 0xa1c) == 3 || BOTF(this, int, 0xa1c) == 5) sChance = 100;
        else if (sAggr <= 20) sChance = 95;
        else sChance = ((unsigned short)(sAggr - 60) <= 39) ? 30 : 0;
        if (RANDOM_LONG(1, 100) <= sChance)
        {
            if (BotShouldFallDown())
            {
                MakeCombo((EComboType)9);
                return;
            }
            StartAscend();
        }
    }
    // 16: recuperar vida
    if (!((iMask & 16) || fAll))
        return;
    if (*(int *)((char *)pev + 0x20c) != 1)                          // [OK] asm 182010: cmp [pev+0x20c],1
        return;
    if ((int)pev->health > 75)
        return;
    short sChance = 100;
    if (sAggr > 0)
        sChance = (short)(100 - sAggr / 1.5);
    if (RANDOM_LONG(1, 100) > (short)(sChance - (int)pev->health))
        return;
    MakeTask(0x11);
}

void CBot::CheckBotMiscThings(void)
{
    CBaseTask *pTask = BOTF(this, CBaseTask *, 0x1064);
    int iMask = pTask ? pTask->GetBotMiscChecks() : 0;
    BOOL fAll = !pTask;
    int iNew;
    if (((iMask & 2) || fAll) && g_pBotManager[0xd46])
    {
        CBasePlayer *pBest = GetBestEnemyFromList();
        BOT_ENEMY(this) = pBest;
        if (pBest)
        {
            MakeTask(5);                                             // [OK] tem inimigo: combate
            return;
        }
    }
    // conversa (chat do bot)
    if (((iMask & 4) || fAll) && g_pBotManager[0xd4d] && BOTF(this, float, 0xc48) < gpGlobals->time)
    {
        int iRoll = RANDOM_LONG(1, 100);
        if (BOTF(this, float, 0xd5c) < gpGlobals->time)
        {
            if (iRoll <= SKILL_S(this, 0x18))
                ChatClass.LetBotCheckForReply(this);
            BOTF(this, float, 0xd5c) = RANDOM_FLOAT(5.5f, 15.0f) + gpGlobals->time;   // [OK]
        }
        if (BOTF(this, float, 0xd4c) < gpGlobals->time)
        {
            if (iRoll <= SKILL_S(this, 0x18))
                ChatClass.LetBotSaySomething(this);
            BOTF(this, float, 0xd4c) = RANDOM_FLOAT(15.0f, 40.0f) + gpGlobals->time;  // [OK]
        }
    }
    if (((iMask & 16) || fAll) && CheckForHuntEnemy())
        iNew = 29;                                                   // cacar inimigo
    else
    {
        if (!(iMask & 32) && !fAll)
            return;
        if (BOTF(this, float, 0xaec) >= gpGlobals->time)
            return;
        if (BotShouldMakeKameTorps())
            iNew = 19;
        else
        {
            BOTF(this, float, 0xaec) = RANDOM_FLOAT(22.0f, 40.0f) + gpGlobals->time;  // [OK] asm 182331..18235b: RandomFloat(22,40)+time
            return;
        }
    }
    MakeTask(iNew);
}

// ---- mira do bot ----
// Aproxima o angulo atual (cur) do alvo pelo caminho mais curto, com passo limitado. [OK] casos lidos dos gotos do decompilado.
static float BotApproachAngle(float flCur, float flTarget, float flSpeed, float *pDiff)
{
    float flDiff = fabs(flCur - flTarget);
    *pDiff = flDiff;                                                 // [OK] o original deixa |cur-alvo| em st0 (retorno de BotChangePitch/Yaw)
    float flStep = flSpeed * *(float *)(g_pBotManager + 0xd40);      // [OK] BotManager+3392 (escala de tempo)
    if (flStep > flDiff)
        flStep = flDiff;
    BOOL fUp;                                                        // TRUE = soma o passo
    if (flTarget >= 0.0f)
    {
        if (flCur >= 0.0f)  fUp = (flCur <= flTarget);
        else                fUp = !(flCur + 180.0f <= flTarget);     // alvo do outro lado de +-180: gira para tras
    }
    else
    {
        if (flCur >= 0.0f)  fUp = (flCur - 180.0f > flTarget);
        else                fUp = (flCur <= flTarget);
    }
    float flNew = fUp ? flCur + flStep : flCur - flStep;
    if (flNew > 180.0f)  flNew -= 360.0f;
    if (flNew < -180.0f) flNew += 360.0f;
    return flNew;
}

// Retorno: |angulo atual - alvo| antes do passo (asm 0x170492: o st0 que sobra apos o fstp; BotAim guarda em +0xc2c/+0xc28 e HeadToWaypoint compara com 15)
float CBot::BotChangePitch(float flSpeed, float flTarget)
{
    float flDiff;
    pev->v_angle.x = BotApproachAngle(-pev->v_angle.x, flTarget, flSpeed, &flDiff);   // [OK] pitch usa o sinal invertido
    return flDiff;
}

float CBot::BotChangeYaw(float flSpeed, float flTarget)
{
    float flDiff;
    pev->v_angle.y = BotApproachAngle(pev->v_angle.y, flTarget, flSpeed, &flDiff);
    return flDiff;
}

void CBot::BotAim(void)
{
    if (BOTF(this, float, 0xc00) > gpGlobals->time)
        return;
    Vector vecIdeal = BOTF(this, Vector, 0xc10);
    vecIdeal = WrapAngles(vecIdeal);
    if (vecIdeal.y > 180.0f) vecIdeal.y -= 360.0f;
    if (vecIdeal.x > 180.0f) vecIdeal.x -= 360.0f;
    if (BOTF(this, short, 0xba4) > 1)
    {
        vecIdeal = WrapAngles(vecIdeal);                                        // modo rapido: mira instantanea
        pev->v_angle = vecIdeal;
    }
    else
    {
        float *pSkill = BOTF(this, float *, 0xa00);
        float flPitchSpeed = RANDOM_FLOAT(pSkill[2], pSkill[3]);     // [OK] asm 16ff4f..16ffdc: RandomFloat(tbl[2],tbl[3]),(4,5),(6,7),(8,9) nesta ordem
        float flYawSpeed   = RANDOM_FLOAT(pSkill[4], pSkill[5]);
        float flPitchErr   = RANDOM_FLOAT(pSkill[6], pSkill[7]);
        float flYawErr     = RANDOM_FLOAT(pSkill[8], pSkill[9]);
        float flDeltaPitch = fabs(vecIdeal.x + pev->v_angle.x);
        float flDeltaYaw   = fabs(vecIdeal.y - pev->v_angle.y);
        float flNoiseP = 0, flNoiseY = 0;
        if (flPitchErr != 0.0f)
            flNoiseP = RANDOM_LONG(0, 1) ? flPitchErr / 100.0f * flDeltaPitch : -(flPitchErr / 100.0f * flDeltaPitch);   // erro proporcional ao giro
        if (flYawErr != 0.0f)
            flNoiseY = RANDOM_LONG(0, 1) ? flYawErr / 100.0f * flDeltaYaw : -(flYawErr / 100.0f * flDeltaYaw);
        float flRateP = (flDeltaPitch >= 1.0f) ? flDeltaPitch / 70.0f * flPitchSpeed : flPitchSpeed * 0.01f;   // [OK]
        float flRateY = (flDeltaYaw   >= 1.0f) ? flDeltaYaw   / 60.0f * flYawSpeed   : flYawSpeed   * 0.015f;
        vecIdeal.x = UTIL_WrapAngle(flNoiseP + vecIdeal.x);
        vecIdeal.y = UTIL_WrapAngle(flNoiseY + vecIdeal.y);
        BOTF(this, float, 0xc34) = BOTF(this, float, 0xc2c);         // guarda o erro anterior
        BOTF(this, float, 0xc30) = BOTF(this, float, 0xc28);
        BOTF(this, float, 0xc2c) = BotChangePitch(flRateP, vecIdeal.x);   // [OK] asm 0x1701d9: guarda o retorno (erro de angulo)
        BOTF(this, float, 0xc28) = BotChangeYaw(flRateY, vecIdeal.y);       // [OK] asm 0x1701f7
    }
    pev->angles.x = pev->v_angle.x / 3.0f;                           // [OK]
    pev->angles.y = pev->v_angle.y;
    pev->angles.z = 0;
    pev->v_angle.x = -pev->v_angle.x;
}

// ---------------------------------------------------------------------------
// CanAttackPlayer / IsValidEnemy
// ---------------------------------------------------------------------------
BOOL CBot::CanAttackPlayer(CBasePlayer *pPlayer)
{
    char *pSkill = BOTF(this, char *, 0xa04);                                 // [OK]
    if (!(pSkill[0x38] || !((CBasePlayer *)(pPlayer))->f_770))                        // [OK]
        return FALSE;
    if (((CBasePlayer *)(pPlayer))->m_fInPowerStruggle || ((CBasePlayer *)(pPlayer))->m_fBlockStruggling ||             // [OK] asm 153440..15345b
        ((CBasePlayer *)(pPlayer))->m_fInBlockStruggle || ((CBasePlayer *)(pPlayer))->f_350)
        return FALSE;
    if (!pPlayer->IsAlive())                                                  // [OK] vtable +0x8c = IsAlive (relocacao)
        return FALSE;
    if (((CBasePlayer *)(pPlayer))->m_Melee.m_fInAdvMelee)                                            // [OK] asm 15347a
        return FALSE;
    // g_pGameRules->vtbl+0x44 (slot ~16): CanHavePlayerItem-like "FPlayerCanTakeDamage" [OK] asm 153486..153499: vptr+0x44, slot 0x40, args (rules, bot, alvo)
    return g_pGameRules->FPlayerCanTakeDamage(this, pPlayer) ? TRUE : FALSE;
}

BOOL CBot::IsValidEnemy(CBasePlayer *pPlayer)
{
    if (!UTIL_IsValidPlayer(pPlayer, 1, 1))                                   // [OK]
        return FALSE;
    if (g_teamplay && pev->team == pPlayer->pev->team)                        // [OK] +0x1ac
        return FALSE;

    Vector vecTheirEye = pPlayer->EyePosition();                              // [CORRIGIDO] asm 153842..153860: [vptr+0xd0] = EyePosition do alvo,
    Vector vecMyGun = GetGunPosition();                                       //   [vptr+0x1e0] = CBasePlayer::GetGunPosition de this (slots via relocacao)
    float dx = vecTheirEye.x - vecMyGun.x;
    float dy = vecTheirEye.y - vecMyGun.y;
    float flDist = sqrt(dx * dx + dy * dy);                                   // [OK] distancia 2D
    BOOL bNear = (flDist <= 2300.0f || BOT_FASTMODE(this) > 0);               // [OK]

    if (!EntIsInFieldOfView(this, pPlayer) && !bNear)
        return FALSE;

    if (!BOTF(this, char, 0xa20))                                             // [OK]
        return CanReachPoint(pPlayer->pev->origin) == 1;                      // [OK] vtable +0xe4 = FVisible(const Vector&) (relocacao)
    int idx = ENTINDEX(pPlayer->pev->pContainingEntity) - 1;                  // [OK]
    return ((1 << (idx & 31)) & BOTF(this, unsigned int, 0xaa4)) != 0;        // [OK]
}

// ---------------------------------------------------------------------------
// ManageEnemyList: 4 entradas de 8 bytes em +0xb44 {short prioridade; (pad); CBasePlayer* @+4}
// ---------------------------------------------------------------------------
int EnemyPriorityCmp(const void *a, const void *b)                            // [OK] 0x153ed0
{
    return *(const short *)b - *(const short *)a;                             // ordem decrescente
}

void CBot::ManageEnemyList(void)
{
    short *pList = &BOTF(this, short, 0xb44);                                 // [OK]
    #define ENT(i)  (*(CBasePlayer **)((char *)pList + 8 * (i) + 4))
    #define PRI(i)  (*(short *)((char *)pList + 8 * (i)))

    float flBest = 9999.9f;
    for (int n = 0; n < 4; n++)
    {
        BOOL bValid = IsValidEnemy(ENT(n));
        if (!bValid || !CanAttackPlayer(ENT(n)))
        {
            CBasePlayer *pNew = BotFindEnemy();
            if (pNew)
                ENT(n) = pNew;
            else if (!bValid)
            {
                if (UTIL_IsValidPlayer(ENT(n), 0, 1))
                    BOTF(this, CBasePlayer *, 0xb70) = ENT(n);                // [OK] asm 153fc0..153fdf
                ENT(n) = NULL;
            }
        }
    }

    for (int n = 0; n < 4; n++)
    {
        CBasePlayer *pEnt = ENT(n);
        if (!pEnt)
        {
            PRI(n) = -100;                                                    // [OK] 0xff9c
            continue;
        }
        int iPri = 1;
        if (((CBasePlayer *)(pEnt))->f_770)
            iPri = 0;

        BOOL bBotLike = FALSE;
        if (!pEnt->IsNetClient())                                             // [OK] vtable +0xa4 = IsNetClient (relocacao)
            bBotLike = (*((unsigned char *)pEnt->pev + 0x1a5) & 32) != 0;     // [OK] asm 154059: test [pev+0x1a5],0x20
        if (bBotLike)
        {
            CBasePlayer *pTarget = BOTF(pEnt, CBasePlayer *, 0xb6c);          // inimigo do alvo
            if (pTarget != (CBasePlayer *)this && UTIL_IsValidPlayer(pTarget, 1, 1))
                iPri -= 2;
        }
        if (*(int *)((char *)pEnt->pev + 0x108) == 11)                        // [OK] asm 1540a6: cmp [pev+0x108],0xb
            iPri += 2;
        if (((CBasePlayer *)(pEnt))->f_334 || ((CBasePlayer *)(pEnt))->f_338)
            iPri += 2;
        if ((short)UTIL_GetHeadingPercentage(this, pEnt) > 64)
            iPri += 1;
        if (EntIsInFieldOfView(this, pEnt))
            iPri += 1;

        float flDist = (pEnt->pev->origin - pev->origin).Length();            // [OK]
        if (flDist < flBest)
        {
            float flDiff = flBest - flDist;
            iPri = (flDiff > 300.0f ? iPri + 1 : flDiff > 800.0f ? iPri + 2 : iPri + 3);   // [OK] asm 0x154180: diff>300 +1; senao (>800 inalcancavel) +2; senao +3
            flBest = flDist;
        }
        if (flDist < 400.0f)
            iPri += 2;
        else if (flDist < 800.0f)
            iPri += 1;

        if (!CanAttackPlayer(pEnt))
            iPri -= 2;
        PRI(n) = (short)iPri;
    }
    qsort(pList, 4, 8, EnemyPriorityCmp);
    #undef ENT
    #undef PRI
}

// ---------------------------------------------------------------------------
// BotFindEnemy: pontua cada jogador da lista (+0xa24, contagem char em +0xaac)
// ---------------------------------------------------------------------------
CBasePlayer *CBot::BotFindEnemy(void)
{
    if (!*((char *)g_pBotManager + 0xd46))                                    // [OK] BotManager+3398
        return NULL;

    CBasePlayer *pBest = NULL;
    short sBest = -100;                                                       // [OK] 0xff9c
    BOT_ENEMY(this) = NULL;

    if (BOT_ENEMY_DELAY(this) <= gpGlobals->time)
    {
        float *pSkill = BOT_SKILL(this);
        BOT_ENEMY_DELAY(this) = RANDOM_FLOAT(pSkill[0x30 / 4], pSkill[0x34 / 4]) + gpGlobals->time;   // [OK] asm 153a09..153a33: RandomFloat(+0x30,+0x34) + time -> +0xb3c
        if (!BOTF(this, char, 0xa20))
            MakePlayerList();

        if (BOTF(this, char, 0xaac))
        {
            float flNearest = 9000.0f;
            for (int idx = 0; idx < BOTF(this, char, 0xaac); idx++)
            {
                CBasePlayer *pPl = BOTF(this, CBasePlayer *, 0xa24 + idx * 4);   // [OK]
                short sScore = 1;
                if (EnemyIsInList(pPl))
                    continue;
                if (g_teamplay && pev->team == pPl->pev->team)
                    continue;

                Vector vecTheirEye = pPl->EyePosition();                      // [CORRIGIDO] asm 153aec..153b25: EyePosition do alvo ([vptr+0xd0]) e GetGunPosition de this ([vptr+0x1e0])
                Vector vecMyGun = GetGunPosition();
                float dx = vecTheirEye.x - vecMyGun.x;
                float dy = vecTheirEye.y - vecMyGun.y;
                BOOL bNear = (sqrt(dx * dx + dy * dy) <= 2300.0f || BOT_FASTMODE(this) > 0);   // [OK]
                BOOL bSeen = EntIsInFieldOfView(this, pPl);
                BOOL bSeesMe = EntIsInFieldOfView(pPl, this);
                float flDist = (pPl->pev->origin - pev->origin).Length();

                if (!bSeen && !bNear)
                    continue;

                if (flDist < flNearest) { flNearest = flDist; sScore += 2; }
                if (bSeen)   sScore += 2;
                if (bSeesMe) sScore += 2;
                CBasePlayer *pLast = BOTF(this, CBasePlayer *, 0xb70);        // [OK] asm 153ccb..153cf7
                if (pLast && pPl == pLast)
                    sScore += (short)RANDOM_LONG(1, 4);
                if (!CanAttackPlayer(pPl))
                    sScore -= 3;
                if (((CBasePlayer *)(pPl))->f_770)
                    sScore -= (short)RANDOM_LONG(1, 2);
                if (DangerousPlForBot(pPl->m_iPowerLevel))                    // [OK] +0x744
                    if ((int)pev->health <= 29)                               // [OK] pev+0x160
                        sScore -= 1;

                for (int i = 1; i <= gpGlobals->maxClients; i++)              // outros bots que ja miram neste alvo
                {
                    CBasePlayer *pOther = (CBasePlayer *)UTIL_PlayerByIndex(i);
                    if (pOther == (CBasePlayer *)this)
                        continue;
                    if (!UTIL_IsValidPlayer(pOther, 1, 1))
                        continue;
                    BOOL bBotLike = FALSE;
                    if (!pOther->IsNetClient())                               // [OK] vtable +0xa4 = IsNetClient (relocacao)
                        bBotLike = (*((unsigned char *)pOther->pev + 0x1a5) & 32) != 0;
                    if (!bBotLike || !pOther)
                        continue;
                    if (BOTF(pOther, CBasePlayer *, 0xb6c) == pPl)            // [OK] +2924
                    {
                        if (sScore <= 0)
                            break;
                        sScore--;
                    }
                }
                if (sScore > sBest)
                {
                    pBest = pPl;
                    sBest = sScore;
                }
            }
        }
    }
    if (!pBest)
        return NULL;
    BOTF(this, int, 0x1034) = 0;                                              // [OK] asm 153ea3
    BOTF(this, int, 0x1058) = 0;                                              // [OK] asm 153ead
    return pBest;
}

// ---------------------------------------------------------------------------
// Waypoints: bot+0x1008 wp atual, +0x100c..+0x101c historico (5), +0x1004 instante,
// +0x1020 recarga de 10s, +0x1024 wp destino, +0xff8 posicao do wp atual, +0x102c distancia anterior
// ---------------------------------------------------------------------------
BOOL CBot::FindWaypoint(void)
{
    short iTeam = g_teamplay ? (short)pev->team : -1;                         // [OK]
    void *pPath = NULL;
    int iDummy = 0;
    float flDist[3] = { 9999.0f, 9999.0f, 9999.0f };
    int   iWP[3]    = { -1, -1, -1 };
    int  *pCur = &BOTF(this, int, 0x1008);                                    // 0x1008..0x101c = 6 ints

    for (;;)
    {
        int iNode = WaypointFindPath(&pPath, &iDummy, (short)pCur[0], iTeam);
        if (iNode == -1)
            break;
        if (iNode == pCur[0] || iNode == pCur[1] || iNode == pCur[2] ||
            iNode == pCur[3] || iNode == pCur[4] || iNode == pCur[5])
            continue;
        Vector vecWP(waypoints[iNode].x, waypoints[iNode].y, waypoints[iNode].z);
        float flD = (vecWP - pev->origin).Length();
        if (flD < flDist[0])      { flDist[2] = flDist[1]; iWP[2] = iWP[1]; flDist[1] = flDist[0]; iWP[1] = iWP[0]; flDist[0] = flD; iWP[0] = iNode; }
        else if (flD < flDist[1]) { flDist[2] = flDist[1]; iWP[2] = iWP[1]; flDist[1] = flD; iWP[1] = iNode; }
        else if (flD < flDist[2]) { flDist[2] = flD; iWP[2] = iNode; }
    }

    int iPick;
    if (RANDOM_LONG(1, 100) > 20 || BOTF(this, float, 0x1020) > gpGlobals->time)
        iPick = iWP[0];                                                       // [OK] o mais proximo
    else
    {
        BOTF(this, float, 0x1020) = gpGlobals->time + 10.0f;                  // [OK]
        if (iWP[2] != -1)      iPick = iWP[RANDOM_LONG(0, 2)];
        else if (iWP[1] != -1) iPick = iWP[RANDOM_LONG(0, 1)];
        else if (iWP[0] != -1) iPick = iWP[0];
        else return FALSE;
    }
    if (iPick == -1)
        return FALSE;

    pCur[5] = pCur[4]; pCur[4] = pCur[3]; pCur[3] = pCur[2]; pCur[2] = pCur[1]; pCur[1] = pCur[0];
    pCur[0] = iPick;
    BOTF(this, float, 0xff8) = waypoints[iPick].x;
    BOTF(this, float, 0xffc) = waypoints[iPick].y;
    BOTF(this, float, 0x1000) = waypoints[iPick].z;
    BOTF(this, float, 0x1004) = gpGlobals->time;
    return TRUE;                                                              // [OK] asm 170b8c: mov al,1
}

BOOL CBot::HeadToWaypoint(void)
{
    if (BOTF(this, int, 0x1008) == -1)
        return FALSE;
    short iTeam = g_teamplay ? (short)pev->team : -1;                         // [OK]
    BOOL bArrived = FALSE;
    Vector vecWP(BOTF(this, float, 0xff8), BOTF(this, float, 0xffc), BOTF(this, float, 0x1000));
    float flDist = (vecWP - pev->origin).Length();
    float flLast = BOTF(this, float, 0x102c);
    if (1.0f < flLast && flDist > flLast)                                     // [OK] esta se afastando
        bArrived = TRUE;
    if (flDist < 75.0f)
        bArrived = TRUE;
    BOTF(this, float, 0x102c) = flDist;

    if (bArrived)
    {
        BOTF(this, float, 0x102c) = 0;
        if (BOTF(this, int, 0x1024) != -1)
        {
            unsigned short iNext = (unsigned short)WaypointRouteFromTo((short)BOTF(this, int, 0x1008), (short)BOTF(this, int, 0x1024), iTeam);
            if (iNext != 0xffff)
            {
                BOTF(this, int, 0x1008) = iNext;
                BOTF(this, float, 0xff8) = waypoints[iNext].x;
                BOTF(this, float, 0xffc) = waypoints[iNext].y;
                BOTF(this, float, 0x1000) = waypoints[iNext].z;
                BOTF(this, float, 0x1004) = gpGlobals->time;
            }
        }
        else
        {
            int iter = 4;
            for (;;)
            {
                if (FindWaypoint())
                    break;
                if (iter)
                {
                    BOTF(this, int, 0x100c + iter * 4) = -1;          // 4108 + iter*4 [OK]
                    iter--;
                }
                else
                {
                    BOTF(this, int, 0x1008) = -1;
                    for (int i = 0; i <= 4; i++)
                        BOTF(this, int, 0x100c + i * 4) = -1;
                    return FALSE;
                }
            }
        }
    }

    Vector vecTarget(BOTF(this, float, 0xff8), BOTF(this, float, 0xffc), BOTF(this, float, 0x1000));
    Vector vecAngles = GetAimAngles(vecTarget);
    BOTF(this, Vector, 0xc10) = vecAngles;                                    // [OK] angulos ideais
    if ((15.0f < BOTF(this, float, 0xc28) && 15.0f < BOTF(this, float, 0xc30)) ||
        (15.0f < BOTF(this, float, 0xc2c) && 15.0f < BOTF(this, float, 0xc34)))
        ResetMoveSpeed();
    return TRUE;
}

// ---------------------------------------------------------------------------
// CheckStrafe: bot+0xd60 proximo instante, +0xd64 direcao (0 = esquerda, 1 = direita, 2 = nenhuma), +0xd68 movimento lateral
// ---------------------------------------------------------------------------
extern BOOL CheckForCollide(edict_t *pEdict, int iDir, float flDist);        // [OK] 0x17d330 CheckForCollide__FP7edict_sif

void CBot::CheckStrafe(void)
{
    float flSpeed = (float)GetMaxSpeed();
    if (flSpeed == 0.0f)
        return;

    int &iStrafe = BOTF(this, int, 0xd64);
    float &flNext = BOTF(this, float, 0xd60);
    if (iStrafe == 0)      BOTF(this, float, 0xd68) = -flSpeed;               // [OK]
    else if (iStrafe == 1) BOTF(this, float, 0xd68) = flSpeed;

    if (flNext > gpGlobals->time)
        return;
    iStrafe = 2;
    flNext = gpGlobals->time + 0.8;                                          // [OK]

    BOOL bA = CheckForCollide(pev->pContainingEntity, 2, 70.0f);              // [OK] 0x428c0000 = 70.0
    BOOL bB = CheckForCollide(pev->pContainingEntity, 4, 70.0f);
    if (bA && !bB)
    {
        iStrafe = 1;
        flNext = gpGlobals->time + RANDOM_FLOAT(0.3f, 0.7f);                  // [OK] asm 1705a4..1705c2: RandomFloat(0.3f, 0.7f)
        return;
    }
    if (!bA && bB)
    {
        iStrafe = 0;
    }
    else
    {
        // livre dos dois lados (ou preso nos dois): desvia de companheiros de time proximos
        if (!g_teamplay)
            return;
        if (!BOTF(this, char, 0xa20))
            MakePlayerList();
        CBasePlayer *pNear = NULL;
        float flNearest = 400.0f;
        for (int i = 0; i < BOTF(this, char, 0xaac); i++)
        {
            CBasePlayer *pPl = BOTF(this, CBasePlayer *, 0xa24 + i * 4);
            if (pev->team != pPl->pev->team)
                continue;
            float flD = (pPl->pev->origin - pev->origin).Length();
            if (flD <= 400.0f && ((short)UTIL_GetHeadingPercentage(this, pPl) > 64 || EntIsInFieldOfView(this, pPl)))
                if (flD < flNearest) { flNearest = flD; pNear = pPl; }
        }
        if (!pNear)
            return;
        int iDir = UTIL_EntDir(this, pNear->pev->origin);
        if (!(iDir & 2) && ((iDir & 4) || RANDOM_LONG(0, 1)))
            iStrafe = 0;
        else
            iStrafe = 1;
    }
    flNext = gpGlobals->time + RANDOM_FLOAT(0.3f, 0.7f);                      // [OK] asm 1705a4..1705c2 (cauda comum)
}

BOOL CBot::BotCanPowerUp(void)
{
    if (*((unsigned char *)pev + 0x1a7) & 4)                                  // [OK]
        return FALSE;
    static const int s_off[] = { 0x364, 0x330, 0x334, 0x33c };                // [OK] asm 13dc12..13dc2d
    for (int i = 0; i < 4; i++)
        if (BOTF(this, int, s_off[i]))
            return FALSE;
    if (!IsAlive())                                                           // [OK] vtable +0x8c = IsAlive (relocacao)
        return FALSE;
    static const int s_off2[] = { 0x328, 0x340, 0x770, 0x37c, 0x478, 0x6bc };
    for (int i = 0; i < 6; i++)
        if (BOTF(this, int, s_off2[i]))
            return FALSE;
    return TRUE;
}

BOOL CBot::BotShouldFallDown(void)
{
    if ((unsigned short)(BOTF(this, unsigned short, 0xa18) - 60) > 98)        // [OK] estado fora de 60..158
        return FALSE;
    RANDOM_LONG(1, 100);                                                      // [OK] resultado descartado (chamada original mantida)
    if (RANDOM_LONG(1, 100) > BOTF(BOTF(this, char *, 0xa04), short, 0x2e))   // [OK] asm 174aac: movsx WORD [skill+0x2e]
        return FALSE;
    CBasePlayer *pEnemy = BOT_ENEMY(this);
    int iMode = BOTF(this, int, 0xa1c);
    if ((iMode == 3 || iMode == 5) && pEnemy)
    {
        float flDist = (pEnemy->pev->origin - pev->origin).Length();
        if (!(flDist >= 1000.0f || pev->origin.z - 350.0 <= pEnemy->pev->origin.z))
            return FALSE;                                                     // inimigo perto e abaixo: nao cair
    }
    return CheckForCollide(pev->pContainingEntity, 64, 1200.0f) ? FALSE : TRUE;   // [OK]
}

extern CBaseEntity *UTIL_GetLastAttackFromPlayer(CBasePlayer *pPlayer);       // [OK] retorno tem pev em +0
extern Vector GetNearestCollision(CBaseEntity *pEnt, float flRange);          // [OK] 0x17f610; retorno por ponteiro oculto ([ebp+8]), ent [ebp+0xc], float [ebp+0x10]

// bBeam: TRUE = usar o ultimo ataque lancado contra o bot; FALSE = o proprio bot. [OK] retorna TRUE se achou colisao
BOOL CBot::BotCanBeamJump(short bBeam)
{
    CBaseEntity *pAttack = NULL;
    if (bBeam)
    {
        if (!((CBasePlayer *)(this))->f_33c)
            return FALSE;
        pAttack = UTIL_GetLastAttackFromPlayer(this);
        if (!pAttack)
            return FALSE;
    }
    Vector vecHit = GetNearestCollision(pAttack ? pAttack : (CBaseEntity *)this, 200.0f);   // [OK] asm 174d4a: 200.0f; alvo = pAttack ou this
    if (vecHit == g_vecZero)
        return FALSE;
    BOTF(this, Vector, 0xb24) = vecHit;                                       // [OK]
    BOTF(this, Vector, 0xc10) = GetAimAngles(vecHit);                         // [OK]
    return TRUE;
}

BOOL CBot::BotShouldMakeKameTorps(void)
{
    if (!*((char *)g_pBotManager + 0xd47) || !*((char *)g_pBotManager + 0xd46))   // [OK] BotManager+3399/+3398
        return FALSE;
    if (!HasWeapons())
        return FALSE;
    RANDOM_LONG(1, 100);                                                      // [OK] resultado descartado
    if (RANDOM_LONG(1, 100) > BOTF(BOTF(this, char *, 0xa04), short, 0x10))   // [OK]
        return FALSE;
    void *pClass = BOTF(this, void *, 0x764);
    if ((*(int (**)(void *))(*(char **)pClass + 52))(pClass) != 2)            // [OK] vtable +0x34 da classe == 2
        return FALSE;

    for (int i = 1; i <= gpGlobals->maxClients; i++)
    {
        CBasePlayer *pPl = (CBasePlayer *)UTIL_PlayerByIndex(i);
        if (!UTIL_IsValidPlayer(pPl, 1, 1))
            continue;
        float flDist = (pPl->pev->origin - pev->origin).Length();
        if (flDist > 5000.0f)                                                 // [OK]
            continue;
        if (g_teamplay && pev->team == pPl->pev->team && flDist < 2300.0f)    // [OK] mesmo time e perto: ignora
            continue;
        if (flDist < 2300.0f)
            return TRUE;                                                      // [OK]
    }

    if (g_teamplay)
    {
        if (!BOTF(this, char, 0xa20))
            MakePlayerList();
        for (int i = 0; i < BOTF(this, char, 0xaac); i++)
        {
            CBasePlayer *pMate = BOTF(this, CBasePlayer *, 0xa24 + i * 4);
            BOOL bBotLike = FALSE;
            if (!pMate->IsNetClient())                                        // [OK] vtable +0xa4 = IsNetClient (relocacao)
                bBotLike = (*((unsigned char *)pMate->pev + 0x1a5) & 32) != 0;
            if (bBotLike && pev->team == pMate->pev->team && pMate &&
                UTIL_IsValidPlayer(BOTF(pMate, CBasePlayer *, 0xb6c), 1, 1))  // aliado com inimigo valido
                return TRUE;
        }
    }
    return FALSE;
}


void CBot::AimAtEnemy(CBasePlayer *pEnemy)
{
    float flDist = (pEnemy->pev->origin - pev->origin).Length();              // [OK]
    float flSpeed = pEnemy->pev->velocity.Length();                           // [OK] pev+0x20
    float flLead = 0.0f;
    if (flSpeed + 35.0f < flDist)                                             // [OK]
    {
        BOOL bIs11 = (*(int *)((char *)pev + 0x108) == 11);                   // [OK] asm 153640: cmp [pev+0x108],0xb
        char cSkill = BOTF(this, char, 0x9fc);
        if (cSkill == 0)      flLead = bIs11 ? RANDOM_FLOAT(0.6f, 1.1f) : RANDOM_FLOAT(0.2f, 0.4f);   // [OK] constantes lidas da GOT
        else if (cSkill == 1) flLead = bIs11 ? RANDOM_FLOAT(0.4f, 0.8f) : RANDOM_FLOAT(0.1f, 0.2f);
    }
    Vector vecAim = pEnemy->pev->origin;
    if (flLead > 0.0f)
        vecAim = PredictEntityPos(pEnemy, flLead, 1);
    BOTF(this, Vector, 0xc10) = GetAimAngles(vecAim);                         // [OK]
}

// ---------------------------------------------------------------------------
// CheckForHuntEnemy: escolhe um jogador para cacar. Bot: +0x1034 alvo, +0x1024 wp destino, +0x1008 wp atual,
// +0x1038 ultima posicao conhecida (x,y,z,tempo), +0x1048 anterior, +0x105c ultima distancia, +0x1058 recarga.
// Jogador: historico de 5 posicoes {x,y,z,tempo} de 16 bytes em +0x6d4.
// ---------------------------------------------------------------------------

BOOL CBot::CheckForHuntEnemy(void)
{
    if (!((CBasePlayer *)(this))->m_fFlying || !*((char *)g_pBotManager + 0xd46) || BOTF(this, float, 0x1058) > gpGlobals->time)   // [OK] asm 1542ab..1542e3
        return FALSE;
    BOTF(this, float, 0x1058) = gpGlobals->time + 1.25f;                      // [OK]

    CBasePlayer *pTarget = NULL;
    Vector vecMe = pev->origin;
    unsigned short wpTarget = 0xffff;                                         // wp proximo do alvo
    unsigned short wpMe = 0xffff;                                             // wp proximo do bot
    unsigned short sBestIdx = 0xffff, sBestScore = 0;                         // melhor ponto do historico
    float flBest = 9999.9f, flBestTrail = 9999.9f;

    if (num_waypoints)
    {
        Vector v = pev->origin;
        wpMe = WaypointFindNearest(v, pev->pContainingEntity, 1750.0f, g_teamplay ? pev->team : -1);   // [OK]
    }

    for (int i = 1; i <= gpGlobals->maxClients; i++)
    {
        CBasePlayer *pPl = (CBasePlayer *)UTIL_PlayerByIndex(i);
        if (pPl == (CBasePlayer *)this)
            continue;
        if (!(UTIL_IsValidPlayer(pPl, 1, 1) && (!g_teamplay || pev->team != pPl->pev->team)))
            continue;
        float flDist = (pPl->pev->origin - pev->origin).Length();
        if (flDist > flBest)
            continue;

        if (wpMe != 0xffff)
        {
            Vector v = pPl->pev->origin;
            unsigned short wpPl = WaypointFindNearest(v, pPl->pev->pContainingEntity, 750.0f, pev->team);
            if (wpPl != 0xffff && (unsigned short)WaypointRouteFromTo(wpMe, wpPl, pev->team) != 0xffff)
            {
                wpTarget = wpPl;                                              // alvo alcancavel por waypoints
                flBest = flDist;
                pTarget = pPl;
                continue;
            }
        }

        for (int k = 4; k >= 0; k--)                                          // historico de posicoes do alvo
        {
            float *pPos = &((CBasePlayer *)(pPl))->f_6d4[k][0];
            Vector vecTrail(pPos[0], pPos[1], pPos[2]);
            if (gpGlobals->time - 15.0 > pPos[3])
                continue;
            float flD = (vecTrail - vecMe).Length();
            if (flD > 6000.0 || flD < 300.0)
                continue;
            unsigned short sScore = 1;
            if (flD < flBest)      { flBest = flD; sScore = 2; }
            if (flD < flBestTrail) { flBestTrail = flD; sScore += 1; }
            BOOL bSame = (pPos[0] == BOTF(this, float, 0x1048) && pPos[1] == BOTF(this, float, 0x104c) && pPos[2] == BOTF(this, float, 0x1050));
            if (!bSame && sScore >= sBestScore && CanReachPoint(vecTrail))    // [OK] vtable +0xe4 = FVisible(const Vector&) (relocacao)
            {
                sBestScore = sScore;
                sBestIdx = k;
                wpTarget = 0xffff;
                pTarget = pPl;
            }
        }
    }

    if (!pTarget)
        return FALSE;
    BOTF(this, CBasePlayer *, 0x1034) = pTarget;
    if (wpTarget != 0xffff)
    {
        BOTF(this, int, 0x1024) = wpTarget;
        BOTF(this, int, 0x1008) = wpMe;
    }
    else if (sBestIdx != 0xffff)
    {
        for (int j = 0; j < 4; j++)                                           // 0x1038.. -> 0x1048..
            BOTF(this, int, 0x1048 + j * 4) = BOTF(this, int, 0x1038 + j * 4);
        float *pPos = &((CBasePlayer *)(pTarget))->f_6d4[sBestIdx][0];
        for (int j = 0; j < 4; j++)
            BOTF(this, float, 0x1038 + j * 4) = pPos[j];
        BOTF(this, int, 0x105c) = 0;
        Vector vecLast(BOTF(this, float, 0x1038), BOTF(this, float, 0x103c), BOTF(this, float, 0x1040));
        BOTF(this, Vector, 0xc10) = GetAimAngles(vecLast);                    // [OK]
        ToggleTurbo(1);
    }
    else
        return FALSE;                                                         // [CORRIGIDO] asm 1547f7..1548f2: nenhum indice valido -> al = 0
    return TRUE;                                                              // [OK] asm 1547e9/1548ee: al = 1
}

// ---------------------------------------------------------------------------
// BotCombatMovement: a cada ~1s testa 3 inclinacoes (0, -30, +30) x 5 guinadas (-90,-45,0,45,90) com
// UTIL_TraceHull de 10000 unidades e escolhe a direcao mais livre. +0xb64 proximo teste, +0xb68 mascara de direcao
// (2 esq, 4 dir, 8 tras, 0x10 frente; 0x20/0x40 = inclinacao vertical escolhida i==1/i==2, asm 17161b/17162d; semantica exata desconhecida).
// Tabelas de salto: 0x171270 (guinada por j) e 0x171650 (mascara por j), lidas do assembly.
// ---------------------------------------------------------------------------
void CBot::BotCombatMovement(void)
{
    CBasePlayer *pEnemy = BOT_ENEMY(this);
    if (!pEnemy)
        return;
    if ((float)GetMaxSpeed() == 0.0f)                                         // [OK]
        return;
    if (!*((char *)g_pBotManager + 0xd48))                                    // [OK] BotManager+3400
        return;

    short &sDirMask = BOTF(this, short, 0xb68);
    float &flNext = BOTF(this, float, 0xb64);

    float flDist = (pEnemy->pev->origin - pev->origin).Length();              // [OK]
    if (BOTF(this, char, 0x9fc) > 2 && !EntIsInFieldOfView(this, pEnemy))     // [OK] nivel > 2 e inimigo fora do campo de visao
    {
        ResetMoveSpeed();
        sDirMask = 0;
    }

    float flBest = 0;
    int iBestI = 0, iBestJ = 0;
    BOOL bCanPitch = !((CBasePlayer *)(this))->f_334;                                 // [CORRIGIDO] asm 171153: cmp [esi+0x334],0 / sete (era 0x320)
    if (flNext < gpGlobals->time)
    {
        BOOL bClose = RANDOM_FLOAT(1300.0f, 1600.0f) > flDist;                // [OK] asm 0x1711a4: fcomp + sete (sorteio > distancia)
        Vector vecOrigin = EyePosition();                                     // [CORRIGIDO] asm 1711a4..1711e4: chamada virtual [vptr+0xd0] = EyePosition (vtable de CBaseEntity, slot confirmado por relocacao); copia unica antes dos lacos

        static const float s_flYaw[5] = { -90.0f, -45.0f, 0.0f, 45.0f, 90.0f };   // [OK] tabela de salto
        for (int i = 0; i <= 2; i++)
        {
            float flPitch;
            if (i == 0)       flPitch = 0;
            else if (i == 1) { if (!bCanPitch) continue; flPitch = -30.0f; }
            else              flPitch = 30.0f;

            for (int j = 0; j <= 4; j++)
            {
                Vector vecAng = pev->v_angle;
                vecAng.y = UTIL_WrapAngle(s_flYaw[j] + vecAng.y);             // [OK]
                vecAng.x = UTIL_WrapAngle(flPitch);
                UTIL_MakeVectors(vecAng);
                vecOrigin = bClose ? vecOrigin - gpGlobals->v_forward * 10000.0f
                                   : vecOrigin + gpGlobals->v_forward * 10000.0f;   // [CORRIGIDO] asm 171358..171417: acumula em vecOrigin ([ebp-0x4c]) a cada iteracao (bug do original)
                const Vector &vecEnd = vecOrigin;
                TraceResult tr;
                UTIL_TraceHull(pev->origin + pev->view_ofs, vecEnd, dont_ignore_monsters, human_hull, pev->pContainingEntity, &tr);   // [OK]
                float flFree = (pev->origin - tr.vecEndPos).Length();                // [CORRIGIDO] asm 17147b..1714c0: pev->origin - tr.vecEndPos ([ebp-0x90])
                if (flFree > flBest)
                {
                    flBest = flFree;
                    iBestI = i;
                    iBestJ = j;
                }
            }
        }
        sDirMask = 0;
        flNext = gpGlobals->time + RANDOM_FLOAT(0.8f, 1.2f);                  // [OK] asm 0x1715ff: random + time -> +0xb64
        if (iBestI == 1)      sDirMask |= 0x20;
        else if (iBestI == 2) sDirMask |= 0x40;
        switch (iBestJ)                                                       // [OK] tabela de salto 0x171650
        {
        case 0: sDirMask |= 2; break;
        case 1: sDirMask |= 2; sDirMask |= bClose ? 8 : 0x10; break;
        case 2: sDirMask |= bClose ? 8 : 0x10; break;
        case 3: sDirMask |= 4; sDirMask |= bClose ? 8 : 0x10; break;
        case 4: sDirMask |= 4; break;
        }
    }
    ResetMoveSpeed();
    SetMoveDir(sDirMask);
    CheckStrafe();
}

// ---------------------------------------------------------------------------
// Lista de combos: +0xb8c -> { head, tail }, no = { dado, prox, ant }
// ---------------------------------------------------------------------------
struct combo_list_s { combo_node_s *pHead; combo_node_s *pTail; };

void CBot::ClearMeleeComboList(void)
{
    combo_list_s *pList = BOTF(this, combo_list_s *, 0xb8c);
    if (!pList)
        return;
    while (pList->pHead && pList->pHead->pData)                               // [OK] remove cabeca ate esvaziar
    {
        combo_node_s *pNode = pList->pHead;
        void *pData = pNode->pData;
        if (pNode == pList->pTail)
            pList->pTail = pNode->pNext;
        pList->pHead = pNode->pNext;
        if (pList->pHead)
            pList->pHead->pPrev = NULL;
        pNode->pNext = NULL;
        delete pNode;
        delete (char *)pData;
    }
    combo_node_s *p = pList->pHead;                                           // sobras (dado nulo)
    while (p)
    {
        combo_node_s *pDel = p;
        p = p->pNext;
        pDel->pNext = NULL;
        pDel->pPrev = NULL;
        delete pDel;
    }
    pList->pTail = NULL;
    pList->pHead = NULL;
    delete pList;
    BOTF(this, combo_list_s *, 0xb8c) = NULL;
}

// Define quanto tempo carregar o combo (+0xb90) e quais botoes/direcoes usar (+0xb9c mascara, +0xb94/+0xb98 botao)
int CBot::SetComboChargeButton(MELEE_STRENGTH iStrength, int iButtons)
{
    CPlayerMelee *pMelee = &((CBasePlayer *)this)->m_Melee;            // [OK] a3 + 896
    float *pVals = (float *)pMelee->GetSkillValues();
    float r0 = RANDOM_FLOAT(pVals[0], pVals[1]);                              // [OK] asm 155e8a..155f0b: (v[0],v[1]), (v[1],v[2]), (v[2],v[3])
    float r1 = RANDOM_FLOAT(pVals[1], pVals[2]);
    float r2 = RANDOM_FLOAT(pVals[2], pVals[3]);
    float flCharge = 0;
    if (iStrength == 0)      flCharge = r0;
    else if (iStrength == 1) flCharge = r1;
    else if (iStrength == 2) flCharge = r2;
    else flCharge = BOTF(this, float, 0xb90);                                 // sem mudanca
    BOTF(this, float, 0xb90) = flCharge + gpGlobals->time;
    BOTF(this, int, 0xb9c) = 0;
    BOTF(this, int, 0xb98) = BOTF(this, int, 0xb94);
    BOTF(this, float, 0xba0) = gpGlobals->time + 0.15f;                       // [OK]
    if (iButtons & 0x8)   { SetMoveDir(16); BOTF(this, int, 0xb9c) |= 0x8; }
    if (iButtons & 0x10)  { SetMoveDir(8);  BOTF(this, int, 0xb9c) |= 0x10; }
    if (iButtons & 0x200) { SetMoveDir(2);  BOTF(this, int, 0xb9c) |= 0x200; }
    if (iButtons & 0x400) { SetMoveDir(4);  BOTF(this, int, 0xb9c) |= 0x400; }
    if (iButtons & 0x1)   BOTF(this, int, 0xb94) = 1;
    if (iButtons & 0x800) BOTF(this, int, 0xb94) = 0x800;
    return iButtons;
}


// Ataque inimigo ("magic_attack") mais proximo dentro de [flMin, flMax], de frente, visivel e alcancavel
CBaseEntity *CBot::GetNearestHostileAttack(float flMinDist, float flMaxDist)
{
    CBaseEntity *pEnt = NULL;
    CBaseEntity *pBest = NULL;
    float flBest = 9999.9f;
    for (;;)
    {
        pEnt = UTIL_FindEntityByString(pEnt, "globalname", "magic_attack");   // [OK]
        if (!pEnt)
            break;
        if (IsNull(pEnt))
            continue;
        if (g_teamplay && pEnt->pev->owner && !IsNull(pEnt->pev->owner) &&
            pEnt->pev->owner->v.team == pev->team)                            // [OK] ataque do proprio time
            continue;
        float flDist = (pEnt->pev->origin - pev->origin).Length();
        if (flDist < flMinDist || flDist > flMaxDist)
            continue;
        if (flDist > flBest || (short)UTIL_GetHeadingPercentage(this, pEnt) <= 64 ||
            (BOTF(this, char, 0x9fc) && !EntIsInFieldOfView(this, pEnt)) ||
            !CanReachPoint(pEnt->pev->origin))                                // [OK] vtable +0xe4 = FVisible(const Vector&) (relocacao)
            continue;
        pBest = pEnt;
        flBest = flDist;
    }
    return pBest;
}

// ---------------------------------------------------------------------------
// CheckSBotStuff: "super bot". Tabela no BotManager: entrada (nivel-1)*16 a partir de +0x10c4 (4292):
//   +0 short regen de ki (0xffff = encher), +2 short regen de vida (0xffff = encher), +4 int power level, +8 int renderamt (-1 = pulsar)
// Bot: +0xba4 nivel, +0xbac proxima rodada, +0xbb0 short alfa, +0xbb2 short passo do pulso, +0x1060 flag de time.
// ---------------------------------------------------------------------------
void CBot::CheckSBotStuff(void)
{
    char *pEntry = (char *)g_pBotManager + 4292 + (BOTF(this, short, 0xba4) - 1) * 16;   // [OK]
    short &sAlpha = BOTF(this, short, 0xbb0);
    short &sStep = BOTF(this, short, 0xbb2);

    if (pev->renderfx != 19)
        pev->rendermode = 2;                                                  // [OK] pev+0x148
    if (*(int *)(pEntry + 8) == -1)
    {
        if (pev->renderfx != 19)                                              // pulso de transparencia
        {
            if (sAlpha <= 19)       sStep = 1;
            else if (sAlpha > 254)  sStep = -1;
            sAlpha += sStep * 3;
            if (sAlpha > 0xff)      sAlpha = 0xff;
            else if (sAlpha < 0)    sAlpha = 0;
            pev->renderamt = (float)sAlpha;                                   // [OK] pev+0x14c
        }
    }
    else if (pev->renderfx != 19)
        pev->renderamt = (float)*(int *)(pEntry + 8);

    if (BOTF(this, float, 0xbac) < gpGlobals->time)
    {
        BOTF(this, float, 0xbac) = gpGlobals->time + 1.0f;                    // [OK]
        int iPL = *(int *)(pEntry + 4);
        if (m_iPowerLevel < iPL)
        {
            SetPowerLevel(iPL);
            SetMaxPowerLevel(iPL);
        }
        int iKi = (int)pev->fuser4;                                           // [OK] ki
        if (iKi <= 999)
        {
            if (*(unsigned short *)pEntry == 0xffff)
                iKi = 1000;
            else
            {
                iKi += *(short *)pEntry;
                if (iKi > 1000) iKi = 1000;
            }
            pev->fuser4 = (float)iKi;
        }
        int iHealth = (int)pev->health;
        int iMax = ((CBasePlayer *)(this))->f_24c;                                    // [OK] asm 13ca1b: [this+0x24c]
        if (iHealth < iMax)
        {
            if (*(unsigned short *)(pEntry + 2) == 0xffff)
                pev->health = (float)iMax;
            else
            {
                iHealth = (short)(int)((double)*(short *)(pEntry + 2) + pev->health);   // [CORRIGIDO] asm 13ca96: movsx dx (trunca p/ short antes de comparar)
                if (iHealth > iMax) iHealth = (short)iMax;
                pev->health = (float)iHealth;
            }
        }
    }

    if (pev->team != 2)                                                       // [OK] SBots ficam no time 2 (Good)
    {
        BOTF(this, short, 0x1060) = 2;
        g_pGameRules->ClientCommand(this, "jointeam");                        // [OK] gamerules vptr(+0x44) slot +0x60 = ClientCommand (relocacao)
    }

    char szTag[32];
    sprintf(szTag, "[SBot%i]", BOTF(this, short, 0xba4));                     // [OK]
    char szName[32];
    memset(szName, 0, sizeof(szName));
    strncpy(szName, STRING(pev->netname), sizeof(szName) - 1);
    BOOL bHasTag = strstr(szName, szTag) != NULL;
    if (strncmp(szTag, STRING(pev->netname), 7) != 0 && !bHasTag)             // [OK] poe o prefixo no nome
    {
        char szNew[64];
        char *pInfo = g_engfuncs.pfnGetInfoKeyBuffer(pev->pContainingEntity);
        int iIdx = g_engfuncs.pfnIndexOfEdict(pev->pContainingEntity);
        sprintf(szNew, "%s%s", szTag, STRING(pev->netname));
        g_engfuncs.pfnSetClientKeyValue(iIdx, pInfo, "name", szNew);
    }
}

// ---------------------------------------------------------------------------
// Dragon Balls. Bot: +0xb30 esfera alvo, +0xb34 proxima checagem, +0x760 (carregando esfera), +0x1024 wp destino
// ---------------------------------------------------------------------------
extern Vector GatherDBPosForTeamGood, GatherDBPosForTeamEvil;                 // [OK] pontos de reuniao das esferas por time
extern BOOL UTIL_DBsAreGathered(void);                                        // [OK] 0x17f120
extern BOOL UTIL_DBsAreActive(void);                                          // [OK] 0x17f170

static Vector *GatherPosForTeam(CBot *pBot)
{
    return (pBot->pev->team == 1) ? &GatherDBPosForTeamGood : &GatherDBPosForTeamEvil;   // [OK] literal do original
}

void CBot::CheckDragonBalls(void)
{
    if (BOTF(this, float, 0xb34) <= gpGlobals->time)
    {
        BOTF(this, float, 0xb34) = gpGlobals->time + 0.75f;                   // [OK]
        if (UTIL_DBsAreGathered())
            SearchGatheredSpot();
        else if (((CBasePlayer *)(this))->f_760)
            SearchDBGatherSpot();
        else if (!BOT_ENEMY(this))
            SearchDragonBall();
    }
}

short CBot::SearchNearestWPForDBSpot(void)
{
    if (GatherDBPosForTeamGood == g_vecZero)
        return -1;
    if (GatherDBPosForTeamEvil == g_vecZero)
        return -1;
    Vector vecPos = *GatherPosForTeam(this);
    return WaypointFindNearest(vecPos, pev->pContainingEntity, 1000.0f, pev->team);   // [OK]
}

BOOL CBot::SearchDBGatherSpot(void)
{
    if (GatherDBPosForTeamGood == g_vecZero)
        return FALSE;
    if (GatherDBPosForTeamEvil == g_vecZero || !((CBasePlayer *)(this))->f_760)
        return FALSE;
    if (CanReachPoint(*GatherPosForTeam(this)))                               // [OK] vtable +0xe4 = FVisible(const Vector&) (relocacao)
        return TRUE;
    short iWP = -1;
    if (num_waypoints)
        iWP = SearchNearestWPForDBSpot();
    if (iWP != -1)
    {
        Vector vecPos = pev->origin;
        short iMine = WaypointFindNearest(vecPos, pev->pContainingEntity, 1750.0f, pev->team);
        if (iMine != -1 && (unsigned short)WaypointRouteFromTo(iMine, iWP, pev->team) != 0xffff)
        {
            BOTF(this, int, 0x1024) = iWP;
            return TRUE;
        }
    }
    return FALSE;
}

BOOL CBot::SearchGatheredSpot(void)
{
    if (BOTF(this, char, 0xb39))                                              // [OK] asm 169f88
        return FALSE;
    CBaseEntity *pBall = UTIL_FindEntityByClassname(NULL, "dragonball");
    if (IsNull(pBall))
        return FALSE;
    Vector vecBall = pBall->pev->origin;
    if (CanReachPoint(vecBall))
    {
        BOTF(this, CBaseEntity *, 0xb30) = pBall;
        return TRUE;
    }
    short iBall = -1;
    if (num_waypoints)
    {
        Vector v = vecBall;
        iBall = WaypointFindNearest(v, pev->pContainingEntity, 1750.0f, pev->team);
    }
    if (iBall != -1)
    {
        Vector vecMe = pev->origin;
        short iMine = WaypointFindNearest(vecMe, pev->pContainingEntity, 1750.0f, pev->team);
        if (iMine != -1 && (unsigned short)WaypointRouteFromTo(iMine, iBall, pev->team) != 0xffff)
        {
            BOTF(this, int, 0x1024) = iBall;
            BOTF(this, CBaseEntity *, 0xb30) = pBall;
            return TRUE;
        }
    }
    return FALSE;
}

BOOL CBot::SearchDragonBall(void)
{
    if (!g_teamplay)
        return FALSE;
    if (CVAR_GET_FLOAT("mp_gamemode") != 2.0f)                                // [OK]
        return FALSE;
    if (((CBasePlayer *)(this))->f_760)
        return TRUE;
    if (UTIL_DBsAreGathered() || !UTIL_DBsAreActive())
        return FALSE;

    CBaseEntity *pEnt = NULL, *pBest = NULL;
    float flBest = 9999.9f;
    short iBestWP = -1, iBallWP = -1, iMyWP = -1;
    Vector vecGather = *GatherPosForTeam(this);
    if (num_waypoints)
    {
        Vector v = pev->origin;
        iMyWP = WaypointFindNearest(v, pev->pContainingEntity, 1750.0f, pev->team);
    }
    for (;;)
    {
        pEnt = UTIL_FindEntityByClassname(pEnt, "dragonball");
        if (!pEnt)
            break;
        if (IsNull(pEnt))
            continue;
        float flDist = (pEnt->pev->origin - pev->origin).Length();
        if (flDist >= flBest)
            continue;
        if ((pEnt->pev->origin - vecGather).Length() < 1000.0f)               // [OK] esfera ja esta no ponto de reuniao
            continue;
        if (!CanReachPoint(pEnt->pev->origin))                                // [OK] vtable +0xe4 = FVisible(const Vector&) (relocacao)
        {
            if (iMyWP == -1)
                continue;
            Vector v = pEnt->pev->origin;
            iBallWP = WaypointFindNearest(v, pEnt->pev->pContainingEntity, 750.0f, pev->team);
            if (iBallWP == -1 || (unsigned short)WaypointRouteFromTo(iMyWP, iBallWP, pev->team) == 0xffff)
                continue;
        }
        flBest = flDist;
        pBest = pEnt;
        if (iBallWP != -1)
            iBestWP = iBallWP;
        iBallWP = -1;
    }
    if (!pBest)
        return FALSE;
    BOTF(this, CBaseEntity *, 0xb30) = pBest;
    if (iBestWP == -1)
        BOTF(this, Vector, 0xc10) = GetAimAngles(pBest->pev->origin);         // [OK]
    else
        BOTF(this, int, 0x1024) = iBestWP;
    return TRUE;
}

// ---------------------------------------------------------------------------
// MakePlayerList: +0xa24 lista de ate 32 jogadores visiveis, +0xaac contagem, +0xaa4 mascara "alcancavel", +0xaa8 mascara "ja checado",
// +0xa20 lista valida. Se o jogador e bot, a lista dele e atualizada em espelho.
// ---------------------------------------------------------------------------
void CBot::MakePlayerList(void)
{
    int iMe = g_engfuncs.pfnIndexOfEdict(pev->pContainingEntity);
    for (int i = 0; i <= 31; i++)
        BOTF(this, CBasePlayer *, 0xa24 + i * 4) = NULL;
    BOTF(this, char, 0xaac) = 0;
    unsigned int uMyBit = 1u << ((iMe - 1) & 31);

    for (int i = 1; i <= gpGlobals->maxClients; i++)
    {
        CBasePlayer *pPl = (CBasePlayer *)UTIL_PlayerByIndex(i);
        unsigned int uBit = 1u << ((i - 1) & 31);
        unsigned int &uChecked = BOTF(this, unsigned int, 0xaa8);
        unsigned int &uReach = BOTF(this, unsigned int, 0xaa4);
        if (uBit & uChecked)                                                  // ja calculado (por outro bot)
        {
            if (uBit & uReach)
            {
                BOTF(this, CBasePlayer *, 0xa24 + BOTF(this, char, 0xaac) * 4) = pPl;
                BOTF(this, char, 0xaac)++;
            }
            continue;
        }
        if ((CBasePlayer *)this == pPl || !UTIL_IsValidPlayer(pPl, 1, 1))
            continue;

        BOOL bBotLike = FALSE;
        if (!pPl->IsNetClient())                                              // [OK] vtable +0xa4 = IsNetClient (relocacao)
            bBotLike = (*((unsigned char *)pPl->pev + 0x1a5) & 32) != 0;
        if (bBotLike && pPl)
            BOTF(pPl, unsigned int, 0xaa8) |= uMyBit;                         // espelha: o outro bot tambem ja checou este par
        uChecked |= uBit;
        if (CanReachPoint(pPl->pev->origin))                                  // [OK] vtable +0xe4 = FVisible(const Vector&) (relocacao)
        {
            BOTF(this, CBasePlayer *, 0xa24 + BOTF(this, char, 0xaac) * 4) = pPl;
            BOTF(this, char, 0xaac)++;
            uReach |= uBit;
            if (bBotLike)
                BOTF(pPl, unsigned int, 0xaa4) |= uMyBit;
        }
    }
    BOTF(this, char, 0xa20) = 1;
}

// SenseHit: quando o bot e atingido (+0xab8 = instante do golpe) preenche o danger_info_s
void CBot::SenseHit(danger_info_s &Danger)
{
    if (!(gpGlobals->time - 0.5f < BOTF(this, float, 0xab8)))                 // [OK] golpe nos ultimos 0.5s
        return;
    char *pSkill = BOTF(this, char *, 0xa04);
    Danger.m_iDanger = 175;                                                   // [OK] 0xaf
    int iLevel = BOTF(pSkill, int, 0x34);
    if (iLevel == 0)      Danger.m_iDanger = (short)(int)((float)Danger.m_iDanger * 0.85f);   // [OK]
    else if (iLevel == 2) Danger.m_iDanger = (short)(int)((float)Danger.m_iDanger * 1.25f);
    Danger.m_fl0  = (float)BOTF(pSkill, short, 0x26) * 1.75f;                 // [OK]
    Danger.m_fl4  = (float)BOTF(pSkill, short, 0x28) * 0.2f;
    Danger.m_fl8  = 0.01f;
    Danger.m_flC  = (float)BOTF(pSkill, short, 0x30) * 0.3f;
    Danger.m_fl10 = (float)BOTF(pSkill, short, 0x2e) * 0.3f;
    Danger.m_cFlags[0] = Danger.m_cFlags[1] = Danger.m_cFlags[2] = 0;
    BOTF(this, float, 0xab8) = 0;
}

// LetBotJoinTeam: +0x1060 time desejado (1 ou 2, senao -1 = escolher o menos populoso), +0x9ec estagio de entrada
void CBot::LetBotJoinTeam(void)
{
    short &sTeam = BOTF(this, short, 0x1060);
    if ((unsigned short)(sTeam - 1) > 1)
        sTeam = -1;
    if (sTeam == -1)
    {
        int iTeam1 = 0, iTeam2 = 0;
        for (int i = 1; i <= gpGlobals->maxClients; i++)
        {
            CBasePlayer *pPl = (CBasePlayer *)UTIL_PlayerByIndex(i);
            if (!UTIL_IsValidPlayer(pPl, 0, 0))
                continue;
            if (pPl->pev->team == 1)      iTeam1++;
            else if (pPl->pev->team == 2) iTeam2++;
        }
        if (iTeam1 > iTeam2)      sTeam = 2;
        else if (iTeam1 < iTeam2) sTeam = 1;
        else                      sTeam = RANDOM_LONG(1, 2);                  // [OK]
    }
    g_pGameRules->ClientCommand(this, "jointeam");                            // [OK] gamerules vptr(+0x44) slot +0x60 = ClientCommand (relocacao)
    BOTF(this, int, 0x9ec) = 2;
}

// ---------------------------------------------------------------------------
// CreateInit(sTeam, sClass, sSkillLevel, sPersonality, sSBotLevel). Tabelas no BotManager (+0xd14 personalidades de 60 bytes,
// +0xf2c niveis de 68 bytes, +0x1084 SBot de 16 bytes).
// ---------------------------------------------------------------------------
void CBot::CreateInit(short sTeam, short sClass, short sLevel, short sPersonality, short sSBot)
{
    *((unsigned char *)pev + 0x1a5) |= 32;                                    // [OK] marca como bot (usado por IsNetClient/bot-like)
    BOTF(this, float, 0x9f8) = gpGlobals->time;
    BOTF(this, char, 0x9e8) = 1;
    BOTF(this, float, 0x9e4) = gpGlobals->time + 0.15f;                       // [OK]
    BOTF(this, int, 0x9ec) = g_teamplay ? 1 : 2;                              // [OK] estagio de entrada
    BOTF(this, char, 0x9e0) = 0;
    BOTF(this, int, 0xb70) = 0;
    BOTF(this, int, 0xd50) = 0;
    BOTF(this, char *, 0xa00) = (char *)g_pBotManager + 3884 + 0x44 * sLevel;  // [OK] tabela de habilidade
    BOTF(this, char, 0x9fc) = (char)sLevel - 1;
    BOTF(this, short, 0x1060) = -1;
    BOTF(this, short, 0x9f0) = -1;
    if ((unsigned short)(sTeam - 1) <= 1) BOTF(this, short, 0x1060) = sTeam;
    if ((unsigned short)(sClass - 1) <= 8) BOTF(this, short, 0x9f0) = sClass;
    if ((unsigned short)(sPersonality - 1) > 8)
    {
        short sDef = *(short *)((char *)g_pBotManager + 3948);
        sPersonality = ((unsigned short)(sDef - 1) <= 8) ? sDef : (short)RANDOM_LONG(1, 9);
    }
    BOTF(this, int *, 0xa04) = (int *)((char *)g_pBotManager + 3348 + 60 * sPersonality);   // [OK]
    BOTF(this, int, 0xaa8) = 0;
    BOTF(this, int, 0xaa4) = 0;
    BOTF(this, int, 0x1064) = 0;
    BOTF(this, int, 0xb8c) = 0;
    BOTF(this, int, 0x1070) = 0;
    if (sSBot > 3)
        sSBot = RANDOM_LONG(1, 3);
    BOTF(this, short, 0xba4) = sSBot;
    if (sSBot > 0)                                                            // [CORRIGIDO] asm 13b17f: test di,di; jle
        BOTF(this, char *, 0xba8) = (char *)g_pBotManager + 4292 + 16 * sSBot;
    BOTF(this, char, 0xa08) = 0;
}

// ---------------------------------------------------------------------------
// Spawn: zera todo o estado de decisao do bot
// ---------------------------------------------------------------------------
void CBot::Spawn(void)
{
    CBasePlayer::Spawn();
    pev->flags = 8200;                                                        // [OK] pev+0x1a4 = 0x2008
    BOTF(this, int, 0xae8) = 0;
    BOTF(this, float, 0x9f4) = gpGlobals->time;
    BOTF(this, short, 0xb68) = 0;
    BOTF(this, int, 0xb64) = 0;
    BOTF(this, int, 0xac0) = 0;
    BOTF(this, char, 0xb1c) = 0;
    BOTF(this, int, 0xaec) = 0;
    BOTF(this, int, 0xaf4) = 0;
    BOTF(this, int, 0xb30) = 0;
    BOTF(this, int, 0xb34) = 0;
    BOTF(this, char, 0xb38) = 0;
    BOTF(this, char, 0xb39) = 0;
    BOTF(this, int, 0xbb8) = 0;
    BOTF(this, int, 0xbbc) = 0;
    BOTF(this, int, 0x1068) = 33;                                             // [OK] nenhuma tarefa pendente
    KillCurrentTask();
    BOTF(this, int, 0xafc) = 0;
    BOTF(this, int, 0xb3c) = 0;                                              // 2876
    BOTF(this, int, 0xb40) = 0;                                               // 2880
    BOTF(this, short, 0xaf8) = 0;
    memset(&BOTF(this, char, 0xb44), 0, 32);                                       // [OK] lista de inimigos
    memset(&BOTF(this, char, 0xa24), 0, 128);                                      // [OK] lista de jogadores
    BOTF(this, char, 0xa20) = 0;
    BOTF(this, char, 0xaac) = 0;
    BOTF(this, short, 0xb00) = 0;
    BOTF(this, int, 0xff4) = 0;
    BOTF(this, short, 0xa18) = 0;
    BOTF(this, int, 0xa1c) = 0;
    BOTF(this, int, 0xc00) = 0;

    Vector vecAng = pev->v_angle;
    vecAng = WrapAngles(vecAng);
    BOTF(this, Vector, 0xc10) = vecAng;
    BOTF(this, Vector, 0xc1c) = vecAng;
    BOTF(this, int, 0xc28) = 0;
    BOTF(this, int, 0xc2c) = 0;
    BOTF(this, int, 0xbe4) = 0;
    BOTF(this, Vector, 0xbe8) = g_vecZero;
    BOTF(this, int, 0xbf4) = 0;
    ClearMeleeComboList();
    memset(&BOTF(this, char, 0xb90), 0, 20);                                       // [OK] 0xb90.. estado de carga de combo
    BOTF(this, Vector, 0xb24) = g_vecZero;
    DeleteCombos();
    BOTF(this, int, 0xab0) = 0;
    BOTF(this, int, 0x1034) = 0;
    BOTF(this, int, 0x1058) = 0;
    BOTF(this, Vector, 0x1038) = Vector(0, 0, 0);
    BOTF(this, int, 0x1044) = 0;
    BOTF(this, int, 0x105c) = 0;
    BOTF(this, char, 0xc44) = 0;
    BOTF(this, int, 0xc48) = 0;
    BOTF(this, char, 0xc4c) = 0;
    BOTF(this, float, 0xd4c) = gpGlobals->time;
    BOTF(this, float, 0xd5c) = gpGlobals->time;
    BOTF(this, char, 0xd54) = 0;
    BOTF(this, int, 0xd58) = 0;
    ResetMoveSpeed();
    BOTF(this, int, 0xd64) = 2;
    BOTF(this, int, 0xab8) = 0;
    BOTF(this, int, 0xabc) = 0;
    BOTF(this, int, 0xb08) = 0;
    BOTF(this, int, 0xb0c) = 0;
    BOTF(this, int, 0xab4) = 0;
    BOTF(this, int, 0xb10) = 0;
    BOTF(this, float, 0xd74) = 9999.0f;
    BOTF(this, float, 0xd78) = 9999.0f;
    BOTF(this, float, 0xd7c) = 9999.0f;
    BOTF(this, int, 0xd84) = 0;
    BOTF(this, int, 0xd88) = 0;
    BOTF(this, int, 0x1030) = 0;
    BOTF(this, int, 0xff0) = (RANDOM_LONG(1, 100) <= 50) ? 0 : 1;
    BOTF(this, int, 0xb6c) = 0;
    BOTF(this, int, 0xb74) = 0;
    BOTF(this, int, 0xb78) = 0;
    BOTF(this, int, 0xb80) = 0;
    BOTF(this, int, 0xb20) = 0;
    BOTF(this, int, 0xbac) = 0;
    BOTF(this, short, 0xbb0) = 0xff;
    BOTF(this, short, 0xbb2) = -1;
    BOTF(this, int, 0xbb4) = 0;
    BOTF(this, int, 0xbb8) = 0;
    BOTF(this, int, 0xbbc) = 0;
    BOTF(this, int, 0x1030) = 0;
    BOTF(this, Vector, 0xff8) = Vector(0, 0, 0);
    BOTF(this, int, 0x1004) = 0;
    memset((&BOTF(this, char, 0x1008)), -1, 24);                                    // [OK] wp atual + historico = -1
    BOTF(this, float, 0x1020) = gpGlobals->time;
    BOTF(this, int, 0x1024) = -1;
    BOTF(this, int, 0x1028) = 0;
    BOTF(this, int, 0x102c) = 0;
}

// ---------------------------------------------------------------------------
// Pequenas funcoes de waypoint/melee
// ---------------------------------------------------------------------------
BOOL CBot::CurrentWPIsValid(void)
{
    int iWP = BOTF(this, int, 0x1008);
    if (iWP != -1 && BOTF(this, float, 0x1004) + 5.0 >= gpGlobals->time)      // [OK] wp atual escolhido ha menos de 5s
    {
        Vector vecWP(waypoints[iWP].x, waypoints[iWP].y, waypoints[iWP].z);
        return CanReachPoint(vecWP) == 1;                                     // [OK] vtable +0xe4 = FVisible(const Vector&) (relocacao)
    }
    return FALSE;
}

BOOL CBot::ReachedGoalWP(void)
{
    int iCur = BOTF(this, int, 0x1008), iGoal = BOTF(this, int, 0x1024);
    if (iCur == -1 || iGoal == -1 || iCur != iGoal)
        return FALSE;
    BOOL bReached = FALSE;
    Vector vecWP(waypoints[iCur].x, waypoints[iCur].y, waypoints[iCur].z);
    if ((vecWP - pev->origin).Length() < 50.0f && CanReachPoint(vecWP))       // [OK]
        bReached = TRUE;
    return bReached;                                                          // [OK] asm 170f76: mov al,[ebp-0x61]
}

// cosseno entre a direcao frontal do bot (angles) e a direcao 2D ate o inimigo
BOOL CBot::EnemyIsInMeleeRange(CBasePlayer *pEnemy)
{
    // hl.dll 0x10081910 / Linux 0x154a40: retorna BOOL (dot < 0.9), nao o proprio dot
    UTIL_MakeVectors(pev->angles);                                            // [OK] pev+0x50
    float dx = pEnemy->pev->origin.x - pev->origin.x;
    float dy = pEnemy->pev->origin.y - pev->origin.y;
    float flLen = sqrt(dx * dx + dy * dy);
    float nx = 0, ny = 0;
    if (flLen != 0.0f)
    {
        float flInv = 1.0f / flLen;                                           // original multiplica por 1/len (fdiv 1.0, fmul)
        nx = dx * flInv;
        ny = dy * flInv;
    }
    float flDot = nx * gpGlobals->v_forward.x + ny * gpGlobals->v_forward.y;
    return (double)flDot < 0.9;                                               // fcomp QWORD 0.9 em 0x100c71e8
}

void CBot::SenseSurroundingSounds(danger_info_s &Danger) { }                  // [OK] vazia no original

BOOL CBot::CanMeleeKickPlayer(CBasePlayer *pPlayer)
{
    // hl.dll 0x10081f60 / Linux 0x159a80: o resultado e NEGADO — vale 1 a menos que o alvo esteja no campo de visao
    // E consiga atacar o bot em melee (pPlayer->CanMelee(this) != 0)
    return !(EntIsInFieldOfView(this, pPlayer) && pPlayer->CanMelee(this));
}

extern void UTIL_HostSay(CBasePlayer *pPlayer, int iTeamOnly, char *pText);   // [OK] __FP11CBasePlayeriPc
extern void UTIL_DamagePlayer(CBasePlayer *pAttacker, CBasePlayer *pVictim, const char *szWeapon, float flDamage);   // [OK] __FP11CBasePlayerT0PCcf
extern void UTIL_DrawBeamToAll(Vector vecStart, Vector vecEnd, int a, int b, int c, int r, int g, int bl, int d);

// Laser do super bot: gasta 110 de ki, cura 2 de vida do bot e causa 2 de dano; desenha o feixe a cada chamada
void CBot::ShootHealthBeam(CBasePlayer *pTarget)
{
    if ((int)pev->fuser4 <= 109)                                              // [OK] ki pev+0x260... (fuser4)
        return;
    if (BOTF(this, float, 0xbb8) < gpGlobals->time)
    {
        BOTF(this, float, 0xbb8) = gpGlobals->time + 0.1;                    // [OK]
        UseKi(110);
        pev->health += 2.0f;
        UTIL_DamagePlayer(this, pTarget, "Super bot laser", 2.0f);            // [OK]
    }
    if (BOTF(this, float, 0xbb4) > gpGlobals->time)                           // [OK] ainda em recarga: sem feixe
        return;
    UTIL_DrawBeamToAll(EyePosition(), pTarget->pev->origin, 40, 20, 125, 255, 255, 250, 0);   // [CORRIGIDO] asm 1549d7..1549df: inicio = EyePosition() virtual (+0xd0) de this; [OK] asm 154a07..154a23: (40,20,125,255,255,250,0)
}

void CBot::BotPreThink(void)
{
    *((unsigned char *)pev + 0x1a5) |= 32;                                    // [OK]
    pev->button = 0;                                                          // [OK] pev+0x180
    BOTF(this, char, 0xa20) = 0;                                              // lista de jogadores invalida a cada quadro
    BOTF(this, char, 0xaac) = 0;
    if (!BOTF(this, char, 0xac4))                                             // [OK] guarda o nome original
        strcpy(&BOTF(this, char, 0xac4), STRING(pev->netname));
    if (gpGlobals->time - BOTF(this, float, 0x9f4) < 2.5f && BOTF(this, int, 0xd50))   // [OK]
    {
        ChatClass.LetBotWhine(this, BOTF(this, CBasePlayer *, 0xd50));   // [OK] 2o argumento = quem atacou
        BOTF(this, int, 0xd50) = 0;
    }
    if (BOTF(this, char, 0xc44) && BOTF(this, float, 0xc48) < gpGlobals->time)
    {
        BOTF(this, char, 0xc44) = 0;
        if (*((char *)g_pBotManager + 0xd4d))                                 // [OK] chat ligado
            UTIL_HostSay(this, 0, &BOTF(this, char, 0xc4c));
    }
    if (BOTF(this, short, 0xba4) > 0)                                         // hl.dll 0x10079635: cmp WORD [esi+0xb90],0 / jg -> CheckSBotStuff (sem indice, nao chama)
        CheckSBotStuff();
}

// ---------------------------------------------------------------------------
// MakeMeleeComboList: sorteia 1 de 2 sequencias fixas de passos {tipo, mascara de botoes}
// ---------------------------------------------------------------------------
struct combo_step_s { int iKind; int iButtons; };                             // [OK] 8 bytes

static void ComboListAdd(combo_list_s *pList, int iKind, int iButtons)
{
    combo_step_s *pStep = new combo_step_s;
    pStep->iKind = iKind;
    pStep->iButtons = iButtons;
    combo_node_s *pNode = new combo_node_s;
    pNode->pNext = NULL;
    pNode->pPrev = NULL;
    pNode->pData = pStep;
    if (!pList->pHead)
        pList->pHead = pList->pTail = pNode;
    else
    {
        pList->pTail->pNext = pNode;
        pNode->pPrev = pList->pTail;
        pList->pTail = pNode;
    }
}

void CBot::MakeMeleeComboList(void)
{
    ClearMeleeComboList();
    combo_list_s *pList = new combo_list_s;
    pList->pHead = NULL;
    pList->pTail = NULL;
    BOTF(this, combo_list_s *, 0xb8c) = pList;
    int iSeq = RANDOM_LONG(1, 2);
    if (iSeq == 1)
    {
        ComboListAdd(pList, 0, 0x11);                                         // [OK] valores lidos do decompilado
        ComboListAdd(pList, 0, 0x211);
        ComboListAdd(pList, 0, 0x201);
    }
    else if (iSeq == 2)
    {
        ComboListAdd(pList, 0, 0x11);
        ComboListAdd(pList, 0, 0x411);
        ComboListAdd(pList, 0, 0x401);
        ComboListAdd(pList, 1, 0xa00);
    }
}

// ---------------------------------------------------------------------------
// ChargeMeleeCombo: +0xb8c lista de passos, +0xb90 proximo instante, +0xb94/+0xb98 botao, +0xb9c mascara, +0xba0 instante
// ---------------------------------------------------------------------------
void CBot::ChargeMeleeCombo(void)
{
    combo_list_s *pList = BOTF(this, combo_list_s *, 0xb8c);
    if (!pList)
    {
        if (BOTF(this, float, 0xb90) < gpGlobals->time)
        {
            int iButtons = 0;
            int iRoll = RANDOM_LONG(1, 2);
            if (iRoll == 1)      iButtons = 1;
            else if (iRoll == 2) iButtons = 0x800;

            int w0 = 50, w1 = 50, w2 = 50;                                    // pesos: fraco / medio / forte
            if (BOTF(this, char, 0x9fc) > 2)
            {
                w0 = 75;
                w1 = 25;
            }
            else
            {
                float flStun = 0.0f;
                CBasePlayer *pEnemy = ((CBasePlayer *)(this))->m_Melee.m_pDefender;       // [OK] asm 1561c1..1561d4: [this+0x4a8]+0x380 -> GetStunTime
                if (pEnemy)
                    flStun = (&((CBasePlayer *)pEnemy)->m_Melee)->GetStunTime();
                if (flStun > 0.0f)
                {
                    CPlayerMelee *pMe = &((CBasePlayer *)this)->m_Melee;
                    float flLeft = flStun - pMe->TotalCmbTime();              // [OK] asm 0x156200: fsubr -> flStun - TotalCmbTime
                    float *pVals = (float *)pMe->GetSkillValues();
                    if (flLeft <= pVals[3])
                        w2 = 150;
                }
            }
            int iLevel = BOTF(BOTF(this, char *, 0xa04), int, 0x34);
            if (iLevel == 2)      w2 = (int)((double)w2 * 1.2);
            else if (iLevel == 0) w0 = (int)((double)w0 * 1.2);

            int iTotal = w0 + w1 + w2;
            int iPick = RANDOM_LONG(0, iTotal);                               // [OK] FindSelection: faixas [lo, lo+peso)
            MELEE_STRENGTH iStrength = (MELEE_STRENGTH)0;
            int iLo = 0;
            int aW[3] = { w0, w1, w2 };
            for (int i = 0; i < 3; i++)
            {
                if (aW[i] && iPick >= iLo && iPick < iLo + aW[i])
                {
                    iStrength = (MELEE_STRENGTH)i;
                    break;
                }
                iLo += aW[i];
            }

            int iDir = RANDOM_LONG(0, 2);
            if (iDir == 0)      iButtons |= 8;
            else if (iDir == 1) iButtons |= 16;
            int iSide = RANDOM_LONG(0, (iDir == 2) ? 1 : 2);                  // [CORRIGIDO] asm 156861..156887: iDir==2 -> (0,1), senao (0,2)
            if (iSide == 0)      iButtons |= 0x200;
            else if (iSide == 1) iButtons |= 0x400;
            SetComboChargeButton(iStrength, iButtons);
        }
    }
    else if (BOTF(this, float, 0xb90) < gpGlobals->time && pList->pHead)      // proximo passo do combo
    {
        combo_node_s *pNode = pList->pHead;
        combo_step_s *pStep = (combo_step_s *)pNode->pData;
        if (pNode == pList->pTail)
            pList->pTail = pNode->pNext;
        pList->pHead = pNode->pNext;
        if (pList->pHead)
            pList->pHead->pPrev = NULL;
        pNode->pNext = NULL;
        delete pNode;
        SetComboChargeButton((MELEE_STRENGTH)pStep->iKind, pStep->iButtons);
        delete pStep;
    }

    pev->button = BOTF(this, int, 0xb9c);                                     // [OK] pev+0x180
    if (BOTF(this, float, 0xba0) > gpGlobals->time)
        pev->button |= BOTF(this, int, 0xb98);
    else
        pev->button |= BOTF(this, int, 0xb94);
}

#include <iostream>
// [CORRIGIDO] asm 13b3c8..13b3d8 (LetBotPickAClass): IsValidClass e chamada VIRTUAL (vptr em gamerules+0x44, slot +0x100),
// nao a implementacao base de CGameRules (CHalfLifeMultiplay/CHalfLifeTeamplay sobrescrevem).
static BOOL GameRules_IsValidClass(void *pRules, const char *szClass, CBasePlayer *pPlayer)
{
    void **vt = *(void ***)((char *)pRules + 0x44);
    return ((BOOL (*)(void *, const char *, CBasePlayer *))vt[0x100 / 4])(pRules, szClass, pPlayer);
}


// LetBotPickAClass: usa a classe preferida (+0x9f0, 1..9) se valida; senao sorteia entre as classes permitidas (peso 50 cada)
void CBot::LetBotPickAClass(void)
{
    static const char *s_szClasses[9] = { "buu", "goku", "gohan", "krillin", "frieza", "piccolo", "trunks", "vegeta", "cell" };   // [OK] tabela de salto 0x13b32c
    const char *szClass = NULL;
    short sPref = BOTF(this, short, 0x9f0);
    if ((unsigned short)(sPref - 1) <= 8)
        szClass = s_szClasses[sPref - 1];

    if (szClass && GameRules_IsValidClass(g_pGameRules, szClass, this))
        ChangeClass(szClass);
    else
    {
        int iTotal = 0;
        const char *aszOk[9];
        int aLo[9];
        int nOk = 0;
        for (int i = 0; i < 9; i++)                                           // [OK] ordem do original: buu, goku, gohan, krillin, frieza, piccolo, trunks, vegeta, cell
            if (GameRules_IsValidClass(g_pGameRules, s_szClasses[i], this))
            {
                aszOk[nOk] = s_szClasses[i];
                aLo[nOk] = iTotal;
                nOk++;
                iTotal += 50;
            }
        int iPick = RANDOM_LONG(0, iTotal);
        szClass = NULL;
        for (int i = 0; i < nOk; i++)                                         // FindSelection: faixa [lo, lo+50)
            if (iPick >= aLo[i] && iPick < aLo[i] + 50)
            {
                szClass = aszOk[i];
                break;
            }
        if (szClass && GameRules_IsValidClass(g_pGameRules, szClass, this))
            ChangeClass(szClass);
        else
            std::cout << "Error: Bot " << STRING(pev->netname) << " couldn't pick a class!\n";   // [OK]
    }
    BOTF(this, char, 0x9e8) = 0;
    if (RANDOM_LONG(1, 100) > 50)
        return;
    ChatClass.LetBotSayAWelcomeSentence(this);
}

// ---------------------------------------------------------------------------
// Esquiva durante o swoop. Retorno 38 = nenhuma tarefa nova.
// bot: +0xbe4 modo (1 = deriva), +0xbe8/+0xbec deriva, +0xbf4 proxima checagem, +0xc10/+0xc14 angulos ideais, +0xff0 lado preferido
// ---------------------------------------------------------------------------
void CBot::MakeAvoidSwoopTask(void)
{
    short sDir = GetBestEscapeSwoopDir(RANDOM_LONG(0, 1) != 0);               // [OK]
    switch (sDir)
    {
    case 8:  MakeCombo((EComboType)3); break;
    case 2:  MakeCombo((EComboType)0); break;
    case 4:  MakeCombo((EComboType)1); break;
    case 32: MakeCombo((EComboType)4); break;
    case 64: MakeCombo((EComboType)5); break;
    default: break;                                                           // [OK] nada
    }
}

EComboType CBot::AvoidAttacksWhileSwoop(void)
{
    if (BOTF(this, float, 0xbf4) > gpGlobals->time)
        return (EComboType)38;
    BOTF(this, float, 0xbf4) = gpGlobals->time + 0.15f;                       // [OK]
    CBaseEntity *pAttack = GetNearestHostileAttack(50.0f, 2250.0f);           // [OK]
    if (!pAttack)
        return (EComboType)38;

    float flDist = (pAttack->pev->origin - pev->origin).Length();
    if (flDist > 350.0f && BOTF(BOTF(this, char *, 0xa00), char, 0x40))       // [OK]
    {
        EComboType iTask = MakeAttackAvoidChainSwoop();
        if (iTask != 38)
            return iTask;                                                     // [OK] asm 154ca1..154ca4: eax != 0x26 -> retorna eax
    }
    float &flPitch = BOTF(this, float, 0xc10);
    float &flYaw = BOTF(this, float, 0xc14);
    if (BOTF(this, int, 0xbe4) != 1)
    {
        if (!BOTF(this, int, 0xff0))
            flYaw = UTIL_WrapAngle(RANDOM_FLOAT(85.0f, 95.0f) + flYaw);       // [OK] asm 0x154d8e: ff0==0 soma, senao subtrai
        else
            flYaw = UTIL_WrapAngle(flYaw - RANDOM_FLOAT(85.0f, 95.0f));
    }
    else if (BOTF(this, float, 0xbe8) < 0.0f)
        flPitch = UTIL_WrapAngle(flPitch - RANDOM_FLOAT(85.0f, 95.0f));
    else if (BOTF(this, float, 0xbe8) > 0.0f)
        flPitch = UTIL_WrapAngle(RANDOM_FLOAT(85.0f, 95.0f) + flPitch);
    else if (BOTF(this, float, 0xbec) < 0.0f)
        flYaw = UTIL_WrapAngle(flYaw - RANDOM_FLOAT(85.0f, 95.0f));
    else if (BOTF(this, float, 0xbec) > 0.0f)
        flYaw = UTIL_WrapAngle(RANDOM_FLOAT(85.0f, 95.0f) + flYaw);
    return (EComboType)38;
}

// ---------------------------------------------------------------------------
// GetBestEscapeSwoopDir: testa 750 unidades em cima/baixo/direita/esquerda (e atras se bBack); pontua por espaco livre (fracao*10),
// penaliza direcoes que se aproximam do inimigo previsto e a direcao de outros jogadores.
// Retorno: 32 cima, 64 baixo, 4 direita, 2 esquerda, 8 atras (mascaras de UTIL_EntDir)
// ---------------------------------------------------------------------------
short CBot::GetBestEscapeSwoopDir(bool bBack)
{
    Vector vecMe = pev->origin;
    TraceResult tr;
    // [CORRIGIDO] asm 173c22..173c97: sem UTIL_MakeVectors aqui; usa gpGlobals->v_up/v_right/v_forward ja calculados
    Vector vUp = gpGlobals->v_up, vRight = gpGlobals->v_right, vFwd = gpGlobals->v_forward;

    int iUp, iDown, iRight, iLeft, iBackScore = 0;
    UTIL_TraceHull(vecMe, vecMe + vUp * 750.0f, dont_ignore_monsters, human_hull, pev->pContainingEntity, &tr);     iUp = (int)(10.0 * tr.flFraction);
    UTIL_TraceHull(vecMe, vecMe - vUp * 750.0f, dont_ignore_monsters, human_hull, pev->pContainingEntity, &tr);     iDown = (int)(10.0 * tr.flFraction);
    UTIL_TraceHull(vecMe, vecMe + vRight * 750.0f, dont_ignore_monsters, human_hull, pev->pContainingEntity, &tr);  iRight = (int)(10.0 * tr.flFraction);
    UTIL_TraceHull(vecMe, vecMe - vRight * 750.0f, dont_ignore_monsters, human_hull, pev->pContainingEntity, &tr);  iLeft = (int)(10.0 * tr.flFraction);
    if (bBack)
    {
        UTIL_TraceHull(vecMe, vecMe - vFwd * 750.0f, dont_ignore_monsters, human_hull, pev->pContainingEntity, &tr);
        iBackScore = (int)(10.0 * tr.flFraction);
    }

    CBasePlayer *pEnemy = BOT_ENEMY(this);
    if (UTIL_IsValidPlayer(pEnemy, 1, 1) && pEnemy->pev->movetype == 11)      // [OK] asm 1740bf: cmp [eax+0x108],0xb
    {
        Vector vecPred = PredictEntityPos(pEnemy, 1.0f, 1);
        float flNow = (vecPred - vecMe).Length();
        UTIL_MakeVectors(pev->angles);                                        // [OK] pev+0x50
        vFwd = gpGlobals->v_forward;
        vUp = gpGlobals->v_up;
        vRight = gpGlobals->v_right;
        if ((vecPred - (vecMe - vFwd * 100.0f)).Length() - 200.0 < flNow) iBackScore--;   // [OK] asm 1741c0..1742fc: dist(previsto, me - fwd*100) - 200.0 < flNow
        if ((vecPred - (vecMe + vUp * 100.0f)).Length() - 200.0 < flNow)  iUp--;
        if ((vecPred - (vecMe - vUp * 100.0f)).Length() - 200.0 < flNow)  iDown--;
        if ((vecPred - (vecMe + vRight * 100.0f)).Length() - 200.0 < flNow) iRight--;
        if ((vecPred - (vecMe - vRight * 100.0f)).Length() - 200.0 < flNow) iLeft--;
    }

    if (!BOTF(this, char, 0xa20))
        MakePlayerList();
    for (int i = 0; i < BOTF(this, char, 0xaac); i++)
    {
        CBasePlayer *pPl = BOTF(this, CBasePlayer *, 0xa24 + i * 4);
        int iDir = UTIL_EntDir(this, pPl->pev->origin);
        if (iDir & 8)  iBackScore--;
        if (iDir & 2)  iLeft--;
        if (iDir & 4)  iRight--;
        if (iDir & 32) iUp--;
        if (iDir & 64) iDown--;
    }

    if (iUp <= iDown || iUp <= iRight || iUp <= iLeft || iUp <= iBackScore)
    {
        if (iDown > iUp && iDown > iRight && iDown > iLeft && iDown > iBackScore)  return 64;
        if (iRight > iUp && iRight > iDown && iRight > iLeft && iRight > iBackScore) return 4;
        if (iLeft > iUp && iLeft > iDown && iLeft > iRight && iLeft > iBackScore)   return 2;
        if (iBackScore > iUp && iBackScore > iDown && iBackScore > iRight && iBackScore > iLeft) return 8;
        static const short s_sTie[5] = { 32, 64, 4, 2, 8 };                   // [OK] tabela de salto 0x174a44...
        return s_sTie[bBack ? RANDOM_LONG(0, 4) : RANDOM_LONG(0, 3)];
    }
    return 32;
}

// ---------------------------------------------------------------------------
// Cadeias de swoop: sorteio ponderado entre direcoes livres (CheckForCollide 650). Retorno 38 = nada.
// m_Swoop.m_iType em +0x504. Cada entrada: tipo excluido, direcao testada, id do combo, peso.
// ---------------------------------------------------------------------------
struct swoop_choice_s { int iExcludeType; int iDir; int iCombo; int iWeight; };

static EComboType PickSwoopChain(CBot *pBot, swoop_choice_s *pChoices, int nChoices)
{
    int iType = ((CBasePlayer *)(pBot))->m_Swoop.m_iType;
    int iTotal = 0;
    int aLo[5], aHi[5], aId[5], n = 0;
    for (int i = 0; i < nChoices; i++)
    {
        swoop_choice_s &c = pChoices[i];
        if (iType == c.iExcludeType || c.iWeight == 0)
            continue;
        if (CheckForCollide(pBot->pev->pContainingEntity, c.iDir, 650.0f))    // [OK]
            continue;
        aLo[n] = iTotal;
        aHi[n] = iTotal + c.iWeight;
        aId[n] = c.iCombo;
        n++;
        iTotal += c.iWeight;
    }
    int iPick = RANDOM_LONG(0, iTotal);                                       // [OK]
    for (int i = 0; i < n; i++)
        if (iPick >= aLo[i] && iPick < aHi[i])                                // FindSelection: faixa [lo, hi)
            return (EComboType)aId[i];
    return (EComboType)38;
}

EComboType CBot::MakeNormalChainSwoop(void)
{
    swoop_choice_s c[4] = { {2, 2, 0, 50}, {3, 4, 1, 50}, {0, 32, 4, 50}, {1, 64, 5, 50} };       // [OK]
    return PickSwoopChain(this, c, 4);
}

EComboType CBot::MakeAttackChainSwoop(void)
{
    swoop_choice_s c[4] = { {2, 2, 29, 50}, {3, 4, 30, 50}, {0, 32, 31, 50}, {1, 64, 32, 50} };   // [OK]
    return PickSwoopChain(this, c, 4);
}

EComboType CBot::MakeAttackAvoidChainSwoop(void)                              // [OK] identica a MakeAttackChainSwoop no original
{
    swoop_choice_s c[4] = { {2, 2, 29, 50}, {3, 4, 30, 50}, {0, 32, 31, 50}, {1, 64, 32, 50} };
    return PickSwoopChain(this, c, 4);
}

// Foge de pEnemy: direcoes que levam ate ele recebem peso 15 em vez de 50
EComboType CBot::MakeAwayChainSwoop(CBaseEntity *pEnemy)
{
    int iDir = UTIL_EntDir(this, pEnemy->pev->origin);                        // [OK]
    swoop_choice_s c[5] = { {2, 2, 0, 50}, {3, 4, 1, 50}, {0, 32, 4, 50}, {1, 64, 5, 50}, {5, 8, 3, 50} };
    if (iDir & 2)  c[0].iWeight = 15;
    if (iDir & 4)  c[1].iWeight = 15;
    if (iDir & 32) c[2].iWeight = 15;
    if (iDir & 64) c[3].iWeight = 15;
    if (iDir & 8)  c[4].iWeight = 15;
    return PickSwoopChain(this, c, 5);
}

// Escolhe um combo de teleporte+melee conforme as direcoes livres de colisao (650 u) e a distancia ao inimigo:
// pesos 40/75/45; sorteio ponderado RandomLong(0, total), faixa [lo, lo+peso). Guarda o inimigo em +0xb6c e cria o combo.
BOOL CBot::MakeTeleMelee(CBasePlayer *pEnemy)
{
    struct { int iType; int iWeight; } aOpt[10];
    int n = 0, iTotal = 0;
    float flDist = (pEnemy->pev->origin - pev->origin).Length();
    edict_t *pEdict = pev->pContainingEntity;
    #define TELE_OPT(dir, type, w) \
        if (!CheckForCollide(pEdict, (dir), 650.0f)) { aOpt[n].iType = (type); aOpt[n].iWeight = (w); n++; iTotal += (w); }

    if (flDist > 450.0f)
    {
        TELE_OPT(2, 14, 40)
        TELE_OPT(4, 15, 40)
        TELE_OPT(8, 13, 40)
    }
    TELE_OPT(32, 16, 75)
    TELE_OPT(64, 17, 75)
    TELE_OPT(0x40000, 11, 40)
    TELE_OPT(0x80000, 12, 40)
    if (flDist < 600.0f)
    {
        TELE_OPT(0x40000, 18, 45)
        TELE_OPT(0x80000, 19, 45)
    }
    #undef TELE_OPT

    int iPick = RANDOM_LONG(0, iTotal);                                       // [OK]
    int iLo = 0;
    for (int i = 0; i < n; i++)
    {
        if (iPick >= iLo && iPick < iLo + aOpt[i].iWeight)
        {
            BOTF(this, CBasePlayer *, 0xb6c) = pEnemy;                        // inimigo atual
            MakeCombo((EComboType)aOpt[i].iType);                             // [OK] asm 15ab5c..15be49: tipos 14,15,13,16,17,11,12,18,19; pesos 40/75/45
            return TRUE;
        }
        iLo += aOpt[i].iWeight;
    }
    return FALSE;
}

// ---------------------------------------------------------------------------
// SenseSurroundingAttacks: avalia ataques "magic_attack" proximos e acumula o perigo em Danger.
//  - roda a cada 0.1 s (timer em +0xae8); a personalidade (+0xa04) fornece 5 pesos base (shorts +0x26/+0x28/+0x2e/+0x30/+0x32)
//    e a agressividade (int +0x34: 0 agressivo, 2 defensivo) ajusta limiar de direcao (75 -> x1.2 / x0.85) e pontuacao (x0.85 / x1.25)
//  - a pontuacao (iter) vem da distancia, da diferenca de powerlevel (+0x744) com o dono, do dano (pev->dmg),
//    da saude propria, de a direcao apontar para o bot e do tipo do ataque (ClassifyAttack)
//  - o ataque de maior pontuacao (>19) preenche Danger +0x00..+0x14; Danger +0x18 soma todas as pontuacoes.
//  - [OK] constantes lidas do assembly (tools/annotate_asm.py); cadeia final de >160/>200/>175/>150 tem ramos
//    inalcancaveis no original (ver docs/VERIFICAR.md), mantida como esta no binario.
// ---------------------------------------------------------------------------
void CBot::SenseSurroundingAttacks(danger_info_s &Danger)
{
    if (BOTF(this, float, 0xae8) > gpGlobals->time)
        return;
    BOTF(this, float, 0xae8) = gpGlobals->time + 0.1f;

    char *pPers = BOTF(this, char *, 0xa04);
    int iAggr = *(int *)(pPers + 0x34);
    char cMinHeading = 75;
    if (iAggr == 2)
        cMinHeading = (char)(int)(75 * 0.85);
    else if (iAggr == 0)
        cMinHeading = (char)(int)(75 * 1.2);

    CBaseEntity *pAttack = NULL;
    int iBest = 0;                                                            // short v6
    while ((pAttack = UTIL_FindEntityByString(pAttack, "globalname", "magic_attack")) != NULL)
    {
        edict_t *pOwnerEdict = pAttack->pev->owner;
        if (FNullEnt(pOwnerEdict) || (g_teamplay && pOwnerEdict->v.team == pev->team))
            continue;
        if (pAttack->pev->velocity.Length() < 10.0f)                          // parado
            continue;
        short sHeading = (short)UTIL_GetHeadingPercentage(this, (CBasePlayer *)pAttack);
        if (sHeading < cMinHeading)
            continue;

        float flDist = (pAttack->pev->origin - pev->origin).Length();
        if (flDist > 2000.0f)
            continue;
        if (flDist > 250.0f && !EntIsInFieldOfView(this, pAttack))
            continue;
        if (!CanReachPoint(pAttack->pev->origin))                             // vtable +0xe4
            continue;

        float v5 = (float)*(short *)(pPers + 0x26);
        float v4 = (float)*(short *)(pPers + 0x28);
        float v3 = (float)*(short *)(pPers + 0x32);
        float v2 = (float)*(short *)(pPers + 0x30);
        float v1 = (float)*(short *)(pPers + 0x2e);
        int iter = 0;

        // 1) distancia ao ataque
        if (flDist < 150.0f)      { iter = 160; v5 *= 1.7f;  v4 *= 0.01f; v3 *= 1.5f;  v2 *= 0.01f; v1 *= 0.01f; }
        else if (flDist < 350.0f) { iter = 145; v5 *= 1.5f;  v4 *= 0.02f; v3 *= 1.15f; v2 *= 0.1f;  v1 *= 0.1f;  }
        else if (flDist < 500.0f) { iter = 125; v5 *= 1.25f; v4 *= 0.15f; v2 *= 0.3f;  v1 *= 0.15f; }
        else if (flDist < 750.0f) { iter = 100; v5 *= 1.1f;  v4 *= 0.3f;  v3 *= 0.95f; v2 *= 0.55f; v1 *= 0.2f;  }
        else if (flDist < 875.0f) { iter = 85;  v4 *= 0.5f;  v3 *= 0.95f; v2 *= 0.7f;  v1 *= 0.4f;  }
        else if (flDist < 1000.0f){ iter = 75;  v4 *= 0.85f; v3 *= 0.9f;  v1 *= 0.75f; }
        else if (flDist < 1250.0f){ iter = 60;  v3 *= 0.8f;  v2 *= 0.85f; }
        else if (flDist < 2000.0f){ iter = 25;  v5 *= 0.95f; v4 *= 1.05f; v3 *= 0.3f;  v2 *= 0.5f;  v1 *= 1.05f; }

        // 2) diferenca de powerlevel entre o dono do ataque e este bot
        edict_t *pOw = pAttack->pev->owner;
        if (!pOw)
            pOw = g_engfuncs.pfnPEntityOfEntOffset(0);
        CBasePlayer *pOwner = pOw ? (CBasePlayer *)pOw->pvPrivateData : NULL;
        if (!pOwner)
            continue;
        int iPLDiff = ((CBasePlayer *)(pOwner))->m_iPowerLevel - ((CBasePlayer *)(this))->m_iPowerLevel;
        if (iPLDiff > 5000000)      { iter += 75; v5 *= 1.75f; v3 *= 0.01f; v2 *= 0.9f;  v1 *= 0.9f;  }
        else if (iPLDiff > 3000000) { iter += 65; v5 *= 1.55f; v3 *= 0.01f; v2 *= 0.95f; v1 *= 0.95f; }
        else if (iPLDiff > 2500000) { iter += 55; v5 *= 1.2f;  v3 *= 0.01f; }
        else if (iPLDiff > 1750000) { iter += 35; v3 *= 0.1f; }
        else if (iPLDiff > 1250000) { iter += 20; v3 *= 0.45f; }
        else if (iPLDiff > 800000)  { iter += 10; v3 *= 0.75f; }

        // 3) dano do ataque (pev->dmg)
        float flDmg = pAttack->pev->dmg;
        if (flDmg > 125.0f)     { iter += 40; v5 *= 1.75f; v4 *= 0.9f; v3 *= 0.25f; v2 *= 0.9f; v1 *= 0.9f; }
        else if (flDmg > 85.0f) { iter += 25; v5 *= 1.45f; v3 *= 0.5f; }
        else if (flDmg > 65.0f) { iter += 10; v5 *= 1.2f;  v3 *= 0.8f; }
        else if (flDmg > 40.0f) { iter += 4; }

        // 4) saude propria
        if (flDmg > pev->health)
        {
            iter += 60; v5 *= 1.45f; v3 *= 0.5f;
        }
        if (pev->health < 10.0f)
        {
            iter += 45; v5 *= 1.55f; v4 *= 0.9f; v3 *= 0.01f; v2 *= 0.8f; v1 *= 0.75f;
        }
        else if (pev->health < 25.0f)
        {
            iter += 25; v5 *= 1.25f; v4 *= 0.95f; v3 *= 0.05f; v2 *= 0.95f; v1 *= 0.9f;
        }
        else if (pev->health < 35.0f)
        {
            iter += 10; v3 *= 0.05f;
        }

        // 5) o ataque nao esta bem apontado para o bot
        if (sHeading <= 89)
            iter -= 35;
        else if (sHeading <= 94)
            iter -= 12;

        // 6) tipo do ataque
        switch (ClassifyAttack(STRING(pAttack->pev->classname)))
        {
        case 1: iter -= 70; v5 *= 0.35f; v4 *= 0.35f; v3 *= 1.75f; v2 *= 0.8f; break;
        case 2: iter -= 50; v5 *= 0.85f; v4 *= 0.85f; v3 *= 1.25f; v2 *= 0.85f; v1 *= 0.85f; break;
        case 3: iter -= 35; v4 *= 0.95f; v3 *= 0.95f; break;
        case 4: v5 *= 1.1f; v4 *= 1.1f; v3 *= 0.75f; break;
        case 5: v5 *= 1.1f; v4 *= 1.15f; v3 *= 0.65f; break;
        case 6: iter += 5; v5 *= 1.25f; v4 *= 0.85f; v3 = 0; v2 *= 0.95f; v1 *= 0.95f; break;
        case 7: v5 *= 1.25f; v3 = 0; break;
        default: break;
        }

        // 7) agressividade: agressivo x0.85, defensivo x1.25 (iter vira short truncado)
        if (iAggr == 0)
            iter = (short)(int)((double)(short)iter * 0.85);
        else if (iAggr == 2)
            iter = (short)(int)((double)(short)iter * 1.25);

        if ((short)iter > 19)
        {
            if ((short)iter > iBest)
            {
                iBest = (short)iter;
                Danger.m_fl0 = v5;
                Danger.m_fl4 = v4;
                Danger.m_fl8 = v3;
                Danger.m_flC = v2;
                Danger.m_fl10 = v1;
                *(CBaseEntity **)&Danger.pad14 = pAttack;                     // +0x14: ataque mais perigoso
            }
            Danger.m_iDanger += (unsigned short)iter;
        }
    }

    // ajuste final pelo perigo total acumulado (a ordem >160, >200, >175, >150 e a do binario: ramos 200/175 sao mortos)
    float *pF = &Danger.m_fl0;
    if (Danger.m_iDanger > 160)
    {
        Danger.m_fl0 *= 1.75f; Danger.m_fl4 *= 1.55f; Danger.m_fl8 *= 0.01f;
        Danger.m_flC *= 0.5f;  Danger.m_fl10 *= 0.5f;
    }
    else if (Danger.m_iDanger > 200)
    {
        Danger.m_fl0 *= 1.5f;  Danger.m_fl4 *= 1.25f; Danger.m_fl8 *= 0.25f;
        Danger.m_flC *= 0.75f; Danger.m_fl10 *= 0.75f;
    }
    else if (Danger.m_iDanger > 175)
    {
        Danger.m_fl0 *= 1.25f; Danger.m_fl4 *= 1.1f;  Danger.m_fl8 *= 0.35f;
        Danger.m_flC *= 0.9f;  Danger.m_fl10 *= 0.9f;
    }
    else if (Danger.m_iDanger > 150)
    {
        Danger.m_fl0 *= 1.02f; Danger.m_fl4 *= 1.02f; Danger.m_fl8 *= 0.75f;
    }
    (void)pF;
    Danger.m_cFlags[2] = 0;                                                   // +0x1c
    Danger.m_cFlags[0] = 0;                                                   // +0x1a
    Danger.m_cFlags[1] = 1;                                                   // +0x1b
}

// ---------------------------------------------------------------------------
// SenseSurroundingPlayers: avalia os inimigos ao redor (lista em +0xa24, +0xaac itens) e acumula o perigo em Danger.
// Mesmo esquema de SenseSurroundingAttacks: 5 pesos da personalidade (+0xa04), pontuacao "iter" por distancia,
// diferenca de powerlevel, saude propria e direcao; o melhor jogador (>19) preenche Danger +0x00..+0x14.
//  - jogador voando (movetype 11): faixas de distancia ate 2000 e exige direcao >= limiar (75 -> x1.2 agressivo / x0.85 defensivo)
//  - jogador no chao: so dentro do campo de visao e a menos de 250
// No fim: Danger +0x1a/+0x1b/+0x1c = distancia ao melhor < 250, > 350, < 1500.
// [OK] constantes do assembly; cadeia final >160/>200/>175/>150 tem ramos mortos como em SenseSurroundingAttacks.
// ---------------------------------------------------------------------------
void CBot::SenseSurroundingPlayers(danger_info_s &Danger)
{
    int iBest = 0;                                                            // short v7
    if (!BOTF(this, char, 0xa20))
        MakePlayerList();
    int nPlayers = BOTF(this, char, 0xaac);
    if (!nPlayers)
        return;

    char *pPers = BOTF(this, char *, 0xa04);
    int iAggr = *(int *)(pPers + 0x34);
    char cMinHeading = 75;
    if (iAggr == 2)
        cMinHeading = (char)(int)(75 * 0.85);
    else if (iAggr == 0)
        cMinHeading = (char)(int)(75 * 1.2);

    CBasePlayer **ppList = &BOTF(this, CBasePlayer *, 0xa24);
    for (int i = 0; i < nPlayers; i++)
    {
        CBasePlayer *pPl = ppList[i];
        if (g_teamplay && pPl->pev->team == pev->team)
            continue;
        float flDist = (pPl->pev->origin - pev->origin).Length();
        if (flDist > 2000.0f)
            continue;
        short sHeading = (short)UTIL_GetHeadingPercentage(this, pPl);
        if (!EntIsInFieldOfView(this, pPl) || !CanAttackPlayer(pPl))
            continue;

        float w0 = (float)*(short *)(pPers + 0x26);                           // v6
        float w1 = (float)*(short *)(pPers + 0x28);                           // v5
        float w2 = (float)*(short *)(pPers + 0x32);                           // v4
        float w3 = (float)*(short *)(pPers + 0x30);                           // v3
        float w4 = (float)*(short *)(pPers + 0x2e);                           // v2
        int iter = 0;
        int iPLDiff = ((CBasePlayer *)(pPl))->m_iPowerLevel - ((CBasePlayer *)(this))->m_iPowerLevel;

        if (pPl->pev->movetype == 11)
        {
            if (sHeading < cMinHeading)
                continue;
            if (flDist < 150.0f)       { iter = 160; w0 *= 1.7f;  w1 *= 0.01f; w2 *= 1.1f;  w3 *= 0.01f; w4 *= 0.01f; }
            else if (flDist < 350.0f)  { iter = 130; w0 *= 1.3f;  w1 *= 0.1f;  w2 *= 0.75f; w3 *= 0.1f;  w4 *= 0.1f;  }
            else if (flDist < 500.0f)  { iter = 100; w0 *= 1.25f; w1 *= 0.25f; w2 *= 0.3f;  w3 *= 0.25f; w4 *= 0.25f; }
            else if (flDist < 750.0f)  { iter = 100; w0 *= 1.05f; w1 *= 0.4f;  w2 *= 0.1f;  w3 *= 0.45f; w4 *= 0.45f; }
            else if (flDist < 875.0f)  { iter = 85;  w1 *= 0.5f;  w2 *= 0.07f; w3 *= 0.6f;  w4 *= 0.6f;  }
            else if (flDist < 1000.0f) { iter = 65;  w1 *= 0.85f; w2 *= 0.05f; }
            else if (flDist < 1250.0f) { iter = 35;  w0 *= 0.9f;  w2 *= 0.03f; }
            else if (flDist < 2000.0f) { iter = 15;  w0 *= 0.75f; w2 *= 0.01f; w3 *= 0.5f;  w4 *= 0.5f;  }

            if (iPLDiff > 3000000)      { iter += 45; w0 *= 1.55f; w2 *= 0.01f; w3 *= 0.9f;  w4 *= 0.9f;  }
            else if (iPLDiff > 2500000) { iter += 30; w0 *= 1.45f; w2 *= 0.01f; w3 *= 0.95f; w4 *= 0.95f; }
            else if (iPLDiff > 1500000) { iter += 20; w0 *= 1.2f;  w2 *= 0.02f; }
            else if (iPLDiff > 800000)  { iter += 10; w2 *= 0.2f; }

            if (pev->health < 10.0f)      { iter += 25; w0 *= 1.25f; w1 *= 0.95f; w2 *= 0.01f; w3 *= 0.9f; w4 *= 0.9f; }
            else if (pev->health < 25.0f) { iter += 15; w0 *= 1.1f;  w2 *= 0.05f; }
            else if (pev->health < 35.0f) { iter += 10; w2 *= 0.15f; }

            if (sHeading <= 89)      iter -= 12;
            else if (sHeading <= 94) iter -= 5;
        }
        else
        {
            if (flDist < 50.0f)        { iter = 150; w0 *= 1.7f;  w1 *= 0.01f; w2 *= 0.1f;  w3 *= 0.01f; w4 *= 0.01f; }
            else if (flDist < 120.0f)  { iter = 120; w0 *= 1.3f;  w1 *= 0.1f;  w2 *= 0.01f; w3 *= 0.25f; w4 *= 0.25f; }
            else if (flDist < 175.0f)  { iter = 80;  w0 *= 1.05f; w1 *= 0.35f; w2 *= 0.01f; w3 *= 0.85f; w4 *= 0.85f; }
            else if (flDist < 250.0f)  { iter = 60;  w0 *= 0.9f;  w1 *= 0.85f; w2 *= 0.01f; }
            else
                continue;

            if (iPLDiff > 3000000)      { iter += 35; w0 *= 1.55f; w2 *= 0.01f; w3 *= 0.9f;  w4 *= 0.9f;  }
            else if (iPLDiff > 2500000) { iter += 25; w0 *= 1.45f; w2 *= 0.01f; w3 *= 0.95f; w4 *= 0.95f; }
            else if (iPLDiff > 1500000) { iter += 15; w0 *= 1.2f;  w2 *= 0.02f; }

            if (pev->health < 10.0f)      { iter += 30; w0 *= 1.25f; w1 *= 0.95f; w2 *= 0.01f; w3 *= 0.9f; w4 *= 0.9f; }
            else if (pev->health < 25.0f) { iter += 20; w0 *= 1.1f;  w2 *= 0.05f; }
            else if (pev->health < 35.0f) { iter += 10; w2 *= 0.15f; }

            if (sHeading <= 89)      iter -= 25;
            else if (sHeading <= 94) iter -= 10;
        }

        if (iAggr == 0)
            iter = (short)(int)((double)(short)iter * 0.85);
        else if (iAggr == 2)
            iter = (short)(int)((double)(short)iter * 1.25);

        if ((short)iter > 19)
        {
            if ((short)iter > iBest)
            {
                iBest = (short)iter;
                Danger.m_fl0 = w0;
                Danger.m_fl4 = w1;
                Danger.m_fl8 = w2;
                Danger.m_flC = w3;
                Danger.m_fl10 = w4;
                *(CBasePlayer **)&Danger.pad14 = pPl;
            }
            Danger.m_iDanger += (unsigned short)iter;
        }
    }

    // ajuste final (ramos > 200 e > 175 sao mortos, como no binario)
    if (Danger.m_iDanger > 160)
    {
        Danger.m_fl0 *= 1.75f; Danger.m_fl4 *= 1.55f; Danger.m_fl8 *= 0.01f;
        Danger.m_flC *= 0.5f;  Danger.m_fl10 *= 0.5f;
    }
    else if (Danger.m_iDanger > 200)
    {
        Danger.m_fl0 *= 1.5f;  Danger.m_fl4 *= 1.25f; Danger.m_fl8 *= 0.07f;
        Danger.m_flC *= 0.75f; Danger.m_fl10 *= 0.75f;
    }
    else if (Danger.m_iDanger > 175)
    {
        Danger.m_fl0 *= 1.25f; Danger.m_fl4 *= 1.1f;  Danger.m_fl8 *= 0.15f;
        Danger.m_flC *= 0.9f;  Danger.m_fl10 *= 0.9f;
    }
    else if (Danger.m_iDanger > 150)
    {
        Danger.m_fl0 *= 1.02f; Danger.m_fl4 *= 1.02f; Danger.m_fl8 *= 0.15f;
    }
    Danger.m_cFlags[0] = Danger.m_cFlags[1] = Danger.m_cFlags[2] = 0;
    CBasePlayer *pBest = *(CBasePlayer **)&Danger.pad14;
    if (!pBest)
        return;
    float flD = (pBest->pev->origin - pev->origin).Length();
    Danger.m_cFlags[0] = flD < 250.0f;
    Danger.m_cFlags[1] = flD > 350.0f;
    Danger.m_cFlags[2] = flD < 1500.0f;
}

// ---------------------------------------------------------------------------
// BotSense: junta os perigos ao redor (ataques, jogadores, sons, golpe recebido), escolhe o mais forte (+0xa18 = valor,
// +0xa1c = origem: 1 ataque, 2 som, 3 jogador novo, 4 golpe, 5 jogador ja inimigo) e decide a reacao:
//   0 teleporte/combo/tarefa 1; 1 desviar (swoop); 2 tarefa 2; 3 tarefa 23; 4 parar de voar; 5 tarefa 31 (SBot)
// Antes disso, com o inimigo perto e o bot armado, pode partir direto para melee/combos/tele-melee.
// Pesos das reacoes = (int) dos 5 floats do perigo (+0..+0x10) e, para a 5, o % do laser do SBot (+0xba8 -> +12).
// ---------------------------------------------------------------------------
void CBot::BotSense(void)
{
    danger_info_s aAtk, aPl, aSnd, aHit;
    memset(&aAtk, 0, sizeof(aAtk));
    memset(&aPl, 0, sizeof(aPl));
    memset(&aSnd, 0, sizeof(aSnd));
    memset(&aHit, 0, sizeof(aHit));

    CBaseTask *pTask = BOTF(this, CBaseTask *, 0x1064);
    int iChecks = 0;
    bool bAll = false;
    if (pTask)
        iChecks = pTask->GetBotSenseChecks();                                 // vtable slot 3: mascara 1 sons, 2 ataques/golpe, 4 jogadores
    else
        bAll = true;
    BOTF(this, int, 0xa1c) = 0;
    BOTF(this, short, 0xa18) = 0;
    if (!iChecks && !bAll)
        return;

    if ((iChecks & 2) || bAll) SenseSurroundingAttacks(aAtk);
    if ((iChecks & 4) || bAll) SenseSurroundingPlayers(aPl);
    if ((iChecks & 1) || bAll) SenseSurroundingSounds(aSnd);
    if ((iChecks & 2) || bAll) SenseHit(aHit);

    danger_info_s *pD = NULL;
    if (aAtk.m_iDanger)
    {
        pD = &aAtk;
        BOTF(this, int, 0xa1c) = 1;
    }
    CBasePlayer *pPlEnemy = *(CBasePlayer **)&aPl.pad14;
    if ((unsigned short)aPl.m_iDanger && (!pD || aPl.m_iDanger > pD->m_iDanger))
    {
        pD = &aPl;
        if (BOTF(this, CBasePlayer *, 0xb6c) == pPlEnemy || EnemyIsInList(pPlEnemy))
            BOTF(this, int, 0xa1c) = 5;
        else
            BOTF(this, int, 0xa1c) = 3;
    }
    if ((unsigned short)aSnd.m_iDanger && (!pD || aSnd.m_iDanger > pD->m_iDanger))
    {
        pD = &aSnd;
        BOTF(this, int, 0xa1c) = 2;
    }
    if ((unsigned short)aHit.m_iDanger && (!pD || aHit.m_iDanger > pD->m_iDanger))
    {
        pD = &aHit;
        BOTF(this, int, 0xa1c) = 4;
    }

    BOOL bReact = FALSE;
    if (pD)
    {
        BOTF(this, short, 0xa18) = pD->m_iDanger;
        bReact = pTask ? pTask->ReactOnDanger(pD) : TRUE;                     // vtable slot 9
    }
    if (!bReact)
        return;

    // o ki baixo (< 300) reduz o peso 0 e aumenta o peso 4
    int iKi = (int)pev->fuser4;
    if (iKi <= 299)
    {
        double dF = 0.0;
        if (iKi)
            dF = (double)iKi / 1000.0;
        pD->m_fl0 = (float)(dF * pD->m_fl0);
        pD->m_fl10 = (float)((2.0 - dF) * pD->m_fl10);
    }

    // pode lutar? (armado + botshoot + flag +3398)
    bool bArmed = false;
    if (HasWeapons() && g_pBotManager[3399])
        bArmed = g_pBotManager[3398] != 0;

    CBasePlayer *pEnemy = *(CBasePlayer **)&pD->pad14;
    char *pPers = BOTF(this, char *, 0xa04);
    int iAggr = *(int *)(pPers + 0x34);

    // --- ataque direto (melee / combos) quando o inimigo esta ao alcance ---
    if (pD->m_cFlags[2] && pEnemy && bArmed && EnemyIsInMeleeRange(pEnemy))
    {
        short sMeleePct = *(short *)pPers;                                    // % de melee da personalidade
        float flDist = (pEnemy->pev->origin - pev->origin).Length();
        if (iAggr == 0)
            sMeleePct = (short)(int)((double)sMeleePct * 1.25);
        else if (iAggr == 2)
            sMeleePct = (short)(int)((double)sMeleePct * 0.8);

        if (pEnemy->pev->movetype != 11)                                      // inimigo no chao
        {
            BOOL bKick = CanMeleeKickPlayer(pEnemy);
            if (RANDOM_LONG(1, 100) <= sMeleePct)
            {
                if (flDist < 175.0f && bKick)
                {
                    BOTF(this, CBasePlayer *, 0xb6c) = pEnemy;
                    MakeTask(3);
                    return;
                }
                if ((int)pev->fuser4 > 400 && flDist < 350.0f && BOTF(this, char, 0x9fc) <= 2)
                {
                    BOTF(this, CBasePlayer *, 0xb6c) = pEnemy;
                    if (RANDOM_LONG(1, 100) <= *(short *)(pPers + 0x26))
                    {
                        MakeCombo((EComboType)20);
                        return;
                    }
                    if (flDist > 225.0f)
                        MakeCombo((EComboType)2);
                    return;
                }
            }
        }
        else                                                                  // inimigo voando
        {
            if (RANDOM_LONG(1, 100) <= sMeleePct)
            {
                if (flDist > 150.0f && flDist < 850.0f && BOTF(this, char, 0x9fc) <= 1 && (int)pev->fuser4 > 400)
                {
                    if (RANDOM_LONG(1, 100) <= *(short *)(pPers + 0x26) && MakeTeleMelee(pEnemy))
                    {
                        BOTF(this, CBasePlayer *, 0xb6c) = pEnemy;
                        return;
                    }
                }
                if (flDist > 500.0f)
                {
                    if (BOTF(this, float, 0xb74) <= gpGlobals->time && RANDOM_LONG(1, 100) <= 65)
                    {
                        BOTF(this, CBasePlayer *, 0xb6c) = pEnemy;
                        MakeCombo((EComboType)2);
                        return;
                    }
                }
            }
        }
    }

    // --- tail: ajustes pelo estado do bot ---
    if (pev->waterlevel == 3)                                                 // submerso
        pD->m_fl10 = pD->m_flC = 0;
    if (!(pev->flags & FL_ONGROUND))
        pD->m_flC = 0;
    else
        pD->m_fl10 = 0;
    if (pD->m_fl10 > 0.0f && CheckForCollide(pev->pContainingEntity, 64, 1200.0f))
        pD->m_fl10 = 0;

    // solarflare: inimigo (jogador) colado, bot forte e com a arma 8
    bool bFlare = false;
    bool bFlareUsed = false;
    if (pEnemy && pEnemy->IsPlayer())
    {
        float flD2 = (pEnemy->pev->origin - pev->origin).Length();
        if (pD->m_cFlags[0] && ((int)pev->fuser4 > 600 && bArmed) && flD2 < 250.0f && HasWeapon(8) && !((CBasePlayer *)(pEnemy))->f_344)
            bFlare = RANDOM_LONG(1, 100) <= *(short *)(pPers + 18);
    }

    // --- sorteio ponderado da reacao ---
    struct { int iType; int iWeight; } aOpt[6];
    int nOpt = 0, iTotal = 0;
    float aW[5] = { pD->m_fl0, pD->m_fl4, pD->m_fl8, pD->m_flC, pD->m_fl10 };
    for (int k = 0; k < 5; k++)
        if ((int)aW[k])
        {
            aOpt[nOpt].iType = k;
            aOpt[nOpt].iWeight = (int)aW[k];
            iTotal += (int)aW[k];
            nOpt++;
        }
    if (pD->m_cFlags[1] && pEnemy && BOTF(this, short, 0xba4) > 0 && (int)pev->fuser4 > 200 &&
        (double)GetMaxSpeed() > 0.0 && bArmed)
    {
        short sLaser = *(short *)(BOTF(this, char *, 0xba8) + 12);            // % laser do SBot
        if (sLaser)
        {
            aOpt[nOpt].iType = 5;
            aOpt[nOpt].iWeight = sLaser;
            iTotal += sLaser;
            nOpt++;
        }
    }
    int iReact = 6;
    int iPick = RANDOM_LONG(0, iTotal);
    int iLo = 0;
    for (int k = 0; k < nOpt; k++)
    {
        if (iPick >= iLo && iPick < iLo + aOpt[k].iWeight)
        {
            iReact = aOpt[k].iType;
            break;
        }
        iLo += aOpt[k].iWeight;
    }

    switch (iReact)
    {
    case 0:
        if (bFlare)
        {
            bFlareUsed = true;                                                // hl.dll 0x1009709c: [esp+0x13] = 1 so neste ramo
            Teleport();
        }
        else if (RANDOM_LONG(1, 100) <= *(short *)(pPers + 0x26) && pD->m_iDanger > 299)
            MakeCombo((EComboType)10);
        else
            MakeTask(1);
        if (pD->m_iDanger > 159)
            BOTF(this, int, 0xb08) = 0;
        break;
    case 1:
        BOTF(this, CBasePlayer *, 0xbf8) = pEnemy;
        MakeAvoidSwoopTask();
        break;
    case 2:
        MakeTask(2);
        break;
    case 3:
    {
        MakeTask(23);
        int r = RANDOM_LONG(1, 3);                                            // [OK] (1,3): ramo r==0 nunca ocorre
        if (!r)
            BOTF(this, short, 0xaf8) = 2;
        else if (r == 1)
            BOTF(this, short, 0xaf8) = 4;
        if (RANDOM_LONG(0, 1))
            BOTF(this, char, 0xaf8) |= 8;
        break;
    }
    case 4:
        BOTF(this, char, 0xa10) = 0;
        if (m_fFlying)
            StopFly();
        BOTF(this, float, 0xa14) = gpGlobals->time + RANDOM_FLOAT(1.0f, 1.4f);
        break;
    case 5:
        MakeTask(31);
        break;
    default:
        break;
    }

    if (bFlareUsed)                                                           // hl.dll 0x100970ed: testa [esp+0x13], nao o bFlare
    {
        CBasePlayerItem *pActItem = BOTF(this, CBasePlayerItem *, 0x968);                // hl.dll 0x100970ff: [item+0x78] = m_iId
        if (pActItem && pActItem->m_iId != 8)
            SelectItem("weapon_solarflare");
        pev->button |= 1;
    }
}

// O bot possui a arma de id iWeapon? Procura nas 10 listas de itens (+0x940, encadeadas por +0x84, id em +0x88).
// id 128 so vale para SBot (+0xba4 > 0); ids 7 e 10 (discos) so se bots podem usar discos (BotManager+3401).
BOOL CBot::HasWeapon(int iWeapon)
{
    if (!(BOTF(this, short, 0xba4) > 0 || (unsigned)iWeapon != 128))
        return FALSE;
    if (!(g_pBotManager[3401] || ((unsigned)iWeapon != 7 && (unsigned)iWeapon != 10)))
        return FALSE;
    for (int iSlot = 0; iSlot <= 9; iSlot++)
        for (CBasePlayerItem *pItem = BOTF(this, CBasePlayerItem *, 0x940 + iSlot * 4); pItem; pItem = pItem->m_pNext)   // hl.dll 0x10081063: m_pNext +0x74, m_iId +0x78
            if ((unsigned)pItem->m_iId == (unsigned)iWeapon)
                return TRUE;
    return FALSE;
}
