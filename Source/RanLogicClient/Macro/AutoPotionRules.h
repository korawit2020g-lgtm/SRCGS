#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace gsautopotion {
inline int ClampThreshold(int value){return (std::max)(0,(std::min)(100,value));}
inline bool Below(double current,double maximum,int threshold){
    return std::isfinite(current)&&std::isfinite(maximum)&&maximum>0&&current>=0&&
        threshold>0&&current<maximum&&current*100.0<maximum*ClampThreshold(threshold);
}
inline unsigned NeededMask(const double current[3],const double maximum[3],const int thresholds[3]){
    unsigned mask=0;for(int i=0;i<3;++i)if(Below(current[i],maximum[i],thresholds[i]))mask|=1u<<i;return mask;
}
inline unsigned Bits(unsigned mask){return (mask&1u)+((mask>>1)&1u)+((mask>>2)&1u);}
inline bool Better(unsigned candidate,unsigned best,unsigned needed){
    candidate&=7u;best&=7u;needed&=7u;
    if(!(candidate&needed))return false;if(!(best&needed))return true;
    const bool hpCandidate=(candidate&needed&1u)!=0,hpBest=(best&needed&1u)!=0;
    if(hpCandidate!=hpBest)return hpCandidate;
    const unsigned coverage=Bits(candidate&needed),bestCoverage=Bits(best&needed);
    if(coverage!=bestCoverage)return coverage>bestCoverage;
    return Bits(candidate&~needed)<Bits(best&~needed);
}
enum Owner {OWNER_NONE,OWNER_BOT,OWNER_PANEL};
struct Pending {
    bool waiting;std::uint32_t item,serial;unsigned x,y,count;Owner owner;double sentAt,nextAt;
    Pending():waiting(false),item(0),serial(0),x(0),y(0),count(0),owner(OWNER_NONE),sentAt(0),nextAt(0){}
    bool Ready(double now)const{return !waiting&&std::isfinite(now)&&now>=nextAt;}
    void Sent(std::uint32_t id,unsigned px,unsigned py,unsigned quantity,Owner source,double now,std::uint32_t sequence=0){
        waiting=true;item=id;serial=sequence;x=px;y=py;count=quantity;owner=source;sentAt=now;nextAt=now+0.25;
    }
    bool TimedOut(double now)const{return waiting&&std::isfinite(now)&&now-sentAt>=8.0;}
    bool Reply(std::uint32_t sequence,std::uint32_t id,unsigned px,unsigned py,bool consumed,double now){
        if(!waiting||!sequence||sequence!=serial||id!=item||px!=x||py!=y||!std::isfinite(now))return false;
        waiting=false;if(!consumed)nextAt=(std::max)(nextAt,now+1.0);return true;
    }
};
}
