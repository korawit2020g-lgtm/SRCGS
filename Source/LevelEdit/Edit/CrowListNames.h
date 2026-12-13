#pragma once

#include "../../RanLogic/RANPARAM.h"
#include "../../RanLogic/GLUseFeatures.h"
#include "../../RanLogic/GLStringTable.h"
#include "../../RanLogic/Crow/GLCrowData.h"
#include "../../EngineLib/GUInterface/GameTextControl.h"

namespace CrowListNames
{
    struct Table
    {
        // XML loader indexes provider languages (16), not service nations (11).
        NS_TEXT_LOADER::STRFLAG languages[language::LANGFLAG_TOTAL_NUM];
        CString attempted;
        bool loaded;
        Table() : loaded(false) {}
        void Clear()
        {
            for (int i = 0; i < language::LANGFLAG_TOTAL_NUM; ++i)
            {
                for (NS_TEXT_LOADER::STRFLAG_IT it = languages[i].begin(); it != languages[i].end(); ++it)
                    delete it->second;
                languages[i].clear();
            }
        }
        ~Table() { Clear(); }
    };

    inline Table& TextTable()
    {
        static Table table;
        return table;
    }

    inline bool EnsureText()
    {
        CGameTextMan& text = CGameTextMan::GetInstance();
        if (!text.GetPath()[0]) return false;
        CString file = RANPARAM::strCrowText;
        const int dot = file.ReverseFind('.');
        if (dot < 0) return false;
        const CString countryFile = file.Left(dot) + "_" + RANPARAM::strCountry + file.Mid(dot);
        const bool integrated = GLUseFeatures::GetInstance().IsUsingDataIntegrate();
        CString resolved = countryFile;
        CString fullPath = CString(text.GetPath()) + resolved;
        if (::GetFileAttributesA(fullPath) == INVALID_FILE_ATTRIBUTES)
        {
            if (integrated) return false; // Integrated LoadText adds the country suffix itself.
            resolved = file;
            fullPath = CString(text.GetPath()) + resolved;
            if (::GetFileAttributesA(fullPath) == INVALID_FILE_ATTRIBUTES) return false;
        }
        // Local display table: no mutation of the game's global text/language.
        // GS resources may store Thai VALUEs despite a _gs filename.
        Table& table = TextTable();
        const CString identity = fullPath + "|" + RANPARAM::strCountry;
        if (table.attempted == identity) return table.loaded;
        table.attempted = identity;
        table.Clear();
        table.loaded = NS_TEXT_LOADER::LoadText(fullPath, SCROWTEXT::progVersion,
            table.languages, RANPARAM::strCountry,
            NS_TEXT_LOADER::NS_TEXT_LOADOP_REFACT | NS_TEXT_LOADER::NS_TEXT_LOADOP_ALLLANG) != FALSE;
        return table.loaded;
    }

    inline bool Valid(const CString& value, const char* key)
    {
        return !value.IsEmpty() && value.CompareNoCase("skip") != 0 &&
            value.CompareNoCase("null") != 0 && value != key;
    }

    inline CString Name(SCROWDATA& crow, const SNATIVEID& id)
    {
        CString key;
        key.Format("CN_%03u_%03u", (unsigned)id.wMainID, (unsigned)id.wSubID);
        Table& table = TextTable();
        const int preferred = (int)RANPARAM::emProvideLangFlag;
        const int choices[] = { preferred, preferred == language::LANGFLAG_GS ? language::LANGFLAG_THAILAND : preferred };
        const char* keys[] = { crow.m_szName, key.GetString() };
        for (int lang = 0; lang < 2; ++lang)
        {
            if (choices[lang] < 0 || choices[lang] >= language::LANGFLAG_TOTAL_NUM) continue;
            NS_TEXT_LOADER::STRFLAG& entries = table.languages[choices[lang]];
            for (int i = 0; i < 2; ++i)
            {
                NS_TEXT_LOADER::STRFLAG_IT found = entries.find(keys[i]);
                if (found == entries.end() || !found->second || found->second->GetCount() == 0) continue;
                const CString value = found->second->GetAt(0);
                if (Valid(value, keys[i])) return value;
            }
        }
        const char* legacy = GLStringTable::GetInstance().GetString(crow.m_szName, GLStringTable::CROW);
        if (legacy && Valid(CString(legacy), crow.m_szName)) return CString(legacy);
        return CString(crow.m_szName);
    }
}
