#include "../../RanLogic/FeatureSet1/GmFakeProtocol.h"

BOOL GLGaeaServer::MsgGsFakeConsole(DWORD slot,DWORD gaea,NET_MSG_GENERIC* packet)
{
    // The socket binding and account privilege come from the live server actor.
    // Neither is accepted from the request body or the UI's visibility state.
    GLChar* owner=GetChar(gaea);
    if(!owner || owner->ClientSlot()!=slot || owner->UserLevel()<USER_GM3 ||
       !packet || packet->Type()!=NET_MSG_GS_FAKE_CONSOLE_CF || packet->Size()!=sizeof(gsfake::Request))return FALSE;
    const gsfake::Request& request=*static_cast<const gsfake::Request*>(packet);
    if(!gsfake::ValidRequest(request))return FALSE;
    gsfake::Reply reply;
    reply.request=request.request;reply.action=request.action;
    GsHandleFakeConsole(owner,request,reply);
    // A backend failure must never emit an invalid or over-counted snapshot.
    if(reply.request!=request.request || reply.action!=request.action || !gsfake::ValidReply(reply)){
        reply=gsfake::Reply();reply.request=request.request;reply.action=request.action;reply.result=gsfake::Failed;
        strcpy_s(reply.message,"Unable to validate fake-character snapshot");
    }
    if(request.version==gsfake::LEGACY_VERSION){
        gsfake::LegacyReply legacy=gsfake::ToLegacyReply(reply);
        SENDTOCLIENT(slot,&legacy);
    }else if(request.version==gsfake::PREVIOUS_VERSION){
        gsfake::V2Reply previous=gsfake::ToV2Reply(reply);SENDTOCLIENT(slot,&previous);
    }else SENDTOCLIENT(slot,&reply);
    return TRUE;
}
