#pragma once
#include "AutoHuntRules.h"
#include "AutoPotionRuntime.h"
#include "AutoQuestDiagnostics.h"
#include "../GLGaeaClient.h"
#include "../Char/GLCharacter.h"
#include "MacroManager.h"
#include "../Crow/GLCrowClient.h"
#include "../Pet/GLPetClient.h"
#include "../Party/GLPartyManagerClient.h"
#include "../Char/GLCharClient.h"
#include "../StaticHoldItem.h"
#include "../Land/GLLandManClient.h"
#include "../Level/GLLevelFileClient.h"
#include "../../RanLogic/GLogicDataMan.h"
#include "../../RanLogic/GLUseFeatures.h"
#include "../../RanLogic/Prison/LimitPrison.h"
#include "../../RanLogic/Quest/GLQuestMan.h"
#include "../../RanLogic/Crow/GLCrowDataMan.h"
#include "../../EngineLib/NaviMesh/Actor.h"
#include "../../EngineLib/Common/SUBPATH.h"
#include "../../EngineLib/GUInterface/GameTextControl.h"
#include "../../SigmaCore/Util/SystemInfo.h"
#include <chrono>
#include <map>
#include <set>
#include <vector>
#include <string>

namespace gsautohunt {
inline double Now(){return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();}
inline Point ToPoint(const D3DXVECTOR3& v){return Point(v.x,v.y,v.z);}
struct NoDeleteMesh {void operator()(NavigationMesh*) const {}};
class Runtime {
    struct QuestOffer {
        DWORD npcNative,npcGlobal,talkId,questId;
        D3DXVECTOR3 position;
        bool active;
        QuestOffer():npcNative(UINT_MAX),npcGlobal(UINT_MAX),talkId(UINT_MAX),questId(UINT_MAX),position(0,0,0),active(false){}
    };
    GLGaeaClient* m_client;
    Session m_session;
    MapID m_map;
    D3DXVECTOR3 m_anchor,m_lastPosition;
    bool m_hasAnchor,m_awaitOff;
    STARGETID m_target;
    std::map<DWORD,double> m_blocked;
    double m_nextDecision,m_progressAt,m_targetAt,m_lastOff,m_moveStarted,m_moveProgress;
    D3DXVECTOR3 m_movePosition;
    DWORD m_lastHp;
    int m_nextSlot,m_nextBuffSlot;
    std::map<std::pair<DWORD,DWORD>,double> m_buffRetry;
    double m_nextBuff;
    PendingUse m_use;
    DWORD m_foodPetId=0;bool m_foodCountObserved=false;
    RestoreCursor m_restoreCursor;
    UserActionPriority m_userPriority;
    RetryBackoff m_restoreRetry;
    std::string m_restoreWaitReason;
    std::string m_reason;
    std::string m_questLoggedReason;
    std::string m_buffDiagnostic;
    int m_visualSlot,m_visualRole;
    DWORD m_visualSkill;
    double m_visualUntil;
    bool m_questMode;
    DWORD m_questId,m_questStep,m_questNpc;
    std::vector<DWORD> m_questSpecies;
    bool m_questReach;
    D3DXVECTOR3 m_questReachPosition;
    bool m_questTravel;
    SNATIVEID m_questTravelMap;
    double m_questGateNextRequest,m_questGateDeadline;
    bool m_questGateTransition,m_questGateArrived;
    double m_questResumeNextRequest;
    double m_questNextRequest;
    bool m_questAwaitStart;
    DWORD m_questPendingId;
    double m_questStartDeadline;
    std::map<DWORD,double> m_questOfferBlocked;
    std::set<DWORD> m_questCompleted;
    DWORD m_questCompletionId;
    unsigned m_questCompletionAttempts;
    std::vector<DWORD> m_questIndexMaps;
    size_t m_questIndexCursor;
    double m_questIndexNextScan;
    std::set<DWORD> m_questIndexedMaps;
    std::map<DWORD,std::set<DWORD> > m_questCrowMaps;
    std::set<DWORD> m_questNpcCrows;
    std::map<std::uint32_t,std::set<std::uint32_t> > m_questGateGraph;
    bool m_questWorldIndexReady,m_questNeedIndex;
    void MarkSkill(int slot,const SNATIVEID& id,int role,double now){
        m_visualSlot=slot;m_visualSkill=id.dwID;m_visualRole=role;m_visualUntil=now+3;
    }
    void ClearSkill(){m_visualSlot=-1;m_visualSkill=0xFFFFFFFFu;m_visualUntil=0;}
    unsigned m_kills,m_requests,m_consumed,m_casts,m_buffCasts;
    unsigned m_botConsumedBase;

    void TraceQuest(const char* event,bool force=false){
        if(!force&&!m_questMode)return;
        const DWORD mapId=m_client?m_client->GetActiveMapID().getBaseMapID().dwID:UINT_MAX;
        gsautoquestdiag::Record(event,m_reason.c_str(),static_cast<int>(m_session.state),m_session.owned,
            m_questId,m_questStep,mapId,m_questTravel,m_questTravelMap.dwID,
            static_cast<unsigned>(m_questIndexedMaps.size()),static_cast<unsigned>(m_questIndexMaps.size()),m_questCompletionAttempts);
        m_questLoggedReason=m_reason;
    }
    void TraceQuestChange(){if(m_questMode&&m_questLoggedReason!=m_reason)TraceQuest("state");}
    bool RejectQuestStart(const char* reason){
        m_questMode=false;m_reason=reason;TraceQuest("start_rejected",true);return false;
    }

    GLCharacter* Character() const {return m_client?m_client->GetCharacter():NULL;}
    void CancelAction(){m_moveStarted=0;GLCharacter* c=Character();if(!c)return;c->ClearReservationAction();c->StopActorMove();c->ResetAction();c->ResetActionID();c->ResetSelectID();}
    bool Area(const D3DXVECTOR3& p,float margin=0)const{
        if(m_questMode)return Finite(ToPoint(p));
        return m_hasAnchor&&InArea(ToPoint(p),ToPoint(m_anchor),config.radius-margin);
    }
    bool Waypoints(const NavigationPath::WAYPOINT_VEC& points)const{
        if(m_questMode){for(const auto& point:points)if(!Finite(ToPoint(point.Position)))return false;return true;}
        return m_hasAnchor&&PathInArea(points,ToPoint(m_anchor),config.radius,
            [](const NavigationPath::WAYPOINT& point){return ToPoint(point.Position);});
    }
    bool Reach(const D3DXVECTOR3& destination){
        GLCharacter* c=Character();if(!c||!Area(destination)||!Area(c->GetPosition()))return false;
        const NavigationMesh* nav=c->GetParentMesh();if(!nav)return false;
        Actor probe;probe.Create(boost::shared_ptr<NavigationMesh>(const_cast<NavigationMesh*>(nav),NoDeleteMesh()),
            c->GetPosition(),false,c->GetCurrentCellID());
        const D3DXVECTOR3 dy(0,10,0);
        return probe.GotoLocation(destination+dy,destination-dy)&&Waypoints(probe.GetPathWaypoints());
    }
    bool Move(const D3DXVECTOR3& destination){
        if(!Reach(destination))return false;
        D3DXVECTOR3 next=destination;
        if(!Character()->PlayerGotoLocation(next))return false;
        if(!Waypoints(Character()->GetMoveWaypoints())){CancelAction();return false;}
        m_moveStarted=m_moveProgress=Now();m_movePosition=Character()->GetPosition();
        return true;
    }
    bool ValidMob(const STARGETID& id,GLCrowClient*& mob){
        mob=NULL;if(id.emCrow!=CROW_MOB)return false;
        mob=dynamic_cast<GLCrowClient*>(m_client->GetCopyActor(id));
        if(!mob||!mob->m_pCrowData)return false;
        const bool questSpecies=!m_questMode||std::find(m_questSpecies.begin(),m_questSpecies.end(),mob->GetCrowID().dwID)!=m_questSpecies.end();
        return TargetAllowed(true,mob->IsValidBody()&&!mob->IsDie(),Character()->IsReActionable(id,EMIMPACT_SIDE_ENEMY)!=FALSE,
            mob->IsNonTargetable()||mob->IsHideNaming()||mob->IsNonDamaged()||!mob->IsVisibleDetect(),
            mob->m_pCrowData->IsBoss()!=FALSE,m_questMode?false:config.skipBoss,
            m_questMode?questSpecies:(config.species==0xFFFFFFFFu||mob->GetCrowID().dwID==config.species),true,Area(mob->GetPosition()));
    }
    void DropTarget(bool blocked){
        if(blocked&&!m_target.ISNULL())m_blocked[m_target.GaeaId]=Now()+10;
        CancelAction();m_target=STARGETID();
    }
    bool PickTarget(double now){
        const D3DXVECTOR3 center=m_questMode?Character()->GetPosition():m_anchor;
        const float radius=m_questMode?50000.f:(float)config.radius;
        VEC_SK_TAR candidates;m_client->GetActiveMap()->GetSpherePointCollisionDropCrow(candidates,center,radius,true);
        STARGETID best;double distance=1.0e30;
        for(size_t i=0;i<candidates.size();++i){GLCrowClient* mob=NULL;
            if(!ValidMob(candidates[i],mob))continue;
            auto blocked=m_blocked.find(candidates[i].GaeaId);if(blocked!=m_blocked.end()&&blocked->second>now)continue;
            const double d=Distance2(ToPoint(Character()->GetPosition()),ToPoint(mob->GetPosition()));
            if(d>=distance)continue;
            // Reject unbounded routes before selecting or sending any movement.
            if(!Reach(mob->GetPosition())){m_blocked[candidates[i].GaeaId]=now+10;continue;}
            best=candidates[i];best.vPos=mob->GetPosition();distance=d;
        }
        if(best.ISNULL())return false;
        m_target=best;m_progressAt=m_targetAt=now;m_lastPosition=Character()->GetPosition();
        GLCrowClient* mob=NULL;ValidMob(best,mob);m_lastHp=mob?mob->GetHp().dwNow:0;
        Character()->SetSelectID(best);return true;
    }
    static int DrugMask(EMITEM_DRUG drug){
        switch(drug){case ITEM_DRUG_HP:case ITEM_DRUG_HP_CURE:return 1;
        case ITEM_DRUG_MP:return 2;case ITEM_DRUG_SP:return 4;
        case ITEM_DRUG_HP_MP:return 3;case ITEM_DRUG_MP_SP:return 6;
        case ITEM_DRUG_HP_MP_SP:case ITEM_DRUG_HP_MP_SP_CURE:return 7;default:return 0;}
    }
    bool RestoreConfigurationReady()const{
        return !config.restore[3]||Eligible(config.items[3],3);
    }
    void DelaySchedule(double now){
        m_progressAt=m_targetAt=m_moveProgress=now;m_nextDecision=now+0.25;
        if(m_moveStarted>0)m_moveStarted=now;
    }
    bool WaitForRestore(const char* reason,double now){
        // Do not keep a bot-owned attack running while supplies are missing.
        // UserAction clears these tracking fields before native manual actions.
        if(!m_target.ISNULL()||m_moveStarted>0){CancelAction();m_target=STARGETID();}
        m_restoreWaitReason=reason;m_reason=reason;m_restoreRetry.Defer(now);return true;
    }
    bool Restore(double now){
        GLCharacter* c=Character();
        if(!m_restoreRetry.Ready(now)){m_reason=m_restoreWaitReason;return true;}
        if(m_use.waiting){
            if(!m_foodCountObserved&&ItemCount(m_use.item)<m_use.count){m_foodCountObserved=true;++m_consumed;}
            // Inventory quantity alone cannot complete a request: wait for the
            // matching food reply so a late previous reply cannot unlock a new use.
            if(m_use.TimedOut(now))return WaitForRestore("Waiting: item response; Stop/Start to retry",now);
        }
        if(!m_use.Ready(now)||gsautopotion::Runtime::Get().Waiting())return false;
        if(!config.restore[3])return false;
        GLPetClient* pet=m_client->GetPetClient();
        if(!pet||!pet->IsVALID()||!Below(pet->Satiation(),MAX_PET_SATIATION,config.threshold[3]))return false;
        SINVENITEM* item=FindItem(config.items[3]);
        if(!item||!Eligible(item->Id(),3))return WaitForRestore("Waiting: selected pet food missing",now);
        if(c->IsCoolTime(item->Id()))return false;
        SINVENITEM* card=NULL;
        const auto* list=c->m_cInventory.GetItemList();
        for(auto it=list->begin();it!=list->end();++it){const SITEM* data=GLogicData::GetInstance().GetItem(it->second->Id());
            if(data&&data->sBasicOp.emItemType==ITEM_PET_CARD&&it->second->sItemCustom.PetDbNum()==pet->DbNum()){card=it->second;break;}}
        if(!card)return WaitForRestore("Waiting: active pet card missing",now);
        const unsigned count=ItemCount(item->Id());
        GLMSG::SNETPET_REQ_GIVEFOOD msg(card->wPosX,card->wPosY,pet->m_emTYPE);
        msg.wHoldPosX=item->wPosX;msg.wHoldPosY=item->wPosY;
        m_client->NETSENDTOFIELD(&msg);
        m_foodPetId=pet->DbNum();m_foodCountObserved=false;
        m_use.Sent(static_cast<std::uint32_t>(item->Id()),count,now);++m_requests;
        return false;
    }
    bool QuestSpecies(DWORD id)const{return std::find(m_questSpecies.begin(),m_questSpecies.end(),id)!=m_questSpecies.end();}
    void AddQuestSpecies(DWORD id){if(id!=UINT_MAX&&!QuestSpecies(id))m_questSpecies.push_back(id);}
    GLQUESTPROG* QuestProgress()const{return Character()?Character()->m_cQuestPlay.FindProc(m_questId):NULL;}
    void ClearQuestWorldIndex(){m_questIndexMaps.clear();m_questIndexCursor=0;m_questIndexNextScan=0;m_questIndexedMaps.clear();m_questCrowMaps.clear();m_questNpcCrows.clear();m_questGateGraph.clear();m_questWorldIndexReady=false;m_questNeedIndex=false;}
    bool QuestMapUsable(const SMAPNODE* node)const{
        return node&&node->IsUse()&&!node->IsInstantMap()&&node->IsMacroUsable()&&!node->m_LevelFile.empty();
    }
    bool QuestLevelFileAvailable(const SMAPNODE* node)const{
        if(!QuestMapUsable(node))return false;std::string path=sc::getAppPath();path.append(SubPath::GLOGIC_LEVEL_FILE);path.append(node->m_LevelFile);
        WIN32_FILE_ATTRIBUTE_DATA data;return GetFileAttributesExA(path.c_str(),GetFileExInfoStandard,&data)!=FALSE&&
            !(data.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)&&(data.nFileSizeHigh!=0||data.nFileSizeLow!=0);
    }
    void IndexQuestLevel(DWORD mapId,const GLLevelFileClient* level){
        if(!level||m_questIndexedMaps.find(mapId)!=m_questIndexedMaps.end())return;
        const GLMobScheduleMan* schedules=level->GetMobSchMan();
        const MOBSCHEDULELIST* list=schedules?schedules->GetMobSchList():NULL;
        for(MOBSCHEDULENODE* node=list?list->m_pHead:NULL;node;node=node->pNext){
            if(!node->Data)continue;const DWORD crowId=node->Data->m_CrowID.dwID;m_questCrowMaps[crowId].insert(mapId);
            SCROWDATA* crow=GLCrowDataMan::GetInstance().GetCrowData(crowId);if(crow&&crow->m_emCrow==CROW_NPC)m_questNpcCrows.insert(crowId);
        }
        DxLandGateMan* gates=const_cast<GLLevelFileClient*>(level)->GetLandGateMan();
        for(PDXLANDGATE gate=gates?gates->GetListLandGate():NULL;gate;gate=gate->m_pNext){
            if(!(gate->GetFlags()&DxLandGate::GATE_OUT)||gate->GetEvent())continue;
            for(DWORD index=0;index<gate->GetNGateToMapID();++index){const SNATIVEID destination=gate->GetToMapID(index);
                const SMAPNODE* target=m_client&&destination.IsValidNativeID()?m_client->FindMapNode(destination):NULL;
                if(QuestMapUsable(target))m_questGateGraph[mapId].insert(destination.dwID);
            }
        }
        m_questIndexedMaps.insert(mapId);
    }
    void BeginQuestWorldIndex(){
        if(!m_questIndexMaps.empty()||m_questWorldIndexReady||!m_client)return;
        GLMapList::FIELDMAP& maps=m_client->GetMapList();
        for(auto it=maps.begin();it!=maps.end();++it)if(QuestMapUsable(&it->second))m_questIndexMaps.push_back(it->first);
        std::sort(m_questIndexMaps.begin(),m_questIndexMaps.end());
        const DWORD current=m_client->GetActiveMapID().getBaseMapID().dwID;
        IndexQuestLevel(current,m_client->GetActiveMap());
        if(m_questIndexMaps.empty())m_questWorldIndexReady=true;
    }
    void AdvanceQuestWorldIndex(double now){
        if(m_questWorldIndexReady||!m_client||now<m_questIndexNextScan)return;BeginQuestWorldIndex();m_questIndexNextScan=now+0.25;
        while(m_questIndexCursor<m_questIndexMaps.size()&&m_questIndexedMaps.find(m_questIndexMaps[m_questIndexCursor])!=m_questIndexedMaps.end())++m_questIndexCursor;
        if(m_questIndexCursor>=m_questIndexMaps.size()){m_questWorldIndexReady=true;return;}
        const DWORD mapId=m_questIndexMaps[m_questIndexCursor++];const SMAPNODE* node=m_client->FindMapNode(SNATIVEID(mapId));
        if(QuestLevelFileAvailable(node)){
            GLLevelFileClient level(m_client);
            if(level.LoadFile(node->m_LevelFile,NULL)){level.SetBaseMapID(node->GetId());IndexQuestLevel(mapId,&level);}
            else m_questIndexedMaps.insert(mapId);
        }else m_questIndexedMaps.insert(mapId);
        if(m_questIndexCursor>=m_questIndexMaps.size())m_questWorldIndexReady=true;
    }
    bool QuestRouteTo(const SNATIVEID& target,SNATIVEID& next,unsigned* hops=NULL)const{
        if(!m_client||!target.IsValidNativeID())return false;
        std::uint32_t nextId=0;const DWORD current=m_client->GetActiveMapID().getBaseMapID().dwID;
        if(!QuestNextHop(m_questGateGraph,current,target.dwID,nextId,hops))return false;
        next=SNATIVEID(static_cast<DWORD>(nextId));return true;
    }
    bool FindQuestObjectiveMap(const std::vector<DWORD>& crows,SNATIVEID& target)const{
        if(!m_client)return false;const DWORD current=m_client->GetActiveMapID().getBaseMapID().dwID;
        bool found=false;unsigned best=UINT_MAX;DWORD bestMap=UINT_MAX;
        for(const DWORD crow:crows){const auto maps=m_questCrowMaps.find(crow);if(maps==m_questCrowMaps.end())continue;
            for(const DWORD mapId:maps->second){if(mapId==current){target=SNATIVEID(mapId);return true;}
                SNATIVEID next;unsigned hops=0;if(!QuestRouteTo(SNATIVEID(mapId),next,&hops)||hops>=best)continue;
                best=hops;bestMap=mapId;found=true;
            }}
        if(found)target=SNATIVEID(bestMap);return found;
    }
    void ClearQuestTravel(){m_questTravel=false;m_questTravelMap=SNATIVEID(false);m_questGateNextRequest=m_questGateDeadline=0;}
    void ClearQuestGateTransition(){m_questGateTransition=false;m_questGateArrived=false;m_questResumeNextRequest=0;}
    void PlanQuestTravel(const SNATIVEID& target){
        if(!m_questTravel||m_questTravelMap!=target){m_questGateNextRequest=m_questGateDeadline=0;}
        m_questTravel=true;m_questTravelMap=target;
    }
    bool PlanQuestRoute(const SNATIVEID& target){
        DWORD gateId=UINT_MAX,gateIndex=UINT_MAX;D3DXVECTOR3 gatePosition;
        if(FindDirectQuestGate(target,gateId,gateIndex,gatePosition)){PlanQuestTravel(target);return true;}
        if(!m_questWorldIndexReady)return false;
        SNATIVEID next;if(!QuestRouteTo(target,next)||next==m_client->GetActiveMapID().getBaseMapID())return false;
        if(!FindDirectQuestGate(next,gateId,gateIndex,gatePosition))return false;
        PlanQuestTravel(next);return true;
    }
    bool FindDirectQuestGate(const SNATIVEID& target,DWORD& gateId,DWORD& gateIndex,D3DXVECTOR3& position){
        gateId=gateIndex=UINT_MAX;GLLevelFileClient* level=m_client?m_client->GetActiveMap():NULL;
        DxLandGateMan* manager=level?level->GetLandGateMan():NULL;GLCharacter* character=Character();
        const SMAPNODE* targetNode=m_client?m_client->FindMapNode(target):NULL;
        if(!manager||!character||!target.IsValidNativeID())return false;
        double best=1.0e30;bool found=false;
        for(PDXLANDGATE gate=manager->GetListLandGate();gate;gate=gate->m_pNext){
            for(DWORD index=0;index<gate->GetNGateToMapID();++index){const SNATIVEID destination=gate->GetToMapID(index);
                if(!QuestDirectGateCandidate((gate->GetFlags()&DxLandGate::GATE_OUT)!=0,gate->GetEvent(),
                    destination.IsValidNativeID(),targetNode!=NULL,targetNode&&targetNode->IsMacroUsable(),destination.dwID,target.dwID))continue;
                std::vector<D3DXVECTOR3> candidates;D3DXVECTOR3* starts=gate->GetStartPos();
                for(DWORD n=0;starts&&n<gate->GetStartPNum();++n)candidates.push_back(starts[n]);
                const D3DXVECTOR3 center=(gate->GetMin()+gate->GetMax())*0.5f;candidates.push_back(center);
                for(const D3DXVECTOR3& candidate:candidates){
                    if(!Finite(ToPoint(candidate))||!gate->IsDetectDivision(candidate)||!Reach(candidate))continue;
                    const double distance=Distance2(ToPoint(character->GetPosition()),ToPoint(candidate));
                    if(distance<best){best=distance;gateId=gate->GetGateID();gateIndex=index;position=candidate;found=true;}
                }
            }
        }
        return found;
    }
    bool HasQuestSpawn(DWORD nativeId)const{
        GLLevelFileClient* level=m_client?m_client->GetActiveMap():NULL;
        if(!level||!level->GetMobSchMan())return false;
        const MOBSCHEDULELIST* list=level->GetMobSchMan()->GetMobSchList();
        for(MOBSCHEDULENODE* node=list?list->m_pHead:NULL;node;node=node->pNext)
            if(node->Data&&node->Data->m_CrowID.dwID==nativeId)return true;
        return false;
    }
    bool HasAnyQuestSpawn(const std::vector<DWORD>& ids)const{
        for(const DWORD id:ids)if(HasQuestSpawn(id))return true;return false;
    }
    bool QuestCrowReachable(DWORD nativeId)const{
        if(HasQuestSpawn(nativeId))return true;if(!m_questWorldIndexReady)return false;
        std::vector<DWORD> ids(1,nativeId);SNATIVEID target;return FindQuestObjectiveMap(ids,target);
    }
    bool QuestSafeForAutoAccept(GLQUEST* quest){
        if(!quest||quest->m_dwBeginMoney!=0||quest->GetSTEPNUM()==0)return false;
        const GLQUEST::VECQSTEP& steps=quest->GetSTEP();
        for(auto it=steps.begin();it!=steps.end();++it){const GLQUEST_STEP& step=*it;
            if(step.IsNEED_PLAYERKILL()||step.IsNEED_NPCGUARD()||step.IsNEED_DEFENSEZONE()||step.IsNEED_LEVEL()||step.IsNEED_ITEMUSE()||
                step.IsNEED_ITEMGRINDING()||step.IsNEED_CONFTING()||step.IsNEED_LEVELUP())return false;
            bool action=false;
            if(step.IsNEED_MOBKILL()){
                if(!QuestCrowReachable(step.m_dwNID_MOBKILL))return false;action=true;
            }
            if(step.IsNEED_QITEM()){
                for(const auto& item:step.m_vecMOBGEN_QITEM){bool source=false;
                    for(const DWORD mob:item.vecGEN_MOB)if(QuestCrowReachable(mob)){source=true;break;}
                    if(!source)return false;
                }
                action=true;
            }
            if(step.IsNEED_NPCTALK()){
                if(!QuestCrowReachable(step.m_dwNID_NPCTALK))return false;action=true;
            }
            if(step.IsNEED_REACHZONE()){
                if(!m_client)return false;
                if(step.m_sMAPID_REACH!=m_client->GetActiveMapID().getBaseMapID()){
                    SNATIVEID next;if(!QuestRouteTo(step.m_sMAPID_REACH,next))return false;
                }
                action=true;
            }
            if(!action)return false;
        }
        return true;
    }
    bool SelectActiveQuest(bool preserveCurrent=true){
        if(preserveCurrent&&m_questId!=UINT_MAX&&QuestProgress()&&RefreshQuestPlan())return true;
        const DWORD previous=m_questId;GLQuestPlay::MAPQUEST& quests=Character()->m_cQuestPlay.GetQuestProc();
        for(auto it=quests.begin();it!=quests.end();++it){
            if(!it->second||!GLQuestMan::GetInstance().Find(it->first)||it->first==previous)continue;
            m_questId=it->first;if(RefreshQuestPlan())return true;
        }
        if(previous!=UINT_MAX&&Character()->m_cQuestPlay.FindProc(previous)){
            m_questId=previous;if(RefreshQuestPlan())return true;
        }
        m_questId=m_questStep=m_questNpc=UINT_MAX;m_questSpecies.clear();return false;
    }
    bool OfferAllowed(const std::tr1::shared_ptr<SNpcTalk>& talk,int index,double now,DWORD& questId){
        if(!talk||talk->m_nACTION!=SNpcTalk::EM_QUEST_START||index<0||index>=MAX_QUEST_START)return false;
        questId=talk->m_dwQuestStartID[index];if(questId==UINT_MAX||Character()->m_cQuestPlay.FindProc(questId)||Character()->m_cQuestPlay.FindEnd(questId))return false;
        if(m_questCompleted.find(questId)!=m_questCompleted.end())return false;
        auto blocked=m_questOfferBlocked.find(questId);if(blocked!=m_questOfferBlocked.end()&&blocked->second>now)return false;
        GLQUEST* quest=GLQuestMan::GetInstance().Find(questId);
        if(!QuestSafeForAutoAccept(quest))return false;
        return talk->DoTEST(Character(),static_cast<DWORD>(index),m_client->GetCurrentTime().GetHour())!=FALSE;
    }
    void ConsiderOffer(DWORD nativeId,DWORD globalId,const D3DXVECTOR3& position,bool active,double now,QuestOffer& best,double& bestDistance){
        SCROWDATA* crow=GLCrowDataMan::GetInstance().GetCrowData(nativeId);
        if(!crow||crow->m_emCrow!=CROW_NPC)return;
        CNpcTalkControl::NPCMAP* talks=Character()->FindDefaultTalk(crow->GetTalkFile());if(!talks)return;
        const double distance=Distance2(ToPoint(Character()->GetPosition()),ToPoint(position));
        if((best.active&&!active)||(best.questId!=UINT_MAX&&best.active==active&&distance>=bestDistance)||!Reach(position))return;
        for(auto it=talks->begin();it!=talks->end();++it){const std::tr1::shared_ptr<SNpcTalk>& talk=it->second;
            for(int index=0;index<MAX_QUEST_START;++index){DWORD questId=UINT_MAX;
                if(!OfferAllowed(talk,index,now,questId))continue;
                best.npcNative=nativeId;best.npcGlobal=globalId;best.talkId=talk->m_dwGLOB_ID;
                best.questId=questId;best.position=position;best.active=active;bestDistance=distance;return;
            }
        }
    }
    bool FindQuestOffer(double now,QuestOffer& offer){
        offer=QuestOffer();double best=1.0e30;
        VEC_SK_TAR candidates;m_client->GetActiveMap()->GetSpherePointCollisionDropCrow(candidates,Character()->GetPosition(),50000.f,true);
        for(const auto& candidate:candidates){if(candidate.emCrow!=CROW_NPC)continue;
            GLCrowClient* npc=dynamic_cast<GLCrowClient*>(m_client->GetCopyActor(candidate));
            if(npc&&npc->m_pCrowData)ConsiderOffer(npc->GetCrowID().dwID,candidate.GaeaId,npc->GetPosition(),true,now,offer,best);
        }
        GLLevelFileClient* level=m_client->GetActiveMap();const MOBSCHEDULELIST* list=level&&level->GetMobSchMan()?level->GetMobSchMan()->GetMobSchList():NULL;
        for(MOBSCHEDULENODE* node=list?list->m_pHead:NULL;node;node=node->pNext){GLMobSchedule* schedule=node->Data;
            if(!schedule||!schedule->m_pAffineParts)continue;
            ConsiderOffer(schedule->m_CrowID.dwID,UINT_MAX,schedule->m_pAffineParts->vTrans,false,now,offer,best);
        }
        return offer.questId!=UINT_MAX;
    }
    bool CrowHasAllowedQuestOffer(DWORD nativeId,double now){
        SCROWDATA* crow=GLCrowDataMan::GetInstance().GetCrowData(nativeId);
        if(!crow||crow->m_emCrow!=CROW_NPC)return false;
        CNpcTalkControl::NPCMAP* talks=Character()?Character()->FindDefaultTalk(crow->GetTalkFile()):NULL;
        if(!talks)return false;
        for(auto it=talks->begin();it!=talks->end();++it){const std::tr1::shared_ptr<SNpcTalk>& talk=it->second;
            for(int index=0;index<MAX_QUEST_START;++index){DWORD questId=UINT_MAX;
                if(OfferAllowed(talk,index,now,questId))return true;
            }
        }
        return false;
    }
    bool FindQuestOfferMap(double now,SNATIVEID& target){
        if(!m_client||!m_questWorldIndexReady)return false;
        const DWORD current=m_client->GetActiveMapID().getBaseMapID().dwID;
        bool found=false;unsigned best=UINT_MAX;DWORD bestMap=UINT_MAX;
        for(const DWORD crowId:m_questNpcCrows){if(!CrowHasAllowedQuestOffer(crowId,now))continue;
            const auto crow=m_questCrowMaps.find(crowId);if(crow==m_questCrowMaps.end())continue;
            for(const DWORD mapId:crow->second){if(mapId==current)continue;
                SNATIVEID next;unsigned hops=0;if(!QuestRouteTo(SNATIVEID(mapId),next,&hops)||hops>=best)continue;
                best=hops;bestMap=mapId;found=true;
            }
        }
        if(found)target=SNATIVEID(bestMap);return found;
    }
    bool QuestStartAction(double now){
        if(m_questAwaitStart){
            if(Character()->m_cQuestPlay.FindProc(m_questPendingId)){
                m_questId=m_questPendingId;m_questAwaitStart=false;m_questPendingId=UINT_MAX;
                DropTarget(false);m_blocked.clear();RefreshQuestPlan();m_reason="Auto Quest: quest accepted";return true;
            }
            if(now<m_questStartDeadline){m_reason="Auto Quest: waiting for quest acceptance";return true;}
            m_questOfferBlocked[m_questPendingId]=now+20;m_questAwaitStart=false;
            if(m_questId==m_questPendingId)m_questId=UINT_MAX;m_questPendingId=UINT_MAX;
        }
        if(now<m_questNextRequest)return true;
        QuestOffer offer;if(!FindQuestOffer(now,offer)){m_questNextRequest=now+2;
            if(!m_questWorldIndexReady){m_questNeedIndex=true;char text[128];std::snprintf(text,sizeof(text),"Auto Quest: indexing maps %u/%u",
                static_cast<unsigned>(m_questIndexedMaps.size()),static_cast<unsigned>(m_questIndexMaps.size()));m_reason=text;}
            else {SNATIVEID giverMap(false);
                if(FindQuestOfferMap(now,giverMap)&&PlanQuestRoute(giverMap))m_reason="Auto Quest: traveling to an eligible quest giver";
                else m_reason="Auto Quest: no reachable eligible quest giver";
            }
            return true;}
        m_questId=offer.questId;
        if(!offer.active){
            if(Distance2(ToPoint(Character()->GetPosition()),ToPoint(offer.position))>400&&Move(offer.position))
                m_reason="Auto Quest: moving to quest giver";
            else m_reason="Auto Quest: waiting for quest giver";
            m_questNextRequest=now+1;
            return true;
        }
        GLCrowClient* npc=dynamic_cast<GLCrowClient*>(m_client->GetCopyActor(STARGETID(CROW_NPC,offer.npcGlobal,offer.position)));
        if(!npc){m_reason="Auto Quest: refreshing quest giver";return true;}
        if(!npc->IsNpcActionable(Character()->GetPosition(),Character()->GETBODYRADIUS())){
            if(Move(npc->GetPosition()))m_reason="Auto Quest: approaching quest giver";else m_reason="Auto Quest: quest giver route blocked";
            return true;
        }
        if(now<m_questNextRequest)return true;
        if(SUCCEEDED(Character()->ReqQuestStart(offer.npcGlobal,offer.talkId,offer.questId))){
            m_questAwaitStart=true;m_questPendingId=offer.questId;m_questStartDeadline=now+3;m_questNextRequest=now+3;
            ++m_requests;m_reason="Auto Quest: accepting quest";
        }else{
            m_questOfferBlocked[offer.questId]=now+20;m_questId=UINT_MAX;m_reason="Auto Quest: quest acceptance rejected";
        }
        return true;
    }
    bool BuildReachDestination(const GLQUEST_STEP& step,D3DXVECTOR3& destination){
        GLLevelFileClient* level=m_client?m_client->GetActiveMap():NULL;GLCharacter* character=Character();
        const NavigationMesh* nav=character?character->GetParentMesh():NULL;
        if(!level||!nav||step.m_sMAPID_REACH!=m_client->GetActiveMapID().getBaseMapID())return false;
        if(step.m_wPOSX_REACH==0&&step.m_wPOSY_REACH==0&&step.m_wRADIUS_REACH==0){destination=character->GetPosition();return true;}
        const int radius=(std::max)(1,static_cast<int>(step.m_wRADIUS_REACH));
        const int offsets[]={0,-radius/2,radius/2,-radius,radius};double best=1.0e30;bool found=false;
        for(const int ox:offsets)for(const int oy:offsets){
            const int mapX=(std::max)(0,static_cast<int>(step.m_wPOSX_REACH)+ox);
            const int mapY=(std::max)(0,static_cast<int>(step.m_wPOSY_REACH)+oy);
            D3DXVECTOR3 candidate(0,character->GetPosition().y,0);
            level->GetMapAxisInfo().MapPos2MiniPos(mapX,mapY,candidate.x,candidate.z);
            DWORD cell=UINT_MAX;candidate=const_cast<NavigationMesh*>(nav)->SnapPointToMesh(&cell,candidate);
            if(cell==UINT_MAX||!Finite(ToPoint(candidate)))continue;
            int snappedX=0,snappedY=0;level->GetMapAxisInfo().Convert2MapPos(candidate.x,candidate.z,snappedX,snappedY);
            if(!QuestReachZoneContains(snappedX,snappedY,step.m_wPOSX_REACH,step.m_wPOSY_REACH,radius)||!Reach(candidate))continue;
            const double distance=Distance2(ToPoint(character->GetPosition()),ToPoint(candidate));
            if(distance<best){best=distance;destination=candidate;found=true;}
        }
        return found;
    }
    bool QuestReachAction(){
        if(!m_questReach)return false;GLCharacter* character=Character();GLLevelFileClient* level=m_client?m_client->GetActiveMap():NULL;
        GLQUESTPROG* progress=QuestProgress();GLQUEST* quest=GLQuestMan::GetInstance().Find(m_questId);
        GLQUEST_STEP* step=quest&&progress?quest->GetSTEP(progress->m_dwSTEP):NULL;
        if(!character||!level||!step){m_reason="Auto Quest: reach objective data is missing";return true;}
        int mapX=0,mapY=0;level->GetMapAxisInfo().Convert2MapPos(character->GetPosition().x,character->GetPosition().z,mapX,mapY);
        const int radius=static_cast<int>(step->m_wRADIUS_REACH);
        if(QuestReachZoneContains(mapX,mapY,step->m_wPOSX_REACH,step->m_wPOSY_REACH,radius)){
            m_reason="Auto Quest: waiting for reach-zone confirmation";return true;
        }
        if(Move(m_questReachPosition))m_reason="Auto Quest: moving to quest destination";
        else m_reason="Auto Quest: quest destination route blocked";
        return true;
    }
    bool QuestGateAction(double now){
        if(!m_questTravel)return false;
        if(m_questGateDeadline>0&&now>=m_questGateDeadline){
            const DWORD current=m_client->GetActiveMapID().getBaseMapID().dwID;
            m_questGateGraph[current].erase(m_questTravelMap.dwID);ClearQuestGateTransition();ClearQuestTravel();
            m_reason="Auto Quest: gate denied; searching another route";return true;
        }
        DWORD gateId=UINT_MAX,gateIndex=UINT_MAX;D3DXVECTOR3 gatePosition;
        if(!FindDirectQuestGate(m_questTravelMap,gateId,gateIndex,gatePosition)){
            const DWORD current=m_client->GetActiveMapID().getBaseMapID().dwID;
            m_questGateGraph[current].erase(m_questTravelMap.dwID);ClearQuestGateTransition();ClearQuestTravel();
            m_reason="Auto Quest: gate blocked; searching another route";return true;
        }
        if(Character()->DetectGate()==gateId){
            if(now>=m_questGateNextRequest){
                Character()->ReqGateOut(gateIndex);m_questGateNextRequest=now+5;
                if(m_questGateDeadline<=0)m_questGateDeadline=now+20;
                m_questGateTransition=true;
                ++m_requests;m_reason="Auto Quest: requesting map gate";
            }else m_reason="Auto Quest: waiting for map change";
            return true;
        }
        if(!Character()->PathIsActive()){
            if(Move(gatePosition))m_reason="Auto Quest: moving to map gate";
            else {Stop("Auto Quest: map gate route is blocked");}
        }else m_reason="Auto Quest: moving to map gate";
        return true;
    }
    bool RefreshQuestPlan(){
        m_questSpecies.clear();m_questNpc=UINT_MAX;m_questReach=false;m_questNeedIndex=false;bool travelPlanned=false;
        GLQUESTPROG* progress=QuestProgress();GLQUEST* quest=GLQuestMan::GetInstance().Find(m_questId);
        if(!progress||!quest){m_reason="Auto Quest: selected quest is no longer active";return false;}
        GLQUEST_STEP* step=quest->GetSTEP(progress->m_dwSTEP);
        if(!step){m_reason="Auto Quest: quest step data is missing";return false;}
        m_questStep=progress->m_dwSTEP;
        if(progress->CheckCOMPLETE()){ClearQuestTravel();return true;}
        if(step->IsNEED_MOBKILL()&&!progress->m_sSTEP_PROG.m_bMOBKILL_ALL&&!step->IsNEED_PLAYERKILL())
            AddQuestSpecies(step->m_dwNID_MOBKILL);
        if(step->IsNEED_QITEM()&&!progress->m_sSTEP_PROG.m_bQITEM){std::map<DWORD,DWORD> zeroRequired;
            for(const auto& item:step->m_vecMOBGEN_QITEM){const DWORD count=progress->m_sINVENTORY.CountTurnItem(item.sNID);
                const DWORD required=item.wNUM>0?item.wNUM:++zeroRequired[item.sNID.dwID];
                if(count<required)for(const DWORD mob:item.vecGEN_MOB)AddQuestSpecies(mob);}}
        if(step->IsNEED_NPCTALK()&&!progress->m_sSTEP_PROG.m_bTALK)m_questNpc=step->m_dwNID_NPCTALK;
        SNATIVEID explicitTarget(false);
        if(step->IsNEED_REACHZONE()&&!progress->m_sSTEP_PROG.m_bREACH_ZONE){
            if(step->m_sMAPID_REACH!=m_client->GetActiveMapID().getBaseMapID()){
                explicitTarget=step->m_sMAPID_REACH;
            }else{
                if(!BuildReachDestination(*step,m_questReachPosition)){
                    ClearQuestTravel();m_reason="Auto Quest: no reachable point inside the destination zone";return false;
                }
                m_questReach=true;
            }
        }
        const bool localSpecies=HasAnyQuestSpawn(m_questSpecies);
        const bool localNpc=m_questNpc!=UINT_MAX&&HasQuestSpawn(m_questNpc);
        if(!localSpecies&&!localNpc&&!m_questReach){
            SNATIVEID objective(false);
            if(explicitTarget.IsValidNativeID())objective=explicitTarget;
            else if(m_questNpc!=UINT_MAX){std::vector<DWORD> npc(1,m_questNpc);FindQuestObjectiveMap(npc,objective);}
            else if(!m_questSpecies.empty())FindQuestObjectiveMap(m_questSpecies,objective);
            if(objective.IsValidNativeID()&&PlanQuestRoute(objective))travelPlanned=true;
            else if(!m_questWorldIndexReady){m_questNeedIndex=true;ClearQuestTravel();char text[128];
                std::snprintf(text,sizeof(text),"Auto Quest: indexing maps %u/%u",
                    static_cast<unsigned>(m_questIndexedMaps.size()),static_cast<unsigned>(m_questIndexMaps.size()));m_reason=text;return true;}
            else if(explicitTarget.IsValidNativeID()){ClearQuestTravel();m_reason="Auto Quest: no free gate route to the destination map";return false;}
            else if(m_questNpc!=UINT_MAX){ClearQuestTravel();m_reason="Auto Quest: quest NPC map is unreachable";return false;}
            else if(!m_questSpecies.empty()){ClearQuestTravel();m_reason="Auto Quest: quest monster map is unreachable";return false;}
        }
        if(!travelPlanned)ClearQuestTravel();
        if(!m_questSpecies.empty()||m_questNpc!=UINT_MAX||m_questReach||m_questTravel)return true;
        m_reason="Auto Quest: this objective needs manual play";return false;
    }
    bool FindQuestSpawn(DWORD nativeId,D3DXVECTOR3& position){
        GLLevelFileClient* level=m_client?m_client->GetActiveMap():NULL;
        if(!level||!level->GetMobSchMan())return false;
        const MOBSCHEDULELIST* list=level->GetMobSchMan()->GetMobSchList();
        double best=1.0e30;bool found=false;
        for(MOBSCHEDULENODE* node=list?list->m_pHead:NULL;node;node=node->pNext){
            GLMobSchedule* schedule=node->Data;if(!schedule||schedule->m_CrowID.dwID!=nativeId||!schedule->m_pAffineParts)continue;
            const D3DXVECTOR3 candidate=schedule->m_pAffineParts->vTrans;
            const double distance=Distance2(ToPoint(Character()->GetPosition()),ToPoint(candidate));
            if(distance<best&&Reach(candidate)){best=distance;position=candidate;found=true;}
        }
        return found;
    }
    bool MoveToQuestSpawn(){
        D3DXVECTOR3 bestPos;double best=1.0e30;bool found=false;
        for(const DWORD id:m_questSpecies){D3DXVECTOR3 candidate;if(!FindQuestSpawn(id,candidate))continue;
            const double distance=Distance2(ToPoint(Character()->GetPosition()),ToPoint(candidate));
            if(distance<best){best=distance;bestPos=candidate;found=true;}}
        if(!found)return false;
        if(best<=400)return true;
        return Move(bestPos);
    }
    bool FindQuestNpc(STARGETID& target,std::tr1::shared_ptr<SNpcTalk>& talk){
        target=STARGETID();talk.reset();if(m_questNpc==UINT_MAX)return false;
        VEC_SK_TAR candidates;m_client->GetActiveMap()->GetSpherePointCollisionDropCrow(candidates,Character()->GetPosition(),50000.f,true);
        double best=1.0e30;
        for(const auto& candidate:candidates){if(candidate.emCrow!=CROW_NPC)continue;
            GLCrowClient* npc=dynamic_cast<GLCrowClient*>(m_client->GetCopyActor(candidate));
            if(!npc||!npc->m_pCrowData||npc->GetCrowID().dwID!=m_questNpc)continue;
            CNpcTalkControl::NPCMAP* talks=Character()->FindDefaultTalk(npc->m_pCrowData->GetTalkFile());if(!talks)continue;
            std::tr1::shared_ptr<SNpcTalk> match;
            for(auto it=talks->begin();it!=talks->end();++it){const std::tr1::shared_ptr<SNpcTalk>& value=it->second;
                if(value&&value->m_nACTION==SNpcTalk::EM_QUEST_STEP&&value->m_dwACTION_PARAM1==m_questId&&value->m_dwACTION_PARAM2==m_questStep){match=value;break;}}
            if(!match)continue;const double distance=Distance2(ToPoint(Character()->GetPosition()),ToPoint(npc->GetPosition()));
            if(distance<best){best=distance;target=candidate;target.vPos=npc->GetPosition();talk=match;}
        }
        return !target.ISNULL()&&talk;
    }
    bool QuestNpcAction(double now){
        if(m_questNpc==UINT_MAX)return false;STARGETID target;std::tr1::shared_ptr<SNpcTalk> talk;
        if(!FindQuestNpc(target,talk)){
            D3DXVECTOR3 spawn;if(FindQuestSpawn(m_questNpc,spawn)&&Move(spawn))m_reason="Auto Quest: moving to quest NPC";
            else m_reason="Auto Quest: waiting for quest NPC";return true;
        }
        GLCrowClient* npc=dynamic_cast<GLCrowClient*>(m_client->GetCopyActor(target));if(!npc)return true;
        if(!npc->IsNpcActionable(Character()->GetPosition(),Character()->GETBODYRADIUS())){
            if(Move(npc->GetPosition()))m_reason="Auto Quest: approaching quest NPC";else m_reason="Auto Quest: NPC route blocked";return true;}
        if(now>=m_questNextRequest){
            if(SUCCEEDED(Character()->ReqQuestStepNpcTalk(target.GaeaId,talk->m_dwGLOB_ID,m_questId,m_questStep))){
                m_questNextRequest=now+2;++m_requests;m_reason="Auto Quest: reporting to NPC";}
            else m_reason="Auto Quest: NPC interaction rejected";
        }
        return true;
    }
    static bool UnsafeSkill(PGLSKILL skill){
        return skill->CheckSpecialaAddon(EMSPECA_TELEPORT)||skill->CheckSpecialaAddon(EMSPECA_SWAPPOS)||
            skill->CheckSpecialaAddon(EMSPECA_SKILL_LINK)||skill->CheckSpecialaAddon(EMSPECA_DOMINATION)||
            skill->CheckSpecialaAddon(EMSPECA_REBIRTH);
    }
    double BuffAge(const SNATIVEID& skill,const STARGETID& target){
        if(target.GaeaId==Character()->GetGaeaID())return Character()->GetSkillFactAge(skill.dwID);
        GLCharClient* member=dynamic_cast<GLCharClient*>(m_client->GetCopyActor(target));if(!member)return 0;
        for(size_t i=0;i<SKILLFACT_SIZE;++i){SSKILLFACT* fact=member->GET_SKILLFACT(i);
            if(fact&&fact->sNATIVEID==skill)return fact->nEXPIREDTIME>0?
                fact->nEXPIREDTIME-m_client->GetCurrentTime().GetTime():fact->fAGE;}
        return 0;
    }
    bool Buffs(double now){
        if(now<m_nextBuff)return false;GLCharacter* c=Character();
        m_buffDiagnostic.clear();bool found=false;unsigned rejected=0;
        GLPartyManagerClient* manager=m_client->GetPartyManager();
        GLPartyClient* party=manager&&manager->isParty()?manager->GetMyParty():NULL;
        const int slots=4*EMSKILLQUICKTAB_SLOTSIZE;
        for(int n=0;n<slots;++n){const int slot=(m_nextBuffSlot+n)%slots;
            const SNATIVEID id=c->GetSkillIDQSlot(static_cast<WORD>(slot));PGLSKILL skill=GLSkillMan::GetInstance().GetData(id);
            if(!skill||!skill->IsBuff()||skill->IsHarm()||UnsafeSkill(skill))continue;
            const auto type=skill->m_sBASIC.emIMPACT_TAR;
            const bool nativeParty=skill->m_sBASIC.emIMPACT_SIDE==EMIMPACT_SIDE_PARTY;
            // Friendly targeted buffs may be used on verified party members;
            // unrestricted self/zone AoE is not treated as a party-only buff.
            const bool compatible=nativeParty||(skill->m_sBASIC.emIMPACT_SIDE==EMIMPACT_SIDE_ANYBODY&&
                (type==TAR_SPEC||type==TAR_SELF_TOSPEC));
            const int group=BuffGroup(TraySlotEnabled(config.trays[1],slot,EMSKILLQUICKTAB_SLOTSIZE),
                TraySlotEnabled(config.trays[2],slot,EMSKILLQUICKTAB_SLOTSIZE),party!=NULL,nativeParty,compatible);
            if(group<0)continue;const bool partySkill=group==2;
            SCHARSKILL learned;if(!c->GetSkillLevel(id,learned)||learned.wLevel>=sizeof(skill->m_sAPPLY.sDATA_LVL)/sizeof(skill->m_sAPPLY.sDATA_LVL[0]))continue;
            if(!BuffRoleAllowed(group,skill->IsBuff(),skill->IsHarm(),skill->m_sBASIC.emIMPACT_SIDE==EMIMPACT_SIDE_ENEMY,
                partySkill,type==TAR_SELF||type==TAR_SPEC||type==TAR_SELF_TOSPEC,skill->m_sAPPLY.sDATA_LVL[learned.wLevel].fLIFE))continue;
            found=true;
            std::vector<STARGETID> targets;
            targets.push_back(STARGETID(CROW_PC,c->GetGaeaID(),c->GetPosition()));
            if(partySkill&&type!=TAR_SELF)for(const auto& entry:party->m_mapParty){
                const auto& member=entry.second;
                if(!member.isValid()||member.isOneSelf(c->GetGaeaID())||!(member.m_sMapID==m_map))continue;
                STARGETID target(CROW_PC,member.m_dwGaeaID,member.m_vPosition);
                ClientActor* actor=m_client->GetCopyActor(target);
                if(!actor||!actor->IsValidBody()||actor->IsDie()||!actor->IsVisibleDetect())continue;
                target.vPos=actor->GetPosition();targets.push_back(target);
            }
            for(const auto& target:targets){
                const D3DXVECTOR3 delta=target.vPos-c->GetPosition();const double distance=D3DXVec3Length(&delta);
                const double range=c->GETBODYRADIUS()+c->GETSKILLRANGE_TAR(*skill);
                if(!BuffTargetAllowed(target.GaeaId==c->GetGaeaID(),partySkill,true,true,Area(target.vPos),distance,range))continue;
                const auto key=std::make_pair(id.dwID,target.GaeaId);
                const auto retry=m_buffRetry.find(key);const double retryAt=retry==m_buffRetry.end()?0:retry->second;
                if(!BuffDue(BuffAge(id,target),now,retryAt))continue;
                const auto checked=c->SkillCheck(id,target,1,false,true,false);
                if(checked!=EMSKILL_OK){char note[192];
                    std::snprintf(note,sizeof(note),"F%d/%d %s [%u:%u] check=%d",slot/EMSKILLQUICKTAB_SLOTSIZE+1,
                        slot%EMSKILLQUICKTAB_SLOTSIZE+1,skill->GetName(),id.wMainID,id.wSubID,(int)checked);
                    m_buffDiagnostic=note;++rejected;continue;}
                const STARGETID previous=c->GetSelectID();c->SetSelectID(target);
                const bool sent=c->SkillActive(id,static_cast<WORD>(slot),true);
                if(!sent){c->SetSelectID(previous);continue;}
                // Native ReserveSkill retargets at execution. Keep the verified
                // friendly selection until that queue/action completes.
                m_buffRetry[key]=now+8;m_nextBuff=now+1;m_nextBuffSlot=(slot+1)%slots;
                m_progressAt=now; // intentional buff casting is not an attack stall
                MarkSkill(slot,id,partySkill?2:1,now);m_buffDiagnostic.clear();
                ++m_casts;++m_buffCasts;m_reason=partySkill?"Casting: party buff":"Casting: self buff";return true;
            }
        }
        if(!found&&(config.trays[1]||config.trays[2]))m_buffDiagnostic="No eligible buff in selected trays";
        else if(rejected)m_buffDiagnostic="Buff skipped: "+m_buffDiagnostic;
        m_nextBuff=now+0.5;return false;
    }
public:
    Config config;
    Runtime():m_client(NULL),m_anchor(0,0,0),m_lastPosition(0,0,0),m_hasAnchor(false),m_awaitOff(false),
        m_nextDecision(0),m_progressAt(0),m_targetAt(0),m_lastOff(0),m_moveStarted(0),m_moveProgress(0),m_movePosition(0,0,0),m_lastHp(0),m_nextSlot(0),m_nextBuffSlot(0),m_nextBuff(0),m_reason("Stopped"),m_questLoggedReason(),
        m_visualSlot(-1),m_visualRole(0),m_visualSkill(0xFFFFFFFFu),m_visualUntil(0),
        m_questMode(false),m_questId(UINT_MAX),m_questStep(UINT_MAX),m_questNpc(UINT_MAX),m_questReach(false),m_questReachPosition(0,0,0),
        m_questTravel(false),m_questTravelMap(false),m_questGateNextRequest(0),m_questGateDeadline(0),
        m_questGateTransition(false),m_questGateArrived(false),m_questResumeNextRequest(0),m_questNextRequest(0),
        m_questAwaitStart(false),m_questPendingId(UINT_MAX),m_questStartDeadline(0),m_questCompletionId(UINT_MAX),m_questCompletionAttempts(0),m_questIndexCursor(0),m_questIndexNextScan(0),m_questWorldIndexReady(false),m_questNeedIndex(false),
        m_kills(0),m_requests(0),m_consumed(0),m_casts(0),m_buffCasts(0),m_botConsumedBase(0){}
    static Runtime& Get(){static Runtime* runtime=new Runtime;return *runtime;}
    void Reset(){TraceQuest("reset");m_session=Session();m_client=NULL;m_hasAnchor=false;m_target=STARGETID();m_blocked.clear();m_use=PendingUse();m_restoreCursor=RestoreCursor();m_userPriority.Clear();m_restoreRetry=RetryBackoff();m_restoreWaitReason.clear();m_moveStarted=0;
        m_buffRetry.clear();m_nextBuff=0;m_nextBuffSlot=0;
        m_questMode=false;m_questId=m_questStep=m_questNpc=UINT_MAX;m_questSpecies.clear();m_questReach=false;m_questReachPosition=D3DXVECTOR3(0,0,0);ClearQuestTravel();m_questNextRequest=0;
        m_questAwaitStart=false;m_questPendingId=UINT_MAX;m_questStartDeadline=0;m_questOfferBlocked.clear();m_questCompleted.clear();m_questCompletionId=UINT_MAX;m_questCompletionAttempts=0;
        ClearQuestWorldIndex();
        ClearQuestGateTransition();
        ClearSkill();m_buffDiagnostic.clear();m_questLoggedReason.clear();
        m_botConsumedBase=gsautopotion::Runtime::Get().BotConsumed();m_kills=m_requests=m_consumed=m_casts=m_buffCasts=0;m_reason="Stopped: character reset";}
    // Native player actions already own the actor's movement/skill queue.
    // Forget only bot tracking; do not cancel or retarget the player's action.
    void UserAction(){if(!Owned())return;m_userPriority.Observe(Now());m_target=STARGETID();m_moveStarted=0;ClearSkill();}
    // Both native control modes dispatch accepted actor reactions here.
    // Preserve their native validation/action queue, only relinquish bot tracking.
    void PlayerReaction(GLCharacter* actor,float time,GLREACTION& reaction){
        if(!actor)return;UserAction();actor->DoReaction(time,reaction);
    }
    bool Owned()const{return m_session.owned;}
    bool Running()const{return m_session.state==RUNNING;}
    bool QuestMode()const{return m_questMode;}
    DWORD QuestId()const{return m_questId;}
    bool HasAnchor()const{return m_hasAnchor;}
    bool AnchorOnMap(GLGaeaClient* client)const{return m_hasAnchor&&m_map==client->GetActiveMapID();}
    const D3DXVECTOR3& Anchor()const{return m_anchor;}
    const std::string& Status()const{return m_reason;}
    // Diagnostics never become a startup prerequisite or block attacks.
    const std::string& BuffDiagnostic()const{return m_buffDiagnostic;}
    const char* BuffNotice()const{return "";}
    int HighlightSlot()const{
        GLCharacter* c=Character();if(!c)return -1;
        const bool executing=c->GetAction()==GLAT_SKILL&&c->GetskillRunSlot().dwID==m_visualSkill;
        return VisibleSkillSlot(Running(),Now(),m_visualUntil,m_visualSlot,4*EMSKILLQUICKTAB_SLOTSIZE,executing,c->IsExistReservationAction(REACT_SKILL));
    }
    int HighlightRole()const{return m_visualRole;}
    std::vector<DWORD> QuestIds(GLGaeaClient* client){
        if(!Owned())m_client=client;std::vector<DWORD> ids;if(!Character())return ids;
        GLQuestPlay::MAPQUEST& quests=Character()->m_cQuestPlay.GetQuestProc();
        for(auto it=quests.begin();it!=quests.end();++it)if(it->second&&GLQuestMan::GetInstance().Find(it->first))ids.push_back(it->first);
        return ids;
    }
    std::string QuestTitle(DWORD id)const{
        GLQUEST* quest=GLQuestMan::GetInstance().Find(id);if(!quest)return std::string();
        // GLQUEST::GetTitleStr() returns a reference, but its integrated-data
        // branch constructs that reference from CString::GetString().  Copy
        // the native quest-table value here while the CString is still alive.
        if(GLUseFeatures::GetInstance().IsUsingDataIntegrate()){
            CString key;key.Format("QN_%03d_%03d",quest->m_sNID.wMainID,quest->m_sNID.wSubID);
            const CString& localized=CGameTextMan::GetInstance().GetQuestText(key.GetString());
            const std::string title(localized.GetString());if(!title.empty())return title;
        }
        return quest->m_strTITLE;
    }
    std::string QuestLabel(DWORD id)const{
        GLQUEST* quest=GLQuestMan::GetInstance().Find(id);GLQUESTPROG* progress=Character()?Character()->m_cQuestPlay.FindProc(id):NULL;
        if(!quest)return std::string();const std::string title=QuestTitle(id);if(!progress)return title.empty()?"Quest ID "+std::to_string(id):title;
        return QuestProgressLabel(title,id,progress->m_dwSTEP+1,quest->GetSTEPNUM());
    }
    bool SelectQuest(DWORD id){
        if(Owned()||!Character()||!Character()->m_cQuestPlay.FindProc(id))return false;
        ClearQuestTravel();m_questId=id;m_reason="Auto Quest: quest selected";return true;
    }
    void CycleQuest(GLGaeaClient* client){
        if(Owned())return;const std::vector<DWORD> ids=QuestIds(client);if(ids.empty()){m_questId=UINT_MAX;m_reason="Auto Quest: no accepted quest";return;}
        auto it=std::find(ids.begin(),ids.end(),m_questId);m_questId=(it==ids.end()||++it==ids.end())?ids.front():*it;m_reason="Auto Quest: quest selected";
    }
    bool SetAnchor(GLGaeaClient* client){
        if(Owned())return false;m_client=client;
        GLCharacter* c=Character();if(!c||!c->IsValidBody()||c->IsDie())return false;
        m_anchor=c->GetPosition();if(!Finite(ToPoint(m_anchor)))return false;
        m_map=client->GetActiveMapID();m_hasAnchor=true;m_reason="Start point recorded";return true;
    }
    bool Start(GLGaeaClient* client){
        if(Owned())return false;m_client=client;m_questMode=false;ClearQuestTravel();config.Sanitize();
        GLCharacter* c=Character();if(!c||!c->IsValidBody()||c->IsDie()){m_reason="Cannot start: character unavailable";return false;}
        if(GLMacroManager::GetInstance().IsActive()){m_reason="Stop the existing macro first";return false;}
        const SMAPNODE* node=client->FindMapNode(client->GetActiveMapID().getBaseMapID());
        if(!MacroActivationAllowed(true,GLUseFeatures::GetInstance().IsUsingMacro()!=FALSE,node!=NULL,node&&node->IsMacroUsable())){
            m_reason="Cannot start: native macro unavailable on this map/config";return false;}
        if(!m_hasAnchor){m_reason="Set a start point first";return false;}
        if(!(m_map==client->GetActiveMapID())||!Area(c->GetPosition())){m_reason="Return inside the recorded area or set a new point";return false;}
        if(!RestoreConfigurationReady()){m_reason="Choose each enabled potion / food first";return false;}
        if(!c->ReqMacroModeOnoff(true)){m_reason="Cannot start: macro time unavailable";return false;}
        // Explicit Start resumes after a manual pause; stale legacy input locks
        // must not cancel the pending grant before Active() can reset them.
        GLMacroManager::GetInstance().ReSetState(MACRO::EMMACRO_STATE_LOCK_USERINPUT);
        m_session.Start(Now());CancelAction();m_awaitOff=false;m_use=PendingUse();m_botConsumedBase=gsautopotion::Runtime::Get().BotConsumed();m_restoreCursor=RestoreCursor();m_userPriority.Clear();m_restoreRetry=RetryBackoff();m_restoreWaitReason.clear();m_target=STARGETID();m_blocked.clear();
        ClearSkill();m_buffDiagnostic.clear();m_nextDecision=0;m_nextSlot=0;m_nextBuff=0;m_nextBuffSlot=0;m_buffRetry.clear();m_reason="Waiting for server permission";return true;
    }
    bool StartQuest(GLGaeaClient* client){
        m_client=client;m_reason="Auto Quest: start requested";TraceQuest("start_request",true);
        if(Owned())return RejectQuestStart("Auto Quest: another automation session is active");
        config.Sanitize();GLCharacter* c=Character();
        if(!c||!c->IsValidBody()||c->IsDie())return RejectQuestStart("Auto Quest: character unavailable");
        if(GLMacroManager::GetInstance().IsActive())return RejectQuestStart("Stop the existing macro first");
        const SMAPNODE* node=client->FindMapNode(client->GetActiveMapID().getBaseMapID());
        if(!MacroActivationAllowed(true,GLUseFeatures::GetInstance().IsUsingMacro()!=FALSE,node!=NULL,node&&node->IsMacroUsable())){
            return RejectQuestStart("Cannot start: native macro unavailable on this map/config");}
        m_questMode=true;ClearQuestTravel();BeginQuestWorldIndex();
        if(!SelectActiveQuest(true)){QuestOffer offer;if(!FindQuestOffer(Now(),offer)){
            if(m_questWorldIndexReady)return RejectQuestStart("Auto Quest: no supported accepted/available quest on this map");
            m_questId=UINT_MAX;m_questNeedIndex=true;
        }else m_questId=offer.questId;
        }
        if(!RestoreConfigurationReady())return RejectQuestStart("Choose each enabled potion / food first");
        if(!c->ReqMacroModeOnoff(true))return RejectQuestStart("Cannot start: macro time unavailable");
        m_map=client->GetActiveMapID();m_anchor=c->GetPosition();m_hasAnchor=true;
        GLMacroManager::GetInstance().ReSetState(MACRO::EMMACRO_STATE_LOCK_USERINPUT);
        m_session.Start(Now());CancelAction();m_awaitOff=false;m_use=PendingUse();m_botConsumedBase=gsautopotion::Runtime::Get().BotConsumed();m_restoreCursor=RestoreCursor();m_userPriority.Clear();m_restoreRetry=RetryBackoff();m_restoreWaitReason.clear();m_target=STARGETID();m_blocked.clear();
        ClearSkill();m_buffDiagnostic.clear();m_nextDecision=0;m_nextSlot=0;m_nextBuff=0;m_nextBuffSlot=0;m_buffRetry.clear();m_questNextRequest=0;
        m_questAwaitStart=false;m_questPendingId=UINT_MAX;m_questStartDeadline=0;m_questOfferBlocked.clear();m_questCompleted.clear();m_questCompletionId=UINT_MAX;m_questCompletionAttempts=0;
        m_reason="Auto Quest: waiting for server permission";TraceQuest("start");return true;
    }
    void PauseQuest(){if(m_questMode)Stop("Auto Quest: paused by user");}
    void StopQuest(){
        if(!m_questMode)return;Stop("Auto Quest: stopped by user");m_questMode=false;ClearQuestTravel();
        m_questAwaitStart=false;m_questPendingId=UINT_MAX;m_questOfferBlocked.clear();m_questCompleted.clear();
    }
    void Stop(const char* reason="Stopped by user",bool cancel=true){
        ClearSkill();m_buffDiagnostic.clear();
        m_reason=reason;TraceQuest("stop");if(!Owned())return;
        if(cancel)CancelAction();m_target=STARGETID();ClearQuestGateTransition();m_session.Stop();m_awaitOff=true;
        if(Character()){Character()->ReqMacroModeOnoff(false);m_lastOff=Now();}
    }
    void ServerReply(DWORD reply){
        if(!Owned())return;
        typedef GLMSG::SNET_MACROMODE_ONOFF_FB Reply;
        if(reply==Reply::MACROON_OK){
            const bool accepted=m_session.OnReply()||(m_session.owned&&m_session.state==RUNNING);
            if(!accepted){if(Character())Character()->ReqMacroModeOnoff(false);}
            else {
                // During a map transition keep the marker until MacroManager
                // reports Active().  A delayed OFF reply from the old map must
                // not erase the freshly restored quest session.
                if(m_questMode&&m_questGateTransition)m_reason="Auto Quest: resume permission granted";
                else {ClearQuestGateTransition();m_reason=m_questMode?"Auto Quest: running":"Running";}
                TraceQuest("server_on_ok");
            }}
        else if(reply==Reply::MACROOFF_OK){
            if(QuestOffReplyCanResume(m_questMode,m_questGateTransition)){
                m_session.owned=true;m_session.state=WAITING_SERVER;m_session.requestedAt=0;
                m_awaitOff=false;m_reason="Auto Quest: map change closed macro; waiting to resume";
                TraceQuest("transition_off_preserved");
            }else {m_session.OffReply();m_awaitOff=false;}}
        else if(reply==Reply::MACROON_ERROR_LACKTIME||reply==Reply::MACROON_ERROR_NONE){
            ClearQuestGateTransition();m_session.OffReply();m_reason="Stopped: server denied macro permission";}
    }
    void FoodReply(DWORD petId,DWORD foodId,bool success){
        if(!m_use.waiting||!petId||petId!=m_foodPetId||foodId!=m_use.item)return;
        if(success&&!m_foodCountObserved&&ItemCount(m_use.item)<m_use.count)++m_consumed;
        m_foodCountObserved=true;m_use.waiting=false;
        m_use.nextAt=Now()+(success?RESTORE_REQUEST_INTERVAL:1.0);
        m_restoreRetry=RetryBackoff();m_restoreWaitReason.clear();
    }
    void ServerClose(){if(Owned()){CancelAction();
        if(QuestServerCloseCanResume(m_questMode,m_questGateTransition)){m_session.state=WAITING_SERVER;m_session.requestedAt=0;
            m_reason="Auto Quest: map change closed macro; waiting to resume";TraceQuest("transition_close_preserved");return;}
        m_session.OffReply();m_reason="Stopped by server";}}
    SINVENITEM* FindItem(DWORD id)const{
        GLCharacter* c=Character();if(!c)return NULL;
        const SITEM* data=GLogicData::GetInstance().GetItem(SNATIVEID(id));
        const bool healing=data&&data->sBasicOp.emItemType==ITEM_CURE;
        const auto serverTime=m_client->GetCurrentTime().GetTime();
        const auto* list=c->m_cInventory.GetItemList();
        for(auto it=list->begin();it!=list->end();++it){SINVENITEM* item=it->second;
            if(!item||item->sItemCustom.GetNativeID().dwID!=id)continue;
            if(healing){if(gsautopotion::Runtime::ItemMask(item,serverTime))return item;}
            else if(item->sItemCustom.TurnNum()>0)return item;
        }
        return NULL;
    }
    unsigned ItemCount(DWORD id)const{
        unsigned count=0;if(!Character())return 0;const auto* list=Character()->m_cInventory.GetItemList();
        for(auto it=list->begin();it!=list->end();++it)if(it->second&&it->second->Id()==id)
            count+=(std::max)(1u,static_cast<unsigned>(it->second->sItemCustom.TurnNum()));
        return count;
    }
    bool Eligible(DWORD id,int kind)const{
        const SITEM* item=GLogicData::GetInstance().GetItem(SNATIVEID(id));if(!item)return false;
        if(kind==3)return item->sBasicOp.emItemType==ITEM_PET_FOOD&&item->sDrugOp.emDrug==ITEM_DRUG_HP;
        return kind>=0&&kind<3&&item->sBasicOp.emItemType==ITEM_CURE&&item->sDrugOp.dwCureVolume>0&&
            (DrugMask(item->sDrugOp.emDrug)&(1<<kind));
    }
    std::vector<DWORD> Items(GLGaeaClient* client,int kind){
        if(!Owned())m_client=client;std::vector<DWORD> ids;if(!Character())return ids;
        const auto* list=Character()->m_cInventory.GetItemList();
        for(auto it=list->begin();it!=list->end();++it)if(it->second&&Eligible(it->second->Id(),kind))ids.push_back(it->second->Id());
        std::sort(ids.begin(),ids.end());ids.erase(std::unique(ids.begin(),ids.end()),ids.end());return ids;
    }
    std::string ItemName(int kind)const{
        DWORD id=config.items[kind];bool shared=false;
        if(kind<3&&id==0xFFFFFFFFu){
            for(int source=0;source<3;++source)if(config.restore[source]&&Eligible(config.items[source],source)&&Eligible(config.items[source],kind)){
                id=config.items[source];shared=true;break;
            }
        }
        const SITEM* item=GLogicData::GetInstance().GetItem(SNATIVEID(id));
        if(!item)return "Choose from inventory";
        if(kind==3)return item->GetName();
        const unsigned mask=DrugMask(item->sDrugOp.emDrug);
        return std::string(shared?"= [":"[")+RestoreMaskLabel(mask)+"] "+item->GetName();
    }
    void Species(GLGaeaClient* client){
        if(Owned())return;
        if(config.species!=0xFFFFFFFFu){config.species=0xFFFFFFFFu;return;}
        const STARGETID selected=client->GetCharacter()->GetSelectID();
        ClientActor* actor=selected.emCrow==CROW_MOB?client->GetCopyActor(selected):NULL;
        if(actor)config.species=actor->GetCrowID().dwID;
    }
    unsigned Kills()const{return m_kills;}unsigned Requests()const{return m_requests;}
    unsigned Consumed()const{const unsigned confirmed=gsautopotion::Runtime::Get().BotConsumed();return m_consumed+(confirmed>=m_botConsumedBase?confirmed-m_botConsumedBase:0);}unsigned Casts()const{return m_casts;}unsigned BuffCasts()const{return m_buffCasts;}
    bool Tick(GLGaeaClient* client,bool active,bool manual,double elapsed){
        if(!Owned())return false;
        TraceQuestChange();
        if(client!=m_client){Reset();return false;}
        GLCharacter* c=Character();const double now=Now();
        if(!c||!client->GetActiveMap()){Reset();return true;}
        if(m_session.state==STOPPING){
            if(m_awaitOff&&now-m_lastOff>=5){c->ReqMacroModeOnoff(false);m_lastOff=now;}
            return true;
        }
        if(!c->IsValidBody()||c->IsDie()){
            if(QuestTransitionBodyUnavailableCanWait(m_questMode,m_questGateTransition,m_questGateArrived,now,m_questGateDeadline)){
                if(m_reason!="Auto Quest: loading destination map"){
                    m_reason="Auto Quest: loading destination map";TraceQuest("transition_body_wait");}
                return true;
            }
            if(m_questMode&&m_questGateTransition&&!m_questGateArrived){
                Stop("Auto Quest: map gate transition timed out");return true;}
            Stop("Stopped: character died");return true;
        }
        if(!(m_map==client->GetActiveMapID())){
            const SNATIVEID arrived=client->GetActiveMapID().getBaseMapID();
            if(QuestMapTransitionAllowed(m_questMode,m_questTravel,arrived.dwID,m_questTravelMap.dwID)){
                m_map=client->GetActiveMapID();m_anchor=c->GetPosition();m_hasAnchor=true;m_target=STARGETID();m_blocked.clear();
                m_moveStarted=0;m_nextDecision=now+2;ClearQuestTravel();m_questIndexedMaps.erase(arrived.dwID);
                IndexQuestLevel(arrived.dwID,client->GetActiveMap());m_questGateArrived=true;m_reason="Auto Quest: destination map loaded";TraceQuest("map_arrived");
            }else {Stop("Stopped: unexpected map change");m_hasAnchor=false;return true;}
        }
        // Legacy input locks cannot turn a world/UI click into a Stop command.
        if(manual)UserAction();
        GLMacroManager::GetInstance().ReSetState(MACRO::EMMACRO_STATE_LOCK_USERINPUT);
        if(m_questMode&&m_questGateTransition){
            if(!m_questGateArrived){
                if(QuestGateRequestTimedOut(m_questGateTransition,m_questGateArrived,now,m_questGateDeadline)){
                    const DWORD current=client->GetActiveMapID().getBaseMapID().dwID;
                    m_questGateGraph[current].erase(m_questTravelMap.dwID);
                    ClearQuestGateTransition();ClearQuestTravel();
                    m_reason="Auto Quest: gate denied; searching another route";
                }
                return true;
            }
            if(QuestNativeActiveRestores(m_questGateTransition,m_questGateArrived,active)){
                m_session.owned=true;m_session.state=RUNNING;m_session.requestedAt=0;
                ClearQuestGateTransition();m_reason="Auto Quest: continuing after map change";TraceQuest("resume_active");}
            else if(active)return true;
            else if(QuestMacroResumeNeeded(m_questGateTransition,m_questGateArrived,active)){const SMAPNODE* node=client->FindMapNode(client->GetActiveMapID().getBaseMapID());
                if(!MacroActivationAllowed(true,GLUseFeatures::GetInstance().IsUsingMacro()!=FALSE,node!=NULL,node&&node->IsMacroUsable())){
                    Stop("Auto Quest: native macro unavailable on destination map");return true;}
                if(now>=m_questResumeNextRequest){
                    if(!c->ReqMacroModeOnoff(true)){Stop("Auto Quest: cannot resume native macro after map change");return true;}
                    m_session.state=WAITING_SERVER;m_session.requestedAt=now;m_questResumeNextRequest=now+5;
                    m_reason="Auto Quest: restoring server macro permission";TraceQuest("resume_request");
                }
                if(m_session.TimedOut(now)){Stop("Auto Quest: server permission resume timed out");}
                return true;
            }
        }
        if(m_session.TimedOut(now)){Stop("Paused: server permission timeout");return true;}
        if(m_session.state!=RUNNING)return true;
        if(!active){Stop("Paused: native macro permission not activated");return true;}
        config.Sanitize();
        const bool playerBusy=m_userPriority.ShouldWait(now,c->GetAction()!=GLAT_IDLE||!c->IsEmptyReservationAction()||c->PathIsActive());
        const ScheduleHold hold=SchedulingHold(elapsed,holditem::HaveHoldItem(),c->ValidWindowOpen()||c->IsProducting(),playerBusy,Area(c->GetPosition()));
        if(hold==SCHEDULE_FRAME||hold==SCHEDULE_INTERFACE){
            DelaySchedule(now);m_reason=hold==SCHEDULE_FRAME?"Waiting: frame timing recovered automatically":"Waiting: player inventory / interface action";return true;
        }
        // Restoration can continue during manual combat/movement or outside the
        // hunt area; native item/cooldown/map guards remain authoritative.
        if(Restore(now)){DelaySchedule(now);return true;}
        if(hold==SCHEDULE_PLAYER||hold==SCHEDULE_AREA){
            DelaySchedule(now);m_reason=hold==SCHEDULE_PLAYER?"Waiting: player action; resumes automatically":"Waiting: return inside hunt area";return true;
        }
        m_userPriority.Clear();
        if(m_moveStarted>0&&c->PathIsActive()&&!Waypoints(c->GetMoveWaypoints())){
            DropTarget(true);m_reason="Retrying: bot route exceeded hunt area";m_nextDecision=now+1;return true;
        }
        if(m_moveStarted>0&&c->GetAction()==GLAT_MOVE){
            if(Distance2(ToPoint(c->GetPosition()),ToPoint(m_movePosition))>=4){m_moveProgress=now;m_movePosition=c->GetPosition();}
            if(now-m_moveProgress>=6||(!m_questMode&&now-m_moveStarted>=20)){DropTarget(true);m_reason="Retrying: blocked movement";m_nextDecision=now+1;return true;}
        }else m_moveStarted=0;
        if(!m_target.ISNULL()){
            GLCrowClient* mob=NULL;
            if(!ValidMob(m_target,mob)){
                if(mob&&mob->IsDie())++m_kills;DropTarget(false);
            }else{
                m_target.vPos=mob->GetPosition();
                const DWORD hp=mob->GetHp().dwNow;
                if(hp<m_lastHp||Distance2(ToPoint(c->GetPosition()),ToPoint(m_lastPosition))>=4){m_progressAt=now;m_lastPosition=c->GetPosition();}
                m_lastHp=hp;
                if(now-m_progressAt>=6||now-m_targetAt>=60){DropTarget(true);m_reason="Skipping stalled / timed-out target";}
            }
        }
        if(now<m_nextDecision)return true;m_nextDecision=now+0.25;
        if(m_questMode){
            AdvanceQuestWorldIndex(now);
            GLQUESTPROG* progress=QuestProgress();
            if(!progress){
                if(SelectActiveQuest(false)){DropTarget(false);m_blocked.clear();m_reason="Auto Quest: continuing with next accepted quest";}
                else return QuestStartAction(now);
                progress=QuestProgress();if(!progress)return QuestStartAction(now);
            }
            const DWORD oldStep=m_questStep;
            if(!RefreshQuestPlan()){const std::string failure=m_reason;Stop(failure.c_str());return true;}
            if(oldStep!=m_questStep){DropTarget(false);m_blocked.clear();m_reason="Auto Quest: next objective";}
            if(m_questNeedIndex)return true;
            if(progress->CheckCOMPLETE()){
                if(m_questCompletionId!=m_questId){m_questCompletionId=m_questId;m_questCompletionAttempts=0;}
                if(now>=m_questNextRequest){
                    if(m_questCompletionAttempts>=3){Stop("Auto Quest stopped: server did not confirm quest reward; check inventory and quest state");return true;}
                    if(SUCCEEDED(c->ReqQuestComplete(m_questId))){m_questCompleted.insert(m_questId);++m_questCompletionAttempts;m_questNextRequest=now+3;++m_requests;m_reason="Auto Quest: submitting completed objective";}
                    else {Stop("Auto Quest: completion request rejected");}
                }
                return true;
            }
        }
        for(auto it=m_blocked.begin();it!=m_blocked.end();)if(it->second<=now)it=m_blocked.erase(it);else ++it;
        for(auto it=m_buffRetry.begin();it!=m_buffRetry.end();)if(it->second+10<=now)it=m_buffRetry.erase(it);else ++it;
        if(c->GetAction()!=GLAT_IDLE||c->IsExistReservationAction(REACT_SKILL))return true;
        if(Buffs(now))return true;
        if(m_questMode&&m_questTravel)return QuestGateAction(now);
        if(m_questMode&&m_questSpecies.empty()&&m_questNpc!=UINT_MAX)return QuestNpcAction(now);
        if(m_questMode&&m_questSpecies.empty()&&m_questNpc==UINT_MAX&&m_questReach)return QuestReachAction();
        if(!config.trays[0]&&!config.normalAttack){m_reason="Waiting: no attack tray selected";return true;}
        if(m_target.ISNULL()&&!PickTarget(now)){
            if(m_questMode){
                if(!m_questSpecies.empty()&&MoveToQuestSpawn())m_reason="Auto Quest: moving to quest monsters";
                else if(m_questNpc!=UINT_MAX)QuestNpcAction(now);
                else m_reason="Auto Quest: waiting for quest monster";
            }else if(config.returnHome&&Distance2(ToPoint(c->GetPosition()),ToPoint(m_anchor))>100){
                if(Move(m_anchor))m_reason="Returning to start point";else m_reason="Waiting: home route blocked";
            }else m_reason="Waiting: no eligible monster in area";
            return true;
        }
        GLCrowClient* mob=NULL;if(!ValidMob(m_target,mob))return true;
        c->SetSelectID(m_target);
        const int slots=4*EMSKILLQUICKTAB_SLOTSIZE;
        for(int n=0;n<slots;++n){const int slot=(m_nextSlot+n)%slots;
            if(!TraySlotEnabled(config.trays[0],slot,EMSKILLQUICKTAB_SLOTSIZE))continue;
            const SNATIVEID id=c->GetSkillIDQSlot(static_cast<WORD>(slot));PGLSKILL skill=GLSkillMan::GetInstance().GetData(id);
            if(!skill||skill->m_sBASIC.emIMPACT_SIDE!=EMIMPACT_SIDE_ENEMY||!skill->IsHarm())continue;
            if(UnsafeSkill(skill))continue;
            if(c->SkillCheck(id,m_target,1,false,false,false)!=EMSKILL_OK)continue;
            if(c->SkillActive(id,static_cast<WORD>(slot),true)){MarkSkill(slot,id,0,now);m_nextSlot=(slot+1)%slots;++m_casts;m_reason="Attacking: skill rotation";return true;}
        }
        const double d=Distance2(ToPoint(c->GetPosition()),ToPoint(mob->GetPosition()));
        const float range=(float)(mob->GetBodyRadius()+c->GETBODYRADIUS()+c->GETATTACKRANGE()+2)+(float)c->GETSUM_RANGE_PSY_LONG();
        if(config.normalAttack&&std::sqrt(d)<=range){
            GLREACTION_MOB reaction;reaction.SetTARID(m_target);reaction.SetPOS(m_target.vPos);reaction.SetNONTRACE(true);reaction.SETPRINTFAILED(false);
            c->MobReaction(reaction);m_reason="Attacking: normal attack";return true;
        }
        if(!Move(mob->GetPosition())){DropTarget(true);m_reason="Skipping: route outside area / unreachable";}
        else m_reason=m_questMode?"Auto Quest: approaching quest monster":"Approaching: bounded route";
        return true;
    }
};
}
