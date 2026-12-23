#include "IdleMonitor.h"

#ifdef Q_OS_WIN
#include <windows.h>
#endif

// 构造空闲检测器并配置轮询间隔 / Construct the idle monitor and configure polling interval.
IdleMonitor::IdleMonitor(QObject *parent)
    : QObject(parent),
      m_lastIdleMilliseconds(0) {
    m_timer.setInterval(1000);
    connect(&m_timer, SIGNAL(timeout()), this, SLOT(updateIdleState()));
}

// 启动空闲检测 / Start idle monitoring.
void IdleMonitor::start() {
    m_lastIdleMilliseconds = queryIdleMilliseconds();
    m_timer.start();
}

// 停止空闲检测 / Stop idle monitoring.
void IdleMonitor::stop() {
    m_timer.stop();
    m_lastIdleMilliseconds = 0;
}

// 返回当前空闲毫秒数 / Return current idle milliseconds.
qint64 IdleMonitor::currentIdleMilliseconds() const {
    return m_lastIdleMilliseconds;
}

// 定时更新空闲状态 / Update idle state on each timer tick.
void IdleMonitor::updateIdleState() {
    const qint64 idleMilliseconds = queryIdleMilliseconds();

    // 如果空闲时间突然下降，说明用户重新操作了设备 / A drop in idle time means the user interacted again.
    if (idleMilliseconds < m_lastIdleMilliseconds) {
        emit userBecameActive();
    }

    m_lastIdleMilliseconds = idleMilliseconds;
    emit idleTimeChanged(m_lastIdleMilliseconds);
}

// 查询系统当前空闲时长 / Query the current idle duration from the operating system.
qint64 IdleMonitor::queryIdleMilliseconds() const {
#ifdef Q_OS_WIN
    LASTINPUTINFO inputInfo;
    inputInfo.cbSize = sizeof(LASTINPUTINFO);
    inputInfo.dwTime = 0;

    if (!GetLastInputInfo(&inputInfo)) {
        return 0;
    }

    const DWORD nowTick = GetTickCount();
    return static_cast<qint64>(nowTick - inputInfo.dwTime);
#else
    return 0;
#endif
}
