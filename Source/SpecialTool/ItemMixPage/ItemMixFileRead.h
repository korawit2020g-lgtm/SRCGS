#pragma once

// Explicit editor file selection must win over the runtime RCC catalog.
// Restore both global settings so other editor pages keep their normal data source.
#include "../../EngineLib/G-Logic/GLogic.h"
#include "../../RanLogic/Product/GLProductRecipeMan.h"

namespace SpecialToolMix
{
    class ScopedLooseRead
    {
        const BOOL zip;
        const BOOL pack;
        ScopedLooseRead(const ScopedLooseRead&);
        ScopedLooseRead& operator=(const ScopedLooseRead&);
    public:
        ScopedLooseRead() : zip(GLOGIC::UseLogicZipFile()), pack(GLOGIC::UseLogicPackFile())
        {
            GLOGIC::SetGlogicZipFile(FALSE);
            GLOGIC::SetGlogicPackFile(FALSE);
        }
        ~ScopedLooseRead()
        {
            GLOGIC::SetGlogicZipFile(zip);
            GLOGIC::SetGlogicPackFile(pack);
        }
    };

    inline HRESULT LoadSelectedFile(const char* path, const std::string& name)
    {
        const ScopedLooseRead readFromDisk;
        return GLProductRecipeMan::GetInstance().LoadFile(path, name, TRUE);
    }
}
