#pragma once
#include <afxcmn.h>
#include <afxwin.h>
#include "Resource.h"
#ifndef GS_UF_LAYOUT_QA
#include "../RanLogic/Skill/GLSkill.h"
#endif

namespace GSUfSkillUI
{
    // Shared by the real Search handler and data-free fixtures.
    inline bool SearchMatches(int type, CString query, const CString& id, const CString& name, const CString& key)
    {
        query.Trim(); query.MakeLower();
        CString searchable;
        switch(type) { case 1:searchable=name;break;case 2:searchable=key;break;case 3:searchable=id;break;default:searchable=id+" "+name+" "+key;break; }
        searchable.MakeLower();
        return query.IsEmpty() || searchable.Find(query)>=0;
    }
    struct Utility { int id,x,y,w,h; };
    inline const Utility* Utilities(size_t& count)
    {
        static const Utility fields[]={
            {IDC_BUTTON_UPDATE_SYNC,7,435,55,14},{IDC_BUTTON_RELOAD_STRTBL,64,435,68,14},{IDC_BUTTON_STRTBL_SYNC,134,435,58,14},
            {IDC_BTN_EXCEL_STRTBL_EXPORT,194,435,64,14},{IDC_BTN_EXCEL_STRTBL_IMPORT,260,435,64,14},{IDC_BUTTON_XMLCONVERT,326,435,52,14},
            {IDC_ICON_PASER,380,435,55,14},{IDC_BUTTON_EXCEL_EXPORT,437,435,58,14},
            {IDC_CHECK_EXEXCEL_LV_1,505,437,17,10},{IDC_CHECK_EXEXCEL_LV_2,524,437,17,10},{IDC_CHECK_EXEXCEL_LV_3,543,437,17,10},
            {IDC_CHECK_EXEXCEL_LV_4,562,437,17,10},{IDC_CHECK_EXEXCEL_LV_5,581,437,17,10},{IDC_CHECK_EXEXCEL_LV_6,600,437,17,10},
            {IDC_CHECK_EXEXCEL_LV_7,619,437,17,10},{IDC_CHECK_EXEXCEL_LV_8,638,437,17,10},{IDC_CHECK_EXEXCEL_LV_9,657,437,17,10},
            {ID_MENUITEM_NEW,7,453,65,14},{IDC_SKILL_UF_PREVIEW,76,453,65,14}
        };
        count=sizeof(fields)/sizeof(fields[0]); return fields;
    }
    inline void ShowUtilities(CDialog* wnd,bool show)
    {
        size_t count=0; const Utility* fields=Utilities(count);
        for(size_t i=0;i<count;++i)
        {
            CWnd* control=wnd->GetDlgItem(fields[i].id); if(!control) continue;
            CRect rect(fields[i].x,fields[i].y,fields[i].x+fields[i].w,fields[i].y+fields[i].h);
            wnd->MapDialogRect(&rect); control->MoveWindow(rect); control->ShowWindow(show?SW_SHOW:SW_HIDE);
        }
    }
    inline void InitMain(CDialog* wnd)
    {
        ::SetPropA(wnd->GetSafeHwnd(),"GS_SKILL_ADVANCED",reinterpret_cast<HANDLE>(INT_PTR(0)));
        ShowUtilities(wnd,false);
    }
    inline void ToggleMain(CDialog* wnd)
    {
        const bool show=::GetPropA(wnd->GetSafeHwnd(),"GS_SKILL_ADVANCED")==NULL;
        ::SetPropA(wnd->GetSafeHwnd(),"GS_SKILL_ADVANCED",reinterpret_cast<HANDLE>(INT_PTR(show?1:0)));
        CRect rect; wnd->GetWindowRect(&rect); CRect extra(0,0,0,28); wnd->MapDialogRect(&extra);
        rect.bottom+=show?extra.Height():-extra.Height();
        // Keep the expanded utility footer on the current monitor whenever possible.
        MONITORINFO monitor={sizeof(MONITORINFO)};
        if(GetMonitorInfo(MonitorFromWindow(wnd->GetSafeHwnd(),MONITOR_DEFAULTTONEAREST),&monitor))
        {
            if(rect.bottom>monitor.rcWork.bottom) rect.OffsetRect(0,monitor.rcWork.bottom-rect.bottom);
            if(rect.top<monitor.rcWork.top) rect.OffsetRect(0,monitor.rcWork.top-rect.top);
        }
        wnd->MoveWindow(rect); ShowUtilities(wnd,show);
        wnd->GetDlgItem(IDC_SKILL_UF_ADVANCED)->SetWindowText(show?"Hide Advanced":"GS / Advanced");
    }

#ifndef GS_UF_LAYOUT_QA
    class SearchDialog : public CDialog
    {
        CListCtrl m_results;
        CComboBox m_type;
    public:
        DWORD selected;
        SearchDialog(CWnd* parent):CDialog(IDD_SKILL_UF_SEARCH,parent),selected(0xffffffff){}
    protected:
        virtual void DoDataExchange(CDataExchange* dx)
        {
            CDialog::DoDataExchange(dx); DDX_Control(dx,IDC_SKILL_UF_SEARCH_LIST,m_results); DDX_Control(dx,IDC_SKILL_UF_SEARCH_TYPE,m_type);
        }
        virtual BOOL OnInitDialog()
        {
            CDialog::OnInitDialog();
            m_type.AddString("All fields"); m_type.AddString("Skill name"); m_type.AddString("Text key"); m_type.AddString("ID (MID:SID)"); m_type.SetCurSel(0);
            m_results.SetExtendedStyle(LVS_EX_FULLROWSELECT|LVS_EX_GRIDLINES);
            CRect rect; m_results.GetClientRect(&rect);
            m_results.InsertColumn(0,"MID:SID",LVCFMT_LEFT,rect.Width()/5);
            m_results.InsertColumn(1,"Skill name",LVCFMT_LEFT,rect.Width()*2/5);
            m_results.InsertColumn(2,"Text key",LVCFMT_LEFT,rect.Width()*2/5-20);
            RunSearch(); return TRUE;
        }
        afx_msg void RunSearch()
        {
            CString query; GetDlgItemText(IDC_SKILL_UF_SEARCH_EDIT,query); query.Trim(); query.MakeLower();
            m_results.DeleteAllItems(); WORD maxMid=0,maxSid=0; GLSkillMan::GetInstance().GetMaxSkill(maxMid,maxSid);
            const int type=m_type.GetCurSel();
            for(WORD mid=0;mid<maxMid;++mid) for(WORD sid=0;sid<maxSid;++sid)
            {
                GLSKILL* skill=GLSkillMan::GetInstance().GetData(mid,sid); if(!skill) continue;
                CString id,name,key; id.Format("%u:%u",mid,sid); name=skill->GetName(); key=skill->m_sBASIC.szNAME;
                if(!SearchMatches(type,query,id,name,key)) continue;
                const int row=m_results.InsertItem(m_results.GetItemCount(),id);
                m_results.SetItemText(row,1,name); m_results.SetItemText(row,2,key);
                m_results.SetItemData(row,(DWORD(mid)<<16)|sid);
            }
            GetDlgItem(IDC_SKILL_UF_SEARCH_GO)->EnableWindow(m_results.GetItemCount()>0);
        }
        afx_msg void GoToSkill()
        {
            const int row=m_results.GetNextItem(-1,LVNI_SELECTED);
            if(row<0) { MessageBox("Select a search result first.","Search Skill",MB_OK|MB_ICONINFORMATION); return; }
            selected=static_cast<DWORD>(m_results.GetItemData(row)); EndDialog(IDOK);
        }
        afx_msg void OnDoubleClick(NMHDR*,LRESULT* result){*result=0;GoToSkill();}
        virtual void OnOK(){RunSearch();} // Enter searches, not silent selection/closing.
        DECLARE_MESSAGE_MAP()
    };
    BEGIN_MESSAGE_MAP(SearchDialog,CDialog)
        ON_BN_CLICKED(IDC_SKILL_UF_SEARCH_RUN,RunSearch)
        ON_BN_CLICKED(IDC_SKILL_UF_SEARCH_GO,GoToSkill)
        ON_NOTIFY(NM_DBLCLK,IDC_SKILL_UF_SEARCH_LIST,OnDoubleClick)
    END_MESSAGE_MAP()
#endif
}
