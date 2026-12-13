#pragma once
// RCC v1: zlib payload inside AES-256-GCM; header and entry name are authenticated.
#include <windows.h>
#include <bcrypt.h>
#include <vector>
#include <string>
#include <cstring>
#include "../../=ZipArchive/zlib/zlib.h"
#include "../../Tools/Private/RccCryptoKey.private.h"
#pragma comment(lib, "bcrypt.lib")

namespace gs_rcc {
static const size_t HeaderSize = 64;
static const size_t MaxPayload = 256u * 1024u * 1024u;
static const char ArchiveComment[] = "GS-RCC-AES256-GCM-V1";
static const unsigned char Magic[8] = {'G','S','R','C','C','G','C','M'};
typedef std::vector<unsigned char> Bytes;
inline void Wipe(Bytes& bytes) {
    if (!bytes.empty()) SecureZeroMemory(bytes.data(), bytes.size());
    bytes.clear();
}
struct SecretBytes : Bytes {
    ~SecretBytes() { Wipe(*this); }
};
inline std::string CanonicalName(const char* name) {
    std::string out(name ? name : "");
    for (size_t i = 0; i < out.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(out[i]);
        if (c == '/') out[i] = '\\';
        else if (c >= 'A' && c <= 'Z') out[i] = c + ('a' - 'A');
    }
    return out;
}
inline bool IsRccPath(const char* path) {
    std::string name = CanonicalName(path);
    size_t slash = name.find_last_of('\\');
    size_t ext = name.find(".rcc", slash == std::string::npos ? 0 : slash + 1);
    return ext != std::string::npos && (ext + 4 == name.size() || name[ext + 4] == '.' || name[ext + 4] == '-');
}
inline bool HasMagic(const unsigned char* p, size_t size) {
    return size >= 8 && std::memcmp(p, Magic, 8) == 0;
}
inline void Put64(unsigned char* p, unsigned long long value) {
    for (unsigned i = 0; i < 8; ++i) { p[i] = static_cast<unsigned char>(value); value >>= 8; }
}
inline unsigned long long Get64(const unsigned char* p) {
    unsigned long long value = 0;
    for (unsigned i = 0; i < 8; ++i) value |= static_cast<unsigned long long>(p[i]) << (8 * i);
    return value;
}
class Key {
    BCRYPT_ALG_HANDLE algorithm_;
    BCRYPT_KEY_HANDLE key_;
    SecretBytes object_;
    Key(const Key&);
    Key& operator=(const Key&);
public:
    Key() : algorithm_(NULL), key_(NULL) {}
    ~Key() {
        if (key_) BCryptDestroyKey(key_);
        if (algorithm_) BCryptCloseAlgorithmProvider(algorithm_, 0);
    }
    bool Open() {
        if (BCryptOpenAlgorithmProvider(&algorithm_, BCRYPT_AES_ALGORITHM, NULL, 0) < 0) return false;
        if (BCryptSetProperty(algorithm_, BCRYPT_CHAINING_MODE,
            reinterpret_cast<PUCHAR>(const_cast<wchar_t*>(BCRYPT_CHAIN_MODE_GCM)),
            sizeof(BCRYPT_CHAIN_MODE_GCM), 0) < 0) return false;
        ULONG size = 0, result = 0;
        if (BCryptGetProperty(algorithm_, BCRYPT_OBJECT_LENGTH,
            reinterpret_cast<PUCHAR>(&size), sizeof(size), &result, 0) < 0 || !size) return false;
        object_.resize(size);
        unsigned char secret[32];
        std::memcpy(secret, gs_rcc_private::key, sizeof(secret));
        NTSTATUS status = BCryptGenerateSymmetricKey(algorithm_, &key_, object_.data(), size,
            secret, sizeof(secret), 0);
        SecureZeroMemory(secret, sizeof(secret));
        return status >= 0;
    }
    bool Transform(bool encrypt, const unsigned char* input, size_t size,
        unsigned char* header, const char* entryName, Bytes& output) {
        const std::string name = CanonicalName(entryName);
        if (name.empty() || name.size() > 65535 || size > MaxPayload + 1024 * 1024) return false;
        Bytes aad(header, header + 48);
        aad.insert(aad.end(), name.begin(), name.end());
        BCRYPT_AUTHENTICATED_CIPHER_MODE_INFO info;
        BCRYPT_INIT_AUTH_MODE_INFO(info);
        info.pbNonce = header + 36; info.cbNonce = 12;
        info.pbTag = header + 48; info.cbTag = 16;
        info.pbAuthData = aad.data(); info.cbAuthData = static_cast<ULONG>(aad.size());
        output.resize(size ? size : 1);
        unsigned char dummy = 0;
        ULONG written = 0;
        NTSTATUS status = encrypt
            ? BCryptEncrypt(key_, const_cast<PUCHAR>(size ? input : &dummy), static_cast<ULONG>(size),
                &info, NULL, 0, output.data(), static_cast<ULONG>(output.size()), &written, 0)
            : BCryptDecrypt(key_, const_cast<PUCHAR>(size ? input : &dummy), static_cast<ULONG>(size),
                &info, NULL, 0, output.data(), static_cast<ULONG>(output.size()), &written, 0);
        if (status < 0 || written != size) { Wipe(output); return false; }
        output.resize(size);
        return true;
    }
};
inline bool Encode(const unsigned char* input, size_t size, const char* entryName, Bytes& output) {
    output.clear();
    if (size > MaxPayload || (!input && size)) return false;
    SecretBytes compressed;
    unsigned char dummy = 0;
    uLongf packedSize = compressBound(static_cast<uLong>(size));
    compressed.resize(packedSize);
    if (compress2(compressed.data(), &packedSize, size ? input : &dummy,
        static_cast<uLong>(size), Z_DEFAULT_COMPRESSION) != Z_OK) return false;
    compressed.resize(packedSize);
    bool useCompression = packedSize < size;
    const unsigned char* payload = useCompression ? compressed.data() : input;
    size_t payloadSize = useCompression ? packedSize : size;
    unsigned char header[HeaderSize] = {};
    std::memcpy(header, Magic, 8); header[8] = 1; header[10] = useCompression ? 1 : 0;
    std::memcpy(header + 12, gs_rcc_private::id, 8);
    Put64(header + 20, size); Put64(header + 28, payloadSize);
    if (BCryptGenRandom(NULL, header + 36, 12, BCRYPT_USE_SYSTEM_PREFERRED_RNG) < 0) return false;
    Key key;
    Bytes cipher;
    if (!key.Open() || !key.Transform(true, payload, payloadSize, header, entryName, cipher)) return false;
    output.assign(header, header + HeaderSize);
    output.insert(output.end(), cipher.begin(), cipher.end());
    return true;
}
// Decode accepts only the authenticated format. Legacy ZIP handling lives in RccZip.h.
inline bool Decode(const unsigned char* input, size_t size, const char* entryName, Bytes& output) {
    Wipe(output);
    if (size < HeaderSize || !HasMagic(input, size) || input[8] != 1 || input[9] != 0 ||
        input[10] > 1 || input[11] != 0 || std::memcmp(input + 12, gs_rcc_private::id, 8)) return false;
    unsigned long long plainSize = Get64(input + 20), packedSize = Get64(input + 28);
    if (plainSize > MaxPayload || packedSize != size - HeaderSize || packedSize > MaxPayload ||
        (!input[10] && plainSize != packedSize) || (input[10] && (!plainSize || packedSize >= plainSize))) return false;
    unsigned char header[HeaderSize];
    std::memcpy(header, input, HeaderSize);
    Key key;
    SecretBytes packed;
    if (!key.Open() || !key.Transform(false, input + HeaderSize, static_cast<size_t>(packedSize),
        header, entryName, packed)) return false;
    if (input[10]) {
        output.resize(static_cast<size_t>(plainSize));
        uLongf decodedSize = static_cast<uLongf>(plainSize);
        if (uncompress(output.data(), &decodedSize, packed.data(), static_cast<uLong>(packed.size())) != Z_OK ||
            decodedSize != plainSize) { Wipe(output); return false; }
    } else output.assign(packed.begin(), packed.end());
    return true;
}
}
