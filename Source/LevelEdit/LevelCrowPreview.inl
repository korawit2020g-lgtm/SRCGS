#include "../EngineLib/DxMeshs/SkinMesh/DxSkinChar.h"
#include "../EngineLib/DxMeshs/SkinMesh/DxSkinCharData.h"
#include "../EngineLib/DxTools/Collision.h"
#include "../RanLogic/Crow/GLMobSchedule.h"
#include "../RanLogic/Crow/GLCrowDataMan.h"

LevelCrowPreview::LevelCrowPreview() : enabled_(false) {}
LevelCrowPreview::~LevelCrowPreview() { Clear(); }
void LevelCrowPreview::Release(Entry& entry)
{
    if (entry.skin)
    {
        entry.skin->DeleteDeviceObjects();
        delete entry.skin;
        entry.skin = NULL;
    }
}
void LevelCrowPreview::Clear()
{
    for (Entries::iterator it = entries_.begin(); it != entries_.end(); ++it) Release(it->second);
    entries_.clear();
    enabled_ = false;
}
void LevelCrowPreview::BeginFrame(bool enabled)
{
    if (!enabled) { Clear(); return; }
    enabled_ = true;
    budget_.Begin();
    for (Entries::iterator it = entries_.begin(); it != entries_.end(); ++it) it->second.used = false;
}
void LevelCrowPreview::Update(const GLMobSchedule& schedule, LPDIRECT3DDEVICEQ device,
                             CLIPVOLUME& clip, float time, float elapsed)
{
    if (!enabled_ || !device || !schedule.m_pAffineParts) return;
    const PCROWDATA crow = GLCrowDataMan::GetInstance().GetCrowData(schedule.m_CrowID);
    if (!crow) return;
    const char* file = crow->GetSkinObjFile();
    if (!file || !*file) return;
    const float scale = crow->m_sBasic.m_fScale * schedule.m_fScale;
    if (!CrowPreviewPolicy::ValidScale(scale)) return;
    D3DXVECTOR3 position = schedule.m_pAffineParts->vTrans;
    const bool material = crow->m_emCrow == CROW_MATERIAL;
    if (!material) position.y += schedule.m_fInfluenceY;
    // Cull before creating a skin. The generous bound also includes tall bosses.
    const D3DXVECTOR3 radius(400.0f * scale, 600.0f * scale, 400.0f * scale);
    if (!COLLISION::IsCollisionVolume(clip, position + radius, position - radius)) return;
    Entry& entry = entries_[&schedule];
    entry.used = true;
    if (entry.file != file || entry.crowID != schedule.m_CrowID.dwID || entry.material != material)
    {
        Release(entry);
        entry.file = file;
        entry.crowID = schedule.m_CrowID.dwID;
        entry.material = material;
        entry.attempted = false;
    }
    if (!entry.attempted)
    {
        if (!budget_.Take()) return;
        entry.attempted = true; // Do not retry a missing CHF every frame.
        DxSkinCharData* data = DxSkinCharDataContainer::GetInstance().LoadData(file, device);
        if (!data) return;
        entry.skin = new DxSkinChar;
        // Load synchronously; only four new models per frame, with no dangling load jobs.
        entry.skin->SetCharData(data, device, !material, EMSCD_ZERO);
        entry.skin->SetPhysX_Cloth(FALSE);
    }
    if (!entry.skin) return;
    entry.skin->SetInteractiveScale(scale);
    entry.skin->SELECTANI(AN_GUARD_N, AN_SUB_NONE);
    entry.skin->SetPosition(position);
    D3DXMATRIX rotation, translation;
    D3DXMatrixRotationY(&rotation, schedule.m_pAffineParts->vRotate.x);
    D3DXMatrixTranslation(&translation, position.x, position.y, position.z);
    const D3DXMATRIX world = rotation * translation;
    entry.skin->FrameMove(time, elapsed, FALSE, world);
}
void LevelCrowPreview::EndFrame()
{
    for (Entries::iterator it = entries_.begin(); it != entries_.end(); )
    {
        if (!it->second.used) { Release(it->second); it = entries_.erase(it); }
        else ++it;
    }
}
void LevelCrowPreview::Render(LPDIRECT3DDEVICEQ device)
{
    if (!enabled_) return;
    for (Entries::iterator it = entries_.begin(); it != entries_.end(); ++it)
    {
        DxSkinChar* skin = it->second.skin;
        if (!it->second.used || !skin) continue;
        skin->RenderMaterialOpaque(device, 1.0f);
        skin->RenderMaterialHardAlpha(device, 1.0f);
        skin->RenderMaterialSoftAlpha(device, 1.0f);
        skin->RenderMaterialEffect(device, 1.0f);
    }
}
