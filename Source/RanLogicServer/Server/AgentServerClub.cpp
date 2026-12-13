#include "pch.h"

#include "../../RanLogic/Msg/JsonMsgDefine.h"
#include "../../RanLogic/Msg/GLContrlClubMsg.h"
#include "../../RanLogic/Msg/ClubMsg.h"

#include "../Client/NetAgentClientMan.h"
#include "../Club/GLClubAgent.h"
#include "../Club/GLClubManAgent.h"
#include "../Character/GLCharAG.h"
#include "AgentServer.h"


#include "../../SigmaCore/DebugInclude.h"

namespace
{
    const DWORD CLUB_APPLICATION_TIMEOUT_MS = 30 * 60 * 1000;

    struct CLUB_APPLICATION
    {
        DWORD ClubDbNum;
        DWORD ClientSlot;
        DWORD ChaDbNum;
        std::string ChaName;
        EMCHARCLASS ChaClass;
        DWORD CreatedTick;
		bool InLobby;

        CLUB_APPLICATION()
            : ClubDbNum(CLUB_NULL)
            , ClientSlot(0)
            , ChaDbNum(0)
            , ChaClass(static_cast<EMCHARCLASS>(0))
            , CreatedTick(0)
			, InLobby(true)
        {
        }
    };

    typedef std::map<DWORD, CLUB_APPLICATION> CLUB_APPLICATIONS;
    CLUB_APPLICATIONS g_ClubApplications;

    void RemoveExpiredClubApplications(DWORD now)
    {
        for (CLUB_APPLICATIONS::iterator it = g_ClubApplications.begin();
             it != g_ClubApplications.end(); )
        {
            if ((now - it->second.CreatedTick) > CLUB_APPLICATION_TIMEOUT_MS)
                g_ClubApplications.erase(it++);
            else
                ++it;
        }
    }
}

void CAgentServer::MsgCreateClub(DWORD dwClient, DWORD dwGaeaID, NET_MSG_GENERIC* nmg)
{
    GLMSG::SNET_CLUB_NEW_2AGT* pPacket = (GLMSG::SNET_CLUB_NEW_2AGT*) nmg;
    wb::EM_COUNTRY UserCountry = m_pClientManager->GetCountry(dwClient);
    DWORD GaeaID = m_pClientManager->GetGaeaID(dwClient);
    m_pGLAgentServer->MsgClubNew2Agt(dwClient, pPacket->dwChaNum, UserCountry, pPacket->szClubName, std::string(""), false);
}

void CAgentServer::MsgClubLogCA(DWORD dwClient, DWORD dwGaeaID, NET_MSG_GENERIC* nmg)
{
    // NET_MSG_CLUB_LOG_CA
    NET_MSG_PACK* pPacket = (NET_MSG_PACK*) nmg;
    NET_CLUB_LOG_CA RecvData;
    if (!msgpack::BufferToObject(pPacket->DataBuffer(), pPacket->DataSize(), RecvData))
        return;

    GLCharAG* pChar = m_pGLAgentServer->GetChar(dwGaeaID);
    if (!pChar)
        return;

    if (pChar->GetClubDbNum() == CLUB_NULL)
        return;

    NET_CLUB_LOG_AH SendData;
    SendData.m_LogType   = RecvData.m_LogType;
    SendData.m_Page      = RecvData.m_Page;
    SendData.m_PageSize  = RecvData.m_PageSize;
    SendData.m_ClubDbNum = pChar->GetClubDbNum();
    SendData.m_ChaDbNum  = pChar->ChaDbNum();

    msgpack::sbuffer SendBuffer;
    msgpack::pack(SendBuffer, SendData);    
    SendCache(NET_MSG_CLUB_LOG_AH, SendBuffer);
}

void CAgentServer::MsgClubLogHA(DWORD ClientSlot, DWORD GaeaID, NET_MSG_GENERIC* nmg)
{
    NET_MSG_PACK* pPacket = (NET_MSG_PACK*) nmg;    
    NET_CLUB_LOG_HA RecvData;
    if (!msgpack::BufferToObject(pPacket->DataBuffer(), pPacket->DataSize(), RecvData))
        return;

    GLCharAG* pChar = m_pGLAgentServer->GetCharByDbNum(RecvData.m_ChaDbNum);
    if (!pChar)
        return;

    // Send to client
    club::LOG_DATA SendData(RecvData.m_Log);
    msgpack::sbuffer SendBuffer;
    msgpack::pack(SendBuffer, SendData);    
    SendClient(pChar->ClientSlot(), NET_MSG_CLUB_LOG_AC, SendBuffer);
}

void CAgentServer::MsgClubLogHA_End(DWORD ClientSlot, DWORD GaeaID, NET_MSG_GENERIC* nmg)
{
    NET_MSG_PACK* pPacket = (NET_MSG_PACK*) nmg;    
    NET_CLUB_LOG_HA_END RecvData;
    if (!msgpack::BufferToObject(pPacket->DataBuffer(), pPacket->DataSize(), RecvData))
        return;
    
    GLCharAG* pChar = m_pGLAgentServer->GetCharByDbNum(RecvData.m_ChaDbNum);
    if (!pChar)
        return;

    NET_CLUB_LOG_AC_END SendData;
    SendData.m_ResultSize = RecvData.m_ResultSize;

    msgpack::sbuffer SendBuffer;
    msgpack::pack(SendBuffer, SendData);

    SendClient(pChar->ClientSlot(), NET_MSG_CLUB_LOG_AC_END, SendBuffer);
}

void CAgentServer::MsgClubMemberGradeChangeCA(DWORD ClientSlot, DWORD GaeaID, NET_MSG_GENERIC* pMsg)
{
    GLCharAG* pChar = m_pGLAgentServer->GetChar(GaeaID);
    if (!pChar)
        return;

    NET_MSG_PACK* pPacket = (NET_MSG_PACK*) pMsg;
    NET_CLUB_MEMBER_GRADE_CHANGE_CA RecvData;
    if (msgpack::BufferToObject(pPacket->DataBuffer(), pPacket->DataSize(), RecvData))    
        m_pGLAgentServer->ClubMemberGradeChange(pChar, RecvData.m_MemberDbNum, RecvData.m_Index);
}

void CAgentServer::MsgClubMemberCdCertifyCA(DWORD ClientSlot, DWORD GaeaID, const json_spirit::mObject& Obj)
{
    GLCharAG* pChar = m_pGLAgentServer->GetChar(GaeaID);
    if (!pChar)
        return;

    DWORD MemberDbNum = 0;
    sc::Json::find_value(Obj, "C", MemberDbNum);
    bool bCd = false;
    sc::Json::find_value(Obj, "D", bCd);

    m_pGLAgentServer->ClubCdCertifyChange(pChar, MemberDbNum, bCd);
}

void CAgentServer::MsgClubMemberLobbyCA(DWORD dwClient, DWORD dwGaeaID, NET_MSG_GENERIC* nmg)
{
    GLMSG::NET_CLUB_MENBER_LOBBY_CA* pPacket = (GLMSG::NET_CLUB_MENBER_LOBBY_CA*) nmg;
    if (!m_pGLAgentServer || pPacket->m_Guid != msg_guid::GUID1)
        return;        

    if (dwGaeaID != GAEAID_NULL)
        return;

    std::tr1::shared_ptr<GLClubAgent> spClub = m_pGLAgentServer->GetClub(pPacket->m_ClubDbNum);
    GLCharAG* pMaster = spClub ? m_pGLAgentServer->GetCharByDbNum(spClub->MasterCharDbNum()) : NULL;
    if (!spClub || !pMaster)
    {
        GLMSG::NET_CLUB_MEMBER_REQ_FB_AC msg(true);
        msg.SetTarChaName(pPacket->m_ChaName);
        msg.emFB = EMCLUB_MEMBER_REQ_FB_NONEXISTENT;
        SendClient(dwClient, &msg);
        return;
    }

    const DWORD now = ::GetTickCount();
    RemoveExpiredClubApplications(now);

    CLUB_APPLICATION application;
    application.ClubDbNum = pPacket->m_ClubDbNum;
    application.ClientSlot = dwClient;
    application.ChaDbNum = pPacket->m_ChaDbNum;
    application.ChaName = pPacket->m_ChaName;
    application.ChaClass = pPacket->m_ChaClass;
    application.CreatedTick = now;
	application.InLobby = true;
    g_ClubApplications[pPacket->m_ChaDbNum] = application;

    GLMSG::SNET_GS_CLUB_APPLY_ASK_AC ask;
    ask.m_ApplicantChaDbNum = pPacket->m_ChaDbNum;
    StringCchCopyA(ask.m_ApplicantName, CHAR_SZNAME, pPacket->m_ChaName);
    StringCchCopyA(ask.m_ClubName, CHAR_SZNAME, spClub->Name());
    SendClient(pMaster->ClientSlot(), &ask);

    sc::writeLogInfo(sc::string::format(
        "[GS_CLUB_APPLY] applicant=%1% cha=%2% club=%3% master=%4%",
        application.ChaName, application.ChaDbNum, application.ClubDbNum,
        spClub->MasterCharDbNum()));
}

void CAgentServer::MsgClubApplyAnsCA(DWORD dwClient, DWORD dwGaeaID, NET_MSG_GENERIC* nmg)
{
    if (!m_pGLAgentServer || dwGaeaID == GAEAID_NULL)
        return;

    GLMSG::SNET_GS_CLUB_APPLY_ANS_CA* pPacket =
        static_cast<GLMSG::SNET_GS_CLUB_APPLY_ANS_CA*>(nmg);

    const DWORD now = ::GetTickCount();
    RemoveExpiredClubApplications(now);

    CLUB_APPLICATIONS::iterator found = g_ClubApplications.find(pPacket->m_ApplicantChaDbNum);
    if (found == g_ClubApplications.end())
        return;

    GLCharAG* pMaster = m_pGLAgentServer->GetChar(dwGaeaID);
    std::tr1::shared_ptr<GLClubAgent> spClub = m_pGLAgentServer->GetClub(found->second.ClubDbNum);
    if (!pMaster || !spClub || !spClub->IsMaster(pMaster->ChaDbNum()))
    {
        sc::writeLogWarn(sc::string::format(
            "[GS_CLUB_APPLY] unauthorized answer gaea=%1% applicant=%2%",
            dwGaeaID, pPacket->m_ApplicantChaDbNum));
        return;
    }

    CLUB_APPLICATION application = found->second;
    g_ClubApplications.erase(found);

    if (!pPacket->m_Accept)
    {
        GLMSG::NET_CLUB_MEMBER_REQ_FB_AC msg(true);
        msg.SetTarChaName(spClub->Name());
        msg.emFB = EMCLUB_MEMBER_REQ_FB_REFUSE;
        SendClient(application.ClientSlot, &msg);
		GLMSG::SNET_GS_CLUB_APPLY_STATUS_AC status(false, "Guild application was rejected.");
		SendClient(application.ClientSlot, &status);
        return;
    }

	bool added = false;
	if (application.InLobby)
	{
		added = m_pGLAgentServer->MsgClubMemberAddLobby(
			application.ClubDbNum,
			application.ClientSlot,
			application.ChaDbNum,
			application.ChaName,
			application.ChaClass);
	}
	else
	{
		GLCharAG* pApplicant = m_pGLAgentServer->GetCharByDbNum(application.ChaDbNum);
		if (pApplicant && pApplicant->GetClubDbNum() == CLUB_NULL)
		{
			added = m_pGLAgentServer->MsgClubMemberAddInGame(application.ClubDbNum, pApplicant);
		}
	}

	GLMSG::SNET_GS_CLUB_APPLY_STATUS_AC status(
		added,
		added ? "Guild application accepted." : "Could not add the applicant.");
	SendClient(application.ClientSlot, &status);
}

void CAgentServer::MsgClubSearchReqCA(DWORD dwClient, DWORD dwGaeaID, NET_MSG_GENERIC* nmg)
{
	if (!m_pGLAgentServer || dwGaeaID == GAEAID_NULL)
		return;

	GLCharAG* pChar = m_pGLAgentServer->GetChar(dwGaeaID);
	if (!pChar || pChar->GetClubDbNum() != CLUB_NULL)
		return;

	GLMSG::SNET_GS_CLUB_SEARCH_REQ_CA* pPacket =
		static_cast<GLMSG::SNET_GS_CLUB_SEARCH_REQ_CA*>(nmg);
	std::string query = pPacket->m_Query;
	std::transform(query.begin(), query.end(), query.begin(), ::tolower);

	GLMSG::SNET_GS_CLUB_SEARCH_RESULT_AC result;
	GLClubManAgent* pClubMan = m_pGLAgentServer->GetClubMan();
	if (pClubMan)
	{
		const CLUB_AGENT& clubs = pClubMan->GetClubs();
		for (CLUB_AGENT::const_iterator it = clubs.begin();
			 it != clubs.end() && result.m_Count < GLMSG::GS_CLUB_BROWSER_MAX; ++it)
		{
			std::tr1::shared_ptr<GLClubAgent> club = it->second;
			if (!club || !club->IsValid())
				continue;

			std::string clubName = club->Name();
			std::string masterName = club->GetMasterName();
			std::string clubNameLower = clubName;
			std::string masterNameLower = masterName;
			std::transform(clubNameLower.begin(), clubNameLower.end(), clubNameLower.begin(), ::tolower);
			std::transform(masterNameLower.begin(), masterNameLower.end(), masterNameLower.begin(), ::tolower);
			if (!query.empty() && clubNameLower.find(query) == std::string::npos &&
				masterNameLower.find(query) == std::string::npos)
				continue;

			GLMSG::SGS_CLUB_SEARCH_ENTRY& entry = result.m_Entry[result.m_Count++];
			entry.m_ClubDbNum = club->DbNum();
			entry.m_MemberCount = club->GetMemberNum();
			StringCchCopyA(entry.m_ClubName, CHAR_SZNAME, clubName.c_str());
			StringCchCopyA(entry.m_MasterName, CHAR_SZNAME, masterName.c_str());
		}
	}
	SendClient(dwClient, &result);
}

void CAgentServer::MsgClubApplyReqCA(DWORD dwClient, DWORD dwGaeaID, NET_MSG_GENERIC* nmg)
{
	if (!m_pGLAgentServer || dwGaeaID == GAEAID_NULL)
		return;

	GLCharAG* pChar = m_pGLAgentServer->GetChar(dwGaeaID);
	GLMSG::SNET_GS_CLUB_APPLY_REQ_CA* pPacket =
		static_cast<GLMSG::SNET_GS_CLUB_APPLY_REQ_CA*>(nmg);
	std::tr1::shared_ptr<GLClubAgent> spClub = m_pGLAgentServer->GetClub(pPacket->m_ClubDbNum);
	if (!pChar || pChar->GetClubDbNum() != CLUB_NULL || !spClub)
	{
		GLMSG::SNET_GS_CLUB_APPLY_STATUS_AC status(false, "Unable to submit guild application.");
		SendClient(dwClient, &status);
		return;
	}

	const DWORD now = ::GetTickCount();
	RemoveExpiredClubApplications(now);
	CLUB_APPLICATIONS::iterator old = g_ClubApplications.find(pChar->ChaDbNum());
	if (old != g_ClubApplications.end())
	{
		GLMSG::SNET_GS_CLUB_APPLY_STATUS_AC status(false, "You already have a pending guild application.");
		SendClient(dwClient, &status);
		return;
	}

	CLUB_APPLICATION application;
	application.ClubDbNum = spClub->DbNum();
	application.ClientSlot = dwClient;
	application.ChaDbNum = pChar->ChaDbNum();
	application.ChaName = pChar->GetChaName();
	application.ChaClass = pChar->m_emClass;
	application.CreatedTick = now;
	application.InLobby = false;
	g_ClubApplications[application.ChaDbNum] = application;

	GLCharAG* pMaster = m_pGLAgentServer->GetCharByDbNum(spClub->MasterCharDbNum());
	if (pMaster)
	{
		GLMSG::SNET_GS_CLUB_APPLY_ASK_AC ask;
		ask.m_ApplicantChaDbNum = application.ChaDbNum;
		StringCchCopyA(ask.m_ApplicantName, CHAR_SZNAME, application.ChaName.c_str());
		StringCchCopyA(ask.m_ClubName, CHAR_SZNAME, spClub->Name());
		SendClient(pMaster->ClientSlot(), &ask);
	}

	GLMSG::SNET_GS_CLUB_APPLY_STATUS_AC status(
		true,
		pMaster ? "Application sent to the guild master." : "Application queued for the guild master.");
	SendClient(dwClient, &status);
	sc::writeLogInfo(sc::string::format(
		"[GS_CLUB_BROWSER] apply applicant=%1% cha=%2% club=%3% master_online=%4%",
		application.ChaName, application.ChaDbNum, application.ClubDbNum, pMaster ? 1 : 0));
}

void CAgentServer::MsgClubApplyListReqCA(DWORD dwClient, DWORD dwGaeaID, NET_MSG_GENERIC* nmg)
{
	if (!m_pGLAgentServer || dwGaeaID == GAEAID_NULL)
		return;

	GLCharAG* pMaster = m_pGLAgentServer->GetChar(dwGaeaID);
	std::tr1::shared_ptr<GLClubAgent> spClub =
		pMaster ? m_pGLAgentServer->GetClub(pMaster->GetClubDbNum()) : std::tr1::shared_ptr<GLClubAgent>();
	if (!pMaster || !spClub || !spClub->IsMaster(pMaster->ChaDbNum()))
		return;

	RemoveExpiredClubApplications(::GetTickCount());
	GLMSG::SNET_GS_CLUB_APPLY_LIST_AC result;
	for (CLUB_APPLICATIONS::const_iterator it = g_ClubApplications.begin();
		 it != g_ClubApplications.end() && result.m_Count < GLMSG::GS_CLUB_BROWSER_MAX; ++it)
	{
		if (it->second.ClubDbNum != spClub->DbNum())
			continue;
		GLMSG::SGS_CLUB_APPLY_ENTRY& entry = result.m_Entry[result.m_Count++];
		entry.m_ApplicantChaDbNum = it->second.ChaDbNum;
		StringCchCopyA(entry.m_ApplicantName, CHAR_SZNAME, it->second.ChaName.c_str());
	}
	SendClient(dwClient, &result);
}

void CAgentServer::MsgClubNewLobbyCA(DWORD dwClient, DWORD dwGaeaID, NET_MSG_GENERIC* nmg)
{
    GLMSG::NET_CLUB_NEW_LOBBY_CA* pPacket = (GLMSG::NET_CLUB_NEW_LOBBY_CA*) nmg;
    if (pPacket->m_Guid != msg_guid::GUID2)
        return;

    if (dwGaeaID != GAEAID_NULL)
        return;
    
    m_pGLAgentServer->MsgClubNew2Agt(
        dwClient,
        pPacket->m_ChaDbNum,
        m_pClientManager->GetCountry(dwClient),
        pPacket->m_ClubName,
        std::string(pPacket->m_ChaName),
        true);
}

void CAgentServer::MsgClubGradeNameChangeCA(DWORD ClientSlot, DWORD GaeaID, NET_MSG_GENERIC* pMsg)
{
    GLCharAG* pChar = m_pGLAgentServer->GetChar(GaeaID);
    if (!pChar)
        return;

    NET_MSG_PACK* pPacket = (NET_MSG_PACK*) pMsg;
    NET_CLUB_GRADE_NAME_CHANGE_CA RecvData;
    if (msgpack::BufferToObject(pPacket->DataBuffer(), pPacket->DataSize(), RecvData))    
        m_pGLAgentServer->ClubGradeNameChange(pChar, RecvData.m_Index, RecvData.m_GradeName);
}
