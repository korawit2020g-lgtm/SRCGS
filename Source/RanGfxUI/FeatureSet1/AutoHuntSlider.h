#pragma once
#include "AutoHuntUiRules.h"

// Native UI group with diffuse quads: no new atlas files or engine changes.
class CGsAutoHuntSlider : public CUIGroup {
    CUIControl* m_fill;CUIControl* m_thumb;CBasicTextBoxEx* m_valueText;
    gsautohunt::UiSliderGesture m_gesture;
    int m_low,m_high,m_value;bool m_editable,m_percent;
    CUIControl* Quad(D3DCOLOR color){
        CUIControl* quad=new CUIControl(m_pEngineDevice);
        quad->CreateSub(this,"FRIEND_LIST_TEXTBOX",UI_FLAG_DEFAULT);
        quad->SetUseRender(TRUE);quad->SetDiffuse(color);quad->SetNoMessage(TRUE);RegisterControl(quad);return quad;
    }
    CUIControl* m_track;
    void DrawValue(){
        if(!m_valueText)return;char text[32];std::snprintf(text,sizeof(text),m_percent?"%d%%":"%d",m_value);
        m_valueText->SetText(text,m_editable?NS_UITEXTCOLOR::PALEGREEN:NS_UITEXTCOLOR::LIGHTGREY);
        const UIRECT rect=GetGlobalPos();const float span=(std::max)(1.f,rect.sizeX-10);
        const float percent=m_high>m_low?static_cast<float>(m_value-m_low)/(m_high-m_low):0;
        m_track->SetGlobalPos(UIRECT(rect.left,rect.top+16,rect.sizeX,6));
        m_fill->SetGlobalPos(UIRECT(rect.left,rect.top+16,5+span*percent,6));
        m_thumb->SetGlobalPos(UIRECT(rect.left+span*percent,rect.top+13,10,11));
        m_fill->SetDiffuse(m_editable?D3DCOLOR_ARGB(255,104,169,112):D3DCOLOR_ARGB(255,84,90,97));
        m_thumb->SetDiffuse(m_editable?D3DCOLOR_ARGB(255,231,196,124):D3DCOLOR_ARGB(255,126,130,136));
    }
public:
    CGsAutoHuntSlider(EngineDeviceMan* device):CUIGroup(device),m_fill(NULL),m_thumb(NULL),m_valueText(NULL),
        m_low(0),m_high(0),m_value(0),m_editable(false),m_percent(false),m_track(NULL){}
    void CreateSkin(bool percent){
        m_percent=percent;m_track=Quad(D3DCOLOR_ARGB(255,61,68,78));
        m_fill=Quad(D3DCOLOR_ARGB(255,104,169,112));m_thumb=Quad(D3DCOLOR_ARGB(255,231,196,124));
        m_valueText=gsfeature::Text(this,m_pEngineDevice,NO_ID,0,0,GetLocalPos().sizeX,14);
        m_valueText->SetTextAlign(TEXT_ALIGN_CENTER_X);DrawValue();
    }
    void CancelDrag(){m_gesture.dragging=false;if(IsExclusiveSelfControl())ResetExclusiveControl();}
    void Configure(const gsautohunt::UiSliderRange& range,bool editable){
        m_low=range.low;m_high=range.high;m_value=gsautohunt::Clamp(range.value,m_low,m_high);m_editable=editable;
        if(!editable)CancelDrag();DrawValue();
    }
    bool IsEnable()const{return m_editable;}
    bool Dragging()const{return m_gesture.dragging;}
    int Value()const{return m_value;}
    void SetVisibleSingle(BOOL visible)override{if(!visible)CancelDrag();CUIGroup::SetVisibleSingle(visible);}
    void Update(int x,int y,BYTE lb,BYTE mb,BYTE rb,int scroll,float elapsed,BOOL first)override{
        if(!IsVisible()){CancelDrag();return;}
        CUIGroup::Update(x,y,lb,mb,rb,scroll,elapsed,first);
        const DWORD msg=GetMessageEx();const bool wasDragging=Dragging();
        const bool inside=first&&CHECK_MOUSE_IN(msg)!=FALSE;
        const bool apply=m_gesture.Update(inside,(msg&UIMSG_LB_DOWN)!=0,CHECK_LB_DOWN_LIKE(msg)!=FALSE||CHECK_LB_DRAG_LIKE(msg)!=FALSE,
            CHECK_LB_UP_LIKE(msg)!=FALSE,true,m_editable&&(first||IsExclusiveSelfControl()));
        if(!wasDragging&&Dragging())SetExclusiveControl();
        if(inside||wasDragging||Dragging())NSGUI::SetCharMoveBlock();
        if(apply){const UIRECT rect=GetGlobalPos();
            m_value=gsautohunt::SliderValue((x-rect.left-5)/(std::max)(1.f,rect.sizeX-10),m_low,m_high);}
        if(wasDragging&&!Dragging())CancelDrag();DrawValue();
    }
};
