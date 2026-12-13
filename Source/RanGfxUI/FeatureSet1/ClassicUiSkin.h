#pragma once
#include "WindowStyle.h"
#include "NativeUiGeometry.h"
#include "../../EngineLib/GUInterface/BasicLineBoxSmart.h"
#include "../../EngineLib/GUInterface/BasicTextBox.h"

namespace gsfeature {
// Same native atlas controls as the 22px Competition join/close buttons.
class ClassicButtonImage : public CUIGroup {
    CUIControl* m_parts[3];
public:
    ClassicButtonImage(EngineDeviceMan* device):CUIGroup(device){for(auto& part:m_parts)part=NULL;}
    void CreateSkin(bool pressed){
        SetNoMessage(TRUE);
        const char* normal[]={"BASIC_TEXT_BUTTON_IMAGE_LEFT22","BASIC_TEXT_BUTTON_IMAGE_CENTER22","BASIC_TEXT_BUTTON_IMAGE_RIGHT22"};
        const char* down[]={"BASIC_TEXT_BUTTON_IMAGE_LEFT_F22","BASIC_TEXT_BUTTON_IMAGE_CENTER_F22","BASIC_TEXT_BUTTON_IMAGE_RIGHT_F22"};
        for(int i=0;i<3;++i){m_parts[i]=new CUIControl(m_pEngineDevice);
            m_parts[i]->CreateSub(this,pressed?down[i]:normal[i],UI_FLAG_DEFAULT);
            m_parts[i]->SetNoMessage(TRUE);RegisterControl(m_parts[i]);}
    }
    void Paint(const UIRECT& r,bool enabled){
        PlaceAbsolute(this,r);
        for(int i=0;i<3;++i){const WindowRect part=ClassicButtonSlice(i,r.sizeX);
            PlaceAbsolute(m_parts[i],UIRECT(r.left+part.x,r.top+part.y,part.w,part.h));
            m_parts[i]->SetDiffuse(enabled?0xFFFFFFFF:0xFF888888);}
    }
};
class ClassicPanel : public CUIGroup {
    CBasicLineBoxSmart* m_frame;
public:
    ClassicPanel(EngineDeviceMan* device):CUIGroup(device),m_frame(NULL){}
    void CreateSkin(bool outer=false){
        SetNoMessage(TRUE);m_frame=new CBasicLineBoxSmart(m_pEngineDevice);
        m_frame->CreateSub(this,"FRIEND_LIST_TEXTBOX",UI_FLAG_DEFAULT);
        m_frame->CreateSubControl(outer?"COMPETITION_OBJECT_PAGE_LINEBOX_TEXINFO":"COMPETITION_CTF_PAGE_INFO_LINEBOX_TEXINFO_W_BLACK");
        m_frame->SetNoMessage(TRUE);RegisterControl(m_frame);
    }
    void Paint(const UIRECT& r,D3DCOLOR color=0xFFFFFFFF){
        PlaceAbsolute(this,r);PlaceAbsolute(m_frame,r);m_frame->SetDiffuse(color);
    }
};
inline ClassicPanel* CompetitionPanel(CUIGroup* parent,EngineDeviceMan* device,const WindowRect& r,bool outer=false){
    auto* panel=new ClassicPanel(device);panel->CreateSub(parent,"FRIEND_LIST_TEXTBOX",UI_FLAG_DEFAULT);
    panel->CreateSkin(outer);parent->RegisterControl(panel);
    const auto origin=parent->GetGlobalPos();panel->Paint(UIRECT(origin.left+r.x,origin.top+r.y,r.w,r.h));return panel;
}
// Keep the Thai label at the final button width, rather than the 55px XML
// template used while constructing CBasicTextButton's private text child.
class ClassicTextButton : public CBasicTextButton {
    CBasicTextBox* m_labelBox;
    void LayoutLabel(){if(!m_labelBox)return;const UIRECT r=GetGlobalPos();
        PlaceAbsolute(m_labelBox,UIRECT(r.left+6,r.top+3,r.sizeX-12,16));}
public:
    ClassicTextButton(EngineDeviceMan* device):CBasicTextButton(device),m_labelBox(NULL){}
    void FullLabel(const std::string& label){
        for(auto* child:m_ControlContainer.GetControl()){
            auto* text=dynamic_cast<CBasicTextBox*>(child);if(!text)continue;
            m_labelBox=text;LayoutLabel();text->SetTextAlign(TEXT_ALIGN_CENTER_X);
            text->SetAutoChangeFontSize(false);text->ClearText();
            text->AddOneLineText(label.c_str(),false,NS_UITEXTCOLOR::WHITE);break;}
    }
    void SetGlobalPos(const UIRECT& r)override{CBasicTextButton::SetGlobalPos(r);LayoutLabel();}
    void SetGlobalPos(const D3DXVECTOR2& r)override{CBasicTextButton::SetGlobalPos(r);LayoutLabel();}
};
inline CBasicTextButton* CompetitionButton(CUIGroup* parent,EngineDeviceMan* device,UIGUID id,
    float x,float y,float width,const std::string& label){
    auto* button=new ClassicTextButton(device);
    button->CreateSub(parent,"BASIC_TEXT_BUTTON22",UI_FLAG_XSIZE,id);
    button->CreateBaseButton("BASIC_TEXT_BUTTON22",CBasicTextButton::SIZE22,CBasicButton::CLICK_FLIP,label.c_str(),_DEFAULT_FONT_FLAG);
    Place(button,UIRECT(x,y,width,22));button->FullLabel(label);parent->RegisterControl(button);return button;
}
}
