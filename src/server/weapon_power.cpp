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
