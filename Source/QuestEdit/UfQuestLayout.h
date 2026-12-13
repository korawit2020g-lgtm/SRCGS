#pragma once
#include "Resource.h"
#include <map>
#include <vector>
#include <commctrl.h>

// UI-only coordinates from srcuf/EditorQuest/EditorQuest.rc.
// GS serializers, control IDs and page-local edit buffers are intentionally retained.
// Advanced restores GS controls without ever restoring captured editable text.
class CUfQuestLayout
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
            ::PostMessage(m_host, WM_APP + 120, 0, 0);
        }
    }
    static LRESULT CALLBACK PageProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR data)
    {
        CUfQuestLayout* self = reinterpret_cast<CUfQuestLayout*>(data);
        if (msg == WM_COMMAND && LOWORD(wp) == IDC_QUEST_UF_PAGE_ADVANCED && HIWORD(wp) == BN_CLICKED)
        {
            self->m_pages[hwnd].advanced = !self->m_pages[hwnd].advanced;
            self->RequestRefresh();
            return 0;
        }
        LRESULT result = DefSubclassProc(hwnd, msg, wp, lp);
        if (msg == WM_NCDESTROY) RemoveWindowSubclass(hwnd, PageProc, 120);
        else if (msg == WM_COMMAND || msg == WM_NOTIFY || (msg == WM_SHOWWINDOW && wp)) self->RequestRefresh();
        return result;
    }
    static LRESULT CALLBACK ControlProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR data)
    {
        CUfQuestLayout* self = reinterpret_cast<CUfQuestLayout*>(data);
        if (msg == WM_SHOWWINDOW && lp == 0 && !self->m_applying)
        {
            std::map<HWND, Page>::iterator page = self->m_pages.find(::GetParent(hwnd));
            if (page != self->m_pages.end())
                for (size_t i=0; i<page->second.controls.size(); ++i)
                    if (page->second.controls[i].hwnd == hwnd) page->second.controls[i].visible = wp != 0;
            self->RequestRefresh();
        }
        LRESULT result = DefSubclassProc(hwnd, msg, wp, lp);
        if (msg == WM_NCDESTROY) RemoveWindowSubclass(hwnd, ControlProc, 120);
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
        SetWindowSubclass(hwnd,PageProc,120,reinterpret_cast<DWORD_PTR>(this));
        for(size_t i=0;i<saved.controls.size();++i)
            SetWindowSubclass(saved.controls[i].hwnd,ControlProc,120,reinterpret_cast<DWORD_PTR>(this));
        saved.toggle=CreateWindowExA(0,"BUTTON","GS / Advanced",WS_CHILD|WS_VISIBLE|WS_TABSTOP,
            0,0,0,0,hwnd,reinterpret_cast<HMENU>(INT_PTR(IDC_QUEST_UF_PAGE_ADVANCED)),AfxGetInstanceHandle(),NULL);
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
    CUfQuestLayout():m_host(NULL),m_applying(false),m_pending(false){}
    ~CUfQuestLayout()
    {
        for(std::map<HWND,Page>::iterator p=m_pages.begin();p!=m_pages.end();++p)
        {
            if(::IsWindow(p->first)) RemoveWindowSubclass(p->first,PageProc,120);
            for(size_t i=0;i<p->second.controls.size();++i)
                if(::IsWindow(p->second.controls[i].hwnd)) RemoveWindowSubclass(p->second.controls[i].hwnd,ControlProc,120);
        }
    }
    void Init(HWND host){m_host=host;}
    void RecordVisibility(CPropertyPage* wnd, int id, bool visible)
    {
        // Keep Quest mode intent even when UF presentation made ShowWindow a no-op.
        if (!wnd || m_applying) return;
        std::map<HWND, Page>::iterator page = m_pages.find(wnd->GetSafeHwnd());
        if (page == m_pages.end()) return;
        HWND child = ::GetDlgItem(wnd->GetSafeHwnd(), id);
        for (size_t i=0; i<page->second.controls.size(); ++i)
            if (page->second.controls[i].hwnd == child) page->second.controls[i].visible = visible;
        RequestRefresh();
    }
        void Toggle(int index,CPropertyPage* wnd){Page& page=Capture(wnd);page.advanced=!page.advanced;Apply(index,wnd);}
    void ShowAdvanced(int index,CPropertyPage* wnd){Capture(wnd).advanced=true;Apply(index,wnd);}
    void Apply(int index,CPropertyPage* wnd)
    {
        m_pending=false;if(!wnd||!::IsWindow(wnd->GetSafeHwnd()))return;Page& page=Capture(wnd);m_applying=true;
        CRect size(0,0,890,400);wnd->MapDialogRect(&size);wnd->SetWindowPos(NULL,0,0,size.Width(),size.Height(),SWP_NOZORDER|SWP_NOACTIVATE);
        for(size_t i=0;i<page.labels.size();++i)::ShowWindow(page.labels[i],SW_HIDE);
        if(page.advanced){for(size_t i=0;i<page.controls.size();++i){const Control& c=page.controls[i];::MoveWindow(c.hwnd,c.original.left,c.original.top,c.original.Width(),c.original.Height(),TRUE);::ShowWindow(c.hwnd,c.visible?SW_SHOW:SW_HIDE);}::SetWindowTextA(page.toggle,"UF Layout");}
        else if(index==0){const Field fields[]={{IDC_TREE_ITEM,7,7,876,386,NULL}};Fields(page,fields,sizeof(fields)/sizeof(fields[0]));}
        else if(index==1){const Field fields[]={{IDC_BUTTON_EDITCOMPLATE,833,379,50,14,"Save Quest"},
{IDC_BUTTON_NEXT,727,379,50,14,"Next"},
{IDC_BUTTON_EDITCANCEL,780,379,50,14,"Cancel"},
{IDC_EDIT_EDITVERSION,189,7,40,14,NULL},
{IDC_EDIT_QUEST_NID,50,7,40,14,NULL},
{IDC_EDIT_QUEST_FILENAME,50,39,180,14,NULL},
{IDC_EDIT_TITLE,50,55,180,14,NULL},
{IDC_EDIT_COMMENT,50,72,180,118,NULL},
{IDC_CHECK_REPEAT,15,196,39,10,"Repeat"},
{IDC_CHECK_AGAIN,15,206,83,10,"Retry( When Failed )"},
{IDC_CHECK_GIVEUP,15,216,39,10,"GiveUp"},
{IDC_CHECK_PARTY,15,226,33,10,"Party"},
{IDC_CHECK_PARTYQUEST,15,236,53,10,"PartyQuest"},
{IDC_CHECK_ONLYONE_PROG,15,246,61,10,"Only Progress"},
{IDC_CHECK_LIMIT_NONDIE,19,309,84,10,"Failure( When Dead )"},
{IDC_EDIT_LIMIT_TIME,89,275,40,14,NULL},
{IDC_EDIT_LIMIT_PARTYNUM,89,291,40,14,NULL},
{IDC_EDIT_BEGIN_MONEY,89,333,90,14,NULL},
{IDC_EDIT_BEGIN_PARTYNUM,89,349,40,14,NULL},
{IDC_CHECK_FIGHETER_M,240,27,51,10,"Brawler[M]"},
{IDC_CHECK_ARMS_M,240,37,63,10,"Swordsman[M]"},
{IDC_CHECK_ARCHER_M,240,47,48,10,"Archer[M]"},
{IDC_CHECK_SPIRIT_M,240,57,52,10,"Shaman[M]"},
{IDC_CHECK_EXTREME_M,240,67,53,10,"Extreme[M]"},
{IDC_CHECK_ARMS_W,308,37,62,10,"Swordsman[F]"},
{IDC_CHECK_FIGHETER_W,308,27,49,10,"Brawler[F]"},
{IDC_CHECK_ARCHER_W,308,47,47,10,"Archer[F]"},
{IDC_CHECK_SPIRIT_W,308,57,51,10,"Shaman[F]"},
{IDC_CHECK_EXTREME_W,308,67,52,10,"Extreme[F]"},
{IDC_EDIT_START_LEVEL,409,34,40,14,NULL},
{IDC_EDIT_START_ITEM_MID,621,21,30,14,NULL},
{IDC_EDIT_START_ITEM_SID,653,21,30,14,NULL},
{IDC_EDIT_START_SKILL_MID,621,68,30,14,NULL},
{IDC_EDIT_START_SKILL_SID,653,68,30,14,NULL},
{IDC_EDIT_START_QUEST_MAP_MID,621,114,30,14,NULL},
{IDC_EDIT_START_QUEST_MAP_SID,653,114,30,14,NULL},
{IDC_EDIT_START_QUEST_MAP_X,621,149,30,14,NULL},
{IDC_EDIT_START_QUEST_MAP_Y,653,149,30,14,NULL},
{IDC_EDIT_START_QUEST_MAP_RADIUS,621,165,30,14,NULL},
{IDC_USE_PROGRESS_CHECK,729,24,58,10,"Use Progress"},
{IDC_STATE_COMBO1,763,72,110,100,NULL},
{IDC_FAIL_CHECK1,815,24,47,10,"TimeOver"},
{IDC_FAIL_CHECK2,815,34,26,10,"Die"},
{IDC_FAIL_CHECK3,815,44,35,10,"Leave"},
{IDC_MAP_EDIT_BUTTON,733,88,53,14,"Map(MID/SID)"},
{IDC_MAP_MID_EDIT,788,88,30,14,NULL},
{IDC_MAP_SID_EDIT,820,88,30,14,NULL},
{IDC_MAP_XPOS_EDIT,788,121,30,14,NULL},
{IDC_MAP_YPOS_EDIT,820,121,30,14,NULL},
{IDC_MAP_GATE_EDIT,788,137,30,14,NULL},
{IDC_STATE_COMBO2,763,168,110,100,NULL},
{IDC_MAP_EDIT_BUTTON2,733,184,53,14,"Map(MID/SID)"},
{IDC_MAP_MID_EDIT2,788,184,30,14,NULL},
{IDC_MAP_SID_EDIT2,820,184,30,14,NULL},
{IDC_MAP_XPOS_EDIT2,788,217,30,14,NULL},
{IDC_MAP_YPOS_EDIT2,820,217,30,14,NULL},
{IDC_MAP_GATE_EDIT2,788,233,30,14,NULL},
{IDC_STATE_COMBO3,763,264,110,100,NULL},
{IDC_MAP_EDIT_BUTTON3,733,280,53,14,"Map(MID/SID)"},
{IDC_MAP_MID_EDIT3,788,280,30,14,NULL},
{IDC_MAP_SID_EDIT3,820,280,30,14,NULL},
{IDC_MAP_XPOS_EDIT3,788,313,30,14,NULL},
{IDC_MAP_YPOS_EDIT3,820,313,30,14,NULL},
{IDC_MAP_GATE_EDIT3,788,329,30,14,NULL},
{IDC_EDIT_GIFT_EXP,280,207,80,14,NULL},
{IDC_EDIT_GIFT_MONEY,280,223,80,14,NULL},
{IDC_EDIT_GIFT_SKILLP,290,239,40,14,NULL},
{IDC_EDIT_GIFT_STATP,290,255,40,14,NULL},
{IDC_EDIT_GIFT_ELEMENT,290,271,40,14,NULL},
{IDC_EDIT_GIFT_LIFEP,290,286,40,14,NULL},
{IDC_EDIT_GIFT_DISPK,290,302,40,14,NULL},
{IDC_EDIT_GIFT_QUEST,290,318,40,14,NULL},
{IDC_LISTCTR_GIFT_ITEM,370,213,156,110,NULL},
{IDC_BUTTON_GIFT_ITEM_NEW,369,325,35,14,"ADD"},
{IDC_BUTTON_GIFT_ITEM_DEL,405,325,35,14,"DEL"},
{IDC_BUTTON_GIFT_ITEM_EDIT,441,325,35,14,"EDIT"},
{IDC_LIST_GIFT_SKILL,539,213,156,110,NULL},
{IDC_BUTTON_GIFT_SKILL_NEW,539,325,35,14,"ADD"},
{IDC_BUTTON_GIFT_SKILL_DEL,575,325,35,14,"DEL"},
{IDC_CHECK_SCIENTIST_M,240,77,50,10,"Gunner[M]"},
{IDC_CHECK_SCIENTIST_W,308,77,49,10,"Gunner[F]"},
{IDC_CHECK_ASSASSIN_M,240,87,54,10,"Assassin[M]"},
{IDC_CHECK_ASSASSIN_W,308,87,53,10,"Assassin[F]"},
{IDC_CHECK_TRICKER_M,240,97,54,10,"Magician[M]"},
{IDC_CHECK_TRICKER_W,308,97,53,10,"Magician[F]"},
{IDC_CHECK_DAILY,98,197,31,10,"Daily"},
{IDC_RADIO_AUTO_START_NONE,384,19,33,10,"None"},
{IDC_RADIO_AUTO_START_ATTENDANCE,418,19,53,10,"Attendance"},
{IDC_RADIO_AUTO_START_JOIN_START,472,19,29,10,"Join"},
{IDC_EDIT_QUEST_AREA_NAME,50,24,148,14,NULL},
{IDC_BUTTON_QUEST_AREA,201,24,29,14,"SET"}};const Label labels[]={{10,9,30,8,"Quest ID",false},
{158,9,24,8,"Version",false},
{10,74,36,8,"Description",false},
{19,277,60,8,"TimeLimit(Minutes)",false},
{19,293,62,8,"Party Member Num",false},
{15,266,170,55,"Practice Condition",true},
{15,323,170,45,"PreCondition",true},
{19,352,62,8,"Party Member Num",false},
{10,41,30,8,"FileName",false},
{236,13,135,132,"Class Requirement",true},
{563,12,146,45,"Item",true},
{233,3,482,186,"AutoStart Condition",true},
{563,58,146,45,"Skill",true},
{563,104,146,81,"Map",true},
{385,36,18,8,"Level",false},
{743,122,28,8,"Pos(X/Y)",false},
{727,61,150,94,"Progress Start",true},
{745,218,28,8,"Pos(X/Y)",false},
{745,234,24,8,"GateID",false},
{727,157,150,94,"Progress End",true},
{745,314,28,8,"Pos(X/Y)",false},
{745,330,24,8,"GateID",false},
{727,253,150,94,"Progress Fail",true},
{721,3,162,362,"Quest Progress",true},
{735,74,17,8,"Type",false},
{735,170,17,8,"Type",false},
{735,266,17,8,"Type",false},
{809,13,69,44,"Fail Type",true},
{233,192,482,173,"Reward",true},
{240,225,22,8,"Money",false},
{240,241,34,8,"Skill Points",false},
{240,257,39,8,"Stats Points",false},
{240,288,34,8,"Life Points",false},
{240,273,41,8,"Bright Points",false},
{366,202,164,157,"Reward Item",true},
{535,202,164,157,"Reward Skill",true},
{10,26,38,8,"Quest Area",false},
{238,143,320,47,"GS / Advanced retains gender/school selectors, actor class, attendance/dates and original GS quest conditions.",false}};Fields(page,fields,sizeof(fields)/sizeof(fields[0]));Labels(page,labels,sizeof(labels)/sizeof(labels[0]));::SetWindowTextA(page.toggle,"GS / Advanced");}
        else{const Field fields[]={{IDC_BUTTON_EDITCOMPLATE,833,379,50,15,"Save Quest"},
{IDC_BUTTON_PREV,727,379,50,14,"Back"},
{IDC_BUTTON_EDITCANCEL,780,379,50,14,"Cancel"},
{IDC_LIST_STEP,7,7,210,210,NULL},
{IDC_BUTTON_STEP_NEW,7,220,40,14,"ADD"},
{IDC_BUTTON_REQ_STEP_DEL,88,220,40,14,"DELETE"},
{IDC_BUTTON_UP,134,220,40,14,"UP"},
{IDC_BUTTON_DOWN,174,220,40,14,"DOWN"},
{IDC_EDIT_STEP_COMMENT,255,34,410,61,NULL},
{IDC_EDIT_STEP_TITLE,255,18,410,14,NULL},
{IDC_EDIT_TALKNPC_COMMENT,230,108,140,60,NULL},
{IDC_EDIT_TALKNPC_NAME,230,186,140,14,NULL},
{IDC_BUTTON_TALKNPC,230,170,58,14,"Crow(MID/SID)"},
{IDC_BUTTON_TALKNPC_DEL,351,170,20,14,"DEL"},
{IDC_EDIT_GUARDNPC_COMMENT,230,216,140,60,NULL},
{IDC_EDIT_GUARDNPC_NAME,230,295,140,14,NULL},
{IDC_BUTTON_GUARDNPC,230,279,58,14,"Crow(MID/SID)"},
{IDC_BUTTON_GUARDNPC_DEL,351,279,20,14,"DEL"},
{IDC_EDIT_DIEMOB_COMMENT,379,108,140,60,NULL},
{IDC_EDIT_DIEMOB_NAME,379,186,140,14,NULL},
{IDC_BUTTON_DIEMOB,379,170,58,14,"Crow(MID/SID)"},
{IDC_BUTTON_DIEMOB_DEL,500,170,20,14,"DEL"},
{IDC_EDIT_DIEMOB_NUM,438,201,30,14,NULL},
{IDC_EDIT_REACH_MAP_COMMENT,528,108,140,60,NULL},
{IDC_EDIT_REACH_MAP_NAME,528,186,140,14,NULL},
{IDC_BUTTON_REACH_MAP,528,170,58,14,"Map(MID/SID)"},
{IDC_BUTTON_REACH_MAP_DEL,648,170,20,14,"DEL"},
{IDC_EDIT_REACH_PX,567,201,30,14,NULL},
{IDC_EDIT_REACH_PY,599,201,30,14,NULL},
{IDC_EDIT_REACH_RADIUS,567,217,30,14,NULL},
{IDC_EDIT_GUARD_MAP_COMMENT,528,244,140,60,NULL},
{IDC_EDIT_GUARD_MAP_NAME,528,322,140,14,NULL},
{IDC_BUTTON_GUARD_MAP,528,306,58,14,"Map(MID/SID)"},
{IDC_BUTTON_GUARD_MAP_DEL,648,306,20,14,"DEL"},
{IDC_EDIT_GUARD_PX,568,338,30,14,NULL},
{IDC_EDIT_GUARD_PY,600,338,30,14,NULL},
{IDC_EDIT_GUARD_RADIUS,568,354,30,14,NULL},
{IDC_EDIT_GUARD_TIME,580,370,30,14,NULL},
{IDC_STEP_MAP_MID_EDIT,438,229,30,14,NULL},
{IDC_STEP_MAP_SID_EDIT,469,229,30,14,NULL},
{IDC_STEP_MAP_EDIT_BUTTON,379,229,58,14,"Map(MID/SID)"},
{IDC_STATIC_MOVEMAP,376,220,146,73,"Move Map"},
{IDC_STEP_MAP_XPOS_EDIT,420,261,30,14,NULL},
{IDC_STEP_MAP_YPOS_EDIT,452,261,30,14,NULL},
{IDC_STEP_MAP_GATE_EDIT,420,277,30,14,NULL},
{IDC_EDIT_LEVEL,271,323,40,14,NULL},
{IDC_LIST_GIFT_QITEM,678,19,175,70,NULL},
{IDC_BUTTON_GIFT_QITEM_NEW,855,19,25,14,"ADD"},
{IDC_BUTTON_GIFT_QITEM_DEL,855,34,25,14,"DEL"},
{IDC_BUTTON_GIFT_QITEM_EDIT,855,50,25,14,"EDIT"},
{IDC_LIST_DEL_QITEM,678,118,175,70,NULL},
{IDC_BUTTON_DEL_QITEM_NEW,855,118,25,14,"ADD"},
{IDC_BUTTON_DEL_QITEM_DEL,855,134,25,14,"DEL"},
{IDC_LIST_REQ_QITEM,678,262,175,70,NULL},
{IDC_BUTTON_REQ_QITEM_NEW,855,262,25,14,"ADD"},
{IDC_BUTTON_REQ_QITEM_DEL,855,278,25,14,"DEL"},
{IDC_BUTTON_REQ_QITEM_EDIT,855,294,25,14,"EDIT"},
{IDC_EDIT_REQ_QITEM_COMMENT,677,223,198,36,NULL},
{IDC_BUTTON_STEP_OK,780,353,50,14,"Apply Step"}};const Label labels[]={{383,203,53,8,"Number of Mobs",false},
{532,203,28,8,"Pos(X/Y)",false},
{532,219,22,8,"Radius",false},
{532,340,28,8,"Pos(X/Y)",false},
{532,356,22,8,"Radius",false},
{531,373,46,8,"Time(Minutes)",false},
{384,264,28,8,"Pos(X/Y)",false},
{384,280,16,8,"Gate",false},
{234,325,18,8,"Level",false},
{230,20,14,8,"Title",false},
{230,36,16,8,"Desc",false}};Fields(page,fields,sizeof(fields)/sizeof(fields[0]));Labels(page,labels,sizeof(labels)/sizeof(labels[0]));::SetWindowTextA(page.toggle,"GS / Advanced");}
        Move(wnd,page.toggle,7,379,75,14);::ShowWindow(page.toggle,index==0?SW_HIDE:SW_SHOW);
        if(page.advanced&&index!=0){Move(wnd,::GetDlgItem(wnd->GetSafeHwnd(),IDC_BUTTON_EDITCOMPLATE),833,379,50,14);Move(wnd,::GetDlgItem(wnd->GetSafeHwnd(),IDC_BUTTON_EDITCANCEL),780,379,50,14);Move(wnd,::GetDlgItem(wnd->GetSafeHwnd(),index==1?IDC_BUTTON_NEXT:IDC_BUTTON_PREV),727,379,50,14);::ShowWindow(::GetDlgItem(wnd->GetSafeHwnd(),index==1?IDC_BUTTON_PREV:IDC_BUTTON_NEXT),SW_HIDE);if(index==2)Move(wnd,::GetDlgItem(wnd->GetSafeHwnd(),IDC_BUTTON_STEP_OK),780,353,50,14);}
        if(index!=0)::ShowWindow(::GetDlgItem(wnd->GetSafeHwnd(),index==1?IDC_BUTTON_PREV:IDC_BUTTON_NEXT),SW_HIDE);
        m_applying=false;wnd->Invalidate(FALSE);
    }
};
