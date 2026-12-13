#pragma once
#include "../../RanLogic/FeatureSet1/WindowLayout.h"
#include "../../RanLogic/FeatureSet1/ThaiText.h"
#include "../../EngineLib/GUInterface/BasicTextBoxEx.h"
#include "../../EngineLib/GUInterface/BasicTextButton.h"
#include "../../EngineLib/DxTools/DxFontMan.h"

namespace gsfeature {
enum { GIFT_WINDOW_ID=20000, BOSS_WINDOW_ID=20001, BOSS_HUD_BUTTON_ID=20002,
    AUTO_WINDOW_ID=20003, AUTO_HUD_BUTTON_ID=20004, AUTO_AREA_ID=20005,
    AUTO_POTION_WINDOW_ID=20010, AUTO_POTION_GEAR_ID=20011, GM_FAKE_WINDOW_ID=20012 };
inline UIRECT UiRect(const WindowRect& rect){return UIRECT(rect.x,rect.y,rect.w,rect.h);}
inline void Place(CUIGroup* control,const UIRECT& rect) {
    const UIRECT before=control->GetLocalPos();const WORD flags=control->GetAlignFlag();
    control->SetAlignFlag(UI_FLAG_XSIZE|UI_FLAG_YSIZE);
    control->AlignSubControl(before,UIRECT(before.left,before.top,rect.sizeX,rect.sizeY));
    control->SetAlignFlag(flags);control->SetLocalPos(rect);control->SetGlobalPos(rect);
}
inline void Fill(CUIGroup* parent,EngineDeviceMan* device,const UIRECT& rect,D3DCOLOR color) {
    CUIControl* fill=new CUIControl(device);
    // Native untextured diffuse quad; no dependency on transparent atlas pixels.
    fill->CreateSub(parent,"FRIEND_LIST_TEXTBOX",UI_FLAG_DEFAULT);
    fill->SetLocalPos(rect);fill->SetUseRender(TRUE);fill->SetDiffuse(color);
    fill->SetNoMessage(TRUE);parent->RegisterControl(fill);
}
inline void Panel(CUIGroup* parent,EngineDeviceMan* device,float x,float y,float width,float height) {
    Fill(parent,device,UIRECT(x,y,width,height),D3DCOLOR_ARGB(255,73,79,89));
    Fill(parent,device,UIRECT(x+1,y+1,width-2,height-2),D3DCOLOR_ARGB(255,32,36,42));
}
inline void Panel(CUIGroup* parent,EngineDeviceMan* device,const WindowRect& rect) {
    Panel(parent,device,rect.x,rect.y,rect.w,rect.h);
}
inline void Shell(CUIGroup* parent,EngineDeviceMan* device,float width,float height) {
    Fill(parent,device,UIRECT(3,23,width-6,height-26),D3DCOLOR_ARGB(255,23,26,31));
    Fill(parent,device,UIRECT(3,23,width-6,2),D3DCOLOR_ARGB(255,168,132,69));
}
inline CBasicTextButton* Button(CUIGroup* parent,EngineDeviceMan* device,UIGUID id,
    float x,float y,float width,const std::string& label) {
    CBasicTextButton* control=new CBasicTextButton(device);
    control->CreateSub(parent,"BASIC_TEXT_BUTTON22",UI_FLAG_XSIZE,id);
    control->CreateBaseButton("BASIC_TEXT_BUTTON22",CBasicTextButton::SIZE22,CBasicButton::CLICK_FLIP,label.c_str());
    Place(control,UIRECT(x,y,width,22));
    // Re-layout text AFTER expanding the native button, otherwise long labels are cut.
    control->SetOneLineText(label.c_str());parent->RegisterControl(control);return control;
}
inline CBasicTextBoxEx* Text(CUIGroup* parent,EngineDeviceMan* device,UIGUID id,
    float x,float y,float width,float height,bool sensitive=false,int fontSize=9) {
    CBasicTextBoxEx* control=new CBasicTextBoxEx(device);
    control->CreateSub(parent,"FRIEND_LIST_TEXTBOX",UI_FLAG_DEFAULT,id);
    control->SetLocalPos(UIRECT(x,y,width,height));
    control->SetFont(device->LoadFont(_DEFAULT_FONT,fontSize,_DEFAULT_FONT_FLAG));
    control->SetTextAlign(TEXT_ALIGN_LEFT);control->SetLineInterval(4.0f);control->SetLimitLine(10000);
    control->SetSensitive(sensitive);
    if(sensitive){control->CreateMouseOver(D3DCOLOR_ARGB(70,177,145,76));control->CreateMouseClick(D3DCOLOR_ARGB(100,177,145,76));}
    else control->SetNoMessage(TRUE);
    parent->RegisterControl(control);return control;
}
inline void Heading(CUIGroup* parent,EngineDeviceMan* device,const WindowRect& panel,const std::string& label) {
    Fill(parent,device,UIRECT(panel.x+1,panel.y+1,panel.w-2,26),D3DCOLOR_ARGB(255,44,49,57));
    Text(parent,device,NO_ID,panel.x+10,panel.y+5,panel.w-20,20)->SetText(label.c_str(),D3DCOLOR_ARGB(255,230,192,115));
}
}
