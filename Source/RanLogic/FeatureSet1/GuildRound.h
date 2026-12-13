#pragma once
#include <map>
#include <vector>
#include <string>
#include <algorithm>

namespace gsfeature {
struct GuildScore {
    unsigned int id;
    std::string name;
    unsigned long long kills, deaths;
    GuildScore() : id(0), kills(0), deaths(0) {}
};
inline bool GuildScoreBefore(const GuildScore& a, const GuildScore& b) {
    if (a.kills != b.kills) return a.kills > b.kills;
    if (a.deaths != b.deaths) return a.deaths < b.deaths;
    return a.id < b.id;
}
// Keep every real entrant, including entrants who leave before the result.
class GuildRound {
    std::map<unsigned int, GuildScore> m_players;
    bool m_finished;
public:
    GuildRound() : m_finished(false) {}
    void Clear() { m_players.clear(); m_finished = false; }
    void Observe(unsigned int player, unsigned int guild, const char* name,
        unsigned long long kills, unsigned long long deaths) {
        if (m_finished || !player || !guild || guild == ~0u || !name || !*name) return;
        GuildScore& score = m_players[player];
        if (!score.id) { score.id = guild; score.name = name; }
        score.kills = kills;
        score.deaths = deaths;
    }
    std::vector<GuildScore> Ranking() const {
        std::map<unsigned int, GuildScore> guilds;
        for (std::map<unsigned int, GuildScore>::const_iterator i = m_players.begin(); i != m_players.end(); ++i) {
            const GuildScore& player = i->second;
            GuildScore& guild = guilds[player.id];
            guild.id = player.id; guild.name = player.name;
            guild.kills += player.kills; guild.deaths += player.deaths;
        }
        std::vector<GuildScore> result;
        for (std::map<unsigned int, GuildScore>::const_iterator i = guilds.begin(); i != guilds.end(); ++i)
            result.push_back(i->second);
        std::sort(result.begin(), result.end(), GuildScoreBefore);
        return result;
    }
    std::vector<GuildScore> Finalize() {
        if (m_finished) return std::vector<GuildScore>();
        std::vector<GuildScore> result = Ranking();
        m_players.clear();
        m_finished = true;
        return result;
    }
};
}
