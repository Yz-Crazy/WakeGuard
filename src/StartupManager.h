#ifndef STARTUPMANAGER_H
#define STARTUPMANAGER_H

#include <QObject>
#include <QString>

// 开机启动管理器，负责设置当前用户的自启动项 / Startup manager responsible for current-user auto start registration.
class StartupManager : public QObject {
    Q_OBJECT

public:
    explicit StartupManager(QObject *parent = 0);

    // 检查是否已经启用开机启动 / Check whether auto start is enabled.
    bool isEnabled() const;

    // 设置或取消开机启动 / Enable or disable auto start.
    bool setEnabled(bool enabled, const QString &applicationPath) const;

private:
    // 返回注册表项名称 / Return the registry value name.
    QString registryValueName() const;
};

#endif // STARTUPMANAGER_H
