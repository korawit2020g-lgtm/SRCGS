#pragma once
namespace gsfeature {
enum BossStatus { BOSS_ALIVE, BOSS_COUNTDOWN, BOSS_AWAITING_SERVER, BOSS_CONDITIONAL };
inline bool BossActuallyAlive(bool scheduledAlive,bool instanceExists,unsigned long hp) {
    return scheduledAlive && instanceExists && hp>0;
}
inline BossStatus GetBossStatus(bool alive,bool timed,float seconds) {
    if(alive)return BOSS_ALIVE;
    if(!timed)return BOSS_CONDITIONAL;
    return seconds>0?BOSS_COUNTDOWN:BOSS_AWAITING_SERVER;
}
}
