#include "InputSimulator.h"

#include <QtGlobal>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

// 构造输入模拟器 / Construct the input simulator.
InputSimulator::InputSimulator(QObject *parent)
    : QObject(parent) {
}

// 模拟鼠标位移 / Simulate mouse movement.
bool InputSimulator::simulateMouseMove(int dx, int dy) const {
#ifdef Q_OS_WIN
    INPUT input;
    ZeroMemory(&input, sizeof(INPUT));
    input.type = INPUT_MOUSE;
    input.mi.dx = dx;
    input.mi.dy = dy;
    input.mi.dwFlags = MOUSEEVENTF_MOVE;

    return SendInput(1, &input, sizeof(INPUT)) == 1;
#else
    Q_UNUSED(dx)
    Q_UNUSED(dy)
    return false;
#endif
}

// 模拟鼠标滚轮动作 / Simulate mouse wheel action.
bool InputSimulator::simulateMouseWheel(int delta) const {
#ifdef Q_OS_WIN
    INPUT input;
    ZeroMemory(&input, sizeof(INPUT));
    input.type = INPUT_MOUSE;
    input.mi.dwFlags = MOUSEEVENTF_WHEEL;
    input.mi.mouseData = static_cast<DWORD>(delta);

    return SendInput(1, &input, sizeof(INPUT)) == 1;
#else
    Q_UNUSED(delta)
    return false;
#endif
}

// 模拟按键按下和释放 / Simulate key down and key up.
bool InputSimulator::simulateKeyPress(int virtualKey) const {
#ifdef Q_OS_WIN
    INPUT inputs[2];
    ZeroMemory(inputs, sizeof(inputs));

    inputs[0].type = INPUT_KEYBOARD;
    inputs[0].ki.wVk = static_cast<WORD>(virtualKey);

    inputs[1].type = INPUT_KEYBOARD;
    inputs[1].ki.wVk = static_cast<WORD>(virtualKey);
    inputs[1].ki.dwFlags = KEYEVENTF_KEYUP;

    return SendInput(2, inputs, sizeof(INPUT)) == 2;
#else
    Q_UNUSED(virtualKey)
    return false;
#endif
}
