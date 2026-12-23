#include "KeepAwakeEngine.h"

#include <QtGlobal>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

// 构造防睡眠引擎 / Construct the keep-awake engine.
KeepAwakeEngine::KeepAwakeEngine(QObject *parent)
    : QObject(parent),
      m_inputSimulator(this),
      m_running(false),
      m_wheelAlternateDirection(false) {
    m_actionTimer.setInterval(m_settings.actionIntervalSeconds * 1000);
    connect(&m_actionTimer, SIGNAL(timeout()), this, SLOT(performAction()));
}

// 应用最新设置并更新动作周期 / Apply latest settings and update action interval.
void KeepAwakeEngine::applySettings(const AppSettings &settings) {
    m_settings = settings;
    m_actionTimer.setInterval(m_settings.actionIntervalSeconds * 1000);
}

// 开始防睡眠动作 / Start keep-awake actions.
void KeepAwakeEngine::start() {
    if (m_running) {
        return;
    }

    m_running = true;
    performAction();
    m_actionTimer.start();
}

// 停止防睡眠动作 / Stop keep-awake actions.
void KeepAwakeEngine::stop() {
    if (!m_running) {
        return;
    }

    m_running = false;
    m_actionTimer.stop();

#ifdef Q_OS_WIN
    // 恢复线程默认执行状态 / Restore the thread execution state to default.
    SetThreadExecutionState(ES_CONTINUOUS);
#endif
}

// 返回引擎是否正在运行 / Return whether the engine is running.
bool KeepAwakeEngine::isRunning() const {
    return m_running;
}

// 按照当前模式执行一次动作 / Perform one action according to current mode.
void KeepAwakeEngine::performAction() {
    switch (m_settings.keepAwakeMode) {
    case KeepAwakeMode::Native:
        performNativeMode();
        break;
    case KeepAwakeMode::MouseMove:
        performMouseMoveMode();
        break;
    case KeepAwakeMode::MouseWheel:
        performMouseWheelMode();
        break;
    case KeepAwakeMode::Keyboard:
        performKeyboardMode();
        break;
    case KeepAwakeMode::Combined:
        performCombinedMode();
        break;
    }
}

// 调用原生 Windows API 请求系统保持唤醒 / Use the native Windows API to request system wakefulness.
void KeepAwakeEngine::performNativeMode() {
#ifdef Q_OS_WIN
    SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED | ES_DISPLAY_REQUIRED);
#endif
}

// 发送极小鼠标位移，尽量减少干扰 / Send tiny mouse movement to minimize interference.
void KeepAwakeEngine::performMouseMoveMode() {
    const int pixels = m_settings.mouseMovePixels;

    switch (m_settings.mouseMoveMode) {
    case MouseMoveMode::LeftRight:
        m_inputSimulator.simulateMouseMove(pixels, 0);
        m_inputSimulator.simulateMouseMove(-pixels, 0);
        break;
    case MouseMoveMode::UpDown:
        m_inputSimulator.simulateMouseMove(0, pixels);
        m_inputSimulator.simulateMouseMove(0, -pixels);
        break;
    case MouseMoveMode::Diagonal:
        m_inputSimulator.simulateMouseMove(pixels, pixels);
        m_inputSimulator.simulateMouseMove(-pixels, -pixels);
        break;
    case MouseMoveMode::Restore:
        m_inputSimulator.simulateMouseMove(pixels, 0);
        m_inputSimulator.simulateMouseMove(-pixels, 0);
        break;
    }
}

// 发送鼠标滚轮动作，可支持交替方向 / Send mouse wheel input with optional alternating direction.
void KeepAwakeEngine::performMouseWheelMode() {
    int delta = m_settings.mouseWheelDelta;

    switch (m_settings.mouseWheelMode) {
    case MouseWheelMode::Up:
        delta = qAbs(delta);
        break;
    case MouseWheelMode::Down:
        delta = -qAbs(delta);
        break;
    case MouseWheelMode::Alternate:
        delta = m_wheelAlternateDirection ? qAbs(delta) : -qAbs(delta);
        m_wheelAlternateDirection = !m_wheelAlternateDirection;
        break;
    }

    m_inputSimulator.simulateMouseWheel(delta);
}

// 发送低干扰按键 / Send a low-impact keyboard key.
void KeepAwakeEngine::performKeyboardMode() {
    m_inputSimulator.simulateKeyPress(m_settings.keyboardVirtualKey);
}

// 按用户勾选综合执行多个子动作 / Execute multiple sub-actions according to combined-mode selections.
void KeepAwakeEngine::performCombinedMode() {
    if (m_settings.combinedUseMouseMove) {
        performMouseMoveMode();
    }

    if (m_settings.combinedUseMouseWheel) {
        performMouseWheelMode();
    }

    if (m_settings.combinedUseKeyboard) {
        performKeyboardMode();
    }
}
