#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <array>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace gsautohunt {
// Match the server: ON requires both global and map permission; OFF always
// remains valid so a config/map change cannot trap an active session.
inline bool MacroActivationAllowed(bool active,bool featureEnabled,bool mapExists,bool mapEnabled) {
    return !active || (featureEnabled && mapExists && mapEnabled);
}
inline int VisibleSkillSlot(bool running,double now,double until,int slot,int maxSlots,bool executing,bool queued){
    return running&&std::isfinite(now)&&std::isfinite(until)&&now<=until&&slot>=0&&slot<maxSlots&&(executing||queued)?slot:-1;
}
struct Point {
    double x,y,z;
    Point(double X=0,double Y=0,double Z=0):x(X),y(Y),z(Z){}
};
inline bool Finite(const Point& p) { return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z); }
inline double Distance2(const Point& a,const Point& b) { const double x=a.x-b.x,z=a.z-b.z;return x*x+z*z; }
inline int Clamp(int value,int low,int high) {return (std::max)(low,(std::min)(value,high));}
inline bool QuestReachZoneContains(int mapX,int mapY,int centerX,int centerY,int radius){
    if(centerX==0&&centerY==0&&radius==0)return true;
    if(radius<=0)return false;
    const long long dx=static_cast<long long>(mapX)-centerX;
    const long long dy=static_cast<long long>(mapY)-centerY;
    return dx>-static_cast<long long>(radius)&&dx<radius&&dy>-static_cast<long long>(radius)&&dy<radius;
}
// Auto Quest may use only ordinary, visible land gates.  The destination map
// must be known and macro-enabled so the native server permission remains the
// authority after the transition.  Event gates and paid transports are not
// part of this path.
inline bool QuestDirectGateCandidate(bool gateOut,bool eventGate,bool destinationValid,
    bool mapKnown,bool mapMacroEnabled,std::uint32_t destination,std::uint32_t target){
    return gateOut&&!eventGate&&destinationValid&&mapKnown&&mapMacroEnabled&&destination==target;
}
inline bool QuestMapTransitionAllowed(bool questMode,bool travelPending,
    std::uint32_t arrivedBaseMap,std::uint32_t targetBaseMap){
    return questMode&&travelPending&&arrivedBaseMap==targetBaseMap;
}
inline bool QuestTransitionKeepsOwnership(bool questMode,bool gateTransition){return questMode&&gateTransition;}
inline bool QuestServerCloseCanResume(bool questMode,bool gateTransition){return QuestTransitionKeepsOwnership(questMode,gateTransition);}
inline bool QuestOffReplyCanResume(bool questMode,bool gateTransition){return QuestTransitionKeepsOwnership(questMode,gateTransition);}
inline bool QuestMacroResumeNeeded(bool gateTransition,bool arrived,bool active){return gateTransition&&arrived&&!active;}
inline bool QuestNativeActiveRestores(bool gateTransition,bool arrived,bool active){return gateTransition&&arrived&&active;}
// ReqGateOut temporarily invalidates the character body (and may expose the
// transient death flag) before the destination map finishes loading.  That is
// transport state, not a real combat death, and must not cancel Auto Quest.
inline bool QuestTransitionBodyUnavailableCanWait(bool questMode,bool gateTransition,bool arrived,
    double now,double deadline){
    return questMode&&gateTransition&&!arrived&&std::isfinite(now)&&std::isfinite(deadline)&&
        deadline>0&&now<deadline;
}
inline bool QuestGateRequestTimedOut(bool gateTransition,bool arrived,double now,double deadline){
    return gateTransition&&!arrived&&std::isfinite(now)&&std::isfinite(deadline)&&deadline>0&&now>=deadline;
}
inline std::string QuestProgressLabel(const std::string& title,std::uint32_t questId,
    unsigned currentStep,unsigned stepCount){
    const std::string visibleTitle=title.empty()?"Quest ID "+std::to_string(questId):title;
    return visibleTitle+" ["+std::to_string(currentStep)+"/"+std::to_string(stepCount?stepCount:1)+"]";
}
inline bool QuestNextHop(const std::map<std::uint32_t,std::set<std::uint32_t> >& graph,
    std::uint32_t current,std::uint32_t target,std::uint32_t& next,unsigned* hopCount=NULL){
    next=current;if(hopCount)*hopCount=0;if(current==target)return true;
    std::vector<std::uint32_t> queue(1,current);std::map<std::uint32_t,std::uint32_t> parent;
    parent[current]=current;
    for(size_t head=0;head<queue.size();++head){const std::uint32_t from=queue[head];
        const auto found=graph.find(from);if(found==graph.end())continue;
        for(const std::uint32_t to:found->second){if(parent.find(to)!=parent.end())continue;
            parent[to]=from;queue.push_back(to);if(to==target){
                std::uint32_t step=target;unsigned hops=1;
                while(parent[step]!=current){step=parent[step];++hops;}
                next=step;if(hopCount)*hopCount=hops;return true;
            }}
    }
    return false;
}
inline bool InArea(const Point& p,const Point& anchor,double radius,double height=40) {
    const double distance=Distance2(p,anchor),limit=radius*radius;
    return Finite(p)&&Finite(anchor)&&std::isfinite(radius)&&radius>0&&std::isfinite(height)&&height>=0&&
        std::isfinite(distance)&&std::isfinite(limit)&&std::abs(p.y-anchor.y)<=height&&distance<=limit;
}
template<class Range,class Project>
inline bool PathInArea(const Range& points,const Point& anchor,double radius,Project project){
    for(const auto& point:points)if(!InArea(project(point),anchor,radius))return false;
    return true;
}
inline bool Below(double current,double maximum,int threshold) {
    return std::isfinite(current)&&std::isfinite(maximum)&&maximum>0&&current>=0&&
        current*100.0 < maximum*Clamp(threshold,5,95);
}
inline bool TargetAllowed(bool mob,bool alive,bool actionable,bool hidden,bool boss,bool skipBoss,
    bool speciesMatches,bool reachable,bool inArea) {
    return mob&&alive&&actionable&&!hidden&&(!boss||!skipBoss)&&speciesMatches&&reachable&&inArea;
}
// A selected combination potion observes every resource it restores, even
// when it is selected in just one enabled slot.
inline bool RestoreBelow(unsigned mask,const double current[3],const double maximum[3],const int threshold[4]) {
    for(int kind=0;kind<3;++kind)if((mask&(1u<<kind))&&Below(current[kind],maximum[kind],threshold[kind]))return true;
    return false;
}
inline const char* RestoreMaskLabel(unsigned mask){
    static const char* names[]={"","HP","MP","HP+MP","SP","HP+SP","MP+SP","HP+MP+SP"};
    return names[mask&7u];
}
// A missing per-stat selection may be covered by another enabled potion.
// An explicit invalid selection is still an error; pet food is independent.
inline bool RestoreSetupReady(const bool enabled[4],const bool configured[4],const unsigned sourceMask[3],bool petEligible) {
    unsigned required=0,available=0;
    for(int kind=0;kind<3;++kind){
        if(!enabled[kind])continue;
        required|=1u<<kind;
        if(!configured[kind])continue;
        const unsigned mask=sourceMask[kind]&7u;
        if(!(mask&(1u<<kind)))return false;
        available|=mask;
    }
    return (available&required)==required&&(!enabled[3]||(configured[3]&&petEligible));
}
struct RestoreCursor {
    int next;
    RestoreCursor():next(0){}
    int Kind(int offset)const{return (next+offset)%4;}
    void Sent(int kind){next=(kind+1)%4;}
};
const double RESTORE_REQUEST_INTERVAL=0.25;
// Player input yields the scheduler briefly; it never revokes the session.
struct UserActionPriority {
    double until;
    UserActionPriority():until(0){}
    void Observe(double now){if(std::isfinite(now))until=now+0.75;}
    bool ShouldWait(double now,bool busy)const{return until>0&&std::isfinite(now)&&(now<until||busy);}
    void Clear(){until=0;}
};
struct RetryBackoff {
    double nextAt;
    RetryBackoff():nextAt(0){}
    bool Ready(double now)const{return std::isfinite(now)&&now>=nextAt;}
    void Defer(double now){if(std::isfinite(now))nextAt=now+1;}
};
enum ScheduleHold { SCHEDULE_READY, SCHEDULE_FRAME, SCHEDULE_INTERFACE, SCHEDULE_PLAYER, SCHEDULE_AREA };
inline ScheduleHold SchedulingHold(double elapsed,bool heldItem,bool blockingUi,bool playerBusy,bool insideArea){
    if(!std::isfinite(elapsed)||elapsed<0||elapsed>1)return SCHEDULE_FRAME;
    if(heldItem||blockingUi)return SCHEDULE_INTERFACE;
    if(playerBusy)return SCHEDULE_PLAYER;
    if(!insideArea)return SCHEDULE_AREA;
    return SCHEDULE_READY;
}
enum State { STOPPED, WAITING_SERVER, RUNNING, STOPPING };
struct Session {
    State state;
    bool owned;
    double requestedAt;
    Session():state(STOPPED),owned(false),requestedAt(0){}
    bool Start(double now) {
        if(owned||!std::isfinite(now))return false;
        owned=true;state=WAITING_SERVER;requestedAt=now;return true;
    }
    void Stop(){if(owned)state=STOPPING;}
    // false means a cancelled/delayed ON reply must be followed by OFF.
    bool OnReply(){if(state==WAITING_SERVER){state=RUNNING;return true;}return false;}
    void OffReply(){state=STOPPED;owned=false;}
    bool TimedOut(double now)const{return state==WAITING_SERVER&&now-requestedAt>=10;}
};
struct PendingUse {
    bool waiting;
    std::uint32_t item;
    unsigned count;
    double sentAt,nextAt;
    PendingUse():waiting(false),item(0),count(0),sentAt(0),nextAt(0){}
    bool Ready(double now) const {return !waiting&&std::isfinite(now)&&now>=nextAt;}
    void Sent(std::uint32_t id,unsigned quantity,double now){waiting=true;item=id;count=quantity;sentAt=now;nextAt=now+RESTORE_REQUEST_INTERVAL;}
    bool Consumed(unsigned quantity){if(waiting&&quantity<count){waiting=false;return true;}return false;}
    bool TimedOut(double now)const{return waiting&&now-sentAt>=8;}
};
struct Config {
    int radius,threshold[4];
    unsigned trays[3]; // attack, self buff, party buff; bit 0..3 = F1..F4
    bool restore[4],skipBoss,normalAttack,returnHome,showArea;
    std::uint32_t items[4],species;
    Config():radius(30),skipBoss(true),
        normalAttack(true),returnHome(true),showArea(true),species(0xFFFFFFFFu){
        threshold[0]=60;threshold[1]=35;threshold[2]=35;threshold[3]=30;
        trays[0]=8;trays[1]=15;trays[2]=0;
        for(int i=0;i<4;++i){restore[i]=false;items[i]=0xFFFFFFFFu;}
    }
    void Sanitize(){radius=Clamp(radius,10,500);for(auto& mask:trays)mask&=15u;
        for(int i=0;i<4;++i)threshold[i]=Clamp(threshold[i],5,95);
        for(int i=0;i<3;++i)restore[i]=false;}
};
inline bool TraySlotEnabled(unsigned mask,int slot,int slotsPerTray){
    return slotsPerTray>0&&slot>=0&&slot<4*slotsPerTray&&(mask&(1u<<(slot/slotsPerTray)))!=0;
}
inline bool ToggleTray(Config& c,int group,int tray,bool owned){
    if(owned||group<0||group>=3||tray<0||tray>=4)return false;
    c.trays[group]^=1u<<tray;c.Sanitize();return true;
}
inline bool BuffDue(double remaining,double now,double retryAt){
    return std::isfinite(remaining)&&std::isfinite(now)&&std::isfinite(retryAt)&&remaining<=3&&now>=retryAt;
}
inline bool BuffRoleAllowed(int group,bool buff,bool harm,bool enemy,bool party,bool targetSupported,double life){
    return (group==1||group==2)&&buff&&!harm&&!enemy&&targetSupported&&std::isfinite(life)&&life>0&&
        (party?group==2:group==1);
}
inline int BuffGroup(bool selfSelected,bool partySelected,bool partyExists,bool nativeParty,bool partyCompatible){
    // PARTY is the native friendly side, not a requirement to be in a party.
    (void)nativeParty;
    if(partySelected&&partyExists&&partyCompatible)return 2;
    return selfSelected?1:-1;
}
inline bool BuffConfirmed(double remaining){return std::isfinite(remaining)&&remaining>0;}
struct BuffPreparation {
    unsigned remaining;
    bool waiting;
    double startedAt,sentAt;
    BuffPreparation():remaining(0),waiting(false),startedAt(0),sentAt(0){}
    void Begin(unsigned count,double now){remaining=count;waiting=false;startedAt=now;sentAt=0;}
    bool Pending()const{return remaining!=0;}
    void Sent(double now){waiting=true;sentAt=now;}
    bool Observe(double age,double now){
        if(!Pending()||!BuffConfirmed(age)||!std::isfinite(now))return false;
        --remaining;waiting=false;startedAt=now;return true;
    }
    // Deferral advances the startup cursor, but must never release a cast that
    // is already awaiting native confirmation. Runtime retains the deferred job.
    bool Defer(double now){
        if(!Pending()||waiting||!std::isfinite(now))return false;
        --remaining;startedAt=now;return true;
    }
    bool TimedOut(double now)const{
        return Pending()&&(!std::isfinite(now)||now<(waiting?sentAt:startedAt)||
            now-(waiting?sentAt:startedAt)>=(waiting?15:60));
    }
};
inline Point RadarRingPoint(const Point& anchor,double radius,double angle){
    return Point(anchor.x+std::cos(angle)*radius,anchor.y+2,anchor.z+std::sin(angle)*radius);
}
// Clip projected strokes, not their endpoints individually. A circle crossing
// the screen edge stays continuous; near-plane crossings are rejected upstream.
inline bool ClipRadarLine(Point& a,Point& b,double width,double height){
    if(!Finite(a)||!Finite(b)||!std::isfinite(width)||!std::isfinite(height)||width<=0||height<=0||
        a.z<0||a.z>1||b.z<0||b.z>1)return false;
    const double dx=b.x-a.x,dy=b.y-a.y;
    if(!std::isfinite(dx)||!std::isfinite(dy))return false;
    double lo=0,hi=1;
    const auto clip=[&](double p,double q){
        if(p==0)return q>=0;
        const double t=q/p;
        if(p<0){if(t>hi)return false;lo=(std::max)(lo,t);}
        else {if(t<lo)return false;hi=(std::min)(hi,t);}return true;
    };
    if(!clip(-dx,a.x)||!clip(dx,width-a.x)||!clip(-dy,a.y)||!clip(dy,height-a.y))return false;
    b=Point(a.x+hi*dx,a.y+hi*dy,b.z);a=Point(a.x+lo*dx,a.y+lo*dy,a.z);return true;
}
inline bool RadarStrokeQuad(Point a,Point b,double width,double height,double halfWidth,std::array<Point,4>& quad){
    if(!std::isfinite(halfWidth)||halfWidth<=0||!ClipRadarLine(a,b,width,height))return false;
    const double dx=b.x-a.x,dy=b.y-a.y,length=std::sqrt(dx*dx+dy*dy);
    if(!std::isfinite(length)||length<0.01)return false;
    const double nx=-dy/length*halfWidth,ny=dx/length*halfWidth;
    const double ex=dx/length*0.5,ey=dy/length*0.5;
    const double ax=a.x-ex-0.5,ay=a.y-ey-0.5,bx=b.x+ex-0.5,by=b.y+ey-0.5;
    // Same clockwise screen winding as native UIControl TL/TR/BR/BL.
    // Reversed strips are culled by the game's default D3DCULL_CCW state.
    quad={{Point(ax-nx,ay-ny),Point(bx-nx,by-ny),Point(bx+nx,by+ny),Point(ax+nx,ay+ny)}};
    return true;
}
inline bool BuffTargetAllowed(bool self,bool member,bool alive,bool visible,bool inArea,double distance,double range){
    return (self||member)&&alive&&visible&&inArea&&std::isfinite(distance)&&std::isfinite(range)&&distance>=0&&range>=0&&distance<=range;
}
inline double RadarPhase(double seconds){return std::isfinite(seconds)&&seconds>=0?std::fmod(seconds/4.0,1.0):0;}
inline Point RadarPoint(const Point& anchor,double radius,int index,double phase){
    phase=(std::max)(0.0,(std::min)(1.0,phase));double angle=0,distance=radius;
    if(index<192)angle=index*6.283185307179586/192;
    else if(index<288){angle=(index-192)*6.283185307179586/96;distance*=phase;}
    else {angle=phase*6.283185307179586;distance*=(index-288)/31.0;}
    return Point(anchor.x+std::cos(angle)*distance,anchor.y+2,anchor.z+std::sin(angle)*distance);
}
struct Rect{float x,y,w,h;Rect(float X,float Y,float W,float H):x(X),y(Y),w(W),h(H){}};
inline Rect ButtonPosition(float width,float height){
    // Boss stays at center. AUTO sits 41px to its right without overlap.
    const float size=35,margin=8;
    return Rect((std::max)(margin,(std::min)((width-size)/2+41,(std::max)(margin,width-size-margin))),
        (std::max)(margin,(std::min)(height-108,(std::max)(margin,height-size-margin))),size,size);
}
inline Rect WindowPosition(float width,float height){
    return Rect((std::max)(4.0f,(std::min)(width-368,32.0f)),
        (std::max)(4.0f,(std::min)(height-316,64.0f)),364,308);
}
}
