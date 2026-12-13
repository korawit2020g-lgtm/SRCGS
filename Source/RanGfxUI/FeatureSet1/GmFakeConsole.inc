#include "../../RanLogic/FeatureSet1/GmFakeProtocol.h"
#include "AutoHuntChoice.h"
#include "../../EngineLib/GUInterface/UIEditBox.h"
#include "../../EngineLib/GUInterface/UIKeyCheck.h"
#include <cmath>
#include <cstring>

class CGsFakeConsole : public CUIWindowEx {
    enum { ROWS=ID_NEXT+100,COUNT_LESS,COUNT_MORE,SPAWN,REMOVE,REMOVE_ALL,PAUSE,RESUME,FARM,FARM_ALL,ENEMY,ENEMY_ALL,TOWER,TOWER_ALL,REFRESH,PREV,NEXT,CLOSE,
        TAB_MERCHANT,TAB_FARM,TAB_PVP,BUTTON_END,COUNT_EDIT };
    enum Role { MerchantRole,FarmRole,PvpRole,AllRoles=-1 };
    GLGaeaClient* m_client;
    CBasicTextBoxEx *m_rowsText,*m_detail,*m_status,*m_pageText,*m_roleTitle,*m_roleInfo,*m_countLabel,*m_listTitle;
    CUIEditBox* m_countText;
    CUIGroup* m_countBackground;
    CGsAutoHuntChoice* m_buttons[BUTTON_END-COUNT_LESS];
    std::vector<gsfake::Row> m_rows;
    std::vector<gsfake::Row> m_pendingRows;
    DWORD m_selected,m_request,m_sentTick,m_refreshTick;
    DWORD m_listOffset;
    WORD m_action,m_spawnCount;
    int m_page;
    Role m_role,m_sentRole;
    long m_resolution;
    bool m_waiting,m_uncertain,m_backgroundList;

    bool Authorized()const{return m_client && m_client->GetCharacter() && m_client->GetCharacter()->UserLevel()>=USER_GM3;}
    static WORD CountValue(const char* text){
        unsigned value=0;
        if(!text || !*text)return 1;
        for(;*text;++text){
            if(*text<'0' || *text>'9')return 1;
            value=(std::min)(unsigned(gsfake::MAX_SPAWN),value*10u+unsigned(*text-'0'));
        }
        return static_cast<WORD>((std::max)(1u,value));
    }
    void NormalizeCount(bool endEdit=true){
        if(!m_countText)return;
        m_spawnCount=CountValue(m_countText->GetEditString());
        if(endEdit)m_countText->EndEdit();
        m_countText->SetEditString(std::to_string(m_spawnCount).c_str());
    }
    const gsfake::Row* Selected()const{
        for(const auto& row:m_rows)if(row.actor==m_selected)return &row;
        return NULL;
    }
    static std::string StateName(WORD state){
        const wchar_t* names[]={L"\u0e22\u0e37\u0e19\u0e19\u0e34\u0e48\u0e07",L"\u0e2b\u0e22\u0e38\u0e14\u0e0a\u0e31\u0e48\u0e27\u0e04\u0e23\u0e32\u0e27",L"\u0e40\u0e14\u0e34\u0e19\u0e2d\u0e34\u0e2a\u0e23\u0e30",L"\u0e15\u0e48\u0e2d\u0e2a\u0e39\u0e49",L"\u0e23\u0e2d\u0e40\u0e01\u0e34\u0e14"};
        return gsfeature::Thai(state<sizeof(names)/sizeof(*names)?names[state]:L"\u0e44\u0e21\u0e48\u0e17\u0e23\u0e32\u0e1a");
    }
    static void ThaiText(CBasicTextBoxEx* control,const wchar_t* value,D3DCOLOR color){
        const std::string text=gsfeature::Thai(value);control->SetText(text.c_str(),color);
    }
    static std::string ReplyStatus(WORD result,WORD action,WORD count,WORD profile,const char* code=NULL){
        const wchar_t* value=NULL;
        if(profile==gsfake::FarmProfile && result!=gsfake::OK && code){
            if(!std::strcmp(code,"farm_loading"))value=L"\u0e01\u0e33\u0e25\u0e31\u0e07\u0e42\u0e2b\u0e25\u0e14\u0e1a\u0e31\u0e0d\u0e0a\u0e35 AI \u0e01\u0e23\u0e38\u0e13\u0e32\u0e23\u0e2d\u0e2a\u0e31\u0e01\u0e04\u0e23\u0e39\u0e48";
            else if(!std::strcmp(code,"farm_saving"))value=L"\u0e01\u0e33\u0e25\u0e31\u0e07\u0e1a\u0e31\u0e19\u0e17\u0e36\u0e01\u0e02\u0e49\u0e2d\u0e21\u0e39\u0e25 AI \u0e01\u0e23\u0e38\u0e13\u0e32\u0e23\u0e2d\u0e2a\u0e31\u0e01\u0e04\u0e23\u0e39\u0e48";
            else if(!std::strcmp(code,"farm_no_account"))value=L"\u0e44\u0e21\u0e48\u0e21\u0e35\u0e1a\u0e31\u0e0d\u0e0a\u0e35 AI \u0e27\u0e48\u0e32\u0e07 \u0e01\u0e23\u0e38\u0e13\u0e32\u0e40\u0e15\u0e23\u0e35\u0e22\u0e21\u0e1a\u0e31\u0e0d\u0e0a\u0e35\u0e40\u0e1e\u0e34\u0e48\u0e21";
            else if(!std::strcmp(code,"farm_database_error"))value=L"\u0e42\u0e2b\u0e25\u0e14\u0e2b\u0e23\u0e37\u0e2d\u0e1a\u0e31\u0e19\u0e17\u0e36\u0e01\u0e1a\u0e31\u0e0d\u0e0a\u0e35 AI \u0e44\u0e21\u0e48\u0e2a\u0e33\u0e40\u0e23\u0e47\u0e08 \u0e01\u0e23\u0e38\u0e13\u0e32\u0e25\u0e2d\u0e07\u0e43\u0e2b\u0e21\u0e48";
            else if(!std::strcmp(code,"farm_inventory_full"))value=L"\u0e01\u0e23\u0e30\u0e40\u0e1b\u0e4b\u0e32 AI \u0e40\u0e15\u0e47\u0e21 \u0e2b\u0e22\u0e38\u0e14\u0e1f\u0e32\u0e23\u0e4c\u0e21\u0e0a\u0e31\u0e48\u0e27\u0e04\u0e23\u0e32\u0e27";
            else if(!std::strcmp(code,"farm_spawn_failed"))value=L"\u0e2a\u0e23\u0e49\u0e32\u0e07 AI \u0e44\u0e21\u0e48\u0e2a\u0e33\u0e40\u0e23\u0e47\u0e08 \u0e01\u0e23\u0e38\u0e13\u0e32\u0e25\u0e2d\u0e07\u0e43\u0e2b\u0e21\u0e48";
            if(value)return gsfeature::Thai(value);
        }
        if(result==gsfake::OK){
            switch(action){
            case gsfake::Spawn:value=L"\u0e2a\u0e23\u0e49\u0e32\u0e07\u0e15\u0e31\u0e27\u0e25\u0e30\u0e04\u0e23\u0e43\u0e19\u0e2b\u0e21\u0e27\u0e14\u0e19\u0e35\u0e49\u0e41\u0e25\u0e49\u0e27";break;
            case gsfake::Despawn:value=L"\u0e25\u0e1a\u0e15\u0e31\u0e27\u0e17\u0e35\u0e48\u0e40\u0e25\u0e37\u0e2d\u0e01\u0e41\u0e25\u0e49\u0e27";break;
            case gsfake::DespawnAll:value=L"\u0e25\u0e1a\u0e15\u0e31\u0e27\u0e25\u0e30\u0e04\u0e23\u0e43\u0e19\u0e2b\u0e21\u0e27\u0e14\u0e19\u0e35\u0e49\u0e41\u0e25\u0e49\u0e27";break;
            case gsfake::Pause:value=L"\u0e2b\u0e22\u0e38\u0e14\u0e15\u0e31\u0e27\u0e17\u0e35\u0e48\u0e40\u0e25\u0e37\u0e2d\u0e01\u0e41\u0e25\u0e49\u0e27";break;
            case gsfake::Resume:value=L"\u0e43\u0e2b\u0e49\u0e15\u0e31\u0e27\u0e17\u0e35\u0e48\u0e40\u0e25\u0e37\u0e2d\u0e01\u0e17\u0e33\u0e15\u0e48\u0e2d\u0e41\u0e25\u0e49\u0e27";break;
            case gsfake::Wander:value=L"\u0e43\u0e2b\u0e49\u0e15\u0e31\u0e27\u0e17\u0e35\u0e48\u0e40\u0e25\u0e37\u0e2d\u0e01\u0e40\u0e14\u0e34\u0e19\u0e2d\u0e34\u0e2a\u0e23\u0e30\u0e41\u0e25\u0e49\u0e27";break;
            case gsfake::Combat:value=L"\u0e43\u0e2b\u0e49\u0e15\u0e31\u0e27\u0e17\u0e35\u0e48\u0e40\u0e25\u0e37\u0e2d\u0e01\u0e15\u0e48\u0e2d\u0e2a\u0e39\u0e49\u0e41\u0e25\u0e49\u0e27";break;
            case gsfake::CombatAll:value=L"\u0e43\u0e2b\u0e49\u0e17\u0e31\u0e49\u0e07\u0e01\u0e25\u0e38\u0e48\u0e21\u0e15\u0e48\u0e2d\u0e2a\u0e39\u0e49\u0e41\u0e25\u0e49\u0e27";break;
            case gsfake::Farm:value=L"\u0e40\u0e23\u0e34\u0e48\u0e21\u0e1f\u0e32\u0e23\u0e4c\u0e21\u0e15\u0e31\u0e27\u0e17\u0e35\u0e48\u0e40\u0e25\u0e37\u0e2d\u0e01\u0e41\u0e25\u0e49\u0e27";break;
            case gsfake::FarmAll:value=L"\u0e40\u0e23\u0e34\u0e48\u0e21\u0e1f\u0e32\u0e23\u0e4c\u0e21\u0e17\u0e31\u0e49\u0e07\u0e01\u0e25\u0e38\u0e48\u0e21\u0e41\u0e25\u0e49\u0e27";break;
            case gsfake::AttackEnemy:value=L"\u0e2a\u0e31\u0e48\u0e07\u0e15\u0e31\u0e27\u0e17\u0e35\u0e48\u0e40\u0e25\u0e37\u0e2d\u0e01\u0e15\u0e35\u0e28\u0e31\u0e15\u0e23\u0e39\u0e41\u0e25\u0e49\u0e27";break;
            case gsfake::AttackEnemyAll:value=L"\u0e2a\u0e31\u0e48\u0e07\u0e17\u0e31\u0e49\u0e07\u0e01\u0e25\u0e38\u0e48\u0e21\u0e15\u0e35\u0e28\u0e31\u0e15\u0e23\u0e39\u0e41\u0e25\u0e49\u0e27";break;
            case gsfake::AttackTower:value=L"\u0e2a\u0e31\u0e48\u0e07\u0e15\u0e31\u0e27\u0e17\u0e35\u0e48\u0e40\u0e25\u0e37\u0e2d\u0e01\u0e15\u0e35\u0e40\u0e2a\u0e32\u0e41\u0e25\u0e49\u0e27";break;
            case gsfake::AttackTowerAll:value=L"\u0e2a\u0e31\u0e48\u0e07\u0e17\u0e31\u0e49\u0e07\u0e01\u0e25\u0e38\u0e48\u0e21\u0e15\u0e35\u0e40\u0e2a\u0e32\u0e41\u0e25\u0e49\u0e27";break;
            default:value=count?L"\u0e1e\u0e23\u0e49\u0e2d\u0e21\u0e41\u0e25\u0e49\u0e27 \u0e40\u0e25\u0e37\u0e2d\u0e01 AI \u0e40\u0e1e\u0e37\u0e48\u0e2d\u0e08\u0e31\u0e14\u0e01\u0e32\u0e23":L"\u0e22\u0e31\u0e07\u0e44\u0e21\u0e48\u0e21\u0e35 AI \u0e43\u0e19\u0e2b\u0e21\u0e27\u0e14\u0e19\u0e35\u0e49 \u0e40\u0e25\u0e37\u0e2d\u0e01\u0e08\u0e33\u0e19\u0e27\u0e19\u0e41\u0e25\u0e49\u0e27\u0e01\u0e14\u0e2a\u0e23\u0e49\u0e32\u0e07";break;
            }
        }else switch(result){
            case gsfake::Disabled:value=profile==gsfake::FarmProfile?L"AI \u0e1f\u0e32\u0e23\u0e4c\u0e21\u0e22\u0e31\u0e07\u0e44\u0e21\u0e48\u0e1e\u0e23\u0e49\u0e2d\u0e21 \u0e15\u0e23\u0e27\u0e08\u0e1a\u0e31\u0e0d\u0e0a\u0e35\u0e41\u0e25\u0e30\u0e04\u0e48\u0e32\u0e23\u0e30\u0e1a\u0e1a":L"\u0e23\u0e30\u0e1a\u0e1a AI \u0e22\u0e31\u0e07\u0e44\u0e21\u0e48\u0e40\u0e1b\u0e34\u0e14\u0e43\u0e0a\u0e49\u0e07\u0e32\u0e19";break;
            case gsfake::Invalid:value=L"\u0e04\u0e33\u0e2a\u0e31\u0e48\u0e07\u0e44\u0e21\u0e48\u0e16\u0e39\u0e01\u0e15\u0e49\u0e2d\u0e07 \u0e01\u0e23\u0e38\u0e13\u0e32\u0e42\u0e2b\u0e25\u0e14\u0e23\u0e32\u0e22\u0e01\u0e32\u0e23\u0e43\u0e2b\u0e21\u0e48";break;
            case gsfake::Denied:value=L"\u0e2a\u0e34\u0e17\u0e18\u0e34\u0e4c\u0e44\u0e21\u0e48\u0e40\u0e1e\u0e35\u0e22\u0e07\u0e1e\u0e2d\u0e2a\u0e33\u0e2b\u0e23\u0e31\u0e1a\u0e04\u0e33\u0e2a\u0e31\u0e48\u0e07\u0e19\u0e35\u0e49";break;
            case gsfake::Busy:value=profile==gsfake::FarmProfile && (action==gsfake::Spawn || action==gsfake::List)?L"\u0e01\u0e33\u0e25\u0e31\u0e07\u0e42\u0e2b\u0e25\u0e14\u0e1a\u0e31\u0e0d\u0e0a\u0e35 AI \u0e01\u0e23\u0e38\u0e13\u0e32\u0e23\u0e2d\u0e2a\u0e31\u0e01\u0e04\u0e23\u0e39\u0e48":L"\u0e01\u0e23\u0e38\u0e13\u0e32\u0e23\u0e2d\u0e2a\u0e31\u0e01\u0e04\u0e23\u0e39\u0e48\u0e41\u0e25\u0e49\u0e27\u0e25\u0e2d\u0e07\u0e43\u0e2b\u0e21\u0e48";break;
            case gsfake::Limit:value=L"\u0e08\u0e33\u0e19\u0e27\u0e19 AI \u0e16\u0e36\u0e07\u0e02\u0e35\u0e14\u0e08\u0e33\u0e01\u0e31\u0e14\u0e41\u0e25\u0e49\u0e27";break;
            case gsfake::NotFound:value=L"\u0e44\u0e21\u0e48\u0e1e\u0e1a\u0e15\u0e31\u0e27\u0e17\u0e35\u0e48\u0e40\u0e25\u0e37\u0e2d\u0e01 \u0e01\u0e23\u0e38\u0e13\u0e32\u0e42\u0e2b\u0e25\u0e14\u0e23\u0e32\u0e22\u0e01\u0e32\u0e23\u0e43\u0e2b\u0e21\u0e48";break;
            case gsfake::UnsafeMap:value=L"\u0e1e\u0e37\u0e49\u0e19\u0e17\u0e35\u0e48\u0e19\u0e35\u0e49\u0e44\u0e21\u0e48\u0e2d\u0e19\u0e38\u0e0d\u0e32\u0e15\u0e43\u0e2b\u0e49\u0e17\u0e33\u0e04\u0e33\u0e2a\u0e31\u0e48\u0e07\u0e19\u0e35\u0e49";break;
            case gsfake::Failed:value=L"\u0e17\u0e33\u0e04\u0e33\u0e2a\u0e31\u0e48\u0e07\u0e44\u0e21\u0e48\u0e2a\u0e33\u0e40\u0e23\u0e47\u0e08 \u0e01\u0e23\u0e38\u0e13\u0e32\u0e42\u0e2b\u0e25\u0e14\u0e23\u0e32\u0e22\u0e01\u0e32\u0e23\u0e43\u0e2b\u0e21\u0e48";break;
            case gsfake::Partial:value=L"\u0e2a\u0e33\u0e40\u0e23\u0e47\u0e08\u0e1a\u0e32\u0e07\u0e2a\u0e48\u0e27\u0e19 \u0e01\u0e23\u0e38\u0e13\u0e32\u0e15\u0e23\u0e27\u0e08\u0e23\u0e32\u0e22\u0e01\u0e32\u0e23 AI";break;
            case gsfake::Stale:value=L"\u0e04\u0e33\u0e2a\u0e31\u0e48\u0e07\u0e2b\u0e21\u0e14\u0e2d\u0e32\u0e22\u0e38 \u0e01\u0e23\u0e38\u0e13\u0e32\u0e42\u0e2b\u0e25\u0e14\u0e23\u0e32\u0e22\u0e01\u0e32\u0e23\u0e43\u0e2b\u0e21\u0e48";break;
            default:value=L"\u0e44\u0e21\u0e48\u0e2a\u0e32\u0e21\u0e32\u0e23\u0e16\u0e17\u0e33\u0e04\u0e33\u0e2a\u0e31\u0e48\u0e07\u0e19\u0e35\u0e49\u0e44\u0e14\u0e49 \u0e01\u0e23\u0e38\u0e13\u0e32\u0e42\u0e2b\u0e25\u0e14\u0e23\u0e32\u0e22\u0e01\u0e32\u0e23\u0e43\u0e2b\u0e21\u0e48";break;
        }
        std::string text=gsfeature::Thai(value);
        if(result==gsfake::OK || result==gsfake::Partial)text+=gsfeature::Thai(L"   \u0e23\u0e27\u0e21 ")+std::to_string(count)+gsfeature::Thai(L" \u0e15\u0e31\u0e27");
        return text;
    }
    CGsAutoHuntChoice* Button(UIGUID id,float x,float y,float width,const std::string& label){
        auto* control=new CGsAutoHuntChoice(m_pEngineDevice);
        control->CreateSub(this,"FRIEND_LIST_TEXTBOX",UI_FLAG_DEFAULT,id);
        control->SetLocalPos(UIRECT(x,y,width,22));control->CreateSkin();control->SetOneLineText(label);
        RegisterControl(control);m_buttons[id-COUNT_LESS]=control;return control;
    }
    void Status(const std::string& text,D3DCOLOR color=NS_UITEXTCOLOR::LIGHTYELLOW){
        if(m_status)m_status->SetText(text.c_str(),color);
    }
    void PollTimeout(){
        if(m_waiting && static_cast<DWORD>(GetTickCount()-m_sentTick)>=10000u){
            if(m_backgroundList){m_waiting=false;m_backgroundList=false;m_pendingRows.clear();m_refreshTick=GetTickCount();return;}
            m_waiting=false;m_uncertain=true;
            Status(gsfeature::Thai(L"\u0e23\u0e2d\u0e04\u0e33\u0e15\u0e2d\u0e1a\u0e19\u0e32\u0e19\u0e40\u0e01\u0e34\u0e19\u0e44\u0e1b \u0e01\u0e14\u0e42\u0e2b\u0e25\u0e14\u0e23\u0e32\u0e22\u0e01\u0e32\u0e23\u0e01\u0e48\u0e2d\u0e19\u0e2a\u0e31\u0e48\u0e07\u0e2d\u0e35\u0e01\u0e04\u0e23\u0e31\u0e49\u0e07"),NS_UITEXTCOLOR::RED);
        }
    }
    static Role RoleFor(UIGUID id){
        switch(id){
        case FARM:case FARM_ALL:return FarmRole;
        case ENEMY:case ENEMY_ALL:case TOWER:case TOWER_ALL:return PvpRole;
        default:return AllRoles;
        }
    }
    WORD Profile()const{return static_cast<WORD>(m_role==FarmRole?gsfake::FarmProfile:m_role==PvpRole?gsfake::PvpProfile:gsfake::LegacyProfile);}
    void ApplyRole(BOOL visible){
        if(!m_roleTitle)return;
        if(!visible || m_role==MerchantRole)NormalizeCount();
        const wchar_t* titles[]={L"\u0e02\u0e49\u0e2d\u0e21\u0e39\u0e25\u0e23\u0e49\u0e32\u0e19\u0e04\u0e49\u0e32",L"AI \u0e1f\u0e32\u0e23\u0e4c\u0e21\u0e21\u0e2d\u0e19\u0e2a\u0e40\u0e15\u0e2d\u0e23\u0e4c",L"AI \u0e15\u0e48\u0e2d\u0e2a\u0e39\u0e49"};
        const wchar_t* lists[]={L"\u0e23\u0e32\u0e22\u0e01\u0e32\u0e23\u0e40\u0e14\u0e34\u0e21\u0e43\u0e19\u0e41\u0e1c\u0e19\u0e17\u0e35\u0e48\u0e19\u0e35\u0e49",L"\u0e23\u0e32\u0e22\u0e0a\u0e37\u0e48\u0e2d AI \u0e1f\u0e32\u0e23\u0e4c\u0e21\u0e43\u0e19\u0e41\u0e1c\u0e19\u0e17\u0e35\u0e48\u0e19\u0e35\u0e49",L"\u0e23\u0e32\u0e22\u0e0a\u0e37\u0e48\u0e2d AI \u0e15\u0e48\u0e2d\u0e2a\u0e39\u0e49\u0e43\u0e19\u0e41\u0e1c\u0e19\u0e17\u0e35\u0e48\u0e19\u0e35\u0e49"};
        ThaiText(m_roleTitle,titles[m_role],NS_UITEXTCOLOR::LIGHTYELLOW);
        ThaiText(m_listTitle,lists[m_role],NS_UITEXTCOLOR::LIGHTYELLOW);
        m_roleInfo->ClearText();
        const wchar_t* descriptions[3][3]={
            {L"\u0e43\u0e0a\u0e49\u0e1a\u0e31\u0e0d\u0e0a\u0e35\u0e23\u0e49\u0e32\u0e19\u0e04\u0e49\u0e32\u0e17\u0e35\u0e48\u0e15\u0e31\u0e49\u0e07\u0e04\u0e48\u0e32\u0e44\u0e27\u0e49",L"\u0e08\u0e31\u0e14\u0e01\u0e32\u0e23\u0e15\u0e32\u0e21\u0e04\u0e48\u0e32\u0e40\u0e0b\u0e34\u0e23\u0e4c\u0e1f\u0e40\u0e27\u0e2d\u0e23\u0e4c",L"\u0e2b\u0e21\u0e27\u0e14\u0e19\u0e35\u0e49\u0e22\u0e31\u0e07\u0e44\u0e21\u0e48\u0e2a\u0e23\u0e49\u0e32\u0e07\u0e23\u0e49\u0e32\u0e19\u0e43\u0e2b\u0e21\u0e48"},
            {L"\u0e04\u0e49\u0e19\u0e2b\u0e32\u0e41\u0e25\u0e30\u0e15\u0e35\u0e21\u0e2d\u0e19\u0e2a\u0e40\u0e15\u0e2d\u0e23\u0e4c",L"\u0e40\u0e01\u0e47\u0e1a\u0e02\u0e2d\u0e07\u0e43\u0e19\u0e1a\u0e31\u0e0d\u0e0a\u0e35 AI \u0e41\u0e22\u0e01",L"\u0e04\u0e25\u0e30\u0e2d\u0e32\u0e0a\u0e35\u0e1e\u0e15\u0e32\u0e21\u0e40\u0e1e\u0e28\u0e1c\u0e39\u0e49\u0e2a\u0e23\u0e49\u0e32\u0e07"},
            {L"\u0e1b\u0e38\u0e48\u0e21\u0e0b\u0e49\u0e32\u0e22: \u0e40\u0e09\u0e1e\u0e32\u0e30\u0e15\u0e31\u0e27\u0e17\u0e35\u0e48\u0e40\u0e25\u0e37\u0e2d\u0e01",L"\u0e1b\u0e38\u0e48\u0e21\u0e02\u0e27\u0e32: \u0e17\u0e31\u0e49\u0e07\u0e01\u0e25\u0e38\u0e48\u0e21",L"\u0e42\u0e0b\u0e19\u0e1b\u0e25\u0e2d\u0e14\u0e20\u0e31\u0e22\u0e2b\u0e49\u0e32\u0e21\u0e42\u0e08\u0e21\u0e15\u0e35"}
        };
        for(const auto* line:descriptions[m_role])m_roleInfo->AddText(gsfeature::Thai(line).c_str(),NS_UITEXTCOLOR::LIGHTGREY);
        m_roleTitle->SetVisibleSingle(visible);m_roleInfo->SetVisibleSingle(visible);
        m_countText->SetVisibleSingle(visible && m_role!=MerchantRole);
        m_countBackground->SetVisibleSingle(visible && m_role!=MerchantRole);
        m_countLabel->SetVisibleSingle(visible && m_role!=MerchantRole);
        for(int id=COUNT_LESS;id<BUTTON_END;++id){
            auto* button=m_buttons[id-COUNT_LESS];if(!button)continue;
            const Role role=RoleFor(id);
            bool show=visible && (role==AllRoles || role==m_role);
            if(m_role==MerchantRole && (id==COUNT_LESS || id==COUNT_MORE || id==SPAWN || id==REMOVE ||
                id==REMOVE_ALL || id==PAUSE || id==RESUME))show=false;
            button->SetVisibleSingle(show);
            if(id>=TAB_MERCHANT && id<=TAB_PVP)button->Check(id-TAB_MERCHANT==m_role);
        }
        m_buttons[SPAWN-COUNT_LESS]->SetOneLineText(gsfeature::Thai(m_role==FarmRole?L"\u0e2a\u0e23\u0e49\u0e32\u0e07 AI \u0e1f\u0e32\u0e23\u0e4c\u0e21":L"\u0e2a\u0e23\u0e49\u0e32\u0e07 AI \u0e15\u0e48\u0e2d\u0e2a\u0e39\u0e49"));
    }
    void Enable(UIGUID id,bool enable){
        auto* button=m_buttons[id-COUNT_LESS];
        if(button)button->SetEnable(enable && button->IsVisible());
    }
    void RefreshControls(){
        if(!m_countText)return;
        if(m_countText->IsBegin())m_spawnCount=CountValue(m_countText->GetEditString());
        else NormalizeCount(false);
        const bool authorized=Authorized();
        const bool ready=authorized && (!m_waiting || m_backgroundList);
        const bool selected=Selected()!=NULL;
        for(int id=COUNT_LESS;id<BUTTON_END;++id){
            // Assign only once: disabling then re-enabling each frame would
            // reset a tab/close button's pressed gesture while a reply is pending.
            bool enabled=ready;
            if(id>=TAB_MERCHANT && id<=TAB_PVP)enabled=authorized;
            else switch(id){
            case CLOSE:enabled=true;break;
            case COUNT_LESS:enabled=ready && m_spawnCount>1;break;
            case COUNT_MORE:enabled=ready && m_spawnCount<gsfake::MAX_SPAWN;break;
            case SPAWN:enabled=ready && !m_uncertain;break;
            case REMOVE_ALL:case FARM_ALL:case ENEMY_ALL:case TOWER_ALL:enabled=ready && !m_uncertain && !m_rows.empty();break;
            case REMOVE:case PAUSE:case RESUME:case FARM:case ENEMY:case TOWER:enabled=ready && !m_uncertain && selected;break;
            case PREV:enabled=ready && m_page>0;break;
            case NEXT:enabled=ready && size_t((m_page+1)*10)<m_rows.size();break;
            }
            Enable(id,enabled);
        }
    }
    void DrawRows(){
        if(!m_rowsText)return;
        if(!Selected())m_selected=0;
        m_page=(std::max)(0,(std::min)(m_page,m_rows.empty()?0:static_cast<int>((m_rows.size()-1)/10)));
        m_rowsText->ClearText();
        for(size_t index=m_page*10;index<m_rows.size() && index<size_t((m_page+1)*10);++index){
            const auto& row=m_rows[index];
            std::string displayName(row.name);if(displayName.size()>18)displayName=displayName.substr(0,18)+"...";
            const DWORD percent=static_cast<DWORD>((static_cast<unsigned long long>(row.hp)*100)/row.maxHp);
            const std::string text=(row.actor==m_selected?"> ":"  ")+displayName+gsfeature::Thai(L"  \u0e23\u0e30\u0e14\u0e31\u0e1a ")+
                std::to_string(row.level)+"  "+StateName(row.state)+gsfeature::Thai(L"  \u0e0a\u0e35\u0e27\u0e34\u0e15 ")+std::to_string(percent)+"%";
            const int line=m_rowsText->AddText(text.c_str(),row.actor==m_selected?NS_UITEXTCOLOR::LIGHTYELLOW:NS_UITEXTCOLOR::WHITE);
            m_rowsText->SetTextData(line,row.actor);
        }
        m_pageText->SetText((gsfeature::Thai(L"\u0e2b\u0e19\u0e49\u0e32 ")+std::to_string(m_page+1)+" / "+std::to_string(m_rows.empty()?1:(m_rows.size()+9)/10)+
            gsfeature::Thai(L"   \u0e23\u0e27\u0e21 ")+std::to_string(m_rows.size())+gsfeature::Thai(L" \u0e15\u0e31\u0e27")).c_str(),NS_UITEXTCOLOR::LIGHTGREY);
        const auto* selected=Selected();
        if(selected){
            const std::string format=gsfeature::Thai(L"%s  |  \u0e23\u0e2b\u0e31\u0e2a %lu  |  \u0e41\u0e1c\u0e19\u0e17\u0e35\u0e48 %u/%u\n\u0e1e\u0e34\u0e01\u0e31\u0e14 %.0f, %.0f, %.0f   |   \u0e06\u0e48\u0e32 %lu / \u0e15\u0e32\u0e22 %lu");
            char detail[512];sprintf_s(detail,format.c_str(),
                selected->name,static_cast<unsigned long>(selected->actor),static_cast<unsigned>(selected->map.wMainID),static_cast<unsigned>(selected->map.wSubID),
                selected->x,selected->y,selected->z,static_cast<unsigned long>(selected->kills),static_cast<unsigned long>(selected->deaths));
            m_detail->ClearText();
            char* second=strchr(detail,'\n');
            if(second){*second++='\0';m_detail->AddText(detail,NS_UITEXTCOLOR::WHITE);m_detail->AddText(second,NS_UITEXTCOLOR::WHITE);}
            else m_detail->AddText(detail,NS_UITEXTCOLOR::WHITE);
        }else ThaiText(m_detail,L"\u0e40\u0e25\u0e37\u0e2d\u0e01\u0e15\u0e31\u0e27\u0e08\u0e33\u0e25\u0e2d\u0e07\u0e02\u0e2d\u0e07\u0e04\u0e38\u0e13\u0e40\u0e1e\u0e37\u0e48\u0e2d\u0e08\u0e31\u0e14\u0e01\u0e32\u0e23",NS_UITEXTCOLOR::LIGHTGREY);
        RefreshControls();
    }
    void Send(WORD action,bool background=false,DWORD offset=0){
        PollTimeout();
        if(!Authorized() || (m_waiting && !m_backgroundList) || (m_uncertain && action!=gsfake::List))return;
        if(background && (m_waiting || m_uncertain || action!=gsfake::List))return;
        const bool needsActor=action!=gsfake::Spawn && !gsfake::WholeProfileAction(action);
        if(needsActor && !Selected())return;
        if(action==gsfake::Spawn)NormalizeCount();
        gsfake::Request packet;
        if(++m_request==0)++m_request;
        packet.request=m_request;packet.action=action;packet.actor=action==gsfake::List?offset:needsActor?m_selected:0;
        packet.profile=Profile();packet.count=action==gsfake::Spawn?m_spawnCount:0;
        if(!gsfake::ValidRequest(packet))return;
        if(action!=gsfake::List || offset==0)m_pendingRows.clear();
        m_listOffset=action==gsfake::List?offset:0;
        m_sentRole=m_role;m_action=action;m_waiting=true;m_backgroundList=background;
        m_sentTick=GetTickCount();m_refreshTick=m_sentTick;
        if(!background)Status(gsfeature::Thai(L"\u0e01\u0e33\u0e25\u0e31\u0e07\u0e23\u0e2d\u0e04\u0e33\u0e15\u0e2d\u0e1a\u0e08\u0e32\u0e01\u0e40\u0e0b\u0e34\u0e23\u0e4c\u0e1f\u0e40\u0e27\u0e2d\u0e23\u0e4c..."));RefreshControls();m_client->NETSENDTOFIELD(&packet);
    }
public:
    CGsFakeConsole(GLGaeaClient* client,CInnerInterface* ui,EngineDeviceMan* device)
        :CUIWindowEx(ui,device),m_client(client),m_rowsText(NULL),m_detail(NULL),m_status(NULL),m_pageText(NULL),
        m_roleTitle(NULL),m_roleInfo(NULL),m_countLabel(NULL),m_listTitle(NULL),m_countText(NULL),m_countBackground(NULL),m_selected(0),m_request(GetTickCount()),m_sentTick(0),m_refreshTick(0),m_listOffset(0),
        m_action(gsfake::List),m_spawnCount(1),m_page(0),m_role(FarmRole),m_sentRole(FarmRole),m_resolution(0),m_waiting(false),m_uncertain(false),m_backgroundList(false){
        for(auto& button:m_buttons)button=NULL;
    }
    void CreateSubControl(){
        static_assert(ROWS>NO_ID && TAB_PVP<FORCE_ID,"GM Console child controls must receive native messages");
        gsfeature::Shell(this,m_pEngineDevice,620,460);
        Button(TAB_MERCHANT,16,34,186,gsfeature::Thai(L"\u0e23\u0e49\u0e32\u0e19\u0e04\u0e49\u0e32"));
        Button(TAB_FARM,217,34,186,gsfeature::Thai(L"\u0e1f\u0e32\u0e23\u0e4c\u0e21\u0e21\u0e2d\u0e19\u0e2a\u0e40\u0e15\u0e2d\u0e23\u0e4c"));
        Button(TAB_PVP,418,34,186,gsfeature::Thai(L"\u0e15\u0e48\u0e2d\u0e2a\u0e39\u0e49"));
        gsfeature::Panel(this,m_pEngineDevice,12,66,394,252);
        gsfeature::Panel(this,m_pEngineDevice,414,66,194,252);
        m_listTitle=gsfeature::Text(this,m_pEngineDevice,NO_ID,20,71,380,18);
        m_rowsText=gsfeature::Text(this,m_pEngineDevice,ROWS,18,94,382,218,true);
        m_rowsText->SetLineInterval(4.0f);m_rowsText->SetLimitLine(gsfake::MAX_ACTORS);
        m_roleTitle=gsfeature::Text(this,m_pEngineDevice,NO_ID,426,75,168,18);
        m_roleInfo=gsfeature::Text(this,m_pEngineDevice,NO_ID,426,99,168,56);
        Button(FARM,426,161,168,gsfeature::Thai(L"\u0e1f\u0e32\u0e23\u0e4c\u0e21\u0e15\u0e31\u0e27\u0e17\u0e35\u0e48\u0e40\u0e25\u0e37\u0e2d\u0e01"));
        Button(FARM_ALL,426,189,168,gsfeature::Thai(L"\u0e1f\u0e32\u0e23\u0e4c\u0e21\u0e17\u0e31\u0e49\u0e07\u0e01\u0e25\u0e38\u0e48\u0e21"));
        Button(ENEMY,426,161,80,gsfeature::Thai(L"\u0e15\u0e35\u0e28\u0e31\u0e15\u0e23\u0e39"));
        Button(ENEMY_ALL,514,161,80,gsfeature::Thai(L"\u0e28\u0e31\u0e15\u0e23\u0e39: \u0e01\u0e25\u0e38\u0e48\u0e21"));
        Button(TOWER,426,189,80,gsfeature::Thai(L"\u0e15\u0e35\u0e40\u0e2a\u0e32"));
        Button(TOWER_ALL,514,189,80,gsfeature::Thai(L"\u0e40\u0e2a\u0e32: \u0e01\u0e25\u0e38\u0e48\u0e21"));
        const std::string countLabel=gsfeature::Thai(L"\u0e08\u0e33\u0e19\u0e27\u0e19\u0e15\u0e48\u0e2d\u0e04\u0e23\u0e31\u0e49\u0e07 (\u0e2a\u0e39\u0e07\u0e2a\u0e38\u0e14 ")+std::to_string(gsfake::MAX_SPAWN)+")";
        m_countLabel=gsfeature::Text(this,m_pEngineDevice,NO_ID,426,224,168,18);
        m_countLabel->SetText(countLabel.c_str(),NS_UITEXTCOLOR::LIGHTGREY);
        Button(COUNT_LESS,426,247,34,"-");
        m_countBackground=new CUIGroup(m_pEngineDevice);
        m_countBackground->CreateSub(this,"FRIEND_LIST_TEXTBOX",UI_FLAG_DEFAULT);
        m_countBackground->SetLocalPos(UIRECT(464,247,92,22));
        gsfeature::Panel(m_countBackground,m_pEngineDevice,0,0,92,22);RegisterControl(m_countBackground);
        m_countText=new CUIEditBox(m_pEngineDevice);
        m_countText->CreateSub(this,"FRIEND_LIST_TEXTBOX",UI_FLAG_DEFAULT,COUNT_EDIT);
        m_countText->SetLocalPos(UIRECT(468,250,84,18));
        m_countText->CreateCarrat("MODAL_CARRAT",TRUE,0xFFFFFFFF);
        m_countText->SetFont(m_pEngineDevice->LoadFont(_DEFAULT_FONT,9,_DEFAULT_FONT_FLAG));
        m_countText->SetLimitInput(2);m_countText->DoUSE_NUMBER(true);m_countText->DoUSE_DECIMALNUMBER(false);
        m_countText->SetMinusSign(FALSE);m_countText->SetMODE_NATIVE(false);m_countText->SetAlign(EDIT_CENTER_XY_ALIGN);
        m_countText->SetTextColor(NS_UITEXTCOLOR::WHITE);m_countText->SetEditString("1");RegisterControl(m_countText);
        Button(COUNT_MORE,562,247,32,"+");
        Button(SPAWN,426,278,168,gsfeature::Thai(L"\u0e2a\u0e23\u0e49\u0e32\u0e07\u0e15\u0e31\u0e27\u0e08\u0e33\u0e25\u0e2d\u0e07\u0e17\u0e14\u0e2a\u0e2d\u0e1a"));
        m_detail=gsfeature::Text(this,m_pEngineDevice,NO_ID,18,325,586,39);
        Button(PAUSE,16,368,115,gsfeature::Thai(L"\u0e2b\u0e22\u0e38\u0e14\u0e15\u0e31\u0e27\u0e17\u0e35\u0e48\u0e40\u0e25\u0e37\u0e2d\u0e01"));
        Button(RESUME,139,368,115,gsfeature::Thai(L"\u0e17\u0e33\u0e15\u0e48\u0e2d"));
        Button(REMOVE,262,368,150,gsfeature::Thai(L"\u0e25\u0e1a\u0e15\u0e31\u0e27\u0e17\u0e35\u0e48\u0e40\u0e25\u0e37\u0e2d\u0e01"));
        Button(REMOVE_ALL,420,368,182,gsfeature::Thai(L"\u0e25\u0e1a\u0e17\u0e31\u0e49\u0e07\u0e2b\u0e21\u0e14\u0e43\u0e19\u0e2b\u0e21\u0e27\u0e14"))->Tone(0xFFFF9D85);
        Button(REFRESH,16,397,104,gsfeature::Thai(L"\u0e42\u0e2b\u0e25\u0e14\u0e23\u0e32\u0e22\u0e01\u0e32\u0e23"));Button(PREV,128,397,32,"<");Button(NEXT,168,397,32,">");
        m_pageText=gsfeature::Text(this,m_pEngineDevice,NO_ID,212,401,390,18);
        m_status=gsfeature::Text(this,m_pEngineDevice,NO_ID,18,425,486,29);
        Button(CLOSE,514,429,88,gsfeature::Thai(L"\u0e1b\u0e34\u0e14"));
        ApplyRole(IsVisible());
        DrawRows();Status(gsfeature::Thai(L"\u0e01\u0e14\u0e42\u0e2b\u0e25\u0e14\u0e23\u0e32\u0e22\u0e01\u0e32\u0e23\u0e40\u0e1e\u0e37\u0e48\u0e2d\u0e15\u0e23\u0e27\u0e08\u0e02\u0e49\u0e2d\u0e21\u0e39\u0e25\u0e08\u0e32\u0e01\u0e40\u0e0b\u0e34\u0e23\u0e4c\u0e1f\u0e40\u0e27\u0e2d\u0e23\u0e4c"));
    }
    void SetVisibleSingle(BOOL visible)override{
        if(!visible)NormalizeCount();
        CUIWindowEx::SetVisibleSingle(visible);
        if(!m_rowsText)return;
        ApplyRole(visible);
        PollTimeout();
        if(visible && Authorized() && !m_waiting)Send(gsfake::List);
        RefreshControls();
    }
    void Reply(NET_MSG_GENERIC* generic){
        if(!Authorized() || !generic || generic->Type()!=NET_MSG_GS_FAKE_CONSOLE_FC || generic->Size()!=sizeof(gsfake::Reply))return;
        const auto* packet=static_cast<const gsfake::Reply*>(generic);
        if(!m_waiting || packet->request!=m_request || packet->action!=m_action || !gsfake::ValidReply(*packet))return;
        const bool background=m_backgroundList;
        m_waiting=false;m_backgroundList=false;
        // Replies have no profile field. Never show a previous tab's snapshot in the new role.
        if(m_sentRole!=m_role){m_uncertain=false;m_rows.clear();m_pendingRows.clear();m_selected=0;DrawRows();Send(gsfake::List);return;}
        if(packet->result==gsfake::OK || packet->result==gsfake::Partial){
            if(packet->action==gsfake::List){
                for(WORD i=0;i<packet->count && m_pendingRows.size()<gsfake::OWNER_LIMIT;++i){
                    const auto& row=packet->rows[i];
                    bool exists=false;for(const auto& saved:m_pendingRows)if(saved.actor==row.actor){exists=true;break;}
                    if(!exists)m_pendingRows.push_back(row);
                }
                if(packet->count==gsfake::MAX_ACTORS && m_listOffset+gsfake::MAX_ACTORS<gsfake::OWNER_LIMIT && m_role!=MerchantRole){
                    Send(gsfake::List,background,m_listOffset+gsfake::MAX_ACTORS);return;
                }
                m_rows.swap(m_pendingRows);m_pendingRows.clear();
            }
            m_uncertain=false;
        }else if(packet->result==gsfake::Denied){m_rows.clear();m_selected=0;m_uncertain=true;}
        else m_pendingRows.clear();
        Status(ReplyStatus(packet->result,packet->action,static_cast<WORD>(m_rows.size()),Profile(),packet->message),packet->result==gsfake::OK?NS_UITEXTCOLOR::PALEGREEN:NS_UITEXTCOLOR::LIGHTYELLOW);
        DrawRows();
        if(packet->action!=gsfake::List && (packet->result==gsfake::OK || packet->result==gsfake::Partial))Send(gsfake::List,true);
    }
    void Update(int x,int y,BYTE lb,BYTE mb,BYTE rb,int scroll,float elapsed,BOOL first)override{
        if(!IsVisible())return;
        if(!Authorized()){m_pInterface->UiHideGroup(gsfeature::GM_FAKE_WINDOW_ID);return;}
        PollTimeout();
        if(m_role!=MerchantRole && !m_waiting && !m_uncertain &&
           static_cast<DWORD>(GetTickCount()-m_refreshTick)>=1000u)Send(gsfake::List,true);
        RefreshControls();
        const long size=uiman::GetInnerUIMan().GetResolution();
        if(size!=m_resolution){
            m_resolution=size;const UIRECT old=GetGlobalPos();
            const float left=(std::max)(0.f,(std::min)(old.left,(float)HIWORD(size)-620.f));
            const float top=(std::max)(0.f,(std::min)(old.top,(float)LOWORD(size)-460.f));
            SetLocalPos(UIRECT(left,top,620,460));SetGlobalPos(UIRECT(left,top,620,460));
        }
        CUIWindowEx::Update(x,y,lb,mb,rb,scroll,elapsed,first);
        if(m_countText->IsBegin() && (UIKeyCheck::GetInstance()->Check(DIK_RETURN,DXKEY_DOWN) ||
            UIKeyCheck::GetInstance()->Check(DIK_NUMPADENTER,DXKEY_DOWN)))NormalizeCount();
        if(first && CHECK_MOUSE_IN(GetMessageEx()))NSGUI::SetCharMoveBlock();
    }
    void TranslateUIMessage(UIGUID id,DWORD message)override{
        CUIWindowEx::TranslateUIMessage(id,message);
        if(!IsVisible() || !Authorized())return;
        if(id==COUNT_EDIT){
            if(m_role!=MerchantRole && (!m_waiting || m_backgroundList) && !m_uncertain && CHECK_MOUSE_IN_LBDOWNLIKE(message))m_countText->BeginEdit();
            else if(CHECK_LB_DOWN_LIKE(message))NormalizeCount();
            return;
        }
        if(CHECK_MOUSE_IN_LBDOWNLIKE(message) && m_countText->IsBegin())NormalizeCount();
        if(!CHECK_MOUSEIN_LBUPLIKE(message))return;
        if(id==ROWS){
            const int line=m_rowsText->GetSelectPos();
            if(line>=0 && line<m_rowsText->GetCount()){const DWORD actor=static_cast<DWORD>(m_rowsText->GetTextData(line));m_selected=m_selected==actor?0:actor;DrawRows();}
            return;
        }
        if(id<COUNT_LESS || id>=BUTTON_END)return;
        auto* button=m_buttons[id-COUNT_LESS];
        if(!button || !button->IsVisible() || !button->IsEnable() || !button->Clicked())return;
        if(id>=TAB_MERCHANT && id<=TAB_PVP){
            const Role next=static_cast<Role>(id-TAB_MERCHANT);
            if(next!=m_role){m_role=next;m_rows.clear();m_selected=0;m_page=0;ApplyRole(TRUE);DrawRows();if(!m_waiting)Send(gsfake::List);}
            return;
        }
        const Role role=RoleFor(id);
        if(role!=AllRoles && role!=m_role)return;
        if(id==CLOSE){m_pInterface->UiHideGroup(gsfeature::GM_FAKE_WINDOW_ID);return;}
        if(id==COUNT_LESS){NormalizeCount();if(m_spawnCount>1)--m_spawnCount;m_countText->SetEditString(std::to_string(m_spawnCount).c_str());RefreshControls();return;}
        if(id==COUNT_MORE){NormalizeCount();if(m_spawnCount<gsfake::MAX_SPAWN)++m_spawnCount;m_countText->SetEditString(std::to_string(m_spawnCount).c_str());RefreshControls();return;}
        if(id==PREV){if(m_page>0)--m_page;DrawRows();return;}
        if(id==NEXT){if(size_t((m_page+1)*10)<m_rows.size())++m_page;DrawRows();return;}
        switch(id){
        case SPAWN:Send(gsfake::Spawn);break;
        case REMOVE:Send(gsfake::Despawn);break;
        case REMOVE_ALL:Send(gsfake::DespawnAll);break;
        case PAUSE:Send(gsfake::Pause);break;
        case RESUME:Send(gsfake::Resume);break;
        case FARM:Send(gsfake::Farm);break;
        case FARM_ALL:Send(gsfake::FarmAll);break;
        case ENEMY:Send(gsfake::AttackEnemy);break;
        case ENEMY_ALL:Send(gsfake::AttackEnemyAll);break;
        case TOWER:Send(gsfake::AttackTower);break;
        case TOWER_ALL:Send(gsfake::AttackTowerAll);break;
        case REFRESH:Send(gsfake::List);break;
        }
    }
};

void CInnerInterface::GsOpenFakeConsole(){
    if(!m_pGaeaClient || !m_pGaeaClient->GetCharacter() || m_pGaeaClient->GetCharacter()->UserLevel()<USER_GM3)return;
    if(!m_pGsFakeConsole){
        auto* device=uiman::GetInnerUIMan().GetDevice();
        if(!device)return;
        auto* window=new CGsFakeConsole(m_pGaeaClient,this,m_pEngineDevice);
        window->Create(gsfeature::GM_FAKE_WINDOW_ID,"BASIC_WINDOW",UI_FLAG_XSIZE|UI_FLAG_YSIZE);
        const std::string title=gsfeature::Thai(L"\u0e08\u0e31\u0e14\u0e01\u0e32\u0e23\u0e15\u0e31\u0e27\u0e25\u0e30\u0e04\u0e23\u0e08\u0e33\u0e25\u0e2d\u0e07");
        window->CreateBaseWindowLightGray("FRIEND_WINDOW",title.c_str());
        const long size=uiman::GetInnerUIMan().GetResolution();
        gsfeature::Place(window,UIRECT((std::max)(0.f,((float)HIWORD(size)-620.f)/2),
            (std::max)(0.f,((float)LOWORD(size)-460.f)/2),620,460));
        window->CreateSubControl();window->SetGlobalPos(window->GetLocalPos());
        // This window is created after the main UI's device initialization.
        // Initialize its complete child tree before registering or displaying it.
        if(FAILED(window->InitDeviceObjects(device)) || FAILED(window->RestoreDeviceObjects(device))){delete window;return;}
        if(!UiRegisterControl(window,true)){delete window;return;}
        m_pGsFakeConsole=window;
        UiShowGroupFocus(gsfeature::GM_FAKE_WINDOW_ID);
    }else if(UiIsVisibleGroup(gsfeature::GM_FAKE_WINDOW_ID))UiHideGroup(gsfeature::GM_FAKE_WINDOW_ID);
    else UiShowGroupFocus(gsfeature::GM_FAKE_WINDOW_ID);
}
