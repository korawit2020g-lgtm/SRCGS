#pragma once
#include <map>
#include <string>

// Display metadata remains available even when a map is disabled for gameplay.
class MapPreviewImages
{
    typedef std::map<unsigned int, std::string> Images;
    Images m_Images;
public:
    void Clear() { m_Images.clear(); }
    void Add(unsigned int mapID, const std::string& image)
    {
        if ((mapID >> 16) == 0)
            m_Images[mapID] = image;
    }
    std::string Get(unsigned int mapID) const
    {
        Images::const_iterator entry = m_Images.find(mapID & 0xffffU);
        return entry == m_Images.end() ? std::string() : entry->second;
    }
};
