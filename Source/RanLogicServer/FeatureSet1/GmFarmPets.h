#pragma once
// Existing, real AI-owned pet cards only. No pet/card/skill provisioning and no socket callbacks.
#include "GmFarmAccounts.h"
#include "GmFarmPetNativeSave.h"
#include "GmFarmPotion.h"
#include "../Pet/GLPetField.h"
#include "../../RanLogic/Msg/GLContrlPetMsg.h"
#include "../../RanLogic/Crow/GLCrowDataMan.h"

namespace gsaifarm {
namespace petdetail {
inline bool Finite(const D3DXVECTOR3& p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);}
inline float Distance(const D3DXVECTOR3& a,const D3DXVECTOR3& b){const D3DXVECTOR3 d=a-b;return D3DXVec3LengthSq(&d);}
inline bool Supported(SKILL::EMTYPES type) {
    switch(type) {
    case SKILL::EMFOR_PET_GETALLITEMS:case SKILL::EMFOR_PET_GETRAREITEMS:case SKILL::EMFOR_PET_GETPOTIONS:
    case SKILL::EMFOR_PET_GETSTONE:case SKILL::EMFOR_PET_GETMONEY:case SKILL::EMFOR_PET_GETMATERIALS:return true;
    default:return false;
    }
}
// Unsupported client-driven effects fail closed; summoning never edits saved skill configuration.
inline bool Prepare(GLPetField& pet) {
    if(pet.m_wMaxSkillSlot>MAX_PETSKILLSLOT || !GLCONST_PET::GetPetData(pet.m_emTYPE) ||
       !GLCrowDataMan::GetInstance().GetCrowData(pet.m_sPetID))return false;
    // Native time-limit deletion is an independent unchecked DB action. Keep it
    // outside this initial controller rather than deleting accessories off lease.
    std::vector<SINVENITEM_SAVE> equipment;pet.GETPUTONITEMS_BYVECTOR(equipment);
    for(const auto& item:equipment)if(item.sItemCustom.IsTimeLimit(SITEMCUSTOM::CHECKFLAGOP_NORMAL))return false;
    for(WORD slot=0;slot<MAX_PETSKILLSLOT;++slot) {
        const SNATIVEID id=pet.m_sActiveSkillID[slot];if(id==NATIVEID_NULL())continue;
        const auto found=pet.m_ExpSkills.find(id.dwID);const GLSKILL* skill=GLSkillMan::GetInstance().GetData(id);
        if(slot>=pet.m_wMaxSkillSlot || !skill || found==pet.m_ExpSkills.end() || found->second.wLevel>=SKILL::MAX_LEVEL ||
           !Supported(skill->m_sAPPLY.emBASIC_TYPE) || !std::isfinite(skill->m_sAPPLY.sDATA_LVL[found->second.wLevel].fBASIC_VAR))
            return false;
    }
    return true;
}
struct Card {
    DWORD petId;WORD x,y;SNATIVEID native,crow,map;int type;sc::MGUID guid;
    Card():petId(0),x(0),y(0),native(false),crow(false),map(false),type(0){}
};
struct LoadedPet {DWORD actor;Lease lease;Card card;int result;std::shared_ptr<GLPetField> pet;LoadedPet():actor(0),result(DatabaseError){}};
struct CommittedPet {DWORD actor,revision;std::string lease;};
struct Shared {std::mutex lock;bool stopping;std::deque<LoadedPet> ready;std::deque<CommittedPet> committed;Shared():stopping(false){}};
class Load : public db::DbAction {
    std::weak_ptr<Shared> m_state;LoadedPet m_done;
public:
    Load(GLGaeaServer* server,const std::shared_ptr<Shared>& state,DWORD actor,const Lease& lease,const Card& card):m_state(state) {
        m_done.actor=actor;m_done.lease=lease;m_done.card=card;m_done.pet.reset(new GLPetField(server));
    }
    int Execute(NetServer*) override {
        const auto shared=m_state.lock();if(!shared)return sc::db::DB_OK;
        {std::lock_guard<std::mutex> lock(shared->lock);if(shared->stopping)return sc::db::DB_OK;}
        if(m_pDbManager && m_pDbManager->GetConnectionType()==db::ADO) {
            Transaction renew=detail::LeaseTransaction(m_done.lease,Renew);m_done.result=m_pDbManager->GsFarmLease(renew);
            if(m_done.result==DbOK) {
                const int loaded=m_pDbManager->GetPet(m_done.pet.get(),m_done.card.petId,m_done.lease.character);
                if(loaded!=sc::db::DB_OK || m_done.pet->m_dwOwner!=m_done.lease.character ||
                   m_done.pet->m_sPetCardID!=m_done.card.native || m_done.pet->m_sPetID!=m_done.card.crow ||
                   m_done.pet->m_emTYPE!=m_done.card.type || !Prepare(*m_done.pet))m_done.result=DatabaseError;
            }
        }
        if(m_done.result!=DbOK)m_done.pet.reset();
        std::lock_guard<std::mutex> lock(shared->lock);if(!shared->stopping)shared->ready.push_back(m_done);
        return sc::db::DB_OK;
    }
};
inline bool CardMatches(GLChar& owner,const Card& card) {
    SINVENITEM* item=owner.InvenFindPosItem(card.x,card.y);
    if(!item || item->sItemCustom.GetGuid()!=card.guid || item->sItemCustom.GetNativeID()!=card.native ||
       item->sItemCustom.PetDbNum()!=card.petId)return false;
    const SITEM* data=GLogicData::GetInstance().GetItem(card.native);
    return data && data->sBasicOp.emItemType==ITEM_PET_CARD && data->sPet.sPetID==card.crow && data->sPet.emPetType==card.type &&
        FarmPotionTimeValid(item->sItemCustom,*data,static_cast<long long>(std::time(NULL))) &&
        owner.SIMPLE_CHECK_ITEM(item->sItemCustom) && owner.CHECK_ACTIVITY_POINT(*data) && owner.CHECK_CONTRIBUTION_POINT(*data);
}
inline bool SelectCard(GLChar& owner,Card& card) {
    std::vector<SINVENITEM_SAVE> items;owner.m_cInventory.GET_ITEM_BY_VECTOR(items);
    for(const auto& item:items) {
        const SITEM* data=GLogicData::GetInstance().GetItem(item.sItemCustom.GetNativeID());
        const DWORD id=item.sItemCustom.PetDbNum();
        if(!data || data->sBasicOp.emItemType!=ITEM_PET_CARD || !id || id>0x7FFFFFFFUL)continue;
        card.petId=id;card.x=item.wPosX;card.y=item.wPosY;card.guid=item.sItemCustom.GetGuid();
        card.native=item.sItemCustom.GetNativeID();card.crow=data->sPet.sPetID;card.type=data->sPet.emPetType;card.map=owner.GetCurrentMap().getGaeaMapID();
        if(CardMatches(owner,card))return true;
    }
    return false;
}
inline GLPetField* OwnedPet(GLGaeaServer& server,GLChar& owner) {
    GLPetField* pet=server.GetPET(owner.m_dwPetGUID);
    return pet && pet->m_dwOwner==owner.GetGaeaID() && pet->m_OwnerDbNum==owner.CharDbNum() &&
        pet->m_OwnerSvrGroupNum==owner.SvrGroupNum()?pet:NULL;
}
inline bool Allowed(GLChar& owner,const Lease& lease) {
    GLLandMan* land=owner.GetLandMan();
    return owner.IsGsPersistentFarm() && lease.Valid() && owner.CharDbNum()==lease.character && owner.GetUserID()==lease.user &&
        owner.IsValidBody() && owner.GetNowHP()>0 && land && land->IsPetActivity() && land->GetBaseMapID()!=SNATIVEID(22,0) &&
        !owner.IsActionLimit(EMACTION_LIMIT_PET) && !owner.IsCheckedSkillFlagSpecial(EMSPECA_RELEASE_PET) &&
        !owner.m_sCONFTING.IsCONFRONTING() && Finite(owner.GetPosition());
}
inline bool WantsItem(DWORD flags,const SITEM& item) {
    const auto type=item.sBasicOp.emItemType;
    if(type==ITEM_QITEM)return false;
    return (flags&EMPETSKILL_GETALL) || ((flags&EMPETSKILL_GETRARE)&&item.sBasicOp.emLevel==EMITEM_LEVEL_HIGH) ||
        ((flags&EMPETSKILL_GETPOTIONS)&&(type==ITEM_CURE||type==ITEM_EFFECT_RELEASE_CURE)) ||
        ((flags&EMPETSKILL_GETSTONE)&&(type==ITEM_GRINDING||type==ITEM_MATERIALS)) ||
        ((flags&EMPETSKILL_GETMATERIALS)&&type==ITEM_MATERIALS);
}
inline bool Move(GLPetField& pet,const D3DXVECTOR3& goal) {
    if(!Finite(pet.m_vPos)||!Finite(goal))return false;
    GLMSG::SNETPET_REQ_GOTO request(pet.m_dwGUID,pet.m_vPos,goal,EM_PETACT_RUN|EM_PETACT_MOVE);
    return SUCCEEDED(pet.MsgPetGoto(&request));
}
enum Pickup {NoPickup=0,Moving=1,Picked=2,Full=3};
inline Pickup Collect(GLChar& owner,GLPetField& pet,const D3DXVECTOR3& home) {
    GLLandMan* land=owner.GetLandMan();LANDQUADTREE* tree=land?land->GetLandTree():NULL;
    if(!owner.IsGsPersistentFarm()||!owner.IsValidBody()||owner.GetNowHP()<=0||!pet.IsValid()||pet.m_pLandMan!=land||
       pet.m_dwOwner!=owner.GetGaeaID()||pet.m_OwnerDbNum!=owner.CharDbNum()||pet.m_OwnerSvrGroupNum!=owner.SvrGroupNum())return NoPickup;
    const DWORD flags=pet.GetSkillGetItemFlag();const D3DXVECTOR3 position=pet.m_vPos;
    if(!flags||!land||!tree||!tree->GetRootNode()||!Finite(position)||!Finite(home))return NoPickup;
    BOUDRECT box(int(position.x)+350,int(position.z)+350,int(position.x)-350,int(position.z)-350);
    LANDQUADNODE* nodes=NULL;tree->FindNodes(box,tree->GetRootNode(),&nodes);
    DWORD target=GAEAID_NULL;bool money=false;float best=350.f*350.f;D3DXVECTOR3 goal;unsigned checked=0,nodeCount=0;
    const auto consider=[&](DWORD id,bool isMoney,const D3DXVECTOR3& point) {
        const float d=Distance(position,point);
        if(Finite(point)&&std::isfinite(d)&&d<best&&Distance(home,point)<=520.f*520.f&&!land->IsLayerSimpleCollision(position,point,5.f)) {
            best=d;target=id;money=isMoney;goal=point;
        }
    };
    for(auto* node=nodes;node&&nodeCount++<128&&checked<256;node=node->pFindNext) {
        if(!node->pData)continue;
        for(auto* entry=node->pData->m_ItemList.m_pHead;entry&&checked<256;entry=entry->pNext) {
            ++checked;CItemDrop* item=entry->Data;
            if(!item||item->bLock||item->sMapID!=land->GetGaeaMapID()||item->sItemCustom.cGenType!=EMGEN_MOB||
               !item->IsTakeItem(owner.GetPartyID(),owner.GetGaeaID()))continue;
            const SITEM* data=GLogicData::GetInstance().GetItem(item->sItemCustom.GetNativeID());
            if(item->sItemCustom.IsEvent()&&owner.GetInventory().HaveEventItem())continue;
            if(data&&WantsItem(flags,*data))consider(item->dwGlobID,false,item->vPos);
        }
        if(flags&EMPETSKILL_GETMONEY)for(auto* entry=node->pData->m_MoneyList.m_pHead;entry&&checked<256;entry=entry->pNext) {
            ++checked;CMoneyDrop* drop=entry->Data;
            if(drop&&drop->bDropMonster&&drop->lnAmount>0&&drop->sMapID==land->GetGaeaMapID()&&
               drop->IsTakeItem(owner.GetPartyID(),owner.GetGaeaID()))consider(drop->dwGlobID,true,drop->vPos);
        }
    }
    if(target==GAEAID_NULL)return NoPickup;
    const float take=float(owner.GETBODYRADIUS()+21);
    if(best>take*take)return Move(pet,goal)?Moving:NoPickup;
    if(!money){CItemDrop* item=land->GetDropItem(target);if(!item||!owner.IsInsertToInven(item,false))return Full;}
    GLMSG::SNETPC_REQ_FIELD_TO_INVEN request;request.emCrow=money?CROW_MONEY:CROW_ITEM;request.dwID=target;request.bPet=true;
    owner.MsgReqFieldToInven(&request);
    return (money?!land->GetDropMoney(target):!land->GetDropItem(target))?Picked:NoPickup;
}
}
class Pets {
    GLGaeaServer* m_server;std::shared_ptr<petdetail::Shared> m_shared;DWORD m_revision;
    struct Entry {Lease lease;petdetail::Card card;float scan,think;bool pending,closed;DWORD retiredRevision;std::shared_ptr<GLPetField> loaded;std::shared_ptr<gsaifarmpet::NativeSnapshot> retired;
        Entry():scan(0),think(0),pending(false),closed(false),retiredRevision(0){}};
    std::map<DWORD,Entry> m_entries;
    void Poll() {
        std::deque<petdetail::LoadedPet> ready;std::deque<petdetail::CommittedPet> committed;
        {std::lock_guard<std::mutex> lock(m_shared->lock);ready.swap(m_shared->ready);committed.swap(m_shared->committed);}
        for(const auto& done:committed) {
            const auto found=m_entries.find(done.actor);
            if(found!=m_entries.end() && found->second.lease.token==done.lease && found->second.retiredRevision==done.revision) {
                found->second.retired.reset();found->second.retiredRevision=0;
            }
        }
        for(const auto& done:ready) {
            const auto found=m_entries.find(done.actor);
            if(found==m_entries.end()||found->second.closed||found->second.lease.token!=done.lease.token||found->second.card.guid!=done.card.guid)continue;
            Entry& entry=found->second;entry.pending=false;entry.loaded=done.result==DbOK?done.pet:std::shared_ptr<GLPetField>();entry.scan=30.f;
            sc::writeLogInfo(sc::string::format("[GS_FARM_PET] event=loaded actor=%1% cha=%2% pet=%3% result=%4%",done.actor,done.lease.character,done.card.petId,done.result));
        }
    }
public:
    explicit Pets(GLGaeaServer* server):m_server(server),m_shared(new petdetail::Shared),m_revision(0){}
    ~Pets(){std::lock_guard<std::mutex> lock(m_shared->lock);m_shared->stopping=true;m_shared->ready.clear();}
    bool CaptureSave(GLChar& owner,const Lease& lease,SaveExtension& extension) {
        extension=SaveExtension();if(!owner.IsGsPersistentFarm()||owner.CharDbNum()!=lease.character||owner.GetUserID()!=lease.user)return false;
        const auto found=m_entries.find(owner.GetGaeaID());
        if(found!=m_entries.end()&&found->second.retired) {
            std::string replayable;if(!gsaifarmpet::recovery::Encode(lease,*found->second.retired,replayable))return false;
            extension=gsaifarmpet::Extension(lease,*found->second.retired);
            const auto commit=extension.committed;const DWORD actor=owner.GetGaeaID(),revision=found->second.retiredRevision;
            const std::weak_ptr<petdetail::Shared> weak=m_shared;
            extension.committed=[commit,weak,actor,revision,lease](){
                if(commit)commit();const auto shared=weak.lock();if(!shared)return;
                std::lock_guard<std::mutex> lock(shared->lock);if(!shared->stopping)shared->committed.push_back(petdetail::CommittedPet{actor,revision,lease.token});
            };
            return true;
        }
        GLPetField* pet=petdetail::OwnedPet(*m_server,owner);
        if(pet) {
            gsaifarmpet::NativeSnapshot snapshot;if(!gsaifarmpet::SnapshotOwned(owner,*pet,snapshot))return false;
            std::string replayable;if(!gsaifarmpet::recovery::Encode(lease,snapshot,replayable))return false;
            extension=gsaifarmpet::Extension(lease,snapshot);return true;
        }
        return true;
    }
    bool PrepareFinal(GLChar& owner,const Lease& lease) {
        if(!owner.IsGsPersistentFarm()||owner.CharDbNum()!=lease.character||owner.GetUserID()!=lease.user)return false;
        Entry& entry=m_entries[owner.GetGaeaID()];entry.lease=lease;entry.closed=true;entry.loaded.reset();
        GLPetField* pet=petdetail::OwnedPet(*m_server,owner);
        if(!pet)return true;
        if(entry.retired)return false; // Do not discard an uncommitted predecessor snapshot.
        entry.retired.reset(new gsaifarmpet::NativeSnapshot);
        if(!gsaifarmpet::SnapshotOwned(owner,*pet,*entry.retired)){entry.retired.reset();return false;}
        std::string replayable;if(!gsaifarmpet::recovery::Encode(lease,*entry.retired,replayable)){entry.retired.reset();return false;}
        if(++m_revision==0)++m_revision;entry.retiredRevision=m_revision;
        return m_server->DropOutPET(pet->m_dwGUID,true,true,&lease)!=FALSE;
    }
    void Forget(GLChar& owner){m_entries.erase(owner.GetGaeaID());}
    void Suspend(GLChar& owner,const Lease& lease) {
        if(PrepareFinal(owner,lease)){const auto found=m_entries.find(owner.GetGaeaID());if(found!=m_entries.end()){found->second.closed=false;found->second.scan=30.f;}}
    }
    // Return Picked only after native inventory insertion/removal succeeds; caller queues a Farm snapshot.
    petdetail::Pickup Tick(GLChar& owner,const Lease& lease,float elapsed,bool enabled,bool inventoryBusy,const D3DXVECTOR3& home) {
        Poll();if(!(elapsed>=0.f)||!std::isfinite(elapsed))return petdetail::NoPickup;
        if(!owner.IsGsPersistentFarm()||!lease.Valid()||owner.CharDbNum()!=lease.character||owner.GetUserID()!=lease.user)return petdetail::NoPickup;
        if(m_entries.size()>=198 && !m_entries.count(owner.GetGaeaID()))return petdetail::NoPickup;
        Entry& entry=m_entries[owner.GetGaeaID()];if(entry.lease.token.empty())entry.lease=lease;
        if(entry.lease.token!=lease.token||entry.closed)return petdetail::NoPickup;
        entry.scan-=elapsed;entry.think-=elapsed;
        GLPetField* pet=petdetail::OwnedPet(*m_server,owner);
        if(!petdetail::Allowed(owner,lease)) {if(pet)Suspend(owner,lease);return petdetail::NoPickup;}
        if(!enabled) {
            if(pet&&pet->IsSTATE(EM_PETACT_MOVE)&&petdetail::Finite(pet->m_vPos)) {
                GLMSG::SNETPET_REQ_STOP stop(pet->m_dwGUID,0,pet->m_vPos,false);pet->MsgPetStop(&stop);
            }
            return petdetail::NoPickup;
        }
        if(entry.retired)return petdetail::NoPickup; // A replacement may load only after the old pet snapshot commits.
        if(pet && !petdetail::CardMatches(owner,entry.card)){Suspend(owner,lease);return petdetail::NoPickup;}
        if(entry.loaded && !pet) {
            if(entry.card.map==owner.GetCurrentMap().getGaeaMapID()&&petdetail::CardMatches(owner,entry.card)) {
                pet=m_server->CreatePET(entry.loaded.get(),lease.character,entry.card.petId);
                sc::writeLogInfo(sc::string::format("[GS_FARM_PET] event=summon cha=%1% pet=%2% success=%3%",lease.character,entry.card.petId,pet!=NULL));
            }
            entry.loaded.reset();
        }
        if(!pet) {
            if(!entry.pending && entry.scan<=0.f && !inventoryBusy && m_server->GetAdoMan() && petdetail::SelectCard(owner,entry.card)) {
                entry.pending=true;entry.scan=30.f;
                m_server->AddGameAdoJob(db::DbActionPtr(new petdetail::Load(m_server,m_shared,owner.GetGaeaID(),lease,entry.card)));
            } else if(entry.scan<=0.f)entry.scan=30.f;
            return petdetail::NoPickup;
        }
        if(!pet->IsValid()||pet->IsNotEnoughFull()){Suspend(owner,lease);return petdetail::NoPickup;}
        if(entry.think>0.f)return petdetail::NoPickup;entry.think=0.4f;
        pet->UpdateSkillState(0.4f);
        if(!inventoryBusy) {
            const auto picked=petdetail::Collect(owner,*pet,home);
            if(picked!=petdetail::NoPickup)return picked;
        }
        if(petdetail::Distance(pet->m_vPos,owner.GetPosition())>80.f*80.f)petdetail::Move(*pet,owner.GetPosition());
        return petdetail::NoPickup;
    }
};
}
