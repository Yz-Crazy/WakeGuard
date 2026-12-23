# WakeGuard 技术设计说明书

## 1. 文档目的

本文档用于说明 WakeGuard 的技术方案、系统架构、关键模块、数据模型、运行流程、Windows API 使用方式、风险控制措施以及后续实现注意事项。

---

## 2. 技术目标

WakeGuard 技术设计的核心目标如下：

1. 使用 Qt5 Widgets 构建桌面图形界面。
2. 使用 C++11 实现控制逻辑与核心模块。
3. 使用 Windows API 实现空闲检测、输入模拟和原生防睡眠。
4. 将 UI、控制器、平台能力、配置持久化分层解耦。
5. 优先保证“低干扰”和“可维护性”。

---

## 3. 技术选型

## 3.1 开发语言

- C++11

选择原因：

- 满足项目约束。
- 足以支撑 Qt5 与 Windows API 的调用需求。
- 兼顾可读性与兼容性。

## 3.2 UI 框架

- Qt5 Widgets

选择原因：

- 适合传统桌面工具。
- 托盘、窗口、表单控件、信号槽机制成熟。
- 与 C++11 结合稳定。

## 3.3 构建系统

- CMake

选择原因：

- 便于跨平台维护工程结构。
- 容易与 CLion / Qt Creator 配合。
- 可通过 `AUTOMOC` 等机制支持 Qt 元对象系统。

## 3.4 系统调用

- Windows API

核心 API：

- `GetLastInputInfo()`：获取最后输入时间
- `SendInput()`：模拟鼠标和键盘输入
- `SetThreadExecutionState()`：请求系统保持唤醒

## 3.5 配置持久化

- `QSettings`

选择原因：

- 与 Qt 集成度高
- 使用简单
- Windows 下可自然适配本地配置存储和注册表访问

---

## 4. 系统总体架构

## 4.1 分层架构

```text
+-----------------------------------------------------------+
| MainWindow                                                |
| Qt UI / Tray / Form controls / User interaction           |
+-----------------------------------------------------------+
| AppController                                             |
| Runtime state coordination / Settings orchestration       |
+-----------------------------------------------------------+
| IdleMonitor | KeepAwakeEngine | SettingsManager           |
| StartupManager | InputSimulator                           |
+-----------------------------------------------------------+
| Qt Core + Windows API + QSettings + Registry + SendInput  |
+-----------------------------------------------------------+
```

## 4.2 分层职责

### UI 层

负责：

- 用户界面显示
- 参数编辑
- 托盘交互
- 状态可视化

### 控制层

负责：

- 系统运行状态协调
- 配置同步
- 接管与释放控制逻辑

### 能力层

负责：

- 空闲检测
- 输入模拟
- 防睡眠动作执行
- 配置读写
- 开机启动操作

### 平台层

负责：

- Windows API 调用
- Qt 核心能力
- 系统注册表与配置存储

---

## 5. 核心设计原则

## 5.1 低干扰优先

程序不是简单地“不断模拟输入”，而是遵循：

- 用户活跃时不干预
- 用户空闲达到阈值后才接管
- 用户恢复活动后立即停止

这是技术实现时最优先保证的原则。

## 5.2 UI 与系统能力隔离

不允许在 `MainWindow` 中直接调用：

- `SendInput()`
- 注册表写入
- `SetThreadExecutionState()`

这些能力必须通过独立模块调用。

## 5.3 配置统一建模

所有配置统一收敛到 `AppSettings`，避免：

- UI 单独存值
- 控制器重复保存副本
- 模块之间传递零散参数

## 5.4 默认值必须稳妥

默认值应优先考虑：

- 稳定性
- 低干扰
- 普通用户的直觉操作体验

---

## 6. 模块设计

## 6.1 `main.cpp`

职责：

- 初始化 `QApplication`
- 创建 `MainWindow`
- 启动 Qt 事件循环

技术要点：

- 设置应用名和组织名，便于 `QSettings` 使用统一命名空间

---

## 6.2 `MainWindow`

职责：

- 搭建主界面
- 响应用户交互
- 把 UI 设置同步到控制器
- 显示运行状态与空闲时长
- 管理系统托盘

输入：

- 用户操作
- 控制器发回的状态与配置变化

输出：

- 对 `AppController` 的启动、停止、应用设置请求

技术方案：

- 使用 Qt Widgets 手写布局
- 使用 `QSystemTrayIcon` 实现托盘
- 使用信号槽连接 UI 与控制器

---

## 6.3 `AppController`

职责：

- 作为系统总控
- 统一维护运行状态
- 管理各模块协作
- 控制接管与释放

状态设计：

- `Stopped`
- `Monitoring`
- `Controlling`

主要职责细分：

1. 初始化配置
2. 把配置同步到引擎与 UI
3. 启动空闲监控
4. 根据空闲时长判断是否接管
5. 用户恢复活动后停止接管
6. 管理开机启动开关

---

## 6.4 `IdleMonitor`

职责：

- 定时检测系统空闲时间
- 发现用户重新活动
- 向控制器发送空闲时长更新

技术方案：

- 使用 `QTimer` 每秒轮询
- Windows 下调用 `GetLastInputInfo()`
- 通过系统 tick 与最后输入时间差值计算空闲毫秒数

设计原因：

- 不需要线程
- 轮询频率低
- 实现简单稳定

---

## 6.5 `KeepAwakeEngine`

职责：

- 根据当前模式执行一次防睡眠动作
- 管理动作执行周期
- 对外提供 `start()` / `stop()` / `applySettings()`

支持模式：

- Native
- MouseMove
- MouseWheel
- Keyboard

技术方案：

- 使用一个 `QTimer` 控制动作周期
- 每次定时触发，根据当前模式执行相应动作
- 将具体输入模拟交给 `InputSimulator`

---

## 6.6 `InputSimulator`

职责：

- 封装所有输入模拟逻辑

对外接口建议：

- `simulateMouseMove(int dx, int dy)`
- `simulateMouseWheel(int delta)`
- `simulateKeyPress(int virtualKey)`

技术方案：

- 通过 `SendInput()` 实现
- 鼠标移动、滚轮和键盘输入分别封装

设计目的：

- 让 `KeepAwakeEngine` 不直接接触平台细节
- 方便后续统一收敛安全策略

---

## 6.7 `SettingsManager`

职责：

- 负责配置加载与保存

技术方案：

- 通过 `QSettings` 持久化 `AppSettings`
- 读写时做类型转换

设计目的：

- 避免控制器直接与底层配置格式耦合
- 后续更换配置存储方式时影响最小

---

## 6.8 `StartupManager`

职责：

- 管理当前用户开机启动状态

技术方案：

- 通过 `QSettings` 访问注册表：
  - `HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Run`
- 启用时写入程序启动路径
- 关闭时移除对应项

注意事项：

- 启动路径要加双引号
- 使用本地路径分隔格式

---

## 7. 数据模型设计

## 7.1 `AppSettings`

`AppSettings` 是系统配置的核心数据结构。

字段建议：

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

设计原则：

- 结构体统一收敛业务配置
- 尽量使用强类型枚举表达模式

---

## 8. 模式设计

## 8.1 Native 模式

实现方式：

- `SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED | ES_DISPLAY_REQUIRED)`

优势：

- 干扰最小
- 默认推荐
- 不依赖输入设备模拟

注意：

- 若后续发现显示器不应常亮，可考虑把 `ES_DISPLAY_REQUIRED` 作为可配置项

---

## 8.2 MouseMove 模式

实现方式：

- 调用 `simulateMouseMove(dx, dy)`

设计要求：

- 位移要足够小
- 优先采用“移动后恢复”策略

建议：

- 左右模式：`+x` 后 `-x`
- 上下模式：`+y` 后 `-y`
- 对角模式：`(+x,+y)` 后 `(-x,-y)`

---

## 8.3 MouseWheel 模式

实现方式：

- 调用 `simulateMouseWheel(delta)`

设计要求：

- 默认值不能过大
- 推荐支持交替方向，避免长期偏移

风险：

- 滚轮最容易影响前台界面
- 只能在空闲后执行

---

## 8.4 Keyboard 模式

实现方式：

- 调用 `simulateKeyPress(virtualKey)`

设计要求：

- 默认使用低冲突功能键
- 提供下拉列表选择推荐键

推荐默认键：

- `VK_F24`

---

## 9. 关键流程设计

## 9.1 程序启动流程

```text
启动程序
  ↓
创建 QApplication
  ↓
创建 MainWindow
  ↓
MainWindow 创建 AppController
  ↓
AppController 加载配置
  ↓
同步配置到 UI 和引擎
  ↓
若 enabled=true，则启动 IdleMonitor
```

## 9.2 空闲检测与接管流程

```text
IdleMonitor 每秒轮询一次
  ↓
读取当前空闲时间
  ↓
发出 idleTimeChanged
  ↓
AppController 判断是否达到 idleThresholdSeconds
  ↓
达到阈值：启动 KeepAwakeEngine
未达到阈值：保持 Monitoring
```

## 9.3 用户恢复活动流程

```text
IdleMonitor 检测到空闲时间回落
  ↓
发出 userBecameActive
  ↓
AppController 停止 KeepAwakeEngine
  ↓
状态回到 Monitoring
```

## 9.4 托盘行为流程

```text
用户点击关闭按钮
  ↓
若 minimizeToTray = true
    隐藏窗口到托盘
否则
    正常关闭
```

---

## 10. 配置持久化设计

配置读取时机：

- 程序启动初始化阶段

配置保存时机：

- 用户点击“应用设置”后
- 用户启动或停止监控后
- 用户切换开机启动时

持久化策略：

- 每次配置变更都及时写盘
- 不依赖程序退出时统一保存

---

## 11. 错误处理与降级策略

### 11.1 非 Windows 平台

- 空闲检测返回 0
- 输入模拟返回失败
- 开机启动返回失败

目的：

- 保证代码结构可维护
- 功能行为明确仅在 Windows 生效

### 11.2 开机启动失败

- 界面仍然保留当前勾选意图，但控制器应尽量同步真实状态
- 建议后续增加错误提示信息

### 11.3 输入模拟失败

- 当前阶段可先返回 `false`
- 后续建议加日志或状态提示

---

## 12. 安全与体验控制

### 12.1 不直接模拟高风险按键

默认不使用：

- Enter
- Space
- Ctrl
- Alt
- Shift
- 主键区字母数字键

### 12.2 控制输入幅度

- 鼠标移动像素默认 1
- 滚轮增量默认 120

### 12.3 避免高频动作

- 默认动作周期 60 秒
- 不采用极短周期高频轰炸策略

---

## 13. 构建设计

## 13.1 CMake 要点

建议配置：

- `CMAKE_CXX_STANDARD 11`
- `CMAKE_AUTOMOC ON`
- `CMAKE_AUTOUIC ON`
- `CMAKE_AUTORCC ON`
- `find_package(Qt5 REQUIRED COMPONENTS Widgets)`
- Windows 下链接 `user32`

## 13.2 条件编译

Windows 相关代码必须使用：

- `#ifdef Q_OS_WIN`

目的：

- 隔离平台相关逻辑
- 让非 Windows 环境下仍可继续维护项目结构

---

## 14. 测试建议

### 14.1 单机功能测试

- 启动主窗口
- 修改配置并保存
- 切换模式
- 观察参数联动

### 14.2 空闲接管测试

- 设置较短空闲阈值，例如 10 秒
- 停止输入
- 观察是否进入接管状态

### 14.3 用户恢复测试

- 接管状态下手动移动鼠标或按键
- 观察程序是否立即停止动作

### 14.4 托盘测试

- 最小化到托盘
- 双击托盘恢复
- 托盘菜单退出

### 14.5 开机启动测试

- 开启后检查注册表项
- 关闭后检查是否移除

---

## 15. 后续技术优化方向

1. 增加日志模块
2. 增加更丰富的模式配置
3. 支持进程级干扰控制
4. 支持更完整的 Windows 错误反馈
5. 增加单元测试与集成测试
6. 增加 UI 美化与状态提示优化

---

## 16. 结论

WakeGuard 的技术设计强调：

- Qt5 UI 与 Windows API 分层
- 控制器驱动的状态管理
- 配置统一建模
- 以“用户空闲后接管、恢复后立即让出”为核心逻辑

该设计可以支撑当前骨架开发，也适合后续逐步扩展成完整可用产品。
