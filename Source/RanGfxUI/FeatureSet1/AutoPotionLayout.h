#pragma once
#include "../../RanLogic/FeatureSet1/WindowLayout.h"
#include <algorithm>

namespace gsautopotion { namespace ui {
using gsfeature::WindowRect;
inline WindowRect Bounds(){return WindowRect(0,0,360,278);}
inline WindowRect PanelPosition(float screenWidth,float screenHeight){
    const auto size=Bounds();
    return WindowRect((std::max)(0.f,(screenWidth-size.w)/2),
        (std::max)(0.f,(screenHeight-size.h)/2),size.w,size.h);
}
inline WindowRect Status(){return WindowRect(18,38,324,18);}
inline WindowRect Label(int kind){return WindowRect(22,70.f+43.f*kind,34,18);}
inline WindowRect Slider(int kind){return WindowRect(64,61.f+43.f*kind,266,26);}
inline WindowRect Notice(){return WindowRect(18,194,324,32);}
inline WindowRect Action(int action){return WindowRect(18.f+110.f*action,239,104,22);}
// Follow the real hotbar rectangle, including drag/collapse/rotation. Prefer
// its right edge; choose another outside edge only when the screen clips it.
inline WindowRect GearPosition(float width,float height,const WindowRect& hotbar,const WindowRect* occupied=NULL){
    const WindowRect screen(0,0,width,height);
    const float y=hotbar.y+((std::min)(hotbar.h,41.f)-22.f)/2;
    const WindowRect choices[]={WindowRect(hotbar.x+hotbar.w+4,y,22,22),
        WindowRect(hotbar.x-26,y,22,22),WindowRect(hotbar.x+hotbar.w-22,hotbar.y+hotbar.h+4,22,22),
        WindowRect(hotbar.x+hotbar.w-22,hotbar.y-26,22,22)};
    for(const auto& choice:choices)if(gsfeature::Inside(choice,screen)&&!gsfeature::Overlaps(choice,hotbar)&&
        (!occupied||!gsfeature::Overlaps(choice,*occupied)))return choice;
    if(occupied){
        const float left=(std::min)(hotbar.x,occupied->x),top=(std::min)(hotbar.y,occupied->y);
        const float right=(std::max)(hotbar.x+hotbar.w,occupied->x+occupied->w);
        const float bottom=(std::max)(hotbar.y+hotbar.h,occupied->y+occupied->h);
        return GearPosition(width,height,WindowRect(left,top,right-left,bottom-top));
    }
    return WindowRect(0,0,0,0);
}
} }
