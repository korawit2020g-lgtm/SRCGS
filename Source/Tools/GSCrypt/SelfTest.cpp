#include "CryptCore.h"
#include <iostream>
#include "../../SigmaCore/File/StringFile.h"
#include "PathInput.h"
namespace gscrypt {
static void Require(bool ok, const char* name) { if (!ok) throw std::runtime_error(name); }
template<class F> static void Reject(F f, const char* name) {
    bool rejected = false; try { f(); } catch (const std::exception&) { rejected = true; }
    Require(rejected, name);
}
int SelfTest(const fs::path& realData, const fs::path& sandbox) {
    Require(!fs::exists(sandbox), "Self-test requires a NEW sandbox");
    fs::create_directories(sandbox);
    int tests = 0;
    auto pass = [&](const char* name) { ++tests; std::cout << "PASS " << name << "\n"; };
    auto log = [](const std::wstring& line) { std::cout << Utf8(line) << "\n"; };
    Require(TypedPath(L"  \"D:\\srcgs\\Client EP9\\Data\\Effect\" \r\n") == L"D:\\srcgs\\Client EP9\\Data\\Effect", "Copied quoted path");
    Require(TypedPath(L" \"D:\\ชื่อไทย\\โฟลเดอร์ มีช่องว่าง\" ") == L"D:\\ชื่อไทย\\โฟลเดอร์ มีช่องว่าง", "Thai path retains internal spaces");
    Require(TypedPath(L" \t\r\n").empty(), "Blank path");
    pass("Typed/pasted paths: quoted, whitespace, Thai and blank");
    Bytes binary(2049); for (size_t i = 0; i < binary.size(); ++i) binary[i] = (unsigned char)i;
    Options rcc;
    for (size_t n : {size_t(0),size_t(1),size_t(7),size_t(16),size_t(31),binary.size()}) {
        Bytes plain(binary.begin(),binary.begin()+n);
        auto encoded = Transform(plain,"nested/sample.bin",rcc,true);
        Require(Transform(encoded,"nested/sample.bin",rcc,false) == plain,"RCC roundtrip");
        Reject([&]{ Transform(encoded,"renamed.bin",rcc,false); },"RCC wrong entry must fail");
        encoded.back() ^= 1;
        Reject([&]{ Transform(encoded,"nested/sample.bin",rcc,false); },"RCC tamper must fail");
    }
    pass("GS AES-GCM sizes, authentication and tamper rejection");
    auto encoded = Transform(binary,"sample.bin",rcc,true);
    Reject([&]{ Transform(encoded,"sample.bin",rcc,true); },"Double encode rejected"); pass("No double encryption");
    Options text; text.kind = Kind::Text;
    for (size_t n : {size_t(0),size_t(1),size_t(15),size_t(16),size_t(17),size_t(1000)}) {
        Bytes plain(n,'A'); auto encrypted = Transform(plain,"sample.txt",text,true);
        Require(Transform(encrypted,"sample.txt",text,false) == plain,"Text roundtrip");
    }
    Reject([&]{ Transform(binary,"sample.txt",text,true); },"Binary text rejected"); pass("GS Rijndael text boundaries and binary rejection");
    const auto readerFixture = sandbox / L"reader.txt";
    const std::string readerText = "FIRST LINE\r\nSECOND LINE\r\n";
    WriteNew(readerFixture,Transform(Bytes(readerText.begin(),readerText.end()),"reader.txt",text,true));
    sc::CStringFile reader;
    Require(reader.Open(readerFixture.string().c_str(),TRUE) != FALSE,"GS CStringFile reader Open");
    char line[256] = {};
    reader.GetNextLine(line,256);
    Require(std::string(line) == "FIRST LINE","GS CStringFile decrypted first line");
    reader.GetNextLine(line,256);
    Require(std::string(line) == "SECOND LINE","GS CStringFile decrypted second line");
    reader.Close(); pass("Text ciphertext accepted by actual GS CStringFile reader");
    Options stream; stream.kind = Kind::Stream;
    for (int type = 1; type < EMBYTECRYPT_SIZE; ++type) {
        if (type == EMBYTECRYPT_RAN2) continue;
        stream.byteType = type;
        for (unsigned bypass : {0u,128u,132u,136u}) {
            stream.bypass = bypass;
            auto encrypted = Transform(binary,"sample.lev",stream,true);
            Require(std::equal(binary.begin(),binary.begin()+bypass,encrypted.begin()),"Bypass header unchanged");
            Require(Transform(encrypted,"sample.lev",stream,false) == binary,"ByteCrypt roundtrip");
        }
    }
    pass("All supported GS ByteCrypt types and bypass sizes");
    Options xml; xml.kind = Kind::XML;
    const std::string xmlText = u8"<?xml version=\"1.0\"?><root name=\"ทดสอบ\"><a>123 &amp; 456</a></root>";
    Bytes xmlBytes(xmlText.begin(),xmlText.end());
    auto xmlEncrypted = Transform(xmlBytes,"sample.xml",xml,true);
    Require(Transform(xmlEncrypted,"sample.xml",xml,false) == xmlBytes,"XML roundtrip");
    Reject([&]{ Transform(xmlEncrypted,"sample.xml",xml,true); },"XML double encode rejected");
    pass("GS XML Gui UTF-8 exact roundtrip");
    for (auto kind : {Kind::Texture,Kind::XFile}) {
        Options option; option.kind = kind;
        Bytes plain = binary;
        if (kind == Kind::Texture) memcpy(plain.data(),"DDS ",4);
        auto encrypted = Transform(plain,kind == Kind::Texture ? "test.dds" : "test.x",option,true);
        Require(Transform(encrypted,"test",option,false) == plain,"Private resource roundtrip");
    }
    pass("GS MTF/MXF actual private-resource reader");
    const auto input = sandbox / L"ต้นฉบับ", encryptedFolder = sandbox / L"เข้ารหัส", decryptedFolder = sandbox / L"ถอดรหัส";
    WriteNew(input / L"nested/sample.bin",binary);
    WriteNew(input / L"ชื่อไทย.xml",xmlBytes);
    size_t realCount = 0;
    for (const wchar_t* relative : {L"GLogic\\mapslist.lua",L"GLogic\\mapslist.luc",L"GLogic\\Level\\1w_square.lev",L"Effect\\cwz_gate.egp"}) {
        auto path = realData / relative;
        if (fs::is_regular_file(path)) { auto bytes = Read(path); WriteNew(input / relative,bytes); ++realCount; }
    }
    Require(realCount >= 2,"Real GS fixtures missing");
    auto result = Folder(input,encryptedFolder,rcc,true,log);
    Require(result.failed == 0 && result.succeeded == realCount + 2,"Folder encrypt");
    result = Folder(encryptedFolder,decryptedFolder,rcc,false,log);
    Require(result.failed == 0 && result.succeeded == realCount + 2,"Folder decrypt");
    for (const auto& entry : fs::recursive_directory_iterator(input)) if (entry.is_regular_file())
        Require(Read(entry.path()) == Read(decryptedFolder / entry.path().lexically_relative(input)),"Folder output bytes");
    pass("Real GS Lua/Luc/level/effect copies and Unicode folder roundtrip");
    Pack(input,sandbox / L"original.rcc",log); Verify(input,sandbox / L"original.rcc");
    Pack(encryptedFolder,sandbox / L"prepared.rcc",log); Verify(input,sandbox / L"prepared.rcc");
    pass("Plain and pre-encrypted folders packed and read by actual GS RCC reader");
    Reject([&]{ Pack(input,sandbox / L"original.rcc",log); },"Existing RCC retained");
    Reject([&]{ Folder(input,input / L"output",rcc,true,log); },"Nested output rejected");
    Reject([&]{ WriteNew(input / L"nested/sample.bin",xmlBytes); },"Existing output retained");
    pass("No overwrite and overlapping-folder rejection");
    auto copied = CopyFolder(input,sandbox / L"copy",log);
    Require(copied.failed == 0 && copied.succeeded == realCount+2,"Copy folder");
    pass("CopySame folder preserves bytes");
    const auto inplaceFolder = sandbox / L"inplace";
    WriteNew(inplaceFolder / L"sample.bin",binary);
    rcc.inplace = true;
    result = Folder(inplaceFolder,inplaceFolder,rcc,true,log);
    Require(result.succeeded == 1 && result.failed == 0,"Inplace conversion");
    Require(Transform(Read(inplaceFolder / L"sample.bin"),"sample.bin",rcc,false) == binary,"Inplace bytes");
    bool backupFound = false;
    for (const auto& entry : fs::directory_iterator(sandbox)) if (entry.is_directory() && entry.path().filename().wstring().find(L"FileCryptBackup-") == 0)
        backupFound = Read(entry.path() / L"sample.bin") == binary;
    Require(backupFound,"Inplace backup exact"); pass("Confirmed Inplace backup and atomic replacement");
    std::cout << "ALL " << tests << " TEST GROUPS PASSED; real fixture files=" << realCount << "\n";
    return 0;
}
}
