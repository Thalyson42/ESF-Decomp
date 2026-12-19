// scatterbeam.h -- CScatterBeam (arma do Krillin), CScatterAttack (raio principal) e CScatterSplit (raios secundarios). RECUPERADO.
#pragma once
#include "explodingattack.h"
#include "chargedattack.h"

class CScatterAttack : public CExplodingAttack     // classname "Scatter Beam"; 25 alvos max em m_hHit[] (+0x2e8, EHANDLE de 8 bytes)
{
public:
    short  m_sTrail, m_sSpriteA, m_sSpriteB;       // sprites do raio
    float  m_flRatio;
    EHANDLE m_hHit[25];                            // alvos ja atingidos (EHANDLE de 8 bytes)
    int    m_iNumHits;
    static CScatterAttack *ShootScatterBeam(entvars_t *pevOwner, Vector vecOrigin, Vector vecVelocity, int iDamage,
                                            short sSpriteA, short sSpriteB, short sSpriteTrail, float flRatio);
    void SplitThink(void);
    BOOL FInViewCone(CBaseEntity *pEntity);
};
class CScatterSplit : public CExplodingAttack      // classname "Scattering Beam"; persegue 1 alvo (EHANDLE em +0x2dc)
{
public:
    EHANDLE m_hTarget;                              // +0x2dc [OK]
    static CScatterSplit *ShootScatterSplit(entvars_t *pevOwner, Vector vecOrigin, Vector vecVelocity, int iDamage,
                                            short sSpriteA, short sSpriteB, short sSpriteTrail, float flRatio, CBasePlayer *pTarget);
    void ChaseThink(void);
    BOOL FInViewCone(CBaseEntity *pEntity);
};
class CScatterBeam : public CChargedAttack
{
public:
    unsigned short m_usSpriteTrail, m_usSpriteA, m_usSpriteB;    // +0x1d4/+0x1d6/+0x1d8 [OK]
    void Spawn(void);
    void Precache(void);
    int  GetItemInfo(ItemInfo *p);
    int  iItemSlot(void) { return 7; }
    void EmitChargeSound(void);
    void EmitShootSound(void);
    void ShootAttack(void);
};
