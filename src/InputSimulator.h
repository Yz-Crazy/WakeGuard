#ifndef INPUTSIMULATOR_H
#define INPUTSIMULATOR_H

#include <QObject>

// 输入模拟器，负责封装 Windows SendInput 调用 / Input simulator responsible for wrapping Windows SendInput calls.
class InputSimulator : public QObject {
    Q_OBJECT

public:
    explicit InputSimulator(QObject *parent = 0);

    // 模拟鼠标微移 / Simulate a tiny mouse move.
    bool simulateMouseMove(int dx, int dy) const;

    // 模拟鼠标滚轮 / Simulate a mouse wheel action.
    bool simulateMouseWheel(int delta) const;

    // 模拟键盘按键 / Simulate a keyboard key press.
    bool simulateKeyPress(int virtualKey) const;
};

#endif // INPUTSIMULATOR_H
