#include "../../RanLogicClient/Macro/AutoPotionRuntime.h"
#include "AutoPotionLayout.h"
#include "AutoPotionGearGlyph.h"
#include "../OldUI/Interface/BasicPotionTray.h"
#include "AutoHuntChoice.h"
#include "AutoHuntSlider.h"

class CGsAutoPotionWindow : public CUIWindowEx {
    enum {SLIDER0=ID_NEXT+10,SLIDER1,SLIDER2,TOGGLE,SAVE,CLOSE};
    CGsAutoHuntSlider* m_sliders[3];
    CGsAutoHuntChoice* m_actions[3];
    CBasicTextBoxEx* m_status;CBasicTextBoxEx* m_notice;
    gsfeature::ClassicPanel* m_panel;
    bool m_dragRelease;float m_refresh;double m_noticeUntil;
    std::string m_noticeText;D3DCOLOR m_noticeColor;
    CGsAutoHuntChoice* Action(UIGUID id,const gsfeature::WindowRect& rect,const std::string& label){
        auto* button=new CGsAutoHuntChoice(m_pEngineDevice);
        button->CreateSub(this,"FRIEND_LIST_TEXTBOX",UI_FLAG_DEFAULT,id);
        button->SetLocalPos(gsfeature::UiRect(rect));button->CreateSkin();button->SetOneLineText(label);
        RegisterControl(button);return button;
    }
    void Paint(){
        const auto origin=GetGlobalPos();
        m_panel->Paint(UIRECT(origin.left+7,origin.top+28,346,202));
    }
    std::string LiveNotice(D3DCOLOR& color)const{
        const auto& runtime=gsautopotion::Runtime::Get();const auto& state=runtime.Status();
        color=NS_UITEXTCOLOR::LIGHTGREY;
        if(state=="Waiting: no available healing potion") {color=NS_UITEXTCOLOR::LIGHTYELLOW;return gsfeature::Thai(L"\u0e22\u0e31\u0e07\u0e44\u0e21\u0e48\u0e21\u0e35\u0e22\u0e32\u0e17\u0e35\u0e48\u0e1e\u0e23\u0e49\u0e2d\u0e21\u0e43\u0e0a\u0e49\u0e43\u0e19\u0e0a\u0e48\u0e2d\u0e07 Q/W/E\n\u0e15\u0e23\u0e27\u0e08\u0e22\u0e32 \u0e08\u0e33\u0e19\u0e27\u0e19\u0e17\u0e35\u0e48\u0e40\u0e2b\u0e25\u0e37\u0e2d \u0e41\u0e25\u0e30\u0e40\u0e07\u0e37\u0e48\u0e2d\u0e19\u0e44\u0e02\u0e01\u0e32\u0e23\u0e43\u0e0a\u0e49");}
        if(state=="Waiting: install matching FieldServer for AutoPotion") {color=NS_UITEXTCOLOR::RED;return gsfeature::Thai(L"\u0e22\u0e31\u0e07\u0e44\u0e21\u0e48\u0e44\u0e14\u0e49\u0e23\u0e31\u0e1a\u0e1c\u0e25\u0e01\u0e32\u0e23\u0e43\u0e0a\u0e49\u0e22\u0e32\n\u0e43\u0e2b\u0e49\u0e2d\u0e31\u0e1b\u0e40\u0e14\u0e15 FieldServer \u0e43\u0e2b\u0e49\u0e15\u0e23\u0e07\u0e01\u0e31\u0e1a Client");}
        if(state=="Waiting: server rejected potion; retrying automatically") {color=NS_UITEXTCOLOR::LIGHTYELLOW;return gsfeature::Thai(L"\u0e40\u0e0b\u0e34\u0e23\u0e4c\u0e1f\u0e40\u0e27\u0e2d\u0e23\u0e4c\u0e22\u0e31\u0e07\u0e44\u0e21\u0e48\u0e2d\u0e19\u0e38\u0e0d\u0e32\u0e15\u0e43\u0e2b\u0e49\u0e43\u0e0a\u0e49\u0e22\u0e32\n\u0e23\u0e30\u0e1a\u0e1a\u0e08\u0e30\u0e25\u0e2d\u0e07\u0e43\u0e2b\u0e21\u0e48\u0e42\u0e14\u0e22\u0e2d\u0e31\u0e15\u0e42\u0e19\u0e21\u0e31\u0e15\u0e34");}
        if(state=="Waiting: potion confirmation") {color=NS_UITEXTCOLOR::LIGHTYELLOW;return gsfeature::Thai(L"\u0e2a\u0e48\u0e07\u0e43\u0e0a\u0e49\u0e22\u0e32\u0e41\u0e25\u0e49\u0e27 \u0e23\u0e2d\u0e1c\u0e25\u0e08\u0e32\u0e01\u0e40\u0e0b\u0e34\u0e23\u0e4c\u0e1f\u0e40\u0e27\u0e2d\u0e23\u0e4c\n\u0e44\u0e21\u0e48\u0e2a\u0e48\u0e07\u0e0b\u0e49\u0e33\u0e23\u0e30\u0e2b\u0e27\u0e48\u0e32\u0e07\u0e23\u0e2d\u0e1c\u0e25");}
        if(state=="Waiting: native item restrictions") {color=NS_UITEXTCOLOR::LIGHTYELLOW;return gsfeature::Thai(L"\u0e23\u0e2d: \u0e15\u0e34\u0e14\u0e02\u0e49\u0e2d\u0e08\u0e33\u0e01\u0e31\u0e14\u0e01\u0e32\u0e23\u0e43\u0e0a\u0e49\u0e22\u0e32\n\u0e01\u0e33\u0e25\u0e31\u0e07\u0e15\u0e23\u0e27\u0e08\u0e43\u0e2b\u0e21\u0e48\u0e42\u0e14\u0e22\u0e2d\u0e31\u0e15\u0e42\u0e19\u0e21\u0e31\u0e15\u0e34");}
        if(state=="Waiting: character / item restrictions") {color=NS_UITEXTCOLOR::LIGHTYELLOW;return gsfeature::Thai(L"\u0e23\u0e2d: \u0e2a\u0e16\u0e32\u0e19\u0e30\u0e15\u0e31\u0e27\u0e25\u0e30\u0e04\u0e23\u0e22\u0e31\u0e07\u0e43\u0e0a\u0e49\u0e22\u0e32\u0e44\u0e21\u0e48\u0e44\u0e14\u0e49\n\u0e01\u0e33\u0e25\u0e31\u0e07\u0e15\u0e23\u0e27\u0e08\u0e43\u0e2b\u0e21\u0e48\u0e42\u0e14\u0e22\u0e2d\u0e31\u0e15\u0e42\u0e19\u0e21\u0e31\u0e15\u0e34");}
        return gsfeature::Thai(runtime.Enabled()?L"\u0e40\u0e25\u0e37\u0e2d\u0e01\u0e22\u0e32\u0e40\u0e09\u0e1e\u0e32\u0e30\u0e08\u0e32\u0e01\u0e0a\u0e48\u0e2d\u0e07 Q/W/E\n0% = \u0e1b\u0e34\u0e14\u0e01\u0e32\u0e23\u0e1f\u0e37\u0e49\u0e19\u0e1f\u0e39\u0e04\u0e48\u0e32\u0e19\u0e31\u0e49\u0e19":L"\u0e1b\u0e34\u0e14\u0e23\u0e30\u0e1a\u0e1a\u0e1b\u0e31\u0e4a\u0e21\u0e22\u0e32\u0e2d\u0e31\u0e15\u0e42\u0e19\u0e21\u0e31\u0e15\u0e34\n\u0e01\u0e14\u0e40\u0e1b\u0e34\u0e14\u0e23\u0e30\u0e1a\u0e1a\u0e40\u0e1e\u0e37\u0e48\u0e2d\u0e40\u0e23\u0e34\u0e48\u0e21\u0e43\u0e0a\u0e49\u0e07\u0e32\u0e19");
    }
    void Refresh(){
        auto& runtime=gsautopotion::Runtime::Get();
        const bool enabled=runtime.Enabled();
        m_status->SetText(gsfeature::Thai(enabled?L"\u0e2a\u0e16\u0e32\u0e19\u0e30: \u0e40\u0e1b\u0e34\u0e14\u0e23\u0e30\u0e1a\u0e1a":
            L"\u0e2a\u0e16\u0e32\u0e19\u0e30: \u0e1b\u0e34\u0e14\u0e23\u0e30\u0e1a\u0e1a").c_str(),enabled?NS_UITEXTCOLOR::PALEGREEN:NS_UITEXTCOLOR::LIGHTGREY);
        m_actions[0]->SetOneLineText(gsfeature::Thai(enabled?L"\u0e1b\u0e34\u0e14\u0e23\u0e30\u0e1a\u0e1a":L"\u0e40\u0e1b\u0e34\u0e14\u0e23\u0e30\u0e1a\u0e1a"));
        m_actions[0]->Tone(enabled?0xFFFF8C7A:0xFF56DFA0);
        for(int kind=0;kind<3;++kind)m_sliders[kind]->Configure({0,100,runtime.Threshold(kind)},true);
        D3DCOLOR noticeColor=m_noticeColor;
        const std::string notice=gsautopotion::Now()<m_noticeUntil?m_noticeText:LiveNotice(noticeColor);
        // Native SetText discards embedded CR/LF, so add each logical line.
        m_notice->ClearText();
        for(std::size_t start=0;start<notice.size();){
            const auto end=notice.find('\n',start);
            m_notice->AddText(notice.substr(start,end==std::string::npos?end:end-start).c_str(),noticeColor);
            if(end==std::string::npos)break;start=end+1;
        }
        Paint();
    }
public:
    CGsAutoPotionWindow(CInnerInterface* ui,EngineDeviceMan* device):CUIWindowEx(ui,device),
        m_status(NULL),m_notice(NULL),m_panel(NULL),m_dragRelease(false),m_refresh(0),m_noticeUntil(0),m_noticeColor(NS_UITEXTCOLOR::LIGHTGREY){
        for(int kind=0;kind<3;++kind){m_sliders[kind]=NULL;m_actions[kind]=NULL;}
        m_noticeText=gsfeature::Thai(L"\u0e27\u0e32\u0e07\u0e22\u0e32\u0e17\u0e35\u0e48\u0e15\u0e49\u0e2d\u0e07\u0e01\u0e32\u0e23\u0e43\u0e0a\u0e49\u0e43\u0e19\u0e0a\u0e48\u0e2d\u0e07 Q/W/E\n\u0e22\u0e32\u0e23\u0e27\u0e21 HP/MP/SP \u0e43\u0e0a\u0e49\u0e44\u0e14\u0e49\u0e08\u0e32\u0e01\u0e0a\u0e48\u0e2d\u0e07\u0e40\u0e14\u0e35\u0e22\u0e27");
    }
    void CreateSubControl(){
        using namespace gsautopotion::ui;
        m_panel=new gsfeature::ClassicPanel(m_pEngineDevice);
        m_panel->CreateSub(this,"FRIEND_LIST_TEXTBOX",UI_FLAG_DEFAULT);m_panel->CreateSkin();RegisterControl(m_panel);
        const auto status=Status();m_status=gsfeature::Text(this,m_pEngineDevice,NO_ID,status.x,status.y,status.w,status.h);
        m_status->SetTextAlign(TEXT_ALIGN_CENTER_X);
        const char* names[]={"HP","MP","SP"};const D3DCOLOR colors[]={0xFFFF8C7A,0xFF85C9FF,0xFFFFD76A};
        for(int kind=0;kind<3;++kind){
            const auto label=Label(kind);gsfeature::Text(this,m_pEngineDevice,NO_ID,label.x,label.y,label.w,label.h)->SetText(names[kind],colors[kind]);
            const auto slider=Slider(kind);m_sliders[kind]=new CGsAutoHuntSlider(m_pEngineDevice);
            m_sliders[kind]->CreateSub(this,"FRIEND_LIST_TEXTBOX",UI_FLAG_DEFAULT,SLIDER0+kind);
            m_sliders[kind]->SetLocalPos(gsfeature::UiRect(slider));m_sliders[kind]->CreateSkin(true);RegisterControl(m_sliders[kind]);
        }
        const auto notice=Notice();m_notice=gsfeature::Text(this,m_pEngineDevice,NO_ID,notice.x,notice.y,notice.w,notice.h);
        m_notice->SetTextAlign(TEXT_ALIGN_CENTER_X);
        m_actions[0]=Action(TOGGLE,gsautopotion::ui::Action(0),"");
        m_actions[1]=Action(SAVE,gsautopotion::ui::Action(1),gsfeature::Thai(L"\u0e1a\u0e31\u0e19\u0e17\u0e36\u0e01"));
        m_actions[2]=Action(CLOSE,gsautopotion::ui::Action(2),gsfeature::Thai(L"\u0e1b\u0e34\u0e14"));
        Refresh();
    }
    void SetVisibleSingle(BOOL visible)override{
        if(!visible)for(auto* slider:m_sliders)if(slider)slider->CancelDrag();
        // Hiding/closing the panel never changes the independently owned runtime.
        CUIWindowEx::SetVisibleSingle(visible);
        if(visible&&m_status)Refresh();
    }
    void Update(int x,int y,BYTE lb,BYTE mb,BYTE rb,int scroll,float elapsed,BOOL first)override{
        if(!IsVisible())return;auto& runtime=gsautopotion::Runtime::Get();
        m_dragRelease=false;
        for(int kind=0;kind<3;++kind){m_dragRelease=m_dragRelease||m_sliders[kind]->Dragging();
            m_sliders[kind]->Configure({0,100,runtime.Threshold(kind)},true);}
        CUIWindowEx::Update(x,y,lb,mb,rb,scroll,elapsed,first);
        bool changed=false;
        for(int kind=0;kind<3;++kind)if(m_sliders[kind]->Value()!=runtime.Threshold(kind)){
            runtime.SetThreshold(kind,m_sliders[kind]->Value());changed=true;
        }
        if(changed){m_noticeText=gsfeature::Thai(L"\u0e1b\u0e23\u0e31\u0e1a\u0e04\u0e48\u0e32\u0e41\u0e25\u0e49\u0e27 \u0e01\u0e14\u0e1a\u0e31\u0e19\u0e17\u0e36\u0e01\u0e40\u0e1e\u0e37\u0e48\u0e2d\u0e40\u0e01\u0e47\u0e1a\u0e04\u0e48\u0e32");m_noticeColor=NS_UITEXTCOLOR::LIGHTYELLOW;m_noticeUntil=gsautopotion::Now()+3.0;}
        m_refresh+=elapsed;if(changed||m_refresh>=0.25f){m_refresh=0;Refresh();}else Paint();
        if(first&&CHECK_MOUSE_IN(GetMessageEx()))NSGUI::SetCharMoveBlock();
    }
    void TranslateUIMessage(UIGUID id,DWORD message)override{
        CUIWindowEx::TranslateUIMessage(id,message);
        if(m_dragRelease || id<TOGGLE || id>CLOSE || !CHECK_MOUSEIN_LBUPLIKE(message))return;
        const auto* button=m_actions[id-TOGGLE];if(!button->Clicked()||!button->IsEnable())return;
        auto& runtime=gsautopotion::Runtime::Get();
        if(id==CLOSE){m_pInterface->UiHideGroup(gsfeature::AUTO_POTION_WINDOW_ID);return;}
        if(id==TOGGLE){runtime.SetEnabled(!runtime.Enabled());
            m_noticeText=gsfeature::Thai(runtime.Enabled()?L"\u0e23\u0e30\u0e1a\u0e1a\u0e22\u0e31\u0e07\u0e17\u0e33\u0e07\u0e32\u0e19\u0e40\u0e21\u0e37\u0e48\u0e2d\u0e1b\u0e34\u0e14\u0e2b\u0e19\u0e49\u0e32\u0e15\u0e48\u0e32\u0e07":
                L"\u0e1b\u0e34\u0e14\u0e23\u0e30\u0e1a\u0e1a\u0e1b\u0e31\u0e4a\u0e21\u0e22\u0e32\u0e41\u0e25\u0e49\u0e27");m_noticeColor=NS_UITEXTCOLOR::LIGHTGREY;m_noticeUntil=gsautopotion::Now()+3.0;}
        if(id==SAVE){const bool saved=runtime.SaveSettings();
            m_noticeText=gsfeature::Thai(saved?L"\u0e1a\u0e31\u0e19\u0e17\u0e36\u0e01\u0e04\u0e48\u0e32\u0e41\u0e25\u0e49\u0e27":L"\u0e1a\u0e31\u0e19\u0e17\u0e36\u0e01\u0e44\u0e21\u0e48\u0e2a\u0e33\u0e40\u0e23\u0e47\u0e08");
            m_noticeColor=saved?NS_UITEXTCOLOR::PALEGREEN:NS_UITEXTCOLOR::RED;m_noticeUntil=gsautopotion::Now()+3.0;}
        Refresh();
    }
};

class CGsAutoPotionGear : public CUIGroup {
    CInnerInterface* m_interface;CBasicButton* m_icon;CUIGroup* m_symbol;gsautohunt::UiButtonGesture m_gesture;
public:
    CGsAutoPotionGear(CInnerInterface* ui,EngineDeviceMan* device):CUIGroup(device),m_interface(ui),m_icon(NULL),m_symbol(NULL){}
    void CreateSubControl(){
        m_icon=new CBasicButton(m_pEngineDevice);
        m_icon->CreateSub(this,"MACRO_OPTION_BUTTON_NORMAL",UI_FLAG_DEFAULT);
        m_icon->CreateFlip("MACRO_OPTION_BUTTON_OVER",CBasicButton::MOUSEIN_FLIP);
        m_icon->SetLocalPos(UIRECT(0,0,22,22));
        if(m_icon->GetFlipControl())m_icon->GetFlipControl()->SetLocalPos(UIRECT(0,0,22,22));
        m_icon->SetNoMessage(TRUE);RegisterControl(m_icon);
        m_symbol=new CUIGroup(m_pEngineDevice);
        m_symbol->CreateSub(m_icon,"FRIEND_LIST_TEXTBOX",UI_FLAG_DEFAULT);
        m_symbol->SetLocalPos(UIRECT(2,2,18,18));m_symbol->SetNoMessage(TRUE);
        for(int y=0;y<18;++y)for(int x=0;x<18;){
            if(!gsautopotion::ui::GearPixel(x,y)){++x;continue;}
            const int begin=x;while(x<18&&gsautopotion::ui::GearPixel(x,y))++x;
            gsfeature::Fill(m_symbol,m_pEngineDevice,UIRECT(static_cast<float>(begin),static_cast<float>(y),
                static_cast<float>(x-begin),1),0xFFFFFFFF);
        }
        m_icon->RegisterControl(m_symbol);
    }
    void Update(int x,int y,BYTE lb,BYTE mb,BYTE rb,int scroll,float elapsed,BOOL first)override{
        // Q/W/E/A/S/D belong to the nested potion tray, not SkillTrayTab.
        auto* skills=uiman::GetInnerUIMan().FindControl(QUICK_SKILL_TRAY_TAB_WINDOW);
        auto* left=m_interface->GetUILeftTopGroup();
        CUIControl* potions=left?left->GetBasicPotionTray():NULL;
        const bool showPotions=potions&&potions->IsVisible()&&m_interface->UiIsVisibleGroup(LEFTTOP_CONTROL_GROUP);
        CUIControl* tray=showPotions?potions:skills;
        if(!tray||!tray->IsVisible()){m_icon->SetVisibleSingle(FALSE);m_gesture.pressed=false;ResetMessageEx();return;}
        const auto hotbar=tray->GetGlobalPos();const long resolution=uiman::GetInnerUIMan().GetResolution();
        gsfeature::WindowRect obstruction(0,0,0,0);const gsfeature::WindowRect* occupied=NULL;
        if(showPotions&&skills&&skills->IsVisible()){
            const auto other=skills->GetGlobalPos();
            obstruction=gsfeature::WindowRect(other.left,other.top,other.sizeX,other.sizeY);occupied=&obstruction;
        }
        const auto pos=gsautopotion::ui::GearPosition(static_cast<float>(HIWORD(resolution)),static_cast<float>(LOWORD(resolution)),
            gsfeature::WindowRect(hotbar.left,hotbar.top,hotbar.sizeX,hotbar.sizeY),occupied);
        if(pos.w<=0){m_icon->SetVisibleSingle(FALSE);m_gesture.pressed=false;ResetMessageEx();return;}
        m_icon->SetVisibleSingle(TRUE);SetGlobalPos(UIRECT(pos.x,pos.y,pos.w,pos.h));
        CUIGroup::Update(x,y,lb,mb,rb,scroll,elapsed,first);
        const DWORD message=GetMessageEx();const bool inside=first&&CHECK_MOUSE_IN(message)!=FALSE;
        const bool clicked=m_gesture.Update(inside,(message&UIMSG_LB_DOWN)!=0,
            CHECK_LB_DOWN_LIKE(message)!=FALSE||CHECK_LB_DRAG_LIKE(message)!=FALSE,CHECK_LB_UP_LIKE(message)!=FALSE,true,true);
        if(inside){
            NSGUI::SetCharMoveBlock();auto& runtime=gsautopotion::Runtime::Get();char thresholds[96];
            std::snprintf(thresholds,sizeof(thresholds)," HP %d%% / MP %d%% / SP %d%%",
                runtime.Threshold(0),runtime.Threshold(1),runtime.Threshold(2));
            const std::string tooltip=gsfeature::Thai(runtime.Enabled()?L"AutoPotion: \u0e40\u0e1b\u0e34\u0e14":L"AutoPotion: \u0e1b\u0e34\u0e14")+thresholds+" | Q/W/E";
            m_interface->SHOW_COMMON_LINEINFO(tooltip.c_str(),runtime.Enabled()?NS_UITEXTCOLOR::PALEGREEN:NS_UITEXTCOLOR::WHITE);
        }
        if(clicked){if(m_interface->UiIsVisibleGroup(gsfeature::AUTO_POTION_WINDOW_ID))m_interface->UiHideGroup(gsfeature::AUTO_POTION_WINDOW_ID);
            else m_interface->UiShowGroupFocus(gsfeature::AUTO_POTION_WINDOW_ID);}
        m_icon->SetFlip(inside||m_interface->UiIsVisibleGroup(gsfeature::AUTO_POTION_WINDOW_ID));
        m_icon->SetDiffuse(0xFFFFFFFF);
        m_symbol->SetDiffuse(gsautopotion::Runtime::Get().Enabled()?0xFF81EEAA:0xFFFFFFFF);
    }
};
