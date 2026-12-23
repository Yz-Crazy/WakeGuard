#include "SettingsManager.h"

#include <QSettings>
#include <type_traits>

namespace {
template<class Settings, class Visit>
void visitFields(Settings &s, Visit visit) {
    visit("general/enabled", s.enabled, 0, 1);
    visit("general/minimizeToTray", s.minimizeToTray, 0, 1);
    visit("general/idleThresholdSeconds", s.idleThresholdSeconds, 5, 86400);
    visit("general/actionIntervalSeconds", s.actionIntervalSeconds, 1, 86400);
    visit("general/keepAwakeMode", s.keepAwakeMode, 0, int(KeepAwakeMode::Combined));
    visit("mouse/moveMode", s.mouseMoveMode, 0, int(MouseMoveMode::Restore));
    visit("mouse/movePixels", s.mouseMovePixels, 1, 20);
    visit("wheel/mode", s.mouseWheelMode, 0, int(MouseWheelMode::Alternate));
    visit("wheel/delta", s.mouseWheelDelta, 120, 960);
    visit("keyboard/virtualKey", s.keyboardVirtualKey, 0x7C, 0x87);
    visit("combined/useMouseMove", s.combinedUseMouseMove, 0, 1);
    visit("combined/useMouseWheel", s.combinedUseMouseWheel, 0, 1);
    visit("combined/useKeyboard", s.combinedUseKeyboard, 0, 1);
}
}

AppSettings SettingsManager::loadFrom(const QSettings &store) {
    AppSettings s;
    bool valid = true;
    visitFields(s, [&](const char *key, auto &field, int low, int high) {
        if (!store.contains(key)) return;
        using T = std::decay_t<decltype(field)>;
        const QString text = store.value(key).toString();
        if constexpr (std::is_same_v<T, bool>) {
            if (text == "true" || text == "false") {
                field = text == "true";
                return;
            }
        }
        bool ok;
        const int value = text.toInt(&ok);
        if (ok && value >= low && value <= high)
            field = static_cast<T>(value);
        else
            valid = false;
    });
    if (!valid || !s.hasAction()) s.enabled = false;
    return s;
}

bool SettingsManager::saveTo(QSettings &store, const AppSettings &s) {
    visitFields(s, [&](const char *key, auto field, int, int) {
        if constexpr (std::is_enum_v<decltype(field)>)
            store.setValue(key, int(field));
        else
            store.setValue(key, field);
    });
    store.sync();
    return store.status() == QSettings::NoError;
}

AppSettings SettingsManager::load() {
    QSettings store;
    return loadFrom(store);
}

bool SettingsManager::save(const AppSettings &settings) {
    QSettings store;
    return saveTo(store, settings);
}
