// Included by s_NetClient.cpp and the isolated network regression test.
// Keep the first frame in the queue until every byte has been accepted by TCP.
INT CNetClient::SendBuffer()
{
    // Yield to reads/heartbeats after a bounded amount of send work.
    for (int i = 0; i < 64; ++i)
    {
        const int result = SendBuffer2();
        if (result == 0) // Empty queue or WSAEWOULDBLOCK: wait for FD_WRITE/work.
            return NET_OK;
        if (result == NET_ERROR)
        {
            // SendBuffer2 has released the queue lock before closing.
            CloseConnect();
            return NET_ERROR;
        }
    }
    ::SetEvent(m_hEventWork);
    return NET_OK;
}

INT CNetClient::SendBuffer2()
{
    sc::CriticalSectionOwnerLock OwnerLock(m_CriticalSection);
    if (m_nSndBytes == 0)
        return 0;
    if (m_nSndBytes < static_cast<int>(sizeof(NET_MSG_GENERIC)))
    {
#ifdef GS_NETWORK_DIAGNOSTICS
        m_networkDiagnostics.Record(gsnetdiag::BadQueue,m_nClientNetState,0,m_nSndBytes);
#endif
        return NET_ERROR;
    }

    NET_MSG_GENERIC* nmg = reinterpret_cast<NET_MSG_GENERIC*>(m_pSndBuffer);
    const DWORD size = nmg->Size();
    if (size < sizeof(NET_MSG_GENERIC) || size > static_cast<DWORD>(m_nSndBytes)
        || m_nSndOffset < 0 || static_cast<DWORD>(m_nSndOffset) >= size)
    {
#ifdef GS_NETWORK_DIAGNOSTICS
        m_networkDiagnostics.Record(gsnetdiag::BadQueue,m_nClientNetState,0,m_nSndBytes);
#endif
        sc::writeLogWarn(sc::string::format("NETWORK_SEND_BAD_QUEUE state=%1% size=%2% queued=%3% offset=%4%",
            m_nClientNetState, size, m_nSndBytes, m_nSndOffset));
        return NET_ERROR;
    }

    const int sent = ::send(m_sClient, m_pSndBuffer + m_nSndOffset,
        static_cast<int>(size) - m_nSndOffset, 0);
    if (sent == SOCKET_ERROR)
    {
        const int error = ::WSAGetLastError();
        if (error == WSAEINTR)
        {
#ifdef GS_NETWORK_DIAGNOSTICS
            m_networkDiagnostics.Record(gsnetdiag::SendInterrupted,m_nClientNetState,error);
#endif
            ::SetEvent(m_hEventWork); // No FD_WRITE is guaranteed after interruption.
            return 0;
        }
        if (error == WSAEWOULDBLOCK)
        {
#ifdef GS_NETWORK_DIAGNOSTICS
            m_networkDiagnostics.Record(gsnetdiag::SendBlocked,m_nClientNetState,error,m_nSndBytes);
#endif
            return 0; // Do not spin or resend the accepted prefix.
        }
#ifdef GS_NETWORK_DIAGNOSTICS
        m_networkDiagnostics.Record(gsnetdiag::SendError,m_nClientNetState,error,m_nSndBytes);
#endif
        sc::writeLogWarn(sc::string::format("NETWORK_SEND_ERROR state=%1% error=%2% queued=%3% offset=%4%",
            m_nClientNetState, error, m_nSndBytes, m_nSndOffset));
        return NET_ERROR;
    }
    if (sent <= 0)
    {
#ifdef GS_NETWORK_DIAGNOSTICS
        m_networkDiagnostics.Record(gsnetdiag::SendNoProgress,m_nClientNetState);
#endif
        sc::writeLogWarn(sc::string::format("NETWORK_SEND_NO_PROGRESS state=%1%", m_nClientNetState));
        return NET_ERROR;
    }

#ifdef GS_NETWORK_DIAGNOSTICS
    m_networkDiagnostics.Record(gsnetdiag::SendProgress,m_nClientNetState,0,sent);
#endif
    m_nSndOffset += sent;
    if (m_nSndOffset == static_cast<int>(size))
    {
#ifdef GS_NETWORK_DIAGNOSTICS
        if(nmg->nType==NET_MSG_HEARTBEAT_CLIENT_ANS)
            m_networkDiagnostics.Record(gsnetdiag::HeartbeatSent,m_nClientNetState);
#endif
        Packet_Log_Write_Begin();
        Packet_Log_Write_End(nmg->Type());
        ::memmove(m_pSndBuffer, m_pSndBuffer + size, m_nSndBytes - size);
        m_nSndBytes -= static_cast<int>(size);
        m_nSndOffset = 0;
    }
    return NET_OK;
}
