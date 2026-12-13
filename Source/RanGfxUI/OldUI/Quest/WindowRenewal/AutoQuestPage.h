#pragma once

#include "../../../../EngineLib/GUInterface/UIGroup.h"
#include <string>

class GLGaeaClient;
class CGsAutoHuntChoice;
class CBasicTextBoxEx;

// Auto Quest owns a dedicated page inside the T quest window.  It deliberately
// does not share any controls with the Auto Hunt window, so the two features
// cannot route a click to one another.
class CQuestAutoPage : public CUIGroup
{
private:
    enum
    {
        AUTO_QUEST_ROW0 = NO_ID + 100,
        AUTO_QUEST_NEXT = NO_ID + 120,
        AUTO_QUEST_START,
        AUTO_QUEST_PAUSE,
        AUTO_QUEST_STOP,
    };

    GLGaeaClient*       m_pGaeaClient;
    CGsAutoHuntChoice*  m_pRows[8];
    CGsAutoHuntChoice*  m_pActions[4];
    CBasicTextBoxEx*    m_pHelp;
    CBasicTextBoxEx*    m_pStatus;
    DWORD               m_questRows[8];
    float               m_refresh;

    CGsAutoHuntChoice* CreateChoice(UIGUID id, float x, float y, float width, const std::string& label);

public:
    CQuestAutoPage(GLGaeaClient* pGaeaClient, EngineDeviceMan* pEngineDevice);
    virtual ~CQuestAutoPage() {}

    void CreateSubControl();
    void Refresh();

    virtual void SetVisibleSingle(BOOL visible);
    virtual void Update(int x, int y, BYTE LB, BYTE MB, BYTE RB, int scroll, float elapsed, BOOL first);
    virtual void TranslateUIMessage(UIGUID ControlID, DWORD dwMsg);
};
