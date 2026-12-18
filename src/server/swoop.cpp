// swoop.cpp -- CSwoop recuperado (hl_i386.so, ESF 1.2.3). Funcoes pequenas lidas do decompilado/asm.
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "esf_classes.h"
#include "aura.h"
#include "swoop.h"

#define OWNER_CLASS(pl) (*(CBaseClass **)((char *)(pl) + 0x764))   // [OK] CBasePlayer::m_pClass

void CSwoop::Reset(void)                       // 0x123940 [OK]
{
    m_iNullKeyset = 0;
    m_flStartTime = 0;
    m_iType = -1;
    f_04 = 0;
    f_08 = 0;
    ResetAllDT();
    m_pPlayer = NULL;
}

void CSwoop::ResetDT(double_tap_s *pDT)        // 0x1239a0 [OK]
{
    memset(pDT, 0, sizeof(double_tap_s));
}

void CSwoop::ResetAllDT(void)                  // 0x1239d0 [OK]
{
    for (int i = 0; i <= 5; i++)
        ResetDT(&m_DT[i]);
}

void CSwoop::ResetAllDTExcept(int iExcept)     // 0x123a20 [OK]
{
    for (int i = 0; i <= 5; i++)
        if (i != iExcept)
            ResetDT(&m_DT[i]);
}

int CSwoop::GetSwoopStartKi(void)              // 0x123a70 [OK]
{
    return f_04 ? 30 : 20;
}

float CSwoop::GetSwoopSpeed(void)              // 0x123df0 [OK]
{
    return (float)(m_pPlayer->m_pClass->GetStartSpeed() * 3.7);
}

float CSwoop::GetSwoopBoostSpeed(void)         // 0x123e40 [OK]
{
    return (float)(m_pPlayer->m_pClass->GetStartSpeed() * 4.6);
}

float CSwoop::SwoopSlowdown(void)              // 0x123fc0 [OK]
{
    return m_iType == 5 ? 0.85f : 1.0f;
}

void CSwoop::AddToNullKeyset(int iFlags)       // 0x124550 [OK]
{
    m_iNullKeyset |= iFlags;
}

void CSwoop::RemoveFromNullKeyset(int iFlags)  // 0x124560 [OK]
{
    m_iNullKeyset &= ~iFlags;
}

void CSwoop::AddAllToNullKeyset(void)          // 0x124580 [OK]
{
    for (int i = 0; i <= 5; i++)
        AddToNullKeyset(DirectionsToFlags(i));
}

int CSwoop::DirectionsToFlags(int iDir)        // 0x1246d0 [OK] (tabela de salto lida do asm)
{
    switch ((unsigned)iDir) {
    case 0: return 2;
    case 1: return 4;
    case 2: return 0x80;
    case 3: return 0x100;
    case 4: return 8;
    case 5: return 0x10;
    }
    return 0;
}

float CSwoop::GetSwoopTime(void)               // 0x124750 [OK]
{
    return m_flStartTime == 0 ? 0 : gpGlobals->time - m_flStartTime;
}

#define PLI(off) (*(int *)((char *)m_pPlayer + (off)))   // campo sem nome do CBasePlayer, por offset

int CSwoop::CanSwoop(double_tap_s *pDT, int iDir)   // 0x123e90 [OK] (x87 lido do asm)
{
    if ((!m_pPlayer->f_37c || (f_04 && iDir != m_iType))
        && pDT->f_0c != 0 && pDT->f_00 != 0.0f && pDT->f_04 != 0.0f
        && !(gpGlobals->time - pDT->f_08 < 0.05))
        return 1;
    return 0;
}

int CSwoop::CanUseDirections(void)             // 0x123f20 [OK] campos do jogador conferidos no asm, nomes [OK] asm 123f3a..123fa1: offsets e ordem conferem; nomes dos campos desconhecidos
{
    if (!m_pPlayer->f_364 && !m_pPlayer->f_330 && !m_pPlayer->f_334 && !m_pPlayer->f_33c && m_pPlayer->IsAlive()   // IsAlive = vfunc +0x8c
        && !m_pPlayer->f_328 && !m_pPlayer->f_340 && !m_pPlayer->f_770 && !m_pPlayer->f_6bc && !m_pPlayer->m_Melee.m_fTossing && !m_pPlayer->m_fBlocking)
        return 1;
    return 0;
}

void CSwoop::HandleSwoop(void)                 // 0x123ff0 [OK] x87 lido do asm
{
    if (m_flStartTime + 2.85 < gpGlobals->time) {      // duracao maxima do swoop
        StopSwoop();
        return;
    }
    float flRamp = 0;
    if (m_flStartTime + 0.75 > gpGlobals->time)        // fase inicial de impulso: 1 -> 0 em 0.75s
        flRamp = 1.0 - (gpGlobals->time - m_flStartTime) / 0.75;
    float flSpeed = GetSwoopSpeed();
    float flBoost = GetSwoopBoostSpeed();
    float flResult = SwoopSlowdown() * (flRamp * flBoost + flSpeed);
    m_flSpeed = flResult;                              // +0x14
    *(float *)((char *)m_pPlayer->pev + 0x28c) = flResult;   // pev+0x28c [OK] (offset do entvars do ESF; no SDK 2.x seria 0x220)
}

#define PL_BUTTON (m_pPlayer->pev->button)

int CSwoop::IsHolding(int iDir)                // 0x1245d0 [OK] (tabela de salto lida do binario)
{
    switch ((unsigned)iDir) {
    case 0: if (m_iNullKeyset & 0x02) return 0; return PL_BUTTON & 0x02;
    case 1: if (m_iNullKeyset & 0x04) return 0; return PL_BUTTON & 0x04;
    case 2: if (m_iNullKeyset & 0x80) return 0; return (PL_BUTTON & 0x280) != 0;
    case 3: if (m_iNullKeyset & 0x100) return 0; return (PL_BUTTON & 0x500) != 0;
    case 4: if (m_iNullKeyset & 0x08) return 0; return PL_BUTTON & 0x08;
    case 5: if (m_iNullKeyset & 0x10) return 0; return PL_BUTTON & 0x10;
    }
    return 0;
}

void CSwoop::ManageNullKeyset(void)            // 0x124490 [OK] solta da lista de teclas anuladas as que ja foram soltas
{
    for (int i = 0; i <= 5; i++) {
        if (i == 2 || i == 3)                  // esquerda/direita tratadas abaixo (bits 0x80/0x100 <-> botoes 0x200/0x400)
            continue;
        int iFlags = DirectionsToFlags(i);
        if ((iFlags & m_iNullKeyset) && !(iFlags & PL_BUTTON))
            RemoveFromNullKeyset(DirectionsToFlags(i));
    }
    if ((m_iNullKeyset & 0x80) && !(PL_BUTTON & 0x200))
        m_iNullKeyset &= ~0x80;
    if ((m_iNullKeyset & 0x100) && !(PL_BUTTON & 0x400))
        m_iNullKeyset &= ~0x100;
}

Vector CSwoop::GetCurrentDirection(void)       // 0x124390 [OK] (tabela lida do binario)
{
    UTIL_MakeVectors(m_pPlayer->pev->v_angle);
    if (f_04 && (unsigned)m_iType <= 5) {
        switch (m_iType) {
        case 0: return gpGlobals->v_up;
        case 1: return -gpGlobals->v_up;
        case 2: return -gpGlobals->v_right;
        case 3: return gpGlobals->v_right;
        case 5: return -gpGlobals->v_forward;
        }
    }
    return gpGlobals->v_forward;               // tipo 4 e padrao
}

// entvars do ESF difere do SDK em alguns campos: usar offsets lidos do asm
#define PEV_I(off) (*(int *)((char *)m_pPlayer->pev + (off)))
#define PEV_F(off) (*(float *)((char *)m_pPlayer->pev + (off)))
#define PEV_EDICT  (*(edict_t **)((char *)m_pPlayer->pev + 0x208))   // pev->pContainingEntity

void CSwoop::StartSwoop(int iDir)              // 0x1240b0 [OK] (asm conferido)
{
    if (m_pPlayer->m_fFlying)                                   // voando
        m_pPlayer->StopFly();
    int iChained = f_04;                              // ja estava num swoop (encadeado)
    f_04 = 1;
    m_iType = iDir;
    m_flSpeed = GetSwoopSpeed() + GetSwoopBoostSpeed();
    m_flStartTime = gpGlobals->time;
    m_pPlayer->f_37c = 1;
    PEV_F(0x11c) = 1e-7f;                             // pev->gravity ~ 0
    PEV_I(0x108) = 11;                                // [OK] pev->movetype = 11 (modo de voo do ESF, asm 0x12413a)
    (&m_pPlayer->m_Melee)->RemoveAllAnims();   // m_Melee
    PEV_F(0x288) = (float)iDir;
    PEV_F(0x28c) = m_flSpeed;                         // maxspeed
    if (iChained)
        f_08 = 1;
    if (!m_pPlayer->f_76c) {
        m_pPlayer->f_76c = (int)(size_t)CAura::Create(m_pPlayer);
        return;
    }
    EMIT_SOUND_DYN(PEV_EDICT, 3, iChained ? "weapons/chainswoop.wav" : "weapons/swoop.wav", 1.0f, 0.8f, 0, 100);
}

void CSwoop::StopSwoop(void)                   // 0x124200 [OK] (asm conferido)
{
    f_04 = 0;
    f_08 = 0;
    m_iType = -1;
    m_flSpeed = 0;
    m_flStartTime = 0;
    m_pPlayer->f_37c = 0;
    PEV_F(0x288) = 0;                                 // zera pev+0x288..0x290
    PEV_F(0x28c) = 0;
    PEV_F(0x290) = 0;
    ResetAllDT();
    if (m_pPlayer->f_76c) {
        if (m_pPlayer->m_fPoweredUp) {                             // powerup ligado: aura fica, so o som
            EMIT_SOUND_DYN(PEV_EDICT, 3, "weapons/aura.wav", 1.0f, 0.8f, 0, 100);
        } else {
            ((CAura *)(size_t)m_pPlayer->f_76c)->Destroy();
            m_pPlayer->f_76c = 0;
        }
    }
    m_pPlayer->m_fFlying = 0;
    if (PEV_I(0x1a4) & FL_ONGROUND) {                 // pev->flags
        PEV_F(0x11c) = 1.0f;                          // gravity normal
        PEV_I(0x108) = MOVETYPE_WALK;
    } else {
        m_pPlayer->StartFly();
    }
    (&m_pPlayer->m_Melee)->SetMovementFlags(m_iNullKeyset);
    if (PL_BUTTON & 2) AddToNullKeyset(2);            // segura pulo/agachar: so vale depois de soltar
    if (PL_BUTTON & 4) AddToNullKeyset(4);
}

int CSwoop::SetSwoopAnim(char *szAnim, int &iActivity)   // 0x124790 [OK] (tabela e strings lidas do binario)
{
    strcpy(szAnim, "swoop_");
    switch ((unsigned)m_iType) {
    case 0: strcat(szAnim, "up");       iActivity = 103; break;
    case 1: strcat(szAnim, "down");     iActivity = 104; break;
    case 2: strcat(szAnim, "left");     iActivity = 101; break;
    case 3: strcat(szAnim, "right");    iActivity = 102; break;
    case 5: strcat(szAnim, "backward"); iActivity = 100; break;
    default: strcat(szAnim, "forward"); iActivity = 99; break;   // tipo 4 e invalido
    }
    return 0;
}

// 0x123a90 [OK] (fluxo reconstruido do asm; o decompilado tinha gotos confusos)
// Cada direcao (0..5) tem um double_tap_s: f_00 = 1o toque, f_04 = soltou, f_08 = 2o toque, f_0c = soltou ao menos uma vez.
// Duplo toque na direcao dentro de 0.35s (apos soltar) inicia o swoop; soltar a tecla do swoop em andamento o encerra.
void CSwoop::ManageSwoop(void)
{
    if (!m_pPlayer || !m_pPlayer->IsAlive())            // vfunc +0x8c
        return;
    ManageNullKeyset();
    if (!CanUseDirections()) {
        for (int i = 0; i <= 5; i++)
            if (m_DT[i].f_00 != 0.0f)
                ResetDT(&m_DT[i]);
    } else {
        for (int i = 0; i <= 5; i++) {
            double_tap_s *d = &m_DT[i];
            if (IsHolding(i)) {
                if (d->f_0c) {
                    if (d->f_08 == 0.0f) {
                        if (gpGlobals->time - d->f_04 < 0.35) {
                            d->f_08 = gpGlobals->time;             // segundo toque dentro da janela
                        } else {
                            AddToNullKeyset(DirectionsToFlags(i)); // demorou: ignora a tecla ate soltar
                            ResetDT(d);
                        }
                    } else if (CanSwoop(d, i)) {
                        if (m_pPlayer->UseKi(GetSwoopStartKi())) {
                            if (f_04) {                            // encadeando a partir de outro swoop
                                m_iNullKeyset = 0;
                                AddToNullKeyset(DirectionsToFlags(m_iType));
                            }
                            ResetAllDTExcept(i);
                            StartSwoop(i);
                        }
                    }
                } else if (d->f_00 == 0.0f) {
                    d->f_00 = gpGlobals->time;                     // primeiro toque
                }
            } else {
                if (d->f_00 != 0.0f && d->f_04 == 0.0f && !IsHolding(i)) {
                    if (!(gpGlobals->time - d->f_00 < 0.4)) {      // segurou demais o 1o toque
                        AddToNullKeyset(DirectionsToFlags(i));
                        ResetDT(d);
                        continue;
                    }
                    d->f_04 = gpGlobals->time;
                    d->f_0c = 1;
                }
                if (d->f_08 == 0.0f || IsHolding(i))
                    continue;
                if (gpGlobals->time - d->f_08 < 0.05) {
                    ResetDT(d);
                } else {
                    ResetDT(d);
                    if (i == m_iType)
                        StopSwoop();                               // soltou a tecla do swoop em andamento
                }
            }
        }
    }
    if (f_04)
        HandleSwoop();
}
