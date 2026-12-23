#pragma once

#include <QObject>
#include <QTimer>

#include "IdleMonitor.h"
#include "KeepAwakeEngine.h"
#include "SettingsManager.h"
#include "StartupManager.h"

class AppController : public QObject {
    Q_OBJECT
public:
    explicit AppController(QObject *parent = nullptr);
    ~AppController() override;

    void initialize();
    const AppSettings &settings() const { return m_settings; }
    ControllerState state() const { return m_state; }
    bool isKeepAwakeSupported() const { return IdleMonitor::supported(); }
    void updateSettings(AppSettings settings);
    void start(AppSettings settings);
    void stop();

signals:
    void settingsChanged(const AppSettings &settings);
    void stateTextChanged(const QString &text);
    void idleTimeChanged(qint64 milliseconds);
    void errorOccurred(const QString &text);

private slots:
    void poll();

private:
    void commitSettings(AppSettings settings);
    void publishSettings();
    void setState(ControllerState state);
    bool release();
    void fail(const QString &message);

    QTimer m_timer;
    AppSettings m_settings;
    ControllerState m_state = ControllerState::Stopped;
    quint64 m_nextAction = 0;
    quint64 m_lastUserInput = 0;
    std::optional<quint32> m_ownInput;
    bool m_alternate = false;
    bool m_nativeHeld = false;
};
