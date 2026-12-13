#pragma once
#include <cstddef>

namespace CrowSlotForm
{
    template<class Pages>
    const typename Pages::value_type* SelectSlot(const Pages& basic, const Pages& event,
        unsigned kind, size_t index)
    {
        if (kind > 1) return NULL;
        const Pages& pages = kind == 0 ? basic : event;
        return index < pages.size() ? &pages[index] : NULL;
    }

    template<class Attacks>
    const typename Attacks::value_type* SelectAttack(const Attacks& attacks, int index)
    {
        return index >= 0 && static_cast<size_t>(index) < attacks.size()
            ? &attacks[static_cast<size_t>(index)] : NULL;
    }
}
