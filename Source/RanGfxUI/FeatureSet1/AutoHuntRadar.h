#pragma once
#include "../../EngineLib/GUInterface/UIRenderQueue.h"
#include "../../EngineLib/DxTools/DxViewPort.h"
#include "../../RanLogicClient/Macro/AutoHuntRules.h"
#include <array>
#include <vector>

// Uses the existing native UI batch queue. No texture dependency, render-state
// changes, hit boxes or device-lost resources. Geometry is projected from the
// recorded world XZ plane, NOT a fixed screen ellipse.
class CGsAutoHuntRadarMesh {
    std::vector<std::array<UIVERTEX,4>> m_quads;
    float m_width,m_height;
    gsautohunt::Point Project(const gsautohunt::Point& point){
        const D3DXVECTOR3 world((float)point.x,(float)point.y,(float)point.z);
        const D3DXVECTOR3 screen=DxViewPort::GetInstance().ComputeVec3Project(&world,NULL);
        return gsautohunt::Point(screen.x,screen.y,screen.z);
    }
    void Stroke(gsautohunt::Point a,gsautohunt::Point b,float halfWidth,D3DCOLOR color){
        std::array<gsautohunt::Point,4> corners;
        if(!gsautohunt::RadarStrokeQuad(a,b,m_width,m_height,halfWidth,corners))return;
        std::array<UIVERTEX,4> quad;
        for(int i=0;i<4;++i)quad[i]=UIVERTEX((float)corners[i].x,(float)corners[i].y,0,1,0,0,color);
        m_quads.push_back(quad);
    }
    void Ring(const gsautohunt::Point& anchor,double radius,int count,float halfWidth,D3DCOLOR color){
        gsautohunt::Point previous=Project(gsautohunt::RadarRingPoint(anchor,radius,0));
        for(int i=1;i<=count;++i){const auto next=Project(gsautohunt::RadarRingPoint(anchor,radius,i*6.283185307179586/count));
            Stroke(previous,next,halfWidth,color);previous=next;}
    }
public:
    CGsAutoHuntRadarMesh():m_width(0),m_height(0){m_quads.reserve(1800);}
    void Clear(){m_quads.clear();}
    void Build(const gsautohunt::Point& anchor,int radius,double phase,float width,float height,bool running){
        Clear();m_width=width;m_height=height;
        if(!gsautohunt::Finite(anchor)||radius<10||radius>500||!std::isfinite(phase))return;
        const int red=running?74:82,green=running?233:213,blue=running?230:255;
        Ring(anchor,radius,384,4.0f,D3DCOLOR_ARGB(14,red,green,blue));
        Ring(anchor,radius,384,2.5f,D3DCOLOR_ARGB(24,red,green,blue));
        Ring(anchor,radius,384,0.9f,D3DCOLOR_ARGB(215,red,green,blue));
        // A faint expanding ring and a short sweeping edge, never a filled disk.
        if(phase>0.1)Ring(anchor,radius*phase,192,0.6f,D3DCOLOR_ARGB((int)(35*(1-phase)),red,green,blue));
        const double sweep=phase*6.283185307179586;
        for(int i=0;i<24;++i){const double angle=sweep-i*0.018;
            Stroke(Project(gsautohunt::RadarRingPoint(anchor,radius,angle)),
                Project(gsautohunt::RadarRingPoint(anchor,radius,angle-0.018)),1.5f,
                D3DCOLOR_ARGB(160-i*6,120,255,238));}
        for(int i=0;i<12;++i){const double angle=i*6.283185307179586/12;
            Stroke(Project(gsautohunt::RadarRingPoint(anchor,radius,angle)),
                Project(gsautohunt::RadarRingPoint(anchor,radius*0.98,angle)),0.7f,D3DCOLOR_ARGB(100,red,green,blue));}
    }
    HRESULT Render(LPDIRECT3DDEVICEQ device){
        for(auto& quad:m_quads){
            if(CUIRenderQueue::Get()->Render(NULL,quad.data()))continue;
            // Match CUIControl's non-batched fallback; no shader/blend changes.
            CUIRenderQueue::Get()->RenderImmediately();
            HRESULT hr=device->SetTexture(0,NULL);if(FAILED(hr))return hr;
            hr=device->SetFVF(UIVERTEX::D3DFVF_UIVERTEX);if(FAILED(hr))return hr;
            hr=device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN,2,quad.data(),sizeof(UIVERTEX));if(FAILED(hr))return hr;
        }
        return S_OK;
    }
};
