// weapon_power.cpp -- CBasePlayerWeapon::GetPowerRatio (0x138b90, 44 bytes). [OK]
// Todas as armas/ataques do ESF herdam este metodo; antes cada classe tinha uma declaracao propria (errada).
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"

float CBasePlayerWeapon::GetPowerRatio(void)
{
    return m_pPlayer->GetPowerRatio();   // [OK] CBasePlayer::GetPowerRatio(weapon+0x80 = m_pPlayer)
}

// ---- DefaultDeploy(char*) 0x138b10 [OK] ----
// Overload ESF de 1 argumento (17 chamadores nas armas; o de 4 args em 0x138bc0 nao tem chamador no mod):
// so grava a extensao de animacao do jogador; NAO mexe em viewmodel/weaponmodel nem envia anim.
BOOL CBasePlayerWeapon::DefaultDeploy(char *szAnimExt)
{
    if (!CanDeploy())                                    // [OK] vtable +0xf8
        return FALSE;
    strcpy(m_pPlayer->m_szAnimExtention, szAnimExt);     // [OK] player+0x9ac
    m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.5;   // [OK] player+0x264, double 0.5
    m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 1.0;          // [OK] weapon+0xa4
    return TRUE;
}
