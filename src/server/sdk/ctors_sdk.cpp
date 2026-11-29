// ctors_sdk.cpp -- construtores/destrutores triviais das classes do SDK que o assemble_sdk.py nao emite.
// Todos conferidos em decomp_raw/_funcoes_livres (iguais ao SDK). Arquivo escrito a mao.
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "saverestore.h"
#include "nodes.h"
#include "voice_gamemgr.h"

// [OK] 0x139c30 (43 bytes)
CGlobalState::CGlobalState( void )
{
	Reset();
}

// [OK] 0xe3900 (16 bytes): *this = 0 (m_cSize)
CQueuePriority::CQueuePriority( void )
{
	m_cSize = 0;
}

// [OK] 0x1351c0 / 0x1351d0: m_pdata e o primeiro membro
CSaveRestoreBuffer::CSaveRestoreBuffer( void )
{
	m_pdata = NULL;
}

CSaveRestoreBuffer::CSaveRestoreBuffer( SAVERESTOREDATA *pdata )
{
	m_pdata = pdata;
}

CSaveRestoreBuffer::~CSaveRestoreBuffer( void )
{
}

// [OK] 0x18be80 (56 bytes): vptr + zera os contadores (o decompilado so mostra o vptr)
CVoiceGameMgr::CVoiceGameMgr()
{
	m_UpdateInterval = 0;
	m_nMaxPlayers = 0;
}

CVoiceGameMgr::~CVoiceGameMgr()
{
}

// [SDK] 0xdf100 (239 bytes): ordem das liberacoes, campos zerados e offsets (+0x0 flags, +0xc nodes, +0x10 linkpool, +0x14 route,
// +0x24 di, +0x20bc hash) conferidos contra o decompilado
void CGraph :: InitGraph( void)
{

	// Make the graph unavailable
	//
	m_fGraphPresent = FALSE;
	m_fGraphPointersSet = FALSE;
	m_fRoutingComplete = FALSE;

	// Free the link pool
	//
	if ( m_pLinkPool )
	{
		free ( m_pLinkPool );
		m_pLinkPool = NULL;
	}
		
	// Free the node info
	//
	if ( m_pNodes )
	{
		free ( m_pNodes );
		m_pNodes = NULL;
	}

	if ( m_di )
	{
		free ( m_di );
		m_di = NULL;
	}

	// Free the routing info.
	//
	if ( m_pRouteInfo )
	{
		free ( m_pRouteInfo );
		m_pRouteInfo = NULL;
	}

	if (m_pHashLinks)
	{
		free(m_pHashLinks);
		m_pHashLinks = NULL;
	}

	// Zero node and link counts
	//
	m_cNodes = 0;
	m_cLinks = 0;
	m_nRouteInfo = 0;

	m_iLastActiveIdleSearch = 0;
	m_iLastCoverSearch = 0;
}
