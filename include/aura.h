// aura.h -- CAura (entidade de aura de ki que segue o jogador). RECUPERADO de decomp_raw/CAura.
#pragma once
class CAura : public CBaseAnimating
{
public:
    // [OK] m_pPlayer (Linux +0x2a8) e m_usTrailSprite (+0x2ac): campos nomeados; o layout real e decidido pelo compilador
    CBasePlayer *m_pPlayer;
    short m_usTrailSprite;
    CBasePlayer *Player(void)    { return m_pPlayer; }
    void  Spawn(void);
    void  Precache(void);
    int   TakeDamage(entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType);
    static CAura *Create(CBasePlayer *pPlayer);
    void  Destroy(void);
    void  RemoveThink(void);
    void  SetColor(void);
};
