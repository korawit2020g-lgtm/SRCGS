param([string]$SourceRoot = 'D:\srcgs\SourceGS64bit\Source')
$ErrorActionPreference = 'Stop'
# Latin-1 is a byte-preserving carrier. Existing CP949 and UTF-8 files are not transcoded.
$bytesEncoding = [System.Text.Encoding]::GetEncoding(28591)
$changes = @{}
function Read-Source([string]$relative) {
    return $bytesEncoding.GetString([System.IO.File]::ReadAllBytes((Join-Path $SourceRoot $relative)))
}
function Replace-Once([string]$text, [string]$old, [string]$new) {
    if (($text.Split(@($old), [System.StringSplitOptions]::None).Count - 1) -ne 1) {
        throw "Expected exactly one source anchor: $old"
    }
    return $text.Replace($old, $new)
}
function Newlines([string]$text) { return $text.Replace("`r`n", "`n").Replace("`n", "`r`n") }

$cppName = 'LevelEdit\Dialogue\DlgLevelEdit.cpp'
$cpp = Newlines (Read-Source $cppName)
$cpp = Replace-Once $cpp '#include "./DlgLevelEdit.h"' "#include `"./DlgLevelEdit.h`"`r`n#include `"./LevelUfLayout.h`""
$cpp = Replace-Once $cpp 'm_pSheetTab(NULL),' "m_pSheetTab(NULL),`r`n    m_pUfLayout(NULL),`r`n    m_bUfLayout(true),"
$cpp = Replace-Once $cpp 'ON_CBN_SELCHANGE(IDC_COMBO_PAGE, OnCbnSelchangeComboPage)' @'
ON_CBN_SELCHANGE(IDC_COMBO_PAGE, OnCbnSelchangeComboPage)
    ON_CBN_SELCHANGE(IDC_LEVEL_LAYOUT_GROUP, OnCbnSelchangeLayoutGroup)
    ON_BN_CLICKED(IDC_LEVEL_OPEN_PAGE, OnBnClickedOpenPage)
    ON_BN_CLICKED(IDC_LEVEL_SAVE_DOCUMENT, OnBnClickedSaveDocument)
    ON_BN_CLICKED(IDC_LEVEL_CLOSE_PAGE, OnBnClickedClosePage)
    ON_MESSAGE(WM_APP + 117, OnUfLayoutRefresh)
'@
$cpp = Replace-Once $cpp 'CDialog::OnInitDialog();' "CDialog::OnInitDialog();`r`n    m_pUfLayout = new CLevelUfLayout;`r`n    m_pUfLayout->Init(GetSafeHwnd());"
$cpp = Replace-Once $cpp 'm_nSheetTop = ComboRect.bottom + 4;' 'm_nSheetTop = SheetRect.top;'
$choicesPattern = '(?s)\tint nIndex;\r?\n\tnIndex = m_comboPage.AddString.*?\tm_comboPage.SetCurSel \( MAINPAGEINDEX \);'
$matches = [regex]::Matches($cpp, $choicesPattern)
if ($matches.Count -ne 1) { throw 'Expected one navigation initialization block.' }
$cpp = [regex]::Replace($cpp, $choicesPattern, (Newlines @'
    CComboBox* group = static_cast<CComboBox*>(GetDlgItem(IDC_LEVEL_LAYOUT_GROUP));
    group->AddString("UF");
    group->AddString("GS Extra");
    group->SetCurSel(0);
    FillPageChoices();
'@), 1)
$cpp = Replace-Once $cpp "m_bINIT = TRUE;`r`n`tUpdateScrollLayout();" "m_bINIT = TRUE;`r`n    OpenSelectedPage();"
$cpp = Replace-Once $cpp 'SAFE_DELETE(m_pSheetTab);' "SAFE_DELETE(m_pSheetTab);`r`n    SAFE_DELETE(m_pUfLayout);"
$navPattern = '(?s)void CDlgLevelEdit::OnCbnSelchangeComboPage\(\)\r?\n\{.*?\r?\n\}\r?\n\r?\nvoid CDlgLevelEdit::UpdateScrollLayout'
if ([regex]::Matches($cpp,$navPattern).Count -ne 1) { throw 'Expected navigation handler.' }
$newNav = @'
void CDlgLevelEdit::FillPageChoices()
{
    m_comboPage.ResetContent();
    CComboBox* group = static_cast<CComboBox*>(GetDlgItem(IDC_LEVEL_LAYOUT_GROUP));
    const bool uf = group->GetCurSel() == 0;
    struct Choice { const char* text; int page; };
    static const Choice ufPages[] = {
        {"BasicInfo Page", MAINPAGEINDEX}, {"Condition Page", REQUIREINDEX},
        {"CrowList Page", MOBSETPAGEINDEX}, {"GateList Page", LANDGATEINDEX},
        {"EffectList Page", SINGLEFFECTINDEX}, {"LandMarkList Page", LANDMARKINDEX},
        {"Etc Functions", ETCFUNCINDEX}
    };
    static const Choice gsPages[] = {
        {"Basic / Navi / Render", MAINPAGEINDEX}, {"Conditions (all GS options)", REQUIREINDEX},
        {"Crow (all GS options)", MOBSETPAGEINDEX}, {"Gate (all GS options)", LANDGATEINDEX},
        {"Effect (all GS options)", SINGLEFFECTINDEX}, {"Landmark (all GS options)", LANDMARKINDEX},
        {"Etc (all GS options)", ETCFUNCINDEX}, {"Material Setting", MATERIALSETPAGEINDEX},
        {"Effect Manager - Layer", SINGLEFFECTLAYERINDEX},
        {"Collision Manager - Base", COLLISIONINDEX}, {"Collision Manager - Layer", COLLISIONLAYERINDEX}
    };
    const Choice* choices = uf ? ufPages : gsPages;
    const size_t count = uf ? sizeof(ufPages)/sizeof(ufPages[0]) : sizeof(gsPages)/sizeof(gsPages[0]);
    for (size_t i = 0; i < count; ++i)
    {
        const int row = m_comboPage.AddString(choices[i].text);
        m_comboPage.SetItemData(row, choices[i].page);
    }
    m_comboPage.SetCurSel(0);
}

void CDlgLevelEdit::OnCbnSelchangeComboPage()
{
    // UF workflow: choose a page first, then press Open. No implicit data write.
}

void CDlgLevelEdit::OnCbnSelchangeLayoutGroup()
{
    FillPageChoices();
}

void CDlgLevelEdit::OnBnClickedOpenPage()
{
    OpenSelectedPage();
}

void CDlgLevelEdit::OnBnClickedSaveDocument()
{
    // Preserve GS's explicit Apply/Register -> Save workflow and validation.
    // This is the existing File/Save command, not a second file writer.
    AfxGetMainWnd()->SendMessage(WM_COMMAND, ID_FILE_SAVE);
}

void CDlgLevelEdit::OnBnClickedClosePage()
{
    if (!m_pSheetTab || !m_pUfLayout) return;
    m_pUfLayout->Restore(m_pSheetTab->GetActivePage());
    switch (m_pSheetTab->GetActiveIndex())
    {
    case MOBSETPAGEINDEX: m_pSheetTab->m_MobSetPage.OnBnClickedButtonCancel(); break;
    case LANDGATEINDEX: m_pSheetTab->m_LandGatePage.UpdateContrl(); break;
    case SINGLEFFECTINDEX: m_pSheetTab->m_SingleEffect.UpdateContrl(); break;
    case LANDMARKINDEX: m_pSheetTab->m_LandMarkPage.UpdateContrl(); break;
    default:
        static_cast<CComboBox*>(GetDlgItem(IDC_LEVEL_LAYOUT_GROUP))->SetCurSel(0);
        FillPageChoices();
        OpenSelectedPage();
        return;
    }
    m_nScrollPos = 0;
    RefreshUfLayout();
}

void CDlgLevelEdit::OpenSelectedPage()
{
    if (!m_bINIT || !m_pSheetTab || !m_pUfLayout) return;
    const int row = m_comboPage.GetCurSel();
    if (row == CB_ERR) return;
    const int choice = static_cast<int>(m_comboPage.GetItemData(row));
    const int page = choice == MATERIALSETPAGEINDEX ? MOBSETPAGEINDEX : choice;
    if (page < 0 || page >= m_pSheetTab->GetPageCount()) return;
    const bool samePage = m_pSheetTab->GetActiveIndex() == page &&
        (page != MOBSETPAGEINDEX || !!CMobSetPage::m_bMaterial == (choice == MATERIALSETPAGEINDEX));
    m_pUfLayout->Restore(m_pSheetTab->GetActivePage());
    m_bUfLayout = static_cast<CComboBox*>(GetDlgItem(IDC_LEVEL_LAYOUT_GROUP))->GetCurSel() == 0;
    m_pUfLayout->SetUf(m_bUfLayout);
    if (!m_pSheetTab->SetActivePage(page)) return;
    m_pUfLayout->Restore(m_pSheetTab->GetActivePage());
    if (!samePage) switch (choice)
    {
    case MOBSETPAGEINDEX:
    case MATERIALSETPAGEINDEX:
        CMobSetPage::m_bMaterial = choice == MATERIALSETPAGEINDEX;
        m_pSheetTab->m_MobSetPage.ActiveMobSetEdit(); break;
    case LANDGATEINDEX: m_pSheetTab->m_LandGatePage.ActiveLandGateEdit(); break;
    case SINGLEFFECTINDEX: m_pSheetTab->m_SingleEffect.ActiveSingleEffectIndex(); break;
    case SINGLEFFECTLAYERINDEX: m_pSheetTab->m_SingleEffectLayer.ActiveSingleEffectLayerIndex(); break;
    case COLLISIONINDEX: m_pSheetTab->m_Collision.ActiveCollisionIndex(); break;
    case COLLISIONLAYERINDEX: m_pSheetTab->m_CollisionLayer.ActiveCollisionLayerIndex(); break;
    }
    m_nScrollPos = 0;
    RefreshUfLayout();
}

void CDlgLevelEdit::RefreshUfLayout()
{
    if (!m_bINIT || !m_pSheetTab || !m_pUfLayout) return;
    const int height = m_pUfLayout->Apply(m_pSheetTab->GetActiveIndex(), m_pSheetTab->GetActivePage());
    CRect units(0,0,286,height + 4);
    MapDialogRect(&units);
    m_nSheetHeight = units.Height();
    UpdateScrollLayout();
}

LRESULT CDlgLevelEdit::OnUfLayoutRefresh(WPARAM, LPARAM)
{
    RefreshUfLayout();
    return 0;
}

void CDlgLevelEdit::UpdateScrollLayout
'@
$cpp = [regex]::Replace($cpp,$navPattern,(Newlines $newNav),1)
$cpp = Replace-Once $cpp 'if ( bMainPage )' 'if ( bMainPage )'
# Only reset navigation after opening a map, not when refreshing an edited subpage.
$oldUpdate = "`t`tif ( bMainPage )`tm_pSheetTab->SetActivePage(MAINPAGEINDEX);`r`n`r`n`t`tm_comboPage.SetCurSel ( MAINPAGEINDEX );"
$newUpdate = @'
        if (bMainPage)
        {
            static_cast<CComboBox*>(GetDlgItem(IDC_LEVEL_LAYOUT_GROUP))->SetCurSel(0);
            FillPageChoices();
            OpenSelectedPage();
        }
        else RefreshUfLayout();
'@
$cpp = Replace-Once $cpp $oldUpdate (Newlines $newUpdate)
$changes[$cppName] = Newlines $cpp

$headerName = 'LevelEdit\Dialogue\DlgLevelEdit.h'
$header = Newlines (Read-Source $headerName)
$header = Replace-Once $header 'class CsheetWithTab;' "class CsheetWithTab;`r`nclass CLevelUfLayout;"
$header = Replace-Once $header "CsheetWithTab`t*m_pSheetTab;" "CsheetWithTab`t*m_pSheetTab;`r`n    CLevelUfLayout* m_pUfLayout;`r`n    bool m_bUfLayout;"
$header = Replace-Once $header 'void UpdateScrollLayout();' @'
void UpdateScrollLayout();
    void FillPageChoices();
    void OpenSelectedPage();
    void RefreshUfLayout();
    afx_msg void OnCbnSelchangeLayoutGroup();
    afx_msg void OnBnClickedOpenPage();
    afx_msg void OnBnClickedSaveDocument();
    afx_msg void OnBnClickedClosePage();
    afx_msg LRESULT OnUfLayoutRefresh(WPARAM, LPARAM);
'@
$changes[$headerName] = Newlines $header

$rcName = 'LevelEdit\LevelEdit.rc'
$rc = Read-Source $rcName
$shell = @'
IDD_DIALOG_LEVELEDIT DIALOGEX 0, 0, 300, 424
STYLE DS_SETFONT | WS_CHILD | WS_VISIBLE
EXSTYLE WS_EX_TOOLWINDOW | WS_EX_CONTROLPARENT
FONT 8, "Tahoma", 400, 0, 0x1
BEGIN
    GROUPBOX        "",IDC_STATIC_SHEETTAP,7,28,286,394
    COMBOBOX        IDC_COMBO_PAGE,8,8,145,190,CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP
    PUSHBUTTON      "Open",IDC_LEVEL_OPEN_PAGE,155,8,50,12
    COMBOBOX        IDC_LEVEL_LAYOUT_GROUP,210,8,83,70,CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP
END
'@
$pattern = '(?ms)^IDD_DIALOG_LEVELEDIT\s+DIALOGEX\b.*?^END\r?$'
if ([regex]::Matches($rc,$pattern).Count -ne 1) { throw 'Expected one LevelEdit shell resource.' }
$rc = [regex]::Replace($rc,$pattern,(Newlines $shell),1)
$changes[$rcName] = $rc
$resourceName = 'LevelEdit\resource.h'
$resource = Read-Source $resourceName
if ($resource.Contains('IDC_LEVEL_LAYOUT_GROUP')) { throw 'UF layout was already applied.' }
$changes[$resourceName] = $resource + "`r`n#define IDC_LEVEL_LAYOUT_GROUP 6100`r`n#define IDC_LEVEL_OPEN_PAGE 6101`r`n#define IDC_LEVEL_SAVE_DOCUMENT 6102`r`n#define IDC_LEVEL_CLOSE_PAGE 6103`r`n"

# Fix only pointer-sized list data needed by these x64 UI selection pages.
foreach ($relative in @('LevelEdit\Edit\LevelSingleEffect.cpp','LevelEdit\Edit\LevelLandGatePage.cpp')) {
    $text = Read-Source $relative
    $text = $text.Replace('(DWORD)pCur', '(DWORD_PTR)pCur').Replace('DWORD(pCur)', 'DWORD_PTR(pCur)')
    $changes[$relative] = $text
}

$backup = Join-Path $SourceRoot ('Tools\Backups\' + (Get-Date -Format 'yyyyMMdd-HHmmss') + '-leveledit-uf-layout')
foreach ($relative in $changes.Keys) {
    $dest = Join-Path $backup $relative
    New-Item -ItemType Directory -Path (Split-Path $dest -Parent) -Force | Out-Null
    Copy-Item -LiteralPath (Join-Path $SourceRoot $relative) -Destination $dest
}
foreach ($relative in $changes.Keys) {
    [System.IO.File]::WriteAllBytes((Join-Path $SourceRoot $relative),$bytesEncoding.GetBytes($changes[$relative]))
    Write-Host "Updated: $relative"
}
Write-Host "Backup: $backup"
