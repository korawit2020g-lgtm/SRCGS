#include "../pch.h"
#include "../../RanLogic/Msg/GLContrlMsg.h"
#include "../Net/NetLogDefine.h"
#include "../FieldServer/GLGaeaServer.h"
#include "../Character/GLChar.h"
#include "../Client/NetFieldClientMan.h"
#include "./s_CFieldServer.h"
#include "../Util/SecurityAuditLog.h"

// ----------------------------------------------------------------------------
#include "../../SigmaCore/DebugInclude.h"
// ----------------------------------------------------------------------------

void CFieldServer::MsgChaExtraInfoHF(NET_MSG_GENERIC* nmg)
{
	GASSERT(GetServerType() == net::SERVER_FIELD);
	
	GLMSG::SNET_GET_CHA_EXTRA_INFO_FH_FB *msg = (GLMSG::SNET_GET_CHA_EXTRA_INFO_FH_FB *)nmg;
	
	GLChar* pChar = m_pGaeaServer->GetCharByDbNum(msg->dwChaNum);

	if (pChar)
	{
		pChar->MsgChaExtraInfoHF(msg);
	}
	else
	{
		sc::writeLogError(sc::string::format("CFieldServer::MsgChaExtraInfoHF() - The character(%1%) does not exist.", msg->dwChaNum));
	}
}

void CFieldServer::LogAttendanceDS(DWORD ClientSlot, NET_MSG_GENERIC* pMsg)
{
    if (ClientSlot != DBACTION_CLIENT_ID &&
        ClientSlot < (DWORD)m_pClientManager->GetMaxClient() &&
        m_pClientManager->IsClientSlot(ClientSlot))
    {
        const TCHAR* szUserId = m_pClientManager->GetUserID(ClientSlot);
        SecurityAudit::LogNetworkSecurity(sc::string::format(
            "event=SPOOFED_LOG_ATTENDANCE_DS server=Field slot=%1% ip=%2% user=%3% userDbNum=%4% chaDbNum=%5% msgType=%6% size=%7% action=disconnect",
            ClientSlot,
            m_pClientManager->GetClientIP(ClientSlot),
            szUserId ? szUserId : "",
            m_pClientManager->UserDbNum(ClientSlot),
            m_pClientManager->ChaDbNum(ClientSlot),
            pMsg ? pMsg->nType : 0,
            pMsg ? pMsg->Size() : 0));
        CloseClient(ClientSlot, net::KICKOUT_ILLEGAL_MSG);
        return;
    }
    if (!pMsg || pMsg->Size() < sizeof(NET_MSG_PACK))
        return;
    NET_MSG_PACK* pPacket = (NET_MSG_PACK*) pMsg;
    NET_LOG_ATTENDANCE DataDS;
    if (!msgpack::BufferToObject(pPacket->DataBuffer(), pPacket->DataSize(), DataDS))
    {
        sc::writeLogDebug("ERROR CAgentServer::MsgLogAttendanceDS");
        return;
    }

    msgpack::sbuffer BufferAH;
    msgpack::pack(BufferAH, DataDS);

    SendCache(NET_LOG_ATTENDANCE_SH, BufferAH);
}

void CFieldServer::LogAttendanceTaskDS(DWORD ClientSlot, NET_MSG_GENERIC* pMsg)
{
    if (ClientSlot != DBACTION_CLIENT_ID &&
        ClientSlot < (DWORD)m_pClientManager->GetMaxClient() &&
        m_pClientManager->IsClientSlot(ClientSlot))
    {
        const TCHAR* szUserId = m_pClientManager->GetUserID(ClientSlot);
        SecurityAudit::LogNetworkSecurity(sc::string::format(
            "event=SPOOFED_LOG_ATTENDANCE_TASK_DS server=Field slot=%1% ip=%2% user=%3% userDbNum=%4% chaDbNum=%5% msgType=%6% size=%7% action=disconnect",
            ClientSlot,
            m_pClientManager->GetClientIP(ClientSlot),
            szUserId ? szUserId : "",
            m_pClientManager->UserDbNum(ClientSlot),
            m_pClientManager->ChaDbNum(ClientSlot),
            pMsg ? pMsg->nType : 0,
            pMsg ? pMsg->Size() : 0));
        CloseClient(ClientSlot, net::KICKOUT_ILLEGAL_MSG);
        return;
    }
    if (!pMsg || pMsg->Size() < sizeof(NET_MSG_PACK))
        return;
    NET_MSG_PACK* pPacket = (NET_MSG_PACK*) pMsg;
    NET_LOG_ATTENDANCE_TASK DataDS;
    if (!msgpack::BufferToObject(pPacket->DataBuffer(), pPacket->DataSize(), DataDS))
    {
        sc::writeLogDebug("ERROR CAgentServer::MsgLogAttendanceDS");
        return;
    }

    msgpack::sbuffer BufferAH;
    msgpack::pack(BufferAH, DataDS);

    SendCache(NET_LOG_ATTENDANCE_TASK_SH, BufferAH);
}