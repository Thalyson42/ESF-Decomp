// deathball.cpp -- RECUPERADO de decomp_raw/CDeathBall (Frieza). [OK] valores lidos do decompilado; [?] nomes de campos.
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "gamerules.h"
#include "weapons.h"
#include "player.h"
#include "effects.h"
#include "deathball.h"

void CDeathBall::Spawn(void)
{
    Precache();                      // [OK] vtable slot 1
    m_iId = 17;                      // [OK] +0x88
    m_iDefaultAmmo = 0;              // [OK] +0xc0
    m_iClip = -1;                    // [OK] +0xb0
    m_iMaxCharge = 45;                      // [OK] carga maxima
    m_iKiCost = 20;
    f_0cc = 0.5f;
    strncpy(m_szWeaponName, "deathball", 16);  // [OK] +0xd4
    FallInit();
}

void CDeathBall::Precache(void)
{
    f_1d8 = PRECACHE_MODEL("sprites/deathball.spr");   // [OK]
    PRECACHE_SOUND("weapons/deathball_fire.wav");
    PRECACHE_SOUND("weapons/deathball_charge.wav");
    PRECACHE_SOUND("frieza/deathball.wav");
}

int CDeathBall::GetItemInfo(ItemInfo *p)
{
    p->pszName   = STRING(pev->classname);    // [CORRIGIDO] asm a91d3: pev->classname + pStringBase(+0x98) -> ItemInfo+0x18
    p->pszAmmo1  = "ki";
    p->iMaxAmmo1 = -1;
    p->pszAmmo2  = NULL;
    p->iMaxAmmo2 = -1;
    p->iMaxClip  = -1;
    p->iSlot     = 5;
    p->iPosition = 3;
    m_iId = p->iId = 17;                      // [CORRIGIDO] asm a920e: this+0x88 = 0x11 tambem
    p->iWeight   = 5;
    p->iFlags    = 0;
    return 1;
}

void CDeathBall::InitChargeSprite(void)
{
    CSprite *s = CSprite::SpriteCreate("sprites/deathball.spr", m_pPlayer->pev->origin, TRUE);
    f_1d4 = (int)s;                                    // [OK] +0x1d4
    s->TurnOff();
    s->pev->scale = 0.00001f;                          // [OK]
    edict_t *pe = m_pPlayer->pev->pContainingEntity;
    if (pe)
    {
        s->pev->skin = ENTINDEX(pe);                   // [OK] +0x110
        s->pev->body = 3;                              // [OK] +0x114
        s->pev->aiment = pe;                           // [OK] +0x194
        s->pev->movetype = 12;                         // [OK] +0x108 MOVETYPE_FOLLOW
    }
    s->pev->rendermode  = kRenderTransAdd;             // [OK] +0x148 = 5
    s->pev->rendercolor = Vector(255, 255, 255);
    s->pev->renderamt   = 254;
    s->pev->renderfx    = 19;                          // [OK] +0x15c
    s->pev->framerate   = 10.0f;
}

void CDeathBall::GrowChargeSprite(void)
{
    ((CSprite *)f_1d4)->pev->scale = (float)((m_iCharge - 14.0f) * 0.012903225806451613);   // [OK] hl.dll 0x100670e0: (carga-14.0f) * double 0.4/31 (0x100ce2f0)
}

void CDeathBall::EnableChargeSprite(void)
{
    GrowChargeSprite();   // [OK] +0x174         // [OK] slot 0x174 = CDeathBall::GrowChargeSprite (relocacao)
    ((CSprite *)f_1d4)->TurnOn();
}

void CDeathBall::DisableChargeSprite(void)   { ((CSprite *)f_1d4)->TurnOff(); }     // [OK]
void CDeathBall::RemoveChargeSprite(void)    { UTIL_Remove((CBaseEntity *)f_1d4); } // [OK]

void CDeathBall::EmitChargeSound(void)
{
    EMIT_SOUND_DYN(ENT(m_pPlayer->pev->pContainingEntity), CHAN_WEAPON, "weapons/deathball_charge.wav", 1.0, 0.8, 0, 100);   // [OK]
}

void CDeathBall::EmitShootSound(void)
{
    m_pPlayer->EmitClassSound("deathball.wav");        // [OK]
    EMIT_SOUND_DYN(ENT(m_pPlayer->pev->pContainingEntity), CHAN_WEAPON, "weapons/deathball_fire.wav", 1.0, 0.8, 0, 100);
}

void CDeathBall::ShootAttack(void)
{
    UTIL_MakeVectors(m_pPlayer->pev->v_angle);         // [OK]
    Vector gun = m_pPlayer->GetGunPosition();                   // [OK] vfunc +0x1e0
    Vector start = gun + Vector(0, 0, 30) + gpGlobals->v_forward * 10;   // [OK] 30.0 e 10.0
    Vector vel   = gpGlobals->v_forward * 1900;                           // [OK]
    float ratio  = GetPowerRatio();
    CDeathBallAttack::ShootDeathBall(m_pPlayer->pev, start, vel, (int)(ratio * m_iCharge * 4.0),   // [OK] dano
                                     ((CSprite *)f_1d4)->pev->scale, (short)f_1d8);   // [OK] escala do sprite de carga (pev+0x144) e modelo (this+0x1d8)
}


// [OK] 0xa8d20 (838 bytes), decomp_raw/CDeathBallAttack. Mesmo molde de CKiAttack::ShootKiAttack, com gmsgBall.
extern int gmsgBall;
CDeathBallAttack *CDeathBallAttack::ShootDeathBall(entvars_t *pevShooter, Vector vecOrigin, Vector vecVelocity, int iDamage, float flScale, short sSprite)
{
    CDeathBallAttack *p = GetClassPtr((CDeathBallAttack *)NULL);   // [OK]
    p->Spawn();                                                    // [OK] vtable +8
    MESSAGE_BEGIN(MSG_ALL, gmsgBall);                              // [OK] tipo 2
        WRITE_SHORT(ENTINDEX(ENT(p->pev)));
        WRITE_SHORT(sSprite);
        WRITE_SHORT(26);                                           // [OK] 0x1a
    MESSAGE_END();
    SET_MODEL(ENT(p->pev), "sprites/null.spr");
    p->m_iRadiusMult = 5;                                          // [OK] +0x2d0
    p->m_iExplosionType = 5;                                       // [OK] +0x2d4
    p->pev->owner = ENT(pevShooter);                               // [OK] +0x198
    p->pev->classname = MAKE_STRING("Death Ball");                 // [OK] string em 0x19c6ee
    p->pev->movetype = 5;                                          // [OK]
    p->pev->solid = SOLID_TRIGGER;                                 // [OK] 1
    if (iDamage > 9999) iDamage = 9999;
    p->pev->dmg = (float)iDamage;                                  // [OK] +0x1e0
    p->pev->velocity = vecVelocity;                                // [OK] +0x20
    p->m_flSpeed = vecVelocity.Length();                           // [OK] +0x2a8
    p->pev->angles = UTIL_VecToAngles(vecVelocity);                // [OK] +0x50
    p->pev->scale = flScale;                                       // [OK] +0x144
    float flRadius = 80.0 * flScale * 0.5;                         // [OK]
    Vector vecDir = (vecVelocity.Length() == 0) ? Vector(0, 0, 1) : vecVelocity.Normalize();   // [OK] zero -> (0,0,1)
    vecOrigin = vecOrigin + vecDir * flRadius;                     // [OK]
    UTIL_SetOrigin(p->pev, vecOrigin);
    UTIL_SetSize(p->pev, Vector(-flRadius, -flRadius, -flRadius), Vector(flRadius, flRadius, flRadius));
    p->SetTouch(&CExplodingAttack::ExplodeTouch);                  // [OK]
    p->SetThink(&CMagicAttack::NormalThink);                       // [OK]
    p->pev->nextthink = gpGlobals->time;                           // [OK] +0x104
    return p;
}
