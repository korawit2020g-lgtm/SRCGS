#pragma once
#include "GLCharDefine.h"

// Shaper assets are incomplete in the active client distribution.
// Keep class IDs and database records stable while disabling access.
namespace GLShaperAvailability
{
    inline bool IsEnabled() { return false; }
    inline bool IsIndex(int index) { return index == GLCI_ACTOR_M || index == GLCI_ACTOR_W; }
    inline bool IsClass(DWORD value) { return value == GLCC_ACTOR_M || value == GLCC_ACTOR_W; }
}
