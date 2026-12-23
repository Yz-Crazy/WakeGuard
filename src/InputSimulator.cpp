#include "InputSimulator.h"

#ifdef Q_OS_WIN
#include <windows.h>
#include <initializer_list>
#endif

bool InputSimulator::send(const InputBatch &batch, quint32 tick) {
#ifdef Q_OS_WIN
    // Send the outbound/return pair, wheel and key down/up as one ordered batch.
    INPUT events[5]{};
    UINT count = 0;
    if (batch.dx || batch.dy) {
        for (int sign : {1, -1}) {
            auto &event = events[count++];
            event.type = INPUT_MOUSE;
            event.mi = {sign * batch.dx, sign * batch.dy, 0, MOUSEEVENTF_MOVE, tick, 0};
        }
    }
    if (batch.wheel) {
        auto &event = events[count++];
        event.type = INPUT_MOUSE;
        event.mi = {0, 0, DWORD(batch.wheel), MOUSEEVENTF_WHEEL, tick, 0};
    }
    if (batch.key) {
        for (DWORD flags : {DWORD(0), DWORD(KEYEVENTF_KEYUP)}) {
            auto &event = events[count++];
            event.type = INPUT_KEYBOARD;
            event.ki = {WORD(batch.key), 0, flags, tick, 0};
        }
    }
    if (!count) return false;
    const UINT sent = SendInput(count, events, sizeof(INPUT));
    if (batch.key && sent == count - 1)
        SendInput(1, &events[count - 1], sizeof(INPUT));
    return sent == count;
#else
    Q_UNUSED(batch)
    Q_UNUSED(tick)
    return false;
#endif
}
