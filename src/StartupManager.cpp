#include "StartupManager.h"

#include <QDir>
#include <QSettings>
#include <QtGlobal>

// 构造开机启动管理器 / Construct the startup manager.
StartupManager::StartupManager(QObject *parent)
    : QObject(parent) {
}

// 判断当前用户自启动是否开启 / Check whether current-user auto start is enabled.
bool StartupManager::isEnabled() const {
#ifdef Q_OS_WIN
    QSettings registry("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run",
                       QSettings::NativeFormat);
    return registry.contains(registryValueName());
#else
    return false;
#endif
}

// 设置或取消当前用户自启动 / Enable or disable current-user auto start.
bool StartupManager::setEnabled(bool enabled, const QString &applicationPath) const {
#ifdef Q_OS_WIN
    QSettings registry("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run",
                       QSettings::NativeFormat);

    if (enabled) {
        // 为含空格的路径加引号，确保注册表启动命令可执行 / Quote paths with spaces so the registry startup command remains valid.
        registry.setValue(registryValueName(),
                          QString::fromUtf8("\"%1\"").arg(QDir::toNativeSeparators(applicationPath)));
    } else {
        registry.remove(registryValueName());
    }

    registry.sync();
    return registry.status() == QSettings::NoError;
#else
    Q_UNUSED(enabled)
    Q_UNUSED(applicationPath)
    return false;
#endif
}

// 返回注册表中的键名 / Return the registry value name.
QString StartupManager::registryValueName() const {
    return QString::fromUtf8("WakeGuard");
}
