#pragma once

#include <QtGlobal>
#include <optional>

struct InputSample {
    quint64 now;
    quint32 lastInput;

    // LASTINPUTINFO uses the low 32 bits of the system clock.
    quint32 idleMs() const { return quint32(now) - lastInput; }
};

namespace IdleMonitor {
bool supported();
std::optional<InputSample> read();
}
