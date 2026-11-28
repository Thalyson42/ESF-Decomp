// updateclient_esf.cpp -- UpdateClientData (DLL_FUNCTIONS.pfnUpdateClientData) do ESF.
// Recuperado de decomp_raw/_funcoes_livres/UpdateClientData__FPC7edict_siP12clientdata_s.c (0xa2ef0, 451 bytes).
// Diferencas para o SDK: sem logica de espectador (iuser1 == OBS_IN_EYE) e sem CLIENT_WEAPONS/sendweapons;
// bInDuck NAO e copiado (clientdata+0x44 nao e escrito). O entvars do ESF tem outro layout depois de +0x1a4,
// entao os campos sao lidos por offset de entvars (tools/data/entvars_offsets.txt).
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "const.h"
#include "usercmd.h"
#include "weaponinfo.h"
#include "entity_state.h"

#define EV(type, off) (*(type *)((byte *)&ent->v + (off)))   // [OK] campo do entvars do ESF pelo offset

void UpdateClientData(const edict_t *ent, int sendweapons, struct clientdata_s *cd)
{
    cd->flags       = EV(int, 0x1a4);                         // [OK] flags
    cd->health      = EV(float, 0x160);                       // [OK] health
    cd->viewmodel   = MODEL_INDEX(STRING(EV(int, 0xbc)));     // [OK] pfnModelIndex(viewmodel + pStringBase)
    cd->waterlevel  = EV(int, 0x1c0);
    cd->watertype   = EV(int, 0x1c4);
    cd->weapons     = EV(int, 0x168);

    cd->origin      = ent->v.origin;                          // [OK] +0x8
    cd->velocity    = ent->v.velocity;                        // [OK] +0x20
    cd->view_ofs    = EV(Vector, 0x174);
    cd->punchangle  = ent->v.punchangle;                      // [OK] +0x68

    cd->flTimeStepSound = EV(int, 0x224);
    cd->flDuckTime      = EV(int, 0x22c);
    cd->flSwimTime      = EV(int, 0x228);
    cd->waterjumptime   = EV(float, 0x1b4);                   // teleport_time

    strcpy(cd->physinfo, ENGINE_GETPHYSINFO(ent));            // [OK] pfnGetPhysicsInfoString

    cd->maxspeed    = EV(float, 0x210);
    cd->fov         = EV(float, 0x214);
    cd->weaponanim  = EV(int, 0x218);
    cd->pushmsec    = EV(int, 0x21c);

    cd->iuser1      = EV(int, 0x244);                         // [OK] sempre o proprio (sem override de espectador)
    cd->iuser2      = EV(int, 0x248);
    cd->vuser4.x    = EV(float, 0x288);                       // [OK] clientdata+0x1d0..0x1d8
    cd->vuser4.y    = EV(float, 0x28c);
    cd->vuser4.z    = EV(float, 0x290);
    cd->fuser1      = EV(float, 0x254);                       // clientdata+0x19c
    cd->fuser4      = EV(float, 0x260);                       // clientdata+0x1a8 (ki)
}
