#pragma once
#include "../Encrypt/RccCipher.h"
#include "../../=zlib/unzip.h"
#include "../../=zlib/zip.h"
#include <sstream>

namespace gs_rcc {
inline bool IsProtectedArchive(unzFile archive) {
    char comment[sizeof(ArchiveComment)] = {};
    int count = unzGetGlobalComment(archive, comment, sizeof(comment));
    return count == sizeof(ArchiveComment) - 1 &&
        std::memcmp(comment, ArchiveComment, sizeof(ArchiveComment) - 1) == 0;
}
inline bool ReadRawEntry(unzFile archive, unsigned long size, const char* password, Bytes& bytes) {
    Wipe(bytes);
    if (size > MaxPayload + HeaderSize ||
        unzOpenCurrentFilePassword(archive, password) != UNZ_OK) return false;
    bytes.resize(size);
    size_t done = 0;
    int count = 0;
    unsigned char tail;
    while (done < size) {
        unsigned chunk = static_cast<unsigned>((size - done) > 65536 ? 65536 : size - done);
        count = unzReadCurrentFile(archive, bytes.data() + done, chunk);
        if (count <= 0) break;
        done += count;
    }
    bool valid = done == size && count >= 0 && unzReadCurrentFile(archive, &tail, 1) == 0;
    const int closed = unzCloseCurrentFile(archive);
    if (!valid || closed != UNZ_OK) { Wipe(bytes); return false; }
    return true;
}
inline std::string LegacyPassword(const char* name, unsigned long size) {
    std::string password(name);
    for (size_t i = 0; i < password.size(); ++i) {
        unsigned char c = password[i] == '/' ? '\\' : static_cast<unsigned char>(password[i]);
        password[i] = static_cast<unsigned char>(((c + 0x54) ^ 0xa4) + 0x17);
    }
    std::ostringstream encoded; encoded << password.c_str() << size;
    return encoded.str();
}
inline bool ReadEntry(unzFile archive, const char* name, unsigned long flags,
    unsigned long size, bool requireProtected, Bytes& output) {
    Wipe(output);
    SecretBytes raw;
    bool opened = false;
    if (flags & 1) {
        if (requireProtected) return false;
        // Legacy widget archives may store mixed case names but derive passwords from lowercase names.
        opened = ReadRawEntry(archive, size, LegacyPassword(name, size).c_str(), raw);
        const std::string lowerName = CanonicalName(name);
        if (!opened && lowerName != name)
            opened = ReadRawEntry(archive, size, LegacyPassword(lowerName.c_str(), size).c_str(), raw);
        if (!opened) opened = ReadRawEntry(archive, size, "tkqwlf", raw);
    } else opened = ReadRawEntry(archive, size, NULL, raw);
    if (!opened) return false;
    if (HasMagic(raw.data(), raw.size())) return Decode(raw.data(), raw.size(), name, output);
    if (requireProtected) return false;
    output.assign(raw.begin(), raw.end());
    return true;
}
inline bool WriteEntry(zipFile archive, const char* name, const zip_fileinfo* info,
    const unsigned char* input, size_t size) {
    Bytes protectedBytes;
    if (!Encode(input, size, name, protectedBytes)) return false;
    if (zipOpenNewFileInZip(archive, name, info, NULL, 0, NULL, 0, NULL, 0, 0) != ZIP_OK) return false;
    int written = zipWriteInFileInZip(archive, protectedBytes.data(), static_cast<unsigned>(protectedBytes.size()));
    int closed = zipCloseFileInZip(archive);
    return written == ZIP_OK && closed == ZIP_OK;
}
inline bool ReadDiskFile(HANDLE file, Bytes& data) {
    LARGE_INTEGER size;
    Wipe(data);
    if (!GetFileSizeEx(file, &size) || size.QuadPart < 0 || size.QuadPart > MaxPayload) return false;
    data.resize(static_cast<size_t>(size.QuadPart));
    size_t done = 0;
    while (done < data.size()) {
        DWORD got = 0;
        DWORD chunk = static_cast<DWORD>((data.size() - done) > 65536 ? 65536 : data.size() - done);
        if (!ReadFile(file, data.data() + done, chunk, &got, NULL) || !got) { Wipe(data); return false; }
        done += got;
    }
    return true;
}
}
