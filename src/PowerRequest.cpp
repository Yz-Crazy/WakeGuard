#include "KeepAwakeEngine.h"

#ifdef Q_OS_WIN
#include <windows.h>
#endif

bool KeepAwakeEngine::setNative(bool enabled) {
#ifdef Q_OS_WIN
    EXECUTION_STATE flags = ES_CONTINUOUS;
    if (enabled) flags |= ES_SYSTEM_REQUIRED | ES_DISPLAY_REQUIRED;
    return SetThreadExecutionState(flags) != 0;
#else
    Q_UNUSED(enabled)
    return false;
#endif
}
