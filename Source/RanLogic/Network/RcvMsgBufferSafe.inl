// Adapted from UF's native framing checks, using GS Size()/Type() and limits.
// No UFSafe dependency and no changes to GS wire structures or message IDs.
int CRcvMsgBuffer::addRcvMsg(void* pMsg, int nSize)
{
    sc::CriticalSectionOwnerLock lock(m_CriticalSection);
    if (m_nFrameError)
        return CSendMsgBuffer::BUFFER_ERROR;
    if (!pMsg || nSize <= 0 || nSize > NET_DATA_BUFSIZE)
    {
        failFrame(6);
        return CSendMsgBuffer::BUFFER_ERROR;
    }
    if (m_nRcvSize < 0 || m_nRcvSize > NET_DATA_CLIENT_MSG_BUFSIZE ||
        nSize > NET_DATA_CLIENT_MSG_BUFSIZE - m_nRcvSize)
    {
        failFrame(5);
        return CSendMsgBuffer::BUFFER_ERROR;
    }
    ::CopyMemory(m_pRcvBuffer + m_nRcvSize, pMsg, nSize);
    m_nRcvSize += nSize;
    return m_nRcvSize;
}

void* CRcvMsgBuffer::failFrame(int reason, unsigned long size, unsigned long type)
{
    if (!m_nFrameError)
    {
        m_nFrameError = reason;
        m_nErrorSize = size;
        m_nErrorType = type;
    }
    m_nRcvSize = 0;
    return NULL;
}

void* CRcvMsgBuffer::getMsg()
{
    sc::CriticalSectionOwnerLock lock(m_CriticalSection);
    if (m_nFrameError || m_nRcvSize < (int)sizeof(NET_MSG_GENERIC))
        return NULL;
    NET_MSG_GENERIC* msg = (NET_MSG_GENERIC*)m_pRcvBuffer;
    const unsigned long size = msg->Size();
    const unsigned long type = msg->Type();
    // Validate the claim BEFORE waiting for the body; avoid signed casts first.
    if (size < sizeof(NET_MSG_GENERIC) || size > NET_DATA_BUFSIZE)
        return failFrame(1, size, type);
    if (type == NET_MSG_COMPRESS && size <= sizeof(NET_COMPRESS))
        return failFrame(2, size, type);
    if (m_nRcvSize < (int)size)
        return NULL;
    if (type == NET_MSG_COMPRESS)
    {
        const int frameSize = (int)size;
        const int tailSize = m_nRcvSize - frameSize;
        // Validate bool's wire byte before accessing it as a C++ bool.
        const unsigned char flag = m_pRcvBuffer[sizeof(NET_MSG_GENERIC)];
        if (flag > 1)
            return failFrame(2, size, type);
        int outputSize = frameSize - (int)sizeof(NET_COMPRESS);
        if (flag)
        {
            outputSize = NET_DATA_BUFSIZE;
            const int result = sc::CMinLzo::GetInstance().lzoDeCompress(
                m_pRcvBuffer + sizeof(NET_COMPRESS),
                frameSize - (int)sizeof(NET_COMPRESS),
                m_pDecompressBuffer, outputSize);
            if (result != sc::CMinLzo::MINLZO_SUCCESS ||
                outputSize < (int)sizeof(NET_MSG_GENERIC) || outputSize > NET_DATA_BUFSIZE)
                return failFrame(3, size, type);
        }
        else
            ::CopyMemory(m_pDecompressBuffer, m_pRcvBuffer + sizeof(NET_COMPRESS), outputSize);
        if (outputSize > NET_DATA_CLIENT_MSG_BUFSIZE - tailSize)
            return failFrame(5, size, type);
        // GS SendMsgBuffer batches whole messages. Validate ALL decoded messages
        // before releasing any of them; never decode a nested envelope.
        int offset = 0;
        while (offset < outputSize)
        {
            const int remaining = outputSize - offset;
            if (remaining < (int)sizeof(NET_MSG_GENERIC))
                return failFrame(7, size, type);
            // The payload may be unaligned. Copy the header before inspecting it.
            NET_MSG_GENERIC inner;
            ::CopyMemory(&inner, m_pDecompressBuffer + offset, sizeof(inner));
            if (inner.Size() < sizeof(inner) || inner.Size() > NET_DATA_BUFSIZE ||
                inner.Size() > (unsigned long)remaining)
                return failFrame(7, inner.Size(), inner.Type());
            if (inner.Type() == NET_MSG_COMPRESS)
                return failFrame(4, inner.Size(), inner.Type());
            offset += (int)inner.Size();
        }
        ::MoveMemory(m_pRcvBuffer + outputSize, m_pRcvBuffer + frameSize, tailSize);
        ::CopyMemory(m_pRcvBuffer, m_pDecompressBuffer, outputSize);
        m_nRcvSize = outputSize + tailSize;
    }
    return getOneMsg();
}

void* CRcvMsgBuffer::getOneMsg()
{
    if (m_nRcvSize < (int)sizeof(NET_MSG_GENERIC))
        return NULL;
    NET_MSG_GENERIC* msg = (NET_MSG_GENERIC*)m_pRcvBuffer;
    if (msg->Size() < sizeof(NET_MSG_GENERIC) || msg->Size() > NET_DATA_BUFSIZE)
        return failFrame(1, msg->Size(), msg->Type());
    if (m_nRcvSize < (int)msg->Size())
        return NULL;
    const int size = (int)msg->Size();
    ::CopyMemory(m_pOneMsg, m_pRcvBuffer, size);
    m_nRcvSize -= size;
    ::MoveMemory(m_pRcvBuffer, m_pRcvBuffer + size, m_nRcvSize);
    return m_pOneMsg;
}

void CRcvMsgBuffer::resetPosition()
{
    sc::CriticalSectionOwnerLock lock(m_CriticalSection);
    m_nRcvSize = 0;
    // Do not clear an error here: only a new connection/full reset may do so.
}

int CRcvMsgBuffer::getRcvSize()
{
    sc::CriticalSectionOwnerLock lock(m_CriticalSection);
    return m_nRcvSize;
}

int CRcvMsgBuffer::getError()
{
    sc::CriticalSectionOwnerLock lock(m_CriticalSection);
    return m_nFrameError;
}

unsigned long CRcvMsgBuffer::getErrorSize()
{
    sc::CriticalSectionOwnerLock lock(m_CriticalSection);
    return m_nErrorSize;
}

unsigned long CRcvMsgBuffer::getErrorType()
{
    sc::CriticalSectionOwnerLock lock(m_CriticalSection);
    return m_nErrorType;
}

void CRcvMsgBuffer::reset()
{
    sc::CriticalSectionOwnerLock lock(m_CriticalSection);
    m_nRcvSize = 0;
    m_nFrameError = 0;
    m_nErrorSize = 0;
    m_nErrorType = 0;
    ::SecureZeroMemory(m_pRcvBuffer, NET_DATA_CLIENT_MSG_BUFSIZE);
    ::SecureZeroMemory(m_pOneMsg, NET_DATA_BUFSIZE);
    ::SecureZeroMemory(m_pDecompressBuffer, NET_DATA_BUFSIZE);
}
