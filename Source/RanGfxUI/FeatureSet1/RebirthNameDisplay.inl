// Included once by NameDisplay.cpp after all class/dependency definitions.
#include "../../RanLogic/FeatureSet1/RebirthPresentation.h"
#include "RebirthVisualMesh.h"

void CNameDisplay::ResetRebirthLayout() {
    if(m_rebirthOriginalPositions.empty())return;
    for(const auto& item:m_rebirthOriginalPositions)item.first->SetLocalPos(item.second);
    const UIRECT current=GetLocalPos();
    SetLocalPos(UIRECT(current.left,current.top,m_rcBeforeRebirth.sizeX,m_rcBeforeRebirth.sizeY));
    const UIRECT global=GetGlobalPos();
    SetGlobalPos(UIRECT(global.left,global.top,m_rcBeforeRebirth.sizeX,m_rcBeforeRebirth.sizeY));
    m_rebirthOriginalPositions.clear();
}
void CNameDisplay::SetRebirthRank() {
    const unsigned round=gsfeature::RebirthRank(m_sDISP_INFO.m_wGSRebirthRound);
    if(!round || m_sDISP_INFO.m_emCROW!=CROW_PC || m_sDISP_INFO.m_bSIMPLE)return;
    m_rcBeforeRebirth=GetLocalPos();
    // Measure native glyph widths, including Thai combining marks, instead of a fixed 180px box.
    const auto text=gsfeature::RebirthBadgeText(round);
    m_pRebirthBox->SetUseRender(FALSE); // Text only: never stretch the inherited title texture.
    m_pRebirthBox->SetTextNoSplit(text.c_str(),0xFF000000|gsfeature::GetRebirthStyle(round).rgb);
    const float badgeWidth=(std::max)(32.0f,static_cast<float>(m_pRebirthBox->GetLongestLine())+24.0f);
    const float width=(std::max)(m_rcBeforeRebirth.sizeX,badgeWidth);
    const float dx=(width-m_rcBeforeRebirth.sizeX)*0.5f;
    for(auto control:m_ControlContainer.GetControl()){
        if(!control || control==m_pRebirthBox)continue;
        const UIRECT old=control->GetLocalPos();
        m_rebirthOriginalPositions.push_back(std::make_pair(control,old));
        control->SetLocalPos(UIRECT(old.left+dx,old.top+26,old.sizeX,old.sizeY));
    }
    SetLocalPos(UIRECT(m_rcBeforeRebirth.left,m_rcBeforeRebirth.top,width,m_rcBeforeRebirth.sizeY+26));
    m_pRebirthBox->SetLocalPos(UIRECT((width-badgeWidth)*0.5f,8,badgeWidth,16));
    m_pRebirthBox->SetVisibleSingle(TRUE);
    // Native SetLocalPos does not refresh global bounds. The name anchor uses those bounds.
    const UIRECT global=GetGlobalPos();
    SetGlobalPos(UIRECT(global.left,global.top,width,m_rcBeforeRebirth.sizeY+26));
}
HRESULT CNameDisplay::RenderRebirthVisual(LPDIRECT3DDEVICEQ device) {
    if(!m_pRebirthBox || !m_pRebirthBox->IsVisible())return S_OK;
    // Reuse one scratch mesh across all pooled name displays; no per-actor allocations/resources.
    static CGsRebirthVisualMesh mesh;
    mesh.Build(m_sDISP_INFO.m_wGSRebirthRound,
        m_sDISP_INFO.m_dwID==m_pGaeaClient->GetCharacter()->GetGaeaID(),
        m_pRebirthBox->GetGlobalPos(),m_sDISP_INFO.m_vGSRebirthFeet,GetTickCount64(),
        DxViewPort::GetInstance().GetWidth(),DxViewPort::GetInstance().GetHeight());
    return mesh.Render(device);
}
