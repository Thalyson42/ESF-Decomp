#!/bin/bash
# Checagem de sintaxe (sem linkar) das fontes recuperadas, contra uma CÓPIA do HL SDK com os campos ESF injetados
# em CBasePlayer (include/player_esf.h). Uso: tools/syntax_check.sh arquivo.cpp [...]   (HLSDK=/caminho/hlsdk)
H=${HLSDK:-/home/claude/hlsdk}
B=${BUILD:-/tmp/esf_sdk}
if [ ! -d $B ]; then
  mkdir -p $B && cp -r $H/dlls $H/engine $H/common $H/pm_shared $H/public $B/
  # injeta os campos ESF logo após "public:" da CBasePlayer
  python3 - "$B/dlls/player.h" <<'PY'
import sys,re
p=sys.argv[1]; t=open(p).read()
i=t.index('class CBasePlayer')
pre='class CBasePlayer;\n#include "playermelee.h"\n#include "player_esf.h"\n#include "player_esf_methods.h"\n#include "player_esf_manual.h"\n#include "esf_extras.h"\n'
j=t.index('public:',i)+len('public:')
t=t[:i]+pre+t[i:j]+'\n\tESF_PLAYER_FIELDS\n\tESF_PLAYER_UNNAMED\n\tESF_PLAYER_METHODS\n\tESF_PLAYER_EXTRA\n'+t[j:]
# funções que o ESF define fora de linha (no SDK são inline no header): vira só declaração
import re,glob
names=set()
for f in glob.glob('src/server/*.cpp'):
    for l in open(f,errors='ignore'):
        m=re.match(r'^[\w:\*& ]+?CBasePlayer::(\w+)\(',l)
        if m: names.add(m.group(1))
for n in names:
    t=re.sub(r'(\b%s\s*\([^)]*\))\s*(const)?\s*\{[^{}]*\}'%n, r'\1;', t)
open(p,'w').write(t)
PY
  python3 - "$B/dlls/player.h" <<'PY'
import sys
p=sys.argv[1]; t=open(p).read()
t=t.replace('\tvirtual void Duck( void );\n','')   # [OK] CBasePlayer::Duck nao existe na vtable do ESF
t=t.replace('\tint  GiveAmmo( int iAmount, char *szName, int iMax );\n','')   # [OK] GiveAmmo nao existe na vtable do ESF
open(p,'w').write(t)
PY
  python3 - "$B/dlls/cbase.h" <<'PY'
import sys
p=sys.argv[1]; t=open(p).read()
t=t.replace('\tvirtual int \tGiveAmmo( int iAmount, char *szName, int iMax ) { return -1; };\n','')
open(p,'w').write(t)
PY
  python3 - "$B/dlls/cbase.h" <<'PY'
import sys
p=sys.argv[1]; t=open(p).read()
# [CORRIGIDO] nao existe TouchedByPlayer: o slot +0xb4 do original e CBaseEntity::Touch (relocacao de __vt_11CBaseEntity)
open(p,'w').write(t)
PY
  python3 - "$B/dlls" <<'PY'
import sys,re
d=sys.argv[1]
p=d+'/cbase.h'; t=open(p).read()
t=re.sub(r'\t// monsters use this, but so could buttons for instance\n\tvirtual void PlaySentence[^\n]*\n\tvirtual void PlayScriptedSentence[^\n]*\n\tvirtual void SentenceStop\(void\);\n\tvirtual BOOL IsAllowedToSpeak\(\) \{ return FALSE; \}\n','',t)   # [OK] no ESF as sentencas sao de CBaseMonster
open(p,'w').write(t)
p=d+'/basemonster.h'; t=open(p).read()
t=t.replace('\t\tvirtual int CanPlaySentence( BOOL fDisregardState ) { return IsAllowedToSpeak(); }\n\t\tvirtual BOOL IsAllowedToSpeak() { return IsAlive(); }\n',
 '\t\tvirtual int CanPlaySentence( BOOL fDisregardState ) { return IsAlive(); }   // [OK] 0xda800\n\t\tvirtual void PlaySentence( const char *pszSentence, float duration, float volume, float attenuation );\n\t\tvirtual void PlayScriptedSentence( const char *pszSentence, float duration, float volume, float attenuation, BOOL bConcurrent, CBaseEntity *pListener );\n\t\tvirtual void SentenceStop( void );\n')
open(p,'w').write(t)
PY
  python3 - "$B/dlls/weapons.h" <<'PY'
import sys,re
p=sys.argv[1]; t=open(p).read()
a=t.index('class CBasePlayerWeapon : public CBasePlayerItem')
b=t.index('\n};',a)
body=t[a:b]
for pat in (r'\tvirtual int AddDuplicate\( CBasePlayerItem \*pItem \);\n',
            r'\tvirtual int ExtractAmmo\([^\n]*\n',
            r'\tvirtual int ExtractClipAmmo\([^\n]*\n',
            r'\tvirtual int AddWeapon\( void \)[^\n]*\n',
            r'\tvirtual BOOL CanDeploy\( void \);\n',
            r'\tvirtual BOOL IsUseable\( void \);\n'):
    body=re.sub(pat,'',body)   # [OK] o CBasePlayerWeapon do ESF herda AddDuplicate/CanDeploy do CBasePlayerItem e nao tem Extract*/AddWeapon/IsUseable
t=t[:a]+body+t[b:]
open(p,'w').write(t)
PY
  python3 - "$B/dlls/weapons.h" "$B/dlls/cbase.h" <<'PY'
import sys
w=sys.argv[1]; t=open(w).read()
k=t.index('class CBasePlayerItem : public CBaseAnimating')
k=t.index('public:',k)+7
t=t[:k]+'\n\tfloat f_1f4; int f_1f8; int f_1fc;  /* [?] campos ESF da arma */ virtual int vf_158(void) { return 0; }  virtual int vf_104(int) { return 0; }  virtual int vf_fc(void) { return 0; }   // [?] ESF\n'+t[k:]
k=t.index('class CBasePlayerWeapon : public CBasePlayerItem')
k=t.index('public:',k)+7
t=t[:k]+'\n\tfloat GetPowerRatio(void);   // [OK] ESF 0x138b90: m_pPlayer->GetPowerRatio()\n\tBOOL DefaultDeploy( char *szAnimExt );   // [OK] ESF 0x138b10 (1 arg)\n'+t[k:]
open(w,'w').write(t)
c=sys.argv[2]; t=open(c).read()
k=t.index('virtual void Touch(')
ka=t.index('public:',t.index('class CBaseAnimating'))+7
t=t[:ka]+'\n\tfloat GetAnimTime(int iSequence);   // [OK] metodo ESF (src/server/animating_esf.cpp)\n\t'+t[ka:]
k=t.index('virtual void Touch(')
t=t[:k]+'void SetModelCollisionBox(void);   /* [OK] metodo ESF de CBaseEntity */ virtual class CBaseEntity *vfunc_12c(void) { return 0; } virtual int vfunc_item_28(void) { return 0; } virtual int vfunc_104(int) { return 0; } virtual int vfunc_fc(void) { return 0; } virtual void vfunc_1fc(void) {} virtual int vfunc_item_18(void) { return 0; }   // [?]\n\t'+t[k:]
open(c,'w').write(t)
PY
  python3 - "$B/dlls/gamerules.h" <<'PY'
import sys
g=sys.argv[1]; t=open(g).read()
k=t.index('class CGameRules')
k=t.index('public:',k)+7
t=t[:k]+'\n\tvirtual void UpdatePlayerStats(void) {}   // [OK] +0xf0 (UpdatePlayerStats__10CGameRules)\n\tvirtual void DragonBallPickUp(int, int) {}   // [OK] +0xf4\n\tvirtual void DragonBallDrop(int, class CDragonBall *) {}   // [OK] +0xf8\n\tint m_iHighestPL;   // [?]\n'+t[k:]
k=t.index('class CHalfLifeMultiplay')
k=t.index('public:',k)+7
t=t[:k]+'\n\tint m_iAverageMaxPL;                                // [OK] +0x4 hl.dll: media de PL maximo (UpdatePlayerStats 0x10074750)\n\tint m_iAveragePL;                                   // [OK] +0x8 media de PL potencial (usada no PlayerSpawn)\n'+t[k:]
open(g,'w').write(t)
PY
  python3 - "$B/dlls/teamplay_gamerules.h" <<'PY'
import sys
g=sys.argv[1]; t=open(g).read()
k=t.index('public:',t.index('class CHalfLifeTeamplay'))+7
t=t[:k]+'\n\tconst char *WeakestTeam(CBasePlayer *pPlayer);   // [?] ESF\n\tvoid JoinTeam(CBasePlayer *pPlayer, const char *pTeamName);   // [OK] ESF\n'+t[k:]
open(g,'w').write(t)
PY
  python3 - "$B/dlls/gamerules.h" <<'PY'
import sys
p=sys.argv[1]; t=open(p).read()
k=t.index('public:',t.index('class CGameRules'))+7
t=t[:k]+'\n\tfloat m_afMeleeSettings[15];   // [OK] +0x8\n\tvoid SetMeleeSettings(void);   // [OK] 0xc4ac0\n\tfloat *GetMeleeSkillValues(void);   // [OK]\n'+t[k:]
k=t.index('protected:',t.index('class CHalfLifeMultiplay'))+10
t=t[:k]+'\n\tfloat m_fAllowSpectator;   // [OK] +0x50\n\tfloat m_fCharacterLimit;   // [OK] +0x54\n'+t[k:]
open(p,'w').write(t)
PY
  # o vtable do ESF nao tem RefreshSkillData/FAllowFlashlight; ClientUserInfoChanged e so de CGameRules (fora de linha) [OK vtable +0x64]
  python3 - "$B/dlls/gamerules.h" "$B/dlls/teamplay_gamerules.h" <<'PY'
import sys,re
for p in sys.argv[1:]:
    t=open(p).read()
    t=re.sub(r'[ \t]*virtual void RefreshSkillData\( void \);[^\n]*\n','',t)
    t=re.sub(r'[ \t]*virtual BOOL FAllowFlashlight\( void \)[^\n]*\n','',t)
    if p.endswith('teamplay_gamerules.h'):
        t=re.sub(r'[ \t]*virtual void ClientUserInfoChanged\([^\n]*\n','',t)
    else:
        first=t.index('virtual void ClientUserInfoChanged')
        head,tail=t[:first+10],t[first+10:]
        tail=re.sub(r'[ \t]*virtual void ClientUserInfoChanged\([^\n]*\n','',tail)
        head=re.sub(r'(virtual void ClientUserInfoChanged\( CBasePlayer \*pPlayer, char \*infobuffer \)) \{\}','\\1;',head) if False else head
        t=head+tail
        t=t.replace('virtual void ClientUserInfoChanged( CBasePlayer *pPlayer, char *infobuffer ) {}','virtual void ClientUserInfoChanged( CBasePlayer *pPlayer, char *infobuffer );   // [ESF] fora de linha (gamerules_base_esf.cpp)')
    open(p,'w').write(t)
PY
  # PM_Init/PM_Move/PM_FindTextureType tem linkage C no original (simbolos sem mangling, ver symbols/free_fns.txt)
  sed -i -E 's/^(void PM_Init|void PM_Move|char PM_FindTextureType)/extern "C" \1/' $B/pm_shared/pm_shared.h
  # VectorMA tambem tem linkage C no original (simbolo "VectorMA" sem mangling)
  sed -i -E 's/^void VectorMA /extern "C" void VectorMA /' $B/common/mathlib.h
fi
INC="-I include -I $B/dlls -I $B/engine -I $B/common -I $B/pm_shared -I $B/public -I $H/game_shared"
for f in "$@"; do
  echo "== $f"
  if [ -n "$OBJ_DIR" ]; then
    # modo compilacao: gera um .o 32-bit por arquivo (usado por tools/build_objects.sh)
    mkdir -p "$OBJ_DIR"
    LC_ALL=C g++ ${CXX_M-"-m32"} -fPIC -c -fpermissive -w -std=gnu++11 -Dstricmp=strcasecmp -Dstrnicmp=strncasecmp $INC -DLINUX -D_LINUX "$f" -o "$OBJ_DIR/$(echo "$f" | tr '/' '_').o" 2>&1 | grep -E "error" | cut -c1-170
  else
    LC_ALL=C g++ -fsyntax-only -fpermissive -w -std=gnu++11 -Dstricmp=strcasecmp -Dstrnicmp=strncasecmp $INC -DLINUX -D_LINUX "$f" 2>&1 | grep -E "error" | cut -c1-170
  fi
done
