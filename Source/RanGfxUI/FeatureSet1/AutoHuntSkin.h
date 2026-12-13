#pragma once
#include "WindowStyle.h"
#include "NativeUiGeometry.h"

// Code-native rounded material: no external atlas, texture or device resource.
// Horizontal diffuse bands approximate a smooth 7px corner at native HUD scale.
class CGsAutoHuntSurface : public CUIGroup {
    CUIControl* m_bands[15];
public:
    CGsAutoHuntSurface(EngineDeviceMan* device):CUIGroup(device){for(auto& band:m_bands)band=NULL;}
    void CreateSkin(){SetNoMessage(TRUE);
        for(auto& band:m_bands){band=new CUIControl(m_pEngineDevice);
            band->CreateSub(this,"FRIEND_LIST_TEXTBOX",UI_FLAG_DEFAULT);band->SetUseRender(TRUE);
            band->SetNoMessage(TRUE);RegisterControl(band);}
    }
    void Paint(const UIRECT& r,D3DCOLOR color){
        gsfeature::PlaceAbsolute(this,r);
        for(int i=0;i<15;++i){const gsfeature::WindowRect band=gsfeature::RoundedBand(i,r.sizeX,r.sizeY);
            m_bands[i]->SetVisibleSingle(band.w>0&&band.h>0);
            gsfeature::PlaceAbsolute(m_bands[i],UIRECT(r.left+band.x,r.top+band.y,band.w,band.h));
            m_bands[i]->SetDiffuse(color);
        }
    }
};
