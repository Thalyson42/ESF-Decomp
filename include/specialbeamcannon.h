// specialbeamcannon.h -- RECUPERADO de decomp_raw/CSpecialBeamCannon (Piccolo/Cell). Derivada de CChargedAttack.
#pragma once
#include "chargedattack.h"
#include "explodingattack.h"
// [OK] entidade do ataque (GetClassPtr<CSpecialBeamCannonAttack>), base CExplodingAttack
class CSpecialBeamCannonAttack : public CExplodingAttack
{
public:
    static CSpecialBeamCannonAttack *ShootSbc(entvars_t *pevShooter, Vector vecOrigin, Vector vecVelocity, int iDamage,
        short sTrail, short sSpriteA, short sSpriteB, short sOrbitTrail, short sOrbitA, short sOrbitB, int iRadiusMult);   // __FP9entvars_sG6VectorT2issssssi
};
class CSpecialBeamCannon : public CChargedAttack
{
public:
    // [?] campos proprios (0x1d4 sprite, 0x1d8.. modelos/sprites); base: CChargedAttack
    int   f_1d4;
    short m_usTrail, m_usOrbitTrail, m_usSpriteA, m_usSpriteB, m_usOrbitA, m_usOrbitB;   // +0x1d8..+0x1e2
    void Spawn(void);
    void Precache(void);
    int  GetItemInfo(ItemInfo *p);
    int  iItemSlot(void) { return 4; }
    virtual void InitChargeSprite(void);
    virtual void EnableChargeSprite(void);
    virtual void DisableChargeSprite(void);
    virtual void RemoveChargeSprite(void);
    virtual void EmitChargeSound(void);
    virtual void EmitShootSound(void);
    virtual void ShootAttack(void);
};
