#pragma once
#include "../RanLogic/Msg/GLContrlSkillMsg.h"
#include "ClientActor.h"

namespace gsdebuff {
// Called before mutating the live status. Unknown/legacy refresh clears ownership.
template<class Target> bool Receive(Target* target, GLMSG::SNETPC_STATEBLOW_BRD* packet) {
    ClientActor* actor = static_cast<ClientActor*>(target);
    const int slot = Slot(packet->emBLOW);
    if (slot < 0) return true;
    const SSTATEBLOW& state = target->m_sSTATEBLOWS[slot];
    return Track(actor, packet->emBLOW, packet->fAGE, state.emBLOW, state.fAGE,
        packet, packet->Size(), sizeof(*packet));
}
}
