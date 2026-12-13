#pragma once
namespace gsfeature {
struct WindowRect {
    float x,y,w,h;
    WindowRect(float left,float top,float width,float height):x(left),y(top),w(width),h(height){}
};
inline bool Inside(const WindowRect& inner,const WindowRect& outer) {
    return inner.w>0 && inner.h>0 && inner.x>=outer.x && inner.y>=outer.y
        && inner.x+inner.w<=outer.x+outer.w && inner.y+inner.h<=outer.y+outer.h;
}
inline bool Overlaps(const WindowRect& a,const WindowRect& b) {
    return a.x<b.x+b.w && b.x<a.x+a.w && a.y<b.y+b.h && b.y<a.y+a.h;
}
inline WindowRect BossBounds(){return WindowRect(0,0,780,540);}
inline WindowRect BossMaps(){return WindowRect(12,34,156,472);}
inline WindowRect BossList(){return WindowRect(176,34,354,226);}
inline WindowRect BossStatusBar(){return WindowRect(176,266,354,42);}
inline WindowRect BossDropsPanel(){return WindowRect(176,314,222,192);}
inline WindowRect BossStats(){return WindowRect(406,314,124,192);}
inline WindowRect BossPreview(){return WindowRect(538,34,230,472);}
inline WindowRect BossDropIcon(int index){return WindowRect(188.0f+34.0f*(index%6),346.0f+34.0f*(index/6),32,32);}
inline WindowRect ShopBounds(){return WindowRect(0,0,600,595);}
inline WindowRect ShopCatalog(){return WindowRect(12,50,390,434);}
inline WindowRect ShopFilters(){return WindowRect(406,50,182,430);}
inline WindowRect ShopCart(){return WindowRect(12,518,576,38);}
inline WindowRect ShopAction(int index){return WindowRect(16.0f+142.0f*index,562,134,22);}
}
