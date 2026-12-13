int CNetClient::StopNetThread(bool wait)
{
    BT_SetTerminate();
    m_bThreadProc = FALSE;
    ::SetEvent(m_hEventKill);
    if (!wait)
        return NET_OK;
    if (!m_hThread)
        return NET_ERROR;

    // Recv/FD_CLOSE/send errors run on this very thread. Waiting for itself
    // deadlocks forever, stopping network progress and game shutdown.
    // Leave its handle for the owner to join/close after the thread exits.
    if (::GetThreadId(m_hThread) == ::GetCurrentThreadId())
        return NET_OK;

    const DWORD result = ::WaitForSingleObject(m_hThread, INFINITE);
    if (result != WAIT_OBJECT_0)
        return NET_ERROR;
    ::CloseHandle(m_hThread);
    m_hThread = NULL;
    return NET_OK;
}
