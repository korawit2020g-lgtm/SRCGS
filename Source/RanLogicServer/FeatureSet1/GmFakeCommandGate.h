#pragma once
#include "../../RanLogic/FeatureSet1/GmFakeProtocol.h"

namespace gsfake {
struct CommandOwner {
    DWORD gaea,character,slot;
    CommandOwner(DWORD g=0,DWORD c=0,DWORD s=MAXDWORD):gaea(g),character(c),slot(s){}
    bool Valid()const{return gaea!=0 && gaea!=MAXDWORD && character!=0 && slot!=MAXDWORD;}
    bool operator==(const CommandOwner& other)const{return gaea==other.gaea && character==other.character && slot==other.slot;}
};
enum GateDecision { GateProceed=0,GateReplay=1,GateInvalid=2,GateStale=3,GateBusy=4,GateLimit=5 };

// Owned by the Field update thread. There are no sockets, timers, jobs or dynamic
// allocations here. Logout/identity changes must Forget or Prune the old binding.
class CommandGate {
    enum { MAX_OWNERS=16,MUTATION_INTERVAL_MS=300 };
    struct Entry {
        bool used,ready,mutated;
        CommandOwner owner;
        Request last;
        Reply reply;
        ULONGLONG lastMutation;
        DWORD highestRequest;
        Entry():used(false),ready(false),mutated(false),lastMutation(0),highestRequest(0){}
    };
    Entry m_entries[MAX_OWNERS];
    static bool SameBody(const Request& left,const Request& right){
        return left.version==right.version && left.action==right.action &&
            left.actor==right.actor && left.count==right.count && left.profile==right.profile;
    }
    Entry* Find(const CommandOwner& owner){
        for(auto& entry:m_entries)if(entry.used && entry.owner==owner)return &entry;
        return NULL;
    }
    static void ResultReply(const Request& request,Reply& reply,Result result,const char* message){
        reply=Reply();reply.request=request.request;
        reply.action=request.action<ActionCount?request.action:WORD(List);
        reply.result=static_cast<WORD>(result);strcpy_s(reply.message,message);
    }
public:
    unsigned Size()const{
        unsigned size=0;for(const auto& entry:m_entries)if(entry.used)++size;return size;
    }
    GateDecision Begin(const CommandOwner& owner,const Request& request,ULONGLONG now,Reply& out){
        if(!owner.Valid() || !ValidRequest(request)){
            ResultReply(request,out,Invalid,"Invalid fake-character request");return GateInvalid;
        }
        Entry* entry=Find(owner);
        if(entry){
            if(request.request==entry->last.request){
                if(!SameBody(request,entry->last)){
                    ResultReply(request,out,Invalid,"Request ID already belongs to another command");return GateInvalid;
                }
                if(entry->ready){out=entry->reply;return GateReplay;}
                ResultReply(request,out,Busy,"Request is already being handled");return GateBusy;
            }
            if(request.request<entry->last.request || request.request<=entry->highestRequest){
                ResultReply(request,out,Stale,"Request is older than the last completed command");return GateStale;
            }
            if(!entry->ready){
                // Preserve the pending result, but consume this newer nonce so a
                // delayed retry cannot become a fresh mutation after completion.
                entry->highestRequest=request.request;
                ResultReply(request,out,Busy,"Previous request is still being handled");return GateBusy;
            }
        }else{
            for(auto& candidate:m_entries)if(!candidate.used){entry=&candidate;break;}
            if(!entry){ResultReply(request,out,Limit,"Too many active GM console sessions");return GateLimit;}
            *entry=Entry();entry->used=true;entry->owner=owner;
        }
        entry->highestRequest=request.request;
        if(request.action!=List && entry->mutated &&
           (now<entry->lastMutation || now-entry->lastMutation<MUTATION_INTERVAL_MS)){
            ResultReply(request,out,Busy,"Wait before another fake-character change");
            // Consume this definitive refusal, so a delayed identical packet can
            // never turn a previously rejected click into a new mutation.
            entry->last=request;entry->reply=out;entry->ready=true;return GateBusy;
        }
        entry->last=request;entry->ready=false;
        if(request.action!=List){entry->mutated=true;entry->lastMutation=now;}
        out=Reply();out.request=request.request;out.action=request.action;
        return GateProceed;
    }
    bool Complete(const CommandOwner& owner,const Request& request,Reply& reply){
        Entry* entry=Find(owner);
        if(!entry || entry->ready || !ValidRequest(request) ||
           entry->last.request!=request.request || !SameBody(entry->last,request))return false;
        if(!ValidReply(reply) || reply.request!=request.request || reply.action!=request.action)
            ResultReply(request,reply,Failed,"Unable to validate fake-character command result");
        entry->reply=reply;entry->ready=true;return true;
    }
    bool Forget(const CommandOwner& owner){
        Entry* entry=Find(owner);if(!entry)return false;*entry=Entry();return true;
    }
    template<class Alive> unsigned Prune(Alive alive){
        unsigned removed=0;
        for(auto& entry:m_entries)if(entry.used && !alive(entry.owner)){entry=Entry();++removed;}
        return removed;
    }
};
}
