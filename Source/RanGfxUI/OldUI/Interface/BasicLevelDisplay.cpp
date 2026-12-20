#include "StdAfx.h"
#include "BasicLevelDisplay.h"
#include "../../../RanLogic/FeatureSet1/RebirthPresentation.h"
#include "../../../EngineLib/GUInterface/BasicTextBox.h"
#include "../../../EngineLib/DxTools/DxFontMan.h"
#include "../../../RanLogicClient/GLGaeaClient.h"
#include "../../../RanLogicClient/Char/GLCharacter.h"
#include "../../../EngineLib/GUInterface/UITextControl.h"
#include "../../../EngineLib/DxTools/d3dfont.h"

// ----------------------------------------------------------------------------
#include "../../../SigmaCore/DebugInclude.h"
// ----------------------------------------------------------------------------

CBasicLevelDisplay::CBasicLevelDisplay(GLGaeaClient* pGaeaClient, EngineDeviceMan* pEngineDevice)
	: CUIGroup(pEngineDevice)
    , m_pGaeaClient(pGaeaClient)
    , m_pLevelText(NULL)
	, m_wLevelBACK(0)
    , m_pRebirthText(NULL), m_pRebirthModeText(NULL), m_pPaidRebirthButton(NULL), m_wRebirthBack(65535), m_nEffectModeBack(-1)
{
}

CBasicLevelDisplay::~CBasicLevelDisplay ()
{
	m_wLevelBACK = 0;
}

void CBasicLevelDisplay::CreateSubControl ()
{
	CD3DFontPar* pFont8 = m_pEngineDevice->LoadFont ( _DEFAULT_FONT, 8, D3DFONT_SHADOW | D3DFONT_ASCII );

    // Restore clean original 59x15 Lv. display without Rebirth button or status strip.
    CUIControl* pLevelFrame=new CUIControl(m_pEngineDevice);
    pLevelFrame->CreateSub(this,"BASIC_LEVEL_DISPLAY",UI_FLAG_DEFAULT);
    pLevelFrame->SetLocalPos(UIRECT(0,0,59,15));
    pLevelFrame->SetUseRender(TRUE);
    RegisterControl(pLevelFrame);

	CBasicTextBox* pLevelText = new CBasicTextBox(m_pEngineDevice);
	pLevelText->CreateSub ( this, "BASIC_LEVEL_DISPLAY_TEXT" );
    pLevelText->SetFont ( pFont8 );
	pLevelText->SetTextAlign ( TEXT_ALIGN_CENTER_X );
	RegisterControl ( pLevelText );
    m_pLevelText = pLevelText;
    SetUseRender(FALSE);
    m_pLevelText->SetLocalPos(UIRECT(23,1,30,15));

    const UIRECT region=GetLocalPos();
    SetLocalPos(UIRECT(region.left,region.top,59,15));
    const UIRECT global=GetGlobalPos();
    SetGlobalPos(UIRECT(global.left,global.top,59,15));
}

void CBasicLevelDisplay::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	const WORD& wLevel = m_pGaeaClient->GetCharacter()->m_wLevel;
    CUIGroup::Update(x,y,LB,MB,RB,nScroll,fElapsedTime,bFirstControl);

    if(gsfeature::LevelLabelChanged(m_wLevelBACK,wLevel))
	{
		m_wLevelBACK = wLevel;

		CString strLevel;
		strLevel.Format( "%d", m_wLevelBACK ); // The atlas frame already includes the Lv. label.
		m_pLevelText->SetOneLineText( strLevel, NS_UITEXTCOLOR::GOLD /*PLUSOPTION*/ );
	}
}
#include "../../FeatureSet1/RebirthLevelDisplay.inl"
