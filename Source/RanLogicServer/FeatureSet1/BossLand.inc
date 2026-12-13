#include "../Crow/GLMobScheduleManServer.h"
#include "../../RanLogic/FeatureSet1/BossState.h"
#include "../../RanLogic/FeatureSet1/BossCountdown.h"

namespace gsfeature {
inline void ReadBossSchedules(GLLandMan* land, GLMobScheduleManServer* schedules,
    DWORD request, DWORD layer, std::vector<BossRow>& rows)
{
    if (!schedules) return;
    DWORD slot=0;
    for (sc::SGLNODE<GLMobSchedule*>* node=schedules->GetMobSchList()->m_pHead;node;node=node->pNext,++slot) {
        GLMobSchedule* schedule=node->Data;
        if (!schedule) continue;
        SCROWDATA* crow=GLCrowDataMan::GetInstance().GetCrowData(schedule->m_CrowID);
        if (!crow || !crow->IsBoss()) continue;
        GLMobSchedule* timing=schedule;
        if(schedule->m_bGroub) {
            MAPMOBGROUB& groups=schedules->GetMobGroubMap();
            MAPMOBGROUB_ITER group=groups.find(schedule->m_CrowID.dwID);
            timing=group==groups.end()?NULL:SelectedBossSchedule(
                group->second.m_vecSchedule,group->second.m_dwRendGenIndex);
            // Points in this group are alternatives for ONE boss, not independent respawns.
            if(timing && schedule!=timing)continue;
        }
        BossRow row; row.request=request; row.map=land->GetBaseMapID(); row.boss=schedule->m_CrowID;
        row.layer=layer; row.slot=slot;
        GLCrow* live=land->GetCrow(schedule->m_dwGlobID);
        row.alive=BossActuallyAlive(schedule->m_bALive,live!=NULL,live?live->GetNowHP():0);
        // A zero countdown is not evidence that DropCrow actually succeeded.
        if (!row.alive && timing) {
            if (timing->GetUseRegenTimer()) { row.timed=ReadBossTimer(true,timing->m_fTimer,row.seconds); }
            else if (timing->GetUseRegenTimeStamp() && timing->m_nRegenHour>=0 && timing->m_nRegenHour<24
                && timing->m_nRegenMin>=0 && timing->m_nRegenMin<60) {
                // m_RegenTime is the LAST spawn, not a future deadline.
                CTime now=CTime::GetCurrentTime();
                CTime today(now.GetYear(),now.GetMonth(),now.GetDay(),timing->m_nRegenHour,timing->m_nRegenMin,0);
                for(int day=0;day<=7;++day){
                    CTime next=today+CTimeSpan(day,0,0,0);
                    __time64_t deadline=next.GetTime();
                    if(!timing->m_bDayOfWeek[next.GetDayOfWeek()-1] || deadline+60<=now.GetTime())continue;
                    __time64_t last=timing->m_RegenTime.GetTime();
                    if(last>=deadline && last<deadline+60)continue;
                    row.timed=TRUE;row.seconds=(float)(std::max)(__int64(0),deadline-now.GetTime());break;
                }
            }
        }
        strcpy_s(row.name,crow->GetName()); strcpy_s(row.skin,crow->GetSkinObjFile());
        row.hp=crow->m_dwHP; row.level=crow->m_wLevel; row.defense=crow->m_wDefense;
        bool first=true;
        for (size_t a=0;a<crow->m_vecCrowAttack.size();++a) {
            const SCROWATTACK& attack=crow->m_vecCrowAttack[a]; if (!attack.bUsed) continue;
            if (first) {row.damageMin=attack.sDamage.wLow;first=false;}
            row.damageMin=(std::min)(row.damageMin,DWORD(attack.sDamage.wLow));
            row.damageMax=(std::max)(row.damageMax,DWORD(attack.sDamage.wHigh));
        }
        bool moneyFirst=true;
        for (size_t g=0;g<crow->m_cGenItem.m_vecGenInfo.size();++g) {
            const SGENINFO& gen=crow->m_cGenItem.m_vecGenInfo[g]; if (gen.fProbability<=0) continue;
            for (size_t i=0;i<gen.vecGenItem.size();++i) {
                const SGENMONEY* money=dynamic_cast<const SGENMONEY*>(gen.vecGenItem[i].get());
                if (!money || money->fRate<=0) continue;
                if (moneyFirst) {row.moneyMin=money->dwMoney;moneyFirst=false;}
                row.moneyMin=(std::min)(row.moneyMin,money->dwMoney); row.moneyMax=(std::max)(row.moneyMax,money->dwMoney);
            }
        }
        rows.push_back(row);
    }
}
}

void GLLandMan::GsBossRows(DWORD request, std::vector<gsfeature::BossRow>& rows)
{
    for (MOB_SCH_MAN_MAP_ITER it=m_mapMobSchManRegen.begin();it!=m_mapMobSchManRegen.end();++it)
        gsfeature::ReadBossSchedules(this,it->second.get(),request,it->first,rows);
    DWORD once=0;
    for (MOB_SCH_MAN_LIST_ITER it=m_mapMobSchManOnce.begin();it!=m_mapMobSchManOnce.end();++it,++once)
        gsfeature::ReadBossSchedules(this,it->get(),request,0x80000000u|once,rows);
    for (size_t i=0;i<rows.size();++i) strcpy_s(rows[i].mapName,m_pGLGaeaServer->GetMapName(rows[i].map));
}
