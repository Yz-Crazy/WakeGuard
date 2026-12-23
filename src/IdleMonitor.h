#ifndef IDLEMONITOR_H
#define IDLEMONITOR_H

#include <QObject>
#include <QTimer>

// 空闲检测器，负责轮询用户最后输入时间 / Idle monitor responsible for polling the user's last input time.
class IdleMonitor : public QObject {
    Q_OBJECT

public:
    explicit IdleMonitor(QObject *parent = 0);

    // 启动监控 / Start monitoring idle state.
    void start();

    // 停止监控 / Stop monitoring idle state.
    void stop();

    // 获取当前空闲毫秒数 / Get current idle milliseconds.
    qint64 currentIdleMilliseconds() const;

signals:
    // 空闲时长变化信号 / Signal emitted when idle duration changes.
    void idleTimeChanged(qint64 milliseconds);

    // 用户恢复活动信号 / Signal emitted when user becomes active again.
    void userBecameActive();

private slots:
    // 定时刷新空闲状态 / Periodically refresh idle state.
    void updateIdleState();

private:
    // 查询系统空闲时长 / Query idle time from the operating system.
    qint64 queryIdleMilliseconds() const;

    QTimer m_timer;
    qint64 m_lastIdleMilliseconds;
};

#endif // IDLEMONITOR_H
