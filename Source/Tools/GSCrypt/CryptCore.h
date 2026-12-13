#pragma once
#define NOMINMAX
#include <afxwin.h>
#include <filesystem>
#include <functional>
#include <vector>
#include <string>
#include <stdexcept>
#include <algorithm>
#include <set>
#include "../../SigmaCore/Compress/RccZip.h"
#include "../../SigmaCore/File/ByteCrypt.h"
#include "../../SigmaCore/Encrypt/Rijndael.h"
#include "../../SigmaCore/Xml/XMLEncrypt.h"
#include "../../SigmaCore/Xml/2.5.2/tinyxml.h"
#include "../../EngineLib/DxTools/PrivateResource.h"
#include "../../EngineLib/DxTools/EncryptDataDef.h"

namespace gscrypt {
namespace fs = std::filesystem;
using Bytes = gs_rcc::Bytes;
using Log = std::function<void(const std::wstring&)>;
enum class Kind { RCC, Text, Stream, Ran2, XML, Texture, XFile, Animation, Effect };
struct Options { Kind kind = Kind::RCC; int byteType = EMBYTECRYPT_OLD; unsigned bypass = 0; bool inplace = false; };
struct Result { size_t succeeded = 0, skipped = 0, failed = 0; };
std::string Utf8(const std::wstring& value);
std::wstring Wide(const std::string& value);
Bytes Read(const fs::path& file);
void WriteNew(const fs::path& file, const Bytes& bytes);
Bytes Transform(const Bytes& input, const std::string& entry, const Options& options, bool encrypt);
bool Matches(const fs::path& file, Kind kind, bool encrypt);
Result Folder(const fs::path& input, const fs::path& output, const Options& options, bool encrypt, Log log);
void File(const fs::path& input, const fs::path& output, const Options& options, bool encrypt);
Result CopyFolder(const fs::path& input, const fs::path& output, Log log);
void Pack(const fs::path& input, const fs::path& output, Log log);
void Verify(const fs::path& input, const fs::path& archive);
int SelfTest(const fs::path& realData, const fs::path& sandbox);
}
