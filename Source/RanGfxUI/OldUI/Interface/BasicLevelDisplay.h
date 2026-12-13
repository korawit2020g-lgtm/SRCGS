#pragma	once

#include "../../../EngineLib/GUInterface/UIGroup.h"

class CBasicTextBox;
class GLGaeaClient;
class CBasicTextButton;

class CBasicLevelDisplay : public CUIGroup
{
public:
	CBasicLevelDisplay(GLGaeaClient* pGaeaClient, EngineDeviceMan* pEngineDevice);
	virtual	~CBasicLevelDisplay ();

public:
	void CreateSubControl();

public:
	virtual void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );

private:
    enum
    {
        REBIRTH_VISUAL_MODE = NO_ID + 1,
        PAID_REBIRTH_BUTTON
    };
    static_assert(REBIRTH_VISUAL_MODE > NO_ID && PAID_REBIRTH_BUTTON < FORCE_ID,
        "Interactive HUD IDs must be in the native UI message dispatch range");
    GLGaeaClient* m_pGaeaClient;
	CBasicTextBox*	m_pLevelText;
	WORD m_wLevelBACK;
    CBasicTextBox* m_pRebirthText;
    CBasicTextBox* m_pRebirthModeText;
    CBasicTextButton* m_pPaidRebirthButton;
    WORD m_wRebirthBack;
    int m_nEffectModeBack;
public:
    virtual void TranslateUIMessage(UIGUID ControlID,DWORD dwMsg);
};