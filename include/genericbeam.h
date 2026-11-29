// genericbeam.h -- CGenericBeam (feixe basico, cor conforme aura). RECUPERADO de decomp_raw/CGenericBeam
#pragma once
#include "controlledweapon.h"
#include "explodingattack.h"
// [OK] CGenericBall e a entidade-bola (GetClassPtr<CGenericBall>), base CExplodingAttack
class CGenericBall : public CExplodingAttack
{
public:
    static CGenericBall *ShootGenericBall(entvars_t *pevShooter, Vector vecOrigin, Vector vecVelocity, int iDamage, char *szClassname,
                                          float flScale, int iExplosionType, short sTrail, short sAStart, short sBStart,
                                          short sSpriteA, short sSpriteB, int iRadiusMult);   // __FP9entvars_sG6VectorT2iPcfisssssi
};
class CGenericBeam : public CControlledBeam
{
public:
    unsigned short m_usColor[5][5];   // +0x212.. [OK] indices 265..289 (shorts): [0]=trail [1]=A [2]=B [3]=AStart [4]=BStart, 5 cores
    char  m_fBallCharging;            // +0x210 [OK] 1 = carregando bola (secundario)
    void Spawn(void);
    void Precache(void);
    int  GetItemInfo(ItemInfo *p);
    int  iItemSlot(void) { return 3; }   // [OK]
    BOOL Deploy(void);
    void PrimaryAttack(void);
    void SecondaryAttack(void);
    void Shoot(void);
    void InitChargeSprite(void);
    void EnableChargeSprite(void);
    void DisableChargeSprite(void);
    void GrowChargeSprite(void);
    void RemoveChargeSprite(void);
    void EmitChargeSound(void);
    void EmitShootSound(void);
};
