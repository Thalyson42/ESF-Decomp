// player_misc.cpp -- métodos diversos do CBasePlayer no ESF: RemoveSpecialModes, RemoveAllWeapons, CanMelee, UpdateOldPositions.
// RECUPERADO À MÃO de decomp_raw/CBasePlayer/*.c; campos sem nome acessados por offset (PFI/PFF).
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "gamerules.h"
#include "weapons.h"
#include "player.h"
#include "client.h"
#include "esf_classes.h"
#include "aura.h"

extern int gmsgStopTransformFX, gmsgWeaponUpdate, gmsgCurWeapon;
extern cvar_t *nomeleehittime;
void UTIL_Model_RemoveAll(int iEnt);
#define PFI(off) (*(int *)((char *)this + (off)))
#define PFF(off) (*(float *)((char *)this + (off)))
// FPlayerCanTakeDamage é virtual (vtable +0x40); ligação direta ao símbolo como em outros arquivos
extern BOOL GameRules_FPlayerCanTakeDamage(void *pRules, CBasePlayer *pPlayer, CBaseEntity *pAttacker) asm("FPlayerCanTakeDamage__10CGameRulesP11CBasePlayerP11CBaseEntity");

// Desliga tudo que o jogador estava fazendo (transformação, powerup, block, voo, turbo, swoop, melee, wall jump...)
// Usado ao morrer, virar espectador/observador e trocar de time.
void CBasePlayer::RemoveSpecialModes(void)
{
    if (f_344) UTIL_ScreenFade(this, Vector(255, 255, 255), 0, 0, 255, 0);     // [OK] asm f3b48: cmp [this+0x344] +0x344: fade ativo
    if (f_770) {
        Descend(1);
        MESSAGE_BEGIN(MSG_ALL, gmsgStopTransformFX, pev->origin);
            WRITE_BYTE(ENTINDEX(edict()));
        MESSAGE_END();
        UTIL_Model_RemoveAll(ENTINDEX(edict()));
    }
    if (f_330) StopPowerUp();
    if (m_fBlocking) StopBlock();
    if (m_fFlying) StopFly();
    if (m_fPoweredUp) StopTurbo();
    f_348 = 0;                                               // [OK] asm f3c69: mov [this+0x348],0 nome desconhecido
    if (m_Swoop.f_04) StopSwoop();
    if (f_76c) ((CAura *)(size_t)f_76c)->Destroy();              // [OK] asm f3c88..f3c9b: testa nulo antes de Destroy (+0x76c) o binário testa nulo
    f_76c = 0;
    while (m_pClass->CanDescend()) Descend(1);                    // volta à forma base

    if (f_37c) {                                                  // estado "preso" (melee/throw/wall jump)
        if (m_Melee.m_fTossing) m_Melee.StopThrow();
        if (m_Melee.m_fInAdvMelee && m_Melee.m_fIsAttacker) m_Melee.StopMelee(0);   // [OK] asm f3d05/f3d0e: [m_Melee+0x144] e [m_Melee+0x138] campos +0x144/+0x138 da CPlayerMelee
        if (f_6c8) RemoveWallJump();
        f_37c = 0;
    }
    if (!m_Melee.m_fInAdvMelee) m_Melee.Reset();
    if (pev->flags & FL_FROZEN) pev->flags &= ~FL_FROZEN;         // [OK] 0x1000

    for (int i = 0; i <= 1; i++) {                                // dois slots de vetor+tempo (+0x6a4 / +0x590)
        f_6a4[i][0] = 0; f_6a4[i][1] = 0; f_6a4[i][2] = 0;
        f_590[i] = -1.0f;
    }
    f_6bc = 0;
    f_59c = 0;
    f_378 = 0;
    f_598 = 0;
    f_584 = 0;
    f_580 = 0;
    f_6c0 = 0;
    f_34c = 0;
    if (f_350) {
        f_350 = 0;
        pev->rendermode = 0;                                      // [OK] pev+0x148
        pev->renderfx = 0;                                        // [OK] pev+0x15c
    }
}

// Versão ESF de RemoveAllItems: 10 slots de arma; iFlag != 0 também zera pev->weapons.
void CBasePlayer::RemoveAllWeapons(int iFlag)
{
    if (m_pActiveItem) {
        m_pActiveItem->Holster(0);                                // [OK] vfunc +0x104 = CBasePlayerItem::Holster(int) (relocacao)
        m_pActiveItem = NULL;
    }
    m_pLastItem = NULL;                                           // +0x970
    for (int i = 0; i <= 9; i++) {
        m_pActiveItem = m_rgpPlayerItems[i];
        while (m_pActiveItem) {
            MESSAGE_BEGIN(MSG_ONE, gmsgWeaponUpdate, NULL, pev);
                WRITE_CHAR(-m_pActiveItem->m_iId);                // [OK] +0x88 (id negativo = remove)
            MESSAGE_END();
            CBasePlayerItem *pItem = m_pActiveItem;
            CBasePlayerItem *pNext = pItem->m_pNext;              // +0x84
            pItem->Drop();                                        // [OK] vfunc +0x114 = CBasePlayerItem::Drop (relocacao)
            m_pActiveItem = pNext;
        }
        m_rgpPlayerItems[i] = NULL;
    }
    m_pActiveItem = NULL;
    pev->viewmodel = 0;
    pev->weaponmodel = 0;
    if (iFlag) pev->weapons = 0;
    UpdateClientData();                                      // [OK] vtable +0x204 = UpdateClientData (relocacao)
    MESSAGE_BEGIN(MSG_ONE, gmsgCurWeapon, NULL, pev);
        WRITE_BYTE(0); WRITE_BYTE(0); WRITE_BYTE(0);
    MESSAGE_END();
}

// Este jogador pode atacar pOther em melee? (pOther em estado especial, ocupado ou protegido → não)
BOOL CBasePlayer::CanMelee(CBasePlayer *pOther)
{
    // hl.dll 0x10031ee0: campos de pOther por nome (offsets crus do Linux nao valem no Windows)
    int st = pOther->m_Melee.m_iThrowState;                       // [OK] hl.dll [+0x3d4]: 4,6,3,5
    if (st == 4 || st == 6 || st == 3 || st == 5) return FALSE;
    if (pOther->m_fInPowerStruggle || pOther->m_fBlockStruggling || pOther->m_fInBlockStruggle || pOther->m_fWaitingCandy ||
        pOther->f_770 || pOther->f_6bc || pOther->f_350) return FALSE;   // hl.dll 0x340,0x344,0x348,0x350,0x75c,0x6a8,0x33c
    if (!pOther->IsAlive()) return FALSE;                          // [OK] vfunc +0x84 (MSVC) = IsAlive
    if (pOther->m_Melee.m_fInAdvMelee) return FALSE;               // hl.dll [+0x4b4]
    if (gpGlobals->time - nomeleehittime->value < pOther->m_Melee.f_024) return FALSE;   // tempo minimo entre hits ([+0x394])
    return GameRules_FPlayerCanTakeDamage(g_pGameRules, this, pOther) ? TRUE : FALSE;
}

// Guarda a posição a cada 0.2 s quando o jogador andou mais de 200 unidades (histórico de 5 pontos em +0x6d4, 16 bytes cada).
void CBasePlayer::UpdateOldPositions(void)
{
    f_724 = gpGlobals->time + 0.2;
    Vector cur = pev->origin;
    Vector last(f_6d4[0][0], f_6d4[0][1], f_6d4[0][2]);
    if ((cur - last).Length() <= 200.0f) return;
    for (int i = 4; i >= 1; i--)                                  // desloca o histórico (o binário também copia o índice 0 de fora)
        memcpy(f_6d4[i], f_6d4[i - 1], 16);
    f_6d4[0][0] = cur.x; f_6d4[0][1] = cur.y; f_6d4[0][2] = cur.z;
    f_6d4[0][3] = gpGlobals->time;
}
