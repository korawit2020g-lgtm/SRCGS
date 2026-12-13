#pragma once
#include "AutoPotionRules.h"
#include "../../RanLogic/Item/AutoPotionAvailability.h"
#include "../GLGaeaClient.h"
#include "../Char/GLCharacter.h"
#include "../StaticHoldItem.h"
#include "../RanParamClient.h"
#include "../../RanLogic/GLogicDataMan.h"
#include "../../RanLogic/Prison/LimitPrison.h"
#include <chrono>
#include <string>
#include <cstdio>
#include "../../SigmaCore/Log/LogMan.h"

namespace gsautopotion {
inline double Now(){return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();}
inline unsigned DrugMask(EMITEM_DRUG drug){
    switch(drug){case ITEM_DRUG_HP:case ITEM_DRUG_HP_CURE:return 1;
    case ITEM_DRUG_MP:return 2;case ITEM_DRUG_SP:return 4;
    case ITEM_DRUG_HP_MP:return 3;case ITEM_DRUG_MP_SP:return 6;
    case ITEM_DRUG_HP_MP_SP:case ITEM_DRUG_HP_MP_SP_CURE:return 7;default:return 0;}
}
class Runtime {
    GLGaeaClient* m_client;bool m_enabled;int m_threshold[3];
    Pending m_pending;
    std::string m_status;double m_retryAt;double m_nextDiagnostic;
    unsigned m_requests,m_consumed,m_botConsumed,m_localRejected;DWORD m_serial;
    bool ContextAllowed(GLGaeaClient* client)const{
        GLCharacter* c=client?client->GetCharacter():NULL;
        if(!c||!client->GetActiveMap()||!c->IsValidBody()||c->IsDie()||
            c->ValidWindowOpen()||c->IsProducting()||holditem::HaveHoldItem())return false;
        const SMAPNODE* node=client->FindMapNode(client->GetActiveMapID().getBaseMapID());
        return node&&!PRISONLIMIT.IsLimitStatus(node,c->UserLevel(),PML_ITEM);
    }
public:
    Runtime():m_client(NULL),m_enabled(false),m_status("Disabled"),m_retryAt(0),m_nextDiagnostic(0),
        m_requests(0),m_consumed(0),m_botConsumed(0),m_localRejected(0),m_serial(0){for(int i=0;i<3;++i)m_threshold[i]=100;}
    static Runtime& Get(){static Runtime* runtime=new Runtime;return *runtime;}
    bool Enabled()const{return m_enabled;}
    void SetEnabled(bool enabled){m_enabled=enabled;m_status=enabled?"Ready":"Disabled";}
    int Threshold(int kind)const{return kind>=0&&kind<3?m_threshold[kind]:0;}
    void SetThreshold(int kind,int threshold){if(kind>=0&&kind<3)m_threshold[kind]=ClampThreshold(threshold);}
    void DefaultSettings(){m_enabled=false;for(int i=0;i<3;++i)m_threshold[i]=100;}
    bool SaveSettings(){return m_client&&m_client->GetSubPath()&&RANPARAM::SAVE_GAMEOPT(m_client->GetSubPath())!=FALSE;}
    const std::string& Status()const{return m_status;}
    bool Waiting()const{return m_pending.waiting;}
    unsigned Requests()const{return m_requests;}unsigned Consumed()const{return m_consumed;}
    unsigned BotConsumed()const{return m_botConsumed;}
    void CharacterReset(){
        // Only session/character teardown discards an unacknowledged request.
        m_client=NULL;m_pending=Pending();m_retryAt=0;m_enabled=false;
        m_requests=m_consumed=m_botConsumed=m_localRejected=0;m_status="Character reset";
    }
    static unsigned ItemMask(const SINVENITEM* item,std::int64_t currentTime){
        if(!item||item->sItemCustom.IsBoxWrapped()||item->sItemCustom.IsDisguise())return 0;
        const SITEM* data=GLogicData::GetInstance().GetItem(item->sItemCustom.GetNativeID());
        if(!data||data->sBasicOp.emItemType!=ITEM_CURE||!data->sDrugOp.dwCureVolume)return 0;
        if(!QuantityAvailable(data->sDrugOp.bInstance!=0,item->sItemCustom.TurnNum())||
            !LifetimeAvailable(item->sItemCustom.IsTimeLimit(SITEMCUSTOM::CHECKFLAGOP_NORMAL),
                item->sItemCustom.BornTime(),data->sDrugOp.tTIME_LMT,item->sItemCustom.GetPeriodExBasic(),currentTime))return 0;
        return DrugMask(data->sDrugOp.emDrug);
    }
    static bool HotbarAllowsId(const GLCharacter* c,SNATIVEID id){
        if(!c||id==SNATIVEID(false))return false;
        // Q/W/E are the first three fixed potion action slots, independent of
        // skill-tray pages. Bindings store an item type, not a stack position.
        for(int slot=0;slot<3&&slot<EMACTIONQUICK_SIZE;++slot){
            const SACTION_SLOT& action=c->m_sACTIONQUICK[slot];
            if(action.VALID()&&action.wACT==EMACT_SLOT_DRUG&&action.GetNativeID()==id)return true;
        }
        return false;
    }
    static bool HotbarAllows(const GLCharacter* c,const SINVENITEM* item){
        return item&&HotbarAllowsId(c,item->sItemCustom.GetNativeID());
    }
    bool RequestPotion(GLGaeaClient* client,const SINVENITEM* item,Owner owner){
        const double now=Now();
        if(owner==OWNER_NONE||(owner==OWNER_BOT&&m_enabled)||!m_pending.Ready(now)||now<m_retryAt||!ContextAllowed(client)||!ItemMask(item,client->GetCurrentTime().GetTime()))return false;
        GLCharacter* c=client->GetCharacter();
        if(!HotbarAllows(c,item)){m_status="Waiting: no available healing potion";return false;}
        if(!c->SIMPLE_CHECK_ITEM(item->sItemCustom)||c->IsCoolTime(item->Id()))return false;
        m_client=client;
        // NONE can return S_OK without sending; ItemMask's positive whitelist
        // excludes it. S_FALSE is not a successfully sent request.
        // A process-lifetime sequence cannot collide with a delayed response
        // after bot toggles, character switches, or map/session resets.
        if(++m_serial==0)++m_serial;
        if(c->ReqInvenCure(item->wPosX,item->wPosY,m_serial)!=S_OK){
            ++m_localRejected;m_retryAt=now+1.0;m_status="Waiting: native item restrictions";return false;
        }
        m_pending.Sent(item->Id(),item->wPosX,item->wPosY,item->sItemCustom.TurnNum(),owner,now,m_serial);
        ++m_requests;m_status="Waiting: potion confirmation";return true;
    }
    void ServerReply(DWORD serial,DWORD item,WORD x,WORD y,bool consumed){
        const Owner owner=m_pending.owner;
        if(!m_pending.Reply(serial,item,x,y,consumed,Now()))return;
        if(consumed){++m_consumed;if(owner==OWNER_BOT)++m_botConsumed;m_status=m_enabled?"Ready":"Disabled";}
        else m_status="Waiting: server rejected potion; retrying automatically";
    }
    void Trace(GLGaeaClient* client,double now){
        if((!m_enabled&&!m_pending.waiting)||now<m_nextDiagnostic)return;
        m_nextDiagnostic=now+5.0;
        GLCharacter* c=client?client->GetCharacter():NULL;if(!c||!client->GetActiveMap())return;
        const double current[3]={static_cast<double>(c->GETHP()),static_cast<double>(c->GETMP()),static_cast<double>(c->GETSP())};
        const double maximum[3]={static_cast<double>(c->GETMAXHP()),static_cast<double>(c->GETMAXMP()),static_cast<double>(c->GETMAXSP())};
        const unsigned needed=NeededMask(current,maximum,m_threshold);unsigned cures=0,eligible=0,cooling=0;
        const auto* list=c->m_cInventory.GetItemList();
        for(auto it=list->begin();it!=list->end();++it){const SINVENITEM* item=it->second;if(!HotbarAllows(c,item))continue;
            const SITEM* data=GLogicData::GetInstance().GetItem(item->sItemCustom.GetNativeID());
            if(data&&data->sBasicOp.emItemType==ITEM_CURE)++cures;
            if(ItemMask(item,client->GetCurrentTime().GetTime())&needed){++eligible;if(c->IsCoolTime(item->Id()))++cooling;}
        }
        char line[768];std::snprintf(line,sizeof(line),
            "[GS AutoPotion] enabled=%d status=%s HP=%.0f/%.0f MP=%.0f/%.0f SP=%.0f/%.0f threshold=%d/%d/%d needed=%u cures=%u eligible=%u cooling=%u pending=%d serial=%lu requests=%u consumed=%u localRejected=%u source=QWE",
            m_enabled?1:0,m_status.c_str(),current[0],maximum[0],current[1],maximum[1],current[2],maximum[2],
            m_threshold[0],m_threshold[1],m_threshold[2],needed,cures,eligible,cooling,m_pending.waiting?1:0,
            static_cast<unsigned long>(m_serial),m_requests,m_consumed,m_localRejected);
        sc::writeLogInfo(line);
    }
    void Tick(GLGaeaClient* client,double elapsed){
        if(!client)return;m_client=client;const double now=Now();Trace(client,now);
        if(m_pending.waiting){
            if(m_pending.TimedOut(now))m_status="Waiting: install matching FieldServer for AutoPotion";
            return;
        }
        if(!m_enabled)return;
        if(!std::isfinite(elapsed)||elapsed<0||elapsed>1||!m_pending.Ready(now)||now<m_retryAt)return;
        if(!ContextAllowed(client)){m_status="Waiting: character / item restrictions";return;}
        GLCharacter* c=client->GetCharacter();
        const double current[3]={static_cast<double>(c->GETHP()),static_cast<double>(c->GETMP()),static_cast<double>(c->GETSP())};
        const double maximum[3]={static_cast<double>(c->GETMAXHP()),static_cast<double>(c->GETMAXMP()),static_cast<double>(c->GETMAXSP())};
        const unsigned needed=NeededMask(current,maximum,m_threshold);
        if(!needed){m_status="Ready";return;}
        const SINVENITEM* best=NULL;unsigned bestMask=0;const auto* list=c->m_cInventory.GetItemList();
        for(auto it=list->begin();it!=list->end();++it){const SINVENITEM* item=it->second;if(!HotbarAllows(c,item))continue;const unsigned mask=ItemMask(item,client->GetCurrentTime().GetTime());
            if(!(mask&needed)||!c->SIMPLE_CHECK_ITEM(item->sItemCustom)||c->IsCoolTime(item->Id()))continue;
            if(Better(mask,bestMask,needed)){best=item;bestMask=mask;}
        }
        if(!best){m_status="Waiting: no available healing potion";m_retryAt=now+0.25;return;}
        RequestPotion(client,best,OWNER_PANEL);
    }
};
}
