#pragma once
#include <algorithm>
#include <cstddef>
#include <map>
#include <vector>

namespace gsfeature {
// The visible catalog contains only positively confirmed scheduled-boss maps.
// Unknown maps are unverified, not classified as empty; show a separate loading/error status.
class BossMapFilter {
    enum Evidence { UNKNOWN, PRESENT, ABSENT };
    std::vector<unsigned long> m_candidates;
    std::map<unsigned long,Evidence> m_evidence;
public:
    void Reset(const std::vector<unsigned long>& candidates) {
        m_candidates.clear(); m_evidence.clear();
        for (size_t i=0;i<candidates.size();++i)
            if (std::find(m_candidates.begin(),m_candidates.end(),candidates[i])==m_candidates.end())
                m_candidates.push_back(candidates[i]);
    }
    const std::vector<unsigned long>& Candidates() const { return m_candidates; }
    bool Confirm(unsigned long map,bool known,bool hasBoss) {
        if (std::find(m_candidates.begin(),m_candidates.end(),map)==m_candidates.end()) return false;
        // An inconclusive refresh does not overwrite previously confirmed evidence.
        if (known) m_evidence[map]=hasBoss?PRESENT:ABSENT;
        return true;
    }
    std::vector<unsigned long> Visible() const {
        std::vector<unsigned long> result;
        for (size_t i=0;i<m_candidates.size();++i) {
            std::map<unsigned long,Evidence>::const_iterator evidence=m_evidence.find(m_candidates[i]);
            if (evidence!=m_evidence.end() && evidence->second==PRESENT) result.push_back(m_candidates[i]);
        }
        return result;
    }
    size_t UnknownCount() const {
        size_t count=0;
        for(size_t i=0;i<m_candidates.size();++i)
            if(m_evidence.find(m_candidates[i])==m_evidence.end())++count;
        return count;
    }
};
inline bool AcceptBossMapReply(bool waiting,unsigned long expectedRequest,unsigned long expectedMap,
    unsigned long request,unsigned long map) {
    return waiting && request==expectedRequest && map==expectedMap;
}
inline unsigned long ChooseBossMap(const std::vector<unsigned long>& visible,
    unsigned long current,unsigned long none) {
    if (std::find(visible.begin(),visible.end(),current)!=visible.end()) return current;
    return visible.empty()?none:visible[0];
}
}
