#pragma once
#include "AnnouncementSettings.h"
#include "AnnouncementText.h"
#include "../../SigmaCore/Log/LogMan.h"
#include "../../RanLogic/FeatureSet1/GuildRound.h"
#include "../../RanLogic/FeatureSet1/ThaiText.h"
#include "../../RanLogic/Msg/GLContrlServerMsg.h"
#include "../../RanLogic/GLogicDataMan.h"
#include "../../SigmaCore/String/StringFormat.h"
#include "../FieldServer/GLGaeaServer.h"
#include "../Character/GLChar.h"
#include "../Club/GLClubField.h"

namespace gsfeature {
inline void Announce(GLGaeaServer* server, const std::string& text) {
    if (!server || text.empty()) return;
    GLMSG::SNET_SERVER_GENERALCHAT notice;
    if (!notice.SETTEXT(text)) { sc::writeLogError("[GS_ANNOUNCE] rejected_invalid_text"); return; }
    msgpack::sbuffer buffer; msgpack::pack(buffer, notice);
    server->SENDTOAGENT(NET_MSG_SERVER_GENERALCHAT, buffer);
    sc::writeLogInfo(sc::string::format("[GS_ANNOUNCE] queued bytes=%1%", text.size()));
}
inline void Observe(GuildRound& round, GLChar* player, unsigned long long kills, unsigned long long deaths) {
    if (!player || player->GetClubDbNum() == CLUB_NULL) return;
    std::tr1::shared_ptr<GLClubField> guild = player->GetMyClub();
    if (guild) round.Observe(player->CharDbNum(), player->GetClubDbNum(), guild->Name(), kills, deaths);
}
inline void AnnounceRanking(GLGaeaServer* server, const char* eventName, GuildRound& round) {
    std::vector<GuildScore> result = round.Finalize();
    if (!NoticeSettings().eventRanking) return;
    for (size_t i = 0; i < result.size() && i < NoticeSettings().maxRanks; ++i) {
        const GuildScore& guild = result[i];
        Announce(server, RankNotice(eventName, static_cast<unsigned int>(i + 1), guild.name.c_str(), 0, guild.kills, guild.deaths, false));
    }
}
inline void AnnounceEnchant(GLGaeaServer* server, const char* character, SNATIVEID item, unsigned int grade) {
    const SITEM* data = GLogicData::GetInstance().GetItem(item);
    if (data) Announce(server, sc::string::format(Thai(L"\u0e15\u0e31\u0e27\u0e25\u0e30\u0e04\u0e23 %1% \u0e15\u0e35\u0e1a\u0e27\u0e01\u0e44\u0e2d\u0e40\u0e17\u0e47\u0e21 %2% \u0e2a\u0e33\u0e40\u0e23\u0e47\u0e08 +%3%"), character, data->GetName(), grade));
}
inline void AnnounceCraft(GLGaeaServer* server, const char* character, SNATIVEID item, bool success) {
    const SITEM* data = GLogicData::GetInstance().GetItem(item);
    if (data) Announce(server, sc::string::format(Thai(L"\u0e15\u0e31\u0e27\u0e25\u0e30\u0e04\u0e23 %1% \u0e1c\u0e2a\u0e21 %2% %3%"), character, data->GetName(),
        success ? Thai(L"\u0e2a\u0e33\u0e40\u0e23\u0e47\u0e08") : Thai(L"\u0e25\u0e49\u0e21\u0e40\u0e2b\u0e25\u0e27")));
}
inline void AnnounceRandomBox(GLGaeaServer* server, const char* character, SNATIVEID box, SNATIVEID reward) {
    if (!NoticeSettings().randomBox) return;
    const SITEM* boxData = GLogicData::GetInstance().GetItem(box);
    const SITEM* rewardData = GLogicData::GetInstance().GetItem(reward);
    if (boxData && rewardData) Announce(server, RandomBoxNotice(character, boxData->GetName(), rewardData->GetName(), rewardData->GETAPPLYNUM()));
}
}
