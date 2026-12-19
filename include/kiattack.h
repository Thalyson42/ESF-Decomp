// kiattack.h -- CKiAttack: bolas de ki simples (Renzoku, KiBlast...). RECUPERADO de decomp_raw/CKiAttack
#pragma once
#include "explodingattack.h"
class CKiAttack : public CExplodingAttack
{
public:
    static CKiAttack *ShootKiAttack(entvars_t *pevShooter, Vector vecOrigin, Vector vecVelocity, int iDamage, short sSpriteA, short sSpriteB, short sSpriteTrail);
    static CKiAttack *ShootCurvedKiAttack(entvars_t *pevShooter, Vector vecOrigin, Vector vecVelocity, int iDamage, short sSpriteA, short sSpriteB, short sSpriteTrail);
    void CurveThink(void);
    void DrawExplosionFX(int iType, Vector vecOrigin);
    float GetExplosionRadius(void);
    // campos do desvio curvo; hl.dll CurveThink (0x100037c0): +0x2c8 curve, +0x2d4 vel base, +0x2e0 decay, +0x2ec tempo inicial
    Vector m_vecCurve;      // deslocamento lateral
    Vector m_vecBaseVel;    // velocidade base
    Vector m_vecDecay;      // quanto o deslocamento perde por segundo
    float  m_flCurveStart;  // instante em que a curva comecou
};
