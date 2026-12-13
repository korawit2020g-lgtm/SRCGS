#pragma once
#include "../../RanLogic/GLogicDataMan.h"
#include "../../SigmaCore/Log/LogMan.h"
#include "../../SigmaCore/Math/SeqUniqueGuid.h"
#include "../../RanLogic/Item/GLItemMan.h"
#include <array>

namespace gsfake {
inline void SanitizeLoadoutAddons(SITEMCUSTOM& item)
{
    for (DWORD addon = 0; addon < SITEMCUSTOM_ADDON::ADDON_SIZE; ++addon) {
        const DWORD type = static_cast<DWORD>(item.sAddonInfo.m_sADDON[addon].emTYPE);
        if (type < EMADD_SIZE) continue;
        static volatile LONG reported = 0;
        if (::InterlockedCompareExchange(&reported, 0, 0) < 32 &&
            ::InterlockedIncrement(&reported) <= 32) {
            const SNATIVEID id = item.GetNativeID();
            char message[256];
            _snprintf_s(message, sizeof(message), _TRUNCATE,
                "[GS_FAKE_ITEM] item=%u/%u addon=%lu type=%lu action=clear_invalid",
                unsigned(id.Mid()), unsigned(id.Sid()), addon, type);
            sc::writeLogWarn(std::string(message));
        }
        // Preserve the item, upgrades and every valid option. No persistent data is changed.
        item.sAddonInfo.m_sADDON[addon] = ITEM::SADDON();
    }
}

// Eight active classes; Shaper/ETC remain excluded while their assets are disabled.
inline EMCHARINDEX MixedClassIndex(EMCHARCLASS source, DWORD sequence)
{
    static const EMCHARINDEX male[]={GLCI_FIGHTER_M,GLCI_ARMS_M,GLCI_ARCHER_M,GLCI_SPIRIT_M,
        GLCI_EXTREME_M,GLCI_SCIENTIST_M,GLCI_ASSASSIN_M,GLCI_TRICKER_M};
    static const EMCHARINDEX female[]={GLCI_FIGHTER_W,GLCI_ARMS_W,GLCI_ARCHER_W,GLCI_SPIRIT_W,
        GLCI_EXTREME_W,GLCI_SCIENTIST_W,GLCI_ASSASSIN_W,GLCI_TRICKER_W};
    return (source&GLCC_WOMAN)?female[sequence%8]:male[sequence%8];
}

inline int LoadoutClass(EMCHARINDEX index)
{
    switch(index){
    case GLCI_FIGHTER_M: case GLCI_FIGHTER_W: return 0;
    case GLCI_ARMS_M: case GLCI_ARMS_W: return 1;
    case GLCI_ARCHER_M: case GLCI_ARCHER_W: return 2;
    case GLCI_SPIRIT_M: case GLCI_SPIRIT_W: return 3;
    case GLCI_EXTREME_M: case GLCI_EXTREME_W: return 4;
    case GLCI_SCIENTIST_M: case GLCI_SCIENTIST_W: return 5;
    case GLCI_ASSASSIN_M: case GLCI_ASSASSIN_W: return 6;
    case GLCI_TRICKER_M: case GLCI_TRICKER_W: return 7;
    default: return -1;
    }
}

inline const SITEM* LoadoutItem(const SCHARDATA2& data, SNATIVEID id, EMSUIT suit)
{
    const SITEM* item=GLogicData::GetInstance().GetItem(id);
    if(!item || item->sSuitOp.emSuit!=suit || item->sBasicOp.emItemType!=ITEM_SUIT)return NULL;
    const auto& basic=item->sBasicOp;
    const EMBRIGHT alignment=data.m_nBright<0?BRIGHT_DARK:BRIGHT_LIGHT;
    return (basic.dwReqCharClass&data.m_emClass) && (basic.dwReqSchool&index2school(data.m_wSchool)) &&
        (basic.emReqBright==BRIGHT_BOTH || basic.emReqBright==alignment) &&
        !basic.dwReqContribution && !basic.wReqActPointDW &&
        basic.wReqLevelDW<=data.m_wLevel && (!basic.wReqLevelUP || data.m_wLevel<=basic.wReqLevelUP) ? item : NULL;
}

inline void EquipLoadoutItem(SCHARDATA2& data, EMSLOT slot, const SITEM& item, BYTE upgrade)
{
    const auto& basic=item.sBasicOp;
    const auto& need=basic.sReqStats;
    auto& stats=data.m_sStats;
    stats.wPow=(std::max)(stats.wPow,need.wPow);
    stats.wStr=(std::max)(stats.wStr,need.wStr);
    stats.wSpi=(std::max)(stats.wSpi,need.wSpi);
    stats.wDex=(std::max)(stats.wDex,need.wDex);
    stats.wInt=(std::max)(stats.wInt,need.wInt);
    stats.wSta=(std::max)(stats.wSta,need.wSta);
    auto& melee=data.m_powerAttribute[SKILL::EMAPPLY_MELEE];
    auto& ranged=data.m_powerAttribute[SKILL::EMAPPLY_RANGE];
    if(melee<basic.wReqPA)melee=basic.wReqPA;
    if(ranged<basic.wReqSA)ranged=basic.wReqSA;

    SITEMCUSTOM equipped(basic.sNativeID);
    SanitizeLoadoutAddons(equipped);
    if(item.sSuitOp.emSuit==SUIT_HANDHELD)equipped.cDAMAGE=upgrade;
    else equipped.cDEFENSE=static_cast<BYTE>((std::min)(WORD(9),basic.wGradeDefense));
    data.m_PutOnItems[slot]=equipped;
}

inline void EquipActiveAmmo(SCHARDATA2& data,int job,bool secondary)
{
    const EMITEM_TYPE type=job==2?ITEM_ARROW:job==3?ITEM_CHARM:job==5?ITEM_BULLET:ITEM_NSIZE;
    if(type==ITEM_NSIZE)return;
    // Resolve real consumables once, then revalidate the native record before using the cache.
    static SNATIVEID cached[3];static bool searched[3]={false,false,false};
    const int key=job==2?0:job==3?1:2;
    if(!searched[key]) {
        searched[key]=true;cached[key]=NATIVEID_NULL();
        GLItemMan& items=GLItemMan::GetInstance();
        for(WORD main=0;main<items.GetMaxMid() && cached[key]==NATIVEID_NULL();++main)
            for(WORD sub=0;sub<items.GetMaxSid();++sub) {
                const SITEM* item=items.GetItem(main,sub);
                if(item && item->sBasicOp.emItemType==type && item->sDrugOp.GetPileNum()>0 &&
                   item->sBasicOp.wReqLevelDW<=data.m_wLevel &&
                   (!item->sBasicOp.dwReqCharClass || (item->sBasicOp.dwReqCharClass&data.m_emClass))) {
                    cached[key]=item->sBasicOp.sNativeID;break;
                }
            }
    }
    const SITEM* item=GLogicData::GetInstance().GetItem(cached[key]);
    if(!item || item->sBasicOp.emItemType!=type)return;
    SITEMCUSTOM ammunition(item->sBasicOp.sNativeID);SanitizeLoadoutAddons(ammunition);
    ammunition.wTurnNum=static_cast<WORD>((std::min)(DWORD(65535),item->sDrugOp.GetPileNum()));
    data.m_PutOnItems[secondary?SLOT_LHAND_S:SLOT_LHAND]=ammunition;
}

inline void EquipCombatLoadout(SCHARDATA2& data, EMCHARINDEX index, bool secondary, DWORD actor)
{
    const int job=LoadoutClass(index);
    if(job<0)return;
    // Lv245 set, in class order Fighter, Arms, Archer, Spirit, Extreme, Scientist, Assassin, Tricker.
    const WORD armorSub=job==7?128:WORD(106+job);
    const SNATIVEID armor[]={SNATIVEID(308,WORD(20+job)),SNATIVEID(310,armorSub),SNATIVEID(311,armorSub),
        SNATIVEID(313,armorSub),SNATIVEID(312,armorSub)};
    const EMSLOT slots[]={SLOT_HEADGEAR,SLOT_UPPER,SLOT_LOWER,SLOT_HAND,SLOT_FOOT};
    const EMSUIT suits[]={SUIT_HEADGEAR,SUIT_UPPER,SUIT_LOWER,SUIT_HAND,SUIT_FOOT};
    for(unsigned i=0;i<5;++i){
        const SITEM* item=LoadoutItem(data,armor[i],suits[i]);
        if(item && item->sBasicOp.wReqLevelDW>=235)EquipLoadoutItem(data,slots[i],*item,0);
    }
    const SNATIVEID accessories[]={SNATIVEID(306,200),SNATIVEID(306,114),SNATIVEID(306,41),SNATIVEID(306,43)};
    const EMSLOT accessorySlots[]={SLOT_NECK,SLOT_WRIST,SLOT_RFINGER,SLOT_LFINGER};
    const EMSUIT accessorySuits[]={SUIT_NECK,SUIT_WRIST,SUIT_FINGER,SUIT_FINGER};
    for(unsigned i=0;i<4;++i){
        const SITEM* item=LoadoutItem(data,accessories[i],accessorySuits[i]);
        if(item && item->sBasicOp.wReqLevelDW>=235)EquipLoadoutItem(data,accessorySlots[i],*item,0);
    }

    // Mechanical designs exist for Fighter, Arms, Spirit and Extreme.
    // The other classes use their native Flame weapons.
    const SNATIVEID weapons[]={SNATIVEID(363,2),SNATIVEID(363,6),SNATIVEID(320,49),SNATIVEID(116,47),
        SNATIVEID(363,4),SNATIVEID(320,57),SNATIVEID(320,60),SNATIVEID(320,67)};
    const SITEM* weapon=LoadoutItem(data,weapons[job],SUIT_HANDHELD);
    if(weapon) {
        EquipLoadoutItem(data,secondary?SLOT_RHAND_S:SLOT_RHAND,*weapon,BYTE(7+actor%3));
        data.m_PutOnItems[secondary?SLOT_LHAND_S:SLOT_LHAND]=SITEMCUSTOM(NATIVEID_NULL());
        EquipActiveAmmo(data,job,secondary);
    }
}
inline void PreparePersistentLoadout(SCHARDATA2& data,EMCHARINDEX index,bool secondary,DWORD actor)
{
    std::array<SITEMCUSTOM,SLOT_TSIZE> stored;
    for(int slot=0;slot<SLOT_TSIZE;++slot)stored[slot]=data.m_PutOnItems[slot];
    EquipCombatLoadout(data,index,secondary,actor);
    for(int slot=0;slot<SLOT_TSIZE;++slot) {
        SITEMCUSTOM& item=data.m_PutOnItems[slot];
        if(stored[slot].GetNativeID()!=NATIVEID_NULL())item=stored[slot];
        else if(item.GetNativeID()!=NATIVEID_NULL()) {
            sc::SeqUniqueGUID::Instance()->getGUID(item.guid);
            item.SetDbState(db::DB_INSERT,true);
        }
        if(item.GetNativeID()!=NATIVEID_NULL())SanitizeLoadoutAddons(item);
    }
}

}
