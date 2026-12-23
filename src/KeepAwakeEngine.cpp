#include "KeepAwakeEngine.h"

bool KeepAwakeEngine::performInput(const AppSettings &s, bool alternate, quint32 tick) {
    const auto selected = [&](KeepAwakeMode mode, bool include) {
        return s.keepAwakeMode == mode || (s.keepAwakeMode == KeepAwakeMode::Combined && include);
    };
    InputBatch batch;
    if (selected(KeepAwakeMode::MouseMove, s.combinedUseMouseMove)) {
        // Restore and LeftRight share the same horizontal round trip in existing settings.
        if (s.mouseMoveMode != MouseMoveMode::UpDown) batch.dx = s.mouseMovePixels;
        if (s.mouseMoveMode == MouseMoveMode::UpDown || s.mouseMoveMode == MouseMoveMode::Diagonal)
            batch.dy = s.mouseMovePixels;
    }
    if (selected(KeepAwakeMode::MouseWheel, s.combinedUseMouseWheel)) {
        const bool up = s.mouseWheelMode == MouseWheelMode::Up
                        || (s.mouseWheelMode == MouseWheelMode::Alternate && alternate);
        batch.wheel = up ? s.mouseWheelDelta : -s.mouseWheelDelta;
    }
    if (selected(KeepAwakeMode::Keyboard, s.combinedUseKeyboard))
        batch.key = s.keyboardVirtualKey;
    return InputSimulator::send(batch, tick);
}
