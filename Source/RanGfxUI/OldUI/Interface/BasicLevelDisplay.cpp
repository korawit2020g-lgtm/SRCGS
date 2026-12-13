#include "StdAfx.h"
#include "BasicLevelDisplay.h"
#include "../../../RanLogic/FeatureSet1/RebirthPresentation.h"
#include "../../../EngineLib/GUInterface/BasicTextBox.h"
#include "../../../EngineLib/GUInterface/BasicTextButton.h"
#include "../../../EngineLib/DxTools/DxFontMan.h"
#include "../../../RanLogicClient/GLGaeaClient.h"
#include "../../../RanLogicClient/Char/GLCharacter.h"
#include "../../../EngineLib/GUInterface/UITextControl.h"
#include "../../../EngineLib/DxTools/d3dfont.h"

// ----------------------------------------------------------------------------
#include "../../../SigmaCore/DebugInclude.h"
// ----------------------------------------------------------------------------

namespace {
// Native button skin, with the same compact 8pt font as the adjacent counters.
class PaidRebirthHudButton : public CBasicTextButton {
public:
    explicit PaidRebirthHudButton(EngineDeviceMan* device) : CBasicTextButton(device) {}
    void SetHudFont(CD3DFontPar* font) {
        for(auto* control : m_ControlContainer.GetControl()) {
            CBasicTextBox* text=dynamic_cast<CBasicTextBox*>(control);
            if(!text) continue;
            text->SetFont(font);
            text->ClearText();
            text->SetOneLineText("Reborn",NS_UITEXTCOLOR::WHITE);
        }
    }
};
}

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

    // Keep the original 59x15 level frame as a separate texture child.
    // The parent can remain wide for the rebirth counter without stretching the atlas image.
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
    // Only the wide parent is texture-free. The separate level frame remains visible.
    SetUseRender(FALSE);
    m_pLevelText->SetLocalPos(UIRECT(23,1,30,15));
    // Reuse the level frame's caps and blank numeric area, omitting its baked Lv. label.
    const UIRECT levelTexture=pLevelFrame->GetTexturePos();
    const float texturePixel=levelTexture.sizeX/59.0f;
    const float sourceX[3]={0.0f,31.0f,56.0f};
    const float sourceWidth[3]={3.0f,1.0f,3.0f};
    const float frameX[3]={64.0f,67.0f,146.0f};
    const float frameWidth[3]={3.0f,79.0f,3.0f};
    for(int part=0;part<3;++part) {
        CUIControl* frame=new CUIControl(m_pEngineDevice);
        frame->CreateSub(this,"BASIC_LEVEL_DISPLAY",UI_FLAG_DEFAULT);
        frame->SetLocalPos(UIRECT(frameX[part],0,frameWidth[part],15));
        frame->SetTexturePos(UIRECT(levelTexture.left+sourceX[part]*texturePixel,
            levelTexture.top,sourceWidth[part]*texturePixel,levelTexture.sizeY));
        frame->SetUseRender(TRUE);
        RegisterControl(frame);
    }
    CBasicTextBox* rebirthLabel=new CBasicTextBox(m_pEngineDevice);
    rebirthLabel->CreateSub(this,"BASIC_LEVEL_DISPLAY_TEXT");
    rebirthLabel->SetFont(pFont8);
    rebirthLabel->SetTextAlign(TEXT_ALIGN_LEFT);
    rebirthLabel->SetLocalPos(UIRECT(69,1,45,15));
    rebirthLabel->SetOneLineText("Reborn:",NS_UITEXTCOLOR::WHITE);
    RegisterControl(rebirthLabel);

    m_pRebirthText=new CBasicTextBox(m_pEngineDevice);
    m_pRebirthText->CreateSub(this,"BASIC_LEVEL_DISPLAY_TEXT");
    m_pRebirthText->SetFont(pFont8);
    m_pRebirthText->SetTextAlign(TEXT_ALIGN_CENTER_X);
    m_pRebirthText->SetLocalPos(UIRECT(114,1,30,15));
    RegisterControl(m_pRebirthText);

    PaidRebirthHudButton* paidButton=new PaidRebirthHudButton(m_pEngineDevice);
    paidButton->CreateSub(this,"BASIC_TEXT_BUTTON16",UI_FLAG_XSIZE,PAID_REBIRTH_BUTTON);
    paidButton->CreateBaseButton("BASIC_TEXT_BUTTON16",CBasicTextButton::SIZE16,
        CBasicButton::CLICK_FLIP,"Reborn",_DEFAULT_FONT_FLAG);
    const UIRECT oldPaidButton=paidButton->GetLocalPos();
    paidButton->AlignSubControl(oldPaidButton,UIRECT(oldPaidButton.left,oldPaidButton.top,54,16));
    paidButton->SetLocalPos(UIRECT(154,0,54,16));
    paidButton->SetHudFont(pFont8);
    RegisterControl(paidButton);
    m_pPaidRebirthButton=paidButton;

    m_pRebirthModeText=new CBasicTextBox(m_pEngineDevice);
    m_pRebirthModeText->CreateSub(this,"BASIC_LEVEL_DISPLAY_TEXT",UI_FLAG_DEFAULT,REBIRTH_VISUAL_MODE);
    m_pRebirthModeText->SetFont(pFont8);
    m_pRebirthModeText->SetTextAlign(TEXT_ALIGN_LEFT);
    m_pRebirthModeText->SetLocalPos(UIRECT(213,1,120,15));
    RegisterControl(m_pRebirthModeText);
    const UIRECT region=GetLocalPos();
    SetLocalPos(UIRECT(region.left,region.top,333,16));
    const UIRECT global=GetGlobalPos();
    SetGlobalPos(UIRECT(global.left,global.top,333,16));
}

void CBasicLevelDisplay::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	const WORD& wLevel = m_pGaeaClient->GetCharacter()->m_wLevel;

    if(m_pPaidRebirthButton)
        m_pPaidRebirthButton->SetEnable(!m_pGaeaClient->GetCharacter()->IsGSPaidRebirthBusy());
    CUIGroup::Update(x,y,LB,MB,RB,nScroll,fElapsedTime,bFirstControl);
    const WORD round=m_pGaeaClient->GetCharacter()->m_wRebornNum;
    if(m_wRebirthBack!=round || m_nEffectModeBack!=gsfeature::RebirthVisualMode()) {
        m_wRebirthBack=round;m_nEffectModeBack=gsfeature::RebirthVisualMode();
        const unsigned rank=gsfeature::RebirthRank(round);
        CString counter;
        counter.Format("%u",rank);
        m_pRebirthText->SetOneLineText(counter,NS_UITEXTCOLOR::GOLD);
        const std::string mode=gsfeature::RebirthEffectModeText();
        m_pRebirthModeText->SetOneLineText(mode.c_str(),0xFF000000|(rank?gsfeature::GetRebirthStyle(rank).rgb:0xC5D2E0));
    }
    if(gsfeature::LevelLabelChanged(m_wLevelBACK,wLevel))
	{
		m_wLevelBACK = wLevel;


		CString strLevel;
		strLevel.Format( "%d", m_wLevelBACK ); // The atlas frame already includes the Lv. label.
		m_pLevelText->SetOneLineText( strLevel, NS_UITEXTCOLOR::GOLD /*PLUSOPTION*/ );
	}
}
#include "../../FeatureSet1/RebirthLevelDisplay.inl"
