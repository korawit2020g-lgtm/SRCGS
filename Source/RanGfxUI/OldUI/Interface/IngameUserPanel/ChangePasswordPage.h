#pragma once
#include "../../Util/UIOuterWindow.h"

class CUIEditBoxMan;
class GLGaeaClient;
class COuterInterface;

class CChangePasswordPage : public CUIOuterWindow {
    enum { CHANGEPASS_OK=ET_CONTROL_NEXT, CHANGEPASS_CANCEL, CHANGEPASS_EDIT_MAN,
        CHANGEPASS_EDIT_OPW, CHANGEPASS_EDIT_NPW, CHANGEPASS_EDIT_PW2, CHANGEPASS_EDIT_RPW2, CHANGEPASS_EDIT_CP };
public:
    static int nLIMIT_OPW,nLIMIT_NPW,nLIMIT_PW2,nLIMIT_RPW2,nLIMIT_CP;
    CChangePasswordPage(GLGaeaClient*,COuterInterface*,EngineDeviceMan*);
    virtual ~CChangePasswordPage();
    void CreateSubControl();
    virtual void Update(int,int,BYTE,BYTE,BYTE,int,float,BOOL);
    virtual void TranslateUIMessage(UIGUID,DWORD);
    virtual void SetVisibleSingle(BOOL);
    void SetReturnPage(UIGUID page) { m_returnPage=page; }
    void ReceiveResult(ULONGLONG nonce,int result);
    void ResetAll();
    void SetCharToEditBox(TCHAR);
    void DelCharToEditBox();
    void GoNextTab();
private:
    void ReturnToSource();
    void ClearPasswords();
    GLGaeaClient* m_pGaeaClient;
    CUIEditBoxMan* m_pEditBoxMan;
    CBasicTextBox* m_status;
    UIGUID m_returnPage;
    bool m_pending;
    ULONGLONG m_nonce;
    DWORD m_sentAt;
};
