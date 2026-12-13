#include "../../RanLogicClient/Macro/AutoHuntRuntime.h"
#include "../../EngineLib/DxTools/DxViewPort.h"
#include "AutoHuntUiRules.h"
#include "AutoHuntLocale.h"
#include "AutoHuntSlider.h"
#include "AutoHuntChoice.h"
#include "AutoHuntRadar.h"

class CGsAutoHuntWindow : public CUIWindowEx {
    enum {TAB0=ID_NEXT+100,TAB1,TAB2,TAB3,TAB4,ANCHOR,START,PAUSE,STOP,LANGUAGE,MINIMIZE,
        ROW0=ID_NEXT+120,ROW1,ROW2,ROW3,ROW4,ROW5,ROW6,ROW7,ROW8,ROW9,SLIDER0=ID_NEXT+140,TRAY0=ID_NEXT+160};
    GLGaeaClient* m_client;
    CBasicTextBoxEx* m_summary;CBasicTextBoxEx* m_radiusLabel;
    CBasicTextBoxEx* m_hint;CBasicTextBoxEx* m_help;CBasicTextBoxEx* m_trayLabels[3];
    CGsAutoHuntChoice* m_rows[10];CGsAutoHuntChoice* m_actions[4];CGsAutoHuntChoice* m_tabs[2];
    CGsAutoHuntChoice* m_trays[12];
    CGsAutoHuntSlider* m_sliders[gsautohunt::UI_SLIDER_COUNT];
    CGsAutoHuntChoice* m_language;
    CGsAutoHuntChoice* m_minimize;gsfeature::ClassicPanel* m_material;gsfeature::ClassicPanel* m_cards[4];
    bool m_compact;
    int m_tab;float m_refresh;bool m_suppressClicks;
    std::string Local(const char* english,const wchar_t* thai)const{
        return gsautohunt::CurrentUiLanguage()==gsautohunt::UI_THAI?gsfeature::Thai(thai):english;
    }
    CGsAutoHuntChoice* Choice(UIGUID id,float x,float y,float width,const std::string& label,bool checkbox=false){
        auto* control=new CGsAutoHuntChoice(m_pEngineDevice);
        control->CreateSub(this,"FRIEND_LIST_TEXTBOX",UI_FLAG_DEFAULT,id);
        control->SetLocalPos(UIRECT(x,y,width,22));control->CreateSkin(checkbox);control->SetOneLineText(label);
        RegisterControl(control);return control;
    }
    std::string ItemLabel(int kind){const std::string name=gsautohunt::Runtime::Get().ItemName(kind);
        return name=="Choose from inventory"?gsautohunt::UiText(gsautohunt::TX_CHOOSE):name;}
    void Row(int index,const std::string& label){
        const auto rect=gsautohunt::CompactRowRect(m_tab,index);
        gsfeature::Place(m_rows[index],UIRECT(rect.x,rect.y,rect.w,rect.h));
        const UIRECT parent=GetGlobalPos();
        m_rows[index]->SetGlobalPos(UIRECT(parent.left+rect.x,parent.top+rect.y,rect.w,rect.h));
        m_rows[index]->SetVisibleSingle(TRUE);m_rows[index]->SetOneLineText(label.c_str());
        m_rows[index]->SetEnable(!gsautohunt::Runtime::Get().Owned()&&gsautohunt::EditableUiRow(m_tab,index));
    }
    void Refresh(){
        using namespace gsautohunt;
        auto& r=Runtime::Get();auto& c=r.config;
        const auto flag=[](bool enabled){return UiText(enabled?TX_ON:TX_OFF);};
        const UiTextKey tabKeys[]={TX_PAGE_HUNT,TX_PAGE_SUPPORT};
        const UiTextKey actionKeys[]={TX_SET,TX_START,TX_PAUSE,TX_STOP};
        SetTitleName(UiText(TX_TITLE).c_str());m_language->SetOneLineText(UiText(TX_LANGUAGE).c_str());
        m_tabs[0]->SetOneLineText(Local("Bot settings",L"\u0e15\u0e31\u0e49\u0e07\u0e04\u0e48\u0e32\u0e1a\u0e2d\u0e17"));
        for(int i=0;i<UI_PAGE_COUNT;++i)m_tabs[i]->Tone(i==m_tab?0xFF62C7ED:0xFF738295);
        for(int i=0;i<4;++i)m_actions[i]->SetOneLineText(UiText(actionKeys[i]).c_str());
        for(int i=0;i<10;++i)m_rows[i]->SetVisibleSingle(FALSE);
        for(int i=0;i<UI_SLIDER_COUNT;++i){
            m_sliders[i]->SetVisibleSingle(SliderOnPage(m_tab,i));
            m_sliders[i]->Configure(SliderRange(c,i),!r.Owned());
        }
        m_actions[0]->SetEnable(!r.Owned());m_actions[1]->SetEnable(!r.Owned());
        m_actions[2]->SetEnable(r.Owned());m_actions[3]->SetEnable(r.Owned());
        m_actions[0]->Tone(0xFF61BFE9);m_actions[1]->Tone(0xFF56DFA0);
        m_actions[2]->Tone(0xFFFFC45F);m_actions[3]->Tone(0xFFFF6D76);
        m_radiusLabel->SetVisibleSingle(m_tab==0);m_hint->SetVisibleSingle(m_tab==0);
        const UiTextKey trayKeys[]={TX_ATTACK_TRAYS,TX_SELF_TRAYS,TX_PARTY_TRAYS};
        for(int g=0;g<3;++g){m_trayLabels[g]->SetVisibleSingle(m_tab==0);
            m_trayLabels[g]->SetText(UiText(trayKeys[g]).c_str(),c.trays[g]?NS_UITEXTCOLOR::PALEGREEN:NS_UITEXTCOLOR::LIGHTGREY);}
        for(int i=0;i<12;++i){m_trays[i]->SetVisibleSingle(m_tab==0);m_trays[i]->SetEnable(!r.Owned());
            m_trays[i]->Check((c.trays[i/4]&(1u<<(i%4)))!=0);}
        if(m_tab==0){
            m_radiusLabel->SetText(FormatUiText(TX_SLIDE_HUNT,c.radius).c_str(),NS_UITEXTCOLOR::LIGHTYELLOW);
            Row(0,FormatUiText(TX_COMPACT_AREA,flag(c.showArea).c_str()));
            Row(1,FormatUiText(TX_COMPACT_RETURN,flag(c.returnHome).c_str()));
            Row(2,FormatUiText(TX_COMPACT_BOSS,flag(c.skipBoss).c_str()));
            Row(3,UiText(c.species==0xFFFFFFFFu?TX_COMPACT_ALL:TX_COMPACT_ONE));
            Row(4,FormatUiText(TX_COMPACT_NORMAL,flag(c.normalAttack).c_str()));
            const bool states[]={c.showArea,c.returnHome,c.skipBoss,c.species!=0xFFFFFFFFu,c.normalAttack};
            for(int i=0;i<5;++i)m_rows[i]->Tone(states[i]?0xFF56DFA0:0xFF788492);
            Row(5,FormatUiText(TX_COMPACT_PET,flag(c.restore[3]).c_str()));
            Row(6,ItemLabel(3));m_rows[5]->Tone(c.restore[3]?0xFF56DFA0:0xFF788492);
            m_hint->SetVisibleSingle(TRUE);
            m_hint->SetText(Local("Feed pet when satiation is below:",L"\u0e43\u0e2b\u0e49\u0e2d\u0e32\u0e2b\u0e32\u0e23\u0e40\u0e21\u0e37\u0e48\u0e2d\u0e04\u0e27\u0e32\u0e21\u0e2d\u0e34\u0e48\u0e21\u0e15\u0e48\u0e33\u0e01\u0e27\u0e48\u0e32:").c_str(),NS_UITEXTCOLOR::LIGHTYELLOW);
            m_help->SetText(Local("Potions: Q/W/E gear settings",L"\u0e1b\u0e31\u0e4a\u0e21\u0e22\u0e32: \u0e40\u0e1f\u0e37\u0e2d\u0e07 Q/W/E").c_str(),NS_UITEXTCOLOR::LIGHTGREY);
        }
        auto summary=gsautohunt::MakeLocalizedUiSummary(r.Status(),r.HasAnchor(),r.Anchor().x,r.Anchor().z,c.radius,
            r.Kills(),r.Casts(),r.Consumed(),r.Requests(),r.BuffCasts());
        if(!r.BuffDiagnostic().empty())summary[3]=gsautohunt::UiBuffDiagnostic(r.BuffDiagnostic());
        if(*r.BuffNotice())summary[3]=gsautohunt::UiStatus(r.BuffNotice())+" | "+r.BuffDiagnostic();
        gsautohunt::WriteUiSummary(*m_summary,summary,
            r.Running()?NS_UITEXTCOLOR::PALEGREEN:NS_UITEXTCOLOR::LIGHTYELLOW);
        ApplyPresentation();
    }
    void ApplyPresentation(){
        const UIRECT position=GetGlobalPos();
        m_material->Paint(UIRECT(position.left+3,position.top+23,444,m_compact?87.f:480.f));
        const UIRECT cards[]={UIRECT(position.left+8,position.top+60,434,137),UIRECT(position.left+8,position.top+198,434,90),UIRECT(position.left+8,position.top+292,434,64),UIRECT(position.left+8,position.top+416,434,82)};
        for(int i=0;i<4;++i){m_cards[i]->SetVisibleSingle(!m_compact);if(!m_compact)m_cards[i]->Paint(cards[i]);}
        m_minimize->SetOneLineText(m_compact?"+":"-");
        m_actions[0]->SetVisibleSingle(!m_compact);
        for(int i=0;i<gsautohunt::UI_PAGE_COUNT;++i)m_tabs[i]->SetVisibleSingle(!m_compact);
        m_language->SetVisibleSingle(!m_compact);m_help->SetVisibleSingle(!m_compact);
        if(m_compact){
            for(auto* row:m_rows)row->SetVisibleSingle(FALSE);
            for(auto* tray:m_trays)tray->SetVisibleSingle(FALSE);
            for(auto* label:m_trayLabels)label->SetVisibleSingle(FALSE);
            for(auto* slider:m_sliders)slider->SetVisibleSingle(FALSE);
            m_radiusLabel->SetVisibleSingle(FALSE);m_hint->SetVisibleSingle(FALSE);
        }
        const UIRECT normal[]={UIRECT(14,390,150,22),UIRECT(172,390,82,22),UIRECT(262,390,82,22),UIRECT(352,390,84,22)};
        for(int i=1;i<4;++i){const UIRECT r=m_compact?UIRECT(14+(i-1)*144.f,78,134,22):normal[i];
            m_actions[i]->SetLocalPos(r);m_actions[i]->SetGlobalPos(UIRECT(position.left+r.left,position.top+r.top,r.sizeX,r.sizeY));}
        const UIRECT text=m_compact?UIRECT(14,32,422,40):UIRECT(14,420,422,76);
        m_summary->SetLocalPos(text);m_summary->SetGlobalPos(UIRECT(position.left+text.left,position.top+text.top,text.sizeX,text.sizeY));
        if(m_compact){auto& runtime=gsautohunt::Runtime::Get();m_summary->ClearText();m_summary->AddText(gsautohunt::UiStatus(runtime.Status()).c_str(),NS_UITEXTCOLOR::PALEGREEN);
            const std::string detail=runtime.QuestMode()?runtime.QuestLabel(runtime.QuestId()):gsautohunt::FormatUiText(gsautohunt::TX_SLIDE_HUNT,runtime.config.radius);
            m_summary->AddText(detail.c_str(),NS_UITEXTCOLOR::LIGHTGREY);}
    }
    void Minimize(){
        m_compact=!m_compact;const UIRECT global=GetGlobalPos(),local=GetLocalPos();
        gsfeature::Place(this,UIRECT(local.left,local.top,450,m_compact?114.f:506.f));
        SetGlobalPos(UIRECT(global.left,global.top,450,m_compact?114.f:506.f));Refresh();
    }
    void CycleItem(int kind){
        auto& r=gsautohunt::Runtime::Get();auto ids=r.Items(m_client,kind);auto it=std::find(ids.begin(),ids.end(),r.config.items[kind]);
        r.config.items[kind]=ids.empty()?0xFFFFFFFFu:it==ids.end()||++it==ids.end()?ids.front():*it;
    }
    void Change(int row){
        auto& r=gsautohunt::Runtime::Get();auto& c=r.config;
        if(r.Owned()||!gsautohunt::EditableUiRow(m_tab,row))return;
        if(m_tab==0){
            if(row==0)c.showArea=!c.showArea;if(row==1)c.returnHome=!c.returnHome;
            if(row==2)c.skipBoss=!c.skipBoss;if(row==3)r.Species(m_client);
            if(row==4)c.normalAttack=!c.normalAttack;
            if(row==5)c.restore[3]=!c.restore[3];if(row==6)CycleItem(3);
        }
        c.Sanitize();Refresh();
    }
public:
    CGsAutoHuntWindow(GLGaeaClient* client,CInnerInterface* ui,EngineDeviceMan* device)
        :CUIWindowEx(ui,device),m_client(client),m_summary(NULL),m_radiusLabel(NULL),
        m_hint(NULL),m_help(NULL),m_language(NULL),m_minimize(NULL),m_material(NULL),m_compact(false),m_tab(0),m_refresh(0),m_suppressClicks(false){}
    void CreateSubControl(){
        using namespace gsautohunt;
        m_material=new gsfeature::ClassicPanel(m_pEngineDevice);m_material->CreateSub(this,"FRIEND_LIST_TEXTBOX",UI_FLAG_DEFAULT);m_material->CreateSkin(true);RegisterControl(m_material);
        for(auto& card:m_cards){card=new gsfeature::ClassicPanel(m_pEngineDevice);card->CreateSub(this,"FRIEND_LIST_TEXTBOX",UI_FLAG_DEFAULT);card->CreateSkin();RegisterControl(card);}
        const UiTextKey tabs[]={TX_PAGE_HUNT,TX_PAGE_SUPPORT};
        for(int i=0;i<UI_PAGE_COUNT;++i)m_tabs[i]=Choice(TAB0+i,14.f,34,422,UiText(tabs[i]));
        for(int i=0;i<10;++i)m_rows[i]=Choice(ROW0+i,14,68,422,"");
        for(int i=0;i<12;++i){const Rect rect=TrayRect(i);char label[8];std::snprintf(label,sizeof(label),"F%d",i%4+1);
            m_trays[i]=Choice(TRAY0+i,rect.x,rect.y,rect.w,label,true);}
        for(int g=0;g<3;++g)m_trayLabels[g]=gsfeature::Text(this,m_pEngineDevice,NO_ID,14,205.f+g*32,112,18);
        for(int i=0;i<UI_SLIDER_COUNT;++i){
            m_sliders[i]=new CGsAutoHuntSlider(m_pEngineDevice);
            m_sliders[i]->CreateSub(this,"FRIEND_LIST_TEXTBOX",UI_FLAG_DEFAULT,SLIDER0+i);
            const Rect rect=CompactSliderRect(i);
            m_sliders[i]->SetLocalPos(UIRECT(rect.x,rect.y,rect.w,rect.h));
            m_sliders[i]->CreateSkin(i>0);RegisterControl(m_sliders[i]);
        }
        m_radiusLabel=gsfeature::Text(this,m_pEngineDevice,NO_ID,14,65,422,18);
        m_hint=gsfeature::Text(this,m_pEngineDevice,NO_ID,14,330,310,22);
        m_help=gsfeature::Text(this,m_pEngineDevice,NO_ID,14,362,286,24);
        m_actions[0]=Choice(ANCHOR,14,390,150,"Set start point");
        m_actions[1]=Choice(START,172,390,82,"Start");
        m_actions[2]=Choice(PAUSE,262,390,82,"Pause");
        m_actions[3]=Choice(STOP,352,390,84,"Stop");
        m_language=Choice(LANGUAGE,306,362,130,UiText(TX_LANGUAGE));
        m_minimize=Choice(MINIMIZE,382,2,32,"-");
        m_summary=gsfeature::Text(this,m_pEngineDevice,NO_ID,14,420,422,76);
        Refresh();
    }
    void SetVisibleSingle(BOOL visible)override{
        if(!visible&&m_summary)for(auto* slider:m_sliders)slider->CancelDrag();
        CUIWindowEx::SetVisibleSingle(visible);if(visible&&m_summary)Refresh();
    }
    void Update(int x,int y,BYTE lb,BYTE mb,BYTE rb,int scroll,float elapsed,BOOL first)override{
        if(!IsVisible())return;
        m_suppressClicks=false;auto& r=gsautohunt::Runtime::Get();
        for(int i=0;i<gsautohunt::UI_SLIDER_COUNT;++i){
            m_suppressClicks=m_suppressClicks||m_sliders[i]->Dragging();
            m_sliders[i]->Configure(gsautohunt::SliderRange(r.config,i),!r.Owned());
        }
        CUIWindowEx::Update(x,y,lb,mb,rb,scroll,elapsed,first);
        bool changed=false;
        for(int i=0;i<gsautohunt::UI_SLIDER_COUNT;++i)if(m_sliders[i]->IsVisible())
            changed=gsautohunt::ApplySlider(r.config,i,m_sliders[i]->Value(),r.Owned())||changed;
        m_refresh+=elapsed;if(changed||m_refresh>=0.5f){m_refresh=0;Refresh();}else ApplyPresentation();
        if(first&&CHECK_MOUSE_IN(GetMessageEx()))NSGUI::SetCharMoveBlock();
    }
    void TranslateUIMessage(UIGUID id,DWORD msg)override{
        CUIWindowEx::TranslateUIMessage(id,msg);
        // The release ending a slider drag cannot trigger a tab/action below it.
        if(m_suppressClicks)return;
        CGsAutoHuntChoice* control=NULL;
        if(id>=TAB0&&id<TAB0+gsautohunt::UI_PAGE_COUNT)control=m_tabs[id-TAB0];
        else if(id>=ROW0&&id<=ROW9)control=m_rows[id-ROW0];
        else if(id>=ANCHOR&&id<=STOP)control=m_actions[id-ANCHOR];
        else if(id==LANGUAGE)control=m_language;
        else if(id==MINIMIZE)control=m_minimize;
        else if(id>=TRAY0&&id<TRAY0+12)control=m_trays[id-TRAY0];
        if(!control)return;
        static_assert(ANCHOR-TAB0==5&&STOP-TAB0==8&&ROW0-TAB0==20&&ROW9-TAB0==29&&LANGUAGE-TAB0==9,"Auto Hunt UI ID layout changed");
        const gsautohunt::UiCommand command=gsautohunt::ResolveUiClick(static_cast<int>(id-TAB0),
            CHECK_MOUSE_IN(msg)!=FALSE,CHECK_LB_UP_LIKE(msg)!=FALSE&&control->Clicked(),IsVisible()!=FALSE,
            control->IsVisible()!=FALSE,control->IsEnable());
        auto& r=gsautohunt::Runtime::Get();
        switch(command.kind){
        case gsautohunt::UI_IGNORE:return;
        case gsautohunt::UI_TAB:m_tab=command.index;Refresh();return;
        case gsautohunt::UI_ROW:Change(command.index);return;
        case gsautohunt::UI_TRAY:if(gsautohunt::ToggleTray(r.config,command.index/4,command.index%4,r.Owned()))Refresh();return;
        case gsautohunt::UI_ANCHOR:r.SetAnchor(m_client);break;
        case gsautohunt::UI_START:r.Start(m_client);break;
        case gsautohunt::UI_PAUSE:r.Stop("Paused by user (press Start to resume)");break;
        case gsautohunt::UI_STOP:r.Stop();break;
        case gsautohunt::UI_LANGUAGE:gsautohunt::ToggleUiLanguage();Refresh();return;
        case gsautohunt::UI_MINIMIZE:Minimize();return;
        }
        Refresh();
    }
};

class CGsAutoHuntArea : public CUIGroup {
    GLGaeaClient* m_client;CGsAutoHuntRadarMesh m_mesh;CBasicTextBoxEx* m_caption;
public:
    CGsAutoHuntArea(GLGaeaClient* client,EngineDeviceMan* device):CUIGroup(device),m_client(client),m_caption(NULL){}
    void CreateSubControl(){
        SetNoMessage(TRUE);SetTransparentOption(TRUE);
        SetUseRender(FALSE);
        m_caption=gsfeature::Text(this,m_pEngineDevice,NO_ID,0,0,160,18);m_caption->SetNoMessage(TRUE);
        m_caption->SetTextAlign(TEXT_ALIGN_CENTER_X);m_caption->SetVisibleSingle(FALSE);
    }
    void Update(int x,int y,BYTE lb,BYTE mb,BYTE rb,int scroll,float elapsed,BOOL first)override{
        auto& r=gsautohunt::Runtime::Get();const bool show=!r.QuestMode()&&r.config.showArea&&r.AnchorOnMap(m_client);
        const long size=uiman::GetInnerUIMan().GetResolution();
        const double phase=gsautohunt::RadarPhase(gsautohunt::Now());
        if(show)m_mesh.Build(gsautohunt::ToPoint(r.Anchor()),r.config.radius,phase,(float)HIWORD(size),(float)LOWORD(size),r.Running());
        else m_mesh.Clear();
        bool caption=false;if(show){const D3DXVECTOR3 screen=DxViewPort::GetInstance().ComputeVec3Project(&r.Anchor(),NULL);
            caption=screen.z>=0&&screen.z<=1&&screen.x>=80&&screen.x+80<=HIWORD(size)&&screen.y>=24&&screen.y<=LOWORD(size);
            if(caption){m_caption->SetGlobalPos(UIRECT(screen.x-80,screen.y-24,160,18));
                m_caption->SetText(gsautohunt::FormatUiText(gsautohunt::TX_RADAR,r.config.radius).c_str(),NS_UITEXTCOLOR::PALEGREEN);}}
        m_caption->SetVisibleSingle(caption);
        CUIGroup::Update(x,y,lb,mb,rb,scroll,elapsed,FALSE);
    }
    HRESULT Render(LPDIRECT3DDEVICEQ device)override{
        if(!IsVisible())return S_OK;
        const auto& runtime=gsautohunt::Runtime::Get();
        if(!runtime.config.showArea||!runtime.AnchorOnMap(m_client))return S_OK;
        HRESULT hr=m_mesh.Render(device);if(FAILED(hr))return hr;
        return CUIGroup::Render(device);
    }
};
