#pragma once

#include <windows.h>

struct SystemStats {
    double cpuUsage = 0.0;
    DWORDLONG totalMemory = 0;
    DWORDLONG usedMemory = 0;
};

class SystemMonitor {
public:
    SystemStats sample();

private:
    bool hasPreviousSample = false;
    ULONGLONG previousIdle = 0;
    ULONGLONG previousKernel = 0;
    ULONGLONG previousUser = 0;
};
