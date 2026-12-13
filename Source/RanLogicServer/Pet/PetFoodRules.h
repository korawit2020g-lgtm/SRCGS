#pragma once
#include <stdint.h>

namespace gspetusage {
// Calculate before consuming an item. Widen the product/addition before
// clamping, so corrupt/large ratio data cannot wrap hunger backwards.
inline bool FoodResult(int current,int maximum,uint32_t volume,bool ratio,int& result){
    if(current<0||maximum<=0||current>=maximum||!volume)return false;
    const uint64_t add=ratio?uint64_t(maximum)*volume/100u:volume;
    if(!add)return false;
    const uint64_t sum=uint64_t(current)+add;
    result=sum>=uint64_t(maximum)?maximum:static_cast<int>(sum);
    return result>current;
}
}
