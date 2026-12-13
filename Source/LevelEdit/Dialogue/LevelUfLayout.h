#pragma once
#include <map>
#include <vector>
#include <commctrl.h>

// UI-only adapter: GS pages and their data/command handlers remain unchanged.
// Coordinates below are dialog units from srcuf/EditorLevel/EditorLevel.rc.
class CLevelUfLayout
{
    struct Field { int id, x, y, w, h; const char* text; };
    struct Control { HWND hwnd; CRect rect; CString text; CString ufText; bool captionSet; bool visible; bool label; };
    struct Page { CPropertyPage* wnd; std::vector<Control> controls; };
    std::map<HWND, Page> m_pages;
    HWND m_host;
    bool m_applying;
    bool m_uf;
    enum { RefreshMessage = WM_APP + 117 };

    static LRESULT CALLBACK PageProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
                                    UINT_PTR id, DWORD_PTR data)
    {
        CLevelUfLayout* self = reinterpret_cast<CLevelUfLayout*>(data);
        if (msg == WM_COMMAND && (LOWORD(wp) == 6102 || LOWORD(wp) == 6103))
        {
            PostMessage(self->m_host, WM_COMMAND, wp, lp);
            return 0;
        }
        LRESULT result = DefSubclassProc(hwnd, msg, wp, lp);
        if (msg == WM_NCDESTROY) RemoveWindowSubclass(hwnd, PageProc, id);
        else if (!self->m_applying && (msg == WM_COMMAND || msg == WM_NOTIFY ||
                                      (msg == WM_SHOWWINDOW && wp)))
            PostMessage(self->m_host, RefreshMessage, 0, 0);
        return result;
    }
    static LRESULT CALLBACK ControlProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
                                       UINT_PTR id, DWORD_PTR data)
    {
        CLevelUfLayout* self = reinterpret_cast<CLevelUfLayout*>(data);
        if (msg == WM_SHOWWINDOW && !self->m_applying)
        {
            std::map<HWND, Page>::iterator page = self->m_pages.find(::GetParent(hwnd));
            if (page != self->m_pages.end())
                for (size_t i = 0; i < page->second.controls.size(); ++i)
                    if (page->second.controls[i].hwnd == hwnd)
                        page->second.controls[i].visible = wp != 0;
            PostMessage(self->m_host, RefreshMessage, 0, 0);
        }
        LRESULT result = DefSubclassProc(hwnd, msg, wp, lp);
        if (msg == WM_NCDESTROY) RemoveWindowSubclass(hwnd, ControlProc, id);
        return result;
    }
    Page& Capture(CPropertyPage* wnd)
    {
        HWND hwnd = wnd->GetSafeHwnd();
        std::map<HWND, Page>::iterator found = m_pages.find(hwnd);
        if (found != m_pages.end()) return found->second;
        Page page;
        page.wnd = wnd;
        for (HWND child = ::GetWindow(hwnd, GW_CHILD); child; child = ::GetWindow(child, GW_HWNDNEXT))
        {
            Control control;
            control.hwnd = child;
            ::GetWindowRect(child, &control.rect);
            wnd->ScreenToClient(&control.rect);
            CWnd::FromHandle(child)->GetWindowText(control.text);
            control.visible = (::GetWindowLongPtr(child, GWL_STYLE) & WS_VISIBLE) != 0;
            control.label = false;
            control.captionSet = false;
            page.controls.push_back(control);
        }
        Page& saved = m_pages.insert(std::make_pair(hwnd, page)).first->second;
        SetWindowSubclass(hwnd, PageProc, 1, reinterpret_cast<DWORD_PTR>(this));
        for (size_t i = 0; i < saved.controls.size(); ++i)
            SetWindowSubclass(saved.controls[i].hwnd, ControlProc, 1, reinterpret_cast<DWORD_PTR>(this));
        return saved;
    }
    bool Visible(Page& page, int id)
    {
        for (size_t i = 0; i < page.controls.size(); ++i)
            if (::GetDlgCtrlID(page.controls[i].hwnd) == id) return page.controls[i].visible;
        return false;
    }
    void Place(Page& page, const Field* fields, size_t count)
    {
        for (size_t i = 0; i < page.controls.size(); ++i)
        {
            Control& control = page.controls[i];
            const int id = ::GetDlgCtrlID(control.hwnd);
            const Field* field = NULL;
            for (size_t j = 0; j < count; ++j) if (fields[j].id == id) { field = fields + j; break; }
            if (!field) { ::ShowWindow(control.hwnd, SW_HIDE); continue; }
            CRect rect(field->x, field->y, field->x + field->w, field->y + field->h);
            page.wnd->MapDialogRect(&rect);
            ::MoveWindow(control.hwnd, rect.left, rect.top, rect.Width(), rect.Height(), TRUE);
            if (field->text)
            {
                CString current;
                CWnd::FromHandle(control.hwnd)->GetWindowText(current);
                // A GS handler may update a button caption while the UF view is
                // active. Preserve that newer caption rather than initial text.
                if (!control.captionSet || current != control.ufText) control.text = current;
                control.ufText = field->text;
                control.captionSet = true;
                ::SetWindowTextA(control.hwnd, field->text);
            }
            ::ShowWindow(control.hwnd, control.visible ? SW_SHOW : SW_HIDE);
        }
    }
    void Labels(Page& page, const Field* fields, size_t count)
    {
        for (size_t i = 0; i < count; ++i)
        {
            const Field& field = fields[i];
            HWND hwnd = ::GetDlgItem(page.wnd->GetSafeHwnd(), field.id);
            if (!hwnd)
            {
                hwnd = CreateWindowExA(0, "STATIC", field.text, WS_CHILD | WS_VISIBLE,
                    0, 0, 0, 0, page.wnd->GetSafeHwnd(), reinterpret_cast<HMENU>(INT_PTR(field.id)),
                    AfxGetInstanceHandle(), NULL);
                ::SendMessage(hwnd, WM_SETFONT, (WPARAM)page.wnd->GetFont()->GetSafeHandle(), TRUE);
                Control c; c.hwnd = hwnd; c.visible = true; c.label = true; c.captionSet = false;
                page.controls.push_back(c);
            }
            CRect rect(field.x, field.y, field.x + field.w, field.y + field.h);
            page.wnd->MapDialogRect(&rect);
            ::SetWindowTextA(hwnd, field.text);
            ::MoveWindow(hwnd, rect.left, rect.top, rect.Width(), rect.Height(), TRUE);
            ::ShowWindow(hwnd, SW_SHOW);
        }
    }
    void Actions(Page& page, bool list)
    {
        const Field actions[] = {{6102,218,365,30,12,"Save"},
            {6103,list ? 236 : 250,365,list ? 50 : 30,12,"Close"}};
        for (size_t i = list ? 1 : 0; i < 2; ++i)
        {
            const Field& field = actions[i];
            HWND hwnd = ::GetDlgItem(page.wnd->GetSafeHwnd(), field.id);
            if (!hwnd)
            {
                hwnd = CreateWindowExA(0, "BUTTON", field.text, WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                    0, 0, 0, 0, page.wnd->GetSafeHwnd(), reinterpret_cast<HMENU>(INT_PTR(field.id)),
                    AfxGetInstanceHandle(), NULL);
                ::SendMessage(hwnd, WM_SETFONT, (WPARAM)page.wnd->GetFont()->GetSafeHandle(), TRUE);
                Control c; c.hwnd = hwnd; c.visible = true; c.label = true; c.captionSet = false;
                page.controls.push_back(c);
            }
            CRect rect(field.x,field.y,field.x+field.w,field.y+field.h);
            page.wnd->MapDialogRect(&rect);
            ::MoveWindow(hwnd,rect.left,rect.top,rect.Width(),rect.Height(),TRUE);
            ::ShowWindow(hwnd,SW_SHOW);
        }
    }
public:
    CLevelUfLayout() : m_host(NULL), m_applying(false), m_uf(true) {}
    void Init(HWND host) { m_host = host; }
    void SetUf(bool uf) { m_uf = uf; }
    void Restore(CPropertyPage* wnd)
    {
        if (!wnd || !::IsWindow(wnd->GetSafeHwnd())) return;
        Page& page = Capture(wnd);
        m_applying = true;
        for (size_t i = 0; i < page.controls.size(); ++i)
        {
            Control& c = page.controls[i];
            if (c.label) { ::ShowWindow(c.hwnd, SW_HIDE); continue; }
            ::MoveWindow(c.hwnd, c.rect.left, c.rect.top, c.rect.Width(), c.rect.Height(), TRUE);
            if (c.captionSet)
            {
                CString current;
                CWnd::FromHandle(c.hwnd)->GetWindowText(current);
                // Restore only text this adapter replaced. Never restore edit,
                // combo, search, or other data controls from the initial capture.
                if (current == c.ufText) CWnd::FromHandle(c.hwnd)->SetWindowText(c.text);
                c.captionSet = false;
            }
            ::ShowWindow(c.hwnd, c.visible ? SW_SHOW : SW_HIDE);
        }
        m_applying = false;
    }
    int Apply(int index, CPropertyPage* wnd)
    {
        if (!wnd || !::IsWindow(wnd->GetSafeHwnd())) return 390;
        Page& page = Capture(wnd);
        m_applying = true;
#define UF_APPLY(a) Place(page, a, sizeof(a) / sizeof(a[0]))
#define UF_LABELS(a) Labels(page, a, sizeof(a) / sizeof(a[0]))
        // Keep internal GS selectors/schedule pages intact, including unsaved edits.
        if (!m_uf || (index != 0 && index != 1 && index != 3 && index != 5 && index != 9 && index != 11 && index != 12))
        {
            m_applying = false;
            Restore(wnd);
            CRect size(0, 0, 286, 530);
            wnd->MapDialogRect(&size);
            wnd->MoveWindow(0, 0, size.Width(), size.Height(), TRUE);
            return 530;
        }
        if (index == 0)
        {
            const Field fields[] = {
                {IDC_BUTTON_WLDFILENAME,5,14,50,12,"WLD File"},
                {IDC_EDIT_WLDFILENAME,60,14,155,12,NULL},
                {IDC_BUTTON_FILENAME,5,28,50,12,"Lev FileName"},
                {IDC_EDIT_FILENAME,60,28,155,12,NULL},
                {IDC_BUTTON_CREATETREE,5,45,50,12,"Build Quad"},
                {IDC_COMBO_DIV,60,45,155,100,NULL}};
            const Field labels[] = {{6200,5,1,100,8,"Basic Data"}};
            UF_APPLY(fields); UF_LABELS(labels);
        }
        else if (index == 5)
        {
            const Field fields[] = {
                {IDC_BUTTON_LEVEL,5,14,60,12,"Req Level"}, {IDC_COMBO_LEVEL,67,14,35,50,NULL},
                {IDC_EDIT_LEVEL,105,14,35,12,NULL}, {IDC_EDIT_LEVEL2,142,14,35,12,NULL},
                {IDC_BUTTON_ITEM,5,28,60,12,"Req Item"}, {IDC_EDIT_ITEM_MID,67,28,30,12,NULL},
                {IDC_EDIT_ITEM_SID,98,28,30,12,NULL}, {IDC_EDIT_ITEM_NAME,129,28,130,12,NULL},
                {IDC_BUTTON_RESET_ITEM,260,28,15,12,"X"},
                {IDC_BUTTON_SKILL,5,42,60,12,"Req Skill"}, {IDC_EDIT_SKILL_MID,67,42,30,12,NULL},
                {IDC_EDIT_SKILL_SID,98,42,30,12,NULL}, {IDC_EDIT_SKILL_NAME,129,42,130,12,NULL},
                {IDC_BUTTON_RESET_SKILL,260,42,15,12,"X"},
                {IDC_BUTTON_COM_QUEST,5,56,60,12,"Req ComQuest"}, {IDC_EDIT_COMQUEST,67,56,192,12,NULL},
                {IDC_BUTTON_RESET_QUEST_COM,260,56,15,12,"X"},
                {IDC_BUTTON_ACT_QUEST,5,70,60,12,"Req ActQuest"}, {IDC_EDIT_PROCQUEST,67,70,192,12,NULL},
                {IDC_BUTTON_RESET_QUEST_PROC,260,70,15,12,"X"},
                {IDC_BUTTON_LIVING,5,84,60,12,"Req LifePoint"}, {IDC_COMBO_LIVING,67,84,35,80,NULL},
                {IDC_EDIT_LIVING,105,84,35,12,NULL},
                {IDC_BUTTON_BRIGHT,5,98,59,12,"Req BrightPoint"}, {IDC_COMBO_BRIGHT,67,98,35,80,NULL},
                {IDC_EDIT_BRIGHT,105,98,35,12,NULL}, {IDC_CHECK_PARTY_AGREE,8,148,61,10,"Party Member"},
                {IDC_BUTTON_SAVE_SET,185,365,30,12,"Apply"}};
            const Field labels[] = {{6200,5,1,100,8,"Map Condition"}};
            UF_APPLY(fields); UF_LABELS(labels);
        }
        else if (index == 1)
        {
            if (!Visible(page, IDC_BUTTON_ADD))
            {
                const Field fields[] = {
                    {IDC_LIST_MOBSET,0,26,286,321,NULL}, {IDC_LIST_MOBSELECT,0,26,286,321,NULL},
                    {IDC_BUTTON_CREATE,0,348,25,12,"New"}, {IDC_BUTTON_MODIFY,26,348,25,12,"Edit"},
                    {IDC_BUTTON_DEL,52,348,30,12,"Delete"},
                    {IDC_BUTTON_CROW_COPY,82,348,25,12,"Copy"},
                    {IDC_BUTTON_CROW_PASTE,108,365,40,12,"Paste New"},
                    {IDC_EDIT_COPY_MOBNAME,1,365,105,12,NULL},
                    {IDC_BUTTON_TEST,0,10,40,13,"Play"}, {IDC_BUTTON_STOP,40,10,40,13,"Stop"},
                    {IDC_COMBO_CROW_SEARCH_MODE,82,10,49,80,NULL},
                    {IDC_EDIT_CROW_SEARCH,133,10,82,13,NULL},
                    {IDC_COMBO_CROW_SEARCH_CATEGORY,217,10,51,80,NULL},
                    {IDC_BUTTON_CROW_SEARCH_RESET,270,10,16,13,"X"}};
                const Field labels[] = {{6200,5,1,100,8,"Crow List"}};
                UF_APPLY(fields); UF_LABELS(labels);
            }
            else
            {
                const Field fields[] = {
                    {IDC_BUTTON_NAME,3,10,44,12,"Name"}, {IDC_EDIT_MOBNAME,50,10,230,12,NULL},
                    {IDC_BUTTON_CROWID,1,24,47,12,"Crow"}, {IDC_EDIT_MID,50,24,30,12,NULL},
                    {IDC_EDIT_SID,81,24,30,12,NULL},
                    {IDC_BUTTON_REGEN,6,46,36,12,"GenTime"}, {IDC_EDIT_REGEN_MIN,45,46,50,12,NULL},
                    {IDC_EDIT_REGEN_MAX,45,61,50,12,NULL},
                    {IDC_EDIT_REGEN_TIME1,45,75,25,12,NULL}, {IDC_EDIT_REGEN_TIME2,71,75,24,12,NULL},
                    {IDC_WEEK_CHECK1,100,45,55,10,"Sunday"}, {IDC_WEEK_CHECK2,100,56,55,10,"Monday"},
                    {IDC_WEEK_CHECK3,100,67,55,10,"Tuesday"}, {IDC_WEEK_CHECK4,100,78,60,10,"Wednesday"},
                    {IDC_WEEK_CHECK5,160,45,55,10,"Thursday"}, {IDC_WEEK_CHECK6,160,56,55,10,"Friday"},
                    {IDC_WEEK_CHECK7,160,67,55,10,"Saturday"},
                    {IDC_CHECK_RENDGENPOS,5,100,75,10,"Random Genpos"},
                    {IDC_EDIT_RENDGENPOS_NUM,139,98,40,12,NULL}, {IDC_EDIT_RENDGENPOS_DIST,180,98,40,12,NULL},
                    {IDC_SPIN_RENDGENPOS_NUM,221,98,11,12,NULL}, {IDC_SPIN_RENDGENPOS_DIST,233,98,11,12,NULL},
                    {IDC_CHECK_LEADER,5,123,65,10,"Group Leader"}, {IDC_EDIT_GROUPNAME,122,121,153,12,NULL},
                    {IDC_BUTTON_BUS_LOCATION,3,147,47,12,"Bus Location"}, {IDC_EDIT_BUS_LOCATION,51,147,135,12,NULL},
                    {IDC_BUTTON_GATEID_PC_REGEN,192,137,85,10,"Revive Gate"}, {IDC_EDIT_GATEID_PC_REGEN,236,147,40,12,NULL},
                    {IDC_BUTTON_SCHEDULE,3,171,277,14,"Schedule Management"},
                    {IDC_CHECK_UF_ENDTIME,5,329,68,10,"Use EndTime"},
                    {IDC_STATIC_UF_ENDHOUR,75,330,31,8,"End Hour"}, {IDC_EDIT_UF_ENDHOUR,108,327,40,12,NULL},
                    {IDC_STATIC_UF_ENDMINUTE,153,330,38,8,"End Minute"}, {IDC_EDIT_UF_ENDMINUTE,194,327,40,12,NULL},
                    {IDC_STATIC_UF_ENDNOTE,5,344,275,12,"Server time. Untouched: disappear. Attacked: stay until killed."},
                    {IDC_BUTTON_ADD,0,365,80,12,"Register / Apply"}};
                const Field labels[] = {{6200,5,1,100,8,"Edit Crow"},
                    {6205,5,190,275,18,"New Crow: click the map floor, then Register."}, {6201,6,63,35,8,"Gen Max"},
                    {6202,3,77,41,8,"Spawn Time"}, {6203,78,100,60,8,"Num / Distance"}, {6204,78,123,42,8,"Group Name"}};
                UF_APPLY(fields); UF_LABELS(labels);
            }
        }
        else if (index == 9 || index == 11 || index == 3)
        {
            if (!Visible(page, IDC_BUTTON_ADD))
            {
                const int list = index == 9 ? IDC_LIST_EFFECT : index == 11 ? IDC_LIST_LANDMARK : IDC_LIST_GATE;
                const Field fields[] = {{list,0,12,286,350,NULL},
                    {IDC_BUTTON_NEW,0,365,25,12,"New"}, {IDC_BUTTON_EDIT,26,365,25,12,"Edit"},
                    {IDC_BUTTON_DEL,52,365,30,12,"Delete"}};
                const Field labels[] = {{6200,5,1,140,8,index == 9 ? "Effect List" : index == 11 ? "Land Mark List" : "Gate List"}};
                UF_APPLY(fields); UF_LABELS(labels);
            }
            else if (index == 9)
            {
                const Field fields[] = {{IDC_EDIT_NAME,50,13,230,12,NULL},
                    {IDC_EDIT_FINDSTR,50,27,171,12,NULL}, {IDC_BUTTON_SEARCH,221,27,59,13,"Effect File"},
                    {IDC_BUTTON_ADD,0,365,80,12,"Register New"}, {IDC_BUTTON_EFFAPPLY,185,365,30,12,"Apply"}};
                const Field labels[] = {{6200,5,1,100,8,"Edit Effect"}, {6201,3,15,44,8,"Effect Name"}, {6202,3,29,44,8,"Effect File"}};
                UF_APPLY(fields); UF_LABELS(labels);
            }
            else if (index == 11)
            {
                const Field fields[] = {{IDC_EDIT_NAME,50,13,171,12,NULL}, {IDC_EDIT_NAME_INDEX,222,13,58,12,NULL},
                    {IDC_EDIT_NAME_GAMEINTEXT,50,27,171,12,NULL}, {IDC_BUTTON_NAME_CONVERT,222,27,58,12,"Convert"},
                    {IDC_BUTTON_COLOR,50,41,230,14,"Color"},
                    {IDC_BUTTON_ADD,0,365,80,12,"Register New"}, {IDC_BUTTON_APPLY,185,365,30,12,"Apply"}};
                const Field labels[] = {{6200,5,1,100,8,"Edit LandMark"}, {6201,3,15,44,8,"LandMark"}, {6202,3,29,44,8,"Game Text"}};
                UF_APPLY(fields); UF_LABELS(labels);
            }
            else
            {
                const Field fields[] = {{IDC_EDIT_NAME,86,13,135,12,NULL},
                    {IDC_EDIT_GATEID2,55,13,30,12,NULL},
                    {IDC_CHECK_IN,55,48,83,10,"Gate IN"}, {IDC_CHECK_OUT,55,60,75,10,"Gate OUT"},
                    {IDC_STATIC_CREATEPOS,3,83,41,8,"Gen Interval"}, {IDC_EDIT_GEN_DX,55,81,30,12,NULL}, {IDC_EDIT_GEN_DY,86,81,30,12,NULL},
                    // GS stores an expandable destination list, not UF's fixed
                    // eight-row inline target grid. Keep its existing editor.
                    {IDC_GATETO_LIST,3,110,277,113,NULL},
                    {IDC_STATIC_MAPID,3,231,44,8,"To Map ID"}, {IDC_EDIT_MID,50,229,60,12,NULL}, {IDC_EDIT_SID,112,229,60,12,NULL},
                    {IDC_STATIC_GATEID,3,247,44,8,"To Gate ID"}, {IDC_EDIT_TOGATEID,50,245,122,12,NULL},
                    {IDC_EDIT_XML_NAME_INDEX,50,261,60,12,NULL}, {IDC_EDIT_XML_NAME_KEY,50,277,230,12,NULL},
                    {IDC_STATIC_GATEEFF,3,298,44,8,"Effect"}, {IDC_EDIT_GATEEFF,50,296,171,12,NULL},
                    {IDC_BUTTON_GATEEFF,222,296,28,12,"File"}, {IDC_BUTTON_GATEEFF_CLEAR,251,296,29,12,"Clear"},
                    {IDC_BUTTON_ADD_GATE,3,316,50,12,"Add Target"}, {IDC_BUTTON_DELETE_GATE,54,316,60,12,"Delete Target"},
                    {IDC_BUTTON_ADD,0,365,80,12,"Register New"}, {IDC_BUTTON_APPLY,185,365,30,12,"Apply"}};
                const Field labels[] = {{6200,5,1,100,8,"Edit Gate"}, {6201,3,15,46,8,"Gate ID/Name"},
                    {6202,3,263,44,8,"Name Index"}, {6203,3,279,44,8,"Name Key"},
                    {6204,3,96,277,10,"GS destination list / selected target"}};
                UF_APPLY(fields); UF_LABELS(labels);
            }
        }
        else if (index == 12)
        {
            const Field fields[] = {
                {IDC_CHECK_MOBCHASE,3,11,100,10,"Mob Chase"}, {IDC_CHECK_LIMITTIME,3,27,60,10,"Limit Time"},
                {IDC_EDIT_LIMITTIME1,109,27,40,12,NULL}, {IDC_EDIT_LIMITTIME2,217,27,40,12,NULL},
                {IDC_CHECK_CONCAM,3,51,60,10,"Control Cam"}, {IDC_BUTTON_CONCAM,3,65,50,12,"Capture Cam"},
                {IDC_EDIT_CONCAM5,104,53,40,12,NULL}, {IDC_EDIT_CONCAM6,104,67,40,12,NULL}, {IDC_EDIT_CONCAM7,104,81,40,12,NULL},
                {IDC_EDIT_CONCAM4,202,53,40,12,NULL}, {IDC_EDIT_CONCAM3,243,53,40,12,NULL},
                {IDC_EDIT_CONCAM2,202,67,40,12,NULL}, {IDC_EDIT_CONCAM1,243,67,40,12,NULL},
                {IDC_EDIT_CONCAM9,202,81,40,12,NULL}, {IDC_EDIT_CONCAM8,243,81,40,12,NULL},
                {IDC_CHECK_LANDEFF,3,104,60,10,"Effect"}, {IDC_LIST_LANDEFF,0,117,286,100,NULL},
                {IDC_COMBO_LANDEFF,45,245,180,90,NULL}, {IDC_EDIT_LANDEFF,45,260,50,12,NULL},
                {IDC_BUTTON_LANDEFF1,228,260,50,12,"Add"}, {IDC_BUTTON_LANDEFF2,228,275,50,12,"Delete"},
                {IDC_BUTTON_CONFIRM,185,365,30,12,"Apply"}};
            const Field labels[] = {{6200,3,1,100,8,"Etc Function"}, {6201,67,29,40,8,"Limit Minute"},
                {6202,155,29,60,8,"Tell Term Minute"}, {6203,66,55,36,8,"CamPos-X"}, {6204,66,69,36,8,"CamPos-Y"},
                {6205,66,83,36,8,"CamPos-Z"}, {6206,148,55,52,8,"Left / Right"}, {6207,148,69,52,8,"Down / Up"},
                {6208,148,83,52,8,"Near / Far"}, {6209,10,247,30,8,"Type"}, {6210,10,262,30,8,"Value"}};
            UF_APPLY(fields); UF_LABELS(labels);
        }
#undef UF_APPLY
#undef UF_LABELS
        const bool list = (index == 1 || index == 3 || index == 9 || index == 11) && !Visible(page, IDC_BUTTON_ADD);
        Actions(page, list);
        CRect size(0, 0, 286, 390);
        wnd->MapDialogRect(&size);
        wnd->MoveWindow(0, 0, size.Width(), size.Height(), TRUE);
        m_applying = false;
        return 390;
    }
};
