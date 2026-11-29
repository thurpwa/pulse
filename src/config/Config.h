#pragma once

#include <windows.h>

struct PulseConfig {
    BYTE opacity = 204;
    UINT refreshInterval = 1000;
    bool alwaysOnTop = true;
};

PulseConfig loadConfig();
void saveConfig(const PulseConfig& config);
