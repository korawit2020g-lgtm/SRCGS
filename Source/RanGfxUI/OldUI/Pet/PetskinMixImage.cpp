#include "StdAfx.h"
#include "../../../EngineLib/GUInterface/GameTextControl.h"
#include "../../../EngineLib/GUInterface/BasicTextButton.h"
#include "../../../RanLogicClient/Stage/DxGlobalStage.h"
#include "../../../RanLogicClient/GLGaeaClient.h"
#include "../../../RanLogicClient/Char/GLCharacter.h"
#include "../../../RanLogicClient/Pet/GLPetClient.h"
#include "../../../RanLogic/GLogicDataMan.h"
#include "../../InnerInterface.h"
#include "./petskinmiximage.h"

// ----------------------------------------------------------------------------
#include "../../../SigmaCore/DebugInclude.h"
// ----------------------------------------------------------------------------

CPetSkinMixImage::CPetSkinMixImage(GLGaeaClient* pGaeaClient, CInnerInterface* pInterface, EngineDeviceMan* pEngineDevice)
    : CUIWindowEx(pInterface, pEngineDevice)
    , m_pGaeaClient(pGaeaClient)
    , m_pAniBox(NULL)
    , m_ItemPosX(0)
    , m_ItemPosY(0)
    , m_sItemID(NATIVEID_NULL())
    , m_HoldPosX(0)
    , m_HoldPosY(0)
{
	
}

CPetSkinMixImage::~CPetSkinMixImage(void)
{
}

void CPetSkinMixImage::CreateSubControl()
{

	CBasicAnimationBox* pAnibox = new CBasicAnimationBox(m_pEngineDevice);
	pAnibox->CreateSubEx(this,"PETSKIN_MIX_IMAGE_WINDOW",PETSKIN_MIX_IMAGE_WINDOW);
	pAnibox->CreateAni("PETMIX_ANIMATION_SHUFFLE1", CBasicAnimationBox::NORMAL_ANI);
	pAnibox->AddAni("PETMIX_ANIMATION_SHUFFLE2");
	pAnibox->AddAni("PETMIX_ANIMATION_SHUFFLE3");
	pAnibox->AddAni("PETMIX_ANIMATION_SHUFFLE4");
	pAnibox->AddAni("PETMIX_ANIMATION_SHUFFLE5");
	pAnibox->AddAni("PETMIX_ANIMATION_SHUFFLE6");
	pAnibox->AddAni("PETMIX_ANIMATION_SHUFFLE7");
	pAnibox->AddAni("PETMIX_ANIMATION_SHUFFLE8");
	pAnibox->SetAniTime(0.1f);
	pAnibox->SetEndTime(2.0f);
	pAnibox->SetLoop(FALSE);
	RegisterControl( pAnibox );
	m_pAniBox = pAnibox;

	CUIControl* pControl = CreateControl( "PETMIX_ANIMATION_IMAGE" );
//	pControl->SetAlignFlag( UI_FLAG_CENTER_X );



}


CBasicTextButton* CPetSkinMixImage::CreateTextButton ( char* szButton, UIGUID ControlID, char* szText )
{
	const int nBUTTONSIZE = CBasicTextButton::SIZE14;
	CBasicTextButton* pTextButton = new CBasicTextButton(m_pEngineDevice);
	pTextButton->CreateSub ( this, "BASIC_TEXT_BUTTON14", UI_FLAG_XSIZE, ControlID );
	pTextButton->CreateBaseButton ( szButton, nBUTTONSIZE, CBasicButton::CLICK_FLIP, szText );
	RegisterControl ( pTextButton );
	return pTextButton;
}

void CPetSkinMixImage::SetVisibleSingle ( BOOL bVisible )
{
	CUIWindowEx::SetVisibleSingle ( bVisible );

	if( bVisible )
	{
		m_pAniBox->InitAnimateFrame();
		m_pAniBox->SetPause(FALSE);

	}
	else
	{	
        m_sItemID = NATIVEID_NULL();
		m_pInterface->UiHideGroup( GetWndID () );

	}
}

void CPetSkinMixImage::SetItemData(WORD wPosX, WORD wPosY, SNATIVEID sItemData, WORD wHoldPosX, WORD wHoldPosY)
{
    m_sItemID = NATIVEID_NULL();
    m_ItemGuid.Reset();
    m_HoldGuid.Reset();
    GLCharacter* pCharacter = m_pGaeaClient->GetCharacter();
    if ( !pCharacter ) return;
    SINVENITEM* pCard = pCharacter->m_cInventory.FindPosItem(wPosX, wPosY);
    SINVENITEM* pHold = pCharacter->m_cInventory.FindPosItem(wHoldPosX, wHoldPosY);
    if ( !pCard || !pHold || pHold->sItemCustom.GetNativeID() != sItemData ||
         pCard->sItemCustom.guid == sc::MGUID() || pHold->sItemCustom.guid == sc::MGUID() )
        return;
    m_ItemPosX = pCard->wPosX;
    m_ItemPosY = pCard->wPosY;
    m_HoldPosX = pHold->wPosX;
    m_HoldPosY = pHold->wPosY;
    m_ItemGuid = pCard->sItemCustom.guid;
    m_HoldGuid = pHold->sItemCustom.guid;
    m_sItemID = sItemData;
}

void CPetSkinMixImage::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
    CUIWindowEx::Update(x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl);
    if ( !IsVisible() || !m_pAniBox || !m_pAniBox->GetEndAnimate() ) return;

    // Consume the queued action before closing: an ended animation must send once.
    const SNATIVEID sItemID = m_sItemID;
    m_sItemID = NATIVEID_NULL();
    m_pInterface->UiHideGroup(GetWndID());
    if ( sItemID == NATIVEID_NULL() ) return;

    GLCharacter* pCharacter = m_pGaeaClient->GetCharacter();
    GLPetClient* pPet = m_pGaeaClient->GetPetClient();
    if ( !pCharacter || !pCharacter->IsValidBody() || !pPet || !pPet->IsVALID() ||
         m_pGaeaClient->GetTradeClient()->Valid() ) return;
    SINVENITEM* pCard = pCharacter->m_cInventory.FindPosItem(m_ItemPosX, m_ItemPosY);
    SINVENITEM* pHold = pCharacter->m_cInventory.FindPosItem(m_HoldPosX, m_HoldPosY);
    const SITEM* pCardItem = pCard ? GLogicData::GetInstance().GetItem(pCard->sItemCustom.GetNativeID()) : NULL;
    const SITEM* pHoldItem = pHold ? GLogicData::GetInstance().GetItem(pHold->sItemCustom.GetNativeID()) : NULL;
    if ( !pCardItem || pCardItem->sBasicOp.emItemType != ITEM_PET_CARD ||
         !pHoldItem || pCard->sItemCustom.guid != m_ItemGuid ||
         pHold->sItemCustom.guid != m_HoldGuid || pHold->sItemCustom.GetNativeID() != sItemID ||
         pHoldItem->sBasicOp.emItemType != ITEM_PET_SKIN_PACK ||
         pCard->sItemCustom.PetDbNum() != pPet->DbNum() )
        return;

    GLMSG::SNETPET_SKINPACKOPEN NetMsg(pCard->wPosX, pCard->wPosY, sItemID);
    NetMsg.wHoldPosX = pHold->wPosX;
    NetMsg.wHoldPosY = pHold->wPosY;
    m_pGaeaClient->NETSENDTOFIELD(&NetMsg);
}

void CPetSkinMixImage::TranslateUIMessage( UIGUID ControlID, DWORD dwMsg )
{
	if( m_pAniBox->GetPause() == FALSE ) return;

	/*if( CHECK_KEYFOCUSED ( dwMsg ) || CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
	{
		switch ( ControlID )
		{

		case ET_CONTROL_BUTTON:
			m_pInterface->UiHideGroup( GetWndID() );
			break;
		}
	}*/

	//CUIWindowEx::TranslateUIMessage( ControlID, dwMsg );
}