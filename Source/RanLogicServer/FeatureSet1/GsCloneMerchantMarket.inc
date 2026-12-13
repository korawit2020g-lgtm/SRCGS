#include "GsCloneMerchantTitle.h"
#include <set>

namespace {
constexpr unsigned MerchantRosterLimit = 16;
constexpr wchar_t MerchantSection[] = L"Merchant";

DWORD ReadMerchantId(const wchar_t* path, const wchar_t* key)
{
    wchar_t text[16] = {};
    const DWORD length = GetPrivateProfileStringW(MerchantSection, key, L"", text, _countof(text), path);
    if (!length || length > 10)
        return 0;
    ULONGLONG value = 0;
    for (DWORD i = 0; i < length; ++i) {
        if (text[i] < L'0' || text[i] > L'9')
            return 0;
        value = value * 10 + (text[i] - L'0');
    }
    return value <= 0x7FFFFFFFULL ? static_cast<DWORD>(value) : 0;
}

bool IsMerchantUnicodeIni(const wchar_t* path)
{
    HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    BYTE bom[2] = {};
    DWORD bytes = 0;
    const BOOL read = ReadFile(file, bom, sizeof(bom), &bytes, NULL);
    CloseHandle(file);
    return read && bytes == sizeof(bom) && bom[0] == 0xFF && bom[1] == 0xFE;
}

std::string ReadMerchantTitle(const wchar_t* path, const wchar_t* key)
{
    using namespace gsclone::merchant;
    wchar_t text[MaxTitleBytes + 2] = {};
    const DWORD length = GetPrivateProfileStringW(MerchantSection, key, L"", text, _countof(text), path);
    if (!length || length > MaxTitleBytes)
        return {};
    char utf8[MaxTitleBytes * 4] = {};
    const int bytes = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text, static_cast<int>(length),
        utf8, _countof(utf8), NULL, NULL);
    std::string title;
    if (bytes > 0)
        FromUtf8(std::string(utf8, bytes), title);
    return title;
}

struct MerchantProfile
{
    DWORD user;
    std::string title;
};

class MerchantRoster
{
    std::map<DWORD, MerchantProfile> m_profiles;
public:
    MerchantRoster()
    {
        wchar_t executable[MAX_PATH] = {};
        const DWORD length = GetModuleFileNameW(NULL, executable, _countof(executable));
        if (!length || length >= _countof(executable))
            return;
        std::wstring path(executable, length);
        const auto slash = path.find_last_of(L"\\/");
        if (slash == std::wstring::npos)
            return;
        path.resize(slash + 1);
        path += L"GSAIClone.ini";
        if (!IsMerchantUnicodeIni(path.c_str()) || ReadMerchantId(path.c_str(), L"Enabled") != 1)
            return;

        for (unsigned i = 1; i <= MerchantRosterLimit; ++i) {
            wchar_t characterKey[24] = {}, userKey[24] = {}, titleKey[24] = {};
            swprintf_s(characterKey, L"Character%u", i);
            swprintf_s(userKey, L"User%u", i);
            swprintf_s(titleKey, L"Title%u", i);
            const DWORD character = ReadMerchantId(path.c_str(), characterKey);
            const DWORD user = ReadMerchantId(path.c_str(), userKey);
            if (!character || !user)
                continue;
            MerchantProfile profile{user, ReadMerchantTitle(path.c_str(), titleKey)};
            if (!m_profiles.emplace(character, std::move(profile)).second) {
                m_profiles.clear();
                sc::writeLogError("[GS_AI_MERCHANT] duplicate Character in GSAIClone.ini");
                return;
            }
        }
    }

    const MerchantProfile* Find(GLChar& seller) const
    {
        if (seller.IsGsFake() || seller.UserLevel() != USER_COMMON || seller.ClientSlot() == GAEAID_NULL)
            return nullptr;
        const auto profile = m_profiles.find(seller.CharDbNum());
        return profile != m_profiles.end() && profile->second.user == seller.GetUserID() ? &profile->second : nullptr;
    }
};

const MerchantProfile* FindMerchantProfile(GLChar& seller)
{
    static const MerchantRoster roster;
    return roster.Find(seller);
}

bool ResolveMerchantTitle(GLGaeaServer& server, GLChar& seller, const MerchantProfile& profile,
    const std::string& firstItemName, std::string& title)
{
    using namespace gsclone::merchant;
    // The Field handles market-open packets in order. Native shop state
    // supplies occupancy, so close, logout and offline vending need no second registry.
    std::set<std::string> occupiedTitles;
    for (const GLCHARNODE* node = server.GetCharList().m_pHead; node; node = node->pNext) {
        GLChar* other = node->Data;
        std::string key;
        if (other && other != &seller && other->GetPrivateMarket() && other->IsPrivateMarketOpen()
            && TitleKey(other->GetPrivateMarektTitle(), key))
            occupiedTitles.insert(std::move(key));
    }
    TitleRegistry registry;
    return registry.Reserve(seller.CharDbNum(), profile.title, firstItemName,
        [&occupiedTitles](std::uint32_t, const std::string& key) { return occupiedTitles.count(key) != 0; },
        title) == ReserveResult::Reserved;
}
}
