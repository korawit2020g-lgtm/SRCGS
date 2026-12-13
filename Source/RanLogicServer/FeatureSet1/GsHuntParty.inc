// Runs only for dedicated Hunt accounts named in the Agent's local roster.
namespace {
const DWORD GS_HUNT_PARTY_MAX_ROSTER = 16;

DWORD ReadHuntPartyId(const char* path, const char* key)
{
    char value[16] = {};
    const DWORD size = GetPrivateProfileStringA("HuntParty", key, "", value, sizeof(value), path);
    if (!size || size > 10)
        return 0;

    ULONGLONG id = 0;
    for (DWORD i = 0; i < size; ++i)
    {
        if (value[i] < '0' || value[i] > '9')
            return 0;
        id = id * 10 + (value[i] - '0');
    }
    return id <= 0x7FFFFFFFULL ? static_cast<DWORD>(id) : 0;
}

struct HuntPartyRoster
{
    std::map<DWORD, DWORD> characters; // ChaNum -> UserNum

    HuntPartyRoster()
    {
        char executable[MAX_PATH] = {};
        const DWORD length = GetModuleFileNameA(NULL, executable, MAX_PATH);
        if (!length || length >= MAX_PATH)
            return;
        std::string path(executable);
        const size_t slash = path.find_last_of("\\/");
        if (slash == std::string::npos)
            return;
        path.resize(slash + 1);
        path += "GSAIClone.ini";
        if (ReadHuntPartyId(path.c_str(), "Enabled") != 1)
            return;
        for (DWORD i = 1; i <= GS_HUNT_PARTY_MAX_ROSTER; ++i)
        {
            char characterKey[24] = {};
            char accountKey[24] = {};
            sprintf_s(characterKey, "Character%u", unsigned(i));
            sprintf_s(accountKey, "User%u", unsigned(i));
            const DWORD character = ReadHuntPartyId(path.c_str(), characterKey);
            const DWORD account = ReadHuntPartyId(path.c_str(), accountKey);
            if (character && account && !characters.emplace(character, account).second)
            {
                characters.clear();
                sc::writeLogError("[GS_AI_HUNT_PARTY] duplicate Character in GSAIClone.ini");
                return;
            }
        }
        sc::writeLogInfo(sc::string::format("[GS_AI_HUNT_PARTY] configured=%1%", characters.size()));
    }

    bool Contains(GLCharAG* target) const
    {
        const auto entry = characters.find(target->ChaDbNum());
        return entry != characters.end() && entry->second == target->UserDbNum()
            && target->m_dwUserLvl == USER_COMMON;
    }
};

bool HuntPartySameMap(GLCharAG* master, GLCharAG* target)
{
    return master && target && master != target && !master->m_bOffVend && !target->m_bOffVend
        && master->GetChannel() == target->GetChannel()
        && master->GetCurrentFieldServer() == target->GetCurrentFieldServer()
        && target->GetCurrentMap().isValid() && master->GetCurrentMap() == target->GetCurrentMap()
        && !master->IsCtfPlayer() && !target->IsCtfPlayer();
}
}

bool GLAgentServer::GsQueueHuntPartyInvite(GLCharAG* master, GLCharAG* target,
    const GLMSG::SNET_PARTY_LURE_TAR_WITH_CHARNAME& invite)
{
    static const HuntPartyRoster roster;
    if (!roster.Contains(target) || !HuntPartySameMap(master, target) || invite.partyID.isValidExpedition())
        return false;
    const DWORD id = target->GaeaId();
    if (m_gsHuntPartyInvites.find(id) != m_gsHuntPartyInvites.end())
        return true; // Keep the original invitation and its deadline.

    const ULONGLONG now = GetTickCount64();
    const DWORD delay = 5000 + (invite.dwHashKey % 25001);
    GsHuntPartyInvite pending = {};
    pending.master = master->GaeaId();
    pending.masterSlot = master->ClientSlot();
    pending.targetSlot = target->ClientSlot();
    pending.targetMap = target->GetCurrentMap();
    pending.party = invite.partyID;
    pending.option = invite.partyOption;
    pending.hash = invite.dwHashKey;
    pending.time = invite.dwTimeKey;
    pending.due = now + delay;
    pending.expires = now + 31000;
    m_gsHuntPartyInvites.emplace(id, pending);
    sc::writeLogInfo(sc::string::format("[GS_AI_HUNT_PARTY] event=queued cha=%1% delay_ms=%2%", target->ChaDbNum(), delay));
    return true;
}

void GLAgentServer::GsForgetHuntPartyInvites(DWORD gaea)
{
    for (auto it = m_gsHuntPartyInvites.begin(); it != m_gsHuntPartyInvites.end();)
    {
        if (it->first == gaea || it->second.master == gaea)
            it = m_gsHuntPartyInvites.erase(it);
        else
            ++it;
    }
}

void GLAgentServer::GsUpdateHuntPartyInvites()
{
    if (m_gsHuntPartyInvites.empty())
        return;
    const ULONGLONG now = GetTickCount64();
    for (auto it = m_gsHuntPartyInvites.begin(); it != m_gsHuntPartyInvites.end();)
    {
        const GsHuntPartyInvite& pending = it->second;
        GLCharAG* master = GetChar(pending.master);
        GLCharAG* target = GetChar(it->first);
        if (now > pending.expires || !HuntPartySameMap(master, target)
            || master->ClientSlot() != pending.masterSlot || target->ClientSlot() != pending.targetSlot
            || target->GetCurrentMap() != pending.targetMap || target->GetPartyID().isValidParty()
            || master->GetPartyID() != pending.party || master->m_sReqPartyOpt != pending.option)
        {
            it = m_gsHuntPartyInvites.erase(it);
            continue;
        }
        if (now < pending.due)
        {
            ++it;
            continue;
        }

        const DWORD targetId = it->first;
        const DWORD character = target->ChaDbNum();
        const DWORD slot = pending.targetSlot;
        GLMSG::SNET_PARTY_LURE_TAR_ANS answer(EMPARTY_LURE_OK, pending.party, pending.hash,
            pending.master, pending.time, pending.option);
        it = m_gsHuntPartyInvites.erase(it);
        const SMAPNODE* map = FindMapNode(target->GetCurrentMap().getGaeaMapID());
        if (!map || PRISONLIMIT.IsLimitStatus(map, target->m_dwUserLvl, PML_PARTY)
            || (!GLCONST_CHAR::bPARTY_2OTHERSCHOOL && master->GetSchool() != target->GetSchool()))
            continue;

        // Apply the same signed invite and native JoinParty checks as a player click.
        const BOOL joined = MsgPartyLureTarAns(&answer, slot, targetId);
        it = m_gsHuntPartyInvites.upper_bound(targetId);
        sc::writeLogInfo(sc::string::format("[GS_AI_HUNT_PARTY] event=answer cha=%1% accepted=%2%", character, joined));
    }
}
