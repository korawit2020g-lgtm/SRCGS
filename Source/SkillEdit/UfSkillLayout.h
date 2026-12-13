#pragma once
#include <map>
#include <vector>
#include <commctrl.h>

// UI-only coordinates from srcuf/EditorSkill/EditorSkill.rc.
// GS serializers, control IDs and page-local edit buffers are intentionally retained.
// Advanced restores GS controls without ever restoring captured editable text.
class CUfSkillLayout
{
    struct Field { int id, x, y, w, h; const char* caption; };
    struct Label { int x, y, w, h; const char* caption; bool group; };
    struct Control { HWND hwnd; CRect original; bool visible; };
    struct Page { CPropertyPage* wnd; bool advanced; HWND toggle; std::vector<Control> controls; std::vector<HWND> labels; };
    std::map<HWND, Page> m_pages;
    HWND m_host;
    bool m_applying, m_pending;

    void RequestRefresh()
    {
        if (!m_applying && !m_pending && ::IsWindow(m_host))
        {
            m_pending = true;
            ::PostMessage(m_host, WM_APP + 118, 0, 0);
        }
    }
    static LRESULT CALLBACK PageProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR data)
    {
        CUfSkillLayout* self = reinterpret_cast<CUfSkillLayout*>(data);
        if (msg == WM_COMMAND && LOWORD(wp) == IDC_SKILL_UF_PAGE_ADVANCED && HIWORD(wp) == BN_CLICKED)
        {
            self->m_pages[hwnd].advanced = !self->m_pages[hwnd].advanced;
            self->RequestRefresh();
            return 0;
        }
        LRESULT result = DefSubclassProc(hwnd, msg, wp, lp);
        if (msg == WM_NCDESTROY) RemoveWindowSubclass(hwnd, PageProc, 118);
        else if (msg == WM_COMMAND || msg == WM_NOTIFY || (msg == WM_SHOWWINDOW && wp)) self->RequestRefresh();
        return result;
    }
    static LRESULT CALLBACK ControlProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR data)
    {
        CUfSkillLayout* self = reinterpret_cast<CUfSkillLayout*>(data);
        if (msg == WM_SHOWWINDOW && lp == 0 && !self->m_applying)
        {
            std::map<HWND, Page>::iterator page = self->m_pages.find(::GetParent(hwnd));
            if (page != self->m_pages.end())
                for (size_t i=0; i<page->second.controls.size(); ++i)
                    if (page->second.controls[i].hwnd == hwnd) page->second.controls[i].visible = wp != 0;
            self->RequestRefresh();
        }
        LRESULT result = DefSubclassProc(hwnd, msg, wp, lp);
        if (msg == WM_NCDESTROY) RemoveWindowSubclass(hwnd, ControlProc, 118);
        return result;
    }
    void Move(CPropertyPage* wnd, HWND child, int x, int y, int w, int h)
    {
        CRect rect(x,y,x+w,y+h);
        wnd->MapDialogRect(&rect);
        ::MoveWindow(child,rect.left,rect.top,rect.Width(),rect.Height(),TRUE);
    }
    Page& Capture(CPropertyPage* wnd)
    {
        HWND hwnd = wnd->GetSafeHwnd();
        std::map<HWND,Page>::iterator found = m_pages.find(hwnd);
        if (found != m_pages.end()) return found->second;
        Page page; page.wnd=wnd; page.advanced=false; page.toggle=NULL;
        for (HWND child=::GetWindow(hwnd,GW_CHILD);child;child=::GetWindow(child,GW_HWNDNEXT))
        {
            Control c; c.hwnd=child; ::GetWindowRect(child,&c.original); wnd->ScreenToClient(&c.original);
            c.visible=(::GetWindowLongPtr(child,GWL_STYLE)&WS_VISIBLE)!=0;
            page.controls.push_back(c);
        }
        Page& saved=m_pages.insert(std::make_pair(hwnd,page)).first->second;
        SetWindowSubclass(hwnd,PageProc,118,reinterpret_cast<DWORD_PTR>(this));
        for(size_t i=0;i<saved.controls.size();++i)
            SetWindowSubclass(saved.controls[i].hwnd,ControlProc,118,reinterpret_cast<DWORD_PTR>(this));
        saved.toggle=CreateWindowExA(0,"BUTTON","GS / Advanced",WS_CHILD|WS_VISIBLE|WS_TABSTOP,
            0,0,0,0,hwnd,reinterpret_cast<HMENU>(INT_PTR(IDC_SKILL_UF_PAGE_ADVANCED)),AfxGetInstanceHandle(),NULL);
        ::SendMessage(saved.toggle,WM_SETFONT,(WPARAM)wnd->GetFont()->GetSafeHandle(),TRUE);
        return saved;
    }
    void Fields(Page& page,const Field* fields,size_t count)
    {
        for(size_t i=0;i<page.controls.size();++i)
        {
            Control& c=page.controls[i]; const Field* field=NULL;
            for(size_t j=0;j<count;++j) if(::GetDlgCtrlID(c.hwnd)==fields[j].id) { field=fields+j; break; }
            if(!field) { ::ShowWindow(c.hwnd,SW_HIDE); continue; }
            Move(page.wnd,c.hwnd,field->x,field->y,field->w,field->h);
            if(field->caption) ::SetWindowTextA(c.hwnd,field->caption);
            ::ShowWindow(c.hwnd,c.visible?SW_SHOW:SW_HIDE);
        }
    }
    void Labels(Page& page,const Label* labels,size_t count)
    {
        for(size_t i=0;i<count;++i)
        {
            if(i>=page.labels.size())
            {
                const Label& label=labels[i];
                HWND hwnd=CreateWindowExA(0,label.group?"BUTTON":"STATIC",label.caption,
                    WS_CHILD|WS_VISIBLE|(label.group?BS_GROUPBOX:SS_LEFT),0,0,0,0,page.wnd->GetSafeHwnd(),
                    reinterpret_cast<HMENU>(INT_PTR(6300+i)),AfxGetInstanceHandle(),NULL);
                ::SendMessage(hwnd,WM_SETFONT,(WPARAM)page.wnd->GetFont()->GetSafeHandle(),TRUE);
                page.labels.push_back(hwnd);
            }
            Move(page.wnd,page.labels[i],labels[i].x,labels[i].y,labels[i].w,labels[i].h);
            ::ShowWindow(page.labels[i],SW_SHOW);
            // Group frames must not paint over their interactive controls.
            if(labels[i].group) ::SetWindowPos(page.labels[i],HWND_BOTTOM,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
        }
    }
public:
    CUfSkillLayout():m_host(NULL),m_applying(false),m_pending(false){}
    ~CUfSkillLayout()
    {
        for(std::map<HWND,Page>::iterator p=m_pages.begin();p!=m_pages.end();++p)
        {
            if(::IsWindow(p->first)) RemoveWindowSubclass(p->first,PageProc,118);
            for(size_t i=0;i<p->second.controls.size();++i)
                if(::IsWindow(p->second.controls[i].hwnd)) RemoveWindowSubclass(p->second.controls[i].hwnd,ControlProc,118);
        }
    }
    void Init(HWND host){m_host=host;}
    void RecordVisibility(CPropertyPage* wnd, int id, bool visible)
    {
        // ShowWindow sends no event for a no-op hide of a UF-hidden GS field.
        // Record production conditional intent without touching editable values.
        if (!wnd || m_applying) return;
        std::map<HWND, Page>::iterator page = m_pages.find(wnd->GetSafeHwnd());
        if (page == m_pages.end()) return;
        HWND child = ::GetDlgItem(wnd->GetSafeHwnd(), id);
        for (size_t i=0; i<page->second.controls.size(); ++i)
            if (page->second.controls[i].hwnd == child) page->second.controls[i].visible = visible;
        RequestRefresh();
    }
    void Apply(int index,CPropertyPage* wnd)
    {
        m_pending=false;
        if(!wnd||!::IsWindow(wnd->GetSafeHwnd())) return;
        Page& page=Capture(wnd); m_applying=true;
        CRect size(0,0,890,400); wnd->MapDialogRect(&size);
        wnd->SetWindowPos(NULL,0,0,size.Width(),size.Height(),SWP_NOZORDER|SWP_NOACTIVATE);
        for(size_t i=0;i<page.labels.size();++i) ::ShowWindow(page.labels[i],SW_HIDE);
        if(page.advanced)
        {
            for(size_t i=0;i<page.controls.size();++i)
            {
                const Control& c=page.controls[i];
                ::MoveWindow(c.hwnd,c.original.left,c.original.top,c.original.Width(),c.original.Height(),TRUE);
                ::ShowWindow(c.hwnd,c.visible?SW_SHOW:SW_HIDE);
            }
            if(index==2)
            {
                // The old GS flag columns overlapped (398/442). Reflow only their UI rectangles.
                const int flags[]={IDC_CHECK_CHK1,IDC_CHECK_CHK2,IDC_CHECK_CHK3,IDC_CHECK_CHK4,IDC_CHECK_CHK5,IDC_CHECK_CHK6,IDC_CHECK_CHK7,IDC_CHECK_CHK8};
                for(int i=0;i<8;++i)
                    Move(wnd,::GetDlgItem(wnd->GetSafeHwnd(),flags[i]),398+(i%3)*70,120+(i/3)*8,68,8);
            }
            ::SetWindowTextA(page.toggle,"UF Layout");
        }
        else if(index==0)
        {
            const Field tree[]={{IDC_TREE_ITEM,7,7,876,386,NULL}};
            Fields(page,tree,sizeof(tree)/sizeof(tree[0]));
            ::SetWindowTextA(page.toggle,"GS / Advanced");
        }
        else if(index==1)
        {
            const Field basic[]={
                {IDC_EDIT_MID,59,14,30,14,NULL},{IDC_EDIT_SID,91,14,30,14,NULL},{IDC_CHECK_GMSKILL,60,31,49,10,"LearnView"},
                {IDC_EDIT_SKILLNAME,34,47,70,14,NULL},{IDC_EDIT_SKILLDESC,107,47,70,14,NULL},{IDC_EDIT_NAME,34,63,145,14,NULL},{IDC_EDIT_COMMENT,34,78,145,70,NULL},
                {IDC_EDIT_GRADE,78,151,40,14,NULL},{IDC_EDIT_MAXLEVEL,78,167,40,14,NULL},{IDC_COMBO_ROLE,78,183,100,100,NULL},{IDC_COMBO_APPLY,78,198,100,100,NULL},
                {IDC_COMBO_ACTION_TYPE,78,214,100,100,NULL},{IDC_COMBO_IMPACT_TAR,78,231,100,100,NULL},{IDC_COMBO_IMPACT_REALM,78,246,100,100,NULL},{IDC_COMBO_IMPACT_SIDE,78,261,100,100,NULL},
                {IDC_EDIT_TARGETRANGE,78,277,40,14,NULL},{IDC_EDIT_ATTACKLEFT,78,294,75,14,NULL},{IDC_BUTTON_ATTACKLEFT,155,294,23,14,"SET"},
                {IDC_EDIT_ATTACKRIGHT,78,309,75,14,NULL},{IDC_BUTTON_ATTACKRIGHT,155,309,23,14,"SET"},{IDC_EDIT_DAMAGEDELAY,78,342,40,14,NULL},
                {IDC_EDIT_SKILL_TYPE,256,14,86,14,NULL},{IDC_BUTTON_SKILL_TYPE,344,14,22,14,"SET"},{IDC_EDIT_ELEMENT,256,29,86,14,NULL},{IDC_BUTTON_ELEMENT,344,29,22,14,"SET"},
                {IDC_EDIT_BLOW_TYPE,256,44,86,14,NULL},{IDC_BUTTON_BLOW_TYPE,344,44,22,14,"SET"},
                {IDC_LIST_IMPACT_ADDON,256,59,110,14,NULL},{IDC_BUTTON_IMPACT_ADDON_ADD,368,59,29,14,"Add"},{IDC_BUTTON_IMPACT_ADDON_DEL,400,59,29,14,"Del"},
                {IDC_LIST_SPEC_TYPE,256,77,110,14,NULL},{IDC_BUTTON_SPEC_TYPE_ADD,368,77,29,14,"Add"},{IDC_BUTTON_SPEC_TYPE_DEL,400,77,29,14,"Del"},
                {IDC_EDIT_SPECIAL,256,95,86,14,NULL},{IDC_BUTTON_SPECIAL,344,95,22,14,"SET"},
                {IDC_BUTTON_ICONFILE,436,11,40,14,"Texture"},{IDC_EDIT_ICONFILE,477,11,134,14,NULL},
                {IDC_EDIT_MAINTYPE,463,56,120,14,NULL},{IDC_BUTTON_MAINTYPE,585,56,25,14,"SET"},{IDC_EDIT_SUBTYPE,463,71,120,14,NULL},{IDC_BUTTON_SUBTYPE,585,71,25,14,"SET"},
                {IDC_CHECK_PALSY,800,15,67,10,"Paralysis"},{IDC_CHECK_SWOON,800,25,52,10,"Faint"},{IDC_CHECK_PETRIFY,800,35,80,10,"Stone"},{IDC_CHECK_BURN,800,45,31,10,"Burn"},
                {IDC_CHECK_FROZEN,800,55,80,10,"Freeze"},{IDC_CHECK_DERANGE,800,65,55,10,"Chaos"},{IDC_CHECK_POISON,800,75,37,10,"Poison"},{IDC_CHECK_CURSE,800,85,79,10,"Curse"},
                {IDC_EDIT_EFF_ELMT,187,141,148,14,NULL},{IDC_BUTTON_EFF_ELMT_LEFT,337,140,40,14,"<"},{IDC_BUTTON_EFF_ELMT_RIGHT,379,140,40,14,">"},
                {IDC_BUTTON_TARGZONEEFFECT,185,159,42,14,"Target"},{IDC_EDIT_TARGZONEEFFECT,229,159,135,14,NULL},{IDC_COMBO_TARGZONE_EFF01,391,159,90,50,NULL},{IDC_COMBO_TARGZONE_EFF01_POS,501,159,90,50,NULL},
                {IDC_BUTTON_TARGZONEEFFECT2,185,175,42,14,"Target"},{IDC_EDIT_TARGZONEEFFECT2,229,175,135,14,NULL},{IDC_COMBO_TARGZONE_EFF02,391,175,90,50,NULL},{IDC_COMBO_TARGZONE_EFF02_POS,501,175,90,50,NULL},
                {IDC_BUTTON_TARGZONEEFFECT4,185,190,42,14,"Target"},{IDC_EDIT_TARGZONEEFFECT3,229,190,135,14,NULL},{IDC_COMBO_TARGZONE_EFF03,391,190,90,50,NULL},{IDC_COMBO_TARGZONE_EFF03_POS,501,190,90,50,NULL},
                {IDC_BUTTON_SELFZONEEFFECT,185,211,42,14,"Self"},{IDC_EDIT_SELFZONEEFFECT,229,211,135,14,NULL},{IDC_COMBO_SELFZONE_EFF01,391,211,90,50,NULL},{IDC_COMBO_SELFZONE_EFF01_POS,501,211,90,50,NULL},
                {IDC_BUTTON_SELFZONEEFFECT2,185,227,42,14,"Self"},{IDC_EDIT_SELFZONEEFFECT2,229,227,135,14,NULL},{IDC_COMBO_SELFZONE_EFF02,391,227,90,50,NULL},{IDC_COMBO_SELFZONE_EFF02_POS,501,227,90,50,NULL},
                {IDC_BUTTON_SELFZONEEFFECT3,185,243,42,14,"Self"},{IDC_EDIT_SELFZONEEFFECT4,229,243,135,14,NULL},{IDC_COMBO_SELFZONE_EFF03,391,243,90,50,NULL},{IDC_COMBO_SELFZONE_EFF03_POS,501,243,90,50,NULL},
                {IDC_BUTTON_TARGETEFFECT,185,270,42,14,"To Target"},{IDC_EDIT_TARGETEFFECT,229,270,135,14,NULL},{IDC_COMBO_TARGET_EFF01,391,270,90,50,NULL},{IDC_COMBO_TARGET_EFF01_POS1,509,270,90,50,NULL},{IDC_COMBO_TARGET_EFF01_POS2,509,285,90,50,NULL},
                {IDC_CHECK_TARGETEFFECT_ONE,187,287,85,10,"Single target effect"},
                {IDC_BUTTON_SELFBODYEFFECT,185,306,42,14,"SelfBody"},{IDC_EDIT_SELFBODYEFFECT,229,306,135,14,NULL},{IDC_COMBO_SELFBODY_EFF01,391,306,90,50,NULL},
                {IDC_BUTTON_TARGETBODYEFFECT,185,322,42,14,"TargetBody"},{IDC_EDIT_TARGETBODYEFFECT,229,322,135,14,NULL},{IDC_COMBO_TARBODY_EFF01,391,322,90,50,NULL},
                {IDC_BUTTON_TARGETBODYEFFECT2,185,338,42,14,"TargetBody"},{IDC_EDIT_TARGETBODYEFFECT2,229,338,135,14,NULL},{IDC_COMBO_TARBODY_EFF02,391,338,90,48,NULL},
                {IDC_BUTTON_HOLDOUT,185,356,42,14,"Defense"},{IDC_EDIT_HOLDOUT,229,356,135,14,NULL},
                {IDC_COMBO_REQ_BRIGHT,685,147,100,50,NULL},{IDC_EDIT_REQ_SKILL_MID,681,171,35,14,NULL},{IDC_EDIT_REQ_SKILL_SID,718,171,35,14,NULL},
                {IDC_BUTTON_NEXT,754,379,42,14,"Next"},{IDC_BUTTON_CANCEL,798,379,42,14,"Cancel"},{IDC_BUTTON_OK,841,379,42,14,"Apply"},{IDC_EDIT_SAVE_STATE,612,379,136,14,NULL}
            };
            const Label labels[]={
                {6,3,175,371,"Basic",true},{10,16,43,8,"ID(Main/Sub)",false},{10,49,20,8,"Skill",false},{10,65,19,8,"Name",false},{10,80,16,8,"Desc",false},
                {10,153,20,8,"Grade",false},{10,169,33,8,"Max Level",false},{10,185,28,8,"Skill Role",false},{10,200,32,8,"Skill Apply",false},{10,216,34,8,"Skill Action",false},
                {10,233,22,8,"Target",false},{10,248,16,8,"Area",false},{10,263,14,8,"Side",false},{10,279,43,8,"TargetRange",false},{10,296,63,8,"LeftHand Weapon",false},{10,311,63,8,"RightHand Weapon",false},{10,344,47,8,"Damage Delay",false},
                {183,3,249,127,"Settings",true},{187,16,63,8,"Basic Type",false},{187,31,63,8,"Element",false},{187,46,63,8,"Abnormal Condition",false},{187,61,63,8,"Impact Add-On",false},{187,79,63,8,"Spec Add-On",false},{187,97,63,8,"Special Type",false},
                {434,3,180,42,"SkillIcon",true},{438,31,169,8,"GS uses an individual DDS / PNG icon.",false},{434,46,180,56,"Animation",true},{440,58,20,8,"Main",false},{440,73,20,8,"Sub",false},
                {797,3,86,103,"Cure Flags",true},{183,131,419,243,"Effects",true},
                {369,161,16,8,"Time",false},{485,161,12,8,"Pos",false},{369,177,16,8,"Time",false},{485,177,12,8,"Pos",false},{369,193,16,8,"Time",false},{485,193,12,8,"Pos",false},
                {369,213,16,8,"Time",false},{485,213,12,8,"Pos",false},{369,229,16,8,"Time",false},{485,229,12,8,"Pos",false},{369,245,16,8,"Time",false},{485,245,12,8,"Pos",false},
                {369,272,16,8,"Time",false},{485,272,20,8,"Pos-A",false},{485,287,20,8,"Pos-B",false},{369,308,16,8,"Time",false},{369,324,16,8,"Time",false},{369,340,16,8,"Time",false},
                {606,131,269,243,"Learn Skill Requirements",true},{616,149,67,8,"Request Attribute",false},{610,162,205,43,"RequestSkill",true},{615,173,60,8,"Skill(MID/SID)",false},
                {616,212,235,40,"GS requirements are per skill level. Press Next to edit level, stats, skill points and request money.",false},
                {616,264,235,40,"GS / Advanced preserves running cast, hidden weapon, linked skill, effect flags and animation diagnostics.",false},
                {616,320,235,32,"Apply updates the editor buffer. Save Skill writes the file; Save Csv exports CSV.",false}
            };
            Fields(page,basic,sizeof(basic)/sizeof(basic[0])); Labels(page,labels,sizeof(labels)/sizeof(labels[0]));
            ::SetWindowTextA(page.toggle,"GS / Advanced");
        }
        else
        {
            const Field level[]={
                {IDC_EDIT_LEVEL_DATA,11,10,100,14,NULL},{IDC_BUTTON_LEVEL_DATA_LEFT,111,10,40,14,"<"},{IDC_BUTTON_LEVEL_DATA_RIGHT,151,10,40,14,">"},
                {IDC_EDIT_DELAYTIME,65,40,40,12,NULL},{IDC_EDIT_AGE,65,54,40,12,NULL},{IDC_EDIT_APPLYRANGE,65,68,40,12,NULL},{IDC_EDIT_APPLYNUM,65,82,40,12,NULL},
                {IDC_EDIT_APPLYANGLE,164,40,40,12,NULL},{IDC_EDIT_PIERCENUM,164,54,40,12,NULL},{IDC_EDIT_TARNUM,164,68,40,12,NULL},{IDC_EDIT_VARIATION,164,82,40,12,NULL},
                {IDC_EDIT_DEC_HP,65,142,40,12,NULL},{IDC_EDIT_DEC_MP,65,156,40,12,NULL},{IDC_EDIT_DEC_SP,65,170,40,12,NULL},{IDC_EDIT_DEC_EXP,65,184,40,12,NULL},{IDC_EDIT_DEC_CP,65,198,40,12,NULL},
                {IDC_EDIT_DEC_ARROW,164,142,40,12,NULL},{IDC_EDIT_DEC_CHARM,164,156,40,12,NULL},{IDC_EDIT_DEC_BULLET,164,170,40,12,NULL},{IDC_EDIT_DEC_BATTERY,164,184,40,12,NULL},
                {IDC_EDIT_DEC_HP_PTY,95,235,35,12,NULL},{IDC_EDIT_DEC_MP_PTY,132,235,35,12,NULL},{IDC_EDIT_DEC_SP_PTY,169,235,35,12,NULL},
                {IDC_STATIC_BLOW,10,252,197,55,NULL},{IDC_EDIT_BLOW_RATE,138,263,40,12,NULL},{IDC_EDIT_BLOW_VALUE1,138,277,40,12,NULL},{IDC_EDIT_BLOW_VALUE2,138,291,40,12,NULL},
                {IDC_STATIC_DECMANA3,16,265,115,8,NULL},{IDC_STATIC_BLOWVAR1,16,279,115,8,NULL},{IDC_STATIC_BLOWVAR2,16,293,115,8,NULL},
                {IDC_LIST_IMPACT_ADDON_SEL,215,39,176,18,NULL},{IDC_EDIT_IMPACT_VAR,309,59,40,12,NULL},{IDC_EDIT_IMPACT_VAR2,351,59,40,12,NULL},
                {IDC_LIST_SPEC_TYPE_SEL,215,87,176,18,NULL},{IDC_EDIT_SPEC_VAR1,309,108,40,12,NULL},{IDC_EDIT_SPEC_VAR2,309,123,40,12,NULL},{IDC_EDIT_SPEC_VAR3,351,108,40,12,NULL},{IDC_EDIT_SPEC_VAR4,351,123,40,12,NULL},
                {IDC_STATIC_SPEC_VAR1,215,110,90,8,NULL},{IDC_STATIC_SPEC_VAR2,215,125,90,8,NULL},
                {IDC_EDIT_DEFENSE_SKILL_MID,427,93,35,12,NULL},{IDC_EDIT_DEFENSE_SKILL_SID,464,93,35,12,NULL},{IDC_EDIT_DEFENSE_SKILL_LEVEL,537,93,35,12,NULL},
                {IDC_COMBO_REMOVE_ACTION_TYPE,465,136,110,100,NULL},{IDC_EDIT_ONWARD_SUBANI,465,162,110,14,NULL},
                {IDC_SPECIAL_BUTTON1,595,57,80,14,"Transform..."},{IDC_SPECIAL_BUTTON2,595,185,80,14,"Summon..."},
                {IDC_STATIC_STATS,593,212,283,132,"GS Learn Requirements"},
                {IDC_EDIT_REQ_LEVEL,671,228,40,12,NULL},{IDC_EDIT_REQ_EXP,671,244,40,12,NULL},{IDC_EDIT_REQ_SKILL_LEVEL,671,260,40,12,NULL},{IDC_EDIT_REQ_MONEY,671,276,40,12,NULL},
                {IDC_EDIT_REQ_POW,833,228,40,12,NULL},{IDC_EDIT_REQ_SPI,833,244,40,12,NULL},{IDC_EDIT_REQ_INT,833,260,40,12,NULL},{IDC_EDIT_REQ_STR,833,276,40,12,NULL},{IDC_EDIT_REQ_DEX,833,292,40,12,NULL},{IDC_EDIT_REQ_STA,833,308,40,12,NULL},
                {IDC_CHECK_REQ_ONLY_ONE_STAT,597,318,200,15,"Require any one stat (OR)"},
                {IDC_BUTTON_PREV,754,379,42,14,"Back"},{IDC_BUTTON_CANCEL,798,379,42,14,"Cancel"},{IDC_BUTTON_OK,841,379,42,14,"Apply"},{IDC_EDIT_SAVE_STATE,612,379,136,14,NULL}
            };
            const Label labels[]={
                {6,3,581,309,"Skill Level",true},{10,29,197,101,"Basic",true},{16,42,47,8,"Delay",false},{16,56,47,8,"Duration",false},{16,70,47,8,"Range",false},{16,84,47,8,"StrikeNum",false},
                {110,42,50,8,"Angle",false},{110,56,50,8,"Penetration",false},{110,70,50,8,"TargetNum",false},{110,84,50,8,"Value",false},
                {10,131,197,120,"Consumption",true},{16,144,47,8,"HP Usage",false},{16,158,47,8,"MP Usage",false},{16,172,47,8,"SP Usage",false},{16,186,47,8,"EXP Usage",false},{16,200,47,8,"CP Usage",false},
                {110,144,50,8,"Arrow Usage",false},{110,158,50,8,"Talisman Usage",false},{110,172,50,8,"Bullet Usage",false},{110,186,50,8,"Battery Usage",false},{16,237,75,8,"Party HP/MP/SP",false},
                {210,29,185,48,"Impact AddOn",true},{215,61,80,8,"Value / Rate",false},{210,77,185,67,"Spec AddOn",true},
                {397,84,185,41,"Active Skill",true},{401,95,25,8,"Skill",false},{509,95,25,8,"Level",false},
                {397,126,185,27,"Remove Buff",true},{405,138,56,8,"Debuff Action",false},{397,153,185,27,"Action Animation",true},{405,164,56,8,"Sub animation",false},
                {588,3,295,195,"Special Skill",true},{593,46,283,70,"Transform (GS CPS dialog)",true},{597,78,270,25,"Transform opens the GS male / female body-piece editor.",false},
                {593,173,283,30,"Summon (GS creature dialog)",true},
                {597,230,70,8,"Character Level",false},{597,246,70,8,"Skill Points",false},{597,262,70,8,"Request Skill Level",false},{597,278,70,8,"Request Money",false},
                {740,230,80,8,"StatPow",false},{740,246,80,8,"StatSpi",false},{740,262,80,8,"StatInt",false},{740,278,80,8,"StatStr",false},{740,294,80,8,"StatDex",false},{740,310,80,8,"StatSta",false},
                {210,187,367,114,"GS / Advanced",true},{215,202,354,65,"Use GS / Advanced for conditional spec parameters, counterattack, immunity, skill links, assigned element and flags. Every original GS field stays accessible there.",false},
                {10,319,580,35,"F11 / F12: previous / next level. GS / Advanced also provides first / last level. Apply edits the buffer; Save Skill writes the data file.",false}
            };
            Fields(page,level,sizeof(level)/sizeof(level[0])); Labels(page,labels,sizeof(labels)/sizeof(labels[0]));
            ::SetWindowTextA(page.toggle,"GS / Advanced");
        }
        Move(wnd,page.toggle,7,379,75,14); ::ShowWindow(page.toggle,index==0?SW_HIDE:SW_SHOW);
        // Apply / Cancel / navigation stay at the UF footer in either layout.
        if(index!=0)
        {
            HWND apply=::GetDlgItem(wnd->GetSafeHwnd(),IDC_BUTTON_OK), cancel=::GetDlgItem(wnd->GetSafeHwnd(),IDC_BUTTON_CANCEL);
            Move(wnd,apply,841,379,42,14); Move(wnd,cancel,798,379,42,14);
            HWND navigation=::GetDlgItem(wnd->GetSafeHwnd(),index==1?IDC_BUTTON_NEXT:IDC_BUTTON_PREV);
            Move(wnd,navigation,754,379,42,14);
            // Do not override GS READTOOL_PARAM or conditional control visibility.
            ::ShowWindow(::GetDlgItem(wnd->GetSafeHwnd(),index==1?IDC_BUTTON_PREV:IDC_BUTTON_NEXT),SW_HIDE);
        }
        m_applying=false; wnd->Invalidate(FALSE);
    }
};
