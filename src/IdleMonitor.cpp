#include "IdleMonitor.h"

#ifdef Q_OS_WIN
#include <windows.h>
#endif

bool IdleMonitor::supported() {
#ifdef Q_OS_WIN
    return true;
#else
    return false;
#endif
}

std::optional<InputSample> IdleMonitor::read() {
#ifdef Q_OS_WIN
    LASTINPUTINFO info{sizeof(LASTINPUTINFO), 0};
    if (GetLastInputInfo(&info)) {
        const quint64 now = GetTickCount64();
        // A future event must not look like 49 days of inactivity.
        if (qint32(quint32(now) - info.dwTime) < 0)
            return InputSample{now, quint32(now)};
        return InputSample{now, info.dwTime};
    }
#endif
    return std::nullopt;
}
