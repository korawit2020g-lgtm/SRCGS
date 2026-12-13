#include "StdAfx.h"
#include "ChangePasswordPage.h"
#include "../../../../EngineLib/GUInterface/BasicTextButton.h"
#include "../../../../EngineLib/GUInterface/BasicTextBox.h"
#include "../../../../EngineLib/GUInterface/BasicLineBox.h"
#include "../../../../EngineLib/GUInterface/UIEditBoxMan.h"
#include "../../../../EngineLib/GUInterface/UIKeyCheck.h"
#include "../../../../EngineLib/GUInterface/UITextControl.h"
#include "../../../../EngineLib/DxTools/DxFontMan.h"
#include "../../../../RanLogicClient/Network/s_NetClient.h"
#include "../../../../RanLogicClient/Stage/DxGlobalStage.h"
#include "../../../../RanLogicClient/GLGaeaClient.h"
#include "../../../../RanLogic/FeatureSet1/PasswordChange.h"
#include "../../../../RanLogic/FeatureSet1/ThaiText.h"
#include "../../../OuterInterface.h"

int CChangePasswordPage::nLIMIT_OPW=12;
int CChangePasswordPage::nLIMIT_PW2=16;
int CChangePasswordPage::nLIMIT_NPW=16;
int CChangePasswordPage::nLIMIT_RPW2=16;
int CChangePasswordPage::nLIMIT_CP=0;
CChangePasswordPage::CChangePasswordPage(GLGaeaClient* gaea,COuterInterface* ui,EngineDeviceMan* engine)
    : CUIOuterWindow(ui,engine),m_pGaeaClient(gaea),m_pEditBoxMan(NULL),m_status(NULL),
      m_returnPage(LOGIN_PAGE),m_pending(false),m_nonce(0),m_sentAt(0) {}
CChangePasswordPage::~CChangePasswordPage() {}

void CChangePasswordPage::CreateSubControl() {
    const UIRECT oldWindow=GetLocalPos();
    const WORD oldAlign=GetAlignFlag();
    SetAlignFlag(UI_FLAG_XSIZE|UI_FLAG_YSIZE);
    AlignSubControl(oldWindow,UIRECT(oldWindow.left,oldWindow.top,320,220));
    SetAlignFlag(oldAlign);
    CD3DFontPar* font=m_pEngineDevice->LoadFont(_DEFAULT_FONT,9,_DEFAULT_FONT_FLAG);
    const char* labels[]={"CHANGEPASS_PAGE_OPW","CHANGEPASS_PAGE_PW2","CHANGEPASS_PAGE_NPW","CHANGEPASS_PAGE_RPW2"};
    const wchar_t* names[]={L"ID",L"\u0e23\u0e2b\u0e31\u0e2a\u0e1b\u0e31\u0e08\u0e08\u0e38\u0e1a\u0e31\u0e19",L"\u0e23\u0e2b\u0e31\u0e2a\u0e43\u0e2b\u0e21\u0e48",L"\u0e22\u0e37\u0e19\u0e22\u0e31\u0e19\u0e23\u0e2b\u0e31\u0e2a\u0e43\u0e2b\u0e21\u0e48"};
    const char* backs[]={"CHANGEPASS_PAGE_OPW_BACK","CHANGEPASS_PAGE_PW2_BACK","CHANGEPASS_PAGE_NPW_BACK","CHANGEPASS_PAGE_RPW2_BACK"};
    for (int i=0;i<4;++i) {
        CBasicTextBox* label=CreateStaticControl(const_cast<char*>(labels[i]),font,NS_UITEXTCOLOR::WHITE,TEXT_ALIGN_LEFT);
        label->SetOneLineText(gsfeature::Thai(names[i]).c_str());
        label->SetLocalPos(UIRECT(18,34+32.0f*i,100,18));
        CBasicLineBox* line=new CBasicLineBox(m_pEngineDevice);
        line->CreateSub(this,"BASIC_LINE_BOX_OUTER",UI_FLAG_XSIZE|UI_FLAG_YSIZE);
        line->CreateBaseBoxOuter(const_cast<char*>(backs[i]));
        const UIRECT oldLine=line->GetLocalPos();
        const UIRECT newLine(124,32+32.0f*i,178,20);
        line->AlignSubControl(oldLine,newLine); line->SetLocalPos(newLine); RegisterControl(line);
    }
    m_pEditBoxMan=new CUIEditBoxMan(m_pEngineDevice);
    m_pEditBoxMan->CreateSub(this,"CHANGEPASS_EDITMAN",UI_FLAG_DEFAULT,CHANGEPASS_EDIT_MAN);
    m_pEditBoxMan->CreateEditBox(CHANGEPASS_EDIT_OPW,"CHANGEPASS_EDIT_OPW","CHANGEPASS_CARRAT",TRUE,UINT_MAX,font,12);
    m_pEditBoxMan->CreateEditBox(CHANGEPASS_EDIT_PW2,"CHANGEPASS_EDIT_PW2","CHANGEPASS_CARRAT",TRUE,UINT_MAX,font,16);
    m_pEditBoxMan->CreateEditBox(CHANGEPASS_EDIT_NPW,"CHANGEPASS_EDIT_NPW","CHANGEPASS_CARRAT",TRUE,UINT_MAX,font,16);
    m_pEditBoxMan->CreateEditBox(CHANGEPASS_EDIT_RPW2,"CHANGEPASS_EDIT_RPW2","CHANGEPASS_CARRAT",TRUE,UINT_MAX,font,16);
    m_pEditBoxMan->SetHide(CHANGEPASS_EDIT_PW2,TRUE);
    m_pEditBoxMan->SetHide(CHANGEPASS_EDIT_NPW,TRUE);
    m_pEditBoxMan->SetHide(CHANGEPASS_EDIT_RPW2,TRUE); RegisterControl(m_pEditBoxMan);
    m_pEditBoxMan->SetLocalPos(UIRECT(0,0,320,220));
    const UIGUID fields[]={CHANGEPASS_EDIT_OPW,CHANGEPASS_EDIT_PW2,CHANGEPASS_EDIT_NPW,CHANGEPASS_EDIT_RPW2};
    for (int i=0;i<4;++i) m_pEditBoxMan->FindControl(fields[i])->SetLocalPos(UIRECT(127,34+32.0f*i,172,18));
    m_status=CreateStaticControl("CHANGEPASS_PAGE_CP",font,NS_UITEXTCOLOR::GOLD,TEXT_ALIGN_LEFT);
    m_status->SetLocalPos(UIRECT(18,164,284,18));
    CBasicTextButton* ok=new CBasicTextButton(m_pEngineDevice);
    ok->CreateSub(this,"BASIC_TEXT_BUTTON18",UI_FLAG_XSIZE,CHANGEPASS_OK);
    ok->CreateBaseButton("CHANGEPASS_PAGE_OK",CBasicTextButton::SIZE18,CBasicButton::CLICK_FLIP,gsfeature::Thai(L"\u0e22\u0e37\u0e19\u0e22\u0e31\u0e19").c_str());
    const UIRECT oldOk=ok->GetLocalPos();
    const UIRECT newOk(18,192,95,18);
    ok->AlignSubControl(oldOk,newOk); ok->SetLocalPos(newOk);
    ok->SetShortcutKey(DIK_RETURN,DIK_NUMPADENTER); RegisterControl(ok);
    CBasicTextButton* cancel=new CBasicTextButton(m_pEngineDevice);
    cancel->CreateSub(this,"BASIC_TEXT_BUTTON18",UI_FLAG_XSIZE,CHANGEPASS_CANCEL);
    cancel->CreateBaseButton("CHANGEPASS_PAGE_CANCEL",CBasicTextButton::SIZE18,CBasicButton::CLICK_FLIP,gsfeature::Thai(L"\u0e01\u0e25\u0e31\u0e1a").c_str());
    const UIRECT oldCancel=cancel->GetLocalPos();
    const UIRECT newCancel(207,192,95,18);
    cancel->AlignSubControl(oldCancel,newCancel); cancel->SetLocalPos(newCancel);
    cancel->SetShortcutKey(DIK_ESCAPE); RegisterControl(cancel);
}

void CChangePasswordPage::Update(int x,int y,BYTE lb,BYTE mb,BYTE rb,int scroll,float elapsed,BOOL first) {
    CUIWindow::Update(x,y,lb,mb,rb,scroll,elapsed,first);
    if (m_pending) {
        CNetClient* net=m_pGaeaClient->GetGlobalStage()->GetNetClient();
        if (!net->IsOnline() || GetTickCount()-m_sentAt>=15000) {
            m_pending=false; m_nonce=0;
            m_status->SetOneLineText(gsfeature::Thai(L"\u0e44\u0e21\u0e48\u0e17\u0e23\u0e32\u0e1a\u0e1c\u0e25 \u0e42\u0e1b\u0e23\u0e14\u0e25\u0e2d\u0e07\u0e40\u0e02\u0e49\u0e32\u0e23\u0e30\u0e1a\u0e1a\u0e01\u0e48\u0e2d\u0e19\u0e17\u0e33\u0e0b\u0e49\u0e33").c_str());
            m_pInterface->DoModal(gsfeature::Thai(L"\u0e44\u0e21\u0e48\u0e44\u0e14\u0e49\u0e23\u0e31\u0e1a\u0e1c\u0e25\u0e08\u0e32\u0e01\u0e40\u0e0b\u0e34\u0e23\u0e4c\u0e1f\u0e40\u0e27\u0e2d\u0e23\u0e4c \u0e2d\u0e32\u0e08\u0e40\u0e1b\u0e25\u0e35\u0e48\u0e22\u0e19\u0e23\u0e2b\u0e31\u0e2a\u0e41\u0e25\u0e49\u0e27 \u0e42\u0e1b\u0e23\u0e14\u0e25\u0e2d\u0e07\u0e23\u0e2b\u0e31\u0e2a\u0e43\u0e2b\u0e21\u0e48\u0e01\u0e48\u0e2d\u0e19\u0e17\u0e33\u0e0b\u0e49\u0e33").c_str());
        }
    } else if (IsFocusControl() && UIKeyCheck::GetInstance()->Check(DIK_TAB,DXKEY_DOWN)) {
        m_pEditBoxMan->GoNextTab();
    }
}
void CChangePasswordPage::TranslateUIMessage(UIGUID id,DWORD message) {
    CUIWindow::TranslateUIMessage(id,message);
    if (!(CHECK_KEYFOCUSED(message)||CHECK_MOUSEIN_LBUPLIKE(message))) return;
    if (id==CHANGEPASS_CANCEL) { if (!m_pending) ReturnToSource(); return; }
    if (id!=CHANGEPASS_OK || m_pending) return;
    SetMessageEx(message & ~UIMSG_KEY_FOCUSED);
    gspassword::Request request;
    gspassword::Wipe wipe(&request,sizeof(request));
    const UIGUID fields[]={CHANGEPASS_EDIT_OPW,CHANGEPASS_EDIT_PW2,CHANGEPASS_EDIT_NPW,CHANGEPASS_EDIT_RPW2};
    char* values[]={request.id,request.oldPassword,request.newPassword,request.confirmation};
    for (int i=0;i<4;++i) {
        CString value=m_pEditBoxMan->GetEditString(fields[i]);
        StringCchCopyA(values[i],32,value.GetString());
        if (value.GetLength()) SecureZeroMemory(value.GetBuffer(),value.GetLength());
        value.ReleaseBuffer(0);
    }
    GUID nonce;
    if (FAILED(CoCreateGuid(&nonce))) { m_pInterface->DoModal("Service unavailable"); return; }
    memcpy(&request.nonce,&nonce,sizeof(request.nonce));
    if (!gspassword::Valid(request)) {
        m_pInterface->DoModal(gsfeature::Thai(L"\u0e01\u0e23\u0e2d\u0e01 ID \u0e41\u0e25\u0e30\u0e23\u0e2b\u0e31\u0e2a\u0e1b\u0e31\u0e08\u0e08\u0e38\u0e1a\u0e31\u0e19 \u0e23\u0e2b\u0e31\u0e2a\u0e43\u0e2b\u0e21\u0e48 4-16 \u0e15\u0e31\u0e27 (\u0e2d\u0e31\u0e07\u0e01\u0e24\u0e29/\u0e15\u0e31\u0e27\u0e40\u0e25\u0e02/\u0e2a\u0e31\u0e0d\u0e25\u0e31\u0e01\u0e29\u0e13\u0e4c \u0e44\u0e21\u0e48\u0e21\u0e35\u0e0a\u0e48\u0e2d\u0e07\u0e27\u0e48\u0e32\u0e07) \u0e22\u0e37\u0e19\u0e22\u0e31\u0e19\u0e43\u0e2b\u0e49\u0e15\u0e23\u0e07\u0e01\u0e31\u0e19\u0e41\u0e25\u0e30\u0e15\u0e48\u0e32\u0e07\u0e08\u0e32\u0e01\u0e23\u0e2b\u0e31\u0e2a\u0e40\u0e14\u0e34\u0e21").c_str()); return;
    }
    CNetClient* net=m_pGaeaClient->GetGlobalStage()->GetNetClient();
    m_nonce=request.nonce; m_pending=true; m_sentAt=GetTickCount();
    int result=net->SndGSChangePassword(request.id,request.oldPassword,request.newPassword,request.confirmation,request.nonce);
    ClearPasswords();
    if (result==NET_ERROR) {
        m_pending=false; m_nonce=0;
        m_pInterface->DoModal(gsfeature::Thai(L"\u0e2a\u0e48\u0e07\u0e04\u0e33\u0e02\u0e2d\u0e44\u0e21\u0e48\u0e44\u0e14\u0e49 \u0e01\u0e23\u0e38\u0e13\u0e32\u0e15\u0e23\u0e27\u0e08\u0e01\u0e32\u0e23\u0e40\u0e0a\u0e37\u0e48\u0e2d\u0e21\u0e15\u0e48\u0e2d").c_str());
    } else m_status->SetOneLineText(gsfeature::Thai(L"\u0e01\u0e33\u0e25\u0e31\u0e07\u0e15\u0e23\u0e27\u0e08\u0e2a\u0e2d\u0e1a \u0e01\u0e23\u0e38\u0e13\u0e32\u0e23\u0e2d\u0e2a\u0e31\u0e01\u0e04\u0e23\u0e39\u0e48...").c_str());
}
void CChangePasswordPage::ReceiveResult(ULONGLONG nonce,int result) {
    if (!m_pending || !m_nonce || nonce!=m_nonce || !IsVisible()) return;
    m_pending=false; m_nonce=0; ClearPasswords();
    const wchar_t* text=L"\u0e23\u0e30\u0e1a\u0e1a\u0e40\u0e1b\u0e25\u0e35\u0e48\u0e22\u0e19\u0e23\u0e2b\u0e31\u0e2a\u0e22\u0e31\u0e07\u0e44\u0e21\u0e48\u0e1e\u0e23\u0e49\u0e2d\u0e21 \u0e01\u0e23\u0e38\u0e13\u0e32\u0e41\u0e08\u0e49\u0e07\u0e1c\u0e39\u0e49\u0e14\u0e39\u0e41\u0e25";
    switch (result) {
    case gspassword::OK: text=L"\u0e40\u0e1b\u0e25\u0e35\u0e48\u0e22\u0e19\u0e23\u0e2b\u0e31\u0e2a\u0e1c\u0e48\u0e32\u0e19\u0e2a\u0e33\u0e40\u0e23\u0e47\u0e08 \u0e40\u0e02\u0e49\u0e32\u0e2a\u0e39\u0e48\u0e23\u0e30\u0e1a\u0e1a\u0e14\u0e49\u0e27\u0e22\u0e23\u0e2b\u0e31\u0e2a\u0e43\u0e2b\u0e21\u0e48\u0e44\u0e14\u0e49\u0e40\u0e25\u0e22"; ReturnToSource(); break;
    case gspassword::BAD_CREDENTIALS: text=L"ID \u0e2b\u0e23\u0e37\u0e2d\u0e23\u0e2b\u0e31\u0e2a\u0e1b\u0e31\u0e08\u0e08\u0e38\u0e1a\u0e31\u0e19\u0e44\u0e21\u0e48\u0e16\u0e39\u0e01\u0e15\u0e49\u0e2d\u0e07 \u0e2b\u0e23\u0e37\u0e2d\u0e1a\u0e31\u0e0d\u0e0a\u0e35\u0e43\u0e0a\u0e49\u0e44\u0e21\u0e48\u0e44\u0e14\u0e49"; break;
    case gspassword::ONLINE_ACCOUNT: text=L"\u0e01\u0e23\u0e38\u0e13\u0e32\u0e2d\u0e2d\u0e01\u0e08\u0e32\u0e01\u0e40\u0e01\u0e21\u0e17\u0e38\u0e01\u0e15\u0e31\u0e27\u0e02\u0e2d\u0e07\u0e1a\u0e31\u0e0d\u0e0a\u0e35\u0e19\u0e35\u0e49\u0e01\u0e48\u0e2d\u0e19\u0e40\u0e1b\u0e25\u0e35\u0e48\u0e22\u0e19\u0e23\u0e2b\u0e31\u0e2a"; break;
    case gspassword::RATE_LIMIT: text=L"\u0e17\u0e33\u0e23\u0e32\u0e22\u0e01\u0e32\u0e23\u0e16\u0e35\u0e48\u0e40\u0e01\u0e34\u0e19\u0e44\u0e1b \u0e01\u0e23\u0e38\u0e13\u0e32\u0e23\u0e2d 1 \u0e19\u0e32\u0e17\u0e35\u0e41\u0e25\u0e49\u0e27\u0e25\u0e2d\u0e07\u0e43\u0e2b\u0e21\u0e48"; break;
    case gspassword::INVALID_INPUT: text=L"\u0e02\u0e49\u0e2d\u0e21\u0e39\u0e25\u0e44\u0e21\u0e48\u0e16\u0e39\u0e01\u0e15\u0e49\u0e2d\u0e07 \u0e01\u0e23\u0e38\u0e13\u0e32\u0e15\u0e23\u0e27\u0e08\u0e23\u0e2b\u0e31\u0e2a\u0e43\u0e2b\u0e21\u0e48\u0e41\u0e25\u0e30\u0e22\u0e37\u0e19\u0e22\u0e31\u0e19\u0e23\u0e2b\u0e31\u0e2a"; break;
    }
    if (m_status && result!=gspassword::OK) m_status->SetOneLineText(gsfeature::Thai(L"\u0e44\u0e21\u0e48\u0e2a\u0e33\u0e40\u0e23\u0e47\u0e08 \u0e01\u0e23\u0e38\u0e13\u0e32\u0e15\u0e23\u0e27\u0e08\u0e02\u0e49\u0e2d\u0e21\u0e39\u0e25\u0e41\u0e25\u0e49\u0e27\u0e25\u0e2d\u0e07\u0e43\u0e2b\u0e21\u0e48").c_str());
    m_pInterface->DoModal(gsfeature::Thai(text).c_str());
}
void CChangePasswordPage::ClearPasswords() {
    if (!m_pEditBoxMan) return;
    m_pEditBoxMan->ClearEdit(CHANGEPASS_EDIT_PW2);
    m_pEditBoxMan->ClearEdit(CHANGEPASS_EDIT_NPW);
    m_pEditBoxMan->ClearEdit(CHANGEPASS_EDIT_RPW2);
}
void CChangePasswordPage::ReturnToSource() {
    UIGUID source=m_returnPage;
    m_pInterface->UiHideGroup(CHANGEPASS_PAGE,true);
    if (source==LOGIN_PAGE) m_pInterface->ToLoginPage(CHANGEPASS_PAGE);
    else m_pInterface->UiShowGroupFocus(source,true);
}
void CChangePasswordPage::ResetAll() {
    m_pending=false; m_nonce=0;
    m_pEditBoxMan->EndEdit(); ClearPasswords(); m_pEditBoxMan->ClearEdit(CHANGEPASS_EDIT_OPW);
    m_pEditBoxMan->Init(); m_pEditBoxMan->BeginEdit();
    if (m_pEditBoxMan->IsMODE_NATIVE()) m_pEditBoxMan->DoMODE_TOGGLE();
    m_status->SetOneLineText(gsfeature::Thai(L"\u0e23\u0e2b\u0e31\u0e2a\u0e43\u0e2b\u0e21\u0e48 4-16 \u0e15\u0e31\u0e27 \u0e44\u0e21\u0e48\u0e21\u0e35\u0e0a\u0e48\u0e2d\u0e07\u0e27\u0e48\u0e32\u0e07").c_str());
}
void CChangePasswordPage::SetVisibleSingle(BOOL visible) {
    CUIGroup::SetVisibleSingle(visible);
    if (!m_pEditBoxMan) return;
    if (visible) ResetAll();
    else { m_pending=false; m_nonce=0; m_pEditBoxMan->EndEdit(); ClearPasswords(); }
}
void CChangePasswordPage::SetCharToEditBox(TCHAR key) {
    if (!m_pEditBoxMan || m_pending) return;
    UIGUID id=m_pEditBoxMan->GetBeginEditBox(); CString value=m_pEditBoxMan->GetEditString(id); value+=key;
    m_pEditBoxMan->SetEditString(id,value);
}
void CChangePasswordPage::DelCharToEditBox() {
    if (!m_pEditBoxMan || m_pending) return;
    UIGUID id=m_pEditBoxMan->GetBeginEditBox(); CString value=m_pEditBoxMan->GetEditString(id);
    if (!value.IsEmpty()) m_pEditBoxMan->SetEditString(id,value.Left(value.GetLength()-1));
}
void CChangePasswordPage::GoNextTab() { if (m_pEditBoxMan && !m_pending) m_pEditBoxMan->GoNextTab(); }
