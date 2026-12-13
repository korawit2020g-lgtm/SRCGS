#pragma once
#include "../s_NetGlobal.h"
#include "../Character/GLCharData.h"
#include <cmath>
#include <cstring>

namespace gsfake {
enum {
    LEGACY_VERSION=1, PREVIOUS_VERSION=2, VERSION=3,
    LEGACY_ROWS=16, LEGACY_MAX_SPAWN=5, LEGACY_OWNER_LIMIT=10,
    PREVIOUS_MAX_SPAWN=16, PREVIOUS_OWNER_LIMIT=32,
    MAX_ACTORS=32, MAX_SPAWN=99, OWNER_LIMIT=99, FIELD_LIMIT=198, MESSAGE_LENGTH=128
};
enum Profile { LegacyProfile=0, FarmProfile=1, PvpProfile=2, ProfileCount=3 };
enum Action {
    List=0,Spawn=1,Despawn=2,DespawnAll=3,Pause=4,Resume=5,Wander=6,Combat=7,CombatAll=8,
    Farm=9,FarmAll=10,AttackEnemy=11,AttackEnemyAll=12,AttackTower=13,AttackTowerAll=14,
    ActionCount=15,PreviousActionCount=9
};
enum State { Idle=0,Paused=1,Wandering=2,Fighting=3,Dead=4,StateCount=5 };
enum Result { OK=0,Disabled=1,Invalid=2,Denied=3,Busy=4,Limit=5,NotFound=6,UnsafeMap=7,Failed=8,Partial=9,Stale=10 };

#pragma pack(push,1)
template<size_t NameSize>
struct ActorRow {
    DWORD actor;
    char name[NameSize];
    SNATIVEID map;
    WORD level,state;
    DWORD hp,maxHp,kills,deaths;
    float x,y,z;
    ActorRow():actor(0),map(false),level(0),state(Idle),hp(0),maxHp(0),kills(0),deaths(0),x(0),y(0),z(0){ZeroMemory(name,sizeof(name));}
};
// Version 3 keeps the compact row ABI. Each snapshot is scoped by Request::profile.
using Row = ActorRow<11>;
using LegacyRow = ActorRow<CHR_ID_LENGTH+1>;
struct Request : NET_MSG_GENERIC {
    WORD version,action;
    DWORD request,actor;
    WORD count,profile;
    Request():NET_MSG_GENERIC(NET_MSG_GS_FAKE_CONSOLE_CF,sizeof(Request)),version(VERSION),action(List),request(0),actor(0),count(0),profile(LegacyProfile){}
};
template<WORD Version, size_t Capacity, class RowType>
struct ActorReply : NET_MSG_GENERIC {
    WORD version,action;
    DWORD request;
    WORD result,count;
    char message[MESSAGE_LENGTH];
    RowType rows[Capacity];
    ActorReply():NET_MSG_GENERIC(NET_MSG_GS_FAKE_CONSOLE_FC,sizeof(ActorReply)),version(Version),action(List),request(0),result(Invalid),count(0){ZeroMemory(message,sizeof(message));}
};
struct Reply : ActorReply<VERSION, MAX_ACTORS, Row> {};
using V2Reply = ActorReply<PREVIOUS_VERSION, MAX_ACTORS, Row>;
using LegacyReply = ActorReply<LEGACY_VERSION, LEGACY_ROWS, LegacyRow>;
#pragma pack(pop)
inline bool WholeProfileAction(WORD action){
    return action==List || action==DespawnAll || action==CombatAll || action==FarmAll ||
        action==AttackEnemyAll || action==AttackTowerAll;
}
inline bool ValidRequest(const Request& value){
    if(value.Type()!=NET_MSG_GS_FAKE_CONSOLE_CF || value.Size()!=sizeof(Request) ||
       (value.version!=VERSION && value.version!=PREVIOUS_VERSION && value.version!=LEGACY_VERSION) ||
       !value.request || value.action>=ActionCount)return false;
    if(value.version!=VERSION){
        if(value.profile!=LegacyProfile || value.action>=PreviousActionCount)return false;
        if(value.version==LEGACY_VERSION && value.action>=CombatAll)return false;
    }else{
        if(value.profile>=ProfileCount || (value.profile==LegacyProfile && value.action!=List))return false;
        if((value.action==Farm || value.action==FarmAll) && value.profile!=FarmProfile)return false;
        if(value.action>=AttackEnemy && value.profile!=PvpProfile)return false;
        if((value.action==Combat || value.action==CombatAll) && value.profile!=PvpProfile)return false;
        if(value.action==Wander && value.profile!=FarmProfile)return false;
    }
    if(value.action==Spawn)return value.actor==0 && value.count>=1 &&
        value.count<=(value.version==LEGACY_VERSION?LEGACY_MAX_SPAWN:value.version==PREVIOUS_VERSION?PREVIOUS_MAX_SPAWN:MAX_SPAWN);
    if(value.count!=0)return false;
    // V3 lists use actor as an offset into the owner/profile snapshot; wire rows stay32.
    if(value.action==List && value.version==VERSION)
        return value.actor<OWNER_LIMIT && value.actor%MAX_ACTORS==0 &&
            (value.profile!=LegacyProfile || value.actor==0);
    return WholeProfileAction(value.action)?value.actor==0:value.actor!=0;
}
inline bool ValidReply(const Reply& value){
    if(value.Type()!=NET_MSG_GS_FAKE_CONSOLE_FC || value.Size()!=sizeof(Reply) ||
       value.version!=VERSION || !value.request || value.action>=ActionCount ||
       value.result>Stale || value.count>MAX_ACTORS || !std::memchr(value.message,0,sizeof(value.message)))return false;
    for(WORD i=0;i<value.count;++i){
        const Row& row=value.rows[i];
        if(!row.actor || !std::memchr(row.name,0,sizeof(row.name)) || row.state>=StateCount ||
           !row.level || !row.maxHp || row.hp>row.maxHp ||
           !std::isfinite(row.x) || !std::isfinite(row.y) || !std::isfinite(row.z))return false;
        for(WORD j=0;j<i;++j)if(value.rows[j].actor==row.actor)return false;
    }
    return true;
}
inline V2Reply ToV2Reply(const Reply& value){
    V2Reply reply;
    reply.action=value.action;reply.request=value.request;reply.result=value.result;
    reply.count=value.count>MAX_ACTORS?WORD(MAX_ACTORS):value.count;
    strcpy_s(reply.message,value.message);
    for(WORD i=0;i<reply.count;++i)reply.rows[i]=value.rows[i];
    return reply;
}
inline LegacyReply ToLegacyReply(const Reply& value){
    LegacyReply reply;
    reply.action=value.action;reply.request=value.request;reply.result=value.result;
    reply.count=value.count>LEGACY_ROWS?WORD(LEGACY_ROWS):value.count;
    strcpy_s(reply.message,value.message);
    for(WORD i=0;i<reply.count;++i){
        const Row& row=value.rows[i];
        LegacyRow& old=reply.rows[i];
        old.actor=row.actor;strcpy_s(old.name,row.name);old.map=row.map;old.level=row.level;old.state=row.state;
        old.hp=row.hp;old.maxHp=row.maxHp;old.kills=row.kills;old.deaths=row.deaths;
        old.x=row.x;old.y=row.y;old.z=row.z;
    }
    return reply;
}
MIN_STATIC_ASSERT(sizeof(Request)==24);
MIN_STATIC_ASSERT(sizeof(Reply)==1780);
MIN_STATIC_ASSERT(sizeof(Request)<=NET_DATA_BUFSIZE);
MIN_STATIC_ASSERT(sizeof(Reply)<=NET_DATA_BUFSIZE);
MIN_STATIC_ASSERT(sizeof(LegacyReply)<=NET_DATA_BUFSIZE);
MIN_STATIC_ASSERT(sizeof(Reply)==sizeof(V2Reply));
MIN_STATIC_ASSERT(sizeof(Reply)==sizeof(ActorReply<VERSION, MAX_ACTORS, Row>));
}
