#include "../Land/GLLandMan.h"
#include "../../RanLogic/Crow/GLCrowDataMan.h"
#include <set>

// Raw map templates are not ticked and their schedule state is not authoritative.
static bool GsBossLandAvailable(const GLLandMan* land)
{
    return land && land->IsInit() && !land->isRawDataMap();
}

BOOL GLGaeaServer::MsgGsBossRequest(DWORD slot,DWORD gaea,NET_MSG_GENERIC* packet)
{
    GLChar* player=GetChar(gaea);
    if (!player || player->ClientSlot()!=slot || !packet ||
        (packet->Size()!=sizeof(gsfeature::BossRequest) && packet->Size()!=sizeof(gsfeature::BossMapRequest))) return FALSE;
    gsfeature::BossRequest* req=static_cast<gsfeature::BossRequest*>(packet);
    SNATIVEID current=player->GetCurrentMap().getBaseMapID();
    SNATIVEID map=req->map==NATIVEID_NULL()?current:req->map;
    GLLandMan* land=(map==current)?GetLand(player->GetCurrentMap()):GetLand(map);
    if (packet->Size()==sizeof(gsfeature::BossMapRequest)) {
        if (static_cast<gsfeature::BossMapRequest*>(packet)->version!=1) return FALSE;
        gsfeature::BossMapReply reply; reply.request=req->request; reply.map=map;
        // Use the same scheduled-boss eligibility as the full Boss View list, not live mobs.
        // Missing/unloaded lands are unknown, not proof that the map has no bosses.
        if (GsBossLandAvailable(land)) {
            std::vector<gsfeature::BossRow> configured;
            land->GsBossRows(req->request,configured);
            reply.known=TRUE; reply.hasBoss=!configured.empty();
        }
        SENDTOCLIENT(slot,&reply); return TRUE;
    }
    // No list terminator means unavailable, never an authoritative empty map.
    if (!GsBossLandAvailable(land)) {
        sc::writeLogInfo(sc::string::format("[GS_BOSS_VIEW] list_unknown map=%1%/%2% land=%3% init=%4% raw=%5%",
            map.Mid(),map.Sid(),land!=NULL,land?land->IsInit():0,land?land->isRawDataMap():0));
        return TRUE;
    }
    std::vector<gsfeature::BossRow> rows;
    land->GsBossRows(req->request,rows);
    sc::writeLogInfo(sc::string::format("[GS_BOSS_VIEW] list map=%1%/%2% current=%3%/%4% rows=%5%",
        map.Mid(),map.Sid(),current.Mid(),current.Sid(),rows.size()));
    for (size_t i=0;i<rows.size();++i) SENDTOCLIENT(slot,&rows[i]);
    gsfeature::BossEnd end; end.request=req->request; end.map=map;
    SENDTOCLIENT(slot,&end); return TRUE;
}

BOOL GLGaeaServer::MsgGsBossDrops(DWORD slot,DWORD gaea,NET_MSG_GENERIC* packet)
{
    GLChar* player=GetChar(gaea);
    if (!player || player->ClientSlot()!=slot || !packet || packet->Size()!=sizeof(gsfeature::BossDropRequest)) return FALSE;
    gsfeature::BossDropRequest* req=static_cast<gsfeature::BossDropRequest*>(packet);
    SNATIVEID current=player->GetCurrentMap().getBaseMapID();
    GLLandMan* land=req->map==current?GetLand(player->GetCurrentMap()):GetLand(req->map);
    // An unavailable raw/missing template cannot provide authoritative boss drops.
    if (!GsBossLandAvailable(land)) {
        sc::writeLogInfo(sc::string::format("[GS_BOSS_VIEW] drops_unknown map=%1%/%2% land=%3% init=%4% raw=%5%",
            req->map.Mid(),req->map.Sid(),land!=NULL,land?land->IsInit():0,land?land->isRawDataMap():0));
        return TRUE;
    }
    std::vector<gsfeature::BossRow> rows; land->GsBossRows(req->request,rows);
    bool listed=false; for (size_t i=0;i<rows.size();++i) if(rows[i].boss==req->boss) listed=true;
    const SCROWDATA* crow=listed?GLCrowDataMan::GetInstance().GetCrowData(req->boss):NULL;
    std::set<DWORD> ids;
    if (crow) for (size_t g=0;g<crow->m_cGenItem.m_vecGenInfo.size();++g) {
        const SGENINFO& gen=crow->m_cGenItem.m_vecGenInfo[g]; if (gen.fProbability<=0) continue;
        for (size_t i=0;i<gen.vecGenItem.size();++i) {
            const SGENITEMBASE* item=gen.vecGenItem[i].get(); if (!item || item->fRate<=0) continue;
            const SGENITEMID* native=dynamic_cast<const SGENITEMID*>(item);
            const SGENQITEMID* quest=dynamic_cast<const SGENQITEMID*>(item);
            const SGENITEMSPEC* spec=dynamic_cast<const SGENITEMSPEC*>(item);
            const SGENITEMSPECSKILLFACT* skill=dynamic_cast<const SGENITEMSPECSKILLFACT*>(item);
            if (native) ids.insert(native->sItemID.Id());
            if (quest) ids.insert(quest->sQItemID.Id());
            DWORD specId=spec?spec->dwSpecID:skill?skill->dwSpecID:UINT_MAX;
            if (specId<GLItemMan::SPECID_NUM) {
                const GLItemMan::SGENITEMS& entries=GLItemMan::GetInstance().GetGenSpecItems(specId);
                for (size_t n=0;n<entries.m_vecItems.size();++n) ids.insert(entries.m_vecItems[n].Id());
            }
        }
    }
    gsfeature::BossDrops drops; drops.request=req->request; drops.map=req->map; drops.boss=req->boss;
    for (std::set<DWORD>::const_iterator it=ids.begin();it!=ids.end();++it) {
        SNATIVEID id; id.dwID=*it; if (!GLogicData::GetInstance().GetItem(id)) continue;
        if (drops.count==gsfeature::DROP_PAGE_SIZE) {SENDTOCLIENT(slot,&drops);drops.count=0;}
        drops.items[drops.count++]=id;
    }
    drops.last=TRUE; SENDTOCLIENT(slot,&drops); return TRUE;
}
