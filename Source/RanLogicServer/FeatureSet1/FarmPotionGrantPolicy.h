#pragma once
// Farm grant policy is inactive unless a verified DB grant was loaded for the
// leased Farm identity. Times are UTC Unix seconds; no spawn may renew them.
namespace gsfarmgrant {
enum Decision { Ordinary=0, Unlimited=1, Denied=2 };
inline bool ExpectedCatalog(bool cure,bool combined,bool ratio,unsigned volume,
                            bool instance,bool timeFlag,long long timeLimit) {
    return cure && combined && ratio && volume==50 && instance && !timeFlag && timeLimit==0;
}
inline bool ValidWindow(long long issued,long long expires) {
    return issued>0 && expires>issued && expires-issued==7LL*24*60*60;
}
inline Decision Decide(bool persistentFarm,bool item111_12,bool metadataLoaded,
                       bool hasGrant,bool guidMatches,long long issued,long long expires,long long now) {
    if(!persistentFarm || !item111_12)return Ordinary;
    if(!metadataLoaded)return Ordinary;
    if(!hasGrant || !guidMatches)return Ordinary;
    if(!ValidWindow(issued,expires) || now<issued || now>=expires)return Ordinary;
    return Unlimited;
}
}
