#pragma once
#include <algorithm>

namespace gsfeature {
struct HudRect {
    float left,top,width,height;
    HudRect(float x,float y,float w,float h):left(x),top(y),width(w),height(h){}
};
// Independent bottom-center shortcut, one row above the existing bottom HUD.
// Do not follow optional notification groups: their placement/visibility varies.
inline HudRect BossHudPosition(float screenWidth,float screenHeight) {
    const float size=35.0f,margin=8.0f;
    float x=(screenWidth-size)/2.0f,y=screenHeight-108.0f;
    x=(std::max)(margin,(std::min)(x,(std::max)(margin,screenWidth-size-margin)));
    y=(std::max)(margin,(std::min)(y,(std::max)(margin,screenHeight-size-margin)));
    return HudRect(x,y,size,size);
}
}
