# WakeGuard 类设计说明书

## 1. 文档目的

本文档用于说明 WakeGuard 项目中主要类与核心数据结构的职责、成员建议、交互关系、状态设计与后续扩展点，为代码实现和维护提供类级别的设计依据。

---

## 2. 类设计总览

当前项目核心类与结构如下：

```text
main.cpp
  └── MainWindow
        └── AppController
              ├── SettingsManager
              ├── StartupManager
              ├── IdleMonitor
              └── KeepAwakeEngine
                    └── InputSimulator

Types.h
  ├── AppSettings
  ├── KeepAwakeMode
  ├── MouseMoveMode
  ├── MouseWheelMode
  └── ControllerState
```

---

## 3. 数据结构设计

## 3.1 `KeepAwakeMode`

### 类型

- 枚举类型

### 作用

描述当前使用的防睡眠模式。

### 建议取值

- `Native`
- `MouseMove`
- `MouseWheel`
- `Keyboard`

### 设计说明

- 使用强类型枚举可以避免字符串判断带来的错误。
- 便于 `switch` 分支管理。

---

## 3.2 `MouseMoveMode`

### 类型

- 枚举类型

### 作用

描述鼠标微移的具体模式。

### 建议取值

- `LeftRight`
- `UpDown`
- `Diagonal`
- `Restore`

### 设计说明

- 将“方向”和“是否恢复原位”抽象成枚举选项。
- 后续可扩展 `Random` 模式。

---

## 3.3 `MouseWheelMode`

### 类型

- 枚举类型

### 作用

描述滚轮动作策略。

### 建议取值

- `Up`
- `Down`
- `Alternate`

### 设计说明

- `Alternate` 用于减少长期向单方向滚动造成的偏移影响。

---

## 3.4 `ControllerState`

### 类型

- 枚举类型

### 作用

表示当前程序运行状态。

### 建议取值

- `Stopped`
- `Monitoring`
- `Controlling`

### 设计说明

- 用于 UI 显示和控制器状态切换。
- 后续如果需要，可增加 `Error`、`Initializing` 等状态。

---

## 3.5 `AppSettings`

### 类型

- 结构体

### 作用

统一描述程序配置参数。

### 建议成员

- `bool enabled`
- `bool autoStart`
- `bool minimizeToTray`
- `int idleThresholdSeconds`
- `int actionIntervalSeconds`
- `KeepAwakeMode keepAwakeMode`
- `MouseMoveMode mouseMoveMode`
- `int mouseMovePixels`
- `MouseWheelMode mouseWheelMode`
- `int mouseWheelDelta`
- `int keyboardVirtualKey`

### 设计说明

- 所有模块共享同一份配置对象。
- 应提供默认构造，设置合理默认值。
- 后续新增设置时，应优先扩展该结构。

---

## 4. 核心类设计

## 4.1 `MainWindow`

### 文件

- `src/MainWindow.h`
- `src/MainWindow.cpp`

### 继承

- `QMainWindow`

### 核心职责

1. 创建主界面
2. 呈现当前状态与空闲时间
3. 接收用户配置输入
4. 将设置同步给 `AppController`
5. 管理托盘图标与托盘菜单
6. 控制主窗口显示、隐藏与退出行为

### 典型成员

- `AppController m_controller`
- `QLabel *m_statusValueLabel`
- `QLabel *m_idleValueLabel`
- `QComboBox *m_modeComboBox`
- `QSpinBox *m_idleThresholdSpinBox`
- `QSpinBox *m_actionIntervalSpinBox`
- `QComboBox *m_mouseMoveModeComboBox`
- `QSpinBox *m_mouseMovePixelsSpinBox`
- `QComboBox *m_mouseWheelModeComboBox`
- `QSpinBox *m_mouseWheelDeltaSpinBox`
- `QComboBox *m_keyboardKeyComboBox`
- `QCheckBox *m_autoStartCheckBox`
- `QCheckBox *m_minimizeToTrayCheckBox`
- `QSystemTrayIcon *m_trayIcon`
- `bool m_forceQuit`

### 主要方法建议

- `setupUi()`
- `setupConnections()`
- `setupTray()`
- `populateKeyboardKeys()`
- `applySettingsFromUi()`
- `loadSettingsToUi(const AppSettings &settings)`
- `updateStateText(const QString &text)`
- `updateIdleTime(qint64 milliseconds)`
- `updateModeControls()`
- `startMonitoring()`
- 停止按钮和托盘停止动作直接调用 `AppController::stop()`
- `restoreFromTray()`
- `minimizeToTray()`
- `quitApplication()`
- `closeEvent(QCloseEvent *event)`

### 类交互

- 向 `AppController` 发起启动、停止和设置变更请求
- 接收 `AppController` 发出的状态和空闲时间更新

### 设计原则

- 不直接操作 Windows API
- 不直接操作配置存储
- 不直接操作注册表

---

## 4.2 `AppController`

### 文件

- `src/AppController.h`
- `src/AppController.cpp`

### 继承

- `QObject`

### 核心职责

1. 作为程序总控
2. 管理运行状态机
3. 连接空闲检测、执行引擎、配置管理和 UI
4. 根据空闲状态决定是否接管
5. 用户恢复活动时停止接管

### 状态和接口

- `AppController` 持有当前配置、运行状态和一个每秒触发的定时器。
- `initialize()` 加载配置，`updateSettings(settings)`、`start(settings)` 和 `stop()` 共用一次提交与通知流程。
- `poll()` 采样后决定是否执行，`release()` 负责清理接管状态。
- `settingsChanged`、`stateTextChanged`、`idleTimeChanged` 和 `errorOccurred` 分别同步配置、状态、空闲时间和错误信息。

### 状态流转

- `Stopped -> Monitoring`
- `Monitoring -> Controlling`
- `Controlling -> Monitoring`
- `Monitoring -> Stopped`
- `Controlling -> Stopped`

### 设计原则

- 状态变化必须集中在控制器处理
- 配置同步必须经过控制器中转
- 任何“接管开始/结束”决策由控制器统一做出

---

## 4.3 IdleMonitor

`read()` 返回可选的 `InputSample`。采样失败时返回空值。该模块只负责读取时钟和最后输入时间。

## 4.4 KeepAwakeEngine

`performInput()` 根据配置生成一批模拟动作。`setNative()` 在 PowerRequest.cpp 中申请或释放持续唤醒请求。两个入口都向控制器报告执行结果。

## 4.5 InputSimulator

`send()` 把一批动作转换成带同一时间戳的 Windows 输入事件，并检查实际发送的数量。

## 4.6 SettingsManager

`load()` 和 `save()` 使用局部 QSettings 对象，共用键名和字段映射。加载时校验范围，异常配置禁止自动执行。开机启动项由 StartupManager 读取。

## 4.7 StartupManager

`isEnabled()` 比较当前用户 Run 项和当前程序路径。`setEnabled()` 对含空格的路径加引号，并在写入后核对结果。

## 5. 类之间的关系

## 5.1 主调用关系

```text
MainWindow
  └── AppController
        ├── SettingsManager
        ├── StartupManager
        ├── IdleMonitor
        └── KeepAwakeEngine
              └── InputSimulator
```

## 5.2 依赖关系说明

- `MainWindow` 依赖 `AppController`
- `AppController` 依赖：
  - `SettingsManager`
  - `StartupManager`
  - `IdleMonitor`
  - `KeepAwakeEngine`
- `KeepAwakeEngine` 依赖 `InputSimulator`
- 所有业务模块共享 `AppSettings`

---

## 6. 状态与时序设计

## 6.1 控制器状态时序

### 初始状态

- `Stopped`

### 启动后

- 进入 `Monitoring`

### 用户达到空闲阈值后

- 进入 `Controlling`

### 用户恢复活动后

- 回到 `Monitoring`

### 用户手动停止后

- 回到 `Stopped`

---

## 7. 类设计约束

1. `MainWindow` 不直接调用 Windows API。
2. `AppController` 统一负责状态机。
3. `IdleMonitor` 只负责检测，不负责策略判断。
4. `KeepAwakeEngine` 只负责执行，不负责接管时机判断。
5. `InputSimulator` 只负责输入模拟细节。
6. 所有配置统一通过 `AppSettings` 传递。

---

## 8. 后续可新增类建议

后续如果项目继续扩展，可考虑增加：

### 8.1 `LogManager`

职责：

- 记录运行日志
- 输出模式执行历史
- 记录错误信息

### 8.2 `ModeStrategy` 抽象层

职责：

- 把不同防睡眠模式抽象为独立策略类

适用时机：

- 当模式数量持续增长时

### 8.3 `NotificationManager`

职责：

- 管理托盘提示
- 管理错误弹窗和状态提示

### 8.4 `EnvironmentGuard`

职责：

- 管理平台兼容性判断
- 检查 Windows 支持情况
- 做版本或能力探测

---

## 9. 结论

WakeGuard 当前的类设计以“主窗口 + 控制器 + 能力模块”的结构组织，具有以下特点：

- 责任边界清晰
- 易于继续编码实现
- 方便后续扩展模式
- 有利于控制用户体验风险

该类设计已经能够支撑当前项目从骨架阶段逐步演进到可运行版本。
