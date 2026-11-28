// spectator_esf.cpp -- InitBodyQue e os pontos de entrada Spectator* (client.cpp do SDK). Iguais ao SDK:
// conferidos contra decomp_raw/_funcoes_livres (owner = entvars +0x198 [OK]; MAKE_STRING("bodyque") [OK]).
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "spectator.h"

extern DLL_GLOBAL edict_t *g_pBodyQueueHead;

void InitBodyQue(void)
{
    string_t istr = ALLOC_STRING("bodyque");   // [OK] o original usa MAKE_STRING: string no .rodata

    g_pBodyQueueHead = CREATE_NAMED_ENTITY(istr);
    entvars_t *pev = VARS(g_pBodyQueueHead);

    // Reserve 3 more slots for dead bodies
    for (int i = 0; i < 3; i++)
    {
        pev->owner = CREATE_NAMED_ENTITY(istr);
        pev = VARS(pev->owner);
    }

    pev->owner = g_pBodyQueueHead;
}

void SpectatorConnect(edict_t *pEntity)
{
    CBaseSpectator *pPlayer = (CBaseSpectator *)GET_PRIVATE(pEntity);   // [OK] edict+0x7c, com teste de edict nulo
    if (pPlayer)
        pPlayer->SpectatorConnect();
}

void SpectatorDisconnect(edict_t *pEntity)
{
    CBaseSpectator *pPlayer = (CBaseSpectator *)GET_PRIVATE(pEntity);
    if (pPlayer)
        pPlayer->SpectatorDisconnect();
}

void SpectatorThink(edict_t *pEntity)
{
    CBaseSpectator *pPlayer = (CBaseSpectator *)GET_PRIVATE(pEntity);
    if (pPlayer)
        pPlayer->SpectatorThink();
}
