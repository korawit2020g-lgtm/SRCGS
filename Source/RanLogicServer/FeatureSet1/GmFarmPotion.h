#pragma once
#include <ctime>
#include <limits>

// Uses the character's actual inventory and the same checks/consumption path as a player.
// A farm actor never receives or creates potions here.
namespace gsaifarm {
struct PotionReport {
    bool needed, used;
    int hpBefore, hpAfter, matched, cooling, rejected, denied;
    long lastResult;
    PotionReport():needed(false),used(false),hpBefore(0),hpAfter(0),matched(0),
        cooling(0),rejected(0),denied(0),lastResult(0) {}
};
inline bool FarmDrugSupportsHp(int drug) {
    switch (drug) {
    case ITEM_DRUG_HP: case ITEM_DRUG_HP_MP: case ITEM_DRUG_HP_MP_SP:
    case ITEM_DRUG_HP_CURE: case ITEM_DRUG_HP_MP_SP_CURE: return true;
    default: return false;
    }
}
inline bool FarmDrugSupportsMp(int drug) {
    switch (drug) {
    case ITEM_DRUG_MP: case ITEM_DRUG_HP_MP: case ITEM_DRUG_MP_SP:
    case ITEM_DRUG_HP_MP_SP: case ITEM_DRUG_HP_MP_SP_CURE: return true;
    default: return false;
    }
}
inline bool FarmDrugSupportsSp(int drug) {
    switch (drug) {
    case ITEM_DRUG_SP: case ITEM_DRUG_MP_SP: case ITEM_DRUG_HP_MP_SP:
    case ITEM_DRUG_HP_MP_SP_CURE: return true;
    default: return false;
    }
}
inline bool FarmPotionTimeValid(const SITEMCUSTOM& custom, const SITEM& item, long long now) {
    if (!custom.IsTimeLimit(SITEMCUSTOM::CHECKFLAGOP_NORMAL)) return true;
    const long long born=static_cast<long long>(custom.tBORNTIME);
    const long long lifetime=static_cast<long long>(item.sDrugOp.tTIME_LMT);
    const long long extension=static_cast<long long>(custom.GetPeriodExBasic());
    if (born<=0 || now<born || lifetime<0 || extension<0 ||
        lifetime>(std::numeric_limits<long long>::max)()-extension) return false;
    return now-born<=lifetime+extension;
}
inline bool TryUseFarmPotion(GLChar* actor, PotionReport* report=NULL) {
    if (!actor || !actor->IsGsPersistentFarm() || actor->m_sHP.nNow <= 0) return false;
    if (report) report->hpBefore=report->hpAfter=actor->m_sHP.nNow;
    // Start healing at 98% inclusive. Widen before multiplying: HP uses int.
    const bool hp = actor->m_sHP.nMax > 0 &&
        static_cast<long long>(actor->m_sHP.nNow) * 100 <= static_cast<long long>(actor->m_sHP.nMax) * 98;
    const bool mp = actor->m_sMP.nMax > 0 && double(actor->m_sMP.nNow) < double(actor->m_sMP.nMax) * 0.50;
    const bool sp = actor->m_sSP.nMax > 0 && double(actor->m_sSP.nNow) < double(actor->m_sSP.nMax) * 0.50;
    if (!hp && !mp && !sp) return false;
    if (report) report->needed=true;
    const GLInventory::CELL_MAP* inventory = actor->m_cInventory.GetItemList();
    if (!inventory) return false;
    // Prefer a verified unlimited grant for HP, then other HP medicine, then MP/SP.
    // Other items and expired or unverified grants never gain unlimited use.
    const long long now=static_cast<long long>(std::time(NULL));
    for (int pass=0; pass<3; ++pass) {
        for (GLInventory::CELL_MAP_CITER it=inventory->begin(); it!=inventory->end(); ++it) {
            const SINVENITEM* entry=it->second;
            if (!entry) continue;
            const SITEM* item=GLogicData::GetInstance().GetItem(entry->sItemCustom.GetNativeID());
            if (!item || (item->sBasicOp.emItemType != ITEM_CURE &&
                          item->sBasicOp.emItemType != ITEM_EFFECT_RELEASE_CURE)) continue;
            if (item->sDrugOp.bInstance && entry->sItemCustom.wTurnNum==0) continue;
            if (!FarmPotionTimeValid(entry->sItemCustom,*item,now)) continue;
            const int drug=static_cast<int>(item->sDrugOp.emDrug);
            const bool hpMatch=hp && FarmDrugSupportsHp(drug);
            const bool otherMatch=(mp && FarmDrugSupportsMp(drug)) || (sp && FarmDrugSupportsSp(drug));
            const SNATIVEID realId=entry->sItemCustom.GetRealNativeID();
            const bool isPrimaryFarmPotion=(realId.wMainID==111 && realId.wSubID==12);
            const gsfarmgrant::Decision grant=isPrimaryFarmPotion
                ? gsfarmgrant::Unlimited
                : actor->GsFarmPotionDecision(entry->sItemCustom,now);
            if (grant==gsfarmgrant::Denied) { if(report) ++report->denied; continue; }
            if ((pass==0 && (!hpMatch || grant!=gsfarmgrant::Unlimited)) ||
                (pass==1 && (!hpMatch || grant==gsfarmgrant::Unlimited)) ||
                (pass==2 && (!otherMatch || hpMatch))) continue;
            if (report) ++report->matched;
            if (actor->IsCoolTime(entry->sItemCustom.GetNativeID())) { if(report) ++report->cooling; continue; }
            const WORD x=entry->wPosX, y=entry->wPosY;
            // false: obey the same action restrictions as ordinary manual potion use.
            // On success the call can erase the inventory entry, so return immediately.
            const auto result=actor->MsgReqInvenDrug(x,y,false);
            if (report) { report->lastResult=static_cast<long>(result); report->hpAfter=actor->m_sHP.nNow; }
            if (result==S_OK) { if(report) report->used=true; return true; }
            if (report) ++report->rejected;
        }
    }
    return false;
}
}
