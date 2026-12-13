#pragma once
#include "Announcements.h"

namespace gsfeature {
inline void ObserveInstanceScore(FinalNoticeState& state, const char* key, unsigned int id,
    unsigned int rank, const char* name, unsigned long long points, unsigned long long auth,
    unsigned long long captures) {
    if (!NoticeSettings().eventRanking) return;
    if (key && std::string(key) == "ClubWar" && !id) return;
    FinalScoreRow row;
    row.id = id; row.rank = rank; row.name = NoticeName(name);
    row.points = points; row.auth = auth; row.captures = captures;
    state.AddScore(key, row);
}
inline void AnnounceInstanceScores(GLGaeaServer* server, FinalNoticeState& state,
    const char* key, const char* label, const char* dungeon) {
    if (!server || !NoticeSettings().eventRanking) return;
    std::vector<FinalScoreRow> rows = state.FinishScores(key);
    std::string event = NoticeName(label) + " - " + NoticeName(dungeon);
    for (size_t i = 0; i < rows.size() && i < NoticeSettings().maxRanks; ++i) {
        const FinalScoreRow& row = rows[i];
        if (row.rank > NoticeSettings().maxRanks) continue;
        Announce(server, ScoreNotice(event.c_str(), row.rank, row.name.c_str(),
            static_cast<long long>(row.points), static_cast<long long>(row.auth), static_cast<long long>(row.captures)));
    }
}
inline std::string NoticeGuildName(GLGaeaServer* server, unsigned int id) {
    std::tr1::shared_ptr<GLClubField> guild = server->GetClub(id);
    return guild ? NoticeName(guild->Name()) : sc::string::format("Guild #%1%", id);
}
inline void AnnounceInstanceCdm(GLGaeaServer* server, FinalNoticeState& state) {
    std::vector<FinalNoticeRow> result = state.FinishCdm();
    if (!NoticeSettings().eventRanking) return;
    for (size_t i = 0; i < result.size() && i < NoticeSettings().maxRanks; ++i) {
        const FinalNoticeRow& row = result[i];
        Announce(server, RankNotice("CDM", row.rank, row.name.c_str(), row.points, row.kills, row.deaths, true));
    }
}
inline void AnnounceInstanceGuildScore(GLGaeaServer* server, const char* event, unsigned int rank,
    unsigned int id, int points, int auth, int captures) {
    if (!NoticeSettings().eventRanking || !id || id == ~0u || rank > NoticeSettings().maxRanks) return;
    Announce(server, ScoreNotice(event, rank, NoticeGuildName(server, id).c_str(), points, auth, captures));
}
}
