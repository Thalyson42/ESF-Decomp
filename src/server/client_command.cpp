// client_command.cpp -- ClientCommand(edict_t*) do ESF (0x9fd60, 3630 bytes). RECUPERADO À MÃO do asm (tools/annotate_asm.py).
// Ordem dos testes identica ao binario: say, say_team, fullupdate, fov, use, weapon_*, lastinv, spectate, follownext,
// spec_mode, teleport, togglefly, turbo, +/-block, +/-powerup, ascend, descend, MakeCandy, change_class, change_team,
// ChangeClass (nome do personagem), identify, BotManager, CGameRules::ClientCommand, "Unknown command".
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "gamerules.h"
#include "esf_extras.h"
#include "esf_util.h"
#include "CBotManager.h"
#include "esf_classes.h"
#include <math.h>

extern CBotManager BotManager;
extern int gmsgVGUIMenu;
extern float g_flWeaponCheat;
extern cvar_t allowspectator, realteams;
void Host_Say(edict_t *pEntity, int teamonly);
void UTIL_SayText(const char *pText, CBaseEntity *pEntity);

#define FL_ESF_SPEC_FLAG 0x100000          // [OK] asm a00e7: test BYTE [pev+0x1a6],0x10 edict.v.flags & (1<<20) (byte +0x1a6 & 0x10); nome desconhecido

static void SendVGUIMenu(CBasePlayer *pPlayer, int iMenu)
{
    MESSAGE_BEGIN(MSG_ONE, gmsgVGUIMenu, NULL, pPlayer->pev->pContainingEntity);
        WRITE_BYTE(iMenu);
    MESSAGE_END();
}

void ClientCommand(edict_t *pEntity)
{
    const char *pcmd = CMD_ARGV(0);

    if (!pEntity->pvPrivateData)
        return;

    CBasePlayer *pPlayer = GetClassPtr((CBasePlayer *)&pEntity->v);

    if (FStrEq(pcmd, "say"))        { Host_Say(pEntity, 0); return; }          // [OK]
    if (FStrEq(pcmd, "say_team"))   { Host_Say(pEntity, 1); return; }          // [OK]
    if (FStrEq(pcmd, "fullupdate")) { GetClassPtr((CBasePlayer *)&pEntity->v)->ForceClientDllUpdate(); return; }

    if (FStrEq(pcmd, "fov"))
    {
        if (g_flWeaponCheat != 0.0f && CMD_ARGC() > 1)
            pPlayer->m_iFOV = atoi(CMD_ARGV(1));
        else
            CLIENT_PRINTF(pEntity, print_console, UTIL_VarArgs("\"fov\" is \"%d\"\n", (int)GetClassPtr((CBasePlayer *)&pEntity->v)->m_iFOV));
        return;
    }
    if (FStrEq(pcmd, "use"))        { pPlayer->SelectItem(CMD_ARGV(1)); return; }
    if (strstr(pcmd, "weapon_") && pcmd == strstr(pcmd, "weapon_"))
                                    { GetClassPtr((CBasePlayer *)&pEntity->v)->SelectItem(pcmd); return; }
    if (FStrEq(pcmd, "lastinv"))    { GetClassPtr((CBasePlayer *)&pEntity->v)->SelectLastItem(); return; }

    if (FStrEq(pcmd, "spectate"))
    {
        if (pEntity->v.flags & FL_ESF_SPEC_FLAG)                                // ja e espectador: vira observador
        {
            edict_t *pSpot = g_pGameRules->GetPlayerSpawnSpot(pPlayer);         // vtable +0x58
            Vector vecOrg = pEntity->v.origin;
            Vector vecAng = pSpot ? pSpot->v.angles : g_vecZero;
            pPlayer->StartObserver(vecOrg, vecAng);
            return;
        }
        if (allowspectator.value != 1) return;
        if (pPlayer->pev->iuser1 || pPlayer->f_728 || pPlayer->m_Melee.m_fInAdvMelee || pPlayer->f_364) return;

        if (pPlayer->IsAlive() && !(*((char *)pPlayer + 0x310) & 0x20))        // [OK] asm a01ca: test BYTE [pl+0x310],0x20 (apos IsAlive) flag +0x310
        {
            edict_t *pWorld = INDEXENT(0);
            entvars_t *pevWorld = pWorld ? &pWorld->v : NULL;
            g_pGameRules->PlayerKilled(pPlayer, pevWorld, pevWorld);            // vtable +0x6c: mata o jogador ao virar espectador
        }
        edict_t *pSpot = g_pGameRules->GetPlayerSpawnSpot(pPlayer);
        Vector vecOrg = pEntity->v.origin;
        Vector vecAng = pSpot ? pSpot->v.angles : g_vecZero;
        pPlayer->StartSpectator(vecOrg, vecAng);
        return;
    }
    if (FStrEq(pcmd, "follownext"))  { pPlayer->Spectator_FindNextPlayer(atoi(CMD_ARGV(1)) == 1); return; }
    if (FStrEq(pcmd, "spec_mode"))   { pPlayer->Spectator_SetMode(atoi(CMD_ARGV(1))); return; }

    if (FStrEq(pcmd, "teleport"))    { pPlayer->Teleport(); return; }
    if (FStrEq(pcmd, "togglefly"))   { if (!pPlayer->m_fFlying) pPlayer->StartFly(); else pPlayer->StopFly(); return; }
    if (FStrEq(pcmd, "turbo"))       { if (!pPlayer->m_fPoweredUp) pPlayer->StartTurbo(); else pPlayer->StopTurbo(); return; }   // [OK] asm a05af: cmp [pl+0x324] -> StartTurbo senao StopTurbo campo +0x324 = turbo
    if (FStrEq(pcmd, "+block"))      { if (!pPlayer->m_fBlocking) pPlayer->StartBlock(); return; }
    if (FStrEq(pcmd, "-block"))      { if (pPlayer->m_fBlocking) pPlayer->StopBlock(); return; }
    if (FStrEq(pcmd, "+powerup"))    { if (!pPlayer->f_330) pPlayer->StartPowerUp(); return; }
    if (FStrEq(pcmd, "-powerup"))    { if (pPlayer->f_330) pPlayer->StopPowerUp(); return; }
    if (FStrEq(pcmd, "ascend"))      { pPlayer->StartAscend(); return; }
    if (FStrEq(pcmd, "descend"))     { pPlayer->Descend(TRUE); return; }

    if (pPlayer->MakeCandy(pcmd))    return;

    float flLastClass = pPlayer->f_798;
    float flLastTeam  = *(float *)((char *)pPlayer + 0x79c);                    // [OK] asm a0950/a09eb: fadd [pl+0x79c] ultima troca de time
    char  szText[128 + 32];

    if (FStrEq(pcmd, "change_class"))
    {
        BOOL bElapsed = (flLastClass + 2.0 < gpGlobals->time);                  // 2 s entre trocas de personagem
        BOOL bWait = FALSE;
        if (!bElapsed && !pPlayer->pev->iuser1 && pPlayer->m_pClass->Classify())
            bWait = TRUE;
        else if (pPlayer->f_364)
            bWait = TRUE;

        if (bWait)
        {
            if (pPlayer->pev->iuser1) return;
            if (!pPlayer->m_pClass->Classify()) return;
            if (pPlayer->f_364) return;
            int n = (int)ceil(2.0 + flLastClass - gpGlobals->time);
            sprintf(szText, "You must wait %i more second(s) to change classes.\n", n);
            UTIL_SayText(szText, pPlayer);
            return;
        }
        if (pPlayer->pev->iuser1 && g_pGameRules->IsTeamplay()) return;
        SendVGUIMenu(pPlayer, (realteams.value == 1 && g_pGameRules->IsTeamplay()) ? 0x21 : 3);
        return;
    }

    if (FStrEq(pcmd, "change_team"))
    {
        if (g_pGameRules->IsTeamplay())
        {
            if (flLastTeam + 10.0 < gpGlobals->time || !pPlayer->pev->team)
            {
                SendVGUIMenu(pPlayer, 2);
                return;
            }
        }
        if (!g_pGameRules->IsTeamplay()) return;
        if (!pPlayer->pev->team) return;
        int n = (int)ceil(10.0 + flLastTeam - gpGlobals->time);
        sprintf(szText, "You must wait %i more second(s) to change teams.\n", n);
        UTIL_SayText(szText, pPlayer);
        return;
    }

    if (GetClassPtr((CBasePlayer *)&pEntity->v)->ChangeClass(pcmd))             // nome de personagem (goku, vegeta...)
        return;

    if (FStrEq(pcmd, "identify"))
    {
        ALERT(at_console, "ESF Beta 1.2.1, Public Version");
        return;
    }

    if (BotManager.HandleBotCommands(pEntity))
        return;

    if (g_pGameRules->ClientCommand(GetClassPtr((CBasePlayer *)&pEntity->v), pcmd))
        return;

    char command[128];
    strncpy(command, pcmd, 127);
    command[127] = '\0';
    ClientPrint(&pEntity->v, HUD_PRINTCONSOLE, UTIL_VarArgs("Unknown command: %s\n", command), NULL, NULL, NULL, NULL);
}
