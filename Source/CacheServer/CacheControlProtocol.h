#pragma once
#include <sstream>
#include <string>

namespace cache_control {
    const UINT StopAndExit = WM_APP + 710;
    const UINT QueryVersion = WM_APP + 711;
    const WPARAM Magic = 0x47534331;
    inline bool IsManaged(const char* commandLine) {
        std::istringstream input(commandLine ? commandLine : "");
        std::string token;
        while (input >> token) if (token == "cachecontrol") return true;
        return false;
    }
}
