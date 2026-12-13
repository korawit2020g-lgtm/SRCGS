#pragma once
#include "../../EngineLib/GUInterface/UIRenderQueue.h"
#include "../../EngineLib/DxTools/DxViewPort.h"
#include "../../RanLogic/FeatureSet1/RebirthVisualRules.h"
#include "../../RanLogicClient/Macro/AutoHuntRules.h"
#include <array>
#include <vector>

// Cosmetic native UI geometry; no external DDS/INI, device resources or gameplay changes.
// Bounded to 24 visible actors per 16 ms bucket; all actors retain their static rank label.
class CGsRebirthVisualMesh {
    std::vector<std::array<UIVERTEX,4>> m_quads;
    float m_width,m_height;
    void Stroke(gsautohunt::Point a,gsautohunt::Point b,float halfWidth,unsigned color) {
        std::array<gsautohunt::Point,4> corners;
        if(!gsautohunt::RadarStrokeQuad(a,b,m_width,m_height,halfWidth,corners))return;
        std::array<UIVERTEX,4> quad;
        // Line clipping precedes stroke expansion (width and D3D9 half-pixel offset).
        // Clamp the expanded vertices too, so edge badges never submit off-screen geometry.
        for(int i=0;i<4;++i){
            const float x=(std::max)(0.0f,(std::min)(m_width,(float)corners[i].x));
            const float y=(std::max)(0.0f,(std::min)(m_height,(float)corners[i].y));
            quad[i]=UIVERTEX(x,y,0,1,0,0,color);
        }
        m_quads.push_back(quad);
    }
    gsautohunt::Point Project(const D3DXVECTOR3& world) {
        const D3DXVECTOR3 p=DxViewPort::GetInstance().ComputeVec3Project(&world,NULL);
        return gsautohunt::Point(p.x,p.y,p.z);
    }
public:
    CGsRebirthVisualMesh():m_width(0),m_height(0){m_quads.reserve(96);}
    void Build(unsigned round,bool self,const UIRECT& badge,const D3DXVECTOR3& feet,
        ULONGLONG now,float width,float height) {
        m_quads.clear();m_width=width;m_height=height;
        const auto style=gsfeature::GetRebirthStyle(round);
        if(!style.rank || !gsfeature::RebirthEffectsVisible(self))return;
        static ULONGLONG bucket=0;static unsigned actors=0;
        if(bucket!=now/16){bucket=now/16;actors=0;}
        if(!self && actors++>=24)return;
        const double phase=gsfeature::RebirthPhase(now);
        const unsigned color=(gsfeature::RebirthGlowAlpha(style.rank,phase)<<24)|style.rgb;
        const double left=badge.left+2,right=badge.right-2,top=badge.top+1,bottom=badge.bottom-1;
        // Compact luminous underline and two silver/grade-coloured gems, not a long U-shaped frame.
        const unsigned badgeAlpha=190+static_cast<unsigned>(35*(0.5+0.5*std::sin(phase*6.283185307179586)));
        const unsigned badgeColor=(badgeAlpha<<24)|style.rgb;
        const unsigned coreColor=style.rank==1?0xEFF3FAFF:badgeColor;
        Stroke({left+8,bottom,0.5},{right-8,bottom,0.5},1.8f,(55u<<24)|style.rgb);
        Stroke({left+8,bottom,0.5},{right-8,bottom,0.5},1.0f,(110u<<24)|style.rgb);
        Stroke({left+8,bottom,0.5},{right-8,bottom,0.5},0.55f,coreColor);
        const double gemY=(top+bottom)*0.5;
        for(int side=0;side<2;++side){
            const double gemX=side?right-3:left+3;
            Stroke({gemX,gemY-2.5,0.5},{gemX+2.5,gemY,0.5},0.75f,badgeColor);
            Stroke({gemX+2.5,gemY,0.5},{gemX,gemY+2.5,0.5},0.75f,coreColor);
            Stroke({gemX,gemY+2.5,0.5},{gemX-2.5,gemY,0.5},0.75f,badgeColor);
            Stroke({gemX-2.5,gemY,0.5},{gemX,gemY-2.5,0.5},0.75f,coreColor);
        }
        for(unsigned i=0;i<style.sparks;++i){
            const double f=std::fmod(phase+i/static_cast<double>(style.sparks),1.0);
            const double x=left+(right-left)*f,y=top+2+std::sin(f*6.283185307179586)*2;
            Stroke({x-2,y,0.5},{x+2,y,0.5},0.7f,0xDFFFFFFF);
        }
        if(style.crown){
            const double mid=(left+right)*0.5;
            Stroke({mid-9,top,0.5},{mid-12,top-5,0.5},0.8f,color);
            Stroke({mid-12,top-5,0.5},{mid-4,top-2,0.5},0.8f,color);
            Stroke({mid-4,top-2,0.5},{mid,top-8,0.5},0.8f,color);
            Stroke({mid,top-8,0.5},{mid+4,top-2,0.5},0.8f,color);
            Stroke({mid+4,top-2,0.5},{mid+12,top-5,0.5},0.8f,color);
            Stroke({mid+12,top-5,0.5},{mid+9,top,0.5},0.8f,color);
        }
        if(gsfeature::RebirthCelebrating(self,now)){
            const double mid=(left+right)*0.5;
            const double progress=1.0-(gsfeature::RebirthCelebrationUntil()-now)/3000.0;
            for(int i=0;i<12;++i){
                const double a=i*6.283185307179586/12;
                const double radius=12+progress*28;
                Stroke({mid+std::cos(a)*radius,top+8+std::sin(a)*radius,0.5},
                    {mid+std::cos(a)*(radius+4),top+8+std::sin(a)*(radius+4),0.5},0.8f,color);
            }
        }
        // Thin world-anchored rings, not a filled screen ellipse. Reject behind-camera segments.
        for(unsigned ring=0;ring<style.rings;++ring){
            const double radius=4.0+ring*1.4;
            for(int i=0;i<32;++i){
                const double a=i*6.283185307179586/32+phase*6.283185307179586;
                const double b=(i+1)*6.283185307179586/32+phase*6.283185307179586;
                if(ring && i%4==3)continue;
                const D3DXVECTOR3 p(feet.x+(float)(std::cos(a)*radius),feet.y+0.12f,feet.z+(float)(std::sin(a)*radius));
                const D3DXVECTOR3 q(feet.x+(float)(std::cos(b)*radius),feet.y+0.12f,feet.z+(float)(std::sin(b)*radius));
                Stroke(Project(p),Project(q),0.7f,color);
            }
        }
    }
    HRESULT Render(LPDIRECT3DDEVICEQ device) {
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
