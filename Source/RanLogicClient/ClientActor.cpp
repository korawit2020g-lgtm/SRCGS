#include "pch.h"
#include "../RanLogic/ActorState/GLActorState.h"
#include "ClientActor.h"
#include "CombatHudFocus.h"
#include "../RanLogic/Skill/StateDebuffSource.h"

ClientActor::ClientActor(GLGaeaClient* const pGaeaClient, const EMCROW emCrow) 
: GLActor(emCrow, false)
, m_pGaeaClient(pGaeaClient)
{	
}


ClientActor::~ClientActor(void)
{
    gscombathud::Tracker::Get().ForgetActor(this);
    gsdebuff::Sources::Get().Clear(this);
	SAFE_DELETE(m_pActorState);
}

void ClientActor::Reset(void)
{
    gscombathud::Tracker::Get().ForgetActor(this);
    gsdebuff::Sources::Get().Clear(this);
	GLActor::Reset();
	if ( m_pActorState != NULL )
		m_pActorState->RESET();	
	
	m_dwGaeaID = GAEAID_NULL;
}
