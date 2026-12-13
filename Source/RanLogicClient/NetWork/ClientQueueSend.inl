// Shared with native boundary tests. Never trust debug-only assertions for a
// release-mode queue write, and never add signed lengths before checking them.
int CNetClient::SendNormal(CHAR* buff, INT nSize)
{
    if (!buff || nSize < static_cast<int>(sizeof(NET_MSG_GENERIC)) ||
        nSize > NET_DATA_CLIENT_MSG_BUFSIZE)
    {
        m_networkDiagnostics.Record(gsnetdiag::BadQueue,m_nClientNetState,0,nSize);
        return NET_ERROR;
    }
    if (!IsOnline())
    {
        m_networkDiagnostics.Record(gsnetdiag::QueueOffline,m_nClientNetState,0,nSize);
        return 0;
    }
    {
        sc::CriticalSectionOwnerLock OwnerLock(m_CriticalSection);
        if (!m_pSndBuffer || m_nSndBytes < 0 ||
            m_nSndBytes > NET_DATA_CLIENT_MSG_BUFSIZE)
        {
            m_networkDiagnostics.Record(gsnetdiag::BadQueue,m_nClientNetState,0,m_nSndBytes);
            return NET_ERROR;
        }
        if (nSize > NET_DATA_CLIENT_MSG_BUFSIZE - m_nSndBytes)
        {
            m_networkDiagnostics.Record(gsnetdiag::QueueFull,m_nClientNetState,0,m_nSndBytes);
            return NET_ERROR;
        }
        ::memcpy(m_pSndBuffer+m_nSndBytes,buff,nSize);
        m_nSndBytes += nSize;
        if (reinterpret_cast<const NET_MSG_GENERIC*>(buff)->nType==NET_MSG_HEARTBEAT_CLIENT_ANS)
            m_networkDiagnostics.Record(gsnetdiag::HeartbeatQueued,m_nClientNetState);
    }
    ::SetEvent(m_hEventWork);
    return 0;
}

int CNetClient::Send(CHAR* buff)
{
    if (!buff)
        return NET_ERROR;
    const DWORD size = reinterpret_cast<const NET_MSG_GENERIC*>(buff)->Size();
    if (size < sizeof(NET_MSG_GENERIC) || size > NET_DATA_CLIENT_MSG_BUFSIZE)
        return NET_ERROR;
    return Send(buff,static_cast<int>(size));
}

int CNetClient::Send(CHAR* buff, INT nSize)
{
    return SendNormal(buff,nSize);
}
