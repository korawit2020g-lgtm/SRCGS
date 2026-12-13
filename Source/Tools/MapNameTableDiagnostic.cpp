#include <iostream>
#include <stdexcept>
#include "../SpecialTool/MapListPage/MapNameTable.h"

static void Require(bool condition, const char* label)
{
    if (!condition) throw std::runtime_error(label);
    std::cout << "PASS: " << label << "\n";
}

int main(int argc, char** argv)
{
    try
    {
        if (argc != 3) return 2;
        MapNameTable names;
        Require(names.Load(argv[1], "GS"), "load real GS XML");
        Require(names.Get("MAP_294_0") == "Secret Pyramid (Treasure Room)", "resolve real display name");
        std::string original, output;
        Require(MapNameTable::Read(argv[1], original), "read original");
        // Thai UTF-8, XML entities, existing and newly added map keys.
        const std::string thai = "\xE0\xB9\x81\xE0\xB8\x9C\xE0\xB8\x99\xE0\xB8\x97\xE0\xB8\xB5\xE0\xB9\x88 & <A> \"B\"";
        names.Set("MAP_294_0", thai);
        names.Set("MAP_60000_1", "New map");
        Require(names.Prepare(original, output), "prepare Thai + new map");
        MapNameTable::Names parsed;
        Require(names.Parse(output, parsed), "parse edited XML");
        Require(parsed["MAP_294_0"] == thai && parsed["MAP_60000_1"] == "New map", "Thai/entity roundtrip");
        bool unchanged = true;
        for (MapNameTable::Names::const_iterator it = names.original.begin(); it != names.original.end(); ++it)
            if (it->first != "MAP_294_0" && parsed[it->first] != it->second) unchanged = false;
        Require(unchanged, "all other map names unchanged");
        std::string reverted = output;
        size_t begin = reverted.find("<SENTENSE Ver=\"1\" Id=\"MAP_60000_1\">");
        size_t end = reverted.find("</SENTENSE>\r\n", begin);
        reverted.erase(begin, end + 13 - begin);
        const std::string escaped = MapNameTable::EscapeName(thai);
        begin = reverted.find(escaped);
        reverted.replace(begin, escaped.size(), "Secret Pyramid (Treasure Room)");
        Require(reverted == original, "all unrelated XML bytes unchanged");
        std::string changed = original;
        begin = changed.find("Secret Pyramid (Treasure Room)", changed.find("Id=\"MAP_294_0\""));
        changed.replace(begin, 29, "External change");
        Require(!names.Prepare(changed, output), "external name conflict rejected");
        const std::string sample = "<?xml version=\"1.0\" encoding=\"utf-8\"?>\r\n<TEXT>\r\n<SENTENSE Ver=\"1\" Id=\"MAP_1_0\"><VALUE Lang=\"th\">Thai original</VALUE><VALUE Lang=\"GS\">GS original</VALUE></SENTENSE>\r\n</TEXT>\r\n";
        MapNameTable fixture;
        fixture.language = "gs";
        Require(fixture.Parse(sample, fixture.original), "case insensitive language");
        fixture.Set("MAP_1_0", "Updated");
        Require(fixture.Prepare(sample, output) && output.find("Thai original") != std::string::npos,
            "preserve other language");
        const std::string emptyValue = "<TEXT><SENTENSE Ver=\"1\" Id=\"MAP_1_0\"><VALUE Lang=\"GS\" /></SENTENSE></TEXT>";
        MapNameTable emptyFixture;
        emptyFixture.language = "GS";
        Require(emptyFixture.Parse(emptyValue, emptyFixture.original), "read empty name");
        emptyFixture.Set("MAP_1_0", "Filled");
        Require(emptyFixture.Prepare(emptyValue, output), "fill self-closing VALUE");
        // TinyXML normally collapses raw spaces and trims leading/trailing
        // whitespace. Edited display names must survive verification exactly.
        const char* whitespaceNames[] = {"Map  Name", " Map Name", "Map Name ", "Map\tName", "Map\r\nName", "  ", "\t \r\n", "", "A & <B> \"C\" 'D' ]]>"};
        for (size_t i = 0; i < sizeof(whitespaceNames) / sizeof(whitespaceNames[0]); ++i)
        {
            MapNameTable spaced;
            spaced.language = "GS";
            Require(spaced.Parse(sample, spaced.original), "load whitespace fixture");
            spaced.Set("MAP_1_0", whitespaceNames[i]);
            Require(spaced.Prepare(sample, output), "prepare exact whitespace name");
            Require(spaced.Parse(output, parsed) && parsed["MAP_1_0"] == whitespaceNames[i], "preserve exact whitespace name");
        }
        Require(TIXMLOLD::TiXmlBase::IsWhiteSpaceCondensed(), "global XML whitespace setting unchanged");
        MapNameTable thaiReal;
        const std::string liveThaiPath = "D:\\srcgs\\Client EP9\\Data\\Gui\\GameInText.xml";
        Require(thaiReal.Load(liveThaiPath, "th"), "load active GameInText Thai table");
        std::string liveThai;
        Require(MapNameTable::Read(liveThaiPath, liveThai), "read active table without writing");
        thaiReal.Set("MAP_163_0", " " + thai + "  ");
        thaiReal.Set("MAP_162_0", thai + "  " + thai);
        Require(thaiReal.Prepare(liveThai, output) && thaiReal.Parse(output, parsed) &&
            parsed["MAP_163_0"] == " " + thai + "  " && parsed["MAP_162_0"] == thai + "  " + thai,
            "real active table accepts exact Thai whitespace and entities");
        // Only an isolated test directory is writable, never the real XML.
        const std::string sandbox = std::string(argv[2]) + "\\name-test.xml";
        HANDLE file = CreateFileA(sandbox.c_str(), GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
        Require(file != INVALID_HANDLE_VALUE, "create isolated fixture");
        DWORD written;
        WriteFile(file, sample.data(), (DWORD)sample.size(), &written, NULL);
        CloseHandle(file);
        Require(fixture.Load(sandbox, "GS"), "load fixture");
        fixture.Set("MAP_1_0", thai);
        Require(fixture.Save(), "atomic XML save with backup");
        Require(fixture.pending.empty() && fixture.Load(sandbox, "GS") && fixture.Get("MAP_1_0") == thai,
            "save/reopen matches");
        fixture.Set("MAP_1_0", thai);
        Require(fixture.pending.empty(), "unchanged name queues no write");
        fixture.Set("MAP_1_0", "Unsaved");
        MapNameTable reopened;
        Require(reopened.Load(sandbox, "GS") && reopened.Get("MAP_1_0") == thai,
            "pending edits do not touch disk");
        HANDLE locked = CreateFileA(sandbox.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
        Require(locked != INVALID_HANDLE_VALUE, "lock isolated name file");
        Require(!fixture.Save() && !fixture.pending.empty(), "failed save keeps pending edits");
        CloseHandle(locked);
        Require(reopened.Load(sandbox, "GS") && reopened.Get("MAP_1_0") == thai,
            "failed save preserves original XML");
        Require(fixture.Save() && reopened.Load(sandbox, "GS") && reopened.Get("MAP_1_0") == "Unsaved",
            "retry saves after file unlocked");
        fixture.Set("MAP_1_0", " " + thai + "  ");
        Require(fixture.Save() && reopened.Load(sandbox, "GS") && reopened.Get("MAP_1_0") == " " + thai + "  ",
            "atomic whitespace save and reopen exact");
        std::cout << "ALL TESTS PASSED\n";
        return 0;
    }
    catch (const std::exception& e) { std::cerr << e.what() << "\n"; return 1; }
}
