#pragma once
#include <cmath>

namespace gsautopotion { namespace ui {
// Small native cog, drawn as horizontal diffuse runs, independent of atlases.
inline bool GearPixel(int x,int y){
    if(x<0||y<0||x>=18||y>=18)return false;
    const double dx=x-8.5,dy=y-8.5,r2=dx*dx+dy*dy;
    if(r2<3.1*3.1)return false;
    if(r2<=6.4*6.4)return true;
    const double d=0.7071067811865476;
    const double directions[8][2]={{1,0},{d,d},{0,1},{-d,d},{-1,0},{-d,-d},{0,-1},{d,-d}};
    for(int i=0;i<8;++i){
        const double along=dx*directions[i][0]+dy*directions[i][1];
        const double across=-dx*directions[i][1]+dy*directions[i][0];
        if(along>=5.5&&along<=8.5&&std::fabs(across)<=1.5)return true;
    }
    return false;
}
} }
