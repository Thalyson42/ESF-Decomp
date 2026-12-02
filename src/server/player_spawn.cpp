// player_spawn.cpp -- CBasePlayer::Spawn do ESF (0xfae80, 1906 bytes). RECUPERADO À MÃO do decomp + asm.
// Campos do jogador por offset (this+N) e do entvars por offset (pev+N), como no resto de player_*.cpp.
// ATENÇÃO decompilador: o valor de PFF(0x264) e PFF(0x370) vem de chamadas (x87), não de constantes (conferido no asm).
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "gamerules.h"
#include "esf_extras.h"
#include "esf_util.h"
#include "esf_classes.h"
#include "playermelee.h"
#include "swoop.h"

extern CGameRules *g_pGameRules;
extern cvar_t spawn_invulnerable_time;

#define PFI(off) (*(int *)((char *)this + (off)))
#define PFF(off) (*(float *)((char *)this + (off)))
#define PEI(off) (*(int *)((char *)pev + (off)))
#define PEF(off) (*(float *)((char *)pev + (off)))
#define PEDICT   (*(edict_t **)((char *)pev + 0x208))      // pev->pContainingEntity

void CBasePlayer::Spawn(void)
{
    PEI(0x000) = MAKE_STRING("player");        // classname
    PEF(0x160) = 100.0f;                        // health
    PEI(0x1bc) = 0;                             // armorvalue
    PEF(0x16c) = 2.0f;                          // takedamage = DAMAGE_AIM
    PEI(0x10c) = 3;                             // solid = SOLID_SLIDEBOX
    PEI(0x108) = 3;                             // movetype = MOVETYPE_WALK
    PEF(0x1b0) = PEF(0x160);                    // max_health
    PEI(0x1a4) = PEI(0x1a4) & 0x100000;         // flags: so mantem o bit herdado (FL_PROXY)
    *((char *)pev + 0x1a4) |= 8;                // FL_CLIENT
    PEF(0x1fc) = gpGlobals->time + 12.0f;       // air_finished
    PEF(0x1e0) = 2.0f;                          // dmg
    PEI(0x118) = 0;                             // effects
    PEI(0x170) = 0;                             // deadflag = DEAD_NO
    PEI(0x1d8) = 0;                             // dmg_take
    PEI(0x1dc) = 0;                             // dmg_save
    PEF(0x120) = 1.0f;                          // friction
    PEF(0x11c) = 1.0f;                          // gravity
    PFI(0x8f8) = -1;
    PFI(0x268) = 0;
    PFI(0x310) = 0;
    PFI(0x91c) = 0;
    g_engfuncs.pfnSetPhysicsKeyValue(PEDICT, "slj", "0");
    g_engfuncs.pfnSetPhysicsKeyValue(PEDICT, "hl", "1");
    PFI(0x938) = 0;                             // m_iFOV
    PEI(0x214) = 0;                             // pev->fov [OK] 0xfaff4; offsetof(entvars_t,fov)==0x214 no SDK
    PFI(0x93c) = -1;                            // m_iClientFOV
    PFI(0x998) = 0;
    PFI(0x7ac) = 0;
    PFI(0x8dc) = 0;
    PFF(0x168) = 0.5f;                          // m_flFieldOfView
    PFI(0x278) = 247;
    PFF(0x264) = UTIL_WeaponTimeBase();         // m_flNextAttack
    StartSneaking();                            // vtable +0x7c
    PFI(0x2dc) = 0;
    *((char *)this + 0x930) &= 0xf6;

    if (!m_pClass)
    {
        m_pClass = new CBaseClass(this);        // classe "padrao" (CBaseClass concreta no original)
        PFF(0x370) = m_pClass->GetTransFromPLMultiplier();
        SetPowerLevel(0);
        SetMaxPowerLevel(0);
        PFI(0x24c) = 0;
        PFI(0x74c) = 0;
        PFI(0x794) = 0;
        m_pClass->SetModel();
    }

    PEI(0x20c) = m_pClass->Classify();          // pev->playerclass
    if (m_pClass->Classify())
    {
        PFF(0x73c) = gpGlobals->time + spawn_invulnerable_time.value;   // protecao de spawn
        PFI(0x34c) = 1;
        PFI(0x350) = 1;
        PEI(0x15c) = 11;                        // renderfx = kRenderFxGlowShell
        PEF(0x14c) = 255.0f;                    // renderamt
        PEI(0x148) = 2;                         // rendermode
    }
    else
    {
        PFI(0x34c) = 0;
        PFI(0x350) = 0;
        PEI(0x148) = 0;
        PEI(0x15c) = 0;
    }

    PFI(0x320) = 0;                             // m_fFlying
    PFI(0x324) = 0;                             // m_fPoweredUp
    PFF(0x754) = 1.0f;                          // m_flSpeedMult
    PFI(0x32c) = 0;                             // m_fBlocking
    PFI(0x334) = 0;
    PFI(0x338) = 0;
    PFI(0x33c) = 0;
    PFI(0x348) = 0;
    PFI(0x354) = 0;
    PFI(0x358) = 0;
    PFI(0x35c) = 0;
    PFI(0x784) = 0;
    PFI(0x728) = 0;
    PFI(0x76c) = 0;
    PFI(0x75c) = 0;
    PFI(0x738) = 0;
    PFI(0x360) = 0;
    PFI(0x36c) = 0;
    PFI(0x364) = 0;
    PFI(0x368) = 0;
    PFI(0x378) = 0;
    PFI(0x37c) = 0;
    PFI(0x6c0) = 0;
    for (int i = 0; i <= 1; i++)
    {
        PFI(0x6a4 + i * 12) = 0;                // +1700
        PFI(0x6a8 + i * 12) = 0;
        PFI(0x6ac + i * 12) = 0;
        PFF(0x590 + i * 4) = -1.0f;             // +1424
    }
    PFI(0x6bc) = 0;
    PFI(0x580) = 0;
    PFI(0x598) = 0;
    PFI(0x59c) = 0;
    PFI(0x584) = 0;
    PFI(0x588) = 0;
    PFI(0x6a0) = 0;
    PFI(0x6c8) = 0;
    m_Melee.Reset();                            // +0x380
    m_Melee.SetAttacker(this);
    m_Swoop.Reset();                            // +0x504
    *(CBasePlayer **)((char *)this + 0x57c) = this;
    PFI(0x6d0) = 0;
    PFI(0x724) = 0;
    memset((char *)this + 1748, 0, 80);
    *((char *)pev + 0x118) &= 0x7f;             // effects &= ~EF_NODRAW(0x80)
    PFI(0x778) = 0;
    PFI(0x77c) = 0;
    *(EHANDLE *)((char *)this + 1928) = NULL;   // +0x788
    g_pGameRules->GetPlayerSpawnSpot(this);     // vtable +0x58
    PEI(0x128) = LookupActivity(ACT_IDLE);      // sequence

    Vector vMin(-4, -4, -9), vMax(4, 4, 9);
    UTIL_SetSize(pev, vMin, vMax);              // hull pequeno fixo
    PEF(0x174) = 0; PEF(0x178) = 0; PEF(0x17c) = 7.0f;   // view_ofs = (0, 0, 7)  (offsets do entvars ESF)
    Precache();                                 // vtable +0xc
    PFF(0x294) = 0; PFF(0x298) = 32.0f; PFF(0x29c) = 0;   // m_HackedGunPos = (0, 32, 0)

    if (PFI(0x2ac) == -1)                       // m_iPlayerSound
        ALERT(at_console, "Couldn't alloc player sound slot!\n");

    PFI(0x918) = 0;
    PFI(0x970) = 0;
    PFI(0x8fc) = 1;
    PFI(0x934) = -1;
    PFI(0x908) = 0;
    PFI(0x96c) = 0;
    PFI(0x92c) = -1;
    PFI(0x740) = 0;
    g_engfuncs.pfnSetClientMaxspeed(PEDICT, (float)GetMaxSpeed());
    PFI(0x990) = 0;
    PFI(0x98c) = 0;
    PFF(0x9dc) = gpGlobals->time;               // m_flNextChatTime
    g_pGameRules->PlayerSpawn(this);            // vtable +0x48
}
