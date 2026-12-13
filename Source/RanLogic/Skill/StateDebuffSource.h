#pragma once
#include <cstdint>
#include <cstring>
#include <cstddef>
#include <map>
#include <mutex>
#include <cmath>
#include <cfloat>

#pragma pack(push, 8)

// Sidecar only: do not enlarge SSTATEBLOW or any existing saved/drop structure.
namespace gsdebuff {
struct WireSource {
    std::uint32_t magic, casterCrow, casterID, skillID, flags;
    WireSource() : magic(0x31464244u), casterCrow(0xFFFFFFFFu),
        casterID(0xFFFFFFFFu), skillID(0xFFFFFFFFu), flags(0) {}
};
static_assert(sizeof(WireSource) == 20, "Stable DBF1 trailer");
enum { SNAPSHOT = 1, SLOT_COUNT = 4 };
inline int Slot(int blow) {
    if (blow <= 0 || blow >= 10) return -1;
    const int slot = blow <= 5 ? 0 : blow - 5;
    return slot < SLOT_COUNT ? slot : -1; // legacy PANT slot 4 is not allocated
}
inline bool Active(float age) { return std::isfinite(age) && age > 0 && age < FLT_MAX; }
inline bool Decode(const void* packet, std::size_t size, std::size_t prefix, WireSource& out) {
    out = WireSource();
    if (!packet || prefix > size || size - prefix < sizeof(WireSource)) return false;
    std::memcpy(&out, static_cast<const unsigned char*>(packet) + prefix, sizeof(out));
    if (out.magic != 0x31464244u || (out.flags & ~std::uint32_t(SNAPSHOT))) {
        out = WireSource(); return false;
    }
    return true;
}
class Sources {
    struct Entry { int blow; WireSource source; Entry() : blow(0) {} };
    struct Slots { Entry entries[SLOT_COUNT]; };
    std::map<const void*, Slots> m_actors;
    std::mutex m_mutex;
public:
    // Lives through global game/server teardown, where actors may still clear it.
    static Sources& Get() { static Sources* sources = new Sources; return *sources; }
    void Clear(const void* actor, int slot = -1) {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_actors.find(actor);
        if (it == m_actors.end()) return;
        if (slot < 0) { m_actors.erase(it); return; }
        if (slot >= SLOT_COUNT) return;
        it->second.entries[slot] = Entry();
        for (int i = 0; i < SLOT_COUNT; ++i) if (it->second.entries[i].blow) return;
        m_actors.erase(it);
    }
    void Put(const void* actor, int blow, const WireSource& source) {
        const int slot = Slot(blow);
        if (!actor || slot < 0) return;
        std::lock_guard<std::mutex> lock(m_mutex);
        Entry& entry = m_actors[actor].entries[slot];
        entry.blow = blow; entry.source = source;
    }
    bool Read(const void* actor, int blow, float age, WireSource& source) {
        source = WireSource();
        const int slot = Slot(blow);
        if (slot < 0 || !Active(age)) return false;
        std::lock_guard<std::mutex> lock(m_mutex);
        const auto it = m_actors.find(actor);
        if (it == m_actors.end() || it->second.entries[slot].blow != blow) return false;
        source = it->second.entries[slot].source;
        return source.skillID != 0xFFFFFFFFu && source.casterID != 0xFFFFFFFFu;
    }
};
inline bool Track(const void* actor, int blow, float age, int liveBlow, float liveAge,
    const void* packet, std::size_t size, std::size_t prefix) {
    const int slot = Slot(blow);
    WireSource source;
    const bool known = Decode(packet, size, prefix, source);
    if (slot < 0) return true;
    if (known && (source.flags & SNAPSHOT)) {
        Sources::Get().Clear(actor, slot);
        if (liveBlow == blow && Active(liveAge)) Sources::Get().Put(actor, blow, source);
        return true;
    }
    if (slot == 0) Sources::Get().Clear(actor);
    else Sources::Get().Clear(actor, slot);
    if (known && Active(age)) Sources::Get().Put(actor, blow, source);
    return false;
}
}
#pragma pack(pop)
