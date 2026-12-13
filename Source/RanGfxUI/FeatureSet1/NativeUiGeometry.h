#pragma once
#include "../../RanLogic/FeatureSet1/WindowLayout.h"
#include <algorithm>
#include <cmath>

namespace gsfeature {
inline WindowRect ClassicButtonSlice(int index,float width){
    if(index<0||index>2||width<14)return WindowRect(0,0,0,0);
    return index==0?WindowRect(0,0,7,22):index==1?WindowRect(7,0,width-14,22):WindowRect(width-7,0,7,22);
}
// CUIGroup::SetGlobalPos repositions descendants from LOCAL rectangles.
// Keep both rectangles synchronized, including every decorative child.
template<class Control,class Rect> inline void PlaceAbsolute(Control* control,const Rect& rect){
    auto* parent=control->GetParent();
    const Rect origin=parent?parent->GetGlobalPos():Rect(0,0,0,0);
    control->SetLocalPos(Rect(rect.left-origin.left,rect.top-origin.top,rect.sizeX,rect.sizeY));
    control->SetGlobalPos(rect);
}
inline WindowRect RoundedBand(int index,float width,float height){
    if(index<0||index>=15||width<=0||height<=0)return WindowRect(0,0,0,0);
    const float radius=(std::min)(7.f,(std::min)(width/2,height/2));
    const float capStep=radius/7.f;
    const float y=index<7?index*capStep:index==7?radius:height-radius+(index-8)*capStep;
    const float bandHeight=index==7?height-2*radius:capStep;
    const float distance=index==7?0:std::fabs((index<7?y+capStep/2:height-y-capStep/2)-radius);
    const float inset=index==7?0:radius-std::sqrt((std::max)(0.f,radius*radius-distance*distance));
    return WindowRect(inset,y,width-2*inset,bandHeight);
}
}
