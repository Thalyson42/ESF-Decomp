// fov_esf.cpp -- FInViewCone (funcao livre) e EntIsInFieldOfView. Recuperadas de decomp_raw/_funcoes_livres.
// Nota de layout: no original o primeiro dword de CBaseEntity e o pev (nao ha vptr em +0), por isso o asm de
// EntIsInFieldOfView faz [obj] -> pev. Aqui usamos o membro pev normalmente.
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "esf_util.h"

// [OK] 0x17ed10: igual a CBaseMonster::FInViewCone do SDK, mas com o cone fixo de 0.5 (cos 60 graus)
BOOL FInViewCone(Vector *pOrigin, edict_t *pEdict)
{
    UTIL_MakeVectors(pEdict->v.angles);                           // [OK] pev+0x50 = angles (edict+0xd0), nao v_angle

    Vector2D vec2LOS = (*pOrigin - pEdict->v.origin).Make2D();    // [OK] edict+0x88 = origin
    vec2LOS = vec2LOS.Normalize();                                // [OK] zero se comprimento 0

    return DotProduct(vec2LOS, gpGlobals->v_forward.Make2D()) > 0.5f;   // [OK] gpGlobals+0x28/+0x2c
}

// [OK] 0x17ecd0: o alvo e o ponto, o primeiro e quem olha
BOOL EntIsInFieldOfView(CBaseEntity *pViewer, CBaseEntity *pTarget)
{
    return FInViewCone(&pTarget->pev->origin, ENT(pViewer->pev));
}
