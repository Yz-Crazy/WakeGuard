#ifndef APPCONTROLLER_H
#define APPCONTROLLER_H

#include <QObject>
#include <QString>

#include "IdleMonitor.h"
#include "KeepAwakeEngine.h"
#include "SettingsManager.h"
#include "StartupManager.h"
#include "Types.h"

// 主控制器，负责连接界面、配置、空闲检测和执行引擎 / Main controller responsible for wiring UI, settings, idle detection, and execution engine.
class AppController : public QObject {
    Q_OBJECT

public:
    explicit AppController(QObject *parent = 0);

    // 加载初始设置 / Load initial settings.
    void initialize();

    // 读取当前设置 / Get current settings.
    AppSettings settings() const;

    // 应用并保存设置 / Apply and persist settings.
    void updateSettings(const AppSettings &settings);

    // 启动监控流程 / Start monitoring workflow.
    void start();

    // 停止监控流程 / Stop monitoring workflow.
    void stop();

    // 获取当前状态文本 / Get current state text.
    QString stateText() const;

    // 返回当前运行状态 / Return current runtime state.
    ControllerState state() const;

    // 返回当前平台是否支持实际防睡眠执行 / Return whether the current platform supports actual keep-awake execution.
    bool isKeepAwakeSupported() const;

signals:
    // 当设置变化时通知界面 / Notify UI when settings changed.
    void settingsChanged(const AppSettings &settings);

    // 当状态文本变化时通知界面 / Notify UI when state text changed.
    void stateTextChanged(const QString &text);

    // 当空闲时间变化时通知界面 / Notify UI when idle time changed.
    void idleTimeChanged(qint64 milliseconds);

private slots:
    // 响应空闲时间变化 / React to idle time updates.
    void onIdleTimeChanged(qint64 milliseconds);

    // 响应用户重新活动 / React when the user becomes active again.
    void onUserBecameActive();

private:
    // 更新运行状态并通知界面 / Update runtime state and notify the UI.
    void setState(ControllerState state);

    // 根据状态生成显示文本 / Build display text from runtime state.
    QString buildStateText(ControllerState state) const;

    SettingsManager m_settingsManager;
    StartupManager m_startupManager;
    IdleMonitor m_idleMonitor;
    KeepAwakeEngine m_keepAwakeEngine;
    AppSettings m_settings;
    ControllerState m_state;
};

#endif // APPCONTROLLER_H
