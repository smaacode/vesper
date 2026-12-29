#include "app/Diagnostics.h"

#include <psapi.h>

namespace {

uint64_t ToInteger(const FILETIME& t) { return uint64_t(t.dwHighDateTime) << 32 | t.dwLowDateTime; }

}  // namespace

Usage UsageMeter::Read() {
    Usage usage;
    const HANDLE self = GetCurrentProcess();

    FILETIME started, ended, kernel, user, now;
    GetSystemTimeAsFileTime(&now);
    if (GetProcessTimes(self, &started, &ended, &kernel, &user)) {
        const uint64_t busy = ToInteger(kernel) + ToInteger(user), at = ToInteger(now);
        SYSTEM_INFO system;
        GetSystemInfo(&system);
        if (at_ && at > at_)
            usage.processor =
                float(double(busy - busy_) * 100 / double(at - at_) / double(system.dwNumberOfProcessors));
        busy_ = busy;
        at_ = at;
        usage.minutes = uint32_t((at - ToInteger(started)) / 600'000'000);
    }

    PROCESS_MEMORY_COUNTERS memory{};
    if (K32GetProcessMemoryInfo(self, &memory, sizeof memory)) usage.memory = memory.PagefileUsage;
    DWORD handles = 0;
    if (GetProcessHandleCount(self, &handles)) usage.handles = handles;
    return usage;
}
