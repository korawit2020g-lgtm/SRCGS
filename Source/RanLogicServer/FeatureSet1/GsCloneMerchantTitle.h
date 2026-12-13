#pragma once

#include <WinSock2.h>
#include <Windows.h>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <string>

namespace gsclone { namespace merchant {

// Native title packets and CROWREN reserve one extra byte for the NUL.
// This registry runs on the owning Field thread. It never opens a shop or
// touches inventory, money, a player session, or persistence.
constexpr std::size_t MaxTitleBytes=100; // RanLogic/Network/NetLogicDefine.h: CHAT_MSG_SIZE
#ifdef CHAT_MSG_SIZE
static_assert(MaxTitleBytes==CHAT_MSG_SIZE,"sync the merchant title wire limit");
#endif
constexpr std::size_t MaxReservations=64;
constexpr unsigned MaxTitleAttempts=32;

inline bool Space(unsigned char c) { return c==' ' || c==0xA0; }

inline bool PrintableCp874(unsigned char c) {
    // Printable ASCII (including symbols), Windows-874 punctuation, and
    // assigned Thai code points. The undefined byte holes are not titles.
    return (c>=0x20 && c<=0x7E) || c==0x80 || c==0x85 ||
           (c>=0x91 && c<=0x97) || (c>=0xA0 && c<=0xDA) ||
           (c>=0xDF && c<=0xFB);
}

inline std::string TrimSpaces(const std::string& text) {
    std::size_t begin=0,end=text.size();
    while(begin<end && Space(static_cast<unsigned char>(text[begin])))++begin;
    while(end>begin && Space(static_cast<unsigned char>(text[end-1])))--end;
    return text.substr(begin,end-begin);
}

// For both the registry and a host snapshot of real native titles. Case-fold
// ASCII only (Thai has no case) and treat repeated/edge spaces equivalently.
// Never apply this key to the title sent to the client.
inline bool TitleKey(const std::string& cp874,std::string& key) {
    if(cp874.empty() || cp874.size()>MaxTitleBytes)return false;
    std::string normalized;
    bool pendingSpace=false;
    for(unsigned char c:cp874) {
        if(!PrintableCp874(c))return false;
        if(Space(c)){pendingSpace=!normalized.empty();continue;}
        if(pendingSpace){normalized.push_back(' ');pendingSpace=false;}
        if(c>='A' && c<='Z')c=static_cast<unsigned char>(c+('a'-'A'));
        normalized.push_back(static_cast<char>(c));
    }
    if(normalized.empty())return false;
    key.swap(normalized);
    return true;
}

// Use at a UTF-8 configuration boundary. Do not interpret already-encoded
// client packet bytes as UTF-8 and do not substitute unsupported characters.
inline bool FromUtf8(const std::string& utf8,std::string& cp874) {
    if(utf8.empty() || utf8.size()>MaxTitleBytes*4)return false;
    wchar_t wide[MaxTitleBytes*4]={};
    const int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,utf8.data(),
        static_cast<int>(utf8.size()),wide,static_cast<int>(MaxTitleBytes*4));
    if(n<=0)return false;
    char result[MaxTitleBytes]={}; BOOL substitution=FALSE;
    const int bytes=WideCharToMultiByte(874,WC_NO_BEST_FIT_CHARS,wide,n,result,
        static_cast<int>(MaxTitleBytes),NULL,&substitution);
    if(bytes<=0 || substitution)return false;
    std::string value(result,static_cast<std::size_t>(bytes)),key;
    if(!TitleKey(value,key))return false;
    cp874=TrimSpaces(value);
    return true;
}

inline bool UsableItemTitle(const std::string& title,std::string& key) {
    if(!TitleKey(title,key) || key=="skip" || key=="skip-empty")return false;
    if(key.compare(0,3,"in_")!=0)return true;
    std::size_t mid=3;
    while(mid<key.size() && key[mid]>='0' && key[mid]<='9')++mid;
    if(mid==3 || mid+1>=key.size() || key[mid]!='_')return true;
    for(std::size_t i=mid+1;i<key.size();++i)if(key[i]<'0' || key[i]>'9')return true;
    return false; // Unresolved native localization key is not a display name.
}

enum class ReserveResult { Reserved, InvalidShop, InvalidTitle, MissingOccupancy, Capacity, Exhausted };

class TitleRegistry {
public:
    // Compare against native *open* shops, excluding shopId itself. The host
    // normalizes those titles with TitleKey before answering the lookup.
    using Occupied=std::function<bool(std::uint32_t shopId,const std::string& key)>;
private:
    struct Entry { std::string title,key; };
    std::map<std::uint32_t,Entry> entries_;

    bool Taken(std::uint32_t owner,const std::string& key)const {
        for(const auto& row:entries_)if(row.first!=owner && row.second.key==key)return true;
        return false;
    }
public:
    TitleRegistry()=default;
    TitleRegistry(const TitleRegistry&)=delete;
    TitleRegistry& operator=(const TitleRegistry&)=delete;

    ReserveResult Reserve(std::uint32_t shopId,const std::string& requested,
        const std::string& nativeItemName,const Occupied& occupied,std::string& display) {
        if(!shopId)return ReserveResult::InvalidShop;
        if(!occupied)return ReserveResult::MissingOccupancy;
        const auto old=entries_.find(shopId);
        if(old==entries_.end() && entries_.size()>=MaxReservations)return ReserveResult::Capacity;

        std::string base,key;
        if(!requested.empty()) {
            if(!TitleKey(requested,key))return ReserveResult::InvalidTitle;
            base=TrimSpaces(requested);
        } else if(UsableItemTitle(nativeItemName,key)) {
            base=TrimSpaces(nativeItemName);
        } else {
            base="Shop #"+std::to_string(shopId);
        }

        for(unsigned number=1;number<=MaxTitleAttempts;++number) {
            std::string candidate=base;
            if(number>1) {
                const std::string suffix=" #"+std::to_string(number);
                // CP874 is single-byte. Leave room for the suffix and never
                // leave trailing spaces just before it.
                candidate=TrimSpaces(base.substr(0,MaxTitleBytes-suffix.size()))+suffix;
            }
            if(!TitleKey(candidate,key) || Taken(shopId,key) || occupied(shopId,key))continue;
            entries_[shopId]=Entry{candidate,key};
            display.swap(candidate);
            return ReserveResult::Reserved;
        }
        return ReserveResult::Exhausted;
    }

    bool Find(std::uint32_t shopId,std::string& display)const {
        const auto row=entries_.find(shopId);
        if(row==entries_.end())return false;
        display=row->second.title;return true;
    }
    bool Release(std::uint32_t shopId) { return entries_.erase(shopId)!=0; }
    void Clear() { entries_.clear(); }
    std::size_t Size()const { return entries_.size(); }
};

} }
