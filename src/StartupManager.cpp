#include "StartupManager.h"

#include <QCoreApplication>
#include <QDir>
#include <QSettings>

#ifdef Q_OS_WIN
namespace {
const QString runKey = QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run");
const QString name = QStringLiteral("WakeGuard");

QString startupCommand() {
    return QStringLiteral("\"%1\"").arg(QDir::toNativeSeparators(QCoreApplication::applicationFilePath()));
}
}
#endif

bool StartupManager::isEnabled() {
#ifdef Q_OS_WIN
    QSettings registry(runKey, QSettings::NativeFormat);
    return registry.value(name).toString().compare(startupCommand(), Qt::CaseInsensitive) == 0;
#else
    return false;
#endif
}

bool StartupManager::setEnabled(bool enabled) {
#ifdef Q_OS_WIN
    QSettings registry(runKey, QSettings::NativeFormat);
    if (enabled)
        registry.setValue(name, startupCommand());
    else
        registry.remove(name);
    registry.sync();
    return registry.status() == QSettings::NoError && isEnabled() == enabled;
#else
    Q_UNUSED(enabled)
    return false;
#endif
}
