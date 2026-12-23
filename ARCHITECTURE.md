# WakeGuard 初始设计与架构说明

## 1. 项目背景 / Project Background

WakeGuard 是一个面向 Windows 的桌面防睡眠工具，目标是在 **尽量不影响用户正常体验** 的前提下，防止系统进入睡眠状态。

当前项目约束如下：

- UI 框架：Qt6 Widgets
- 语言标准：C++17
- 目标平台：Windows
- 当前开发环境：macOS 下编写，Windows 下运行与验证

本设计文档用于记录程序的**最初设计思路、模块划分、运行流程、关键技术选型和后续演进方向**。

---

## 2. 需求目标 / Requirements

### 2.1 功能需求

1. 使用 Qt6 做 UI 界面。
2. 使用 C++17 实现核心逻辑。
3. 支持模拟鼠标滑动，并可选择模式。
4. 支持模拟鼠标滚动，并可选择模式。
5. 支持模拟键盘操作，并可选择模式且允许设置指定按键。
6. 不能明显影响用户正常体验。
7. 只有当用户空闲达到指定时长后，程序才接管防睡眠动作。
8. 支持设置开机启动。
9. 支持最小化到系统托盘。

### 2.2 非功能需求

- 程序逻辑清晰，易于维护。
- Windows API 与 UI 层隔离。
- 配置可持久化。
- 后续可扩展更多策略，例如轮换模式、进程白名单、日志面板等。

---

## 3. 核心设计原则 / Core Design Principles

### 3.1 低干扰优先 / Low-interference first

这是整个程序最重要的原则。

设计要求：

- 用户正在操作电脑时，程序不应主动干预。
- 只有在用户空闲超过设定阈值后，程序才开始执行防睡眠动作。
- 一旦检测到用户重新活动，程序必须立刻停止模拟输入。

### 3.2 模块职责清晰 / Clear module responsibility

- 界面只负责展示和交互。
- 控制器负责状态协调。
- 输入模拟封装在独立模块中。
- Windows 平台特性集中处理，避免散落在 UI 层。

### 3.3 默认方案稳妥 / Safe default behavior

程序默认推荐使用原生防睡眠方式，而不是直接模拟输入。

推荐默认模式：

- `Native keep-awake`

原因：

- 对用户几乎无感。
- 不移动鼠标。
- 不触发前台应用误操作。
- 更适合长期运行。

---

## 4. 总体架构 / Overall Architecture

程序采用分层结构：

```text
+--------------------------------------------------+
| MainWindow (Qt6 UI / Tray / User interaction)    |
+--------------------------------------------------+
| AppController (State coordination / Orchestration)|
+--------------------------------------------------+
| IdleMonitor | KeepAwakeEngine | SettingsManager  |
| StartupManager | InputSimulator                  |
+--------------------------------------------------+
| Windows API / Qt Core / QSettings / SendInput    |
+--------------------------------------------------+
```

### 4.1 架构说明

- `MainWindow`：负责界面显示、参数编辑、托盘菜单和窗口行为。
- `AppController`：负责总控、状态机、模块连接。
- `IdleMonitor`：负责检测用户空闲时长。
- `KeepAwakeEngine`：负责执行防睡眠动作。
- `InputSimulator`：负责封装 `SendInput()`。
- `SettingsManager`：负责配置持久化。
- `StartupManager`：负责开机启动设置。

---

## 5. 当前代码结构 / Current Code Structure

```text
WakeGuard/
├── CMakeLists.txt
├── main.cpp
└── src/
    ├── Types.h
    ├── MainWindow.h
    ├── MainWindow.cpp
    ├── AppController.h
    ├── AppController.cpp
    ├── IdleMonitor.h
    ├── IdleMonitor.cpp
    ├── KeepAwakeEngine.h
    ├── KeepAwakeEngine.cpp
    ├── InputSimulator.h
    ├── InputSimulator.cpp
    ├── PowerRequest.cpp
    ├── SettingsManager.h
    ├── SettingsManager.cpp
    ├── StartupManager.h
    └── StartupManager.cpp
```

---

## 6. 模块设计 / Module Design

## 6.1 `main.cpp`

职责：

- 创建 `QApplication`。
- 初始化主窗口。
- 启动 Qt 事件循环。

说明：

- 是程序入口。
- 不承载业务逻辑。

---

## 6.2 `MainWindow`

文件：

- `src/MainWindow.h`
- `src/MainWindow.cpp`

职责：

- 创建主界面。
- 展示运行状态与空闲时长。
- 让用户设置模式、阈值、按键、托盘行为等。
- 管理托盘图标和托盘菜单。
- 处理最小化到托盘、显示主窗口、退出程序等交互。

主要界面内容：

- 当前状态
- 当前空闲时间
- 防睡眠模式选择
- 空闲阈值设置
- 动作执行周期设置
- 鼠标滑动模式与像素设置
- 鼠标滚轮模式与增量设置
- 键盘按键设置
- 开机启动
- 最小化到托盘
- 启动 / 停止 / 应用按钮

设计原则：

- `MainWindow` 不直接调用 `SendInput()`。
- `MainWindow` 不直接操作注册表。
- 所有控制逻辑由 `AppController` 调度。

---

## 6.3 `AppController`

文件：

- `src/AppController.h`
- `src/AppController.cpp`

职责：

- 作为程序总控。
- 连接 UI、空闲检测、防睡眠引擎、设置持久化和开机启动。
- 维护程序运行状态。
- 根据空闲时间决定何时接管与何时释放控制。

建议状态：

- `Stopped`：未运行。
- `Monitoring`：正在监控用户空闲状态。
- `Controlling`：已接管，正在执行防睡眠动作。

核心逻辑：

- 用户未空闲到阈值时，只监控。
- 空闲达到阈值后，启动 `KeepAwakeEngine`。
- 用户重新活动后，停止 `KeepAwakeEngine`。

---

## 6.4 `IdleMonitor`

文件：

- `src/IdleMonitor.h`
- `src/IdleMonitor.cpp`

职责：

- 轮询系统最后输入时间。
- 计算用户已经空闲了多久。
- 当检测到用户恢复操作时通知控制器。

实现方式：

- 控制器使用一个 `QTimer` 每秒采样一次。
- Windows 下通过 `GetLastInputInfo()` 获取最后输入时间。
- 使用系统 tick 计算空闲毫秒数。

设计原因：

- 逻辑轻量，不需要额外线程。
- 1 秒轮询频率已经足够。

---

## 6.5 `KeepAwakeEngine`

文件：

- `src/KeepAwakeEngine.h`
- `src/KeepAwakeEngine.cpp`

职责：

- 按当前模式执行防睡眠动作。
- 控制动作的启动与停止。
- 由控制器统一管理动作执行周期。

支持模式：

1. `Native`
2. `MouseMove`
3. `MouseWheel`
4. `Keyboard`
5. `Combined`

内部机制：

- 原生请求持续到释放，模拟动作按周期批量执行。
- 不关心界面，只关心配置和执行。

---

## 6.6 `InputSimulator`

文件：

- `src/InputSimulator.h`
- `src/InputSimulator.cpp`

职责：

- 封装 Windows `SendInput()` 调用。
- 提供统一输入模拟接口。

提供的能力：

- 鼠标移动
- 鼠标滚轮
- 键盘按键按下与释放

设计价值：

- Windows 输入模拟逻辑集中，便于维护。
- 后续如果要增加更细的安全策略，也只需调整这一层。

---

## 6.7 `SettingsManager`

文件：

- `src/SettingsManager.h`
- `src/SettingsManager.cpp`

职责：

- 持久化应用设置。
- 在启动时加载设置。
- 在用户修改后保存设置。

实现方式：

- 使用 `QSettings`。

持久化内容包括：

- 是否启用
- 是否开机启动
- 是否最小化到托盘
- 空闲阈值
- 动作周期
- 防睡眠模式
- 鼠标滑动模式与位移像素
- 鼠标滚轮模式与滚动增量
- 键盘虚拟键值

---

## 6.8 `StartupManager`

文件：

- `src/StartupManager.h`
- `src/StartupManager.cpp`

职责：

- 设置当前用户开机启动。
- 检查是否已设置开机启动。

实现方式：

- Windows 注册表：
  - `HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Run`

设计说明：

- 只处理当前用户级别，不要求管理员权限。
- 写入程序路径时为路径加引号，避免空格路径导致启动失败。

---

## 7. 配置模型 / Configuration Model

文件：

- `src/Types.h`

配置结构 `AppSettings` 统一描述程序运行参数。

典型字段：

- `enabled`
- `autoStart`
- `minimizeToTray`
- `idleThresholdSeconds`
- `actionIntervalSeconds`
- `keepAwakeMode`
- `mouseMoveMode`
- `mouseMovePixels`
- `mouseWheelMode`
- `mouseWheelDelta`
- `keyboardVirtualKey`

设计目的：

- 所有模块共享同一份结构。
- 避免 UI 和控制逻辑之间散落大量临时变量或字符串判断。

---

## 8. 防睡眠策略设计 / Keep-awake Strategy Design

## 8.1 原生防睡眠模式 / Native Mode

推荐作为默认模式。

技术方案：

- `SetThreadExecutionState(...)`

优点：

- 对用户干扰最小。
- 不会造成鼠标漂移。
- 不会误触前台应用。

适用场景：

- 长时间挂机
- 以稳定性为优先

---

## 8.2 鼠标滑动模式 / Mouse Move Mode

支持模式：

- 左右微移
- 上下微移
- 对角微移
- 移动后恢复

设计要求：

- 位移应很小。
- 最好成对恢复，例如 `+1` 后再 `-1`。

目的：

- 尽量减少对用户视觉与前台应用的影响。

---

## 8.3 鼠标滚轮模式 / Mouse Wheel Mode

支持模式：

- 向上滚动
- 向下滚动
- 交替滚动

设计要求：

- 滚动幅度不能太大。
- 默认建议采用较小增量。

风险说明：

- 滚轮更容易影响文档、网页、列表类界面。
- 所以必须在用户空闲后才触发。

---

## 8.4 键盘模式 / Keyboard Mode

支持：

- 发送指定虚拟键。

默认推荐：

- `F24`

原因：

- 较少被常见应用占用。
- 干扰相对较低。

不建议作为默认键：

- `Enter`
- `Space`
- `Ctrl`
- `Alt`
- 字母数字主键

---

## 9. 用户体验保障 / User Experience Protection

为了满足“不能影响用户正常体验”，程序必须遵守以下规则：

1. **仅在用户空闲达到阈值后接管。**
2. **用户恢复活动后立即停止。**
3. **默认优先推荐原生模式。**
4. **鼠标动作尽量微小且可恢复。**
5. **键盘默认使用低冲突功能键。**
6. **不做高频动作轰炸。**

建议默认参数：

- 空闲阈值：300 秒
- 动作周期：60 秒
- 默认模式：Native
- 默认键盘键：F24

---

## 10. 系统托盘与窗口行为 / Tray and Window Behavior

### 10.1 托盘功能

程序支持最小化到系统托盘。

托盘菜单建议包含：

- 显示主窗口
- 启动
- 停止
- 退出

### 10.2 窗口行为

- 如果用户启用了“最小化到托盘”，关闭窗口时不立即退出。
- 程序隐藏到托盘继续运行。
- 双击托盘图标或点击菜单可恢复窗口。

设计目的：

- 减少常驻工具对桌面的打扰。
- 保持后台稳定运行。

---

## 11. 关键运行流程 / Key Runtime Flow

```text
程序启动
  ↓
加载配置
  ↓
初始化主窗口、托盘、控制器
  ↓
若启用监控，控制器开始定时读取空闲时长
  ↓
持续检查用户空闲时间
  ↓
若空闲时间 < 阈值
    保持 Monitoring
若空闲时间 >= 阈值
    启动 KeepAwakeEngine
    进入 Controlling
  ↓
持续保持原生请求，或按设定周期执行模拟动作
  ↓
若用户恢复活动
    立即停止 KeepAwakeEngine
    返回 Monitoring
```

---

## 12. 关键技术点 / Key Technologies

### 12.1 Qt6

用途：

- 窗口界面
- 信号槽通信
- 定时器
- 配置持久化
- 系统托盘

### 12.2 Windows API

用途：

- `GetLastInputInfo()`：检测最后输入时间
- `SendInput()`：模拟鼠标和键盘
- `SetThreadExecutionState()`：请求系统保持唤醒

---

## 13. 当前阶段定位 / Current Project Stage

当前代码定位为：

- **项目骨架 / Architecture skeleton**

它已经具备：

- 主体模块划分
- 核心接口结构
- 基础 UI 组织
- 设置与托盘框架
- Windows API 入口封装

后续仍需在 Windows + Qt6 环境下重点验证：

- Qt 工程构建与链接
- 元对象系统（moc）相关细节
- 托盘图标表现
- 输入模拟的实际系统行为
- 各模式的体验边界

---

## 14. 后续演进建议 / Future Improvements

后续可以继续增强的方向：

1. 增加日志面板。
2. 增加轮换模式或混合模式。
3. 增加指定进程白名单/黑名单。
4. 增加锁屏场景处理。
5. 增加更细的错误提示和状态反馈。
6. 增加更完整的 Windows 专项适配。
7. 提供 `.ui` 版界面或更精细的 UI 风格。

---

## 15. 结论 / Conclusion

WakeGuard 的初始设计以以下目标为中心：

- **稳定**
- **低干扰**
- **易扩展**
- **Qt6 + C++17 + Windows API 分层清晰**

程序的核心思想不是“持续粗暴地模拟输入”，而是：

> **只有在用户真正空闲后才接管，并且用户一旦恢复操作就立即让出控制。**

这也是整个架构设计的根本出发点。
