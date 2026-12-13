#include "GsHuntLootRules.h"
#include "../../RanLogic/Msg/GLContrlInvenMsg.h"
#include <algorithm>
#include <set>
#include <vector>

namespace
{
using gshuntloot::Attempt;

DWORD ReadHuntLootValue(const char* text, DWORD limit)
{
    if (!text || !*text) return 0;
    ULONGLONG value = 0;
    for (const char* c = text; *c; ++c)
    {
        if (*c < '0' || *c > '9') return 0;
        value = value * 10 + (*c - '0');
        if (value > limit) return 0;
    }
    return static_cast<DWORD>(value);
}

DWORD ReadHuntLootId(const char* file, const char* section, const char* key)
{
    char text[16] = {};
    const DWORD size = GetPrivateProfileStringA(section, key, "", text, sizeof(text), file);
    return size && size < sizeof(text)-1 ? ReadHuntLootValue(text, 0x7FFFFFFFUL) : 0;
}

bool HuntLootMapId(char* text, SNATIVEID& map)
{
    char* slash = strchr(text, '/');
    if (!slash || slash == text || !slash[1]) return false;
    *slash++ = 0;
    const DWORD mid = ReadHuntLootValue(text, 0xFFFE);
    const DWORD sid = ReadHuntLootValue(slash, 0xFFFE);
    if ((!mid && strcmp(text, "0")) || (!sid && strcmp(slash, "0"))) return false;
    map = SNATIVEID(static_cast<WORD>(mid), static_cast<WORD>(sid));
    return map != SNATIVEID(22, 0);
}

struct HuntLootActor
{
    DWORD character, user, gaea, slot;
    SNATIVEID map;
    std::vector<Attempt> attempts;

    HuntLootActor(DWORD c, DWORD u)
        : character(c), user(u), gaea(GAEAID_NULL), slot(GAEAID_NULL), map(false) {}
};

struct HuntLootConfig
{
    std::vector<HuntLootActor> actors;
    std::set<DWORD> maps;
    ULONGLONG nextScan;

    HuntLootConfig() : nextScan(0)
    {
        char executable[MAX_PATH] = {};
        DWORD length = GetModuleFileNameA(NULL, executable, MAX_PATH);
        if (!length || length >= MAX_PATH) return;
        std::string file(executable);
        const size_t slash = file.find_last_of("\\/");
        if (slash == std::string::npos) return;
        file.resize(slash + 1);
        file += "GSAIClone.ini";
        if (ReadHuntLootId(file.c_str(), "HuntParty", "Enabled") != 1 ||
            ReadHuntLootId(file.c_str(), "HuntLoot", "Enabled") != 1) return;

        for (unsigned i = 1; i <= 16; ++i)
        {
            char characterKey[24] = {}, accountKey[24] = {}, mapKey[24] = {}, text[24] = {};
            sprintf_s(characterKey, "Character%u", i);
            sprintf_s(accountKey, "User%u", i);
            sprintf_s(mapKey, "Map%u", i);
            DWORD character = ReadHuntLootId(file.c_str(), "HuntParty", characterKey);
            DWORD user = ReadHuntLootId(file.c_str(), "HuntParty", accountKey);
            if (character && user)
            {
                const auto duplicate = std::find_if(actors.begin(), actors.end(),
                    [character](const HuntLootActor& row) { return row.character == character; });
                if (duplicate != actors.end())
                {
                    actors.clear();
                    sc::writeLogError("[GS_HUNT_LOOT] duplicate Character in GSAIClone.ini");
                    return;
                }
                actors.emplace_back(character, user);
            }
            DWORD size = GetPrivateProfileStringA("HuntLoot", mapKey, "", text, sizeof(text), file.c_str());
            SNATIVEID map(false);
            if (size && size < sizeof(text)-1 && HuntLootMapId(text, map)) maps.insert(map.dwID);
        }
        sc::writeLogInfo(sc::string::format("[GS_HUNT_LOOT] configured characters=%1% maps=%2%",
            actors.size(), maps.size()));
    }
};

bool HuntLootOwnItem(CItemDrop* item, DWORD owner)
{
    return item && gshuntloot::OwnReservation(item->sItemCustom.cGenType == EMGEN_MOB,
        item->emGroup == EMGROUP_ONE, item->bLock, item->dwHoldGID, owner, GAEAID_NULL);
}

bool HuntLootOwnMoney(CMoneyDrop* money, DWORD owner)
{
    return money && gshuntloot::OwnReservation(money->bDropMonster && money->lnAmount > 0,
        money->emGroup == EMGROUP_ONE, false, money->dwHoldGID, owner, GAEAID_NULL);
}

bool HuntLootStillPresent(GLLandMan& land, const Attempt& attempt)
{
    if (attempt.money)
    {
        CMoneyDrop* money = land.GetDropMoney(attempt.id);
        return money && gshuntloot::SameDrop(attempt, true, money->dwGlobID, money->fAge);
    }
    CItemDrop* item = land.GetDropItem(attempt.id);
    return item && gshuntloot::SameDrop(attempt, false, item->dwGlobID, item->fAge);
}

void HuntLootConsider(const HuntLootActor& row, const D3DXVECTOR3& position, const D3DXVECTOR3& target,
    bool money, DWORD id, float age, float& bestDistance, Attempt& best, bool& found)
{
    const D3DXVECTOR3 delta = position - target;
    const float distance = D3DXVec3LengthSq(&delta);
    if (!std::isfinite(age) || age < 0.f || !gshuntloot::WithinRange(distance, bestDistance)) return;
    const auto tried = std::find_if(row.attempts.begin(), row.attempts.end(), [=](const Attempt& attempt) {
        return gshuntloot::SameDrop(attempt, money, id, age);
    });
    if (tried != row.attempts.end()) return;
    bestDistance = distance;
    best = Attempt{money, id, age};
    found = true;
}

void HuntLootTryPickup(HuntLootActor& row, GLChar& character, GLLandMan& land)
{
    const DWORD owner = character.GetGaeaID();
    const SNATIVEID map = land.GetGaeaMapID();
    if (row.gaea != owner || row.slot != character.ClientSlot() || row.map != map)
    {
        row.gaea = owner;
        row.slot = character.ClientSlot();
        row.map = map;
        row.attempts.clear();
    }
    row.attempts.erase(std::remove_if(row.attempts.begin(), row.attempts.end(),
        [&](const Attempt& attempt) { return !HuntLootStillPresent(land, attempt); }), row.attempts.end());
    if (row.attempts.size() >= 64) return;

    const D3DXVECTOR3 position = character.GetPosition();
    if (!std::isfinite(position.x) || !std::isfinite(position.y) || !std::isfinite(position.z) ||
        std::fabs(position.x) > 100000000.f || std::fabs(position.z) > 100000000.f) return;
    const int range = character.GETBODYRADIUS() + 21; // Same native non-pet take radius.
    float bestDistance = static_cast<float>(range) * range;
    const int x = static_cast<int>(position.x), z = static_cast<int>(position.z);
    BOUDRECT box(x + range + 1, z + range + 1, x - range - 1, z - range - 1);
    LANDQUADTREE* tree = land.GetLandTree();
    if (!tree || !tree->GetRootNode()) return;

    LANDQUADNODE* nodes = NULL;
    tree->FindNodes(box, tree->GetRootNode(), &nodes);
    bool found = false;
    Attempt best = {};
    unsigned itemChecks = 0, moneyChecks = 0;
    for (auto* node = nodes; node && (itemChecks < 128 || moneyChecks < 128); node = node->pFindNext)
    {
        if (!node->pData) continue;
        for (auto* next = node->pData->m_ItemList.m_pHead; next && itemChecks < 128; next = next->pNext)
        {
            ++itemChecks;
            CItemDrop* item = next->Data;
            if (!HuntLootOwnItem(item, owner) || item->sMapID != map) continue;
            const SITEM* definition = GLogicData::GetInstance().GetItem(item->sItemCustom.GetNativeID());
            if (!definition || definition->sBasicOp.emItemType == ITEM_QITEM || item->sItemCustom.IsEvent()) continue;
            HuntLootConsider(row, position, item->vPos, false, item->dwGlobID, item->fAge, bestDistance, best, found);
        }
        for (auto* next = node->pData->m_MoneyList.m_pHead; next && moneyChecks < 128; next = next->pNext)
        {
            ++moneyChecks;
            CMoneyDrop* money = next->Data;
            if (HuntLootOwnMoney(money, owner) && money->sMapID == map)
                HuntLootConsider(row, position, money->vPos, true, money->dwGlobID, money->fAge, bestDistance, best, found);
        }
    }
    if (!found) return;

    // Finish cell traversal before the native handler can remove a drop or touch its cell lists.
    row.attempts.push_back(best);
    GLMSG::SNETPC_REQ_FIELD_TO_INVEN request;
    request.emCrow = best.money ? CROW_MONEY : CROW_ITEM;
    request.dwID = best.id;
    const HRESULT result = character.MsgReqFieldToInven(&request);
    if (FAILED(result))
        sc::writeLogDebug(sc::string::format("[GS_HUNT_LOOT] native_rejected cha=%1% id=%2% money=%3%",
            row.character, best.id, best.money));
}

void UpdateHuntLoot(GLGaeaServer& server)
{
    static HuntLootConfig config;
    if (config.actors.empty() || config.maps.empty() || server.IsInstance() ||
        server.IsReserveServerStop() || !server.IsGenItemHold() || !GLUseFeatures::GetInstance().IsUsingMacro()) return;
    const ULONGLONG now = GetTickCount64();
    if (now < config.nextScan) return;
    config.nextScan = now + 750;

    for (auto& row : config.actors)
    {
        GLChar* character = server.GetCharByDbNum(row.character);
        if (!character || character->IsGsFake() || character->ClientSlot() == GAEAID_NULL ||
            character->GetUserID() != row.user || character->UserLevel() != USER_COMMON ||
            !character->IsValidBody() || !character->IsActState(EM_ACT_MACROMODE) ||
            character->GetAction() != GLAT_IDLE || character->m_bOffVend || character->IsPrivateMarketOpen() ||
            character->m_sTrade.Valid() || character->m_sCONFTING.IsCONFRONTING() ||
            character->HaveHoldItem()) continue;

        GLLandMan* land = character->GetLandMan();
        if (!land || land->IsInstantMap() || land->GetScriptInstance() ||
            (land->GetFactionManager() && land->GetFactionManager()->getNFaction()) ||
            land->m_bGuidBattleMap || land->m_bGuidBattleMapHall ||
            land->m_bClubDeathMatchMap || land->m_bClubDeathMatchMapHall) continue;

        const SNATIVEID map = character->GetCurrentMap().getBaseMapID();
        if (!config.maps.count(map.dwID)) continue;
        const SMAPNODE* node = server.FindMapNode(map);
        if (node && node->IsMacroUsable() && !node->IsCaptureTheField())
            HuntLootTryPickup(row, *character, *land);
    }
}
}
