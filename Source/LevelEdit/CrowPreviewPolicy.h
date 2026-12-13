#pragma once
#include <cmath>
namespace CrowPreviewPolicy
{
    inline bool Enabled(bool showModels, bool simulation) { return showModels && !simulation; }
    inline bool ShowWorking(bool singleEdit, bool placing, bool validPoint)
    { return singleEdit && (!placing || validPoint); }
    inline bool HideOriginal(bool working, bool existingEdit, bool sameName)
    { return working && existingEdit && sameName; }
    inline bool ValidScale(float scale) { return std::isfinite(scale) && scale > 0.0f; }
    class LoadBudget
    {
        unsigned remaining_;
    public:
        LoadBudget() : remaining_(0) {}
        void Begin() { remaining_ = 4; }
        bool Take() { if (!remaining_) return false; --remaining_; return true; }
    };
}
