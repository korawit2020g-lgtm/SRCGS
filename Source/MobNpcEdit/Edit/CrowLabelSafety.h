#pragma once
#include <string>
#include <vector>

namespace CrowEdit
{
    // Missing display labels must never modify the stored Crow/Pet type.
    inline const char* PetTypeLabel(const std::vector<std::string>& labels, int type)
    {
        return type >= 0 && static_cast<size_t>(type) < labels.size()
            ? labels[type].c_str() : "";
    }
}
