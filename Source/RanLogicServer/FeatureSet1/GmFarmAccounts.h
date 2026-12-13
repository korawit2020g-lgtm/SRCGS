#pragma once
// Field-only persistent Farm accounts. No SQL or account work runs on the Field update thread.
#include "../../=TBB/include/tbb/concurrent_queue.h"
#include "../FieldServer/GLGaeaServer.h"
#include "../Character/GLChar.h"
#include "../Database/DbManager.h"
#include "../Database/DBAction/DbAction.h"
#include "../Server/s_CFieldServer.h"
#include "../../RanLogic/Msg/GLContrlInvenMsg.h"
#include "../../RanLogic/GLogicDataMan.h"
#include "../../SigmaCore/Log/LogMan.h"
#include "../../SigmaCore/String/StringFormat.h"
#include "GmFarmAccountsTransaction.h"
#include <objbase.h>
#include <deque>
#include <memory>
#include <mutex>
#include <set>
#include <map>
#include <functional>
#include <cmath>

namespace gsaifarm {
struct OwnerBinding {
    DWORD gaea,character,user,slot;
    SNATIVEID map;
    OwnerBinding():gaea(0),character(0),user(0),slot(GAEAID_NULL),map(false){}
};
struct Lease {
    DWORD user,character;
    std::string token;
    Lease():user(0),character(0){}
    bool Valid() const { return user && user<=0x7FFFFFFFUL && character && character<=0x7FFFFFFFUL && token.size()==36; }
};
enum CompletionKind { Loaded=0, Saved=1, Released=2 };
// Optional owned-state work (such as real pets) belongs to the same failed snapshot.
// Callbacks capture immutable native DTOs, never GLChar/GLPetField pointers.
struct SaveExtension {
    std::function<int(db::IDbManager&,SCHARDATA2&)> persist;
    std::function<void()> failed;
    std::function<void()> committed;
};
struct Completion {
    CompletionKind kind;
    OwnerBinding owner;
    DWORD ticket;
    Lease lease;
    std::shared_ptr<SCHARDATA2> data;
    PotionGrant potion;
    bool potionLoaded;
    int result;
    bool final;
    Completion():kind(Loaded),ticket(0),potionLoaded(false),result(DatabaseError),final(false){}
};
namespace detail {
struct Ready { GLGaeaServer* server; Completion value; };
struct SaveState {
    std::mutex lock;
    std::shared_ptr<SCHARDATA2> failed;
    SaveExtension failedExtension;
    bool failedFinal;
    SaveState():failedFinal(false){}
};
struct State { std::mutex lock; std::deque<Ready> ready; std::set<GLGaeaServer*> stopping; std::map<std::string,std::shared_ptr<SaveState>> saves; unsigned loading; State():loading(0){} };
inline State& Runtime() { static State state; return state; }
inline std::shared_ptr<SaveState> FindSaveState(const std::string& token,bool create) {
    State& state=Runtime();std::lock_guard<std::mutex> lock(state.lock);
    const auto found=state.saves.find(token);if(found!=state.saves.end())return found->second;
    if(!create || state.saves.size()>=198)return std::shared_ptr<SaveState>();
    std::shared_ptr<SaveState> value(new SaveState);state.saves[token]=value;return value;
}
inline void ForgetSaveState(const std::string& token,const std::shared_ptr<SaveState>& expected) {
    State& state=Runtime();std::lock_guard<std::mutex> lock(state.lock);
    const auto found=state.saves.find(token);if(found!=state.saves.end() && found->second==expected)state.saves.erase(found);
}
inline void Push(GLGaeaServer* server,const Completion& value) {
    State& state=Runtime();std::lock_guard<std::mutex> lock(state.lock);
    if(value.kind==Loaded && state.loading) --state.loading;
    // At most 198 load requests and 198 active Farm actors can complete.
    // Never discard an owned native snapshot or final-save failure.
    state.ready.push_back(Ready{server,value});
}
inline bool Stopping(GLGaeaServer* server) {
    State& state=Runtime();std::lock_guard<std::mutex> lock(state.lock);return state.stopping.count(server)!=0;
}
inline bool PushLoaded(GLGaeaServer* server,const Completion& value) {
    State& state=Runtime();std::lock_guard<std::mutex> lock(state.lock);
    if(state.stopping.count(server))return false;
    if(state.loading)--state.loading;
    state.ready.push_back(Ready{server,value});return true;
}
inline std::string NewToken() {
    GUID guid={}; if(FAILED(CoCreateGuid(&guid)))return std::string();
    char token[37]={};
    sprintf_s(token,"%08lX-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X",guid.Data1,
        guid.Data2,guid.Data3,guid.Data4[0],guid.Data4[1],guid.Data4[2],guid.Data4[3],
        guid.Data4[4],guid.Data4[5],guid.Data4[6],guid.Data4[7]);
    return token;
}
inline Transaction LeaseTransaction(const Lease& lease,DbMode mode) {
    Transaction value;value.mode=mode;value.user=lease.user;value.character=lease.character;value.token=lease.token;return value;
}
class LoadAction : public db::DbAction {
    GLGaeaServer* m_server; OwnerBinding m_owner; DWORD m_ticket,m_job,m_sex;std::string m_token;
public:
    LoadAction(GLGaeaServer* server,const OwnerBinding& owner,DWORD ticket,DWORD job,DWORD sex)
        :m_server(server),m_owner(owner),m_ticket(ticket),m_job(job),m_sex(sex),m_token(NewToken()){}
    int Execute(NetServer*) override {
        Completion done;done.kind=Loaded;done.owner=m_owner;done.ticket=m_ticket;
        if(Stopping(m_server)){done.result=BadRequest;Push(m_server,done);return sc::db::DB_OK;}
        Transaction claim;claim.ownerCharacter=m_owner.character;claim.job=m_job;claim.sex=m_sex;claim.token=m_token;
        if(m_pDbManager && m_pDbManager->GetConnectionType()==db::ADO && !m_token.empty()) {
            done.result=m_pDbManager->GsFarmLease(claim);
            done.lease.user=claim.user;done.lease.character=claim.character;done.lease.token=m_token;
            if(done.result==DbOK && done.lease.Valid()) {
                done.data.reset(new SCHARDATA2);
                done.data->SetUserID(claim.user);done.data->SetUserLevel(USER_COMMON);
                done.data->m_CharDbNum=claim.character;
                const int loaded=m_pDbManager->GetCharacterInfo(claim.user,claim.character,done.data.get());
                const int extra=loaded==sc::db::DB_OK ?
                    m_pDbManager->GetCharacterInfoExtraWithAdo(claim.user,claim.character,done.data.get()):sc::db::DB_ERROR;
                if(loaded!=sc::db::DB_OK || extra==sc::db::DB_ERROR || done.data->GetUserID()!=claim.user ||
                   done.data->m_CharDbNum!=claim.character || static_cast<DWORD>(done.data->m_emClass)!=m_job || done.data->m_wSex!=m_sex) {
                    Transaction release=LeaseTransaction(done.lease,ReleaseLease);m_pDbManager->GsFarmLease(release);
                    done.result=DatabaseError;done.data.reset();
                } else {
                    done.data->SetUserLevel(USER_COMMON);
                    // Absence of a verified grant disables the unlimited potion only.
                    // Never enable a grant on a DB, lease, ownership, or metadata error.
                    done.potionLoaded=m_pDbManager->GsFarmReadPotionGrant(claim,done.potion)==DbOK;
                    if(!done.potionLoaded)
                        sc::writeLogError(sc::string::format("[GS_FARM_DB] event=potion_grant_unverified cha=%1%",claim.character));
                }
            }
        }
        sc::writeLogInfo(sc::string::format("[GS_FARM_DB] event=load ticket=%1% user=%2% cha=%3% result=%4% job=%5% sex=%6% owner=%7%",
            m_ticket,done.lease.user,done.lease.character,done.result,m_job,m_sex,m_owner.character));
        if(!PushLoaded(m_server,done)) {
            if(done.result==DbOK && done.lease.Valid() && m_pDbManager) {
                Transaction release=LeaseTransaction(done.lease,ReleaseLease);m_pDbManager->GsFarmLease(release);
            }
            done.result=BadRequest;done.data.reset();Push(m_server,done);
        }
        return sc::db::DB_OK;
    }
};
class SaveAction : public db::DbAction {
    GLGaeaServer* m_server;Lease m_lease;std::shared_ptr<SCHARDATA2> m_data;bool m_final;DWORD m_ticket;
    const SCHARDATA2* m_origin;
    std::shared_ptr<SaveState> m_state;
    SaveExtension m_extension;
public:
    SaveAction(GLGaeaServer* server,const Lease& lease,SCHARDATA2& source,bool final,DWORD ticket,std::shared_ptr<SaveState> state=std::shared_ptr<SaveState>(),const SaveExtension& extension=SaveExtension())
        :m_server(server),m_lease(lease),m_data(new SCHARDATA2),m_final(final),m_ticket(ticket),m_origin(&source),m_state(state?state:FindSaveState(lease.token,true)),m_extension(extension) { m_data->Assign(source); }
    int Execute(NetServer* server) override {
        Completion done;done.kind=Saved;done.ticket=m_ticket;done.lease=m_lease;done.final=m_final;
        // This mutex is acquired only by background DB actions, never by the Field thread.
        std::unique_lock<std::mutex> leaseLock;
        if(m_state)leaseLock=std::unique_lock<std::mutex>(m_state->lock);
        if(m_state && m_state->failed && m_origin!=m_state->failed.get()) {
            // A queued shutdown snapshot may already call provisioned gear UPDATE. It cannot
            // replace a failed INSERT snapshot or release its account. Retry the exact failure.
            done.result=DatabaseError;done.data=m_state->failed;done.final=m_state->failedFinal;
            sc::writeLogError(sc::string::format("[GS_FARM_DB] event=save_blocked_by_prior_failure cha=%1% requested_final=%2% lease_retained=1",m_lease.character,m_final));
            leaseLock.unlock();Push(m_server,done);return sc::db::DB_OK;
        }
        SaveExtension extension=m_state && m_state->failed?m_state->failedExtension:m_extension;
        if(m_state && m_pDbManager && m_pDbManager->GetConnectionType()==db::ADO) {
            Transaction renew=LeaseTransaction(m_lease,Renew);
            done.result=m_pDbManager->GsFarmLease(renew);
            if(done.result==DbOK) {
                int owned=sc::db::DB_OK;
                try {if(extension.persist)owned=extension.persist(*m_pDbManager,*m_data);}catch(...){owned=sc::db::DB_ERROR;}
                const int saved=owned==sc::db::DB_OK?m_pDbManager->SaveFarmCharacter(m_data.get()):sc::db::DB_ERROR;
                const int extra=owned==sc::db::DB_OK?m_pDbManager->SaveCharacterExtraWithAdo(m_data.get()):sc::db::DB_ERROR;
                if((saved!=sc::db::DB_OK && saved!=sc::db::DB_OK_CHAR_ERROR) || extra==sc::db::DB_ERROR)done.result=DatabaseError;
                else {
                    Transaction recorded=LeaseTransaction(m_lease,MarkSaved);
                    done.result=m_pDbManager->GsFarmLease(recorded);
                    if(done.result==DbOK && m_final) {
                        Transaction release=LeaseTransaction(m_lease,ReleaseLease);
                        done.result=m_pDbManager->GsFarmLease(release);
                    }
                }
            }
        }
        if(done.result!=DbOK) {
            done.data=m_data; // Keep failed final snapshots available to the Field owner for recovery/retry.
            if(m_state){m_state->failed=m_data;m_state->failedFinal=m_final;m_state->failedExtension=extension;}
            CFieldServer* field=dynamic_cast<CFieldServer*>(server);
            if(field && done.result==DatabaseError)field->SaveCharacterInSqlite(m_data.get());
            try {if(extension.failed)extension.failed();}catch(...){sc::writeLogError("[GS_FARM_DB] event=owned_state_recovery_failed lease_retained=1");}
            sc::writeLogError(sc::string::format("[GS_FARM_DB] event=save_failed cha=%1% final=%2% result=%3% lease_retained=1",
                m_lease.character,m_final,done.result));
        } else {
            if(m_state){m_state->failed.reset();m_state->failedExtension=SaveExtension();if(m_final)ForgetSaveState(m_lease.token,m_state);}
            try {if(extension.committed)extension.committed();}catch(...){sc::writeLogError("[GS_FARM_DB] event=owned_state_recovery_cleanup_failed");}
            sc::writeLogInfo(sc::string::format("[GS_FARM_DB] event=saved cha=%1% final=%2%",m_lease.character,m_final));
        }
        if(leaseLock.owns_lock())leaseLock.unlock();
        Push(m_server,done);return sc::db::DB_OK;
    }
};
class ReleaseAction : public db::DbAction {
    GLGaeaServer* m_server;Lease m_lease;
public:
    ReleaseAction(GLGaeaServer* server,const Lease& lease):m_server(server),m_lease(lease){}
    int Execute(NetServer*) override {
        Completion done;done.kind=Released;done.lease=m_lease;done.final=true;
        const auto state=FindSaveState(m_lease.token,false);std::unique_lock<std::mutex> leaseLock;
        if(state)leaseLock=std::unique_lock<std::mutex>(state->lock);
        if(state && state->failed)done.result=DatabaseError;
        else if(m_pDbManager) {Transaction release=LeaseTransaction(m_lease,ReleaseLease);done.result=m_pDbManager->GsFarmLease(release);}
        if(done.result==DbOK && state)ForgetSaveState(m_lease.token,state);
        if(leaseLock.owns_lock())leaseLock.unlock();
        Push(m_server,done);return sc::db::DB_OK;
    }
};
}
inline bool RequestLoad(GLGaeaServer& server,const OwnerBinding& owner,DWORD ticket,EMCHARCLASS job,WORD sex) {
    if(!server.GetAdoMan() || owner.gaea==GAEAID_NULL || !owner.character || !owner.user || owner.slot==GAEAID_NULL || !ticket || !job || sex>1)return false;
    detail::State& state=detail::Runtime();{
        std::lock_guard<std::mutex> lock(state.lock);if(state.stopping.count(&server) || state.loading>=198 || state.ready.size()>=512)return false;++state.loading;
    }
    server.AddGameAdoJob(db::DbActionPtr(new detail::LoadAction(&server,owner,ticket,static_cast<DWORD>(job),sex)));return true;
}
inline bool Poll(GLGaeaServer& server,Completion& result) {
    detail::State& state=detail::Runtime();std::lock_guard<std::mutex> lock(state.lock);
    for(auto it=state.ready.begin();it!=state.ready.end();++it)if(it->server==&server) {
        result=it->value;state.ready.erase(it);return true;
    }
    return false;
}
inline bool Save(GLGaeaServer& server,const Lease& lease,SCHARDATA2& data,bool final,DWORD ticket=0,const SaveExtension& extension=SaveExtension()) {
    if(!server.GetAdoMan() || !lease.Valid() || data.GetUserID()!=lease.user || data.m_CharDbNum!=lease.character)return false;
    const auto state=detail::FindSaveState(lease.token,true);if(!state)return false;
    server.AddGameAdoJob(db::DbActionPtr(new detail::SaveAction(&server,lease,data,final,ticket,state,extension)));return true;
}
inline bool Release(GLGaeaServer& server,const Lease& lease) {
    if(!server.GetAdoMan() || !lease.Valid())return false;
    server.AddGameAdoJob(db::DbActionPtr(new detail::ReleaseAction(&server,lease)));return true;
}
// Start a new manager only after the previous Field's native DB workers have drained.
inline void BeginSession(GLGaeaServer& server) {
    detail::State& state=detail::Runtime();std::lock_guard<std::mutex> lock(state.lock);state.stopping.erase(&server);
}
// Call before ExecuteLastJob while the ADO queue and native GLChar snapshots are still available.
inline void CancelPendingLoads(GLGaeaServer& server) {
    std::vector<Lease> release;
    detail::State& state=detail::Runtime();{
        std::lock_guard<std::mutex> lock(state.lock);state.stopping.insert(&server);
        for(auto it=state.ready.begin();it!=state.ready.end();) {
            if(it->server==&server && it->value.kind==Loaded) {
                if(it->value.result==DbOK && it->value.lease.Valid())release.push_back(it->value.lease);
                it=state.ready.erase(it);
            } else ++it;
        }
    }
    for(const auto& lease:release)Release(server,lease);
}
enum LootStep { NoLoot=0,MoveToLoot=1,PickedLoot=2,InventoryFull=3 };
inline LootStep StepLoot(GLGaeaServer&,GLChar& character,D3DXVECTOR3& goal,const D3DXVECTOR3* home=NULL,float leash=520.f) {
    if(!character.IsGsPersistentFarm() || !character.IsValidBody() || character.GetNowHP()<=0 || character.GsFakeCombatBusy())return NoLoot;
    GLLandMan* land=character.GetLandMan();LANDQUADTREE* tree=land?land->GetLandTree():NULL;
    if(!land || !tree || !tree->GetRootNode())return NoLoot;
    const D3DXVECTOR3 position=character.GetPosition();
    if(!std::isfinite(position.x)||!std::isfinite(position.y)||!std::isfinite(position.z))return NoLoot;
    if(home && (!std::isfinite(home->x)||!std::isfinite(home->y)||!std::isfinite(home->z)||!std::isfinite(leash)||leash<=0.f))return NoLoot;
    const int radius=600;BOUDRECT box(int(position.x)+radius,int(position.z)+radius,int(position.x)-radius,int(position.z)-radius);
    LANDQUADNODE* nodes=NULL;tree->FindNodes(box,tree->GetRootNode(),&nodes);
    DWORD target=GAEAID_NULL;bool money=false;float best=float(radius*radius);unsigned checked=0,nodesSeen=0;
    const auto consider=[&](DWORD id,bool isMoney,const D3DXVECTOR3& point) {
        const D3DXVECTOR3 distance=position-point;const float squared=D3DXVec3LengthSq(&distance);
        if(!std::isfinite(squared) || squared>=best)return;
        if(home) {const D3DXVECTOR3 fromHome=point-*home;if(D3DXVec3LengthSq(&fromHome)>leash*leash)return;}
        if(land->IsLayerSimpleCollision(position,point,5.f))return;
        best=squared;target=id;money=isMoney;goal=point;
    };
    for(auto* node=nodes;node && nodesSeen++<128 && checked<256;node=node->pFindNext) {
        if(!node->pData)continue;
        for(auto* entry=node->pData->m_ItemList.m_pHead;entry && checked<256;entry=entry->pNext) {
            ++checked;CItemDrop* item=entry->Data;
            if(!item || item->bLock || item->sMapID!=land->GetGaeaMapID() || item->sItemCustom.cGenType!=EMGEN_MOB ||
               !item->IsTakeItem(character.GetPartyID(),character.GetGaeaID()))continue;
            const SITEM* definition=GLogicData::GetInstance().GetItem(item->sItemCustom.GetNativeID());
            if(!definition || definition->sBasicOp.emItemType==ITEM_QITEM)continue;
            // Follow the native single-event-item rule instead of excluding valid monster drops.
            if(item->sItemCustom.IsEvent() && character.GetInventory().HaveEventItem())continue;
            consider(item->dwGlobID,false,item->vPos);
        }
        for(auto* entry=node->pData->m_MoneyList.m_pHead;entry && checked<256;entry=entry->pNext) {
            ++checked;CMoneyDrop* drop=entry->Data;
            if(drop && drop->bDropMonster && drop->lnAmount>0 && drop->sMapID==land->GetGaeaMapID() &&
               drop->IsTakeItem(character.GetPartyID(),character.GetGaeaID()))consider(drop->dwGlobID,true,drop->vPos);
        }
    }
    if(target==GAEAID_NULL)return NoLoot;
    const float take=float(character.GETBODYRADIUS()+21);
    if(best>take*take)return MoveToLoot;
    if(!money) {
        CItemDrop* item=land->GetDropItem(target);
        if(!item || !item->IsTakeItem(character.GetPartyID(),character.GetGaeaID()))return NoLoot;
        if(!character.IsInsertToInven(item,false))return InventoryFull;
    }
    GLMSG::SNETPC_REQ_FIELD_TO_INVEN request;request.emCrow=money?CROW_MONEY:CROW_ITEM;request.dwID=target;
    character.MsgReqFieldToInven(&request);
    const bool gone=money?!land->GetDropMoney(target):!land->GetDropItem(target);
    return gone?PickedLoot:NoLoot;
}
}
