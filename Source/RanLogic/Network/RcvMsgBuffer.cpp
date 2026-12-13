#include "pch.h"
#include "../../SigmaCore/Compress/MinLzo.h"
#include "../s_NetGlobal.h"
#include "SendMsgBuffer.h"
#include "RcvMsgBuffer.h"
#include "../../SigmaCore/DebugInclude.h"

CRcvMsgBuffer::CRcvMsgBuffer()
    : m_pRcvBuffer(NULL), m_pOneMsg(NULL), m_pDecompressBuffer(NULL)
    , m_nRcvSize(0), m_nFrameError(0), m_nErrorSize(0), m_nErrorType(0)
{
    m_pRcvBuffer = new BYTE[NET_DATA_CLIENT_MSG_BUFSIZE];
    m_pOneMsg = new BYTE[NET_DATA_BUFSIZE];
    m_pDecompressBuffer = new BYTE[NET_DATA_BUFSIZE];
    ::InitializeCriticalSection(&m_CriticalSection);
}

CRcvMsgBuffer::~CRcvMsgBuffer()
{
    SAFE_DELETE_ARRAY(m_pRcvBuffer);
    SAFE_DELETE_ARRAY(m_pOneMsg);
    SAFE_DELETE_ARRAY(m_pDecompressBuffer);
    ::DeleteCriticalSection(&m_CriticalSection);
}

// Shared implementation is also compiled by the isolated framing smoke test.
#include "RcvMsgBufferSafe.inl"
