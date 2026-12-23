#pragma once

#include "Types.h"
#include "InputSimulator.h"

namespace KeepAwakeEngine {
bool setNative(bool enabled);
bool performInput(const AppSettings &settings, bool alternate, quint32 tick);
}
