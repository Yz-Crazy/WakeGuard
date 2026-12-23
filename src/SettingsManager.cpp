#include "SettingsManager.h"

#include <QSettings>

// 构造设置管理器 / Construct the settings manager.
SettingsManager::SettingsManager(QObject *parent)
    : QObject(parent) {
}

// 从持久化存储加载设置 / Load settings from persistent storage.
AppSettings SettingsManager::load() const {
    AppSettings appSettings;
    QSettings *settings = createSettings();

    appSettings.enabled = settings->value("general/enabled", appSettings.enabled).toBool();
    appSettings.autoStart = settings->value("general/autoStart", appSettings.autoStart).toBool();
    appSettings.minimizeToTray = settings->value("general/minimizeToTray", appSettings.minimizeToTray).toBool();
    appSettings.idleThresholdSeconds = settings->value("general/idleThresholdSeconds", appSettings.idleThresholdSeconds).toInt();
    appSettings.actionIntervalSeconds = settings->value("general/actionIntervalSeconds", appSettings.actionIntervalSeconds).toInt();
    appSettings.keepAwakeMode = static_cast<KeepAwakeMode>(settings->value("general/keepAwakeMode", static_cast<int>(appSettings.keepAwakeMode)).toInt());
    appSettings.mouseMoveMode = static_cast<MouseMoveMode>(settings->value("mouse/moveMode", static_cast<int>(appSettings.mouseMoveMode)).toInt());
    appSettings.mouseMovePixels = settings->value("mouse/movePixels", appSettings.mouseMovePixels).toInt();
    appSettings.mouseWheelMode = static_cast<MouseWheelMode>(settings->value("wheel/mode", static_cast<int>(appSettings.mouseWheelMode)).toInt());
    appSettings.mouseWheelDelta = settings->value("wheel/delta", appSettings.mouseWheelDelta).toInt();
    appSettings.keyboardVirtualKey = settings->value("keyboard/virtualKey", appSettings.keyboardVirtualKey).toInt();
    appSettings.combinedUseMouseMove = settings->value("combined/useMouseMove", appSettings.combinedUseMouseMove).toBool();
    appSettings.combinedUseMouseWheel = settings->value("combined/useMouseWheel", appSettings.combinedUseMouseWheel).toBool();
    appSettings.combinedUseKeyboard = settings->value("combined/useKeyboard", appSettings.combinedUseKeyboard).toBool();

    delete settings;
    return appSettings;
}

// 将设置写回持久化存储 / Save settings back to persistent storage.
void SettingsManager::save(const AppSettings &appSettings) {
    QSettings *settings = createSettings();

    settings->setValue("general/enabled", appSettings.enabled);
    settings->setValue("general/autoStart", appSettings.autoStart);
    settings->setValue("general/minimizeToTray", appSettings.minimizeToTray);
    settings->setValue("general/idleThresholdSeconds", appSettings.idleThresholdSeconds);
    settings->setValue("general/actionIntervalSeconds", appSettings.actionIntervalSeconds);
    settings->setValue("general/keepAwakeMode", static_cast<int>(appSettings.keepAwakeMode));
    settings->setValue("mouse/moveMode", static_cast<int>(appSettings.mouseMoveMode));
    settings->setValue("mouse/movePixels", appSettings.mouseMovePixels);
    settings->setValue("wheel/mode", static_cast<int>(appSettings.mouseWheelMode));
    settings->setValue("wheel/delta", appSettings.mouseWheelDelta);
    settings->setValue("keyboard/virtualKey", appSettings.keyboardVirtualKey);
    settings->setValue("combined/useMouseMove", appSettings.combinedUseMouseMove);
    settings->setValue("combined/useMouseWheel", appSettings.combinedUseMouseWheel);
    settings->setValue("combined/useKeyboard", appSettings.combinedUseKeyboard);

    settings->sync();
    delete settings;
}

// 创建 QSettings 实例 / Create a QSettings instance.
QSettings *SettingsManager::createSettings() const {
    return new QSettings("WakeGuard", "WakeGuard");
}
