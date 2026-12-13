#pragma once
#include "TargetDebuffRules.h"
#include "../../../RanLogic/Skill/StateDebuffSource.h"
#include "../Skill/SkillImage33.h"
#include "../../../EngineLib/GUInterface/BasicTextBox.h"
#include "../../../EngineLib/GUInterface/UIMan.h"
#include "../../../RanLogicClient/GLGaeaClient.h"
#include "../../../RanLogicClient/Char/GLCharacter.h"
#include "../../../RanLogicClient/Char/GLCharClient.h"
#include "../../../RanLogicClient/Crow/GLCrowClient.h"
#include <ctime>

// Native, non-interactive top-centre HUD. Never infer a proc or its caster
// from a skill description/damage packet: read only confirmed live skill slots.
class CGsTargetDebuffHud : public CUIGroup {
    enum { MAX_ICONS = 16 };
    GLGaeaClient* m_client;
    STARGETID m_target;
    CBasicTextBox* m_name;
    CBasicTextBox* m_hpText;
    CUIControl* m_hpFill;
    UIRECT m_fillTexture;
    CSkillImage33* m_icons[MAX_ICONS];
    CBasicTextBox* m_times[MAX_ICONS];
    SNATIVEID m_ids[MAX_ICONS];
    float m_percent;

    CUIControl* Rect(const char* source, const UIRECT& rect, D3DCOLOR color) {
        CUIControl* control = new CUIControl(m_pEngineDevice);
        control->CreateSub(this, source);
        control->SetLocalPos(rect);
        control->SetUseRender(TRUE);
        control->SetDiffuse(color);
        control->SetTransparentOption(TRUE);
        control->SetNoMessage(TRUE);
        RegisterControl(control);
        return control;
    }
    CBasicTextBox* Text(const UIRECT& rect, CD3DFontPar* font) {
        CBasicTextBox* text = new CBasicTextBox(m_pEngineDevice);
        text->CreateSub(this, "TARGETINFO_NAMEBOX");
        text->SetLocalPos(rect);
        text->SetFont(font);
        text->SetTextAlign(TEXT_ALIGN_CENTER_X);
        text->SetTransparentOption(TRUE);
        text->SetNoMessage(TRUE);
        RegisterControl(text);
        return text;
    }
public:
    CGsTargetDebuffHud(GLGaeaClient* client, EngineDeviceMan* device)
        : CUIGroup(device), m_client(client), m_name(NULL), m_hpText(NULL), m_hpFill(NULL), m_percent(0) {}

    void CreateSubControl(CD3DFontPar* font) {
        SetLocalPos(UIRECT(0, 0, 320, 144));
        SetTransparentOption(TRUE);
        SetNoMessage(TRUE);
        Rect("TARGETINFO_DISPLAY", UIRECT(0, 0, 320, 42), 0xD910141C);
        Rect("TARGETINFO_DISPLAY", UIRECT(0, 20, 320, 20), 0xFF9097A3);
        Rect("TARGETINFO_HP", UIRECT(2, 22, 316, 16), 0xFF22222A);
        m_hpFill = Rect("TARGETINFO_HP_OVERIMAGE_ENEMY", UIRECT(2, 22, 316, 16), 0xFFFFFFFF);
        m_fillTexture = m_hpFill->GetTexturePos();
        m_name = Text(UIRECT(4, 2, 312, 17), font);
        m_hpText = Text(UIRECT(4, 23, 312, 16), font);
        for (int i = 0; i < MAX_ICONS; ++i) {
            m_icons[i] = new CSkillImage33(m_client, m_pEngineDevice);
            m_icons[i]->CreateSub(this, "TARGETINFO_DISPLAY");
            m_icons[i]->SetLocalPos(UIRECT(0, 0, 32, 32));
            m_icons[i]->SetUseRender(TRUE);
            m_icons[i]->SetTransparentOption(TRUE);
            m_icons[i]->SetNoMessage(TRUE);
            RegisterControl(m_icons[i]);
            m_times[i] = Text(UIRECT(0, 0, 36, 16), font);
            m_ids[i] = NATIVEID_NULL();
            m_icons[i]->SetVisibleSingle(FALSE);
            m_times[i]->SetVisibleSingle(FALSE);
        }
        SetVisibleSingle(FALSE);
    }
    void Clear() {
        m_target = STARGETID();
        SetVisibleSingle(FALSE);
        for (int i = 0; i < MAX_ICONS; ++i) {
            m_ids[i] = NATIVEID_NULL();
            m_icons[i]->SetVisibleSingle(FALSE);
            m_times[i]->SetVisibleSingle(FALSE);
        }
    }
    void SetTarget(const STARGETID& target, float percent, const CString& name) {
        ClientActor* actor = m_client->GetCopyActor(target);
        if (!actor || !actor->IsValidBody() || actor->IsDie() ||
            (target.emCrow != CROW_MOB && target.emCrow != CROW_PC) ||
            (target.emCrow == CROW_PC && target.GaeaId == m_client->GetCharacter()->GetGaeaID())) {
            Clear(); return;
        }
        if (!(m_target == target)) Clear();
        m_target = target;
        m_percent = (std::max)(0.0f, (std::min)(percent, 1.0f));
        CString label;
        label.Format("%s Lv.%u", name.GetString(), actor->GetLevel());
        m_name->SetText(label, 0xFFFFE4A6, false);
        SetVisibleSingle(TRUE);
    }
    void SetHealth(DWORD now, DWORD maximum, bool visible) {
        CString text;
        if (visible && maximum) text.Format("HP %lu / %lu", now, maximum);
        else text = "HP -- / --";
        m_hpText->SetText(text, 0xFFFFFFFF, false);
    }
    int Collect(ClientActor* actor, SNATIVEID* ids, float* remaining) {
        GLCrowClient* crow = dynamic_cast<GLCrowClient*>(actor);
        GLCharClient* pc = dynamic_cast<GLCharClient*>(actor);
        const size_t slots = crow ? CROW_SKILLFACT_SIZE : pc ? SKILLFACT_SIZE : 0;
        int count = 0;
        const long long now = _time64(NULL);
        for (size_t slot = 0; slot < slots; ++slot) {
            const SSKILLFACT* fact = crow ? &crow->m_sSKILLFACT[slot] : pc->GET_SKILLFACT(slot);
            if (!fact) continue;
            PGLSKILL skill = GLSkillMan::GetInstance().GetData(fact->sNATIVEID);
            const float left = gstargethud::Remaining(fact->fAGE, fact->nEXPIREDTIME, now);
            if (!gstargethud::Allow(fact->bEnable != FALSE, skill != NULL,
                    skill && skill->m_sBASIC.emACTION_TYPE == SKILL::EMACTION_TYPE_DEBUFF,
                    skill && skill->m_sBASIC.emIMPACT_SIDE == EMIMPACT_SIDE_ENEMY,
                    fact->sID.emCrow == CROW_PC, fact->sID.GaeaId,
                    m_client->GetCharacter()->GetGaeaID(), left)) continue;
            int match = 0;
            while (match < count && !(ids[match] == fact->sNATIVEID)) ++match;
            if (match < count) remaining[match] = (std::max)(remaining[match], left);
            else if (count < MAX_ICONS) { ids[count] = fact->sNATIVEID; remaining[count++] = left; }
        }
        for (int slot = 0; slot < EMBLOW_MULTI && (crow || pc); ++slot) {
            const SSTATEBLOW& state = crow ? crow->m_sSTATEBLOWS[slot] : pc->m_sSTATEBLOWS[slot];
            gsdebuff::WireSource source;
            if (!gsdebuff::Sources::Get().Read(actor, state.emBLOW, state.fAGE, source)) continue;
            const SNATIVEID id(static_cast<DWORD>(source.skillID));
            PGLSKILL skill = GLSkillMan::GetInstance().GetData(id);
            const float left = gstargethud::Remaining(state.fAGE, 0, now);
            // A damage skill can apply an abnormal debuff: classify the actual
            // harmful status, not just the main skill's ACTION_TYPE.
            if (!gstargethud::Allow(true, skill != NULL, gsdebuff::Slot(state.emBLOW) >= 0,
                    skill && skill->m_sBASIC.emIMPACT_SIDE == EMIMPACT_SIDE_ENEMY,
                    source.casterCrow == CROW_PC, source.casterID,
                    m_client->GetCharacter()->GetGaeaID(), left)) continue;
            int match = 0;
            while (match < count && !(ids[match] == id)) ++match;
            if (match < count) remaining[match] = (std::max)(remaining[match], left);
            else if (count < MAX_ICONS) { ids[count] = id; remaining[count++] = left; }
        }
        return count;
    }
    bool HasOwnDebuff(ClientActor* actor) {
        SNATIVEID ids[MAX_ICONS]; float remaining[MAX_ICONS];
        return Collect(actor, ids, remaining) > 0;
    }
    void Update(int x, int y, BYTE lb, BYTE mb, BYTE rb, int scroll, float elapsed, BOOL first) override {
        if (!IsVisible()) return;
        ClientActor* actor = m_client->GetCopyActor(m_target);
        if (!actor || !actor->IsValidBody() || actor->IsDie()) { Clear(); return; }
        const long resolution = CUIMan::GetResolution();
        SetGlobalPos(UIRECT(gstargethud::PanelLeft(static_cast<float>(HIWORD(resolution))), 54, 320, 144));
        UIRECT fill = m_hpFill->GetGlobalPos();
        fill.sizeX = 316 * m_percent; fill.right = fill.left + fill.sizeX;
        m_hpFill->SetGlobalPos(fill);
        UIRECT uv = m_fillTexture; uv.sizeX *= m_percent; uv.right = uv.left + uv.sizeX;
        m_hpFill->SetTexturePos(uv);
        SNATIVEID ids[MAX_ICONS]; float remaining[MAX_ICONS];
        const int count = Collect(actor, ids, remaining);
        for (int i = 0; i < MAX_ICONS; ++i) {
            const bool show = i < count;
            m_icons[i]->SetVisibleSingle(show); m_times[i]->SetVisibleSingle(show);
            if (!show) { m_ids[i] = NATIVEID_NULL(); continue; }
            if (!(m_ids[i] == ids[i])) { m_icons[i]->SetSkill(ids[i]); m_ids[i] = ids[i]; }
            const int row = i / 8, col = i % 8;
            const int rowCount = (std::min)(8, count - row * 8);
            const float left = (320 - rowCount * 38) * 0.5f + col * 38;
            const UIRECT& pos = GetGlobalPos();
            m_icons[i]->SetGlobalPos(UIRECT(pos.left + left + 3, pos.top + 46 + row * 48, 32, 32));
            m_times[i]->SetGlobalPos(UIRECT(pos.left + left + 1, pos.top + 78 + row * 48, 36, 16));
            CString time; time.Format("%ds", gstargethud::Seconds(remaining[i]));
            m_times[i]->SetText(time, remaining[i] <= 3 ? 0xFFFF6F66 : 0xFFFFFFFF, false);
        }
        CUIGroup::Update(x, y, lb, mb, rb, scroll, elapsed, first);
    }
};
