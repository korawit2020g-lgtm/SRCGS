#pragma once
#include <cstdint>
#include <limits>

namespace gsautopotion {
inline bool QuantityAvailable(bool consumed,unsigned quantity){
    return !consumed||quantity>0;
}
inline bool AddLifetime(std::int64_t a,std::int64_t b,std::int64_t& result){
    const std::int64_t maximum=(std::numeric_limits<std::int64_t>::max)();
    const std::int64_t minimum=(std::numeric_limits<std::int64_t>::min)();
    if((b>0&&a>maximum-b)||(b<0&&a<minimum-b))return false;
    result=a+b;return true;
}
inline bool LifetimeAvailable(bool limited,std::int64_t born,std::int64_t duration,
    std::int64_t extension,std::int64_t now){
    // A zero duration has no expiry in the native item-duration check.
    if(!limited||duration==0)return true;
    if(born<0||duration<0||now<0)return false;
    std::int64_t deadline=0;
    return AddLifetime(born,duration,deadline)&&AddLifetime(deadline,extension,deadline)&&now<=deadline;
}
}
