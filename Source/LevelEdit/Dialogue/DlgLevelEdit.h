#pragma once
#include "afxwin.h"

class CsheetWithTab;
class CLevelUfLayout;

// CDlgLevelEdit 대화 상자입니다.
class CDlgLevelEdit : public CDialog
{
	DECLARE_DYNAMIC(CDlgLevelEdit)

public:
	CsheetWithTab	*m_pSheetTab;
    CLevelUfLayout* m_pUfLayout;
    bool m_bUfLayout;

	BOOL			m_bINIT;
    bool m_bUpdatingScrollLayout;
	int				m_nSheetLeft;
	int				m_nSheetTop;
	int				m_nSheetWidth;
	int				m_nSheetHeight;
	int				m_nScrollPos;

public:
	void UpdatePage ( BOOL bMainPage=FALSE );

	void UpdateKeyBoardMouse();
	void UpdateScrollLayout();
    void FillPageChoices();
    void OpenSelectedPage();
    void RefreshUfLayout();
    afx_msg void OnCbnSelchangeLayoutGroup();
    afx_msg void OnBnClickedOpenPage();
    afx_msg void OnBnClickedSaveDocument();
    afx_msg void OnBnClickedClosePage();
    afx_msg LRESULT OnUfLayoutRefresh(WPARAM, LPARAM);

public:
	CDlgLevelEdit(CWnd* pParent = NULL);   // 표준 생성자입니다.
	virtual ~CDlgLevelEdit();

// 대화 상자 데이터입니다.
	enum { IDD = IDD_DIALOG_LEVELEDIT };

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 지원입니다.

	DECLARE_MESSAGE_MAP()
public:
	virtual BOOL OnInitDialog();
protected:
	virtual void PostNcDestroy();
public:
	CComboBox m_comboPage;
	afx_msg void OnCbnSelchangeComboPage();
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
};
