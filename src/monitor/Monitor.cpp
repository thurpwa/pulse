#include "Monitor.h"

SystemStats SystemMonitor::sample() {
    SystemStats stats;

    FILETIME idleTime{}, kernelTime{}, userTime{};

    if (GetSystemTimes(&idleTime, &kernelTime, &userTime)) {
        ULARGE_INTEGER idle{}, kernel{}, user{};
        idle.LowPart = idleTime.dwLowDateTime;
        idle.HighPart = idleTime.dwHighDateTime;
        kernel.LowPart = kernelTime.dwLowDateTime;
        kernel.HighPart = kernelTime.dwHighDateTime;
        user.LowPart = userTime.dwLowDateTime;
        user.HighPart = userTime.dwHighDateTime;

        const ULONGLONG currentIdle = idle.QuadPart;
        const ULONGLONG currentKernel = kernel.QuadPart;
        const ULONGLONG currentUser = user.QuadPart;

        if (hasPreviousSample) {
            const ULONGLONG idleDelta = currentIdle - previousIdle;
            const ULONGLONG kernelDelta = currentKernel - previousKernel;
            const ULONGLONG userDelta = currentUser - previousUser;
            const ULONGLONG totalDelta = kernelDelta + userDelta;

            if (totalDelta > 0) {
                const ULONGLONG busyDelta =
                    totalDelta > idleDelta ? totalDelta - idleDelta : 0;

                stats.cpuUsage =
                    (static_cast<double>(busyDelta) /
                     static_cast<double>(totalDelta)) * 100.0;
            }
        }

        previousIdle = currentIdle;
        previousKernel = currentKernel;
        previousUser = currentUser;
        hasPreviousSample = true;
    }

    MEMORYSTATUSEX memory{};
    memory.dwLength = sizeof(memory);

    if (GlobalMemoryStatusEx(&memory)) {
        stats.totalMemory = memory.ullTotalPhys;
        stats.usedMemory = memory.ullTotalPhys - memory.ullAvailPhys;
    }

    return stats;
}
