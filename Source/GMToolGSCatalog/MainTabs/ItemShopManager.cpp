#include "stdafx.h"
#include "../GMCharEdit.h"
#include "ItemShopManager.h"

#include "../Database/ADO/ADOManager.h"
#include "../SubDialogs/DlgInvenAdd.h"
#include "../MainFrm.h"
#include "../../RanLogic/GLogicDataMan.h"
#include "../../RanLogic/Item/GLItem.h"

IMPLEMENT_DYNCREATE(CItemShopManager, CFormView)

BEGIN_MESSAGE_MAP(CItemShopManager, CFormView)
    ON_EN_CHANGE(IDC_ITEMSHOP_SEARCH, OnSearchChanged)
    ON_BN_CLICKED(IDC_ITEMSHOP_REFRESH, OnRefresh)
    ON_BN_CLICKED(IDC_ITEMSHOP_CHOOSE, OnChooseItem)
    ON_BN_CLICKED(IDC_ITEMSHOP_NEW, OnNewItem)
    ON_BN_CLICKED(IDC_ITEMSHOP_SAVE, OnSave)
    ON_BN_CLICKED(IDC_ITEMSHOP_ENABLE, OnEnableSale)
    ON_BN_CLICKED(IDC_ITEMSHOP_DISABLE, OnDisableSale)
    ON_NOTIFY(LVN_ITEMCHANGED, IDC_ITEMSHOP_LIST, OnItemChanged)
    ON_NOTIFY(NM_DBLCLK, IDC_ITEMSHOP_LIST, OnDoubleClick)
    ON_WM_SIZE()
END_MESSAGE_MAP()

CItemShopManager::CItemShopManager()
    : CFormView(CItemShopManager::IDD)
    , m_Initialized(false)
{
}

CItemShopManager::~CItemShopManager()
{
}

void CItemShopManager::DoDataExchange(CDataExchange* pDX)
{
    CFormView::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_ITEMSHOP_LIST, m_List);
    DDX_Control(pDX, IDC_ITEMSHOP_SEARCH, m_Search);
    DDX_Control(pDX, IDC_ITEMSHOP_MAIN, m_Main);
    DDX_Control(pDX, IDC_ITEMSHOP_SUB, m_Sub);
    DDX_Control(pDX, IDC_ITEMSHOP_PRICE, m_Price);
    DDX_Control(pDX, IDC_ITEMSHOP_CURRENCY, m_Currency);
    DDX_Control(pDX, IDC_ITEMSHOP_SELL, m_Sell);
    DDX_Control(pDX, IDC_ITEMSHOP_STATUS, m_Status);
}

void CItemShopManager::OnInitialUpdate()
{
    CFormView::OnInitialUpdate();
    m_List.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
    InitializeColumns();
    m_Currency.AddString(_T("Premium Point (1)"));
    m_Currency.AddString(_T("Battle Point (2)"));
    m_Currency.SetCurSel(0);
    m_Sell.SetCheck(BST_CHECKED);
    m_Initialized = true;
    LoadCatalog();
}

void CItemShopManager::InitializeColumns()
{
    m_List.InsertColumn(0, _T("MID"), LVCFMT_CENTER, 65);
    m_List.InsertColumn(1, _T("SID"), LVCFMT_CENTER, 65);
    m_List.InsertColumn(2, _T("Item name"), LVCFMT_LEFT, 240);
    m_List.InsertColumn(3, _T("Price"), LVCFMT_RIGHT, 90);
    m_List.InsertColumn(4, _T("Currency"), LVCFMT_CENTER, 110);
    m_List.InsertColumn(5, _T("Sale"), LVCFMT_CENTER, 70);
}

CString CItemShopManager::ItemName(int Main, int Sub) const
{
    const SITEM* item = GLogicData::GetInstance().GetItem(Main, Sub);
    return item ? CString(item->GetName()) : CString(_T("<item data missing>"));
}

void CItemShopManager::LoadCatalog()
{
    if (CADOManager::GetInstance()->GetConnectionType() != gmce::ADO)
    {
        SetStatus(_T("ItemShop Manager requires the ADO configuration."), true);
        return;
    }

    CWaitCursor wait;
    if (CADOManager::GetInstance()->ItemShopSelect(m_Rows) != DB_OK)
    {
        SetStatus(_T("Cannot read RanShop.dbo.PointShop. Check SQL access and table columns."), true);
        return;
    }

    FillList();
    CString message;
    message.Format(_T("Loaded %u rows from RanShop.dbo.PointShop."), (unsigned int)m_Rows.size());
    SetStatus(message);
}

void CItemShopManager::FillList()
{
    CString filter;
    m_Search.GetWindowText(filter);
    filter.Trim();
    filter.MakeLower();

    m_List.SetRedraw(FALSE);
    m_List.DeleteAllItems();
    for (size_t i = 0; i < m_Rows.size(); ++i)
    {
        const GM_ITEMSHOP_ROW& row = m_Rows[i];
        CString mainText, subText, priceText, nameText(ItemName(row.ItemMain, row.ItemSub));
        mainText.Format(_T("%d"), row.ItemMain);
        subText.Format(_T("%d"), row.ItemSub);
        priceText.Format(_T("%d"), row.ItemPrice);

        CString searchable;
        searchable.Format(_T("%s %s %s"), mainText.GetString(), subText.GetString(), nameText.GetString());
        searchable.MakeLower();
        if (!filter.IsEmpty() && searchable.Find(filter) < 0)
            continue;

        const int index = m_List.InsertItem(m_List.GetItemCount(), mainText);
        m_List.SetItemText(index, 1, subText);
        m_List.SetItemText(index, 2, nameText);
        m_List.SetItemText(index, 3, priceText);
        m_List.SetItemText(index, 4, row.ItemCurrency == 2 ? _T("Battle (2)") : _T("Premium (1)"));
        m_List.SetItemText(index, 5, row.ItemSell == 1 ? _T("ON") : _T("OFF"));
        m_List.SetItemData(index, (DWORD_PTR)i);
    }
    m_List.SetRedraw(TRUE);
    m_List.Invalidate();
}

void CItemShopManager::FillEditor(int RowIndex)
{
    if (RowIndex < 0 || RowIndex >= m_List.GetItemCount())
        return;
    const size_t sourceIndex = (size_t)m_List.GetItemData(RowIndex);
    if (sourceIndex >= m_Rows.size())
        return;

    const GM_ITEMSHOP_ROW& row = m_Rows[sourceIndex];
    CString value;
    value.Format(_T("%d"), row.ItemMain); m_Main.SetWindowText(value);
    value.Format(_T("%d"), row.ItemSub); m_Sub.SetWindowText(value);
    value.Format(_T("%d"), row.ItemPrice); m_Price.SetWindowText(value);
    m_Currency.SetCurSel(row.ItemCurrency == 2 ? 1 : 0);
    m_Sell.SetCheck(row.ItemSell == 1 ? BST_CHECKED : BST_UNCHECKED);
    m_Main.SetReadOnly(TRUE);
    m_Sub.SetReadOnly(TRUE);
}

void CItemShopManager::ClearEditor()
{
    m_Main.SetReadOnly(FALSE);
    m_Sub.SetReadOnly(FALSE);
    m_Main.SetWindowText(_T(""));
    m_Sub.SetWindowText(_T(""));
    m_Price.SetWindowText(_T(""));
    m_Currency.SetCurSel(0);
    m_Sell.SetCheck(BST_CHECKED);
    m_List.SetItemState(-1, 0, LVIS_SELECTED | LVIS_FOCUSED);
    m_Main.SetFocus();
}

bool CItemShopManager::ReadEditor(int& Main, int& Sub, int& Price, int& Currency, int& Sell)
{
    CString text;
    m_Main.GetWindowText(text); Main = _ttoi(text);
    m_Sub.GetWindowText(text); Sub = _ttoi(text);
    m_Price.GetWindowText(text); Price = _ttoi(text);
    Currency = m_Currency.GetCurSel() == 1 ? 2 : 1;
    Sell = m_Sell.GetCheck() == BST_CHECKED ? 1 : 0;

    if (Main < 0 || Main > 65535 || Sub < 0 || Sub > 65535)
    {
        MessageBox(_T("MID and SID must be between 0 and 65535."), _T("Invalid item"), MB_ICONWARNING);
        return false;
    }
    if (Price < 0)
    {
        MessageBox(_T("Price must be zero or greater."), _T("Invalid price"), MB_ICONWARNING);
        return false;
    }
    if (GLogicData::GetInstance().GetItem(Main, Sub) == NULL)
    {
        MessageBox(_T("This MID/SID does not exist in the loaded item data."), _T("Item not found"), MB_ICONWARNING);
        return false;
    }
    return true;
}

void CItemShopManager::SetStatus(const CString& Text, bool Error)
{
    m_Status.SetWindowText(Text);
    m_Status.EnableWindow(Error ? FALSE : TRUE);
}

void CItemShopManager::WriteGmLog(const char* Action, int Main, int Sub, int Price, int Currency, int Sell)
{
    CMainFrame* frame = static_cast<CMainFrame*>(AfxGetMainWnd());
    if (!frame)
        return;
    std::strstream command;
    command << "ItemShop " << Action << " " << Main << " " << Sub << " "
        << Price << " " << Currency << " " << Sell << '\0';
    CADOManager::GetInstance()->WriteGMLog(frame->m_nUserNum, command,
        CADOManager::GetInstance()->GetLocalIP());
    command.freeze(false);
}

void CItemShopManager::OnSearchChanged()
{
    if (m_Initialized)
        FillList();
}

void CItemShopManager::OnRefresh()
{
    LoadCatalog();
}

void CItemShopManager::OnChooseItem()
{
    CDlgInvenAdd dialog;
    if (dialog.DoModal() != IDOK || dialog.m_nSelected < 0)
        return;

    const SNATIVEID id = dialog.m_vItem[dialog.m_nSelected].sBasicOp.GetNativeID();
    CString value;
    value.Format(_T("%u"), id.Mid()); m_Main.SetWindowText(value);
    value.Format(_T("%u"), id.Sid()); m_Sub.SetWindowText(value);
    m_Main.SetReadOnly(FALSE);
    m_Sub.SetReadOnly(FALSE);
}

void CItemShopManager::OnNewItem()
{
    ClearEditor();
}

void CItemShopManager::OnSave()
{
    int mainId, subId, price, currency, sell;
    if (!ReadEditor(mainId, subId, price, currency, sell))
        return;

    CString prompt;
    prompt.Format(_T("Save %s (%d/%d) at %d points, currency %d, sale %s?"),
        ItemName(mainId, subId).GetString(), mainId, subId, price, currency, sell ? _T("ON") : _T("OFF"));
    if (MessageBox(prompt, _T("Confirm ItemShop change"), MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;

    CString error;
    CWaitCursor wait;
    if (CADOManager::GetInstance()->ItemShopUpsert(mainId, subId, price, currency, sell, error) != DB_OK)
    {
        MessageBox(error, _T("ItemShop save failed"), MB_ICONERROR);
        SetStatus(error, true);
        return;
    }

    WriteGmLog("SAVE", mainId, subId, price, currency, sell);
    LoadCatalog();
    SetStatus(_T("Saved. Cache auto-reload will publish the catalog change."));
}

void CItemShopManager::OnEnableSale()
{
    int selected = m_List.GetNextItem(-1, LVNI_SELECTED);
    if (selected < 0) return;
    const GM_ITEMSHOP_ROW& row = m_Rows[(size_t)m_List.GetItemData(selected)];
    CString error;
    if (CADOManager::GetInstance()->ItemShopSetSell(row.ItemMain, row.ItemSub, 1, error) != DB_OK)
    {
        MessageBox(error, _T("Enable sale failed"), MB_ICONERROR);
        return;
    }
    WriteGmLog("ENABLE", row.ItemMain, row.ItemSub, row.ItemPrice, row.ItemCurrency, 1);
    LoadCatalog();
}

void CItemShopManager::OnDisableSale()
{
    int selected = m_List.GetNextItem(-1, LVNI_SELECTED);
    if (selected < 0) return;
    const GM_ITEMSHOP_ROW& row = m_Rows[(size_t)m_List.GetItemData(selected)];
    if (MessageBox(_T("Stop selling the selected item? Existing history is preserved."),
        _T("Confirm stop sale"), MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;
    CString error;
    if (CADOManager::GetInstance()->ItemShopSetSell(row.ItemMain, row.ItemSub, 0, error) != DB_OK)
    {
        MessageBox(error, _T("Disable sale failed"), MB_ICONERROR);
        return;
    }
    WriteGmLog("DISABLE", row.ItemMain, row.ItemSub, row.ItemPrice, row.ItemCurrency, 0);
    LoadCatalog();
}

void CItemShopManager::OnItemChanged(NMHDR* Header, LRESULT* Result)
{
    NMLISTVIEW* view = reinterpret_cast<NMLISTVIEW*>(Header);
    if ((view->uChanged & LVIF_STATE) && (view->uNewState & LVIS_SELECTED))
        FillEditor(view->iItem);
    *Result = 0;
}

void CItemShopManager::OnDoubleClick(NMHDR*, LRESULT* Result)
{
    int selected = m_List.GetNextItem(-1, LVNI_SELECTED);
    if (selected >= 0) FillEditor(selected);
    *Result = 0;
}

void CItemShopManager::OnSize(UINT Type, int Width, int Height)
{
    CFormView::OnSize(Type, Width, Height);
    if (!m_Initialized || Width < 500 || Height < 240)
        return;

    const int margin = 8;
    const int listWidth = min(528, Width - 250);
    m_Search.MoveWindow(margin + 48, margin, max(120, listWidth - 118), 22);
    GetDlgItem(IDC_ITEMSHOP_REFRESH)->MoveWindow(margin + listWidth - 62, margin, 62, 22);
    m_List.MoveWindow(margin, 38, listWidth, max(120, Height - 70));
    m_Status.MoveWindow(margin, Height - 26, Width - margin * 2, 18);
}
