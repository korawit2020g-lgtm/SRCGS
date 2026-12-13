#include "CryptCore.h"
#include <iostream>
#include <memory>
#include <atomic>
#include <map>
#include "../../=zlib/iowin32.h"

namespace gscrypt {
static void Check(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }
std::string Utf8(const std::wstring& value) {
    int n = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(), (int)value.size(), nullptr, 0, nullptr, nullptr);
    Check(n > 0 || value.empty(), "Invalid Unicode path");
    std::string out(n, 0);
    if (n) WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(), (int)value.size(), out.data(), n, nullptr, nullptr);
    return out;
}
std::wstring Wide(const std::string& value) {
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), (int)value.size(), nullptr, 0);
    if (!n && !value.empty()) throw std::runtime_error("Invalid UTF-8");
    std::wstring out(n, 0);
    if (n) MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), (int)value.size(), out.data(), n);
    return out;
}
struct Handle {
    HANDLE h;
    explicit Handle(HANDLE value) : h(value) {}
    ~Handle() { if (h != INVALID_HANDLE_VALUE) CloseHandle(h); }
};
Bytes Read(const fs::path& file) {
    Handle h(CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
    Check(h.h != INVALID_HANDLE_VALUE, "Cannot read input file (missing, locked or inaccessible)");
    LARGE_INTEGER size;
    Check(GetFileSizeEx(h.h, &size) && size.QuadPart >= 0 && size.QuadPart <= gs_rcc::MaxPayload + 1048576, "File exceeds supported 256 MiB payload limit");
    Bytes bytes((size_t)size.QuadPart);
    size_t pos = 0;
    while (pos < bytes.size()) {
        DWORD got = 0, count = (DWORD)std::min<size_t>(65536, bytes.size() - pos);
        Check(ReadFile(h.h, bytes.data() + pos, count, &got, nullptr) && got > 0, "Input read failed");
        pos += got;
    }
    return bytes;
}
static fs::path StageName(const fs::path& destination) {
    static std::atomic<unsigned> sequence{0};
    return destination.parent_path() / (destination.filename().wstring() + L".gscrypt-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(++sequence) + L".tmp");
}
void WriteNew(const fs::path& file, const Bytes& bytes) {
    Check(!fs::exists(file), "Output exists; choose a new output folder/file (no overwrite)");
    fs::create_directories(file.parent_path());
    const auto stage = StageName(file);
    bool created = false;
    try {
        {
            Handle h(CreateFileW(stage.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr));
            Check(h.h != INVALID_HANDLE_VALUE, "Cannot create output stage");
            created = true;
            size_t pos = 0;
            while (pos < bytes.size()) {
                DWORD written = 0, count = (DWORD)std::min<size_t>(65536, bytes.size() - pos);
                Check(WriteFile(h.h, bytes.data() + pos, count, &written, nullptr) && written == count, "Output write failed");
                pos += written;
            }
            Check(FlushFileBuffers(h.h) != FALSE, "Output flush failed");
        }
        Check(Read(stage) == bytes, "Output verification failed");
        Check(MoveFileExW(stage.c_str(), file.c_str(), MOVEFILE_WRITE_THROUGH) != FALSE, "Output changed during write; refusing overwrite");
    } catch (...) { if (created) DeleteFileW(stage.c_str()); throw; }
}
static std::wstring Lower(std::wstring value) {
    std::transform(value.begin(), value.end(), value.begin(), towlower); return value;
}
static fs::path Physical(const fs::path& path) {
    return fs::weakly_canonical(fs::absolute(path)).lexically_normal();
}
static bool Within(const fs::path& file, const fs::path& root) {
    auto f = Lower(Physical(file).wstring()), r = Lower(Physical(root).wstring());
    if (f == r) return true;
    if (!r.empty() && r.back() != L'\\') r += L'\\';
    return f.size() >= r.size() && f.compare(0, r.size(), r) == 0;
}
static std::vector<fs::path> Files(const fs::path& root) {
    Check(fs::is_directory(root), "Input folder does not exist");
    std::vector<fs::path> files;
    for (fs::recursive_directory_iterator i(root), end; i != end; ++i) {
        DWORD attributes = GetFileAttributesW(i->path().c_str());
        if (attributes == INVALID_FILE_ATTRIBUTES) throw std::runtime_error("Cannot inspect input entry");
        if (attributes & FILE_ATTRIBUTE_REPARSE_POINT) { if (i->is_directory()) i.disable_recursion_pending(); continue; }
        if (i->is_regular_file()) files.push_back(i->path());
    }
    std::sort(files.begin(), files.end()); return files;
}
static bool XMLValid(const Bytes& bytes) {
    if (bytes.empty() || std::find(bytes.begin(), bytes.end(), 0) != bytes.end()) return false;
    const std::string text(bytes.begin(), bytes.end());
    TIXMLOLD::TiXmlDocument doc;
    doc.Parse(text.c_str(), nullptr, TIXMLOLD::TIXML_ENCODING_UTF8);
    return !doc.Error() && doc.RootElement();
}
static uint32_t U32(const Bytes& data, size_t offset) {
    Check(offset + 4 <= data.size(), "Truncated file header");
    uint32_t value; memcpy(&value, data.data() + offset, 4); return value;
}
static bool PrivateHeader(const Bytes& bytes) {
    return bytes.size() >= 16 && U32(bytes, 0) == 256 && U32(bytes, 4) == bytes.size() - 16;
}
static void TextKey(sc::CRijndael& cipher, int version) {
    Check(version > 0 && version <= sc::CRijndael::MAX_SUPPORTED_VERSION, "Unsupported GS text encryption version");
    cipher.Initialize(sc::CRijndael::sm_Version[version - 1].c_str(), sc::CRijndael::sm_KeyLength[version - 1],
        sc::CRijndael::sm_chain0, sc::CRijndael::sm_KeyLength[version - 1]);
}
static Bytes Text(const Bytes& input, bool encrypt, int outputVersion = sc::CRijndael::VERSION, bool requireText = true) {
    if (encrypt) {
        if (requireText)
            Check(std::find(input.begin(), input.end(), 0) == input.end(), "TextFiles requires NUL-free text, not UTF-16 or binary. Use GS RCC for Lua/Luc.");
        sc::CRijndael cipher; TextKey(cipher, outputVersion);
        int n = cipher.GetEncryptLength((int)input.size());
        Bytes out(4 + n, 0);
        const int version = outputVersion;
        memcpy(out.data(), &version, 4);
        if (n) cipher.EncryptEx((const char*)input.data(), (char*)out.data() + 4, (int)input.size());
        return out;
    }
    int version = (int)U32(input, 0);
    Check((input.size() - 4) % 16 == 0, "Invalid encrypted text size");
    sc::CRijndael cipher; TextKey(cipher, version);
    Bytes out(input.begin() + 4, input.end());
    if (!out.empty()) cipher.DecryptEx((char*)out.data(), (int)out.size());
    while (!out.empty() && out.back() == 0) out.pop_back();
    return out;
}

static void VerifyTransform(const Bytes& source, const Bytes& transformed, const std::string& entry,
    const Options& options, bool encrypt) {
    if (options.kind == Kind::Texture || options.kind == Kind::XFile) return;
    if (!encrypt && options.kind == Kind::Text) {
        const int sourceVersion = (int)U32(source, 0);
        Check(Text(transformed, true, sourceVersion, false) == source,
            "Text roundtrip verification failed");
        return;
    }
    const auto inverse = Transform(transformed, entry, options, !encrypt);
    Check(encrypt ? inverse == source : Transform(inverse, entry, options, false) == transformed,
        "Roundtrip verification failed");
}
// Use the actual GS reader/writer, rather than UF's differing texture/X codecs.
static Bytes Private(const Bytes& input, bool encrypt, Kind kind, const std::string& entry) {
    ENCRYPT_DATA::InitKey();
    if (encrypt) Check(!PrivateHeader(input), "Already encoded private resource; refusing double encryption");
    else Check(PrivateHeader(input), "Not a valid GS MTF/MXF private resource");
    char tempRoot[MAX_PATH], temp[MAX_PATH];
    Check(GetTempPathA(MAX_PATH, tempRoot) && GetTempFileNameA(tempRoot, "gsc", 0, temp), "Cannot create codec temporary directory");
    Check(DeleteFileA(temp) && CreateDirectoryA(temp, nullptr), "Cannot reserve codec directory");
    std::string extension = kind == Kind::XFile ? ".x" : (Lower(fs::path(Wide(entry)).extension().wstring()) == L".tga" ? ".tga" : ".dds");
    auto source = fs::path(temp) / ("source" + extension), dest = fs::path(temp) / "output.bin";
    try {
        WriteNew(source, input);
        CPrivateResource resource(kind == Kind::XFile ? CPrivateResource::ETypeSkin : CPrivateResource::ETypeTexture);
        const std::string src = source.string(), dst = dest.string();
        Check(encrypt ? resource.SaveFileEnc(src.c_str(), dst.c_str(), false) : resource.SaveFileDec(src.c_str(), dst.c_str(), false), "GS private resource conversion failed");
        Bytes result = Read(dest);
        if (encrypt) {
            CPrivateResource reader(kind == Kind::XFile ? CPrivateResource::ETypeSkin : CPrivateResource::ETypeTexture);
            Check(reader.LoadFileDec(dst.c_str()) && reader.GetSize() == input.size() &&
                (input.empty() || memcmp(reader.GetData(), input.data(), input.size()) == 0), "GS private resource reader verification failed");
        }
        DeleteFileW(source.c_str()); DeleteFileW(dest.c_str()); RemoveDirectoryA(temp);
        return result;
    } catch (...) { DeleteFileW(source.c_str()); DeleteFileW(dest.c_str()); RemoveDirectoryA(temp); throw; }
}
Bytes Transform(const Bytes& input, const std::string& entry, const Options& options, bool encrypt) {
    Check(input.size() <= gs_rcc::MaxPayload + 1048576, "Input too large");
    const Kind kind = options.kind;
    if (kind == Kind::RCC || kind == Kind::Animation || kind == Kind::Effect) {
        Bytes result;
        if (encrypt) {
            Check(!gs_rcc::HasMagic(input.data(), input.size()), "Already GS RCC encoded; refusing double encryption");
            Check(gs_rcc::Encode(input.data(), input.size(), entry.c_str(), result), "GS RCC encryption failed");
            Bytes check;
            Check(gs_rcc::Decode(result.data(), result.size(), entry.c_str(), check) && check == input, "GS RCC reader verification failed");
        } else {
            Check(gs_rcc::HasMagic(input.data(), input.size()), "Not a GS encrypted RCC payload (no guessing of legacy formats)");
            Check(gs_rcc::Decode(input.data(), input.size(), entry.c_str(), result), "Authentication failed: wrong key, entry path, renamed file or damaged payload");
        }
        return result;
    }
    if (kind == Kind::Ran2) throw std::runtime_error("Ran2 is a UF-only conversion; not enabled for GS");
    if (kind == Kind::Text) return Text(input, encrypt);
    if (kind == Kind::Texture || kind == Kind::XFile) return Private(input, encrypt, kind, entry);
    Bytes out(input);
    if (kind == Kind::XML) {
        if (encrypt) Check(XMLValid(input), "XML input is invalid or already encrypted");
        Check(!out.empty(), "Empty XML");
        if (encrypt) NS_XMLCRYPT::Encode(out.data(), (int)out.size());
        else NS_XMLCRYPT::Decode(out.data(), (int)out.size());
        if (!encrypt) Check(XMLValid(out), "Decoded XML is invalid; wrong mode or damaged file");
    } else if (kind == Kind::Stream) {
        Check(options.byteType > EMBYTECRYPT_NONE && options.byteType < EMBYTECRYPT_SIZE && options.byteType != EMBYTECRYPT_RAN2, "Choose a GS ByteCrypt encode type");
        Check(options.bypass < out.size(), "Bypass header is greater than or equal to file size");
        if (encrypt) BYTECRYPT::byte_encode(out.data() + options.bypass, (DWORD)(out.size() - options.bypass), (EMBYTECRYPT)options.byteType);
        else BYTECRYPT::byte_decode(out.data() + options.bypass, (DWORD)(out.size() - options.bypass), (EMBYTECRYPT)options.byteType);
    } else throw std::runtime_error("Unknown file mode");
    return out;
}
bool Matches(const fs::path& file, Kind kind, bool encrypt) {
    const auto ext = Lower(file.extension().wstring());
    const std::set<std::wstring> blocked = {L".exe",L".dll",L".lnk",L".url",L".pdb",L".zip",L".rcc",L".7z",L".bak",L".tmp"};
    if (blocked.count(ext)) return false;
    if (kind == Kind::XML) return ext == L".xml";
    if (kind == Kind::Texture) return encrypt ? ext == L".dds" || ext == L".tga" : ext == L".mtf";
    if (kind == Kind::XFile) return ext == (encrypt ? L".x" : L".mxf");
    if (kind == Kind::Animation) return ext == L".bin";
    if (kind == Kind::Effect) return ext == L".egp";
    return true;
}
static fs::path OutputName(const fs::path& relative, const Bytes& source, Kind kind, bool encrypt) {
    auto result = relative;
    if (kind == Kind::Texture) result.replace_extension(encrypt ? L".mtf" : U32(source, 8) == TEXTURE_TGA ? L".tga" : L".dds");
    if (kind == Kind::XFile) result.replace_extension(encrypt ? L".mxf" : L".x");
    return result;
}
static void ReplaceInplace(const fs::path& file, const fs::path& backup, const Bytes& transformed) {
    Check(!fs::exists(backup), "Backup already exists");
    fs::create_directories(backup.parent_path());
    const auto stage = StageName(file);
    WriteNew(stage, transformed);
    if (!ReplaceFileW(file.c_str(), stage.c_str(), backup.c_str(), 0, nullptr, nullptr)) {
        DeleteFileW(stage.c_str()); throw std::runtime_error("Cannot replace file; original retained");
    }
}
Result Folder(const fs::path& input, const fs::path& output, const Options& options, bool encrypt, Log log) {
    Check(options.kind != Kind::Ran2, "Ran2 is not supported by GS");
    const auto root = Physical(input), target = Physical(output);
    if (options.inplace) Check(root == target, "Inplace requires the same input/output folder");
    else Check(!Within(root, target) && !Within(target, root), "Input/output folders overlap (including junctions); choose separate folders");
    auto files = Files(root);
    Result result;
    std::set<std::wstring> outputs;
    const auto backupRoot = root.parent_path() / (L"FileCryptBackup-" + std::to_wstring(GetTickCount64()) + L"-" + std::to_wstring(GetCurrentProcessId()));
    if (options.inplace) log(L"Backup folder: " + backupRoot.wstring());
    for (const auto& file : files) {
        if (!Matches(file, options.kind, encrypt)) { ++result.skipped; continue; }
        try {
            const auto relative = file.lexically_relative(root);
            const auto bytes = Read(file);
            const auto relativeOutput = OutputName(relative, bytes, options.kind, encrypt);
            const auto out = target / relativeOutput;
            Check(Within(out, target), "Output escaped selected folder");
            Check(outputs.insert(Lower(out.wstring())).second, "Two inputs resolve to the same output name");
            const auto entry = Utf8(relative.generic_wstring());
            const auto transformed = Transform(bytes, entry, options, encrypt);
            VerifyTransform(bytes, transformed, entry, options, encrypt);
            if (options.inplace && relative == relativeOutput) ReplaceInplace(file, backupRoot / relative, transformed);
            else WriteNew(out, transformed);
            ++result.succeeded;
            log(L"OK  " + relative.wstring());
        } catch (const std::exception& e) { ++result.failed; log(L"FAIL " + file.filename().wstring() + L": " + Wide(e.what())); }
    }
    log(L"Finished: " + std::to_wstring(result.succeeded) + L" succeeded, " + std::to_wstring(result.failed) + L" failed, " + std::to_wstring(result.skipped) + L" skipped.");
    return result;
}
void File(const fs::path& input, const fs::path& output, const Options& options, bool encrypt) {
    Check(Physical(input) != Physical(output), "Input/output must differ; originals are not overwritten");
    const auto bytes = Read(input);
    const auto entry = Utf8(input.filename().wstring());
    Check(input.filename() == output.filename() || (options.kind != Kind::RCC && options.kind != Kind::Animation && options.kind != Kind::Effect), "RCC payload output must keep its entry filename; use a separate output folder");
    const auto transformed = Transform(bytes, entry, options, encrypt);
    VerifyTransform(bytes, transformed, entry, options, encrypt);
    WriteNew(output, transformed);
}
Result CopyFolder(const fs::path& input, const fs::path& output, Log log) {
    const auto root = Physical(input), target = Physical(output);
    Check(!Within(root, target) && !Within(target, root), "Input/output folders overlap");
    Result result;
    for (const auto& file : Files(root)) {
        if (!Matches(file, Kind::RCC, true)) { ++result.skipped; continue; }
        try {
            const auto relative = file.lexically_relative(root);
            const auto destination = target / relative;
            Check(Within(destination, target), "Output escaped selected folder");
            WriteNew(destination, Read(file));
            ++result.succeeded; log(L"COPY " + relative.wstring());
        } catch (const std::exception& e) { ++result.failed; log(L"FAIL: " + Wide(e.what())); }
    }
    log(L"Copy finished: " + std::to_wstring(result.succeeded) + L" succeeded, " + std::to_wstring(result.failed) + L" failed.");
    return result;
}
static Bytes Plain(const fs::path& file, const std::string& entry) {
    auto bytes = Read(file);
    if (gs_rcc::HasMagic(bytes.data(), bytes.size())) {
        Bytes plain;
        Check(gs_rcc::Decode(bytes.data(), bytes.size(), entry.c_str(), plain), "Encoded entry path/name mismatch or damaged payload");
        return plain;
    }
    return bytes;
}
// Legacy minizip uses char* paths. Use its Windows callbacks with a wide-path
// opener so Thai output directories never pass through a lossy ANSI conversion.
static voidpf ZCALLBACK OpenWide(voidpf opaque, const char*, int mode) {
    const wchar_t* file = static_cast<const wchar_t*>(opaque);
    // The remaining callbacks expect the iowin32 stream shape (HANDLE, error).
    struct Stream { HANDLE file; int error; };
    DWORD access = (mode & ZLIB_FILEFUNC_MODE_READWRITEFILTER) == ZLIB_FILEFUNC_MODE_READ ? GENERIC_READ : GENERIC_READ | GENERIC_WRITE;
    DWORD disposition = mode & ZLIB_FILEFUNC_MODE_CREATE ? CREATE_ALWAYS : OPEN_EXISTING;
    HANDLE h = CreateFileW(file, access, FILE_SHARE_READ, nullptr, disposition, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return nullptr;
    auto stream = static_cast<Stream*>(malloc(sizeof(Stream)));
    if (!stream) { CloseHandle(h); return nullptr; }
    stream->file = h; stream->error = 0; return stream;
}
static zlib_filefunc_def WideCallbacks(const fs::path& file) {
    zlib_filefunc_def result;
    fill_win32_filefunc(&result);
    result.zopen_file = OpenWide;
    result.opaque = const_cast<wchar_t*>(file.c_str());
    return result;
}
void Verify(const fs::path& input, const fs::path& archive) {
    const auto root = Physical(input);
    auto callbacks = WideCallbacks(archive);
    unzFile zipped = unzOpen2("unicode", &callbacks);
    Check(zipped != nullptr, "Cannot read staged RCC");
    try {
        Check(gs_rcc::IsProtectedArchive(zipped), "RCC marker verification failed");

        std::map<std::string, fs::path> expected;
        for (const auto& file : Files(root)) {
            if (!Matches(file, Kind::RCC, true)) continue;
            const auto entry = Utf8(file.lexically_relative(root).generic_wstring());
            Check(expected.emplace(gs_rcc::CanonicalName(entry.c_str()), file).second,
                "Duplicate case-insensitive RCC input entry");
        }

        unz_global_info archiveInfo = {};
        Check(unzGetGlobalInfo(zipped, &archiveInfo) == UNZ_OK &&
            archiveInfo.number_entry == expected.size() && !expected.empty(),
            "RCC entry count differs from input");
        Check(unzGoToFirstFile(zipped) == UNZ_OK, "Cannot enumerate RCC entries");

        size_t count = 0;
        for (uLong index = 0; index < archiveInfo.number_entry; ++index) {
            unz_file_info info = {};
            char name[MAX_PATH] = {};
            Check(unzGetCurrentFileInfo(zipped, &info, name, MAX_PATH, nullptr, 0, nullptr, 0) == UNZ_OK,
                "Invalid RCC entry metadata");
            const std::string entry(name);
            const auto found = expected.find(gs_rcc::CanonicalName(entry.c_str()));
            Check(found != expected.end(), "Unexpected or duplicate RCC entry");
            Bytes decoded;
            Check(gs_rcc::ReadEntry(zipped, entry.c_str(), info.flag, info.uncompressed_size, true, decoded), "GS RCC reader failed to authenticate entry");
            Check(decoded == Plain(found->second, entry), "RCC content verification failed");
            expected.erase(found);
            ++count;
            if (index + 1 < archiveInfo.number_entry)
                Check(unzGoToNextFile(zipped) == UNZ_OK, "Cannot enumerate next RCC entry");
        }
        Check(expected.empty() && count == archiveInfo.number_entry, "Missing RCC entry");
        unzClose(zipped);
    } catch (...) { unzClose(zipped); throw; }
}
void Pack(const fs::path& input, const fs::path& output, Log log) {
    const auto root = Physical(input), target = Physical(output);
    Check(!Within(target, root), "RCC output must be outside the input folder");
    Check(!fs::exists(target), "RCC output exists; choose a new filename (no overwrite)");
    auto files = Files(root);
    fs::create_directories(target.parent_path());
    const auto stage = StageName(target);
    Handle reserve(CreateFileW(stage.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr));
    Check(reserve.h != INVALID_HANDLE_VALUE, "Cannot reserve RCC stage");
    CloseHandle(reserve.h); reserve.h = INVALID_HANDLE_VALUE;
    auto callbacks = WideCallbacks(stage);
    zipFile zip = zipOpen2("unicode", APPEND_STATUS_CREATE, nullptr, &callbacks);
    if (!zip) { DeleteFileW(stage.c_str()); throw std::runtime_error("Cannot create RCC stage"); }
    try {
        size_t count = 0;
        std::set<std::string> entries;
        for (const auto& file : files) {
            if (!Matches(file, Kind::RCC, true)) continue;
            const auto entry = Utf8(file.lexically_relative(root).generic_wstring());
            Check(entries.insert(gs_rcc::CanonicalName(entry.c_str())).second, "Duplicate case-insensitive RCC entry");
            Check(entry.size() < MAX_PATH, "RCC entry path is too long");
            zip_fileinfo info = {};
            auto plain = Plain(file, entry);
            Check(gs_rcc::WriteEntry(zip, entry.c_str(), &info, plain.data(), plain.size()), "RCC write failed");
            Check(fs::file_size(stage) < 0x7f000000ULL, "RCC exceeds this legacy reader's 2 GiB archive limit");
            ++count; log(L"PACK " + Wide(entry));
        }
        Check(count > 0, "No packable files in input folder");
        Check(zipClose(zip, gs_rcc::ArchiveComment) == ZIP_OK, "RCC close failed"); zip = nullptr;
        Verify(root, stage);
        Check(MoveFileExW(stage.c_str(), target.c_str(), MOVEFILE_WRITE_THROUGH) != FALSE, "RCC output changed; refusing overwrite");
        log(L"Verified " + std::to_wstring(count) + L" entries. RCC: " + target.wstring());
    } catch (...) { if (zip) zipClose(zip, nullptr); DeleteFileW(stage.c_str()); throw; }
}
}
