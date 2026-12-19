// Gerado por tools/gen_extras.py: campos ainda sem nome ([?] tipo int por padrão) e globais usados pelo código recuperado.
#pragma once
extern int g_fGameOver;
extern float g_flIntermissionStartTime;
extern int g_sRockGibs;
extern int gmsgAddEffect;
extern int gmsgBlockStruggle;
extern int gmsgCharge;
extern int gmsgCurWeapon;
extern int gmsgDetachTrail;
extern int gmsgEntEntTrail;
extern int gmsgExplosion;
extern int gmsgHealth;
extern int gmsgKillTrail;
extern int gmsgLogo;
extern int gmsgMaxHealth;
extern int gmsgMeleeAtkHud;
extern int gmsgMeleeFX;
extern int gmsgMeleeTxtHud;
extern int gmsgPowerStruggle;
extern int gmsgSetFOV;
extern cvar_t * melee_maxextanges;
extern cvar_t * melee_percentblocked;
extern cvar_t * melee_prepunch_delay;
extern cvar_t * melee_prepunch_delaystruggle;
extern cvar_t * melee_prepunch_driftspeed;
extern cvar_t * melee_prepunch_max;
extern cvar_t * melee_prepunch_maxstun;
extern cvar_t * melee_prepunch_mincombo;
extern cvar_t * melee_struggle_arrowtime;
extern cvar_t * melee_struggle_enddelay;
extern cvar_t * melee_struggle_maxarrows;
extern cvar_t * melee_struggle_maxextanges;
extern cvar_t * melee_struggle_startdelay;
extern cvar_t * melee_wallstick_maxtime;
extern cvar_t * melee_wallstick_mintime;
extern cvar_t * nomeleehittime;
#define ESF_PLAYER_UNNAMED \
    int f_10; \
    int f_174; \
    int f_1f4; \
    int f_1f8; \
    int f_1fc; \
    int f_24c; \
    float f_318; \
    float f_31c; \
    int f_324; \
    int f_328; \
    int f_330; \
    int f_334; \
    int f_338; \
    int f_33c; \
    int f_340; \
    int f_344; \
    int f_34c; \
    int f_350; \
    int f_354; \
    int f_358; \
    int f_35c; \
    int f_360; \
    int f_364; \
    int f_760;                /* [OK] numero da esfera carregada; hl.dll this+0x74c (Linux-0x14) */ \
    int f_368; \
    int f_374; \
    int f_378; \
    int f_37c; \
    char m_szModelName[128];  /* [OK] modelo atual (string); hl.dll this+0x58c (lea) */ \
    int f_6bc; \
    int f_6c8; \
    float f_724; \
    int f_728; \
    float f_72c; \
    int f_730; \
    float f_734; \
    int f_738; \
    float f_73c; \
    int f_74c; \
    int f_750; \
    float f_754; \
    int f_770; \
    float f_774; \
    int f_778; \
    int f_78; \
    int f_784; \
    int f_794; \
    int f_8d4; \
    int f_930; \
    int f_968; \
    float f_988; \
    int f_b84; \
    CBasePlayer *f_57c; /* [OK] ponteiro para si mesmo; hl.dll: mov [esi+0x568],esi (0x10033cf9) */ \
    float f_79c;  /* [OK] hora da ultima troca de time; hl.dll this+0x788 */ \
    float f_314;  /* [OK] m_fNextSuicideTime; hl.dll this+0x300 */ \
    int f_984;    /* [OK] mortes (deaths); hl.dll this+0x970 */ \
    EHANDLE f_788; /* [OK] alvo observado (m_hObserverTarget); hl.dll this+0x774 */ \
    int f_268;   /* [OK] zerado/iniciado no spawn; hl.dll this+0x254 (Linux-0x14) */ \
    int f_278;   /* [OK] zerado/iniciado no spawn; hl.dll this+0x264 (Linux-0x14) */ \
    int f_2dc;   /* [OK] zerado/iniciado no spawn; hl.dll this+0x2c8 (Linux-0x14) */ \
    int f_310;   /* [OK] zerado/iniciado no spawn; hl.dll this+0x2fc (Linux-0x14) */ \
    int f_348;   /* [OK] zerado/iniciado no spawn; hl.dll this+0x334 (Linux-0x14) */ \
    int f_740;   /* [OK] zerado/iniciado no spawn; hl.dll this+0x72c (Linux-0x14) */ \
    int f_75c;   /* [OK] zerado/iniciado no spawn; hl.dll this+0x748 (Linux-0x14) */ \
    int f_7ac;   /* [OK] zerado/iniciado no spawn; hl.dll this+0x798 (Linux-0x14) */ \
    float f_9dc;  /* [OK] m_flNextChatTime (intervalo de chat); hl.dll this+0x9c8 */ \
    int f_8dc;   /* [OK] zerado/iniciado no spawn; Windows = Linux-0x14 */ \
    int f_8f8;   /* [OK] -1 no spawn; hl.dll this+0x8e4; Windows = Linux-0x14 */ \
    int f_8fc;   /* [OK] 1 no spawn; Windows = Linux-0x14 */ \
    int f_908;   /* [OK] m_fWeapon (forca reenvio da arma); hl.dll this+0x8f4; Windows = Linux-0x14 */ \
    int f_918;   /* [OK] m_fNoPlayerSound (volume 0); hl.dll this+0x904; Windows = Linux-0x14 */ \
    int f_91c;   /* [OK] hl.dll this+0x908; Windows = Linux-0x14 */ \
    int f_92c;   /* [OK] -1 no spawn; Windows = Linux-0x14 */ \
    int f_934;   /* [OK] -1 no spawn; Windows = Linux-0x14 */ \
    int f_938;   /* [OK] m_iFOV; hl.dll this+0x924; Windows = Linux-0x14 */ \
    int f_93c;   /* [OK] m_iClientFOV; hl.dll this+0x928; Windows = Linux-0x14 */ \
    int f_96c;   /* [OK] zerado/iniciado no spawn; Windows = Linux-0x14 */ \
    int f_970;   /* [OK] zerado/iniciado no spawn; Windows = Linux-0x14 */ \
    int f_98c;   /* [OK] zerado/iniciado no spawn; Windows = Linux-0x14 */ \
    int f_990;   /* [OK] zerado/iniciado no spawn; Windows = Linux-0x14 */ \
    int f_998;   /* [OK] hl.dll this+0x984; Windows = Linux-0x14 */ \
    EHANDLE f_90c;  /* [OK] entidade segurada (soltada com Use); hl.dll this+0x8f8 */ \
    int f_584;                /* [OK] corpo pendente (SetBodyPart); hl.dll this+0x570 (0x319a0) */ \
    int f_588;                /* [OK] corpo atual; hl.dll this+0x574 */ \
    float f_590[2];           /* [OK] dois slots de tempo, init -1.0; hl.dll this+0x57c */ \
    float f_598;              /* [OK] instante em que o corpo pendente vale; hl.dll this+0x584 */ \
    float f_59c;              /* [OK] cooldown (+0.2 s); hl.dll this+0x588 */ \
    int f_6a0;                /* [OK] flag; hl.dll this+0x68c (cmp em 0x10031a01) */ \
    float f_6a4[2][3];        /* [OK] dois slots de vetor; hl.dll this+0x690 */ \
    int f_6c0;                /* [OK] hl.dll this+0x6ac */ \
    float f_6d4[5][4];        /* [OK] historico de 5 posicoes (x,y,z,tempo) de 16 bytes; hl.dll this+0x6c0..0x710 (f_724 logo depois em 0x710) */ \
    int f_178;                /* [OK] atividade desejada (IdealActivity); hl.dll this+0x164 (animacao 0x10037050) */ \
    int f_77c;                /* [OK] tipo (1 chao / 2 voo) da ultima anim de corpo todo; hl.dll this+0x768 */ \
    float f_58c;              /* [OK] instante em que ficou parado (deep_idle apos 5 s) */ \
    char m_szAttackSuffix[48];/* [OK] nome da arma/ataque atual p/ ref_*_<nome>; hl.dll this+0x998, proximo campo +0x9c8 => max 48 bytes */ \
    int f_c; \

