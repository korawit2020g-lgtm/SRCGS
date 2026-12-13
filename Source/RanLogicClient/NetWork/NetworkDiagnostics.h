#pragma once
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <mutex>

// Metadata only: never accept packet payloads, addresses, account names or keys.
namespace gsnetdiag {
enum Event {
    Connected, ThreadStart, ThreadEnd, ReceiveProgress, SendProgress,
    HeartbeatRequest, HeartbeatEncryptOk, HeartbeatEncryptFailed,
    HeartbeatQueued, HeartbeatSent, HeartbeatSkipped,
    SendBlocked, SendInterrupted, SendError, SendNoProgress, BadQueue,
    QueueFull, QueueOffline, ReceiveError, ReceiveEof, PeerClose,
    SocketEventError, Close, PingRequest, PingReply, FrameGap
};
inline const char* Name(Event event) {
    static const char* const names[]={"CONNECTED","THREAD_START","THREAD_END","RX_PROGRESS","TX_PROGRESS",
        "HEARTBEAT_REQUEST","HEARTBEAT_ENCRYPT_OK","HEARTBEAT_ENCRYPT_FAILED",
        "HEARTBEAT_QUEUED","HEARTBEAT_SENT","HEARTBEAT_SKIPPED",
        "SEND_BLOCKED","SEND_INTERRUPTED","SEND_ERROR","SEND_NO_PROGRESS","BAD_QUEUE",
        "QUEUE_FULL","QUEUE_OFFLINE","RECV_ERROR","RECV_EOF","PEER_CLOSE",
        "SOCKET_EVENT_ERROR","CLOSE","PING_REQUEST","PING_REPLY","FRAME_GAP"};
    return event>=Connected&&event<=FrameGap?names[event]:"UNKNOWN";
}
inline std::uint64_t Now() {
    return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count());
}
inline long long Age(std::uint64_t now,std::uint64_t previous,bool observed) {
    return !observed||now<previous?-1:static_cast<long long>(now-previous);
}
struct Stats {
    std::uint64_t started,lastReceive,lastSend,lastHeartbeat,lastQueued,lastFlushed;
    std::uint64_t rxBytes,txBytes,requests,queued,flushed,blocked;
    bool received,sent,heartbeat,hasQueued,hasFlushed,connected;
    Stats():started(0),lastReceive(0),lastSend(0),lastHeartbeat(0),lastQueued(0),lastFlushed(0),
        rxBytes(0),txBytes(0),requests(0),queued(0),flushed(0),blocked(0),
        received(false),sent(false),heartbeat(false),hasQueued(false),hasFlushed(false),connected(false){}
};
typedef void (*Writer)(const char*,void*);
class Connection {
    std::mutex m_lock;
    Stats m_stats;
    Writer m_writer;
    void* m_context;
    unsigned m_id,m_session,m_sequence;
    std::uint64_t m_lastLog[FrameGap+1];
    bool m_logged[FrameGap+1];
    static unsigned NextId(){static std::atomic<unsigned> ids(0);return ++ids;}
    Connection(const Connection&)=delete;
    Connection& operator=(const Connection&)=delete;
public:
    Connection():m_writer(NULL),m_context(NULL),m_id(NextId()),m_session(0),m_sequence(0) {
        for(int i=0;i<=FrameGap;++i){m_lastLog[i]=0;m_logged[i]=false;}
    }
    void Bind(Writer writer,void* context){std::lock_guard<std::mutex> lock(m_lock);m_writer=writer;m_context=context;}
    Stats Snapshot(){std::lock_guard<std::mutex> lock(m_lock);return m_stats;}
    void Begin(int state){Record(Connected,state);}
    void Record(Event event,int state,int error=0,long long detail=0) noexcept {
        try{RecordAt(event,state,error,detail,Now());}catch(...){}
    }
    void RecordAt(Event event,int state,int error,long long detail,std::uint64_t now) {
        if(event<Connected||event>FrameGap)return;
        char line[1024];Writer writer=NULL;void* context=NULL;
        {
            std::lock_guard<std::mutex> lock(m_lock);
            if(event==Connected){
                m_stats=Stats();m_stats.started=now;m_stats.connected=true;++m_session;m_sequence=0;
                for(int i=0;i<=FrameGap;++i)m_logged[i]=false;
            }
            if(event==ReceiveProgress&&detail>0){m_stats.lastReceive=now;m_stats.received=true;m_stats.rxBytes+=static_cast<std::uint64_t>(detail);}
            if(event==SendProgress&&detail>0){m_stats.lastSend=now;m_stats.sent=true;m_stats.txBytes+=static_cast<std::uint64_t>(detail);}
            if(event==HeartbeatRequest){m_stats.lastHeartbeat=now;m_stats.heartbeat=true;++m_stats.requests;}
            if(event==HeartbeatQueued){m_stats.lastQueued=now;m_stats.hasQueued=true;++m_stats.queued;}
            if(event==HeartbeatSent){m_stats.lastFlushed=now;m_stats.hasFlushed=true;++m_stats.flushed;}
            if(event==SendBlocked)++m_stats.blocked;
            // Rate-limit traffic / retry spam, but retain all error/close and heartbeat records.
            const bool limited=event==ReceiveProgress||event==SendProgress||event==SendBlocked||
                event==SendInterrupted||event==QueueOffline||event==QueueFull||event==FrameGap;
            if(limited&&m_logged[event]&&now>=m_lastLog[event]&&now-m_lastLog[event]<30000)return;
            m_logged[event]=true;m_lastLog[event]=now;
            std::snprintf(line,sizeof(line),
                "[NETDIAG] v=1 event=%s conn=%u session=%u seq=%u state=%d tick_ms=%llu uptime_ms=%lld "
                "error=%d detail=%lld rx_age_ms=%lld tx_age_ms=%lld hb_age_ms=%lld hb_queue_age_ms=%lld "
                "hb_send_age_ms=%lld rx_bytes=%llu tx_bytes=%llu hb_requests=%llu hb_queued=%llu hb_sent=%llu blocked=%llu",
                Name(event),m_id,m_session,++m_sequence,state,static_cast<unsigned long long>(now),
                Age(now,m_stats.started,m_stats.connected),error,detail,
                Age(now,m_stats.lastReceive,m_stats.received),Age(now,m_stats.lastSend,m_stats.sent),
                Age(now,m_stats.lastHeartbeat,m_stats.heartbeat),Age(now,m_stats.lastQueued,m_stats.hasQueued),
                Age(now,m_stats.lastFlushed,m_stats.hasFlushed),static_cast<unsigned long long>(m_stats.rxBytes),
                static_cast<unsigned long long>(m_stats.txBytes),static_cast<unsigned long long>(m_stats.requests),
                static_cast<unsigned long long>(m_stats.queued),static_cast<unsigned long long>(m_stats.flushed),
                static_cast<unsigned long long>(m_stats.blocked));
            writer=m_writer;context=m_context;
        }
        // No transport lock dependency or callback while holding the statistics lock.
        if(writer){try{writer(line,context);}catch(...){}} // Logging must never change network behavior.
    }
};
}
