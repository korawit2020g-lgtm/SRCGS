#pragma once
#include <cstddef>
#include <vector>

// Overlay regeneration can run after a preview's shared SkinPiece was evicted.
// Capture Resource values while linking a live piece. Their shared ownership
// keeps completed textures (and pending manager requests) valid across Reset.
namespace OverlayTextureSources
{
    template<class Material, class Resource>
    bool Capture(const Material* materials, std::size_t count,
                 std::vector<Resource>& owned)
    {
        owned.clear();
        if (count && !materials)
            return false;
        owned.reserve(count);
        for (std::size_t i = 0; i < count; ++i)
            owned.push_back(materials[i].m_textureRes);
        return true;
    }

    template<class Resource>
    Resource* Get(std::vector<Resource>& owned, std::size_t index,
                  std::size_t expectedCount)
    {
        if (owned.size() != expectedCount || index >= owned.size())
            return NULL;
        return &owned[index];
    }
}
