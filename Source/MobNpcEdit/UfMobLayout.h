#pragma once
#include <map>
#include <vector>
#include <commctrl.h>

// UI-only coordinates from srcuf/EditorMobNpc/EditorMobNpc.rc.
// GS serializers, control IDs and page-local edit buffers are intentionally retained.
// Advanced restores GS controls without ever restoring captured editable text.
class CUfMobLayout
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
            ::PostMessage(m_host, WM_APP + 119, 0, 0);
        }
    }
    static LRESULT CALLBACK PageProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR data)
    {
        CUfMobLayout* self = reinterpret_cast<CUfMobLayout*>(data);
        if (msg == WM_COMMAND && LOWORD(wp) == IDC_MOB_UF_PAGE_ADVANCED && HIWORD(wp) == BN_CLICKED)
        {
            self->m_pages[hwnd].advanced = !self->m_pages[hwnd].advanced;
            self->RequestRefresh();
            return 0;
        }
        LRESULT result = DefSubclassProc(hwnd, msg, wp, lp);
        if (msg == WM_NCDESTROY) RemoveWindowSubclass(hwnd, PageProc, 119);
        else if (msg == WM_COMMAND || msg == WM_NOTIFY || (msg == WM_SHOWWINDOW && wp)) self->RequestRefresh();
        return result;
    }
    static LRESULT CALLBACK ControlProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR data)
    {
        CUfMobLayout* self = reinterpret_cast<CUfMobLayout*>(data);
        if (msg == WM_SHOWWINDOW && lp == 0 && !self->m_applying)
        {
            std::map<HWND, Page>::iterator page = self->m_pages.find(::GetParent(hwnd));
            if (page != self->m_pages.end())
                for (size_t i=0; i<page->second.controls.size(); ++i)
                    if (page->second.controls[i].hwnd == hwnd) page->second.controls[i].visible = wp != 0;
            self->RequestRefresh();
        }
        LRESULT result = DefSubclassProc(hwnd, msg, wp, lp);
        if (msg == WM_NCDESTROY) RemoveWindowSubclass(hwnd, ControlProc, 119);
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
        SetWindowSubclass(hwnd,PageProc,119,reinterpret_cast<DWORD_PTR>(this));
        for(size_t i=0;i<saved.controls.size();++i)
            SetWindowSubclass(saved.controls[i].hwnd,ControlProc,119,reinterpret_cast<DWORD_PTR>(this));
        saved.toggle=CreateWindowExA(0,"BUTTON","GS / Advanced",WS_CHILD|WS_VISIBLE|WS_TABSTOP,
            0,0,0,0,hwnd,reinterpret_cast<HMENU>(INT_PTR(IDC_MOB_UF_PAGE_ADVANCED)),AfxGetInstanceHandle(),NULL);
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
    CUfMobLayout():m_host(NULL),m_applying(false),m_pending(false){}
    ~CUfMobLayout()
    {
        for(std::map<HWND,Page>::iterator p=m_pages.begin();p!=m_pages.end();++p)
        {
            if(::IsWindow(p->first)) RemoveWindowSubclass(p->first,PageProc,119);
            for(size_t i=0;i<p->second.controls.size();++i)
                if(::IsWindow(p->second.controls[i].hwnd)) RemoveWindowSubclass(p->second.controls[i].hwnd,ControlProc,119);
        }
    }
    void Init(HWND host){m_host=host;}
        bool IsAdvanced(CPropertyPage* wnd){return wnd&&Capture(wnd).advanced;}
    void Toggle(int index,CPropertyPage* wnd){Page& page=Capture(wnd);page.advanced=!page.advanced;Apply(index,wnd);}
    void ShowAdvanced(int index,CPropertyPage* wnd){Capture(wnd).advanced=true;Apply(index,wnd);}
    void Apply(int index,CPropertyPage* wnd)
    {
        m_pending=false;if(!wnd||!::IsWindow(wnd->GetSafeHwnd()))return;
        Page& page=Capture(wnd);m_applying=true;
        CRect size(0,0,890,400);wnd->MapDialogRect(&size);wnd->SetWindowPos(NULL,0,0,size.Width(),size.Height(),SWP_NOZORDER|SWP_NOACTIVATE);
        for(size_t i=0;i<page.labels.size();++i)::ShowWindow(page.labels[i],SW_HIDE);
        if(page.advanced||index==3)
        {
            for(size_t i=0;i<page.controls.size();++i){const Control& c=page.controls[i];::MoveWindow(c.hwnd,c.original.left,c.original.top,c.original.Width(),c.original.Height(),TRUE);::ShowWindow(c.hwnd,c.visible?SW_SHOW:SW_HIDE);}
            ::SetWindowTextA(page.toggle,"UF Layout");
        }
        else if(index==0){const Field fields[]={{IDC_TREE_ITEM,7,7,876,386,NULL}};Fields(page,fields,sizeof(fields)/sizeof(fields[0]));}
        else if(index==1)
        {
            const Field fields[]={{IDC_BUTTON_OK,841,379,42,14,"Apply"},
{IDC_BUTTON_CANCEL,798,379,42,14,"Cancel"},
{IDC_BUTTON_PREV,754,379,42,14,"Back"},
{IDC_LIST_CROW_ATTACK,10,15,220,177,NULL},
{IDC_BUTTON_CROW_ATTACK_ADD,11,195,33,14,"ADD"},
{IDC_BUTTON_CROW_ATTACK_DEL,79,195,33,14,"Delete"},
{IDC_CHECK_IS_USE,247,32,28,10,"Use"},
{IDC_COMBO_ATTACK_RANGE_TYPE,316,48,82,100,NULL},
{IDC_EDIT_RANGE,315,64,40,14,NULL},
{IDC_EDIT_DAMAGE_MIN,315,81,40,14,NULL},
{IDC_EDIT_DAMAGE_MAX,358,81,40,14,NULL},
{IDC_EDIT_DELAY,315,97,40,14,NULL},
{IDC_EDIT_DEC_SP,315,113,40,14,NULL},
{IDC_EDIT_SKILL_MID,467,40,40,14,NULL},
{IDC_EDIT_SKILL_SID,509,40,40,14,NULL},
{IDC_EDIT_BLOW_LIFE,523,139,40,12,NULL},
{IDC_EDIT_BLOW_RATE,523,155,40,12,NULL},
{IDC_EDIT_BLOW_VALUE1,523,169,40,12,NULL},
{IDC_EDIT_BLOW_VALUE2,523,184,40,12,NULL},
{IDC_STATIC_BLOWVAR1,411,171,110,8,NULL},
{IDC_STATIC_BLOWVAR2,411,185,109,8,NULL},
{IDC_BUTTON_SELFBODYEFFECT,409,217,45,14,"SelfBody"},
{IDC_EDIT_SELFBODYEFFECT,455,217,125,14,NULL},
{IDC_BUTTON_TARGETBODYEFFECT,409,233,45,14,"TargetBody"},
{IDC_EDIT_TARGETBODYEFFECT,455,233,125,14,NULL},
{IDC_BUTTON_TARGETEFFECT,409,249,45,14,"Target"},
{IDC_EDIT_TARGETEFFECT,455,249,125,14,NULL},
{IDC_COMBO_ANI_ATTACKTYPE,593,38,174,100,NULL},
{IDC_COMBO_MAINTYPE,623,191,170,80,NULL},
{IDC_COMBO_SUBTYPE,623,207,170,80,NULL},
{IDC_EDIT_ANIBEGINKEY,655,223,45,14,NULL},
{IDC_EDIT_ANIENDKEY,702,223,45,14,NULL},
{IDC_EDIT_ANI_UNITKEY,655,239,45,14,NULL},
{IDC_LIST_ANIATTACKKEYS,655,288,138,64,NULL},
{IDC_EDIT_BLOW,439,121,125,14,NULL},
{IDC_BUTTON_BLOW,565,121,19,14,"SET"}};const Label labels[]={{245,83,62,8,"Damage(Low/High)",false},
{405,29,180,78,"Skill",true},
{237,21,574,346,"Attack Edit",true},
{405,110,180,91,"Abnormal Condition",true},
{411,123,17,8,"Type",false},
{405,205,180,63,"Effects",true},
{587,29,218,335,"Attack Animation",true},
{594,161,205,197,"Animation Info",true},
{598,193,16,8,"Main",false},
{598,209,13,8,"Sub",false},
{598,225,52,8,"Time(Start/End)",false},
{7,3,225,207,"GS Attack Sets (not UF patterns)",true},
{13,225,215,65,"GS attack vectors are selected here. Advanced retains diagnostics and the GS AttackTree. Unsupported UF pattern/skill-level buttons are not fabricated.",false}};
            Fields(page,fields,sizeof(fields)/sizeof(fields[0]));Labels(page,labels,sizeof(labels)/sizeof(labels[0]));::SetWindowTextA(page.toggle,"GS / Advanced");
        }
        else if(index==2)
        {
            const Field fields[]={{IDC_BUTTON_OK,841,379,42,14,"Apply"},
{IDC_BUTTON_CANCEL,798,379,42,14,"Cancel"},
{IDC_BUTTON_NEXT,754,379,42,14,"Next"},
{IDC_EDIT_MID,60,17,30,14,NULL},
{IDC_EDIT_SID,92,17,30,14,NULL},
{IDC_EDIT_CROWNAME,59,33,145,14,NULL},
{IDC_EDIT_NAME,59,49,145,14,NULL},
{IDC_OVERLAP_CHECK,20,207,66,10,"OverLap Attack"},
{IDC_EDIT_HP,231,17,65,14,NULL},
{IDC_EDIT_LEVEL,268,67,45,14,NULL},
{IDC_EDIT_GENTIME,268,147,45,14,NULL},
{IDC_EDIT_MP,231,33,65,14,NULL},
{IDC_EDIT_SP,231,49,65,14,NULL},
{IDC_EDIT_HP_INC,332,17,40,14,NULL},
{IDC_EDIT_MP_INC,332,33,40,14,NULL},
{IDC_EDIT_SP_INC,332,49,40,14,NULL},
{IDC_EDIT_DEFENSE,268,83,45,14,NULL},
{IDC_EDIT_AVOIDRATE,268,99,45,14,NULL},
{IDC_EDIT_HITRATE,268,115,45,14,NULL},
{IDC_EDIT_VIEWRANGE,268,131,45,14,NULL},
{IDC_EDIT_BONUSEXP,268,163,105,14,NULL},
{IDC_EDIT_FIRE,218,227,30,14,NULL},
{IDC_EDIT_ICE,249,227,30,14,NULL},
{IDC_EDIT_POISON,311,227,30,14,NULL},
{IDC_EDIT_ELECTRIC,280,227,30,14,NULL},
{IDC_EDIT_SPIRIT,342,227,30,14,NULL},
{IDC_EDIT_GATHER_TIME_LOW,270,264,40,14,NULL},
{IDC_EDIT_GATHER_TIME_HIGH,312,264,40,14,NULL},
{IDC_EDIT_GATHER_RATE,270,280,40,14,NULL},
{IDC_EDIT_GATHER_ANIM,270,297,100,80,NULL},
{IDC_EDIT_SKINFILE,436,17,125,14,NULL},
{IDC_BUTTON_SKINFILE,385,17,50,14,"SkinFile"},
{IDC_EDIT_TALKFILE,436,33,125,14,NULL},
{IDC_BUTTON_TALKFILE,385,33,50,14,"TalkFile"},
{IDC_EDIT_SALEFILE01,436,97,125,14,NULL},
{IDC_EDIT_SALEFILE02,436,113,125,14,NULL},
{IDC_EDIT_SALEFILE03,436,129,125,14,NULL},
{IDC_BUTTON_SALEFILE02,385,113,50,14,"CrowSale2"},
{IDC_BUTTON_SALEFILE01,385,97,50,14,"CrowSale1"},
{IDC_BUTTON_SALEFILE03,385,129,50,14,"CrowSale3"},
{IDC_EDIT_BIRTH_EFFECT,436,49,125,14,NULL},
{IDC_BUTTON_BIRTH_EFFECT,385,49,50,14,"BirthEffect"},
{IDC_EDIT_BODY_RAD,634,17,40,14,NULL},
{IDC_EDIT_WALKVELO,634,33,40,14,NULL},
{IDC_CHECK_IS_RUN,585,53,29,10,"Run"},
{IDC_EDIT_RUNVELO,634,65,40,14,NULL},
{IDC_EDIT_MOB_LINK_MID,438,223,35,14,NULL},
{IDC_EDIT_MOB_LINK_SID,475,223,35,14,NULL},
{IDC_EDIT_MOB_LINK_SCALE,417,239,60,14,NULL},
{IDC_EDIT_MOB_LINK_DELAY,417,255,60,14,NULL},
{IDC_EDIT_ITEMGENFILE,736,19,143,14,NULL},
{IDC_BUTTON_ITEMGENFILE,688,19,45,14,"GenItem"},
{IDC_EDIT_SPECIALITEMGENFILE,736,35,143,14,NULL},
{IDC_BUTTON_ITEMGENFILE2,688,35,45,14,"QGenItem"},
{IDC_EDIT_GEN_ITEM_MID,741,66,35,14,NULL},
{IDC_EDIT_GEN_ITEM_SID,778,66,35,14,NULL},
{IDC_EDIT_GEN_ITEM_RATE,720,99,60,14,NULL},
{IDC_EDIT_GEN_MONEY,720,128,60,14,NULL},
{IDC_EDIT_GEN_MONEY_RATE,720,144,60,14,NULL},
{IDC_CHECK_TARSHORT,20,218,87,10,"Short Reaction Target"},
{IDC_CHECK_CD,20,229,49,10,"CD Certify"},
{IDC_CHECK_INVISIBLE,20,240,42,10,"Invisible"},
{IDC_CHECK_RECVISIBLE,20,251,65,10,"Detect Invisible"},
{IDC_CHECK_BARRIER,20,262,44,10,"Obstacle"},
{IDC_CHECK_POSHOLD,20,273,57,10,"Hold Position"},
{IDC_CHECK_DIRHOLD,20,284,60,10,"Hold Direction"},
{IDC_CHECK_KNOCK,20,295,51,10,"Gen Notice"},
{IDC_CHECK_BOSS,20,306,46,10,"Boss Mob"},
{IDC_CHECK_IGNORE_SHOCK,20,328,58,10,"Ignore Shock"},
{IDC_CHECK_AUTODROPOUT,585,85,59,10,"Auto Dropout"},
{IDC_EDIT_AUTODROPOUT,633,97,40,14,NULL},
{IDC_EDIT_FALLING_EFFECT,436,65,125,14,NULL},
{IDC_EDIT_BLOW_EFFECT,436,81,125,14,NULL},
{IDC_CHECK_NO_FALL_AFTER,585,121,79,10,"AfterDeath Nobody"},
{IDC_BUTTON_FALLING_EFFECT,385,65,50,14,"DeathEffect"},
{IDC_BUTTON_BLOW_EFFECT,385,81,50,14,"Blow Effect"},
{IDC_EDIT_BONUSCP,268,179,105,14,NULL},
{IDC_CHECK_MOB_LINK,603,259,37,10,"Enable"},
{IDC_HIDENAMING_CHECK,119,207,50,10,"Hide Name"},
{IDC_EDIT_TRIBE,59,69,118,14,NULL},
{IDC_BUTTON_TRIBE,179,69,25,14,"SET"},
{IDC_EDIT_CROW,59,84,118,14,NULL},
{IDC_BUTTON_CROW,179,84,25,14,"SET"},
{IDC_EDIT_BRIGHT,59,99,118,14,NULL},
{IDC_BUTTON_BRIGHT,179,99,25,14,"SET"},
{IDC_EDIT_PET_TYPE,59,114,118,14,NULL},
{IDC_BUTTON_PET_TYPE,179,114,25,14,"SET"},
{IDC_EDIT_SUMMON_TYPE,59,129,118,14,NULL},
{IDC_BUTTON_SUMMON_TYPE,179,129,25,14,"SET"},
{IDC_EDIT_NPC_TYPE,59,144,118,14,NULL},
{IDC_BUTTON_NPC_TYPE,179,144,25,14,"SET"}};const Label labels[]={{12,19,43,8,"ID(Main/Sub)",false},
{12,35,38,8,"Crow Name",false},
{209,3,170,246,"Stats",true},
{7,3,200,346,"Settings",true},
{216,19,10,8,"HP",false},
{216,35,10,8,"MP",false},
{216,51,9,8,"SP",false},
{302,19,26,8,"HP Rec.",false},
{302,35,27,8,"MP Rec.",false},
{302,51,26,8,"SP Rec.",false},
{216,101,34,8,"AvoidRate",false},
{216,133,36,8,"ViewRange",false},
{216,165,32,8,"BonusExp",false},
{214,215,161,30,"Resistance(Fire/Ice/Electric/Poison/Spirit)",true},
{12,86,34,8,"CrowType",false},
{12,116,28,8,"PetType",false},
{209,251,170,64,"Gathering(Material)",true},
{216,266,50,8,"Time(Low/High)",false},
{382,3,295,191,"Etc",true},
{585,19,38,8,"BodyRadius",false},
{585,35,36,8,"WalkSpeed",false},
{585,67,34,8,"RunSpeed",false},
{382,210,262,64,"MobLink",true},
{387,241,18,8,"Scale",false},
{387,257,19,8,"Delay",false},
{680,3,203,210,"Gen",true},
{685,56,165,60,"GenerateItem",true},
{692,101,16,8,"Rate",false},
{692,130,18,8,"Value",false},
{692,146,16,8,"Rate",false},
{685,116,165,46,"GenerateMoney",true},
{13,196,190,149,"Flags",true},
{585,99,44,8,"Dropout Time",false},
{12,131,44,8,"SummonType",false},
{12,146,32,8,"NPC Type",false},
{685,215,194,110,"GS / Advanced retains scaling, movement, barrier shape, monster AI, penalty/resistance flags, interaction range and all original GS fields. UF-only money-luck/NPC exchange options are not fabricated.",false}};
            Fields(page,fields,sizeof(fields)/sizeof(fields[0]));Labels(page,labels,sizeof(labels)/sizeof(labels[0]));::SetWindowTextA(page.toggle,"GS / Advanced");
        }
        Move(wnd,page.toggle,7,379,75,14);::ShowWindow(page.toggle,index==1||index==2?SW_SHOW:SW_HIDE);
        if(index==1||index==2)
        {
            const int ids[]={IDC_BUTTON_OK,IDC_BUTTON_CANCEL,index==1?IDC_BUTTON_PREV:IDC_BUTTON_NEXT};const int xs[]={841,798,754};
            for(int i=0;i<3;++i){HWND child=::GetDlgItem(wnd->GetSafeHwnd(),ids[i]);Move(wnd,child,xs[i],379,42,14);}
            ::ShowWindow(::GetDlgItem(wnd->GetSafeHwnd(),index==1?IDC_BUTTON_NEXT:IDC_BUTTON_PREV),SW_HIDE);
        }
        m_applying=false;wnd->Invalidate(FALSE);
    }
};