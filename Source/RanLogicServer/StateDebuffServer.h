#pragma once
#include "../RanLogic/Msg/GLContrlSkillMsg.h"
#include "ServerActor.h"

namespace gsdebuff {
inline void Confirm(GLMSG::SNETPC_STATEBLOW_SOURCE_BRD& packet,
    ServerActor* target, const STARGETID& caster, const SNATIVEID& skill) {
    packet.source.casterCrow = caster.emCrow;
    packet.source.casterID = caster.GaeaId;
    packet.source.skillID = skill.dwID;
    if (target && (target->GetCrow() == CROW_PC || target->GetCrow() == CROW_MOB))
        Sources::Get().Put(target, packet.emBLOW, packet.source);
}
// Send after the ordinary drop snapshot. New clients read attribution only;
// legacy clients can still interpret the unchanged status prefix.
template<class Viewer, class Target> void SendSnapshot(Viewer* viewer, Target* target) {
    ServerActor* actor = static_cast<ServerActor*>(target);
    for (int i = 0; i < EMBLOW_MULTI; ++i) {
        const SSTATEBLOW& state = target->m_sSTATEBLOWS[i];
        if (Slot(state.emBLOW) < 0 || !Active(state.fAGE)) continue;
        GLMSG::SNETPC_STATEBLOW_SOURCE_BRD packet;
        packet.emCrow = actor->GetCrow(); packet.dwID = actor->GetGaeaID();
        packet.emBLOW = state.emBLOW; packet.fAGE = state.fAGE;
        packet.fSTATE_VAR1 = state.fSTATE_VAR1; packet.fSTATE_VAR2 = state.fSTATE_VAR2;
        packet.wSchool = state.wSchool;
        Sources::Get().Read(actor, state.emBLOW, state.fAGE, packet.source);
        packet.source.flags = SNAPSHOT;
        viewer->SendToClient(&packet);
    }
}
}
