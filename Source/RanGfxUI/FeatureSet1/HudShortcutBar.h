#pragma once

// One texture-backed bar shares the original Boss / AutoBot HUD anchors.
// Image lifetime follows CUIControl / TextureManager, including device resets.
namespace gsfeature {
enum ShortcutIndex { ShortcutBoss=0,ShortcutAutoBot=1,ShortcutItemShop=2,ShortcutCount=3 };
inline UIRECT ShortcutButtonLocal(int index) {
    return UIRECT(10.8f+41.0f*index,6.1f,35.0f,35.0f);
}
inline UIRECT ShortcutBarPosition(float width,float height) {
    const float barWidth=137.5f,barHeight=44.3f,margin=8.0f;
    const float originalLeft=(width-35.0f)/2.0f-10.8f;
    const float originalTop=height-108.0f-6.1f;
    const float left=(std::max)(margin,(std::min)(originalLeft,(std::max)(margin,width-barWidth-margin)));
    const float top=(std::max)(margin,(std::min)(originalTop,(std::max)(margin,height-barHeight-margin)));
    return UIRECT(left,top,barWidth,barHeight);
}

// A click belongs to the cell where the physical DOWN began. Pressed/dragged
// input entering the bar or a release from another control cannot activate it.
class ShortcutPress {
    int m_owner;
public:
    ShortcutPress():m_owner(-1){}
    int Owner()const{return m_owner;}
    void Reset(){m_owner=-1;}
    int Step(int hovered,DWORD buttons,bool first) {
        if(!first){Reset();return -1;}
        if(m_owner>=0 && hovered!=m_owner)Reset();
        if(buttons&MOUSE_KEY_DOWN)m_owner=hovered;
        if(buttons&(MOUSE_KEY_UP|MOUSE_KEY_DUP)){
            const int clicked=m_owner>=0 && hovered==m_owner?m_owner:-1;
            Reset();return clicked;
        }
        if(buttons&MOUSE_KEY_DOWN)return -1;
        if(!(buttons&(MOUSE_KEY_PRESSED|MOUSE_KEY_DRAG)))Reset();
        return -1;
    }
};
}

class CGsHudShortcutBar : public CUIGroup {
    enum { HIT_BOSS=1,HIT_AUTOBOT=2,HIT_ITEMSHOP=3 };
    CInnerInterface* m_interface;
    CUIControl* m_background;
    CUIControl* m_hit[gsfeature::ShortcutCount];
    CUIControl* m_hover[gsfeature::ShortcutCount][4];
    CUIControl* m_active[gsfeature::ShortcutCount];
    CUIControl* m_pressedShade;
    gsfeature::ShortcutPress m_press;
    CUIControl* Quad(const UIRECT& rect,D3DCOLOR color) {
        auto* control=new CUIControl(m_pEngineDevice);
        control->CreateSub(this,"FRIEND_LIST_TEXTBOX",UI_FLAG_DEFAULT);
        control->SetTextureName("");control->SetUseRender(TRUE);control->SetNoMessage(TRUE);
        control->SetLocalPos(rect);control->SetDiffuse(color);control->SetVisibleSingle(FALSE);
        RegisterControl(control);return control;
    }
    void Tooltip(int index) {
        std::string text;
        if(index==gsfeature::ShortcutBoss)text="Boss View";
        else if(index==gsfeature::ShortcutAutoBot)
            text=gsautohunt::UiText(gsautohunt::TX_TITLE)+": "+gsautohunt::UiStatus(gsautohunt::Runtime::Get().Status());
        else if(index==gsfeature::ShortcutItemShop)text="ItemShop";
        if(!text.empty())m_interface->SHOW_COMMON_LINEINFO(text.c_str(),NS_UITEXTCOLOR::WHITE);
    }
    void Activate(int index) {
        if(index==gsfeature::ShortcutBoss)m_interface->GsOpenBossWindow();
        else if(index==gsfeature::ShortcutAutoBot){
            if(m_interface->UiIsVisibleGroup(gsfeature::AUTO_WINDOW_ID))m_interface->UiHideGroup(gsfeature::AUTO_WINDOW_ID);
            else m_interface->UiShowGroupFocus(gsfeature::AUTO_WINDOW_ID);
        }
        else if(index==gsfeature::ShortcutItemShop)m_interface->ToggleWindowPointshop();
    }
    void PaintState(int hovered) {
        const bool active[gsfeature::ShortcutCount]={
            m_interface->UiIsVisibleGroup(gsfeature::BOSS_WINDOW_ID)!=FALSE,
            gsautohunt::Runtime::Get().Running() || m_interface->UiIsVisibleGroup(gsfeature::AUTO_WINDOW_ID),
            m_interface->UiIsVisibleGroup(POINT_SHOP_WINDOW)!=FALSE};
        for(int i=0;i<gsfeature::ShortcutCount;++i){
            for(auto* edge:m_hover[i])edge->SetVisibleSingle(i==hovered);
            m_active[i]->SetVisibleSingle(active[i]);
        }
        m_pressedShade->SetVisibleSingle(m_press.Owner()>=0);
        if(m_press.Owner()>=0){
            const UIRECT cell=gsfeature::ShortcutButtonLocal(m_press.Owner());
            m_pressedShade->SetLocalPos(UIRECT(cell.left+1,cell.top+1,cell.sizeX-2,cell.sizeY-2));
            const UIRECT bar=GetGlobalPos();
            m_pressedShade->SetGlobalPos(UIRECT(bar.left+cell.left+1,bar.top+cell.top+1,cell.sizeX-2,cell.sizeY-2));
        }
    }
public:
    CGsHudShortcutBar(CInnerInterface* ui,EngineDeviceMan* device)
        :CUIGroup(device),m_interface(ui),m_background(NULL),m_pressedShade(NULL) {
        for(int i=0;i<gsfeature::ShortcutCount;++i){m_hit[i]=m_active[i]=NULL;for(auto& edge:m_hover[i])edge=NULL;}
    }
    void CreateSubControl() {
        static_assert(HIT_BOSS>NO_ID && HIT_ITEMSHOP<FORCE_ID,"Shortcut child IDs must be routed by CUIGroup");
        SetUseRender(FALSE); // Only the approved background child draws the bar.
        m_background=new CUIControl(m_pEngineDevice);
        m_background->CreateSub(this,"FRIEND_LIST_TEXTBOX",UI_FLAG_DEFAULT);
        m_background->SetNoMessage(TRUE);m_background->SetUseRender(TRUE);m_background->SetDiffuse(0xFFFFFFFF);
        m_background->SetTextureName("gs_hud_shortcuts.dds");m_background->SetTextureSize(1024,512);
        m_background->SetTexturePos(UIRECT(48.0f/2020.0f,87.0f/779.0f,1923.0f/2020.0f,620.0f/779.0f));
        m_background->SetLocalPos(UIRECT(0,0,137.5f,44.3f));RegisterControl(m_background);
        const D3DCOLOR colors[gsfeature::ShortcutCount]={0xFFFF766B,0xFF60E6BD,0xFFFFD57B};
        for(int i=0;i<gsfeature::ShortcutCount;++i){
            const UIRECT r=gsfeature::ShortcutButtonLocal(i);
            m_hit[i]=new CUIControl(m_pEngineDevice);
            m_hit[i]->CreateSub(this,"FRIEND_LIST_TEXTBOX",UI_FLAG_DEFAULT,HIT_BOSS+i);
            m_hit[i]->SetTextureName("");m_hit[i]->SetUseRender(FALSE);m_hit[i]->SetLocalPos(r);RegisterControl(m_hit[i]);
            m_hover[i][0]=Quad(UIRECT(r.left,r.top,r.sizeX,1),colors[i]);
            m_hover[i][1]=Quad(UIRECT(r.left,r.top+r.sizeY-1,r.sizeX,1),colors[i]);
            m_hover[i][2]=Quad(UIRECT(r.left,r.top,1,r.sizeY),colors[i]);
            m_hover[i][3]=Quad(UIRECT(r.left+r.sizeX-1,r.top,1,r.sizeY),colors[i]);
            m_active[i]=Quad(UIRECT(r.left+4,r.top+r.sizeY-2,r.sizeX-8,2),colors[i]);
        }
        m_pressedShade=Quad(UIRECT(0,0,33,33),D3DCOLOR_ARGB(85,0,0,0));
        const long size=uiman::GetInnerUIMan().GetResolution();
        const UIRECT position=gsfeature::ShortcutBarPosition((float)HIWORD(size),(float)LOWORD(size));
        SetLocalPos(position);SetGlobalPos(position);
    }
    void Update(int x,int y,BYTE lb,BYTE mb,BYTE rb,int scroll,float elapsed,BOOL first)override {
        if(!IsVisible() || IsNoUpdate() || !IsLock()){m_press.Reset();return;}
        const long size=uiman::GetInnerUIMan().GetResolution();
        const UIRECT position=gsfeature::ShortcutBarPosition((float)HIWORD(size),(float)LOWORD(size));
        SetLocalPos(position);SetGlobalPos(position);
        CUIGroup::Update(x,y,lb,mb,rb,scroll,elapsed,first);
        int hovered=-1;
        if(first){
            for(int i=0;i<gsfeature::ShortcutCount;++i)
                if(CHECK_MOUSE_IN(m_hit[i]->GetMessageEx())){hovered=i;break;}
        }
        const int clicked=m_press.Step(hovered,lb,first!=FALSE);
        if(hovered>=0){NSGUI::SetCharMoveBlock();Tooltip(hovered);}
        if(clicked>=0)Activate(clicked);
        PaintState(hovered);
    }
};
