#include "../../RanLogic/FeatureSet1/FeatureMessages.h"
#include "../../RanLogic/FeatureSet1/ThaiText.h"
#include "../../RanLogic/FeatureSet1/BossState.h"
#include "../../RanLogic/FeatureSet1/BossMapFilter.h"
#include "../../RanLogic/FeatureSet1/HudButtonLayout.h"
#include "../../EngineLib/GUInterface/NSGUI.h"
#include "../../RanLogicClient/Friend/GLFriendClient.h"
#include "../../RanLogicClient/Char/GLCharacter.h"
#include "../../EngineLib/GUInterface/BasicTextBoxEx.h"
#include "../../EngineLib/GUInterface/BasicTextButton.h"
#include "../../EngineLib/GUInterface/BasicLineBox.h"
#include "../../EngineLib/DxTools/DxFontMan.h"
#include "../OldUI/Util/UIMeshRender.h"
#include "../OldUI/Util/UIMeshData_SkinChar.h"
#include "../OldUI/Item/ItemImage.h"
#include "../OldUI/PointShop/PointShopWindow.h"
#include "WindowStyle.h"

class CGsGiftWindow : public CUIWindowEx {
    enum { LIST=ID_NEXT+10,SEND,CANCEL,PREV,NEXT,REFRESH,STATUS };
    GLGaeaClient* m_client; CPointShopWindow* m_shop;
    CBasicTextBoxEx* m_list; CBasicTextBoxEx* m_status;
    std::vector<std::pair<DWORD,std::string> > m_friends;
    DWORD m_selected; std::string m_name; int m_page; float m_refresh;
    gsfeature::BankRequest m_request; bool m_confirming,m_pending; float m_wait;
public:
    CGsGiftWindow(GLGaeaClient* client,CInnerInterface* ui,EngineDeviceMan* device,CPointShopWindow* shop)
        : CUIWindowEx(ui,device),m_client(client),m_shop(shop),m_list(NULL),m_status(NULL),
        m_selected(0),m_page(0),m_refresh(0),m_confirming(false),m_pending(false),m_wait(0) {}
    bool Pending() const {return m_pending || m_confirming || m_shop->GsBuyPending();}
    void BuyDone(){m_shop->GsBuyFinished();}
    bool BuySelf(){
        if(m_pending || m_confirming)return false;
        m_request=gsfeature::BankRequest();
        if(!m_shop->GsGiftCart(m_request))return false;
        GUID guid;if(FAILED(CoCreateGuid(&guid)))return false;
        sprintf_s(m_request.operation,"%08lx-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x",
            guid.Data1,guid.Data2,guid.Data3,guid.Data4[0],guid.Data4[1],guid.Data4[2],guid.Data4[3],guid.Data4[4],guid.Data4[5],guid.Data4[6],guid.Data4[7]);
        m_request.recipient=m_client->GetCharacter()->GetCharID();
        strcpy_s(m_request.recipientName,m_client->GetCharacter()->GetName());
        m_pending=true;m_wait=0;m_client->NETSENDTOAGENT(&m_request);return true;
    }
    void CreateSubControl() {
        gsfeature::Panel(this,m_pEngineDevice,18,56,304,236);
        m_list=gsfeature::Text(this,m_pEngineDevice,LIST,20,60,300,230,true);
        m_status=gsfeature::Text(this,m_pEngineDevice,STATUS,20,300,300,54);
        gsfeature::Button(this,m_pEngineDevice,PREV,20,360,35,"<");
        gsfeature::Button(this,m_pEngineDevice,NEXT,60,360,35,">");
        gsfeature::Button(this,m_pEngineDevice,REFRESH,110,360,90,gsfeature::Thai(L"\u0e23\u0e35\u0e40\u0e1f\u0e23\u0e0a"));
        gsfeature::Button(this,m_pEngineDevice,SEND,20,390,140,gsfeature::Thai(L"\u0e2a\u0e48\u0e07\u0e02\u0e2d\u0e07\u0e02\u0e27\u0e31\u0e0d"));
        gsfeature::Button(this,m_pEngineDevice,CANCEL,180,390,140,gsfeature::Thai(L"\u0e22\u0e01\u0e40\u0e25\u0e34\u0e01"));
        CreateMessageBox();
    }
    bool Online(DWORD id,const std::string& name) {
        const friendlogic::FRIENDMAP& friends=m_client->GetFriendClient()->GetList();
        friendlogic::FRIENDMAP_CITER it=friends.find(name);
        return it!=friends.end() && it->second && it->second->IsVALID() && !it->second->IsBLOCK()
            && !it->second->IsBETRAY() && it->second->m_Online && it->second->m_ChaDbNum==id;
    }
    void Refresh() {
        m_friends.clear(); const friendlogic::FRIENDMAP& friends=m_client->GetFriendClient()->GetList();
        for(friendlogic::FRIENDMAP_CITER it=friends.begin();it!=friends.end();++it)
            if(it->second && Online(it->second->m_ChaDbNum,it->first)) m_friends.push_back(std::make_pair(it->second->m_ChaDbNum,it->first));
        if(m_selected && !Online(m_selected,m_name)) {m_selected=0;m_name.clear();if(m_confirming){CloseMessageBox();m_confirming=false;}}
        m_page=(std::min)(m_page,(int)(m_friends.empty()?0:(m_friends.size()-1)/12));
        m_list->ClearText();
        for(size_t i=m_page*12;i<m_friends.size() && i<size_t(m_page*12+12);++i) {
            std::string line=(m_selected==m_friends[i].first?"> ":"  ")+m_friends[i].second;
            int index=m_list->AddText(line.c_str(),NS_UITEXTCOLOR::WHITE); m_list->SetTextData(index,m_friends[i].first);
        }
        if(!m_pending && !m_confirming) m_status->SetText(m_friends.empty()?
            gsfeature::Thai(L"\u0e44\u0e21\u0e48\u0e21\u0e35\u0e40\u0e1e\u0e37\u0e48\u0e2d\u0e19\u0e2d\u0e2d\u0e19\u0e44\u0e25\u0e19\u0e4c").c_str():
            (gsfeature::Thai(L"\u0e40\u0e25\u0e37\u0e2d\u0e01\u0e40\u0e1e\u0e37\u0e48\u0e2d\u0e19: ")+m_name).c_str(),NS_UITEXTCOLOR::WHITE);
    }
    void SetVisibleSingle(BOOL visible) override {
        CUIWindowEx::SetVisibleSingle(visible);
        m_selected=0; m_name.clear(); m_page=0; m_confirming=false; CloseMessageBox();
        if(visible){m_client->GetFriendClient()->ReqFriendList();Refresh();}
        else {m_list->ClearText();m_status->ClearText();m_friends.clear();}
        // A committed/in-flight purchase is never cancelled by hiding its window.
    }
    void Update(int x,int y,BYTE lb,BYTE mb,BYTE rb,int scroll,float elapsed,BOOL first) override {
        CUIWindowEx::Update(x,y,lb,mb,rb,scroll,elapsed,first);
        if(!IsVisible()) return;
        m_refresh+=elapsed; if(m_refresh>=1){m_refresh=0;Refresh();}
        if(m_pending){m_wait+=elapsed;if(m_wait>=15)m_status->SetText(gsfeature::Thai(L"\u0e23\u0e2d\u0e1c\u0e25\u0e08\u0e32\u0e01\u0e40\u0e0b\u0e34\u0e23\u0e4c\u0e1f\u0e40\u0e27\u0e2d\u0e23\u0e4c...").c_str(),NS_UITEXTCOLOR::LIGHTYELLOW);}
    }
    void TranslateUIMessage(UIGUID id,DWORD message) override {
        CUIWindowEx::TranslateUIMessage(id,message);
        if(!CHECK_MOUSEIN_LBUPLIKE(message)) return;
        if(id==CANCEL) {m_pInterface->UiHideGroup(gsfeature::GIFT_WINDOW_ID);return;}
        if(Pending()) return;
        if(id==LIST){int line=m_list->GetSelectPos();if(line>=0 && line<m_list->GetCount()){
            DWORD selected=(DWORD)m_list->GetTextData(line);
            if(m_selected==selected){m_selected=0;m_name.clear();}else{
                for(size_t i=0;i<m_friends.size();++i) if(m_friends[i].first==selected){m_selected=selected;m_name=m_friends[i].second;break;}
            }Refresh();}}
        if(id==PREV && m_page>0){--m_page;Refresh();}
        if(id==NEXT && size_t((m_page+1)*12)<m_friends.size()){++m_page;Refresh();}
        if(id==REFRESH){m_client->GetFriendClient()->ReqFriendList();Refresh();}
        if(id==SEND && Online(m_selected,m_name)) {
            m_request=gsfeature::BankRequest();
            if(!m_shop->GsGiftCart(m_request)) {m_status->SetText(gsfeature::Thai(L"\u0e15\u0e30\u0e01\u0e23\u0e49\u0e32\u0e27\u0e48\u0e32\u0e07").c_str(),NS_UITEXTCOLOR::RED);return;}
            GUID guid; if(FAILED(CoCreateGuid(&guid))) return;
            sprintf_s(m_request.operation,"%08lx-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x",
                guid.Data1,guid.Data2,guid.Data3,guid.Data4[0],guid.Data4[1],guid.Data4[2],guid.Data4[3],guid.Data4[4],guid.Data4[5],guid.Data4[6],guid.Data4[7]);
            m_request.recipient=m_selected; strcpy_s(m_request.recipientName,m_name.c_str());
            m_confirming=true;
            OpenMessageBox(gsfeature::Thai(L"\u0e22\u0e37\u0e19\u0e22\u0e31\u0e19\u0e0a\u0e37\u0e48\u0e2d\u0e15\u0e31\u0e27\u0e25\u0e30\u0e04\u0e23"),
                gsfeature::Thai(L"\u0e2a\u0e48\u0e07\u0e02\u0e2d\u0e07\u0e02\u0e27\u0e31\u0e0d ( ")+m_name+" ) ?",CMessageBox::TYPE_OKCANCEL,1);
        }
    }
    void TranslateMessageBox(unsigned identity,DWORD message) override {
        if(identity!=1 || !m_confirming) return;
        m_confirming=false; CloseMessageBox();
        if(!(message&UIMSG_MESSAGEBOX_POSITIVE)) return;
        if(!Online(m_request.recipient,m_request.recipientName)){Refresh();return;}
        m_pending=true;m_wait=0;
        m_status->SetText(gsfeature::Thai(L"\u0e01\u0e33\u0e25\u0e31\u0e07\u0e2a\u0e48\u0e07...").c_str(),NS_UITEXTCOLOR::LIGHTYELLOW);
        m_client->NETSENDTOAGENT(&m_request);
    }
    void Reply(NET_MSG_GENERIC* packet) {
        if(packet->Size()!=sizeof(gsfeature::GiftReply) || !m_pending) return;
        const gsfeature::GiftReply& reply=*static_cast<gsfeature::GiftReply*>(packet);
        if(reply.operation[36] || reply.recipientName[CHR_ID_LENGTH] || strcmp(reply.operation,m_request.operation)
            || reply.recipient!=m_request.recipient || strcmp(reply.recipientName,m_request.recipientName))return;
        m_pending=false; m_confirming=false;
        std::string text;
        if(reply.result==gsfeature::GIFT_OK){m_shop->GsGiftSuccess();
            if(m_request.recipient==m_client->GetCharacter()->GetCharID()){
                text=gsfeature::Thai(L"\u0e0b\u0e37\u0e49\u0e2d\u0e2a\u0e33\u0e40\u0e23\u0e47\u0e08")+" - ItemBank";
                m_client->GetCharacter()->ReqItemBankInfo(false,true);
            }else text=gsfeature::Thai(L"\u0e2a\u0e48\u0e07\u0e02\u0e2d\u0e07\u0e02\u0e27\u0e31\u0e0d (")+m_request.recipientName+gsfeature::Thai(L") \u0e2a\u0e33\u0e40\u0e23\u0e47\u0e08")+" - ItemBank";}
        else if(reply.result==gsfeature::GIFT_OFFLINE)text=gsfeature::Thai(L"\u0e40\u0e1e\u0e37\u0e48\u0e2d\u0e19\u0e2d\u0e2d\u0e1f\u0e44\u0e25\u0e19\u0e4c \u0e44\u0e21\u0e48\u0e44\u0e14\u0e49\u0e2a\u0e48\u0e07\u0e02\u0e2d\u0e07");
        else if(reply.result==gsfeature::GIFT_NOT_FRIEND)text=gsfeature::Thai(L"\u0e15\u0e49\u0e2d\u0e07\u0e40\u0e1b\u0e47\u0e19\u0e40\u0e1e\u0e37\u0e48\u0e2d\u0e19\u0e01\u0e31\u0e19");
        else if(reply.result==gsfeature::GIFT_NO_POINTS)text=gsfeature::Thai(L"\u0e1e\u0e49\u0e2d\u0e22\u0e15\u0e4c\u0e44\u0e21\u0e48\u0e1e\u0e2d");
        else if(reply.result==gsfeature::GIFT_UNKNOWN){m_pending=true;
            text=gsfeature::Thai(L"\u0e22\u0e31\u0e07\u0e22\u0e37\u0e19\u0e22\u0e31\u0e19\u0e1c\u0e25\u0e44\u0e21\u0e48\u0e44\u0e14\u0e49 \u0e40\u0e02\u0e49\u0e32\u0e40\u0e01\u0e21\u0e43\u0e2b\u0e21\u0e48\u0e41\u0e25\u0e30\u0e15\u0e23\u0e27\u0e08\u0e22\u0e2d\u0e14\u0e41\u0e15\u0e49\u0e21")+" / ItemBank";}
        else text=gsfeature::Thai(L"\u0e2a\u0e48\u0e07\u0e44\u0e21\u0e48\u0e2a\u0e33\u0e40\u0e23\u0e47\u0e08 \u0e01\u0e23\u0e38\u0e13\u0e32\u0e15\u0e23\u0e27\u0e08\u0e2a\u0e2d\u0e1a\u0e40\u0e0b\u0e34\u0e23\u0e4c\u0e1f\u0e40\u0e27\u0e2d\u0e23\u0e4c/\u0e23\u0e32\u0e22\u0e01\u0e32\u0e23\u0e02\u0e32\u0e22");
        m_shop->GsBuyFinished();
        m_status->SetText(text.c_str(),reply.result==gsfeature::GIFT_OK?NS_UITEXTCOLOR::GREEN:NS_UITEXTCOLOR::RED);
        m_pInterface->PrintMsgText(reply.result==gsfeature::GIFT_OK?NS_UITEXTCOLOR::GREEN:NS_UITEXTCOLOR::RED,text.c_str());
        OpenMessageBox("Item Shop",text,CMessageBox::TYPE_OK,2);
    }
};

// Native item images contain 35px children even if their parent is resized.
// Size the actual rendered quads to the grid instead of only shrinking hit boxes.
class CGsBossDropImage : public CItemImage {
public:
    CGsBossDropImage(GLGaeaClient* client,EngineDeviceMan* device):CItemImage(client,device){}
    void CreateGridControl(const gsfeature::WindowRect& rect){
        CreateSubControl();SetLocalPos(gsfeature::UiRect(rect));
        m_pItemImage->SetLocalPos(UIRECT(0,0,rect.w,rect.h));
        m_pItemImageOverlaped->SetLocalPos(UIRECT(0,0,rect.w,rect.h));
    }
};

class CGsBossWindow : public CUIWindowEx {
    enum {MAPS=ID_NEXT+10,BOSSES,INFO,STATUS,MAP_PREV,MAP_NEXT,BOSS_PREV,BOSS_NEXT,
        DROP_PREV,DROP_NEXT,REFRESH,RESET,TURN_LEFT,TURN_RIGHT,MESH,BOSS_STATES,ICONS=ID_NEXT+100};
    GLGaeaClient* m_client;
    CBasicTextBoxEx *m_mapsText,*m_bossText,*m_info,*m_status,*m_bossStatesText;
    CBasicTextBoxEx *m_mapPageText,*m_bossPageText,*m_dropPageText,*m_modelHint;
    CItemImage* m_icons[24]; CUIMeshRender* m_mesh; CUIMeshData_SkinChar* m_skin;
    std::vector<SNATIVEID> m_maps,m_drops;
    std::vector<gsfeature::BossRow> m_rows,m_incoming;
    gsfeature::BossMapFilter m_mapFilter;
    SNATIVEID m_scanMap;
    DWORD m_scanRequest;
    size_t m_scanIndex;
    unsigned m_scanTimeouts;
    float m_scanElapsed;
    bool m_scanWaiting;
    SNATIVEID m_map,m_current,m_dropBoss;
    DWORD m_request,m_dropRequest,m_layer,m_slot;
    int m_mapPage,m_bossPage,m_dropPage,m_selected;
    float m_poll,m_angle,m_distance; bool m_waiting,m_timedOut;
public:
    CGsBossWindow(GLGaeaClient* client,CInnerInterface* ui,EngineDeviceMan* device)
        : CUIWindowEx(ui,device),m_client(client),m_mesh(NULL),m_skin(NULL),m_map(NATIVEID_NULL()),
        m_current(NATIVEID_NULL()),m_dropBoss(NATIVEID_NULL()),m_request(0),m_dropRequest(0),m_layer(0),m_slot(0),
        m_mapPage(0),m_bossPage(0),m_dropPage(0),m_selected(-1),m_poll(0),m_angle(0),m_distance(180),m_waiting(false),m_timedOut(false) {
        m_scanMap=NATIVEID_NULL();m_scanRequest=0;m_scanIndex=0;m_scanTimeouts=0;m_scanElapsed=0;m_scanWaiting=false;
        ZeroMemory(m_icons,sizeof(m_icons));}
    void CreateSubControl() {
        gsfeature::Shell(this,m_pEngineDevice,820,560);
        const gsfeature::WindowRect panels[]={gsfeature::BossMaps(),gsfeature::BossList(),
            gsfeature::BossStatusBar(),gsfeature::BossDropsPanel(),gsfeature::BossStats(),gsfeature::BossPreview()};
        for(int i=0;i<6;++i)gsfeature::Panel(this,m_pEngineDevice,panels[i]);
        gsfeature::Heading(this,m_pEngineDevice,panels[0],gsfeature::Thai(L"\u0e41\u0e1c\u0e19\u0e17\u0e35\u0e48\u0e17\u0e35\u0e48\u0e21\u0e35\u0e1a\u0e2d\u0e2a"));
        gsfeature::Heading(this,m_pEngineDevice,panels[1],gsfeature::Thai(L"\u0e23\u0e32\u0e22\u0e0a\u0e37\u0e48\u0e2d\u0e1a\u0e2d\u0e2a\u0e41\u0e25\u0e30\u0e40\u0e27\u0e25\u0e32\u0e40\u0e01\u0e34\u0e14"));
        gsfeature::Heading(this,m_pEngineDevice,panels[3],gsfeature::Thai(L"\u0e44\u0e2d\u0e40\u0e17\u0e47\u0e21\u0e14\u0e23\u0e2d\u0e1b"));
        gsfeature::Heading(this,m_pEngineDevice,panels[4],gsfeature::Thai(L"\u0e02\u0e49\u0e2d\u0e21\u0e39\u0e25\u0e1a\u0e2d\u0e2a"));
        gsfeature::Heading(this,m_pEngineDevice,panels[5],gsfeature::Thai(L"\u0e15\u0e31\u0e27\u0e2d\u0e22\u0e48\u0e32\u0e07 3D"));

        // Boss table sub-header bar + vertical column divider
        gsfeature::Fill(this,m_pEngineDevice,UIRECT(199,61,364,20),D3DCOLOR_ARGB(255,39,45,55));
        gsfeature::Fill(this,m_pEngineDevice,UIRECT(199,81,364,1),D3DCOLOR_ARGB(255,120,100,58));
        gsfeature::Fill(this,m_pEngineDevice,UIRECT(434,63,1,176),D3DCOLOR_ARGB(255,62,70,82));
        gsfeature::Text(this,m_pEngineDevice,NO_ID,208,63,220,16)->SetText(gsfeature::Thai(L"\u0e0a\u0e37\u0e48\u0e2d\u0e1a\u0e2d\u0e2a").c_str(),D3DCOLOR_ARGB(255,215,190,128));
        auto* hdrState=gsfeature::Text(this,m_pEngineDevice,NO_ID,438,63,118,16);
        hdrState->SetTextAlign(TEXT_ALIGN_CENTER_X);
        hdrState->SetText(gsfeature::Thai(L"\u0e2a\u0e16\u0e32\u0e19\u0e30 / \u0e40\u0e27\u0e25\u0e32").c_str(),D3DCOLOR_ARGB(255,215,190,128));

        // Clean footer strips on Maps, Bosses, Drops, and Preview panels
        gsfeature::Fill(this,m_pEngineDevice,UIRECT(13,485,176,30),D3DCOLOR_ARGB(255,27,31,38));
        gsfeature::Fill(this,m_pEngineDevice,UIRECT(13,485,176,1),D3DCOLOR_ARGB(255,58,66,78));
        gsfeature::Fill(this,m_pEngineDevice,UIRECT(199,240,364,31),D3DCOLOR_ARGB(255,27,31,38));
        gsfeature::Fill(this,m_pEngineDevice,UIRECT(199,240,364,1),D3DCOLOR_ARGB(255,58,66,78));
        gsfeature::Fill(this,m_pEngineDevice,UIRECT(199,487,226,28),D3DCOLOR_ARGB(255,27,31,38));
        gsfeature::Fill(this,m_pEngineDevice,UIRECT(199,487,226,1),D3DCOLOR_ARGB(255,58,66,78));
        gsfeature::Fill(this,m_pEngineDevice,UIRECT(573,477,234,38),D3DCOLOR_ARGB(255,27,31,38));
        gsfeature::Fill(this,m_pEngineDevice,UIRECT(573,477,234,1),D3DCOLOR_ARGB(255,58,66,78));

        m_mapsText=gsfeature::Text(this,m_pEngineDevice,MAPS,20,66,162,412,true);
        m_bossText=gsfeature::Text(this,m_pEngineDevice,BOSSES,206,86,222,150,true);
        m_bossStatesText=gsfeature::Text(this,m_pEngineDevice,BOSS_STATES,438,86,118,150,true);
        m_bossStatesText->SetTextAlign(TEXT_ALIGN_CENTER_X);
        m_info=gsfeature::Text(this,m_pEngineDevice,INFO,442,346,114,160);
        m_status=gsfeature::Text(this,m_pEngineDevice,STATUS,206,285,350,18);
        m_status->SetTextAlign(TEXT_ALIGN_CENTER_X);
        for(int i=0;i<24;++i){const gsfeature::WindowRect rect=gsfeature::BossDropIcon(i);
            gsfeature::Panel(this,m_pEngineDevice,rect.x-1,rect.y-1,rect.w+2,rect.h+2);
            CGsBossDropImage* image=new CGsBossDropImage(m_client,m_pEngineDevice);
            image->CreateSub(this,"ITEM_IMAGE",UI_FLAG_DEFAULT,ICONS+i);
            image->CreateGridControl(rect);m_icons[i]=image;RegisterControl(image);}
        gsfeature::Panel(this,m_pEngineDevice,579,66,222,404);
        m_mesh=new CUIMeshRender(m_pEngineDevice);m_mesh->CreateSub(this,"ITEMPREVIEW_WINDOW_MESHRENDER",UI_FLAG_DEFAULT,MESH);
        m_mesh->SetLocalPos(UIRECT(582,69,216,398));RegisterControl(m_mesh);
        m_modelHint=gsfeature::Text(this,m_pEngineDevice,NO_ID,586,244,208,60);
        m_modelHint->SetTextAlign(TEXT_ALIGN_CENTER_X);
        auto* zoomHint=gsfeature::Text(this,m_pEngineDevice,NO_ID,640,488,100,16);
        zoomHint->SetTextAlign(TEXT_ALIGN_CENTER_X);
        zoomHint->SetText(gsfeature::Thai(L"\u0e2b\u0e21\u0e38\u0e19 / \u0e25\u0e39\u0e01\u0e25\u0e49\u0e2d\u0e0b\u0e39\u0e21").c_str(),D3DCOLOR_ARGB(255,155,168,185));

        m_mapPageText=gsfeature::Text(this,m_pEngineDevice,NO_ID,66,492,70,16);
        m_bossPageText=gsfeature::Text(this,m_pEngineDevice,NO_ID,266,248,230,16);
        m_dropPageText=gsfeature::Text(this,m_pEngineDevice,NO_ID,258,493,108,16);
        m_mapPageText->SetTextAlign(TEXT_ALIGN_CENTER_X);m_bossPageText->SetTextAlign(TEXT_ALIGN_CENTER_X);m_dropPageText->SetTextAlign(TEXT_ALIGN_CENTER_X);
        gsfeature::Button(this,m_pEngineDevice,MAP_PREV,20,489,40,"<");
        gsfeature::Button(this,m_pEngineDevice,MAP_NEXT,142,489,40,">");
        gsfeature::Button(this,m_pEngineDevice,BOSS_PREV,206,244,44,"<");
        gsfeature::Button(this,m_pEngineDevice,BOSS_NEXT,512,244,44,">");
        gsfeature::Button(this,m_pEngineDevice,DROP_PREV,206,490,44,"<");
        gsfeature::Button(this,m_pEngineDevice,DROP_NEXT,374,490,44,">");
        gsfeature::Button(this,m_pEngineDevice,REFRESH,12,524,116,gsfeature::Thai(L"\u0e23\u0e35\u0e40\u0e1f\u0e23\u0e0a\u0e02\u0e49\u0e2d\u0e21\u0e39\u0e25"));
        gsfeature::Button(this,m_pEngineDevice,RESET,136,524,116,gsfeature::Thai(L"\u0e23\u0e35\u0e40\u0e0b\u0e47\u0e17\u0e41\u0e1c\u0e19\u0e17\u0e35\u0e48"));
        auto* autoHint=gsfeature::Text(this,m_pEngineDevice,NO_ID,572,528,236,16);
        autoHint->SetTextAlign(TEXT_ALIGN_RIGHT);
        autoHint->SetText(gsfeature::Thai(L"\u0e2d\u0e31\u0e1b\u0e40\u0e14\u0e15\u0e2d\u0e31\u0e15\u0e42\u0e19\u0e21\u0e31\u0e15\u0e34\u0e17\u0e38\u0e01 5 \u0e27\u0e34\u0e19\u0e32\u0e17\u0e35").c_str(),D3DCOLOR_ARGB(255,155,168,185));
        gsfeature::Button(this,m_pEngineDevice,TURN_LEFT,582,485,54,"<");
        gsfeature::Button(this,m_pEngineDevice,TURN_RIGHT,744,485,54,">");
        ClearSelection();
    }
    void PageText(CBasicTextBoxEx* text,int page,size_t count,int perPage){
        char label[40];sprintf_s(label,"%d / %u",page+1,(unsigned)(count?((count-1)/perPage+1):1));
        text->SetText(label,NS_UITEXTCOLOR::WHITE);
    }
    SNATIVEID CurrentMap() const {SNATIVEID id;id.dwID=m_client->GetCharacter()->GetCurrentMapID();return id;}
    void ClearSelection() {
        m_selected=-1;m_drops.clear();m_dropPage=0;m_dropBoss=NATIVEID_NULL();++m_dropRequest;
        m_info->SetText(gsfeature::Thai(L"\u0e40\u0e25\u0e37\u0e2d\u0e01\u0e1a\u0e2d\u0e2a\u0e40\u0e1e\u0e37\u0e48\u0e2d\u0e14\u0e39\u0e02\u0e49\u0e2d\u0e21\u0e39\u0e25").c_str(),NS_UITEXTCOLOR::WHITE);m_skin=NULL;m_angle=0;
        m_modelHint->SetVisibleSingle(TRUE);
        m_modelHint->SetText(gsfeature::Thai(L"\u0e40\u0e25\u0e37\u0e2d\u0e01\u0e1a\u0e2d\u0e2a\u0e40\u0e1e\u0e37\u0e48\u0e2d\u0e14\u0e39\u0e23\u0e39\u0e1b\u0e25\u0e31\u0e01\u0e29\u0e13\u0e4c").c_str(),NS_UITEXTCOLOR::WHITE);
        m_mesh->DeleteMeshData(CUIMeshRender::MESH_ID_CHARACTER);DrawDrops();
    }
    void LoadMaps() {
        m_maps.clear();m_current=CurrentMap();m_maps.push_back(m_current);
        const GLMapList::FIELDMAP& maps=m_client->GetMapList();
        GLMapList::FIELDMAP_CITER current=maps.find(m_current.Id());
        for(GLMapList::FIELDMAP_CITER it=maps.begin();it!=maps.end();++it)
            if(it->second.IsUse() && it->second.GetId()!=m_current && !it->second.IsInstantMap()
                && current!=maps.end() && it->second.m_FieldServerID==current->second.m_FieldServerID) m_maps.push_back(it->second.GetId());
        std::vector<unsigned long> candidates;
        for(size_t i=0;i<m_maps.size();++i)candidates.push_back(m_maps[i].Id());
        m_mapFilter.Reset(candidates);BeginMapScan();
        m_maps.clear();m_map=NATIVEID_NULL();DrawMaps();
    }
    void BeginMapScan() {
        ++m_scanRequest;m_scanWaiting=false;m_scanIndex=0;m_scanTimeouts=0;m_scanElapsed=0;
        m_scanMap=NATIVEID_NULL();
    }
    void UpdateMapScan(float elapsed) {
        m_scanElapsed+=elapsed;
        if(m_scanWaiting){
            if(m_scanElapsed>=8){
                // A single timeout is unknown, not evidence that later maps are empty.
                // Advance one map; stop after three consecutive timeouts when the server
                // does not support this request or is unreachable.
                ++m_scanRequest;m_scanWaiting=false;++m_scanIndex;m_scanElapsed=0;
                if(++m_scanTimeouts>=3)m_scanIndex=m_mapFilter.Candidates().size();
                if(m_maps.empty())Request();
            }
            return;
        }
        const std::vector<unsigned long>& candidates=m_mapFilter.Candidates();
        if(m_scanIndex>=candidates.size() || m_scanElapsed<0.1f)return;
        gsfeature::BossMapRequest req;req.request=++m_scanRequest;
        req.map.dwID=candidates[m_scanIndex];m_scanMap=req.map;
        m_scanWaiting=true;m_scanElapsed=0;m_client->NETSENDTOFIELD(&req);
    }
    void UseAvailableMap() {
        m_map.dwID=gsfeature::ChooseBossMap(m_mapFilter.Visible(),m_current.Id(),NATIVEID_NULL().Id());
    }
    void RebuildMapList() {
        const std::vector<unsigned long> visible=m_mapFilter.Visible();
        m_maps.clear();
        for(size_t i=0;i<visible.size();++i){SNATIVEID id;id.dwID=visible[i];m_maps.push_back(id);}
        m_mapPage=(std::min)(m_mapPage,(int)(m_maps.empty()?0:(m_maps.size()-1)/18));
        bool changed=std::find(m_maps.begin(),m_maps.end(),m_map)==m_maps.end();
        if(changed){UseAvailableMap();m_mapPage=m_bossPage=0;}
        DrawMaps();
        if(changed)Request(true);
    }
    void DrawMaps() {
        m_mapsText->ClearText();
        for(size_t i=m_mapPage*18;i<m_maps.size() && i<size_t(m_mapPage*18+18);++i){
            std::string text=(m_maps[i]==m_map?"> ":"  ")+m_client->GetMapNameStr(m_maps[i]);
            int line=m_mapsText->AddOneLineText(text.c_str(),TRUE,m_maps[i]==m_map?NS_UITEXTCOLOR::LIGHTYELLOW:NS_UITEXTCOLOR::WHITE);m_mapsText->SetTextData(line,i);
        }
        PageText(m_mapPageText,m_mapPage,m_maps.size(),18);
    }
    std::string EmptyMapStatus() const {
        if(m_scanWaiting || m_scanIndex<m_mapFilter.Candidates().size())
            return gsfeature::Thai(L"\u0e01\u0e33\u0e25\u0e31\u0e07\u0e15\u0e23\u0e27\u0e08\u0e23\u0e32\u0e22\u0e0a\u0e37\u0e48\u0e2d\u0e41\u0e1c\u0e19\u0e17\u0e35\u0e48\u0e17\u0e35\u0e48\u0e21\u0e35\u0e1a\u0e2d\u0e2a...");
        if(m_mapFilter.UnknownCount())
            return gsfeature::Thai(L"\u0e22\u0e31\u0e07\u0e15\u0e23\u0e27\u0e08\u0e23\u0e32\u0e22\u0e0a\u0e37\u0e48\u0e2d\u0e41\u0e1c\u0e19\u0e17\u0e35\u0e48\u0e44\u0e21\u0e48\u0e44\u0e14\u0e49 \u0e01\u0e14\u0e23\u0e35\u0e40\u0e1f\u0e23\u0e0a");
        return gsfeature::Thai(L"\u0e44\u0e21\u0e48\u0e1e\u0e1a\u0e41\u0e1c\u0e19\u0e17\u0e35\u0e48\u0e17\u0e35\u0e48\u0e21\u0e35\u0e1a\u0e2d\u0e2a");
    }
    void Request(bool reset=false) {
        if(reset){ClearSelection();m_rows.clear();DrawBosses();}
        if(m_map==NATIVEID_NULL()){
            ++m_request;m_waiting=false;m_timedOut=false;m_incoming.clear();
            m_status->SetText(EmptyMapStatus().c_str(),m_mapFilter.UnknownCount()?NS_UITEXTCOLOR::LIGHTYELLOW:NS_UITEXTCOLOR::WHITE);
            return;
        }
        gsfeature::BossRequest req;req.request=++m_request;req.map=m_map;
        m_incoming.clear();m_waiting=true;m_timedOut=false;m_poll=0;
        m_client->NETSENDTOFIELD(&req);
        m_status->SetText(gsfeature::Thai(L"\u0e01\u0e33\u0e25\u0e31\u0e07\u0e15\u0e23\u0e27\u0e08\u0e2a\u0e2d\u0e1a\u0e08\u0e32\u0e01\u0e40\u0e0b\u0e34\u0e23\u0e4c\u0e1f\u0e40\u0e27\u0e2d\u0e23\u0e4c...").c_str(),NS_UITEXTCOLOR::LIGHTYELLOW);
    }
    std::string State(const gsfeature::BossRow& row) {
        gsfeature::BossStatus status=gsfeature::GetBossStatus(row.alive,row.timed,row.seconds);
        if(status==gsfeature::BOSS_ALIVE)return gsfeature::Thai(L"\u0e1a\u0e2d\u0e2a\u0e40\u0e01\u0e34\u0e14\u0e41\u0e25\u0e49\u0e27!");
        if(status==gsfeature::BOSS_CONDITIONAL)return "--:--:--"; // No configured timer: never invent one.
        if(status==gsfeature::BOSS_AWAITING_SERVER)return "00:00:00"; // Due, not proof of spawn.
        unsigned seconds=(unsigned)ceil(row.seconds);char time[40];sprintf_s(time,"%02u:%02u:%02u",seconds/3600,(seconds/60)%60,seconds%60);return time;
    }
    void DrawBosses() {
        m_bossText->ClearText();m_bossStatesText->ClearText();
        m_bossPage=(std::min)(m_bossPage,(int)(m_rows.empty()?0:(m_rows.size()-1)/8));
        for(size_t i=m_bossPage*8;i<m_rows.size() && i<size_t(m_bossPage*8+8);++i){
            std::string line=(m_selected==(int)i?"> ":"  ")+std::string(m_rows[i].name);
            int index=m_bossText->AddOneLineText(line.c_str(),TRUE,m_selected==(int)i?NS_UITEXTCOLOR::LIGHTYELLOW:NS_UITEXTCOLOR::WHITE);
            m_bossText->SetTextData(index,i);
            index=m_bossStatesText->AddOneLineText(State(m_rows[i]).c_str(),TRUE,m_rows[i].alive?NS_UITEXTCOLOR::GREEN:NS_UITEXTCOLOR::LIGHTYELLOW);
            m_bossStatesText->SetTextData(index,i);
        }
        PageText(m_bossPageText,m_bossPage,m_rows.size(),8);
    }
    void DrawDrops() {
        for(int i=0;i<24;++i){size_t index=m_dropPage*24+i;
            m_icons[i]->ResetItem();if(index<m_drops.size())m_icons[i]->SetItem(m_drops[index]);}
        PageText(m_dropPageText,m_dropPage,m_drops.size(),24);
    }
    void Select(int index) {
        ClearSelection();if(index<0 || index>=(int)m_rows.size()){DrawBosses();return;}
        m_selected=index;const gsfeature::BossRow& row=m_rows[index];m_layer=row.layer;m_slot=row.slot;
        char data[256];
        sprintf_s(data,"Lv: %lu\r\nHP: %lu\r\nATK: %lu-%lu\r\nDEF: %lu\r\nGold:\r\n%lu-%lu",
            row.level,row.hp,row.damageMin,row.damageMax,row.defense,row.moneyMin,row.moneyMax);
        m_info->ClearText();m_info->AddTextWithCRLF(data,NS_UITEXTCOLOR::LIGHTYELLOW);
        if(row.skin[0]){m_skin=m_mesh->LoadSkinChar(CUIMeshRender::MESH_ID_CHARACTER,row.skin);
            if(m_skin){m_skin->SelectAni(AN_GUARD_N,AN_SUB_NONE);m_distance=(std::max)(30.0f,m_skin->GetHeight()*1.6f);}}
        m_modelHint->SetVisibleSingle(m_skin==NULL);
        if(!m_skin)m_modelHint->SetText(gsfeature::Thai(L"\u0e44\u0e21\u0e48\u0e1e\u0e1a\u0e44\u0e1f\u0e25\u0e4c\u0e23\u0e39\u0e1b\u0e25\u0e31\u0e01\u0e29\u0e13\u0e4c .chf").c_str(),NS_UITEXTCOLOR::LIGHTYELLOW);
        gsfeature::BossDropRequest req;req.request=++m_dropRequest;req.map=m_map;req.boss=row.boss;m_dropBoss=row.boss;
        m_client->NETSENDTOFIELD(&req);DrawBosses();
    }
    void SetVisibleSingle(BOOL visible) override {
        CUIWindowEx::SetVisibleSingle(visible);++m_request;m_waiting=false;m_incoming.clear();m_rows.clear();
        ++m_scanRequest;m_scanWaiting=false;m_scanMap=NATIVEID_NULL();
        ClearSelection();m_bossPage=m_dropPage=m_mapPage=0;m_status->ClearText();m_bossText->ClearText();m_bossStatesText->ClearText();m_timedOut=false;
        if(visible){m_map=CurrentMap();LoadMaps();Request(true);}else{m_maps.clear();m_mapsText->ClearText();}
    }
    void Reply(NET_MSG_GENERIC* packet) {
        if(!IsVisible())return;
        if(packet->Type()==NET_MSG_GS_BOSS_END_FC && packet->Size()==sizeof(gsfeature::BossMapReply)){
            gsfeature::BossMapReply* reply=static_cast<gsfeature::BossMapReply*>(packet);
            if(!gsfeature::AcceptBossMapReply(m_scanWaiting,m_scanRequest,m_scanMap.Id(),reply->request,reply->map.Id())
                || (reply->known!=FALSE && reply->known!=TRUE) || (reply->hasBoss!=FALSE && reply->hasBoss!=TRUE))return;
            m_mapFilter.Confirm(reply->map.Id(),reply->known!=FALSE,reply->hasBoss!=FALSE);
            m_scanWaiting=false;++m_scanIndex;m_scanTimeouts=0;m_scanElapsed=0;RebuildMapList();return;
        }
        if(packet->Type()==NET_MSG_GS_BOSS_ROW_FC && packet->Size()==sizeof(gsfeature::BossRow)){
            gsfeature::BossRow* row=static_cast<gsfeature::BossRow*>(packet);
            if(row->request==m_request && row->map==m_map && m_waiting && !row->name[CHAR_SZNAME-1]
                && !row->skin[259] && !row->mapName[127])m_incoming.push_back(*row);
        }else if(packet->Type()==NET_MSG_GS_BOSS_END_FC && packet->Size()==sizeof(gsfeature::BossEnd)){
            gsfeature::BossEnd* end=static_cast<gsfeature::BossEnd*>(packet);
            if(end->request!=m_request || end->map!=m_map || !m_waiting)return;
            m_waiting=false;m_rows.swap(m_incoming);m_incoming.clear();
            if(m_selected>=0){bool found=false;for(size_t i=0;i<m_rows.size();++i)if(m_rows[i].layer==m_layer && m_rows[i].slot==m_slot && m_rows[i].boss==m_dropBoss){m_selected=(int)i;found=true;break;}
                if(!found)ClearSelection();}
            DrawBosses();m_status->SetText(m_rows.empty()?gsfeature::Thai(L"\u0e44\u0e21\u0e48\u0e1e\u0e1a\u0e1a\u0e2d\u0e2a\u0e43\u0e19\u0e41\u0e1c\u0e19\u0e17\u0e35\u0e48\u0e19\u0e35\u0e49").c_str():m_rows[0].mapName,NS_UITEXTCOLOR::WHITE);
        }else if(packet->Type()==NET_MSG_GS_BOSS_DROP_FC && packet->Size()==sizeof(gsfeature::BossDrops)){
            gsfeature::BossDrops* drops=static_cast<gsfeature::BossDrops*>(packet);
            if(drops->request!=m_dropRequest || drops->map!=m_map || drops->boss!=m_dropBoss || drops->count>gsfeature::DROP_PAGE_SIZE)return;
            for(WORD i=0;i<drops->count;++i)m_drops.push_back(drops->items[i]);if(drops->last)DrawDrops();
        }
    }
    void Update(int x,int y,BYTE lb,BYTE mb,BYTE rb,int scroll,float elapsed,BOOL first) override {
        CUIWindowEx::Update(x,y,lb,mb,rb,scroll,elapsed,first);if(!IsVisible())return;
        if(CurrentMap()!=m_current){m_map=CurrentMap();m_mapPage=0;LoadMaps();Request(true);}
        UpdateMapScan(elapsed);
        m_poll+=elapsed;for(size_t i=0;i<m_rows.size();++i)if(!m_rows[i].alive)m_rows[i].seconds=(std::max)(0.0f,m_rows[i].seconds-elapsed);
        if(m_waiting && m_poll>=8){++m_request;m_waiting=false;m_timedOut=true;m_incoming.clear();
            m_status->SetText(gsfeature::Thai(L"\u0e40\u0e0b\u0e34\u0e23\u0e4c\u0e1f\u0e40\u0e27\u0e2d\u0e23\u0e4c\u0e44\u0e21\u0e48\u0e15\u0e2d\u0e1a\u0e01\u0e25\u0e31\u0e1a \u0e01\u0e14\u0e23\u0e35\u0e40\u0e1f\u0e23\u0e0a\u0e40\u0e1e\u0e37\u0e48\u0e2d\u0e25\u0e2d\u0e07\u0e43\u0e2b\u0e21\u0e48").c_str(),NS_UITEXTCOLOR::RED);}
        if(m_map!=NATIVEID_NULL() && !m_waiting && !m_timedOut && m_poll>=5)Request();
        DrawBosses();
        if(m_skin){D3DXMATRIX world,view,projection;D3DXMatrixRotationY(&world,m_angle);world._42=-m_skin->GetHeight()/2;
            D3DXVECTOR3 eye(0,0,-m_distance),target(0,0,0),up(0,1,0);D3DXMatrixLookAtLH(&view,&eye,&target,&up);
            D3DXMatrixPerspectiveFovLH(&projection,D3DX_PI/4,216.0f/398.0f,1,2000);
            m_skin->SetWorldMatrix(world);m_skin->SetViewMatrix(view,eye);m_skin->SetProjMatrix(projection);}
        if(scroll && CHECK_MOUSE_IN(m_mesh->GetMessageEx()))m_distance=(std::max)(10.0f,(std::min)(1000.0f,m_distance-scroll*4.0f));
    }
    void TranslateUIMessage(UIGUID id,DWORD message) override {
        CUIWindowEx::TranslateUIMessage(id,message);
        if(id>=ICONS && id<ICONS+24 && CHECK_MOUSE_IN(message)){
            SNATIVEID item=m_icons[id-ICONS]->GetItemID();if(item!=NATIVEID_NULL())m_pInterface->SHOW_ITEM_INFO(SITEMCUSTOM(item),FALSE,FALSE,FALSE,FALSE,FALSE,USHRT_MAX,USHRT_MAX);}
        if(!CHECK_MOUSEIN_LBUPLIKE(message))return;
        if(id==MAPS){int line=m_mapsText->GetSelectPos();if(line>=0 && line<m_mapsText->GetCount()){
            size_t index=m_mapsText->GetTextData(line);if(index<m_maps.size()){m_map=m_maps[index];m_bossPage=0;DrawMaps();Request(true);}}}
        if(id==BOSSES || id==BOSS_STATES){CBasicTextBoxEx* column=id==BOSSES?m_bossText:m_bossStatesText;
            int line=column->GetSelectPos();if(line>=0 && line<column->GetCount()){
            int index=(int)column->GetTextData(line);Select(index==m_selected?-1:index);}}
        if(id==MAP_PREV && m_mapPage>0){--m_mapPage;DrawMaps();}
        if(id==MAP_NEXT && size_t((m_mapPage+1)*18)<m_maps.size()){++m_mapPage;DrawMaps();}
        if(id==BOSS_PREV && m_bossPage>0){--m_bossPage;DrawBosses();}
        if(id==BOSS_NEXT && size_t((m_bossPage+1)*8)<m_rows.size()){++m_bossPage;DrawBosses();}
        if(id==DROP_PREV && m_dropPage>0){--m_dropPage;DrawDrops();}
        if(id==DROP_NEXT && size_t((m_dropPage+1)*24)<m_drops.size()){++m_dropPage;DrawDrops();}
        if(id==REFRESH){BeginMapScan();Request();}
        if(id==RESET){UseAvailableMap();m_mapPage=m_bossPage=0;DrawMaps();Request(true);}
        if(id==TURN_LEFT)m_angle-=0.35f;if(id==TURN_RIGHT)m_angle+=0.35f;
    }
};

#include "AutoHuntWindows.inc"
#include "HudShortcutBar.h"
#include "GmFakeConsole.inc"
#include "AutoPotionWindows.inc"

void CInnerInterface::CreateGsFeatureWindows(CPointShopWindow* shop) {
    if(!uiman::GetInnerUIMan().FindControl(gsfeature::AUTO_WINDOW_ID)){
        CGsAutoHuntWindow* window=new CGsAutoHuntWindow(m_pGaeaClient,this,m_pEngineDevice);
        window->Create(gsfeature::AUTO_WINDOW_ID,"BASIC_WINDOW",UI_FLAG_XSIZE|UI_FLAG_YSIZE);
        window->CreateBaseWindowLightGray("FRIEND_WINDOW","Auto Hunt");
        const long size=uiman::GetInnerUIMan().GetResolution();
        gsautohunt::Rect pos=gsautohunt::WindowPosition((float)HIWORD(size),(float)LOWORD(size));
        gsfeature::Place(window,UIRECT(pos.x,pos.y,pos.w,pos.h));window->CreateSubControl();window->SetGlobalPos(window->GetLocalPos());
        UiRegisterControl(window,true);UiHideGroup(gsfeature::AUTO_WINDOW_ID);
    }
    if(!uiman::GetInnerUIMan().FindControl(gsfeature::AUTO_AREA_ID)){
        CGsAutoHuntArea* area=new CGsAutoHuntArea(m_pGaeaClient,m_pEngineDevice);
        area->Create(gsfeature::AUTO_AREA_ID,"TARGETINFO_DISPLAY");area->CreateSubControl();
        UiRegisterControl(area);UiShowGroupBottom(gsfeature::AUTO_AREA_ID);
    }
    if(!m_pGsGiftWindow){m_pGsGiftWindow=new CGsGiftWindow(m_pGaeaClient,this,m_pEngineDevice,shop);
        m_pGsGiftWindow->Create(gsfeature::GIFT_WINDOW_ID,"BASIC_WINDOW",UI_FLAG_XSIZE|UI_FLAG_YSIZE);
        std::string title=gsfeature::Thai(L"\u0e40\u0e25\u0e37\u0e2d\u0e01\u0e40\u0e1e\u0e37\u0e48\u0e2d\u0e19\u0e40\u0e1e\u0e37\u0e48\u0e2d\u0e23\u0e31\u0e1a\u0e02\u0e2d\u0e07\u0e02\u0e27\u0e31\u0e0d");
        m_pGsGiftWindow->CreateBaseWindowLightGray("FRIEND_WINDOW",title.c_str());
        gsfeature::Place(m_pGsGiftWindow,UIRECT(60,60,340,435));m_pGsGiftWindow->CreateSubControl();m_pGsGiftWindow->SetGlobalPos(m_pGsGiftWindow->GetLocalPos());UiRegisterControl(m_pGsGiftWindow,true);UiHideGroup(gsfeature::GIFT_WINDOW_ID);}
    if(!m_pGsBossWindow){m_pGsBossWindow=new CGsBossWindow(m_pGaeaClient,this,m_pEngineDevice);
        m_pGsBossWindow->Create(gsfeature::BOSS_WINDOW_ID,"BASIC_WINDOW",UI_FLAG_XSIZE|UI_FLAG_YSIZE);
        m_pGsBossWindow->CreateBaseWindowLightGray("FRIEND_WINDOW","Boss View");
        gsfeature::Place(m_pGsBossWindow,UIRECT(10,30,820,560));m_pGsBossWindow->CreateSubControl();m_pGsBossWindow->SetGlobalPos(m_pGsBossWindow->GetLocalPos());UiRegisterControl(m_pGsBossWindow,true);UiHideGroup(gsfeature::BOSS_WINDOW_ID);}
}
void CInnerInterface::CreateGsBossHudButton() {
    // AutoPotion is independent of PointShop creation and availability.
    if(!uiman::GetInnerUIMan().FindControl(gsfeature::AUTO_POTION_WINDOW_ID)){
        auto* window=new CGsAutoPotionWindow(this,m_pEngineDevice);
        window->Create(gsfeature::AUTO_POTION_WINDOW_ID,"BASIC_WINDOW",UI_FLAG_XSIZE|UI_FLAG_YSIZE);
        const auto title=gsfeature::Thai(L"\u0e23\u0e30\u0e1a\u0e1a\u0e1b\u0e31\u0e4a\u0e21\u0e22\u0e32\u0e2d\u0e31\u0e15\u0e42\u0e19\u0e21\u0e31\u0e15\u0e34");
        window->CreateBaseWindowLightGray("FRIEND_WINDOW",title.c_str());
        const long resolution=uiman::GetInnerUIMan().GetResolution();
        const auto pos=gsautopotion::ui::PanelPosition(static_cast<float>(HIWORD(resolution)),static_cast<float>(LOWORD(resolution)));
        gsfeature::Place(window,gsfeature::UiRect(pos));window->CreateSubControl();window->SetGlobalPos(window->GetLocalPos());
        UiRegisterControl(window,true);UiHideGroup(gsfeature::AUTO_POTION_WINDOW_ID);
    }
    if(!uiman::GetInnerUIMan().FindControl(gsfeature::AUTO_POTION_GEAR_ID)){
        auto* gear=new CGsAutoPotionGear(this,m_pEngineDevice);
        gear->Create(gsfeature::AUTO_POTION_GEAR_ID,"MACRO_OPTION_BUTTON",UI_FLAG_DEFAULT);
        gear->SetLocalPos(UIRECT(0,0,22,22));gear->CreateSubControl();
        UiRegisterControl(gear);UiShowGroupBottom(gsfeature::AUTO_POTION_GEAR_ID);
    }
    // One native shortcut bar replaces the old separate B/A notification icons.
    if(!uiman::GetInnerUIMan().FindControl(gsfeature::BOSS_HUD_BUTTON_ID)){
        auto* bar=new CGsHudShortcutBar(this,m_pEngineDevice);
        bar->Create(gsfeature::BOSS_HUD_BUTTON_ID,"NOTIFY_BUTTON",UI_FLAG_DEFAULT);
        bar->CreateSubControl();
        if(!UiRegisterControl(bar)){delete bar;return;}
    }
    UiShowGroupBottom(gsfeature::BOSS_HUD_BUTTON_ID);
}
void CInnerInterface::GsOpenGiftWindow(){if(m_pGsGiftWindow)UiShowGroupFocus(gsfeature::GIFT_WINDOW_ID);}
void CInnerInterface::GsOpenBossWindow(){if(m_pGsBossWindow){if(UiIsVisibleGroup(gsfeature::BOSS_WINDOW_ID))UiHideGroup(gsfeature::BOSS_WINDOW_ID);else UiShowGroupFocus(gsfeature::BOSS_WINDOW_ID);}}
bool CInnerInterface::GsGiftPending() const {return m_pGsGiftWindow && m_pGsGiftWindow->Pending();}
void CInnerInterface::GsShopBuyReply(){if(m_pGsGiftWindow)m_pGsGiftWindow->BuyDone();}
bool CInnerInterface::GsBuyCart(){return m_pGsGiftWindow && m_pGsGiftWindow->BuySelf();}
void CInnerInterface::GsFeatureReply(NET_MSG_GENERIC* packet){
    if(!packet)return;
    if(packet->Type()==NET_MSG_GS_FAKE_CONSOLE_FC){if(m_pGsFakeConsole)m_pGsFakeConsole->Reply(packet);return;}
    if(packet->Type()==NET_MSG_GS_GIFT_FC){if(m_pGsGiftWindow)m_pGsGiftWindow->Reply(packet);}
    else if(m_pGsBossWindow)m_pGsBossWindow->Reply(packet);
}
