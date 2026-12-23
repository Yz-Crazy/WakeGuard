#ifndef TYPES_H
#define TYPES_H

#include <QString>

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
    bool enabled;
    bool autoStart;
    bool minimizeToTray;
    int idleThresholdSeconds;
    int actionIntervalSeconds;
    KeepAwakeMode keepAwakeMode;
    MouseMoveMode mouseMoveMode;
    int mouseMovePixels;
    MouseWheelMode mouseWheelMode;
    int mouseWheelDelta;
    int keyboardVirtualKey;
    bool combinedUseMouseMove;
    bool combinedUseMouseWheel;
    bool combinedUseKeyboard;

    AppSettings()
        : enabled(false),
          autoStart(false),
          minimizeToTray(true),
          idleThresholdSeconds(300),
          actionIntervalSeconds(60),
          keepAwakeMode(KeepAwakeMode::Native),
          mouseMoveMode(MouseMoveMode::Restore),
          mouseMovePixels(1),
          mouseWheelMode(MouseWheelMode::Alternate),
          mouseWheelDelta(120),
          keyboardVirtualKey(0x87),
          combinedUseMouseMove(true),
          combinedUseMouseWheel(true),
          combinedUseKeyboard(true) {
    }
};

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
