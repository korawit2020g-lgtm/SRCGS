#pragma once
#include "GmFarmAccounts.h"
#include "../Pet/GLPetField.h"
#include <sstream>
#include <array>
#include <map>
#include <set>
#include <vector>

namespace gsaifarmpet {
struct NativeSnapshot {
    DWORD user,character,petId;
    sc::MGUID cardGuid;
    SNATIVEID card,crow;
    int type,full;
    WORD slots;
    std::array<SNATIVEID,MAX_PETSKILLSLOT> active;
    PETSKILL_MAP known;
    std::vector<SINVENITEM_SAVE> equipment;
    NativeSnapshot():user(0),character(0),petId(0),card(false),crow(false),type(0),full(0),slots(0){}
};
inline bool SnapshotOwned(GLChar& owner,GLPetField& pet,NativeSnapshot& snapshot) {
    if(!owner.IsGsPersistentFarm() || pet.m_OwnerDbNum!=owner.CharDbNum() || pet.m_dwOwner!=owner.GetGaeaID() ||
       pet.m_OwnerSvrGroupNum!=owner.SvrGroupNum() || !pet.DbNum() || pet.DbNum()>0x7fffffffUL ||
       pet.m_wMaxSkillSlot>MAX_PETSKILLSLOT)return false;
    snapshot.user=owner.GetUserID();snapshot.character=owner.CharDbNum();snapshot.petId=pet.DbNum();snapshot.card=pet.m_sPetCardID;snapshot.crow=pet.m_sPetID;
    snapshot.type=pet.m_emTYPE;snapshot.full=pet.Satiation();snapshot.slots=pet.m_wMaxSkillSlot;
    snapshot.known=pet.m_ExpSkills;snapshot.equipment.clear();pet.GETPUTONITEMS_BYVECTOR(snapshot.equipment);
    for(WORD slot=0;slot<MAX_PETSKILLSLOT;++slot)snapshot.active[slot]=pet.m_sActiveSkillID[slot];
    std::vector<SINVENITEM_SAVE> inventory;owner.m_cInventory.GET_ITEM_BY_VECTOR(inventory);
    for(const auto& item:inventory)if(item.sItemCustom.PetDbNum()==snapshot.petId && item.sItemCustom.GetNativeID()==snapshot.card) {
        snapshot.cardGuid=item.sItemCustom.GetGuid();return snapshot.cardGuid!=sc::MGUID();
    }
    return false;
}
inline bool SameEquipment(const std::vector<SINVENITEM_SAVE>& wanted,const std::vector<SINVENITEM_SAVE>& actual) {
    if(wanted.size()!=actual.size())return false;
    std::set<sc::MGUID> seen;
    for(const auto& item:wanted) {
        if(!seen.insert(item.sItemCustom.GetGuid()).second || item.sItemCustom.GetGuid()==sc::MGUID())return false;
        bool found=false;
        for(const auto& other:actual)if(item.sItemCustom.GetGuid()==other.sItemCustom.GetGuid() &&
            item.sItemCustom.GetRealNativeID()==other.sItemCustom.GetRealNativeID() && item.sItemCustom.wTurnNum==other.sItemCustom.wTurnNum && item.wPosX==other.wPosX && item.wPosY==other.wPosY) {
            found=true;break;
        }
        if(!found)return false;
    }
    return true;
}
// Existing accessories only. This path never creates a pet, accessory, or learned skill.
inline int SaveOwnedNative(db::IDbManager& db,NativeSnapshot& snapshot) {
    if(!snapshot.character || snapshot.character>0x7fffffffUL || !snapshot.petId || snapshot.petId>0x7fffffffUL ||
       snapshot.slots>MAX_PETSKILLSLOT || snapshot.full<0 || snapshot.full>MAX_PET_SATIATION)return sc::db::DB_ERROR;
    const WORD runtimeSlots=snapshot.slots?snapshot.slots:1;
    GLPetField current(NULL);
    if(db.GetPet(&current,snapshot.petId,snapshot.character)!=sc::db::DB_OK || current.m_dwOwner!=snapshot.character ||
       current.m_sPetCardID!=snapshot.card || current.m_sPetID!=snapshot.crow || current.m_emTYPE!=snapshot.type ||
       (current.m_wMaxSkillSlot?current.m_wMaxSkillSlot:1)!=runtimeSlots || current.m_ExpSkills.size()!=snapshot.known.size())return sc::db::DB_ERROR;
    std::vector<SINVENITEM_SAVE> stored;current.GETPUTONITEMS_BYVECTOR(stored);
    if(!SameEquipment(snapshot.equipment,stored))return sc::db::DB_ERROR;
    for(const auto& item:snapshot.equipment)if(item.sItemCustom.GetDbState()!=db::DB_UPDATE)return sc::db::DB_ERROR;
    for(const auto& skill:snapshot.known)if(!current.m_ExpSkills.count(skill.first))return sc::db::DB_ERROR;
    std::map<DWORD,DWORD> activeFlags;
    for(WORD slot=0;slot<MAX_PETSKILLSLOT;++slot) {
        const SNATIVEID id=snapshot.active[slot];if(id==NATIVEID_NULL())continue;
        if(slot>=snapshot.slots || !snapshot.known.count(id.dwID))return sc::db::DB_ERROR;
        activeFlags[id.dwID]|=DWORD(1)<<slot;
    }
    if(db.SetPetFull(snapshot.character,snapshot.petId,snapshot.full)!=sc::db::DB_OK)return sc::db::DB_ERROR;
    for(auto& item:snapshot.equipment) {
        if(item.sItemCustom.GetDbState()!=db::DB_UPDATE)return sc::db::DB_ERROR;
        if(db.ItemUpdate(snapshot.petId,INVEN_PET,&item,UPDATE_PET_ITEM)!=sc::db::DB_OK)return sc::db::DB_ERROR;
    }
    // Clear all known active masks before assigning desired slots, avoiding transient duplicate slots.
    for(const auto& skill:snapshot.known)if(db.SetPetSkill(snapshot.character,snapshot.petId,3,
        skill.second.sNativeID.wMainID,skill.second.sNativeID.wSubID,0,0,0)!=sc::db::DB_OK)return sc::db::DB_ERROR;
    for(const auto& skill:snapshot.known) {
        const DWORD flags=activeFlags[skill.first];if(!flags)continue;
        if(db.SetPetSkill(snapshot.character,snapshot.petId,3,skill.second.sNativeID.wMainID,
           skill.second.sNativeID.wSubID,0,0,flags)!=sc::db::DB_OK)return sc::db::DB_ERROR;
    }
    GLPetField check(NULL);
    if(db.GetPet(&check,snapshot.petId,snapshot.character)!=sc::db::DB_OK || check.m_dwOwner!=snapshot.character ||
       check.m_sPetCardID!=snapshot.card || check.m_sPetID!=snapshot.crow || check.m_emTYPE!=snapshot.type ||
       check.Satiation()!=snapshot.full || (check.m_wMaxSkillSlot?check.m_wMaxSkillSlot:1)!=runtimeSlots)return sc::db::DB_ERROR;
    std::vector<SINVENITEM_SAVE> checked;check.GETPUTONITEMS_BYVECTOR(checked);
    if(!SameEquipment(snapshot.equipment,checked))return sc::db::DB_ERROR;
    for(WORD slot=0;slot<MAX_PETSKILLSLOT;++slot)if(check.m_sActiveSkillID[slot]!=snapshot.active[slot])return sc::db::DB_ERROR;
    return sc::db::DB_OK;
}
inline bool CardStillOwned(SCHARDATA2& data,const NativeSnapshot& snapshot) {
    if(data.GetUserID()!=snapshot.user || data.m_CharDbNum!=snapshot.character)return false;
    std::vector<SINVENITEM_SAVE> inventory;data.m_cInventory.GET_ITEM_BY_VECTOR(inventory);
    for(const auto& item:inventory)if(item.sItemCustom.GetGuid()==snapshot.cardGuid &&
        item.sItemCustom.GetNativeID()==snapshot.card && item.sItemCustom.PetDbNum()==snapshot.petId)return true;
    return false;
}
}
#include "GmFarmPetRecovery.h"
namespace gsaifarmpet {
inline gsaifarm::SaveExtension Extension(const gsaifarm::Lease& lease,const NativeSnapshot& source) {
    std::shared_ptr<NativeSnapshot> snapshot(new NativeSnapshot(source));gsaifarm::SaveExtension extension;
    extension.persist=[snapshot](db::IDbManager& db,SCHARDATA2& data){return CardStillOwned(data,*snapshot)?SaveOwnedNative(db,*snapshot):sc::db::DB_ERROR;};
    extension.failed=[snapshot,lease](){if(!WriteRecovery(lease,*snapshot))sc::writeLogError(sc::string::format("[GS_FARM_PET] event=recovery_write_failed cha=%1% pet=%2% lease_retained=1",lease.character,snapshot->petId));};
    extension.committed=[snapshot,lease](){const std::string path=RecoveryPath(lease,snapshot->petId);if(!path.empty())DeleteFileA(path.c_str());};
    return extension;
}
}
