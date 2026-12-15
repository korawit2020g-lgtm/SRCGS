#pragma once
#include "../../EngineLib/GUInterface/UIRenderQueue.h"
#include "../../EngineLib/DxTools/DxViewPort.h"
#include "../../RanLogic/FeatureSet1/RebirthVisualRules.h"
#include "../../RanLogicClient/Macro/AutoHuntRules.h"
#include "CustomEffectAssets.h"
#include <array>
#include <cstdio>
#include <vector>

// Image-based Rebirth aura (3D ground rings) & nameplate badge/crown/celebration.
// Loads transparent PNG/DDS/TGA from Data\GUI\CustomEffects\ and falls back to vector strokes if absent.
// Bounded to 24 visible actors per 16 ms bucket; all actors retain their static rank label.
class CGsRebirthVisualMesh {
    std::vector<std::array<UIVERTEX,4>> m_quads;
    float m_width,m_height;
    bool m_active,m_self;
    unsigned m_round;
    UIRECT m_badge;
    D3DXVECTOR3 m_feet;
    ULONGLONG m_now;

    void Stroke(gsautohunt::Point a,gsautohunt::Point b,float halfWidth,unsigned color) {
        std::array<gsautohunt::Point,4> corners;
        if(!gsautohunt::RadarStrokeQuad(a,b,m_width,m_height,halfWidth,corners))return;
        std::array<UIVERTEX,4> quad;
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
    HRESULT FlushFallbackQuads(LPDIRECT3DDEVICEQ device) {
        for(auto& quad:m_quads){
            if(CUIRenderQueue::Get()->Render(NULL,quad.data()))continue;
            CUIRenderQueue::Get()->RenderImmediately();
            HRESULT hr=device->SetTexture(0,NULL);if(FAILED(hr))return hr;
            hr=device->SetFVF(UIVERTEX::D3DFVF_UIVERTEX);if(FAILED(hr))return hr;
            hr=device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN,2,quad.data(),sizeof(UIVERTEX));if(FAILED(hr))return hr;
        }
        return S_OK;
    }
public:
    CGsRebirthVisualMesh():m_width(0),m_height(0),m_active(false),m_self(false),m_round(0),m_feet(0,0,0),m_now(0){m_quads.reserve(96);}
    void Build(unsigned round,bool self,const UIRECT& badge,const D3DXVECTOR3& feet,
        ULONGLONG now,float width,float height) {
        m_quads.clear();m_active=false;m_width=width;m_height=height;
        const auto style=gsfeature::GetRebirthStyle(round);
        if(!style.rank || !gsfeature::RebirthEffectsVisible(self))return;
        static ULONGLONG bucket=0;static unsigned actors=0;
        if(bucket!=now/16){bucket=now/16;actors=0;}
        if(!self && actors++>=24)return;
        m_active=true;m_round=round;m_self=self;m_badge=badge;m_feet=feet;m_now=now;
    }
    HRESULT Render(LPDIRECT3DDEVICEQ device) {
        if(!m_active || !device)return S_OK;
        const auto style=gsfeature::GetRebirthStyle(m_round);
        if(!style.rank)return S_OK;

        const double phase=gsfeature::RebirthPhase(m_now);
        const double pulse=0.5+0.5*std::sin(phase*6.283185307179586);
        const unsigned color=(gsfeature::RebirthGlowAlpha(style.rank,phase)<<24)|style.rgb;
        const double left=m_badge.left+2,right=m_badge.right-2,top=m_badge.top+1,bottom=m_badge.bottom-1;
        const double mid=(left+right)*0.5;

        // 1) Ground Aura Rings under character feet (3D world space, rotating + glowing).
        char specificRing[48];
        _snprintf_s(specificRing,sizeof(specificRing),_TRUNCATE,"rebirth_ring_%u",style.rank);
        LPDIRECT3DTEXTUREQ customRing=gscustomefx::GetTexture(device,specificRing);
        LPDIRECT3DTEXTUREQ baseRing=customRing ? customRing : gscustomefx::GetTexture(device,"rebirth_ring");
        if(baseRing && style.rings>0) {
            const unsigned ringRgb=customRing ? 0xFFFFFFu : style.rgb;
            const unsigned innerAlpha=155u+static_cast<unsigned>(65.0*pulse);
            const float innerRadius=5.4f+style.rank*0.24f;
            const float angle=(float)(phase*6.283185307179586);
            HRESULT hr=gscustomefx::DrawGroundQuad(device,baseRing,m_feet,innerRadius,angle,(innerAlpha<<24)|ringRgb,true);
            if(FAILED(hr))return hr;
            if(style.rings>=2) {
                LPDIRECT3DTEXTUREQ outerTex=gscustomefx::GetTexture(device,"rebirth_ring_outer");
                if(!outerTex)outerTex=baseRing;
                const unsigned outerRgb=(outerTex==customRing) ? 0xFFFFFFu : style.rgb;
                const unsigned outerAlpha=125u+static_cast<unsigned>(55.0*(1.0-pulse));
                hr=gscustomefx::DrawGroundQuad(device,outerTex,m_feet,innerRadius*1.32f,-angle*0.75f,(outerAlpha<<24)|outerRgb,true);
                if(FAILED(hr))return hr;
            }
        } else {
            for(unsigned ring=0;ring<style.rings;++ring){
                const double radius=4.0+ring*1.4;
                for(int i=0;i<32;++i){
                    const double a=i*6.283185307179586/32+phase*6.283185307179586;
                    const double b=(i+1)*6.283185307179586/32+phase*6.283185307179586;
                    if(ring && i%4==3)continue;
                    const D3DXVECTOR3 p(m_feet.x+(float)(std::cos(a)*radius),m_feet.y+0.12f,m_feet.z+(float)(std::sin(a)*radius));
                    const D3DXVECTOR3 q(m_feet.x+(float)(std::cos(b)*radius),m_feet.y+0.12f,m_feet.z+(float)(std::sin(b)*radius));
                    Stroke(Project(p),Project(q),0.7f,color);
                }
            }
        }

        // 2) Nameplate Badge under/around Rebirth rank label.
        char specificBadge[48];
        _snprintf_s(specificBadge,sizeof(specificBadge),_TRUNCATE,"rebirth_badge_%u",style.rank);
        LPDIRECT3DTEXTUREQ customBadge=gscustomefx::GetTexture(device,specificBadge);
        LPDIRECT3DTEXTUREQ badgeTex=customBadge ? customBadge : gscustomefx::GetTexture(device,"rebirth_badge");
        if(badgeTex) {
            const unsigned badgeRgb=customBadge ? 0xFFFFFFu : style.rgb;
            const unsigned badgeAlpha=195u+static_cast<unsigned>(50.0*pulse);
            HRESULT hr=gscustomefx::DrawUiTexturedQuad(
                device,badgeTex,
                (float)(left-10.0),(float)(top-4.0),(float)(right+10.0),(float)(bottom+6.0),
                (badgeAlpha<<24)|badgeRgb);
            if(FAILED(hr))return hr;
        } else {
            const unsigned badgeAlpha=190+static_cast<unsigned>(35*pulse);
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
        }

        // 3) Royal Crown above nameplate for Rank 10.
        if(style.crown){
            LPDIRECT3DTEXTUREQ crownTex=gscustomefx::GetTexture(device,"rebirth_crown");
            if(crownTex) {
                const float bob=(float)(std::sin(phase*6.283185307179586)*1.6);
                const unsigned crownAlpha=220u+static_cast<unsigned>(35.0*pulse);
                HRESULT hr=gscustomefx::DrawUiTexturedQuad(
                    device,crownTex,
                    (float)(mid-13.0),(float)(top-22.0+bob),(float)(mid+13.0),(float)(top+2.0+bob),
                    (crownAlpha<<24)|0xFFFFFFu);
                if(FAILED(hr))return hr;
            } else {
                Stroke({mid-9,top,0.5},{mid-12,top-5,0.5},0.8f,color);
                Stroke({mid-12,top-5,0.5},{mid-4,top-2,0.5},0.8f,color);
                Stroke({mid-4,top-2,0.5},{mid,top-8,0.5},0.8f,color);
                Stroke({mid,top-8,0.5},{mid+4,top-2,0.5},0.8f,color);
                Stroke({mid+4,top-2,0.5},{mid+12,top-5,0.5},0.8f,color);
                Stroke({mid+12,top-5,0.5},{mid+9,top,0.5},0.8f,color);
            }
        }

        // 4) 3-Second Celebration Burst upon completing a Rebirth.
        if(gsfeature::RebirthCelebrating(m_self,m_now)){
            const double progress=1.0-(gsfeature::RebirthCelebrationUntil()-m_now)/3000.0;
            LPDIRECT3DTEXTUREQ celebTex=gscustomefx::GetTexture(device,"rebirth_celebrate");
            if(celebTex) {
                const float halfSize=(float)(26.0+progress*54.0);
                const unsigned celebAlpha=static_cast<unsigned>((std::max)(0.0,1.0-progress)*235.0);
                const float rot=(float)(progress*3.141592653589793);
                HRESULT hr=gscustomefx::DrawUiTexturedQuad(
                    device,celebTex,
                    (float)(mid-halfSize),(float)(top+8.0-halfSize),
                    (float)(mid+halfSize),(float)(top+8.0+halfSize),
                    (celebAlpha<<24)|style.rgb,rot);
                if(FAILED(hr))return hr;
            } else {
                for(int i=0;i<12;++i){
                    const double a=i*6.283185307179586/12;
                    const double radius=12+progress*28;
                    Stroke({mid+std::cos(a)*radius,top+8+std::sin(a)*radius,0.5},
                        {mid+std::cos(a)*(radius+4),top+8+std::sin(a)*(radius+4),0.5},0.8f,color);
                }
            }
        }

        if(!m_quads.empty())return FlushFallbackQuads(device);
        return S_OK;
    }
};
