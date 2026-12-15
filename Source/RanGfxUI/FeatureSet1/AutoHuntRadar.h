#pragma once
#include "../../EngineLib/GUInterface/UIRenderQueue.h"
#include "../../EngineLib/DxTools/DxViewPort.h"
#include "../../RanLogicClient/Macro/AutoHuntRules.h"
#include "CustomEffectAssets.h"
#include <array>
#include <cmath>
#include <vector>

// Renders the AutoHunt bot radius using transparent PNG/DDS/TGA ground images from
// Data\GUI\CustomEffects\ (bot_radius_running / bot_radius_idle / bot_radius) with
// true 3D ground projection and smooth rotation. Falls back to vector rings if missing.
class CGsAutoHuntRadarMesh {
    std::vector<std::array<UIVERTEX,4>> m_quads;
    float m_width,m_height;
    bool m_active,m_running;
    gsautohunt::Point m_anchor;
    int m_radius;
    double m_phase;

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
    void BuildVectorFallback(){
        m_quads.clear();
        const int red=m_running?74:82,green=m_running?233:213,blue=m_running?230:255;
        Ring(m_anchor,m_radius,384,4.0f,D3DCOLOR_ARGB(14,red,green,blue));
        Ring(m_anchor,m_radius,384,2.5f,D3DCOLOR_ARGB(24,red,green,blue));
        Ring(m_anchor,m_radius,384,0.9f,D3DCOLOR_ARGB(215,red,green,blue));
        if(m_phase>0.1)Ring(m_anchor,m_radius*m_phase,192,0.6f,D3DCOLOR_ARGB((int)(35*(1-m_phase)),red,green,blue));
        const double sweep=m_phase*6.283185307179586;
        for(int i=0;i<24;++i){const double angle=sweep-i*0.018;
            Stroke(Project(gsautohunt::RadarRingPoint(m_anchor,m_radius,angle)),
                Project(gsautohunt::RadarRingPoint(m_anchor,m_radius,angle-0.018)),1.5f,
                D3DCOLOR_ARGB(160-i*6,120,255,238));}
        for(int i=0;i<12;++i){const double angle=i*6.283185307179586/12;
            Stroke(Project(gsautohunt::RadarRingPoint(m_anchor,m_radius,angle)),
                Project(gsautohunt::RadarRingPoint(m_anchor,m_radius*0.98,angle)),0.7f,D3DCOLOR_ARGB(100,red,green,blue));}
    }
public:
    CGsAutoHuntRadarMesh():m_width(0),m_height(0),m_active(false),m_running(false),m_radius(0),m_phase(0){m_quads.reserve(1800);}
    void Clear(){m_quads.clear();m_active=false;}
    void Build(const gsautohunt::Point& anchor,int radius,double phase,float width,float height,bool running){
        Clear();m_width=width;m_height=height;
        if(!gsautohunt::Finite(anchor)||radius<10||radius>500||!std::isfinite(phase))return;
        m_active=true;m_anchor=anchor;m_radius=radius;m_phase=phase;m_running=running;
    }
    HRESULT Render(LPDIRECT3DDEVICEQ device){
        if(!m_active||!device)return S_OK;
        LPDIRECT3DTEXTUREQ tex=gscustomefx::GetTexture(device,m_running?"bot_radius_running":"bot_radius_idle");
        if(!tex)tex=gscustomefx::GetTexture(device,"bot_radius");
        if(tex){
            const D3DXVECTOR3 center((float)m_anchor.x,(float)m_anchor.y,(float)m_anchor.z);
            // Scale by 1/0.914 so the drawn ring perimeter aligns with the exact AutoHunt radius.
            const float drawRadius=(float)m_radius*(1.0f/0.914f);
            const float angle=(float)(m_phase*6.283185307179586);
            const double pulse=0.5+0.5*std::sin(m_phase*6.283185307179586);
            const unsigned alpha=m_running
                ? (210u+static_cast<unsigned>(35.0*pulse))
                : (175u+static_cast<unsigned>(30.0*pulse));
            return gscustomefx::DrawGroundQuad(device,tex,center,drawRadius,angle,D3DCOLOR_ARGB(alpha,255,255,255),false);
        }
        BuildVectorFallback();
        for(auto& quad:m_quads){
            if(CUIRenderQueue::Get()->Render(NULL,quad.data()))continue;
            CUIRenderQueue::Get()->RenderImmediately();
            HRESULT hr=device->SetTexture(0,NULL);if(FAILED(hr))return hr;
            hr=device->SetFVF(UIVERTEX::D3DFVF_UIVERTEX);if(FAILED(hr))return hr;
            hr=device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN,2,quad.data(),sizeof(UIVERTEX));if(FAILED(hr))return hr;
        }
        return S_OK;
    }
};
