#pragma once
#include <cstdint>
#include <map>
#include <mutex>
#include <chrono>
#include <cmath>

// UI-only focus. Never write the character's selection, reservation or input.
namespace gscombathud {
inline double Now() {
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
struct Focus {
    const void* actor;
    std::uint32_t crow, id;
    double hitTime;
    Focus() : actor(nullptr), crow(0xFFFFFFFFu), id(0xFFFFFFFFu), hitTime(0) {}
};
inline bool OwnEffect(bool playerCaster, std::uint32_t caster, std::uint32_t self,
    bool enemySkill, bool confirmed) {
    return playerCaster && caster == self && enemySkill && confirmed;
}
inline bool KeepFallback(double age, bool ownDebuff) {
    return std::isfinite(age) && age >= 0 && (age <= 8.0 || ownDebuff);
}
// Explicit, valid enemy selection wins in either control mode. Self-centred
// AoE and empty selection can use a confirmed enemy without changing selection.
inline int Choose(bool selected, bool suppressFallback, bool validFallback,
    double age, bool ownDebuff, bool playerAlive) {
    if (!playerAlive) return 0;
    if (selected) return 1;
    return !suppressFallback && validFallback && KeepFallback(age, ownDebuff) ? 2 : 0;
}
class Tracker {
    std::map<const void*, Focus> m_clients;
    std::mutex m_mutex;
public:
    static Tracker& Get() { static Tracker* tracker = new Tracker; return *tracker; }
    void Observe(const void* client, const void* actor, std::uint32_t crow,
        std::uint32_t id, double now) {
        if (!client || !actor || !std::isfinite(now)) return;
        std::lock_guard<std::mutex> lock(m_mutex);
        Focus& focus = m_clients[client];
        // One focus per AoE burst: do not cycle through every affected enemy.
        if (focus.actor && focus.actor != actor && now >= focus.hitTime && now - focus.hitTime < 0.30) return;
        focus.actor = actor; focus.crow = crow; focus.id = id; focus.hitTime = now;
    }
    Focus Read(const void* client) {
        std::lock_guard<std::mutex> lock(m_mutex);
        const auto it = m_clients.find(client);
        return it == m_clients.end() ? Focus() : it->second;
    }
    void Clear(const void* client) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_clients.erase(client);
    }
    void ForgetActor(const void* actor) {
        std::lock_guard<std::mutex> lock(m_mutex);
        for (auto it = m_clients.begin(); it != m_clients.end();) {
            if (it->second.actor == actor) it = m_clients.erase(it);
            else ++it;
        }
    }
};
}
