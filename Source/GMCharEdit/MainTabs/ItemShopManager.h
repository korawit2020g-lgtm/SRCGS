#pragma once

#include "afxcmn.h"
#include "afxwin.h"
#include <vector>
#include "../Database/DatabaseTable.h"

class CItemShopManager : public CFormView
{
    DECLARE_DYNCREATE(CItemShopManager)

protected:
    CItemShopManager();
    virtual ~CItemShopManager();

public:
    enum { IDD = IDD_ITEMSHOP_MANAGER };
    virtual void OnInitialUpdate();

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    DECLARE_MESSAGE_MAP()

private:
    CListCtrl m_List;
    CEdit m_Search;
    CEdit m_Main;
    CEdit m_Sub;
    CEdit m_Price;
    CComboBox m_Currency;
    CButton m_Sell;
    CStatic m_Status;
    std::vector<GM_ITEMSHOP_ROW> m_Rows;
    bool m_Initialized;

    void InitializeColumns();
    void LoadCatalog();
    void FillList();
    void FillEditor(int RowIndex);
    void ClearEditor();
    void SetStatus(const CString& Text, bool Error = false);
    bool ReadEditor(int& Main, int& Sub, int& Price, int& Currency, int& Sell);
    CString ItemName(int Main, int Sub) const;
    void WriteGmLog(const char* Action, int Main, int Sub, int Price, int Currency, int Sell);

    afx_msg void OnSearchChanged();
    afx_msg void OnRefresh();
    afx_msg void OnChooseItem();
    afx_msg void OnNewItem();
    afx_msg void OnSave();
    afx_msg void OnEnableSale();
    afx_msg void OnDisableSale();
    afx_msg void OnItemChanged(NMHDR* Header, LRESULT* Result);
    afx_msg void OnDoubleClick(NMHDR* Header, LRESULT* Result);
    afx_msg void OnSize(UINT Type, int Width, int Height);
};
