#include "AppController.h"

#include <QCoreApplication>

// 构造主控制器并连接各模块 / Construct the main controller and connect all modules.
AppController::AppController(QObject *parent)
    : QObject(parent),
      m_state(ControllerState::Stopped) {
    connect(&m_idleMonitor, SIGNAL(idleTimeChanged(qint64)), this, SIGNAL(idleTimeChanged(qint64)));
    connect(&m_idleMonitor, SIGNAL(idleTimeChanged(qint64)), this, SLOT(onIdleTimeChanged(qint64)));
    connect(&m_idleMonitor, SIGNAL(userBecameActive()), this, SLOT(onUserBecameActive()));
}

// 初始化设置和运行状态 / Initialize settings and runtime state.
void AppController::initialize() {
    m_settings = m_settingsManager.load();
    m_settings.autoStart = m_startupManager.isEnabled();
    m_keepAwakeEngine.applySettings(m_settings);
    emit settingsChanged(m_settings);
    setState(m_settings.enabled ? ControllerState::Monitoring : ControllerState::Stopped);

    if (m_settings.enabled && isKeepAwakeSupported()) {
        m_idleMonitor.start();
    }
}

// 返回当前设置 / Return current settings.
AppSettings AppController::settings() const {
    return m_settings;
}

// 更新设置、保存设置，并同步到各模块 / Update, persist, and synchronize settings across modules.
void AppController::updateSettings(const AppSettings &settings) {
    m_settings = settings;

    // 先尝试同步开机启动状态，再根据实际结果回写 / Try to synchronize auto start first, then write back the actual result.
    const bool autoStartApplied = m_startupManager.setEnabled(m_settings.autoStart,
                                                              QCoreApplication::applicationFilePath());
    if (!autoStartApplied) {
        m_settings.autoStart = m_startupManager.isEnabled();
    }

    m_settingsManager.save(m_settings);
    m_keepAwakeEngine.applySettings(m_settings);

    emit settingsChanged(m_settings);

    if (!m_settings.enabled) {
        stop();
    } else if (m_state == ControllerState::Stopped) {
        start();
    }
}

// 启动监控状态 / Start the monitoring state.
void AppController::start() {
    if (!isKeepAwakeSupported()) {
        m_settings.enabled = false;
        m_settingsManager.save(m_settings);
        setState(ControllerState::Stopped);
        emit settingsChanged(m_settings);
        return;
    }

    m_settings.enabled = true;
    m_settingsManager.save(m_settings);
    m_keepAwakeEngine.applySettings(m_settings);
    m_idleMonitor.start();
    setState(ControllerState::Monitoring);
    emit settingsChanged(m_settings);
}

// 停止监控和接管动作 / Stop monitoring and keep-awake actions.
void AppController::stop() {
    m_keepAwakeEngine.stop();
    m_idleMonitor.stop();
    m_settings.enabled = false;
    m_settingsManager.save(m_settings);
    setState(ControllerState::Stopped);
    emit settingsChanged(m_settings);
}

// 获取当前状态文本 / Get the current state text.
QString AppController::stateText() const {
    return buildStateText(m_state);
}

// 返回当前状态枚举 / Return current state enum.
ControllerState AppController::state() const {
    return m_state;
}

// 返回当前平台是否支持实际防睡眠执行 / Return whether the current platform supports actual keep-awake execution.
bool AppController::isKeepAwakeSupported() const {
#ifdef Q_OS_WIN
    return true;
#else
    return false;
#endif
}

// 根据空闲时长决定是否接管 / Decide whether to take control based on idle time.
void AppController::onIdleTimeChanged(qint64 milliseconds) {
    if (!m_settings.enabled) {
        return;
    }

    if (milliseconds >= static_cast<qint64>(m_settings.idleThresholdSeconds) * 1000) {
        if (!m_keepAwakeEngine.isRunning()) {
            m_keepAwakeEngine.start();
            setState(ControllerState::Controlling);
        }
    } else if (m_keepAwakeEngine.isRunning()) {
        m_keepAwakeEngine.stop();
        setState(ControllerState::Monitoring);
    }
}

// 用户重新活动时立刻让出控制 / Release control immediately when the user becomes active again.
void AppController::onUserBecameActive() {
    if (m_keepAwakeEngine.isRunning()) {
        m_keepAwakeEngine.stop();
    }

    if (m_settings.enabled) {
        setState(ControllerState::Monitoring);
    }
}

// 设置状态并通知界面 / Set state and notify the UI.
void AppController::setState(ControllerState state) {
    if (m_state == state) {
        return;
    }

    m_state = state;
    emit stateTextChanged(buildStateText(m_state));
}

// 将状态转换为界面显示文本 / Convert state enum to a UI text string.
QString AppController::buildStateText(ControllerState state) const {
    const QString modeText = modeToDisplayText(m_settings.keepAwakeMode);

    switch (state) {
    case ControllerState::Stopped:
        return QString::fromUtf8("已停止 / Stopped");
    case ControllerState::Monitoring:
        return QString::fromUtf8("监控中（%1）/ Monitoring (%1)").arg(modeText);
    case ControllerState::Controlling:
        return QString::fromUtf8("已接管（%1）/ Controlling (%1)").arg(modeText);
    }

    return QString::fromUtf8("未知状态 / Unknown state");
}
