#include "SettingsManager.h"
#include <QSettings>
#include <QTemporaryDir>
#include <QDebug>

#define CHECK(condition) do { if (!(condition)) { qCritical() << __LINE__ << #condition; return 1; } } while (false)

int main() {
    QTemporaryDir temp;
    CHECK(temp.isValid());
    const auto path = temp.filePath("settings.ini");
    QSettings store(path, QSettings::IniFormat);
    AppSettings s;
    CHECK(SettingsManager::loadFrom(store) == s);
    s.enabled = true;
    s.keepAwakeMode = KeepAwakeMode::Combined;
    s.keyboardVirtualKey = 0x7C;
    s.mouseMovePixels = 20;
    s.mouseWheelDelta = 960;
    s.actionIntervalSeconds = 1;
    s.idleThresholdSeconds = 86400;
    s.combinedUseMouseWheel = false;
    CHECK(SettingsManager::saveTo(store, s));
    CHECK(SettingsManager::loadFrom(QSettings(path, QSettings::IniFormat)) == s);
    store.setValue("general/actionIntervalSeconds", 0);
    store.setValue("general/keepAwakeMode", 99);
    store.setValue("mouse/movePixels", -1);
    store.setValue("keyboard/virtualKey", 65);
    store.setValue("wheel/delta", "oops");
    const auto repaired = SettingsManager::loadFrom(store);
    CHECK(!repaired.enabled && repaired.keepAwakeMode == KeepAwakeMode::Native);
    CHECK(repaired.actionIntervalSeconds == 60 && repaired.mouseMovePixels == 1);
    CHECK(repaired.keyboardVirtualKey == 0x87 && repaired.mouseWheelDelta == 120);
    s.combinedUseKeyboard = s.combinedUseMouseMove = false;
    CHECK(SettingsManager::saveTo(store, s));
    CHECK(!SettingsManager::loadFrom(store).enabled);
}
