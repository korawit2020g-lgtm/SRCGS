// Uses the normal land removal path: no death reward or item generation.
// GLCharViewAround sends the existing DROP_OUT packet after removal from the quad.
static bool ExpireUntouchedScheduledCrow(GLMobSchedule* schedule, GLLandMan* land,
                                        const CTime& now)
{
    if (!schedule || !land || !schedule->m_bALive || !schedule->GetUseEndTime()) return false;
    GLCrow* crow = land->GetCrow(schedule->m_dwGlobID);
    // A global ID can be reused; never remove another schedule's actor.
    if (!crow || crow->GetMobSchedule() != schedule || crow->IsDie() ||
        !schedule->IsEndTime(now, crow->WasAttackedByPlayer())) return false;
    if (!land->DropOutCrow(schedule->m_dwGlobID)) return false;
    schedule->m_bALive = FALSE;
    // Keep the last spawn marker and ID so this is not treated as a new schedule.
    return true;
}
