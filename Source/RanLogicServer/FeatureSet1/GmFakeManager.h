#pragma once
// Field AI: isolated persistent Farm accounts and temporary native-combat PvP actors.
#include "../FieldServer/GLGaeaServer.h"
#include "../../RanLogic/FeatureSet1/GmFakeProtocol.h"
#include "../../RanLogic/Msg/GLContrlPcMsg.h"
#include "../../SigmaCore/String/StringFormat.h"
#include "../../SigmaCore/String/StringUtil.h"
#include "../../SigmaCore/Log/LogMan.h"
#include "GmFakeCommandGate.h"
#include "GmFakeNames.h"
#include "GmFakeLoadout.h"
#include "GmFarmAccounts.h"
#include "GmFarmPotion.h"
#include "FarmPotionSchedule.h"
#include "GmFarmInventory.h"
#include "../Crow/GLCrow.h"
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>
#include <atomic>

namespace gsfake {
inline bool ReservedIdentity(DWORD id) { return id>=0xF1000000UL && id<=0xF1FFFFFFUL; }

class Manager {
    enum BrainMode { ReadyMode=0,ChaseMode,AttackMode,SkillMode,EvadeMode,RetreatMode,HomeMode };
    struct Brain {
        float age,pathAt,attackAt,skillAt,evadeAt,retreatAt,modeUntil,traceAt,stuck,lastHit;
        D3DXVECTOR3 goal,previous;
        unsigned learned,pathFailures,cycle;
        int hpBefore;
        BrainMode mode;
        bool hasGoal;
        const char* skillStatus;
        Brain():age(0),pathAt(0),attackAt(0),skillAt(0),evadeAt(3),retreatAt(0),modeUntil(0),traceAt(0),
            stuck(0),lastHit(-100),goal(0,0,0),previous(0,0,0),learned(0),pathFailures(0),cycle(0),
            hpBefore(-1),mode(ReadyMode),hasGoal(false),skillStatus("not_attempted"){}
    };
    struct Actor {
        DWORD id,owner,ownerDb,ownerSlot,target,kills,deaths;
        SNATIVEID map;
        WORD state,resume,deathResume,profile,behavior;
        EMCROW targetCrow;
        gsaifarm::Lease lease;
        std::shared_ptr<SCHARDATA2> retiredData;
        float saveAt;bool saving,finalizing,recovering,removeRequested,finalSaveQueued;
        D3DXVECTOR3 home;
        float think,deadAge;
        unsigned long long potionDue,potionLogDue;
        bool wasAlive;
        Brain ai;
        Actor():id(0),owner(0),ownerDb(0),ownerSlot(GAEAID_NULL),target(0),kills(0),deaths(0),
            map(false),state(Idle),resume(Idle),deathResume(Idle),profile(LegacyProfile),behavior(Combat),
            targetCrow(CROW_PC),saveAt(0),saving(false),finalizing(false),recovering(false),removeRequested(false),finalSaveQueued(false),home(0,0,0),think(0),deadAge(0),potionDue(0),potionLogDue(0),wasAlive(true){}
    };
    GLGaeaServer* m_server;
    std::vector<Actor> m_actors;
    DWORD m_next;
    std::atomic<unsigned long long> m_potionLogDue;
    struct PendingFarm { gsaifarm::OwnerBinding owner;DWORD ticket;bool canceled; PendingFarm():ticket(0),canceled(false){} };
    std::vector<PendingFarm> m_pendingFarm;
    std::vector<gsaifarm::Completion> m_failedFarmSaves;
    struct FarmNotice { gsaifarm::OwnerBinding owner;WORD result;const char* reason;ULONGLONG until; };
    std::vector<FarmNotice> m_farmNotices;
    CommandGate m_gate;
    static CommandOwner Key(GLChar* p) { CommandOwner k={p->GetGaeaID(),p->CharDbNum(),p->ClientSlot()}; return k; }
    bool OrdinaryMap(GLLandMan* land,WORD profile=LegacyProfile) const {
        if(profile==PvpProfile)return land && m_server->FindMapNode(land->GetBaseMapID()) && !land->IsInstantMap() && !land->GetScriptInstance();
        if(!land || land->IsInstantMap() || land->GetScriptInstance() ||
           (land->GetFactionManager() && land->GetFactionManager()->getNFaction()!=0))return false;
        const SMAPNODE* map=m_server->FindMapNode(land->GetBaseMapID());
        if(!map || map->IsCaptureTheField() || land->m_bGuidBattleMap || land->m_bClubDeathMatchMap)return false;
        // Market 22/0 is also an event entry hall. Idle/wander actors are safe here;
        // actual battle maps stay excluded and combat still explicitly rejects 22/0.
        if(land->GetBaseMapID()==SNATIVEID(22,0))return true;
        return !land->m_bGuidBattleMapHall && !land->m_bClubDeathMatchMapHall;
    }
    bool OwnerAlive(const CommandOwner& key) const {
        GLChar* p=m_server->GetChar(key.gaea);
        return p && !p->IsGsFake() && p->CharDbNum()==key.character && p->ClientSlot()==key.slot && p->UserLevel()>=USER_GM3;
    }
    bool OwnerAlive(const Actor& actor) const {
        CommandOwner key={actor.owner,actor.ownerDb,actor.ownerSlot};
        GLChar* p=m_server->GetChar(actor.owner);
        return OwnerAlive(key) && p->GetCurrentMap().getGaeaMapID()==actor.map;
    }
    static bool Belongs(const Actor& actor,GLChar* owner) {
        return actor.owner==owner->GetGaeaID() && actor.ownerDb==owner->CharDbNum() &&
            actor.ownerSlot==owner->ClientSlot() && actor.map==owner->GetCurrentMap().getGaeaMapID();
    }
    GLChar* Resolve(const Actor& actor) const {
        GLChar* p=m_server->GetChar(actor.id);
        return p && p->IsGsFake() && p->GsFakeOwner()==actor.owner ? p : NULL;
    }
    void DetachActor(const Actor& actor) {
        GLChar* p=Resolve(actor);
        if(p) {
            p->GsFakeStop();
            p->GsSetPersistentFarm(false);
            GLMSG::SNETDROP_OUT msg;msg.RESET_CROW();msg.ADD_CROW(STARID(CROW_PC,actor.id));
            p->SendMsgViewAround(&msg);
            m_server->DropOutPC(p);
        }
        for(auto& otherActor:m_actors)if(otherActor.target==actor.id) {
            otherActor.target=0;
            GLChar* other=Resolve(otherActor);if(other)other->GsFakeStop();
        }
    }
    bool QueueRetiredFarmSave(Actor& actor,bool shutdown=false) {
        if(!actor.retiredData || !actor.lease.Valid() || (actor.saving && !shutdown))return false;
        if(!gsaifarm::Save(*m_server,actor.lease,*actor.retiredData,true,actor.id))return false;
        actor.saving=true;actor.finalSaveQueued=true;return true;
    }
    void Remove(size_t index,bool force=false) {
        if(index>=m_actors.size())return;
        Actor& active=m_actors[index];
        if(active.profile==FarmProfile && active.lease.Valid() && !force) {
            if(active.removeRequested)return;
            GLChar* farmer=Resolve(active);
            if(!farmer)return; // Missing live state cannot authorize lease release.
            farmer->GsFakeStop();
            farmer->m_sStartMapID=farmer->GetCurrentMap().getBaseMapID();
            farmer->m_vStartPos=farmer->GetPosition();
            active.retiredData.reset(new SCHARDATA2);
            active.retiredData->Assign(farmer->GetCharData2());
            active.removeRequested=true;active.state=Paused;
            const bool failed=active.finalizing;
            active.finalizing=true;
            // End all world producers before enqueueing the final immutable snapshot.
            // Keep the lease until the preceding save and this snapshot both succeed.
            DetachActor(active);
            if(!active.saving && !failed && !QueueRetiredFarmSave(active))
                sc::writeLogError("[GS_FARM_DB] event=final_save_not_queued retired_snapshot_retained=1");
            return;
        }
        Actor actor=m_actors[index];
        m_actors.erase(m_actors.begin()+index);
        DetachActor(actor);
    }
    DWORD NextIdentity() {
        // IDs are not reused during this Field run; stale client targets cannot alias a new actor.
        for(DWORD attempt=0;attempt<0x01000000UL;++attempt) {
            if(m_next>0xF1FFFFFFUL)return 0;
            DWORD id=m_next++;
            if(!m_server->GetChar(id) && !m_server->GetCharByDbNum(id) && !m_server->IsValidGaeaID(id))return id;
        }
        return 0;
    }
    bool SpawnOne(GLChar* owner,WORD profile=LegacyProfile,const gsaifarm::Completion* loaded=NULL,DWORD reserved=0) {
        GLLandMan* land=owner->GetLandMan();if(!land)return false;
        const D3DXVECTOR3& origin=owner->GetPosition();
        if(!FinitePosition(origin))return false;
        const DWORD id=reserved?reserved:NextIdentity();if(!id || m_server->GetChar(id))return false;
        char name[CHR_ID_LENGTH+1];_snprintf_s(name,sizeof(name),_TRUNCATE,"GF%08X",id);
        char displayName[11];
        if(!PickDisplayName(id^GetTickCount(),displayName,[this](const char* candidate){
            if(!m_server->GsFakeNameAvailable(candidate))return false;
            for(const auto& actor:m_actors){const GLChar* p=Resolve(actor);if(p && _stricmp(p->GetNickName(),candidate)==0)return false;}
            return true;
        }))return false;
        const SCHARDATA2& source=owner->GetCharData2();
        std::unique_ptr<SCHARDATA2> spawnData(new SCHARDATA2);
        SCHARDATA2& data=*spawnData;
        EMCHARINDEX index=MixedClassIndex(source.m_emClass,id-0xF1000000UL);
        if(profile==FarmProfile) {
            if(!loaded || !loaded->data || !loaded->lease.Valid())return false;
            data.Assign(*loaded->data);index=data.GETCHARINDEX();
            if(LoadoutClass(index)<0)return false;
            data.SetUserLevel(USER_COMMON);
        } else {
            data.SetUserID(0);data.SetUserLevel(USER_COMMON);data.SetName(name);data.m_CharDbNum=id;
            data.m_emTribe=source.m_emTribe;data.m_emClass=CharIndexToClass(index);
            data.m_wSchool=WORD((source.m_wSchool+(profile==PvpProfile?(id&1U):(id%3)))%3);data.m_wSex=source.m_wSex;
            data.m_wHair=0;data.m_wHairColor=0;data.m_wFace=0;
            data.m_sStats=source.m_sStats;data.m_nBright=source.m_nBright<0?-1:0;
            data.m_powerAttack=source.m_powerAttack;data.m_powerDefence=source.m_powerDefence;
            for(int i=0;i<SKILL::EMAPPLY_NSIZE;++i)data.m_powerAttribute[i]=source.m_powerAttribute[i];
            data.m_sHP=source.m_sHP;data.m_sMP=source.m_sMP;data.m_sSP=source.m_sSP;
            data.m_lnMoney=0;data.m_ClubDbNum=0;data.m_dwSkillPoint=0;data.m_wStatsPoint=0;
        }
        data.m_dwServerID=source.m_dwServerID;data.SetNickName(displayName);
        const bool extreme=index==GLCI_EXTREME_M || index==GLCI_EXTREME_W;
        if(profile!=FarmProfile)data.m_wLevel=(std::max)(WORD(1),extreme?GLCONST_CHAR::wMAX_EXTREME_LEVEL:GLCONST_CHAR::wMAX_LEVEL);
        else data.m_wLevel=(std::max)(WORD(1),data.m_wLevel);
        if(profile!=FarmProfile)data.m_PutOnItems[SLOT_VEHICLE]=SITEMCUSTOM(NATIVEID_NULL());
        if(profile==FarmProfile)PreparePersistentLoadout(data,index,owner->IsUseArmSub(),id);
        else EquipCombatLoadout(data,index,owner->IsUseArmSub(),id);
        const float angle=float(id%32)*0.19634954f;
        D3DXVECTOR3 pos=origin+D3DXVECTOR3(std::cos(angle)*40.f,0,std::sin(angle)*40.f);
        data.m_sStartMapID=land->GetBaseMapID();data.m_sSaveMapID=land->GetBaseMapID();
        data.m_vStartPos=pos;data.m_vSavePos=pos;
        GLChar* fake=m_server->NEW_CHAR(owner->GetCountry());if(!fake)return false;
        fake->GsMarkFake(owner->GetGaeaID(),profile);fake->SetUseArmSub(owner->IsUseArmSub());
        if(profile==FarmProfile)fake->GsSetPersistentFarm(true);
        if(FAILED(fake->CreateChar(land,pos,&data,FALSE))){m_server->RELEASE_CHAR(fake);return false;}
        if(profile==FarmProfile && !gsaifarm::EnableFullFarmInventory(fake)){m_server->RELEASE_CHAR(fake);return false;}
        if(profile==FarmProfile)gsaifarm::EnsureFarmPotion(fake);
        if(profile==FarmProfile && loaded && loaded->potionLoaded) {
            const gsaifarm::PotionGrant& grant=loaded->potion;
            sc::MGUID potionGuid;
            bool valid=!grant.found;
            if(grant.found && grant.itemUuid.size()==36) {
                std::vector<char> text(grant.itemUuid.begin(),grant.itemUuid.end());
                text.push_back('\0');
                valid=sc::string::stringToUUID(text.data(),potionGuid)==sc::string::UUID_SUCCESS;
            }
            if(!valid || !fake->GsSetFarmPotionGrant(grant.found,potionGuid,grant.issuedUtc,grant.expiresUtc))
                sc::writeLogError(sc::string::format("[GS_FARM_DB] event=potion_grant_invalid cha=%1%",fake->CharDbNum()));
        }
        const unsigned learned=fake->GsFakeSeedSkills(owner);
        fake->SetGaeaID(id);fake->SetMoveDelay(0);fake->ReSetActState(EM_ACT_WAITING);
        fake->SetActState(EM_GETVA_AFTER);fake->TurnAction(GLAT_IDLE);
        if(!m_server->DropPC(land,pos,fake)){m_server->RELEASE_CHAR(fake);return false;}
        if(!land->DropChar(fake)){m_server->DropOutPC(fake);return false;}
        fake->m_sHP.nNow=fake->m_sHP.nMax;fake->m_sMP.nNow=fake->m_sMP.nMax;fake->m_sSP.nNow=fake->m_sSP.nMax;
        if(fake->m_sHP.nMax<=0){m_server->DropOutPC(fake);return false;}
        Actor actor;actor.id=id;actor.owner=owner->GetGaeaID();actor.ownerDb=owner->CharDbNum();actor.ownerSlot=owner->ClientSlot();
        actor.map=land->GetGaeaMapID();actor.home=fake->GetPosition();actor.profile=profile;
        actor.behavior=profile==FarmProfile?Farm:profile==PvpProfile?AttackEnemy:Combat;
        if(profile==FarmProfile && fake->GsFakeCombatAllowed()) {
            actor.state=Fighting;actor.resume=Fighting;actor.deathResume=Fighting;
            fake->GsFakeSetRunning(true);
        }
        if(loaded)actor.lease=loaded->lease;
        actor.think=0.015f*float(id%16);actor.ai.learned=learned;actor.ai.previous=fake->GetPosition();actor.ai.hpBefore=fake->m_sHP.nNow;
        m_actors.push_back(actor);Actor& stored=m_actors.back();
        if(profile==FarmProfile && !QueueFarmSave(stored,fake,false)){stored.state=Paused;stored.finalizing=true;return true;}
        Trace(stored,fake,"spawn","native_mixed_class",NULL);
        if(profile==FarmProfile) {
            char detailBuf[160];
            _snprintf_s(detailBuf, sizeof(detailBuf), _TRUNCATE, "%s ChaNum=%lu actor=%lu owner=%lu",
                gsthaiaudit::txt::LBL_AI_SPAWN(), static_cast<unsigned long>(fake->CharDbNum()),
                static_cast<unsigned long>(stored.id), static_cast<unsigned long>(stored.ownerDb));
            gsthaiaudit::Record(m_server, gsthaiaudit::txt::CAT_AIFARM(), fake->CharDbNum(), fake->GetNickName(),
                fake->GetCurrentMap().getBaseMapID(), detailBuf);
        }
        fake->UpdateViewAround();return true;
    }
    bool QueueFarmSave(Actor& actor,GLChar* p,bool final,bool shutdown=false) {
        if(!p || !actor.lease.Valid() || (actor.saving && !shutdown) || !FinitePosition(p->GetPosition()))return false;
        p->m_sStartMapID=p->GetCurrentMap().getBaseMapID();p->m_vStartPos=p->GetPosition();
        if(!gsaifarm::Save(*m_server,actor.lease,p->GetCharData2(),final,actor.id))return false;
        actor.saving=true;actor.finalSaveQueued=final;actor.saveAt=actor.ai.age+60.f+float(actor.id%15);
        for(int slot=0;slot<SLOT_TSIZE;++slot) {
            SITEMCUSTOM& item=p->m_PutOnItems[slot];
            if(item.GetNativeID()!=NATIVEID_NULL() && (item.GetDbState()==db::DB_INSERT || item.GetDbState()==db::DB_NONE))item.SetDbState(db::DB_UPDATE,true);
        }
        return true;
    }
    static gsaifarm::OwnerBinding FarmOwner(GLChar* owner) {
        gsaifarm::OwnerBinding binding;binding.gaea=owner->GetGaeaID();binding.character=owner->CharDbNum();
        binding.user=owner->GetUserID();binding.slot=owner->ClientSlot();binding.map=owner->GetCurrentMap().getGaeaMapID();return binding;
    }
    bool QueueFarm(GLChar* owner) {
        const DWORD ticket=NextIdentity();if(!ticket)return false;
        const EMCHARINDEX index=MixedClassIndex(owner->m_emClass,ticket-0xF1000000UL);
        PendingFarm pending;pending.owner=FarmOwner(owner);pending.ticket=ticket;
        if(!gsaifarm::RequestLoad(*m_server,pending.owner,ticket,CharIndexToClass(index),owner->m_wSex))return false;
        m_pendingFarm.push_back(pending);return true;
    }
    void FarmStatus(const gsaifarm::OwnerBinding& owner,WORD result,const char* reason) {
        auto found=std::find_if(m_farmNotices.begin(),m_farmNotices.end(),[&](const FarmNotice& row){return row.owner.gaea==owner.gaea && row.owner.character==owner.character && row.owner.slot==owner.slot;});
        FarmNotice notice={owner,result,reason,GetTickCount64()+60000};
        if(found!=m_farmNotices.end())*found=notice;
        else {if(m_farmNotices.size()>=32)m_farmNotices.erase(m_farmNotices.begin());m_farmNotices.push_back(notice);}
    }
    void ForgetFarmStatus(GLChar* owner) {
        m_farmNotices.erase(std::remove_if(m_farmNotices.begin(),m_farmNotices.end(),[&](const FarmNotice& row){return row.owner.character==owner->CharDbNum() && row.owner.gaea==owner->GetGaeaID();}),m_farmNotices.end());
    }
    bool RetryFarm(Actor& actor) {
        if(actor.saving || !actor.finalizing)return false;
        auto found=std::find_if(m_failedFarmSaves.begin(),m_failedFarmSaves.end(),[&](const gsaifarm::Completion& row){return row.lease.character==actor.lease.character && row.lease.token==actor.lease.token && row.data;});
        if(found==m_failedFarmSaves.end() || !gsaifarm::Save(*m_server,actor.lease,*found->data,found->final,actor.id))return false;
        actor.saving=true;actor.finalSaveQueued=found->final;actor.recovering=true;m_failedFarmSaves.erase(found);return true;
    }
    void FarmReply(GLChar* owner,const Request& request,Reply& reply) {
        if(request.profile!=FarmProfile || (request.action!=List && request.action!=Spawn && request.action!=Despawn && request.action!=DespawnAll && request.action!=Resume))return;
        const ULONGLONG now=GetTickCount64();
        for(const auto& row:m_farmNotices)if(row.until>=now && row.owner.gaea==owner->GetGaeaID() && row.owner.character==owner->CharDbNum() && row.owner.slot==owner->ClientSlot()) {
            reply.result=row.result;strncpy_s(reply.message,sizeof(reply.message),row.reason,_TRUNCATE);return;
        }
        for(const auto& pending:m_pendingFarm)if(!pending.canceled && pending.owner.gaea==owner->GetGaeaID() && pending.owner.character==owner->CharDbNum()) {
            reply.result=Busy;strcpy_s(reply.message,"farm_loading");return;
        }
        for(const auto& actor:m_actors)if(Belongs(actor,owner) && actor.profile==FarmProfile && actor.finalizing) {
            reply.result=Busy;strcpy_s(reply.message,"farm_saving");return;
        }
    }
    void PollFarm() {
        gsaifarm::Completion done;unsigned count=0;
        while(count++<128 && gsaifarm::Poll(*m_server,done)) {
            if(done.kind==gsaifarm::Loaded) {
                auto found=std::find_if(m_pendingFarm.begin(),m_pendingFarm.end(),[&](const PendingFarm& row){return row.ticket==done.ticket;});
                bool accepted=false;GLChar* owner=NULL;
                if(found!=m_pendingFarm.end()) {
                    owner=m_server->GetChar(found->owner.gaea);
                    accepted=!found->canceled && owner && owner->CharDbNum()==found->owner.character && owner->ClientSlot()==found->owner.slot &&
                        owner->GetUserID()==found->owner.user && owner->UserLevel()>=USER_GM3 && owner->GetCurrentMap().getGaeaMapID()==found->owner.map;
                    m_pendingFarm.erase(found);
                }
                if(done.result==gsaifarm::DbOK && done.lease.Valid()) {
                    if(!accepted || !SpawnOne(owner,FarmProfile,&done,done.ticket)) {
                        gsaifarm::Release(*m_server,done.lease);
                        if(accepted)FarmStatus(done.owner,Failed,"farm_spawn_failed");
                    }
                } else if(accepted)FarmStatus(done.owner,Disabled,done.result==gsaifarm::NoAccount?"farm_no_account":"farm_database_error");
            } else if(done.kind==gsaifarm::Saved) {
                for(size_t i=0;i<m_actors.size();++i)if(m_actors[i].lease.character==done.lease.character && m_actors[i].lease.token==done.lease.token) {
                    Actor& actor=m_actors[i];actor.saving=false;actor.finalSaveQueued=false;
                    if(done.result!=gsaifarm::DbOK) {
                        if(actor.state!=Paused)actor.resume=actor.state;
                        actor.state=Paused;actor.finalizing=true;actor.recovering=false;GLChar* p=Resolve(actor);if(p)p->GsFakeStop();
                        GLChar* owner=m_server->GetChar(actor.owner);if(owner && Belongs(actor,owner))FarmStatus(FarmOwner(owner),Disabled,"farm_database_error");
                        if(done.data && m_failedFarmSaves.size()<FIELD_LIMIT)m_failedFarmSaves.push_back(done);
                        {
                            char detailBuf[160];
                            _snprintf_s(detailBuf, sizeof(detailBuf), _TRUNCATE, "%s ChaNum=%lu result=%d",
                                gsthaiaudit::txt::LBL_AI_SAVE_ERR(), static_cast<unsigned long>(done.lease.character), done.result);
                            gsthaiaudit::Record(m_server, gsthaiaudit::txt::CAT_AIFARM(), done.lease.character, "",
                                actor.map, detailBuf);
                        }
                    } else if(done.final) {
                        char detailBuf[160];
                        _snprintf_s(detailBuf, sizeof(detailBuf), _TRUNCATE, "%s ChaNum=%lu",
                            gsthaiaudit::txt::LBL_AI_DESPAWN(), static_cast<unsigned long>(done.lease.character));
                        gsthaiaudit::Record(m_server, gsthaiaudit::txt::CAT_AIFARM(), done.lease.character, "",
                            actor.map, detailBuf);
                        Remove(i,true);
                    }
                    else if(actor.removeRequested) {
                        actor.recovering=false;
                        if(!QueueRetiredFarmSave(actor))
                            sc::writeLogError("[GS_FARM_DB] event=deferred_final_not_queued actor_retained=1");
                    } else if(actor.recovering) {
                        actor.recovering=false;actor.finalizing=false;actor.state=actor.resume;
                        actor.saveAt=0;
                        GLChar* owner=m_server->GetChar(actor.owner);if(owner && Belongs(actor,owner))ForgetFarmStatus(owner);
                    }
                    break;
                }
            }
        }
    }
    void Rows(GLChar* owner,Reply& reply,const Request& request) const {
        reply.count=0;
        const WORD profile=request.profile;
        const DWORD offset=request.version==VERSION && request.action==List?request.actor:0;
        DWORD matched=0;
        for(size_t i=0;i<m_actors.size() && reply.count<MAX_ACTORS;++i) {
            const Actor& actor=m_actors[i]; if(!Belongs(actor,owner) || actor.profile!=profile)continue;
            GLChar* p=Resolve(actor); if(!p && !actor.retiredData)continue;
            if(matched++<offset)continue;
            Row& row=reply.rows[reply.count++]; row.actor=actor.id;
            strncpy_s(row.name,sizeof(row.name),p?p->GetNickName():actor.retiredData->GetNickName(),_TRUNCATE);
            row.map=actor.map; row.level=(std::max)(WORD(1),p?p->m_wLevel:actor.retiredData->m_wLevel); row.state=actor.state;
            const auto& hp=p?p->m_sHP:actor.retiredData->m_sHP;
            row.maxHp=DWORD((std::max)(1,hp.nMax));
            row.hp=DWORD((std::max)(0,(std::min)(hp.nNow,int(row.maxHp))));
            row.kills=actor.kills;row.deaths=actor.deaths;
            const D3DXVECTOR3& pos=p?p->GetPosition():actor.retiredData->m_vStartPos;row.x=pos.x;row.y=pos.y;row.z=pos.z;
        }
    }
    static bool FinitePosition(const D3DXVECTOR3& value) {
        return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
    }
    static float DistanceSq(const D3DXVECTOR3& left,const D3DXVECTOR3& right) {
        const D3DXVECTOR3 delta=left-right;return D3DXVec3LengthSq(&delta);
    }
    Actor* FindActor(DWORD id) {
        for(size_t i=0;i<m_actors.size();++i)if(m_actors[i].id==id)return &m_actors[i];
        return NULL;
    }
    void Trace(Actor& actor,GLChar* p,const char* action,const char* reason,ServerActor* target) {
        if(actor.ai.age<actor.ai.traceAt)return;
        actor.ai.traceAt=actor.ai.age+3.f;
        GLLandMan* land=p->GetLandMan();
        const SNATIVEID map=p->GetCurrentMap().getBaseMapID();
        const float distance=target ? std::sqrt((std::max)(0.f,DistanceSq(p->GetPosition(),target->GetPosition()))) : -1.f;
        const SNATIVEID active=p->GETACTIVESKILL();
        const auto* learned=p->GETLEARNED_SKILL(active);
        const auto* skill=learned?GLSkillMan::GetInstance().GetData(active):NULL;
        const DWORD required=skill && learned->wLevel<SKILL::MAX_LEVEL?skill->m_sLEARN.sLVL_STEP[learned->wLevel].dwLEVEL:0;
        sc::writeLogInfo(sc::string::format(
            "[GS_FAKE_AI] rule=own_fake_sparring owner=%1% actor=%2% action=%3% reason=%4% target=%5% distance=%6% hp=%7% maxhp=%8% mode=%9% skills=%10% skill_status=%11% pkzone=%12% pkmap=%13% freepk=%14% globalpk=%15% map=%16%/%17% last_skill=%18%/%19% required_level=%20%",
            actor.ownerDb,actor.id,action,reason?reason:"unspecified",target?target->GetGaeaID():0,distance,
            p->m_sHP.nNow,p->m_sHP.nMax,unsigned(actor.ai.mode),actor.ai.learned,actor.ai.skillStatus,
            land?land->IsPKZone():false,land?land->IsPKMap():false,land?land->IsFreePK():false,
            GLCONST_CHAR::bPK_MODE,map.Mid(),map.Sid(),active.Mid(),active.Sid(),required));
    }
    bool PairTarget(const Actor& actor,GLChar* p,Actor* candidate,GLChar*& target) {
        target=NULL;
        if(!candidate || candidate->id==actor.id || candidate->owner!=actor.owner ||
           candidate->ownerDb!=actor.ownerDb || candidate->ownerSlot!=actor.ownerSlot || candidate->map!=actor.map ||
           candidate->state==Paused || candidate->state==Dead)return false;
        GLChar* other=Resolve(*candidate);
        if(!other || other->m_sHP.nNow<=0 || other->IsActState(EM_ACT_DIE) ||
           !FinitePosition(other->GetPosition()) || !p->GsFakeMayInteract(other))return false;
        if(DistanceSq(p->GetPosition(),other->GetPosition())>900.f*900.f)return false;
        target=other;return true;
    }
    GLChar* SelectSparringTarget(Actor& actor,GLChar* p) {
        GLChar* other=NULL;
        const DWORD attacker=p->GsFakeLastAttacker();
        // Recent attacker takes priority, but only a living unpaused actor of this GM.
        if(actor.ai.age-actor.ai.lastHit<3.f && PairTarget(actor,p,FindActor(attacker),other) &&
           p->IsReActionable(other,EMIMPACT_SIDE_ENEMY)!=EMREACTIONABLE_FALSE)return other;
        if(PairTarget(actor,p,FindActor(actor.target),other) &&
           p->IsReActionable(other,EMIMPACT_SIDE_ENEMY)!=EMREACTIONABLE_FALSE)return other;
        GLChar* best=NULL;GLChar* rejected=NULL;float bestDistance=900.f*900.f,rejectedDistance=bestDistance;
        for(size_t i=0;i<m_actors.size();++i) {
            if(!PairTarget(actor,p,&m_actors[i],other))continue;
            const float distance=DistanceSq(p->GetPosition(),other->GetPosition());
            if(p->IsReActionable(other,EMIMPACT_SIDE_ENEMY)!=EMREACTIONABLE_FALSE) {
                if(distance<bestDistance){best=other;bestDistance=distance;}
            } else if(distance<rejectedDistance){rejected=other;rejectedDistance=distance;}
        }
        if(!best && rejected)Trace(actor,p,"target_rejected","native_reaction",rejected);
        return best;
    }
    ServerActor* SelectTarget(Actor& actor,GLChar* p) {
        if(actor.profile==LegacyProfile)return SelectSparringTarget(actor,p);
        const auto allowed=[&](ServerActor* target) {
            if(!target || !target->IsValidBody() || !target->GetNowHP() || !FinitePosition(target->GetPosition()) || !p->GsFakeMayInteract(target))return false;
            const bool tower=p->GsFakeIsTowerTarget(target);
            if(actor.profile==FarmProfile && (target->GetCrow()!=CROW_MOB || tower))return false;
            if(actor.behavior==AttackTower && !tower)return false;
            if(actor.profile==PvpProfile && actor.behavior!=AttackTower && target->GetCrow()!=CROW_PC)return false;
            return p->IsReActionable(target,EMIMPACT_SIDE_ENEMY)==EMREACTIONABLE_TRUE;
        };
        ServerActor* current=p->GsFakeResolveTarget(actor.targetCrow,actor.target);
        if(allowed(current) && DistanceSq(p->GetPosition(),current->GetPosition())<900.f*900.f &&
           DistanceSq(actor.home,current->GetPosition())<520.f*520.f)return current;
        GLLandMan* land=p->GetLandMan();LANDQUADTREE* tree=land?land->GetLandTree():NULL;
        if(!tree || !tree->GetRootNode())return NULL;
        if(actor.profile==FarmProfile) {
            // Reuse the same native nearest-monster search exposed by the player bot system.
            const DWORD id=p->GetNearestEnemy();ServerActor* nearest=p->GsFakeResolveTarget(CROW_MOB,id);
            if(allowed(nearest) && DistanceSq(p->GetPosition(),nearest->GetPosition())<900.f*900.f &&
               DistanceSq(actor.home,nearest->GetPosition())<520.f*520.f)return nearest;
        }
        const D3DXVECTOR3 pos=p->GetPosition();BOUDRECT box(int(pos.x)+900,int(pos.z)+900,int(pos.x)-900,int(pos.z)-900);
        LANDQUADNODE* nodes=NULL;tree->FindNodes(box,tree->GetRootNode(),&nodes);
        ServerActor* best=NULL;float distance=900.f*900.f;unsigned checked=0,seen=0;
        const auto consider=[&](ServerActor* target){if(allowed(target) && DistanceSq(actor.home,target->GetPosition())<520.f*520.f){const float d=DistanceSq(pos,target->GetPosition());if(d<distance){distance=d;best=target;}}};
        for(auto* node=nodes;node && seen++<128 && checked<512;node=node->pFindNext) {
            if(!node->pData)continue;
            if(actor.profile==PvpProfile && actor.behavior!=AttackTower) {
                for(auto* entry=node->pData->m_PCList.m_pHead;entry && checked++<512;entry=entry->pNext)consider(entry->Data);
            } else {
                for(auto* entry=node->pData->m_CROWList.m_pHead;entry && checked++<512;entry=entry->pNext)consider(entry->Data);
            }
        }
        return best;
    }
    static D3DXVECTOR3 BoundedGoal(const Actor& actor,const D3DXVECTOR3& desired) {
        D3DXVECTOR3 delta=desired-actor.home;delta.y=0;
        const float length=std::sqrt((std::max)(0.f,D3DXVec3LengthSq(&delta)));
        if(length<=560.f)return desired;
        D3DXVECTOR3 result=actor.home+delta*(560.f/length);result.y=desired.y;return result;
    }
    bool MoveGoal(Actor& actor,GLChar* p,const D3DXVECTOR3& desired,const char* reason) {
        if(!FinitePosition(desired) || p->GsFakeCombatBusy())return false;
        if(!p->CheckStateToGo()){Trace(actor,p,"move_rejected","native_movement_state",NULL);return false;}
        const D3DXVECTOR3 goal=BoundedGoal(actor,desired);
        const bool moving=p->GetAction()==GLAT_MOVE;
        if(moving && actor.ai.hasGoal && DistanceSq(goal,actor.ai.goal)<32.f*32.f && actor.ai.stuck<1.25f)return true;
        if(actor.ai.age<actor.ai.pathAt)return moving;
        actor.ai.pathAt=actor.ai.age+0.8f;
        p->GsFakeSetRunning(true);
        const bool requested=p->MoveTo(&goal,false,0);
        // Native GotoLocation can report a valid destination even when A* found
        // no route. A usable path is required before announcing a move.
        if(requested && p->PathIsActive()) {
            p->SendGoingMsg(goal);actor.ai.goal=goal;actor.ai.hasGoal=true;actor.ai.stuck=0;actor.ai.pathFailures=0;
            Trace(actor,p,"move",reason,NULL);return true;
        }
        if(requested){p->GsFakeStop();actor.ai.hasGoal=false;}
        ++actor.ai.pathFailures;
        actor.ai.pathAt=actor.ai.age+(std::min)(2.f,0.8f+0.2f*float(actor.ai.pathFailures));
        Trace(actor,p,"move_rejected","native_navigation",NULL);return false;
    }
    static D3DXVECTOR3 OffsetGoal(GLChar* p,ServerActor* target,float away,float sideways,unsigned seed) {
        D3DXVECTOR3 direction=p->GetPosition()-target->GetPosition();direction.y=0;
        float length=std::sqrt((std::max)(0.f,D3DXVec3LengthSq(&direction)));
        if(length<0.01f){direction=D3DXVECTOR3((seed&1)?1.f:-1.f,0,(seed&2)?1.f:-1.f);length=std::sqrt(2.f);}
        direction=direction*(1.f/length);
        D3DXVECTOR3 side(-direction.z,0,direction.x);if(seed&1)side=side*(-1.f);
        D3DXVECTOR3 result=p->GetPosition()+direction*away+side*sideways;return result;
    }
    void Think(Actor& actor,float dt) {
        GLChar* p=Resolve(actor);if(!p)return;
        actor.ai.age+=dt;
        if(!FinitePosition(p->GetPosition())) {
            p->GsFakeStop();actor.resume=actor.state;actor.state=Paused;
            Trace(actor,p,"paused","invalid_native_position",NULL);return;
        }
        if(actor.finalizing)return;
        if(actor.profile==FarmProfile && !actor.saving && actor.ai.age>=actor.saveAt)QueueFarmSave(actor,p,false);
        const bool alive=p->m_sHP.nNow>0 && !p->IsActState(EM_ACT_DIE);
        if(!alive) {
            if(actor.wasAlive) {
                actor.wasAlive=false;++actor.deaths;actor.deadAge=0;actor.deathResume=actor.state;actor.state=Dead;
                for(size_t j=0;j<m_actors.size();++j)if(m_actors[j].owner==actor.owner && m_actors[j].id==p->GsFakeLastAttacker())++m_actors[j].kills;
                Trace(actor,p,"dead","native_health_zero",NULL);
            }
            actor.deadAge+=dt;
            if(actor.deadAge>=5.f) {
                p->SetAlive(100.f);p->SetMoveDelay(0);p->SetPosition(actor.home);p->SendJumpMsg(actor.home,true,0);
                GLMSG::SNET_ACTION_BRD msg;msg.emCrow=CROW_PC;msg.dwID=actor.id;msg.emAction=GLAT_IDLE;msg.dwFLAG=p->GetActState();
                p->SendMsgViewAround(&msg);p->GsFakeSendVitals();
                actor.wasAlive=true;actor.state=actor.deathResume;actor.target=0;actor.think=0;
                if(actor.profile==FarmProfile && actor.state==Idle && p->GsFakeCombatAllowed())actor.state=Fighting;
                const unsigned learned=actor.ai.learned;actor.ai=Brain();actor.ai.learned=learned;actor.saveAt=actor.ai.age+30.f;
                actor.ai.previous=p->GetPosition();actor.ai.hpBefore=p->m_sHP.nNow;
                p->GsFakeSetRunning(actor.state==Fighting || actor.state==Wandering);
            }
            return;
        }
        const bool hurt=actor.ai.hpBefore>=0 && p->m_sHP.nNow<actor.ai.hpBefore;
        actor.ai.hpBefore=p->m_sHP.nNow;
        if(hurt)actor.ai.lastHit=actor.ai.age;
        if(p->GetAction()==GLAT_MOVE) {
            const float minimum=(std::max)(0.01f,dt*2.f);
            if(DistanceSq(actor.ai.previous,p->GetPosition())<minimum*minimum)actor.ai.stuck+=dt;
            else actor.ai.stuck=0;
        } else actor.ai.stuck=0;
        actor.ai.previous=p->GetPosition();
        if(actor.state==Paused)return;
        // An idle or wandering actor may retaliate against its owner's fake. An
        // explicit GM pause always wins, and a human ID can never pass PairTarget.
        if(hurt && actor.state!=Fighting && p->GsFakeCombatAllowed()) {
            GLChar* attacker=NULL;
            if(PairTarget(actor,p,FindActor(p->GsFakeLastAttacker()),attacker)) {
                actor.state=Fighting;actor.target=attacker->GetGaeaID();actor.think=0;
                p->GsFakeSetRunning(true);Trace(actor,p,"retaliate","own_fake_attacker",attacker);
            } else if(actor.profile==FarmProfile) {
                actor.state=Fighting;actor.target=0;actor.think=0;
                p->GsFakeSetRunning(true);Trace(actor,p,"retaliate","farm_monster_attacker",NULL);
            }
        }
        // Potion checks must not wait for combat/target thinking. Continue to use
        // the native drug handler and its cooldown, map and action restrictions.
        if(actor.profile==FarmProfile) {
            const unsigned long long now=GetTickCount64();
            if(gsaifarm::FarmPotionDue(now,actor.potionDue)) {
                gsaifarm::PotionReport report;
                gsaifarm::TryUseFarmPotion(p,&report,m_server);
                if(report.needed && gsaifarm::FarmPotionShouldLog(now,actor.potionLogDue,m_potionLogDue)) {
                    const SNATIVEID base=p->GetCurrentMap().getBaseMapID();
                    sc::writeLogInfo(sc::string::format(
                        "[GS_FARM_POTION] cha=%1% actor=%2% map=%3%/%4% hp_before=%5% hp_after=%6% hp_max=%7% used=%8% matched=%9% cooling=%10% rejected=%11% denied=%12% last_result=%13%",
                        p->CharDbNum(),actor.id,base.Mid(),base.Sid(),report.hpBefore,report.hpAfter,p->m_sHP.nMax,
                        report.used,report.matched,report.cooling,report.rejected,report.denied,report.lastResult));
                }
            }
        }
        actor.think-=dt;if(actor.think>0)return;actor.think=actor.profile==FarmProfile?0.5f:0.25f;
        if(actor.state==Idle)return;
        // Farm never performs decorative wandering; continue normal monster search.
        if(actor.profile==FarmProfile && actor.state==Wandering)actor.state=Fighting;
        if(actor.state==Wandering) {
            if(p->GsFakeCombatBusy() || (p->GetAction()==GLAT_MOVE && actor.ai.stuck<1.25f))return;
            const float angle=float((actor.id+(++actor.ai.cycle)*97)%6283)*0.001f;
            const D3DXVECTOR3 goal=actor.home+D3DXVECTOR3(std::cos(angle)*120.f,0,std::sin(angle)*120.f);
            MoveGoal(actor,p,goal,"wander");actor.think=2.5f;return;
        }
        if(actor.state!=Fighting)return;
        if(!p->GsFakeCombatAllowed()) {
            p->GsFakeStop();p->GsFakeSetRunning(false);actor.resume=Fighting;actor.state=Paused;
            Trace(actor,p,"paused","map_policy",NULL);return;
        }
        if(actor.profile==FarmProfile && !actor.saving) {
            D3DXVECTOR3 lootGoal;const auto loot=gsaifarm::StepLoot(*m_server,*p,lootGoal,&actor.home,520.f);
            if(loot==gsaifarm::PickedLoot){if(actor.saveAt>actor.ai.age+15.f)actor.saveAt=actor.ai.age+15.f;Trace(actor,p,"loot","native_persistent_inventory",NULL);return;}
            if(loot==gsaifarm::MoveToLoot){MoveGoal(actor,p,lootGoal,"collect_real_drop");return;}
            if(loot==gsaifarm::InventoryFull){p->GsFakeStop();actor.resume=Fighting;actor.state=Paused;
                GLChar* owner=m_server->GetChar(actor.owner);if(owner && Belongs(actor,owner))FarmStatus(FarmOwner(owner),Busy,"farm_inventory_full");
                Trace(actor,p,"paused","farm_inventory_full",NULL);return;}
        }
        ServerActor* target=SelectTarget(actor,p);
        if(!target) {
            actor.target=0;
            if(!p->GsFakeCombatBusy()) {
                if(actor.profile==FarmProfile) {
                    // Wait in place when no valid monster is found; do not roam randomly.
                    if(p->GetAction()==GLAT_MOVE){p->GsFakeStop();actor.ai.hasGoal=false;}
                } else if(DistanceSq(p->GetPosition(),actor.home)>140.f*140.f){actor.ai.mode=HomeMode;MoveGoal(actor,p,actor.home,"no_target_return");}
                else if(p->GetAction()==GLAT_MOVE){p->GsFakeStop();actor.ai.hasGoal=false;}
            }
            Trace(actor,p,"waiting","no_living_owned_target",NULL);return;
        }
        if(actor.target!=target->GetGaeaID()){actor.target=target->GetGaeaID();actor.targetCrow=target->GetCrow();actor.ai.pathAt=0;actor.ai.hasGoal=false;if(actor.profile==FarmProfile)actor.ai.skillAt=0;}
        const float distanceSq=DistanceSq(p->GetPosition(),target->GetPosition());
        if(p->GsFakeCombatBusy())return; // Finish the actual native impact/cast first.
        if(DistanceSq(p->GetPosition(),actor.home)>640.f*640.f) {
            actor.ai.mode=HomeMode;MoveGoal(actor,p,actor.home,"home_leash");return;
        }
        const float hpRate=float(p->m_sHP.nNow)/float((std::max)(1,p->m_sHP.nMax));
        if(actor.profile!=FarmProfile && actor.ai.mode==RetreatMode) {
            if(actor.ai.age<actor.ai.modeUntil && hpRate<0.45f) {
                MoveGoal(actor,p,OffsetGoal(p,target,160.f,35.f,actor.id+actor.ai.cycle),"low_health_retreat");return;
            }
            actor.ai.mode=ChaseMode;actor.ai.retreatAt=actor.ai.age+12.f;actor.ai.pathAt=0;
            Trace(actor,p,"reengage","retreat_window_finished",target);
        }
        if(actor.profile!=FarmProfile && hpRate<=0.25f && actor.ai.age>=actor.ai.retreatAt) {
            actor.ai.mode=RetreatMode;actor.ai.modeUntil=actor.ai.age+3.5f;++actor.ai.cycle;actor.ai.pathAt=0;
            MoveGoal(actor,p,OffsetGoal(p,target,160.f,35.f,actor.id+actor.ai.cycle),"low_health_retreat");return;
        }
        if(actor.profile!=FarmProfile && actor.ai.mode==EvadeMode && actor.ai.age<actor.ai.modeUntil)return;
        if(actor.profile!=FarmProfile && actor.ai.mode==EvadeMode){actor.ai.mode=ChaseMode;actor.ai.pathAt=0;}
        const float rawRange=float(target->GetBodyRadius()+p->GETBODYRADIUS()+p->GETATTACKRANGE()+9+int(p->GETSUM_RANGE_PSY_LONG()));
        const float range=(std::max)(8.f,rawRange*GLCONST_CHAR::fATTACK_RANGE_ADJUST_RATE-8.f);
        // A sidestep changes position only; native hit/collision calculations still
        // decide whether any incoming swing lands. There is no dodge immunity.
        if(actor.profile!=FarmProfile && actor.ai.age>=actor.ai.evadeAt && distanceSq<((std::max)(120.f,range)*((std::max)(120.f,range))) &&
           (actor.ai.age-actor.ai.lastHit<1.5f || target->GetAction()==GLAT_ATTACK || target->GetAction()==GLAT_SKILL)) {
            actor.ai.evadeAt=actor.ai.age+4.5f+float(actor.id%3);actor.ai.mode=EvadeMode;actor.ai.modeUntil=actor.ai.age+0.7f;
            actor.ai.pathAt=0;++actor.ai.cycle;
            if(MoveGoal(actor,p,OffsetGoal(p,target,15.f,55.f,actor.id+actor.ai.cycle),"sidestep"))return;
            actor.ai.mode=ChaseMode;
        }
        if(actor.ai.age>=actor.ai.skillAt) {
            actor.ai.skillAt=actor.ai.age+3.f+0.2f*float(actor.id%3);
            const char* reason="unspecified";const HRESULT result=p->GsFakeTrySkill(target,&reason);
            actor.ai.skillStatus=reason?reason:"unspecified";
            if(result==S_OK){actor.ai.mode=SkillMode;actor.ai.hasGoal=false;Trace(actor,p,"skill_started",reason,target);return;}
            if(FAILED(result))Trace(actor,p,"skill_rejected",reason,target);
        }
        if(distanceSq>range*range) {
            actor.ai.mode=ChaseMode;
            D3DXVECTOR3 direction=p->GetPosition()-target->GetPosition();direction.y=0;
            const float length=std::sqrt((std::max)(0.01f,D3DXVec3LengthSq(&direction)));
            D3DXVECTOR3 goal=target->GetPosition()+direction*((range*0.65f)/length);
            if(actor.profile!=FarmProfile && (actor.ai.stuck>=1.25f || actor.ai.pathFailures>0)) {
                ++actor.ai.cycle;
                goal=OffsetGoal(p,target,10.f,70.f,actor.id+actor.ai.cycle);
            }
            MoveGoal(actor,p,goal,actor.ai.stuck>=1.25f?"chase_repath":"chase");return;
        }
        if(actor.ai.age<actor.ai.attackAt)return;
        actor.ai.attackAt=actor.ai.age+0.25f;
        const char* reason="unspecified";const HRESULT result=p->GsFakeTryAttack(target,&reason);
        if(result==S_OK){actor.ai.mode=AttackMode;actor.ai.hasGoal=false;++actor.ai.cycle;Trace(actor,p,"basic_started",reason,target);}
        else {
            Trace(actor,p,"basic_rejected",reason,target);
            // If native range/collision is stricter than the soft approach band,
            // request one closer path, subject to the same navigation throttle.
            const bool rangeCollision=reason && std::strcmp(reason,"native_attack_range_collision")==0;
            if(FAILED(result) || rangeCollision)MoveGoal(actor,p,target->GetPosition(),"native_attack_repath");
        }
    }
    static void ChangeBehavior(Actor& actor,GLChar* p,WORD action) {
        p->GsFakeStop();actor.target=0;actor.think=0.015f*float(actor.id%16);
        const unsigned learned=actor.ai.learned;actor.ai=Brain();actor.ai.learned=learned;actor.saveAt=0;
        actor.ai.previous=p->GetPosition();actor.ai.hpBefore=p->m_sHP.nNow;
        if(action==Pause){if(actor.state!=Paused)actor.resume=actor.state;actor.state=Paused;}
        else if(action==Resume){if(actor.state==Paused)actor.state=actor.resume;}
        else {actor.state=WORD(action==Wander?Wandering:Fighting);actor.behavior=action==FarmAll?Farm:action==AttackEnemyAll?AttackEnemy:action==AttackTowerAll?AttackTower:action;}
        p->GsFakeSetRunning(actor.state==Fighting || actor.state==Wandering);
    }
    Result FightOwnedActors(GLChar* owner) {
        unsigned owned=0,ready=0,unsafe=0,teams=0;
        Actor* fighters[OWNER_LIMIT]={};
        GLChar* characters[OWNER_LIMIT]={};
        for(auto& actor:m_actors) {
            if(!Belongs(actor,owner))continue;
            ++owned;
            GLChar* p=Resolve(actor);
            if(!p || actor.state==Dead || p->GetNowHP()<=0 || !p->IsValidBody())continue;
            if(!p->GsFakeCombatAllowed()){++unsafe;continue;}
            if(ready>=OWNER_LIMIT)return Limit;
            fighters[ready]=&actor;characters[ready]=p;++ready;
            teams|=1U<<(actor.id&1U);
        }
        if(teams!=3){
            sc::writeLogInfo(sc::string::format("[GS_FAKE_AI] action=group_wait owner=%1% owned=%2% eligible=%3% unsafe=%4%",
                owner->CharDbNum(),owned,ready,unsafe));
            if(unsafe)return UnsafeMap;
            return ready<2 && owned>=2?Busy:NotFound;
        }
        for(unsigned i=0;i<ready;++i)
            if(fighters[i]->state!=Fighting)ChangeBehavior(*fighters[i],characters[i],Combat);
        return ready==owned?OK:Partial;
    }
public:
    explicit Manager(GLGaeaServer* server):m_server(server),m_next(0xF1000000UL),m_potionLogDue(0){m_actors.reserve(FIELD_LIMIT);gsaifarm::BeginSession(*server);}
    ~Manager(){Clear();}
    void Clear(){
        gsaifarm::CancelPendingLoads(*m_server);
        for(auto& pending:m_pendingFarm)pending.canceled=true;
        while(!m_actors.empty()) {Actor& actor=m_actors.back();GLChar* p=Resolve(actor);
            // The single native DB worker preserves order. The backend lease barrier
            // rejects this final snapshot if any earlier snapshot failed; never release
            // an account after replacing an uncommitted INSERT snapshot with UPDATEs.
            if(actor.profile==FarmProfile && actor.retiredData && !actor.finalSaveQueued && (!actor.finalizing || actor.saving))
                QueueRetiredFarmSave(actor,true);
            else if(actor.profile==FarmProfile && p && !actor.finalSaveQueued && (!actor.finalizing || actor.saving))
                QueueFarmSave(actor,p,true,true);
            Remove(m_actors.size()-1,true);
        }
    }
    void ClearOwner(DWORD owner,bool forgetSession=true){
        for(auto& pending:m_pendingFarm)if(pending.owner.gaea==owner)pending.canceled=true;
        if(forgetSession){
            GLChar* p=m_server->GetChar(owner);
            if(p && !p->IsGsFake())m_gate.Forget(Key(p));
            for(size_t i=0;i<m_actors.size();++i)if(m_actors[i].owner==owner){
                CommandOwner key(m_actors[i].owner,m_actors[i].ownerDb,m_actors[i].ownerSlot);m_gate.Forget(key);
            }
        }
        for(size_t i=m_actors.size();i>0;--i)if(m_actors[i-1].owner==owner)Remove(i-1);
    }
    void Update(float dt) {
        if(!std::isfinite(dt)||dt<0)return;dt=(std::min)(dt,0.25f);
        for(size_t i=m_actors.size();i>0;--i)if(!OwnerAlive(m_actors[i-1]) || !Resolve(m_actors[i-1]))Remove(i-1);
        m_gate.Prune([this](const CommandOwner& key){return OwnerAlive(key);});
        PollFarm();
        for(size_t i=0;i<m_actors.size();++i)Think(m_actors[i],dt);
    }
    void Handle(GLChar* owner,const Request& request,Reply& reply) {
        reply=Reply();reply.action=request.action;reply.request=request.request;
        if(!ValidRequest(request)){reply.result=Invalid;return;}
        if(!owner || owner->IsGsFake() || owner->UserLevel()<USER_GM3 || owner->ClientSlot()==GAEAID_NULL ||
           m_server->GetChar(owner->GetGaeaID())!=owner){reply.result=Denied;return;}
        // Commands can arrive after a warp/logout and before the next world update.
        for(size_t i=m_actors.size();i>0;--i)if(!OwnerAlive(m_actors[i-1]) || !Resolve(m_actors[i-1]))Remove(i-1);
        m_gate.Prune([this](const CommandOwner& binding){return OwnerAlive(binding);});
        const CommandOwner key=Key(owner);
        GateDecision decision=m_gate.Begin(key,request,GetTickCount64(),reply);
        if(decision!=GateProceed){Rows(owner,reply,request);return;}
        reply.result=OK;
        if(request.action==Spawn) {
            if(request.profile==FarmProfile)ForgetFarmStatus(owner);
            if(!OrdinaryMap(owner->GetLandMan(),request.profile))reply.result=UnsafeMap;
            else {
                size_t own=0;for(size_t i=0;i<m_actors.size();++i)if(Belongs(m_actors[i],owner))++own;
                for(const auto& pending:m_pendingFarm)if(!pending.canceled && pending.owner.character==owner->CharDbNum())++own;
                const unsigned ownerLimit=request.version==LEGACY_VERSION?LEGACY_OWNER_LIMIT:request.version==PREVIOUS_VERSION?32U:OWNER_LIMIT;
                if(own+request.count>ownerLimit || m_actors.size()+m_pendingFarm.size()+request.count>FIELD_LIMIT)reply.result=Limit;
                else {WORD done=0;for(WORD i=0;i<request.count;++i)if(request.profile==FarmProfile?QueueFarm(owner):SpawnOne(owner,request.profile))++done;
                    if(done!=request.count)reply.result=WORD(done?Partial:(request.profile==FarmProfile?Disabled:Failed));}
            }
        } else if(request.action==DespawnAll) {
            for(auto& pending:m_pendingFarm)if(request.profile==FarmProfile && pending.owner.character==owner->CharDbNum())pending.canceled=true;
            for(size_t i=m_actors.size();i>0;--i)if(Belongs(m_actors[i-1],owner) && m_actors[i-1].profile==request.profile)Remove(i-1);
        }
        else if(request.action==CombatAll)reply.result=static_cast<WORD>(FightOwnedActors(owner));
        else if(WholeProfileAction(request.action) && request.action!=List) {
            unsigned changed=0,unsafe=0;
            for(auto& actor:m_actors)if(Belongs(actor,owner) && actor.profile==request.profile && !actor.finalizing) {
                GLChar* p=Resolve(actor);if(!p || actor.state==Dead)continue;
                if(!p->GsFakeCombatAllowed()){++unsafe;continue;}
                ChangeBehavior(actor,p,request.action);++changed;
            }
            reply.result=changed?WORD(unsafe?Partial:OK):WORD(unsafe?UnsafeMap:NotFound);
        }
        else if(request.action!=List) {
            size_t i=0;while(i<m_actors.size() && m_actors[i].id!=request.actor)++i;
            if(i==m_actors.size())reply.result=NotFound;
            else if(!Belongs(m_actors[i],owner) || m_actors[i].profile!=request.profile)reply.result=Denied;
            else if(request.action==Despawn)Remove(i);
            else {
                Actor& actor=m_actors[i];GLChar* p=Resolve(actor);
                if(actor.removeRequested && actor.finalizing)reply.result=(request.action==Resume && RetryFarm(actor))?OK:Busy;
                else if(!p)reply.result=NotFound;
                else if((request.action==Combat || request.action==Farm || request.action==AttackEnemy || request.action==AttackTower) && !p->GsFakeCombatAllowed())reply.result=UnsafeMap;
                else if(actor.finalizing){reply.result=(request.action==Resume && RetryFarm(actor))?OK:Busy;}
                else if(actor.state==Dead)reply.result=Busy;
                else ChangeBehavior(actor,p,request.action);
            }
        }
        if(request.action==Spawn && reply.result!=OK) {
            GLLandMan* land=owner->GetLandMan();
            const SNATIVEID base=owner->GetCurrentMap().getBaseMapID();
            const SNATIVEID gaea=owner->GetCurrentMap().getGaeaMapID();
            const SMAPNODE* map=m_server->FindMapNode(base);
            // event mask: guild=1, guild hall=2, CDM=4, CDM hall=8, authoritative CTF=16.
            const unsigned events=land ? (land->m_bGuidBattleMap?1U:0U) | (land->m_bGuidBattleMapHall?2U:0U) |
                (land->m_bClubDeathMatchMap?4U:0U) | (land->m_bClubDeathMatchMapHall?8U:0U) | (map && map->IsCaptureTheField()?16U:0U) : 0U;
            const unsigned factions=(land && land->GetFactionManager()) ? land->GetFactionManager()->getNFaction() : 0;
            sc::writeLogInfo(sc::string::format(
                "[GS_FAKE_MAP] owner=%1% result=%2% base=%3%/%4% gaea=%5%/%6% factions=%7% instant=%8% script=%9% events=%10% mapnode=%11%",
                owner->CharDbNum(),reply.result,base.Mid(),base.Sid(),gaea.Mid(),gaea.Sid(),factions,
                land?land->IsInstantMap():false,land?land->GetScriptInstance()!=NULL:false,events,map!=NULL));
        }
        Rows(owner,reply,request);
        const char* message=reply.result==OK?"Role command accepted; Farm uses isolated persistent accounts.":
            reply.result==UnsafeMap?"Combat is blocked by native map or safe-zone rules.":
            reply.result==Limit?"Actor limit reached for this Field or GM session.":
            reply.result==NotFound?(request.action==CombatAll?"Group combat needs a living actor on each team.":"Actor no longer exists."):
            reply.result==Denied?"You may manage only your own actors.":
            reply.result==Busy?"Actor is respawning; retry after five seconds.":"Actor operation failed; inspect Field log.";
        strncpy_s(reply.message,sizeof(reply.message),message,_TRUNCATE);
        FarmReply(owner,request,reply);
        if(request.action!=List)sc::writeLogInfo(sc::string::format(
            "[GS_FAKE] owner=%1% action=%2% request=%3% actor=%4% result=%5% owned=%6%",
            owner->CharDbNum(),request.action,request.request,request.actor,reply.result,reply.count));
        m_gate.Complete(key,request,reply);
    }
};
}
