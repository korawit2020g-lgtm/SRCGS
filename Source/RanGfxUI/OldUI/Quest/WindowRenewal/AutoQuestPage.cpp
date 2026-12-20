#include "StdAfx.h"

#include "AutoQuestPage.h"
#include "../../../FeatureSet1/AutoHuntChoice.h"
#include "../../../FeatureSet1/AutoHuntLocale.h"
#include "../../../FeatureSet1/WindowStyle.h"
#include "../../../../RanLogicClient/Macro/AutoHuntRuntime.h"
#include "../../../../RanLogicClient/GLGaeaClient.h"
#include <algorithm>

CQuestAutoPage::CQuestAutoPage(GLGaeaClient* pGaeaClient, EngineDeviceMan* pEngineDevice)
    : CUIGroup(pEngineDevice)
    , m_pGaeaClient(pGaeaClient)
    , m_pHelp(NULL)
    , m_pStatus(NULL)
    , m_refresh(0.0f)
{
    std::fill(m_pRows, m_pRows + 8, static_cast<CGsAutoHuntChoice*>(NULL));
    std::fill(m_pActions, m_pActions + 4, static_cast<CGsAutoHuntChoice*>(NULL));
    std::fill(m_questRows, m_questRows + 8, UINT_MAX);
}

CGsAutoHuntChoice* CQuestAutoPage::CreateChoice(UIGUID id, float x, float y, float width, const std::string& label)
{
    CGsAutoHuntChoice* control = new CGsAutoHuntChoice(m_pEngineDevice);
    control->CreateSub(this, "FRIEND_LIST_TEXTBOX", UI_FLAG_DEFAULT, id);
    control->SetLocalPos(UIRECT(x, y, width, 22));
    control->CreateSkin(false);
    control->SetOneLineText(label);
    RegisterControl(control);
    return control;
}

void CQuestAutoPage::CreateSubControl()
{
    // Outer steel shell matching Boss View, Bot, and ItemShop
    gsfeature::Panel(this, m_pEngineDevice, 0, 0, 620, 460);
    gsfeature::Fill(this, m_pEngineDevice, UIRECT(1, 1, 618, 458), D3DCOLOR_ARGB(255, 20, 23, 28));
    gsfeature::Fill(this, m_pEngineDevice, UIRECT(1, 1, 618, 1), D3DCOLOR_ARGB(255, 168, 132, 69));
    gsfeature::Heading(this, m_pEngineDevice, gsfeature::WindowRect(8, 6, 604, 28),
        gsfeature::Thai(L"\u0e23\u0e30\u0e1a\u0e1a\u0e2d\u0e2d\u0e42\u0e15\u0e49\u0e40\u0e04\u0e27\u0e2a\u0e2d\u0e31\u0e15\u0e42\u0e19\u0e21\u0e31\u0e15\u0e34"));

    // Card 1: Quest Selection List
    const gsfeature::WindowRect listCard(8, 40, 604, 250);
    gsfeature::Panel(this, m_pEngineDevice, listCard);
    gsfeature::Fill(this, m_pEngineDevice, UIRECT(listCard.x + 1, listCard.y + 1, listCard.w - 2, 22), D3DCOLOR_ARGB(255, 38, 44, 53));
    gsfeature::Fill(this, m_pEngineDevice, UIRECT(listCard.x + 1, listCard.y + 23, listCard.w - 2, 1), D3DCOLOR_ARGB(255, 120, 100, 58));
    gsfeature::Text(this, m_pEngineDevice, NO_ID, 18, 44, 400, 16)->SetText(
        gsfeature::Thai(L"\u0e23\u0e32\u0e22\u0e01\u0e32\u0e23\u0e40\u0e04\u0e27\u0e2a\u0e17\u0e35\u0e48\u0e40\u0e25\u0e37\u0e2d\u0e01\u0e44\u0e14\u0e49").c_str(),
        D3DCOLOR_ARGB(255, 230, 192, 115));

    for (int i = 0; i < 8; ++i)
        m_pRows[i] = CreateChoice(AUTO_QUEST_ROW0 + i, 18, 70.0f + i * 26.5f, 584, "");

    // Card 2: Status & Guide
    const gsfeature::WindowRect infoCard(8, 298, 604, 116);
    gsfeature::Panel(this, m_pEngineDevice, infoCard);
    gsfeature::Fill(this, m_pEngineDevice, UIRECT(infoCard.x + 1, infoCard.y + 1, infoCard.w - 2, 22), D3DCOLOR_ARGB(255, 38, 44, 53));
    gsfeature::Fill(this, m_pEngineDevice, UIRECT(infoCard.x + 1, infoCard.y + 23, infoCard.w - 2, 1), D3DCOLOR_ARGB(255, 120, 100, 58));
    gsfeature::Text(this, m_pEngineDevice, NO_ID, 18, 302, 300, 16)->SetText(
        gsfeature::Thai(L"\u0e2a\u0e16\u0e32\u0e19\u0e30\u0e41\u0e25\u0e30\u0e04\u0e33\u0e41\u0e19\u0e30\u0e19\u0e33").c_str(),
        D3DCOLOR_ARGB(255, 230, 192, 115));
    m_pStatus = gsfeature::Text(this, m_pEngineDevice, NO_ID, 18, 328, 584, 38);
    gsfeature::Fill(this, m_pEngineDevice, UIRECT(18, 368, 584, 1), D3DCOLOR_ARGB(255, 52, 60, 72));
    m_pHelp = gsfeature::Text(this, m_pEngineDevice, NO_ID, 18, 374, 584, 36);

    // Balanced Bottom Action Bar
    const std::string labels[] = {
        gsfeature::Thai(L"\u0e40\u0e04\u0e27\u0e2a\u0e16\u0e31\u0e14\u0e44\u0e1b"),
        gsfeature::Thai(L"\u0e40\u0e23\u0e34\u0e48\u0e21\u0e17\u0e33\u0e40\u0e04\u0e27\u0e2a"),
        gsfeature::Thai(L"\u0e1e\u0e31\u0e01"),
        gsfeature::Thai(L"\u0e2b\u0e22\u0e38\u0e14")
    };
    for (int i = 0; i < 4; ++i)
        m_pActions[i] = CreateChoice(AUTO_QUEST_NEXT + i, 8.0f + i * 153.0f, 424, 145, labels[i]);

    m_pActions[0]->Tone(0xFF61BFE9);
    m_pActions[1]->Tone(0xFF56DFA0);
    m_pActions[2]->Tone(0xFFFFC45F);
    m_pActions[3]->Tone(0xFFFF6D76);
    Refresh();
}

void CQuestAutoPage::Refresh()
{
    using namespace gsautohunt;
    Runtime& runtime = Runtime::Get();
    if (runtime.QuestId() == UINT_MAX && !runtime.Owned())
        runtime.CycleQuest(m_pGaeaClient);

    const std::vector<DWORD> quests = runtime.QuestIds(m_pGaeaClient);
    for (int i = 0; i < 8; ++i)
    {
        m_questRows[i] = i < static_cast<int>(quests.size()) ? quests[i] : UINT_MAX;
        m_pRows[i]->SetVisibleSingle(m_questRows[i] != UINT_MAX);
        if (m_questRows[i] == UINT_MAX) continue;
        std::string label = runtime.QuestLabel(m_questRows[i]);
        if (m_questRows[i] == runtime.QuestId()) label = "> " + label;
        m_pRows[i]->SetOneLineText(label);
        m_pRows[i]->SetEnable(!runtime.Owned());
        m_pRows[i]->Tone(m_questRows[i] == runtime.QuestId() ? 0xFF56DFA0 : 0xFF788492);
    }

    if (quests.empty())
    {
        m_pRows[0]->SetVisibleSingle(TRUE);
        m_pRows[0]->SetOneLineText(gsfeature::Thai(L"\u0e22\u0e31\u0e07\u0e44\u0e21\u0e48\u0e21\u0e35\u0e40\u0e04\u0e27\u0e2a\u0e17\u0e35\u0e48\u0e23\u0e31\u0e1a\u0e44\u0e27\u0e49 \u0e23\u0e30\u0e1a\u0e1a\u0e08\u0e30\u0e04\u0e49\u0e19\u0e2b\u0e32 NPC \u0e17\u0e35\u0e48\u0e21\u0e35\u0e40\u0e04\u0e27\u0e2a\u0e43\u0e2b\u0e49"));
        m_pRows[0]->SetEnable(false);
        m_pRows[0]->Tone(0xFF788492);
    }

    const bool questOwned = runtime.Owned() && runtime.QuestMode();
    m_pActions[0]->SetEnable(!runtime.Owned());
    m_pActions[1]->SetEnable(!runtime.Owned());
    m_pActions[2]->SetEnable(questOwned);
    m_pActions[3]->SetEnable(questOwned);

    m_pHelp->ClearText();
    m_pHelp->AddText(gsfeature::Thai(L"\u0e40\u0e25\u0e37\u0e2d\u0e01\u0e40\u0e04\u0e27\u0e2a\u0e41\u0e25\u0e49\u0e27\u0e01\u0e14\u0e40\u0e23\u0e34\u0e48\u0e21 \u0e23\u0e30\u0e1a\u0e1a\u0e08\u0e30\u0e23\u0e31\u0e1a\u0e40\u0e04\u0e27\u0e2a\u0e1f\u0e23\u0e35 \u0e40\u0e14\u0e34\u0e19\u0e17\u0e32\u0e07 \u0e15\u0e35\u0e21\u0e2d\u0e19 \u0e40\u0e01\u0e47\u0e1a\u0e02\u0e2d\u0e07 \u0e41\u0e25\u0e30\u0e04\u0e38\u0e22 NPC \u0e2d\u0e31\u0e15\u0e42\u0e19\u0e21\u0e31\u0e15\u0e34").c_str(), NS_UITEXTCOLOR::LIGHTGREY);
    m_pHelp->AddText(gsfeature::Thai(L"\u0e04\u0e27\u0e32\u0e21\u0e04\u0e37\u0e1a\u0e2b\u0e19\u0e49\u0e32\u0e41\u0e25\u0e30\u0e23\u0e32\u0e07\u0e27\u0e31\u0e25\u0e15\u0e23\u0e27\u0e08\u0e2a\u0e2d\u0e1a\u0e42\u0e14\u0e22 Server").c_str(), D3DCOLOR_ARGB(255, 215, 190, 128));

    m_pStatus->ClearText();
    m_pStatus->AddText((gsfeature::Thai(L"\u0e2a\u0e16\u0e32\u0e19\u0e30: ") + UiStatus(runtime.Status())).c_str(),
        questOwned ? NS_UITEXTCOLOR::PALEGREEN : NS_UITEXTCOLOR::LIGHTYELLOW);
    const std::string selected = runtime.QuestId() == UINT_MAX
        ? gsfeature::Thai(L"\u0e40\u0e04\u0e27\u0e2a: \u0e22\u0e31\u0e07\u0e44\u0e21\u0e48\u0e40\u0e25\u0e37\u0e2d\u0e01")
        : runtime.QuestLabel(runtime.QuestId());
    m_pStatus->AddText(selected.c_str(), NS_UITEXTCOLOR::WHITE);
}

void CQuestAutoPage::SetVisibleSingle(BOOL visible)
{
    CUIGroup::SetVisibleSingle(visible);
    if (visible && m_pStatus) Refresh();
}

void CQuestAutoPage::Update(int x, int y, BYTE LB, BYTE MB, BYTE RB, int scroll, float elapsed, BOOL first)
{
    if (!IsVisible()) return;
    CUIGroup::Update(x, y, LB, MB, RB, scroll, elapsed, first);
    m_refresh += elapsed;
    if (m_refresh >= 0.5f) { m_refresh = 0.0f; Refresh(); }
    if (first && CHECK_MOUSE_IN(GetMessageEx())) NSGUI::SetCharMoveBlock();
}

void CQuestAutoPage::TranslateUIMessage(UIGUID ControlID, DWORD dwMsg)
{
    CUIGroup::TranslateUIMessage(ControlID, dwMsg);
    CGsAutoHuntChoice* control = NULL;
    if (ControlID >= AUTO_QUEST_ROW0 && ControlID < AUTO_QUEST_ROW0 + 8)
        control = m_pRows[ControlID - AUTO_QUEST_ROW0];
    else if (ControlID >= AUTO_QUEST_NEXT && ControlID <= AUTO_QUEST_STOP)
        control = m_pActions[ControlID - AUTO_QUEST_NEXT];
    if (!control || !control->IsVisible() || !control->IsEnable() || !control->Clicked() ||
        !CHECK_MOUSE_IN(dwMsg) || !CHECK_LB_UP_LIKE(dwMsg)) return;

    gsautohunt::Runtime& runtime = gsautohunt::Runtime::Get();
    if (ControlID >= AUTO_QUEST_ROW0 && ControlID < AUTO_QUEST_ROW0 + 8)
    {
        const DWORD questId = m_questRows[ControlID - AUTO_QUEST_ROW0];
        if (questId != UINT_MAX) runtime.SelectQuest(questId);
    }
    else
    {
        switch (ControlID)
        {
        case AUTO_QUEST_NEXT: runtime.CycleQuest(m_pGaeaClient); break;
        case AUTO_QUEST_START: runtime.StartQuest(m_pGaeaClient); break;
        case AUTO_QUEST_PAUSE: runtime.PauseQuest(); break;
        case AUTO_QUEST_STOP: runtime.StopQuest(); break;
        }
    }
    Refresh();
}
