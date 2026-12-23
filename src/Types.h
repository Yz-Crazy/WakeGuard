#ifndef TYPES_H
#define TYPES_H

#include <QString>
#include <tuple>

// 防睡眠动作模式枚举 / Enumeration of keep-awake action modes.
enum class KeepAwakeMode {
    Native = 0,
    MouseMove,
    MouseWheel,
    Keyboard,
    Combined
};

// 鼠标微移模式枚举 / Enumeration of mouse movement patterns.
enum class MouseMoveMode {
    LeftRight = 0,
    UpDown,
    Diagonal,
    Restore
};

// 鼠标滚轮模式枚举 / Enumeration of mouse wheel patterns.
enum class MouseWheelMode {
    Up = 0,
    Down,
    Alternate
};

// 应用状态枚举 / Enumeration of application runtime states.
enum class ControllerState {
    Stopped = 0,
    Monitoring,
    Controlling
};

// 应用配置结构 / Structure for all persisted application settings.
struct AppSettings {
    bool enabled = false;
    bool autoStart = false;
    bool minimizeToTray = true;
    int idleThresholdSeconds = 300;
    int actionIntervalSeconds = 60;
    KeepAwakeMode keepAwakeMode = KeepAwakeMode::Native;
    MouseMoveMode mouseMoveMode = MouseMoveMode::Restore;
    int mouseMovePixels = 1;
    MouseWheelMode mouseWheelMode = MouseWheelMode::Alternate;
    int mouseWheelDelta = 120;
    int keyboardVirtualKey = 0x87;
    bool combinedUseMouseMove = true;
    bool combinedUseMouseWheel = true;
    bool combinedUseKeyboard = true;

    bool hasAction() const {
        return keepAwakeMode != KeepAwakeMode::Combined
               || combinedUseMouseMove || combinedUseMouseWheel || combinedUseKeyboard;
    }

    bool operator==(const AppSettings &other) const;

private:
    auto fields() const {
        return std::tie(enabled, autoStart, minimizeToTray, idleThresholdSeconds, actionIntervalSeconds,
                        keepAwakeMode, mouseMoveMode, mouseMovePixels, mouseWheelMode, mouseWheelDelta,
                        keyboardVirtualKey, combinedUseMouseMove, combinedUseMouseWheel, combinedUseKeyboard);
    }
};

inline bool AppSettings::operator==(const AppSettings &other) const {
    return fields() == other.fields();
}

// 将模式转换为界面显示文本 / Convert mode enum to UI display text.
inline QString modeToDisplayText(KeepAwakeMode mode) {
    switch (mode) {
    case KeepAwakeMode::Native:
        return QString::fromUtf8("原生防睡眠 / Native keep-awake");
    case KeepAwakeMode::MouseMove:
        return QString::fromUtf8("鼠标滑动 / Mouse move");
    case KeepAwakeMode::MouseWheel:
        return QString::fromUtf8("鼠标滚动 / Mouse wheel");
    case KeepAwakeMode::Keyboard:
        return QString::fromUtf8("键盘操作 / Keyboard input");
    case KeepAwakeMode::Combined:
        return QString::fromUtf8("综合模式 / Combined mode");
    }

    return QString::fromUtf8("未知模式 / Unknown mode");
}

#endif // TYPES_H
