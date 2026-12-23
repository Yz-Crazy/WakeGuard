#ifndef KEEPAWAKEENGINE_H
#define KEEPAWAKEENGINE_H

#include <QObject>
#include <QTimer>

#include "InputSimulator.h"
#include "Types.h"

// 防睡眠引擎，负责按固定周期执行接管动作 / Keep-awake engine responsible for performing control actions on a fixed interval.
class KeepAwakeEngine : public QObject {
    Q_OBJECT

public:
    explicit KeepAwakeEngine(QObject *parent = 0);

    // 应用最新配置 / Apply the latest application settings.
    void applySettings(const AppSettings &settings);

    // 开始执行防睡眠动作 / Start keep-awake actions.
    void start();

    // 停止执行防睡眠动作 / Stop keep-awake actions.
    void stop();

    // 查询当前是否正在运行 / Check whether the engine is currently running.
    bool isRunning() const;

private slots:
    // 执行一次周期动作 / Execute one periodic action.
    void performAction();

private:
    // 执行原生防睡眠模式 / Execute native keep-awake mode.
    void performNativeMode();

    // 执行鼠标微移模式 / Execute mouse movement mode.
    void performMouseMoveMode();

    // 执行鼠标滚轮模式 / Execute mouse wheel mode.
    void performMouseWheelMode();

    // 执行键盘模拟模式 / Execute keyboard simulation mode.
    void performKeyboardMode();

    // 执行综合模式 / Execute combined mode.
    void performCombinedMode();

    QTimer m_actionTimer;
    AppSettings m_settings;
    InputSimulator m_inputSimulator;
    bool m_running;
    bool m_wheelAlternateDirection;
};

#endif // KEEPAWAKEENGINE_H
