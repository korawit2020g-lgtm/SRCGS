#pragma once

#include <windows.h>
#include <map>
#include <string>
#include <fstream>
#include <iterator>
#include "../../SigmaCore/Xml/2.5.2/tinyxml.h"

// Map names belong to the localized GUI table, not to SMAPNODE or mapslist.lua.
// Patch only the requested VALUE bytes so unrelated translations retain their
// original whitespace, encoding and formatting. Keep edits pending until Save.
class MapNameTable
{
public:
    typedef std::map<std::string, std::string> Names;
    Names original, pending;
    std::string path, language, error;
    bool ready;
    MapNameTable() : ready(false) {}

    static bool Read(const std::string& file, std::string& bytes)
    {
        std::ifstream input(file.c_str(), std::ios::binary);
        if (!input) return false;
        bytes.assign(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
        return !input.bad();
    }

    bool SameLanguage(const char* lang) const
    {
        return lang && _stricmp(lang, language.c_str()) == 0;
    }

    bool Parse(const std::string& bytes, Names& names)
    {
        TIXMLOLD::TiXmlDocument doc;
        doc.Parse(bytes.c_str(), NULL, TIXMLOLD::TIXML_ENCODING_UTF8);
        TIXMLOLD::TiXmlElement* root = doc.RootElement();
        if (doc.Error() || !root || std::string(root->Value()) != "TEXT")
        { error = "Invalid UTF-8 name table XML."; return false; }
        names.clear();
        for (TIXMLOLD::TiXmlElement* node = root->FirstChildElement("SENTENSE"); node;
             node = node->NextSiblingElement("SENTENSE"))
        {
            const char* key = node->Attribute("Id");
            if (!key || strncmp(key, "MAP_", 4) != 0) continue;
            for (TIXMLOLD::TiXmlElement* value = node->FirstChildElement("VALUE"); value;
                 value = value->NextSiblingElement("VALUE"))
            {
                if (!SameLanguage(value->Attribute("Lang"))) continue;
                if (names.find(key) != names.end())
                { error = "Duplicate map name or language in XML."; return false; }
                names[key] = value->GetText() ? value->GetText() : "";
            }
        }
        return true;
    }

    bool Load(const std::string& file, const std::string& lang)
    {
        path = file; language = lang; pending.clear(); original.clear(); error.clear();
        std::string bytes;
        ready = Read(path, bytes) && Parse(bytes, original);
        if (!ready && error.empty()) error = "Cannot read the active map name XML.";
        return ready;
    }

    std::string Get(const std::string& key) const
    {
        Names::const_iterator it = pending.find(key);
        if (it != pending.end()) return it->second;
        it = original.find(key);
        return it == original.end() ? "" : it->second;
    }

    void Set(const std::string& key, const std::string& name)
    {
        Names::const_iterator it = original.find(key);
        if ((it != original.end() && it->second == name) ||
            (it == original.end() && name.empty())) pending.erase(key);
        else pending[key] = name;
    }

    static std::string Escape(const std::string& value)
    {
        std::string result;
        for (size_t i = 0; i < value.size(); ++i)
        {
            switch (value[i])
            {
            case '&': result += "&amp;"; break;
            case '<': result += "&lt;"; break;
            case '>': result += "&gt;"; break;
            case '"': result += "&quot;"; break;
            case '\'': result += "&apos;"; break;
            default: result += value[i]; break;
            }
        }
        return result;
    }

    static std::string EscapeName(const std::string& value)
    {
        // TinyXML's default text reader condenses literal whitespace. Numeric
        // references retain the entered name without changing that global
        // parser option (which is shared by other tools/pages in this process).
        // Whitespace-only text nodes are discarded; CDATA retains those too.
        if (!value.empty() && value.find_first_not_of(" \t\r\n") == std::string::npos)
            return "<![CDATA[" + value + "]]>";
        std::string result;
        for (size_t i = 0; i < value.size(); ++i)
        {
            switch (value[i])
            {
            case ' ': result += "&#32;"; break;
            case '\t': result += "&#9;"; break;
            case '\r': result += "&#13;"; break;
            case '\n': result += "&#10;"; break;
            default: result += Escape(value.substr(i, 1)); break;
            }
        }
        return result;
    }

    bool Prepare(const std::string& current, std::string& output)
    {
        Names fresh;
        if (!Parse(current, fresh)) return false;
        output = current;
        for (Names::const_iterator change = pending.begin(); change != pending.end(); ++change)
        {
            Names::const_iterator before = original.find(change->first), now = fresh.find(change->first);
            if ((before == original.end()) != (now == fresh.end()) ||
                (before != original.end() && before->second != now->second))
            { error = "A map name was changed by another editor. Reload before saving."; return false; }
            bool found = false;
            size_t pos = 0;
            while ((pos = output.find("<SENTENSE", pos)) != std::string::npos)
            {
                size_t end = output.find("</SENTENSE>", pos);
                if (end == std::string::npos) break;
                TIXMLOLD::TiXmlDocument fragment;
                fragment.Parse(output.substr(pos, end + 11 - pos).c_str(), NULL, TIXMLOLD::TIXML_ENCODING_UTF8);
                TIXMLOLD::TiXmlElement* sentence = fragment.RootElement();
                const char* id = sentence ? sentence->Attribute("Id") : NULL;
                if (!id || change->first != id) { pos = end + 11; continue; }
                size_t vpos = output.find("<VALUE", pos);
                while (vpos != std::string::npos && vpos < end)
                {
                    const size_t tagEnd = output.find('>', vpos);
                    if (tagEnd == std::string::npos || tagEnd > end)
                    { error = "Invalid map VALUE tag."; return false; }
                    const bool emptyTag = tagEnd > vpos && output[tagEnd - 1] == '/';
                    if (emptyTag)
                    {
                        TIXMLOLD::TiXmlDocument emptyDoc;
                        emptyDoc.Parse(output.substr(vpos, tagEnd + 1 - vpos).c_str(), NULL, TIXMLOLD::TIXML_ENCODING_UTF8);
                        TIXMLOLD::TiXmlElement* value = emptyDoc.RootElement();
                        if (value && SameLanguage(value->Attribute("Lang")))
                        {
                            output.replace(tagEnd - 1, 2, ">" + EscapeName(change->second) + "</VALUE>");
                            found = true; break;
                        }
                        vpos = output.find("<VALUE", tagEnd + 1);
                        continue;
                    }
                    size_t close = output.find("</VALUE>", vpos);
                    if (close == std::string::npos || close > end)
                    { error = "Unsupported map VALUE layout."; return false; }
                    TIXMLOLD::TiXmlDocument valueDoc;
                    valueDoc.Parse(output.substr(vpos, close + 8 - vpos).c_str(), NULL, TIXMLOLD::TIXML_ENCODING_UTF8);
                    TIXMLOLD::TiXmlElement* value = valueDoc.RootElement();
                    if (value && SameLanguage(value->Attribute("Lang")))
                    {
                        const size_t text = output.find('>', vpos) + 1;
                        output.replace(text, close - text, EscapeName(change->second));
                        found = true; break;
                    }
                    vpos = output.find("<VALUE", close + 8);
                }
                if (!found)
                {
                    output.insert(end, "<VALUE Lang=\"" + Escape(language) + "\">" + EscapeName(change->second) + "</VALUE>\r\n");
                    found = true;
                }
                break;
            }
            if (!found)
            {
                pos = output.rfind("</TEXT>");
                if (pos == std::string::npos) { error = "Missing TEXT closing tag."; return false; }
                output.insert(pos, "<SENTENSE Ver=\"1\" Id=\"" + Escape(change->first) + "\">\r\n<VALUE Lang=\"" +
                    Escape(language) + "\">" + EscapeName(change->second) + "</VALUE>\r\n</SENTENSE>\r\n");
            }
        }
        Names check;
        if (!Parse(output, check)) return false;
        for (Names::const_iterator it = pending.begin(); it != pending.end(); ++it)
            if (check[it->first] != it->second)
            { error = "Map name verification failed for " + it->first + ". Names remain pending; check this map's name and retry Save File."; return false; }
        return true;
    }

    bool Save()
    {
        if (pending.empty()) return true;
        std::string bytes, output;
        if (!ready || !Read(path, bytes)) { error = "Cannot read the active name XML."; return false; }
        if (!Prepare(bytes, output)) return false;
        const std::string directory = path.substr(0, path.find_last_of("\\/") + 1);
        char stage[MAX_PATH];
        if (!GetTempFileNameA(directory.c_str(), "map", 0, stage))
        { error = "Cannot create a temporary name file."; return false; }
        HANDLE file = CreateFileA(stage, GENERIC_WRITE, 0, NULL, TRUNCATE_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        DWORD written = 0;
        bool ok = file != INVALID_HANDLE_VALUE;
        if (ok)
        {
            ok = WriteFile(file, output.data(), (DWORD)output.size(), &written, NULL) &&
                written == output.size() && FlushFileBuffers(file);
            CloseHandle(file);
        }
        std::string verify, latest;
        ok = ok && Read(stage, verify) && verify == output && Read(path, latest) && latest == bytes;
        // Reserve a unique backup name; ReplaceFile preserves the original table.
        char backup[MAX_PATH];
        if (ok)
        {
            ok = GetTempFileNameA(directory.c_str(), "bak", 0, backup) != 0;
            if (ok)
            {
                DeleteFileA(backup);
                ok = ReplaceFileA(path.c_str(), stage, backup, 0, NULL, NULL) != FALSE;
            }
        }
        if (!ok)
        { DeleteFileA(stage); error = "Could not replace the name XML. Map names remain unsaved; retry Save File."; return false; }
        Parse(output, original);
        pending.clear();
        return true;
    }
};
