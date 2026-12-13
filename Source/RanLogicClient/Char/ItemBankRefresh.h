#pragma once
#include <stdint.h>
#include <string>
#include <vector>
#include <utility>

namespace gsfeature {
// One ordered bank snapshot at a time. Checkout invalidations coalesce behind
// an outstanding read, so a pre-checkout response cannot be the final cache.
// Requests never destroy the displayed cache; only a complete successful
// response replaces it. The server completes rejected/failed reads explicitly.
class ItemBankRefresh {
public:
    typedef std::pair<std::string,uint32_t> Row;
    typedef std::vector<Row> Rows;
private:
    bool m_pending,m_again,m_requested,m_valid;
    uint32_t m_last,m_id;
    bool m_success;
    Rows m_rows;
public:
    ItemBankRefresh():m_id(0){Reset();}
    void Reset(){m_pending=m_again=m_requested=false;m_valid=true;m_last=0;m_success=false;m_rows.clear();}
    bool Pending()const{return m_pending;}
    uint32_t Id()const{return m_id;}
    bool Matches(uint32_t id)const{return m_pending&&id&&id==m_id;}
    bool Expire(uint32_t now){
        if(!m_pending||uint32_t(now-m_last)<15000u)return false;
        m_pending=m_again=m_requested=false;m_rows.clear();return true;
    }
    bool Request(uint32_t now,bool force){
        Expire(now);
        if(m_pending){if(force)m_again=true;return false;}
        if(!force && m_requested && uint32_t(now-m_last)<(m_success?5000u:1000u))return false;
        m_pending=m_requested=true;m_last=now;m_valid=true;m_rows.clear();
        if(!++m_id)++m_id;return true;
    }
    bool Add(const std::string& key,uint32_t item){
        if(!m_pending)return false;
        if(key.empty() || key.size()>30 || item==0xffffffffu){m_valid=false;return false;}
        for(Rows::const_iterator i=m_rows.begin();i!=m_rows.end();++i)if(i->first==key){
            if(i->second!=item)m_valid=false;
            return i->second==item;
        }
        m_rows.push_back(Row(key,item));return true;
    }
    void Reject(){m_valid=false;}
    bool Valid()const{return m_pending&&m_valid;}
    const Rows& Snapshot()const{return m_rows;}
    bool Finish(bool success,uint32_t now){
        if(!m_pending)return false;
        const bool again=m_again;m_pending=m_again=false;
        m_success=success;m_last=now; // Backoff starts at completion, even for a slow DB read.
        return again;
    }
};
}
