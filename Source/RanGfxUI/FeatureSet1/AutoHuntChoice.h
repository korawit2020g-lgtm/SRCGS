#pragma once
#include "AutoHuntUiRules.h"
#include "ClassicUiSkin.h"

// Competition-style native atlas button / checkbox. Input is handled by
// the window's guarded router, never by an unconditional broadcast release.
class CGsAutoHuntChoice : public CUIGroup {
    gsfeature::ClassicButtonImage *m_up,*m_down;
    CUIControl *m_box,*m_check,*m_stateLine;
    CBasicTextBoxEx* m_text;
    bool m_enabled,m_checkbox,m_checked;
    gsautohunt::UiButtonGesture m_gesture;bool m_clicked;
    D3DCOLOR m_tone;
    gsfeature::ClassicButtonImage* Image(bool pressed){auto* image=new gsfeature::ClassicButtonImage(m_pEngineDevice);
        image->CreateSub(this,"FRIEND_LIST_TEXTBOX",UI_FLAG_DEFAULT);image->CreateSkin(pressed);RegisterControl(image);return image;}
    CUIControl* Quad(){
        auto* q=new CUIControl(m_pEngineDevice);q->CreateSub(this,"FRIEND_LIST_TEXTBOX",UI_FLAG_DEFAULT);
        q->SetUseRender(TRUE);q->SetNoMessage(TRUE);RegisterControl(q);return q;
    }
    void Draw(){
        if(!m_text)return;const UIRECT r=GetGlobalPos();
        const bool pressed=m_enabled&&m_gesture.pressed;
        m_up->Paint(r,m_enabled);m_down->Paint(r,m_enabled);
        m_up->SetVisibleSingle(!pressed);m_down->SetVisibleSingle(pressed);
        gsfeature::PlaceAbsolute(m_stateLine,UIRECT(r.left+7,r.top+20,r.sizeX-14,1));
        m_stateLine->SetDiffuse(m_enabled?m_tone:0xFF555555);
        m_box->SetVisibleSingle(m_checkbox);m_check->SetVisibleSingle(m_checkbox&&m_checked);
        if(m_checkbox){gsfeature::PlaceAbsolute(m_box,UIRECT(r.left+7,r.top+4,14,14));m_box->SetDiffuse(0xFFADB8C6);
            gsfeature::PlaceAbsolute(m_check,UIRECT(r.left+10,r.top+7,8,8));m_check->SetDiffuse(m_enabled?0xFF34D5A0:0xFF7A858F);}
        gsfeature::PlaceAbsolute(m_text,UIRECT(r.left+(m_checkbox?25:5),r.top+(pressed?4:3),r.sizeX-(m_checkbox?30:10),16));
    }
public:
    CGsAutoHuntChoice(EngineDeviceMan* device):CUIGroup(device),m_up(NULL),m_down(NULL),m_box(NULL),m_check(NULL),m_stateLine(NULL),
        m_text(NULL),m_enabled(true),m_checkbox(false),m_checked(false),m_clicked(false),m_tone(0xFF8192A6){}
    void CreateSkin(bool checkbox=false){m_checkbox=checkbox;m_up=Image(false);m_down=Image(true);m_stateLine=Quad();m_box=Quad();m_check=Quad();
        m_text=gsfeature::Text(this,m_pEngineDevice,NO_ID,0,0,GetLocalPos().sizeX,16);
        m_text->SetTextAlign(checkbox?TEXT_ALIGN_LEFT:TEXT_ALIGN_CENTER_X);Draw();}
    void SetOneLineText(const std::string& label){m_text->SetText(label.c_str(),m_enabled?NS_UITEXTCOLOR::WHITE:NS_UITEXTCOLOR::LIGHTGREY);Draw();}
    bool IsEnable()const{return m_enabled;}
    void SetGlobalPos(const UIRECT& rect)override{CUIGroup::SetGlobalPos(rect);Draw();}
    void SetGlobalPos(const D3DXVECTOR2& position)override{CUIGroup::SetGlobalPos(position);Draw();}
    void SetEnable(bool enabled){m_enabled=enabled;if(!enabled){m_gesture.pressed=false;m_clicked=false;}Draw();}
    bool Clicked()const{return m_clicked;}
    void SetVisibleSingle(BOOL visible)override{if(!visible){m_gesture.pressed=false;m_clicked=false;}CUIGroup::SetVisibleSingle(visible);}
    void Tone(D3DCOLOR tone){m_tone=tone;Draw();}
    void Check(bool checked){m_checked=checked;Tone(checked?0xFF56DFA0:0xFF788492);}
    void Update(int x,int y,BYTE lb,BYTE mb,BYTE rb,int scroll,float elapsed,BOOL first)override{
        if(!IsVisible())return;CUIGroup::Update(x,y,lb,mb,rb,scroll,elapsed,first);Draw();
        const DWORD msg=GetMessageEx();m_clicked=m_gesture.Update(first&&CHECK_MOUSE_IN(msg)!=FALSE,
            (msg&UIMSG_LB_DOWN)!=0,CHECK_LB_DOWN_LIKE(msg)!=FALSE||CHECK_LB_DRAG_LIKE(msg)!=FALSE,
            CHECK_LB_UP_LIKE(msg)!=FALSE,true,m_enabled);
        if(first&&CHECK_MOUSE_IN(GetMessageEx()))NSGUI::SetCharMoveBlock();
    }
};
