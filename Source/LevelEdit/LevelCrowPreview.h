#pragma once
#include <map>
#include <string>
#include "CrowPreviewPolicy.h"
class DxSkinChar;
class GLMobSchedule;

// Rendering only: no actors, server IDs, spawn timers, nav relocation or file writes.
class LevelCrowPreview
{
    struct Entry
    {
        DxSkinChar* skin;
        std::string file;
        DWORD crowID;
        bool material, attempted, used;
        Entry() : skin(NULL), crowID(0), material(false), attempted(false), used(false) {}
    };
    typedef std::map<const GLMobSchedule*, Entry> Entries;
    Entries entries_;
    CrowPreviewPolicy::LoadBudget budget_;
    bool enabled_;
    void Release(Entry& entry);
    LevelCrowPreview(const LevelCrowPreview&);
    LevelCrowPreview& operator=(const LevelCrowPreview&);
public:
    LevelCrowPreview();
    ~LevelCrowPreview();
    void Clear();
    void BeginFrame(bool enabled);
    void Update(const GLMobSchedule& schedule, LPDIRECT3DDEVICEQ device,
                CLIPVOLUME& clip, float time, float elapsed);
    void EndFrame(); // Call after animation jobs complete, before deleting unused skins.
    void Render(LPDIRECT3DDEVICEQ device);
};
