#pragma once
#include <string>

namespace sc
{
// Fixed-memory gate. Caller serializes access; no attacker-controlled maps.
class LogFloodGuard
{
    struct Entry
    {
        std::string text;
        unsigned long tick;
        unsigned int count;
        int level;
        bool used;
        Entry() : tick(0), count(0), level(0), used(false) {}
    };
    Entry m_entries[128];
    unsigned long m_tick;
    unsigned long m_summaryTick;
    unsigned long m_suppressed;
    unsigned int m_count;
    bool m_started;
public:
    enum { MaxLine = 2048, MaxPerSecond = 200 };
    LogFloodGuard() : m_tick(0), m_summaryTick(0), m_suppressed(0), m_count(0), m_started(false) {}
    static std::string sanitize(const std::string& input)
    {
        std::string output = input.substr(0, MaxLine);
        for (size_t i=0; i<output.size(); ++i)
            if (output[i]=='\r' || output[i]=='\n' || output[i]=='\0') output[i]=' ';
        if (input.size()>MaxLine) output += " [truncated]";
        return output;
    }
    bool allow(const std::string& text, int level, unsigned long now)
    {
        if (!m_started)
        {
            m_started = true; m_tick = now; m_summaryTick = now;
        }
        if ((unsigned long)(now-m_tick) >= 1000)
        {
            m_tick = now; m_count = 0;
        }
        // Fatal diagnostics are not deliberately filtered by the rate gate.
        if (level >= 4 || (level == 2 && text == ">Server Start OK")) return true;
        if (m_count >= MaxPerSecond)
        {
            ++m_suppressed; return false;
        }
        if (level == 1 || level == 3)
        {
            unsigned long hash = 2166136261UL;
            for (size_t i=0; i<text.size(); ++i) hash = (hash ^ (unsigned char)text[i]) * 16777619UL;
            Entry& entry = m_entries[hash % 128];
            if (!entry.used || entry.level != level || entry.text != text ||
                (unsigned long)(now-entry.tick) >= 10000)
            {
                entry.used = true; entry.text = text; entry.level = level;
                entry.tick = now; entry.count = 0;
            }
            if (entry.count >= 3)
            {
                ++m_suppressed; return false;
            }
            ++entry.count;
        }
        ++m_count; return true;
    }
    unsigned long takeSummary(unsigned long now)
    {
        if ((unsigned long)(now-m_summaryTick) < 10000 || !m_suppressed) return 0;
        const unsigned long count = m_suppressed;
        m_suppressed = 0; m_summaryTick = now;
        return count;
    }
};
}
