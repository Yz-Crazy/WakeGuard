#include "AppController.h"

AppController::AppController(QObject *parent) : QObject(parent) {
    m_timer.setInterval(1000);
    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, &AppController::poll);
}

AppController::~AppController() {
    release();
}

void AppController::initialize() {
    m_settings = SettingsManager::load();
    m_settings.autoStart = StartupManager::isEnabled();
    if (!isKeepAwakeSupported()) m_settings.enabled = false;
    publishSettings();
}

void AppController::updateSettings(AppSettings settings) {
    if (m_state != ControllerState::Stopped) return;
    settings.enabled = false;
    commitSettings(settings);
}

void AppController::start(AppSettings settings) {
    if (!isKeepAwakeSupported() || m_state != ControllerState::Stopped) return;
    if (m_nativeHeld && !release()) {
        emit errorOccurred(tr("无法释放上次防睡眠请求，请退出程序 / Could not release power request. Quit WakeGuard."));
        return;
    }
    settings.enabled = true;
    commitSettings(settings);
}

void AppController::stop() {
    if (m_state == ControllerState::Stopped) return;
    m_timer.stop();
    const bool released = release();
    auto settings = m_settings;
    settings.enabled = false;
    commitSettings(settings);
    emit idleTimeChanged(0);
    if (!released)
        emit errorOccurred(tr("未能释放防睡眠请求，请退出程序 / Could not release power request. Quit WakeGuard."));
}

void AppController::commitSettings(AppSettings settings) {
    if (!settings.hasAction()) {
        emit errorOccurred(tr("请至少选择一个动作 / Select at least one action"));
        return;
    }
    const bool startupFailed = settings.autoStart != m_settings.autoStart
                               && !StartupManager::setEnabled(settings.autoStart);
    if (startupFailed) settings.autoStart = StartupManager::isEnabled();
    m_settings = settings;
    const bool saved = SettingsManager::save(m_settings);
    publishSettings();
    if (startupFailed) emit errorOccurred(tr("开机启动设置失败 / Could not update startup setting"));
    if (!saved) emit errorOccurred(tr("设置未能保存 / Could not save settings"));
}

void AppController::publishSettings() {
    if (m_settings.enabled) m_timer.start();
    setState(m_settings.enabled ? ControllerState::Monitoring : ControllerState::Stopped);
    emit settingsChanged(m_settings);
}

bool AppController::release() {
    m_ownInput.reset();
    m_nextAction = 0;
    m_alternate = false;
    if (m_nativeHeld) m_nativeHeld = !KeepAwakeEngine::setNative(false);
    return !m_nativeHeld;
}

void AppController::fail(const QString &message) {
    stop();
    emit errorOccurred(message);
}

void AppController::poll() {
    if (m_state == ControllerState::Stopped) return;
    const auto sample = IdleMonitor::read();
    if (!sample) {
        fail(tr("读取空闲时间失败 / Could not read idle time"));
        return;
    }
    // Match only our last successful batch. Even an input one tick later is user activity.
    const bool own = m_ownInput && sample->lastInput == *m_ownInput;
    const quint64 idle = own ? sample->now - m_lastUserInput : sample->idleMs();
    if (!own) m_lastUserInput = sample->now - idle;
    emit idleTimeChanged(qint64(idle));

    if (idle < quint64(m_settings.idleThresholdSeconds) * 1000) {
        if (m_state == ControllerState::Controlling) {
            if (!release()) {
                fail(tr("释放防睡眠请求失败 / Could not release power request"));
                return;
            }
            setState(ControllerState::Monitoring);
        }
        return;
    }

    if (m_settings.keepAwakeMode == KeepAwakeMode::Native) {
        if (m_nativeHeld) return;
        m_nativeHeld = KeepAwakeEngine::setNative(true);
        if (!m_nativeHeld) {
            fail(tr("系统拒绝防睡眠请求 / Power request failed"));
            return;
        }
    } else {
        if (sample->now < m_nextAction) return;
        const quint32 tick = quint32(sample->now);
        if (!tick) return; // Zero asks Windows to choose the event timestamp.
        if (!KeepAwakeEngine::performInput(m_settings, m_alternate, tick)) {
            fail(tr("模拟输入失败 / Could not send input"));
            return;
        }
        m_ownInput = tick;
        m_alternate = !m_alternate;
        m_nextAction = sample->now + quint64(m_settings.actionIntervalSeconds) * 1000;
    }
    setState(ControllerState::Controlling);
}

void AppController::setState(ControllerState state) {
    m_state = state;
    if (state == ControllerState::Stopped) {
        emit stateTextChanged(tr("已停止 / Stopped"));
        return;
    }
    const QString mode = modeToDisplayText(m_settings.keepAwakeMode);
    emit stateTextChanged(state == ControllerState::Monitoring
                          ? tr("监控中 / Monitoring (%1)").arg(mode)
                          : tr("已接管 / Controlling (%1)").arg(mode));
}
