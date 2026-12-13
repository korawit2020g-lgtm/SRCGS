#pragma once
#include <algorithm>
#include <set>
#include <string>
#include <vector>

namespace gsfeature {
// General-chat wire layout is unchanged. Reject overlong text, never resend stale text.
inline bool SetNoticeText(std::string& target, const std::string& text, size_t capacity) {
    if (text.empty() || text.size() >= capacity) { target.clear(); return false; }
    target = text;
    return true;
}
inline bool SetNoticeText(std::string& target, const char* text, size_t capacity) {
    if (!text) { target.clear(); return false; }
    return SetNoticeText(target, std::string(text), capacity);
}
inline std::string NoticeName(const char* name) {
    std::string result;
    if (name) for (size_t i = 0; name[i] && result.size() < 80; ++i)
        if (static_cast<unsigned char>(name[i]) >= 32 && name[i] != 127) result += name[i];
    return result.empty() ? "-" : result;
}
inline size_t NoticeRankLimit(int limit) { return limit < 1 ? 1 : (limit > 10 ? 10 : limit); }
struct FinalNoticeRow {
    unsigned int id, rank;
    std::string name;
    unsigned long long points, kills, deaths;
    FinalNoticeRow() : id(0), rank(0), points(0), kills(0), deaths(0) {}
};
inline bool FinalNoticeBefore(const FinalNoticeRow& a, const FinalNoticeRow& b) {
    if (a.rank != b.rank) return a.rank < b.rank;
    return a.id < b.id; // Preserve official ranks, including ties; stable output order only.
}
struct FinalScoreRow {
    unsigned int id, rank;
    std::string name;
    unsigned long long points, auth, captures;
    FinalScoreRow() : id(~0u), rank(0), points(0), auth(0), captures(0) {}
};
inline bool FinalScoreBefore(const FinalScoreRow& a, const FinalScoreRow& b) {
    if (a.rank != b.rank) return a.rank < b.rank;
    return a.id < b.id;
}
// Owned by the instance map: bounded memory, no process-global history or timer dedup.
class FinalNoticeState {
    std::vector<FinalNoticeRow> m_cdm;
    std::vector<FinalScoreRow> m_clubScores, m_countryScores;
    std::set<std::string> m_finished;
    std::vector<FinalScoreRow>* Scores(const char* event) {
        if (!event) return NULL;
        const std::string key(event);
        if (key == "ClubWar") return &m_clubScores;
        if (key == "CountryBattle") return &m_countryScores;
        return NULL;
    }
public:
    bool Claim(const char* event) { return m_finished.insert(event).second; }
    void AddScore(const char* event, const FinalScoreRow& row) {
        std::vector<FinalScoreRow>* rows = Scores(event);
        // Country ID zero is legitimate; the caller validates guild IDs separately.
        if (!rows || row.id == ~0u || !row.rank || row.rank > 10 || m_finished.count(event)) return;
        for (size_t i = 0; i < rows->size(); ++i)
            if ((*rows)[i].id == row.id) {
                (*rows)[i] = row;
                std::sort(rows->begin(), rows->end(), FinalScoreBefore);
                return;
            }
        rows->push_back(row);
        std::sort(rows->begin(), rows->end(), FinalScoreBefore);
        if (rows->size() > 10) rows->resize(10);
    }
    std::vector<FinalScoreRow> FinishScores(const char* event) {
        std::vector<FinalScoreRow> result;
        std::vector<FinalScoreRow>* rows = Scores(event);
        if (!rows || rows->empty() || !Claim(event)) return result;
        result.swap(*rows);
        return result;
    }
    void AddCdm(const FinalNoticeRow& row) {
        if (!row.id || row.id == ~0u || !row.rank || row.rank > 10 || m_finished.count("CDM")) return;
        for (size_t i = 0; i < m_cdm.size(); ++i)
            if (m_cdm[i].id == row.id) { m_cdm[i] = row; std::sort(m_cdm.begin(), m_cdm.end(), FinalNoticeBefore); return; }
        m_cdm.push_back(row);
        std::sort(m_cdm.begin(), m_cdm.end(), FinalNoticeBefore);
        if (m_cdm.size() > 10) m_cdm.resize(10);
    }
    std::vector<FinalNoticeRow> FinishCdm() {
        std::vector<FinalNoticeRow> result;
        // A late player's UI can run before results; do not consume the round yet.
        if (m_cdm.empty() || !Claim("CDM")) return result;
        result.swap(m_cdm);
        return result;
    }
};
}
