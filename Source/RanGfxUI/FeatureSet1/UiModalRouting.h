#pragma once

namespace gsuimodal
{
    // Numeric ranges are not types: custom HUD/radar windows also use high IDs.
    template<class Modal, class Control>
    bool IsModalControl(unsigned id, unsigned primaryId, Control* control)
    {
        return id == primaryId || (id > primaryId && dynamic_cast<Modal*>(control) != 0);
    }

    template<class Modal, class Control, class Primary, class Reply>
    bool Dispatch(unsigned id, unsigned primaryId, unsigned message, unsigned replyMask,
        Control* control, Primary* primary, Reply reply)
    {
        if (id == primaryId)
        {
            // YES/NO hides during child Update, before the parent sees a reply.
            if (primary && control && (control->IsVisible() || (message & replyMask)))
                reply(primary->GetCallerID(), message, !primary->IsUseModaless());
            return true;
        }
        Modal* modal = id > primaryId ? dynamic_cast<Modal*>(control) : 0;
        if (!modal) return false;
        if (modal->IsVisible() || (message & replyMask))
            reply(modal->GetCallerID(), message, !modal->IsUseModaless());
        return true;
    }

    // Never overwrite an existing control or enter the reserved custom ID range.
    template<class Exists>
    unsigned Allocate(unsigned first, unsigned reservedBegin, unsigned& next, Exists exists)
    {
        if (!first || first >= reservedBegin) return 0;
        if (next < first || next >= reservedBegin) next = first;
        const unsigned capacity = reservedBegin - first;
        for (unsigned attempt = 0; attempt < capacity; ++attempt)
        {
            const unsigned candidate = next;
            next = candidate + 1 < reservedBegin ? candidate + 1 : first;
            if (!exists(candidate)) return candidate;
        }
        return 0;
    }
}
