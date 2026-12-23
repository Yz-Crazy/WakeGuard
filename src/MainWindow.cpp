#include "MainWindow.h"

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QSpinBox>
#include <QStatusBar>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

// 构造主窗口并初始化界面 / Construct the main window and initialize the UI.
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      m_statusValueLabel(0),
      m_idleValueLabel(0),
      m_modeComboBox(0),
      m_idleThresholdSpinBox(0),
      m_actionIntervalSpinBox(0),
      m_mouseMoveModeComboBox(0),
      m_mouseMovePixelsSpinBox(0),
      m_mouseWheelModeComboBox(0),
      m_mouseWheelDeltaSpinBox(0),
      m_keyboardKeyComboBox(0),
      m_combinedMouseMoveCheckBox(0),
      m_combinedMouseWheelCheckBox(0),
      m_combinedKeyboardCheckBox(0),
      m_autoStartCheckBox(0),
      m_minimizeToTrayCheckBox(0),
      m_applyButton(0),
      m_startButton(0),
      m_stopButton(0),
      m_trayIcon(0),
      m_showAction(0),
      m_startAction(0),
      m_stopAction(0),
      m_quitAction(0),
      m_forceQuit(false) {
    setupUi();
    setupTray();
    setupConnections();

    m_controller.initialize();
    loadSettingsToUi(m_controller.settings());
    updateStateText(m_controller.stateText());
    updateModeControls();
}

// 析构主窗口并清理托盘对象 / Destroy the main window and clean up tray objects.
MainWindow::~MainWindow() {
    if (m_trayIcon != 0) {
        m_trayIcon->hide();
    }
}

bool MainWindow::canMinimizeToTray() const {
    return !m_forceQuit && m_minimizeToTrayCheckBox->isChecked()
           && m_trayIcon && m_trayIcon->isVisible() && QSystemTrayIcon::isSystemTrayAvailable();
}

void MainWindow::changeEvent(QEvent *event) {
    QMainWindow::changeEvent(event);
    if (event->type() != QEvent::WindowStateChange || !isMinimized()) {
        return;
    }

    // 等系统完成最小化后再隐藏，避免覆盖用户紧接着的还原操作。
    QTimer::singleShot(0, this, [this] {
        if (isMinimized() && !isHidden() && canMinimizeToTray()) {
            minimizeToTray();
        }
    });
}

// 关闭窗口时根据配置决定是否隐藏到托盘 / Hide to tray on close when configured.
void MainWindow::closeEvent(QCloseEvent *event) {
    if (canMinimizeToTray()) {
        minimizeToTray();
        event->ignore();
        return;
    }

    QMainWindow::closeEvent(event);
}

// 从界面收集配置并应用 / Collect settings from the UI and apply them.
void MainWindow::applySettingsFromUi() {
    const AppSettings settings = buildSettingsFromUi();
    m_controller.updateSettings(settings);
    updateModeControls();
}

// 从界面构建设置快照 / Build a settings snapshot from the current UI state.
AppSettings MainWindow::buildSettingsFromUi() const {
    AppSettings settings = m_controller.settings();
    settings.keepAwakeMode = static_cast<KeepAwakeMode>(m_modeComboBox->currentData().toInt());
    settings.idleThresholdSeconds = m_idleThresholdSpinBox->value();
    settings.actionIntervalSeconds = m_actionIntervalSpinBox->value();
    settings.mouseMoveMode = static_cast<MouseMoveMode>(m_mouseMoveModeComboBox->currentData().toInt());
    settings.mouseMovePixels = m_mouseMovePixelsSpinBox->value();
    settings.mouseWheelMode = static_cast<MouseWheelMode>(m_mouseWheelModeComboBox->currentData().toInt());
    settings.mouseWheelDelta = m_mouseWheelDeltaSpinBox->value();
    settings.keyboardVirtualKey = m_keyboardKeyComboBox->currentData().toInt();
    settings.combinedUseMouseMove = m_combinedMouseMoveCheckBox->isChecked();
    settings.combinedUseMouseWheel = m_combinedMouseWheelCheckBox->isChecked();
    settings.combinedUseKeyboard = m_combinedKeyboardCheckBox->isChecked();
    settings.autoStart = m_autoStartCheckBox->isChecked();
    settings.minimizeToTray = m_minimizeToTrayCheckBox->isChecked();
    return settings;
}

// 判断界面是否存在未保存修改 / Check whether the UI currently differs from persisted settings.
bool MainWindow::hasPendingSettingsChanges() const {
    const AppSettings currentSettings = m_controller.settings();
    const AppSettings uiSettings = buildSettingsFromUi();

    return uiSettings.keepAwakeMode != currentSettings.keepAwakeMode
           || uiSettings.idleThresholdSeconds != currentSettings.idleThresholdSeconds
           || uiSettings.actionIntervalSeconds != currentSettings.actionIntervalSeconds
           || uiSettings.mouseMoveMode != currentSettings.mouseMoveMode
           || uiSettings.mouseMovePixels != currentSettings.mouseMovePixels
           || uiSettings.mouseWheelMode != currentSettings.mouseWheelMode
           || uiSettings.mouseWheelDelta != currentSettings.mouseWheelDelta
           || uiSettings.keyboardVirtualKey != currentSettings.keyboardVirtualKey
           || uiSettings.combinedUseMouseMove != currentSettings.combinedUseMouseMove
           || uiSettings.combinedUseMouseWheel != currentSettings.combinedUseMouseWheel
           || uiSettings.combinedUseKeyboard != currentSettings.combinedUseKeyboard
           || uiSettings.autoStart != currentSettings.autoStart
           || uiSettings.minimizeToTray != currentSettings.minimizeToTray;
}

// 启动监控流程 / Start the monitoring workflow.
void MainWindow::startMonitoring() {
    applySettingsFromUi();
    m_controller.start();
    updateModeControls();
}

// 停止监控流程 / Stop monitoring.
void MainWindow::stopMonitoring() {
    m_controller.stop();
    updateModeControls();
}

// 安全退出应用，避免被 closeEvent 再次最小化 / Quit safely without being minimized again by closeEvent.
void MainWindow::quitApplication() {
    m_forceQuit = true;
    if (m_trayIcon != 0) {
        m_trayIcon->hide();
    }
    QApplication::quit();
}

// 将控制器设置同步到界面控件 / Synchronize controller settings into UI widgets.
void MainWindow::loadSettingsToUi(const AppSettings &settings) {
    m_modeComboBox->setCurrentIndex(m_modeComboBox->findData(static_cast<int>(settings.keepAwakeMode)));
    m_idleThresholdSpinBox->setValue(settings.idleThresholdSeconds);
    m_actionIntervalSpinBox->setValue(settings.actionIntervalSeconds);
    m_mouseMoveModeComboBox->setCurrentIndex(m_mouseMoveModeComboBox->findData(static_cast<int>(settings.mouseMoveMode)));
    m_mouseMovePixelsSpinBox->setValue(settings.mouseMovePixels);
    m_mouseWheelModeComboBox->setCurrentIndex(m_mouseWheelModeComboBox->findData(static_cast<int>(settings.mouseWheelMode)));
    m_mouseWheelDeltaSpinBox->setValue(settings.mouseWheelDelta);
    m_keyboardKeyComboBox->setCurrentIndex(m_keyboardKeyComboBox->findData(settings.keyboardVirtualKey));
    m_combinedMouseMoveCheckBox->setChecked(settings.combinedUseMouseMove);
    m_combinedMouseWheelCheckBox->setChecked(settings.combinedUseMouseWheel);
    m_combinedKeyboardCheckBox->setChecked(settings.combinedUseKeyboard);
    m_autoStartCheckBox->setChecked(settings.autoStart);
    m_minimizeToTrayCheckBox->setChecked(settings.minimizeToTray);
    updateModeControls();
}

// 更新状态标签 / Update the state label.
void MainWindow::updateStateText(const QString &text) {
    m_statusValueLabel->setText(text);
    statusBar()->showMessage(text);
}

// 把毫秒空闲时间格式化到界面 / Format idle milliseconds for the UI.
void MainWindow::updateIdleTime(qint64 milliseconds) {
    const qint64 seconds = milliseconds / 1000;
    m_idleValueLabel->setText(QString::fromUtf8("%1 秒 / %1 seconds").arg(seconds));
}

// 根据当前模式启用或禁用参数控件 / Enable or disable parameter widgets according to current mode.
void MainWindow::updateModeControls() {
    const KeepAwakeMode mode = static_cast<KeepAwakeMode>(m_modeComboBox->currentData().toInt());
    const bool supported = m_controller.isKeepAwakeSupported();
    const bool running = supported && m_controller.state() != ControllerState::Stopped;
    const bool editable = supported && !running;
    const bool combinedEnabled = editable && mode == KeepAwakeMode::Combined;
    const bool mouseMoveEnabled = editable
                                  && (mode == KeepAwakeMode::MouseMove
                                      || (mode == KeepAwakeMode::Combined && m_combinedMouseMoveCheckBox->isChecked()));
    const bool mouseWheelEnabled = editable
                                   && (mode == KeepAwakeMode::MouseWheel
                                       || (mode == KeepAwakeMode::Combined && m_combinedMouseWheelCheckBox->isChecked()));
    const bool keyboardEnabled = editable
                                 && (mode == KeepAwakeMode::Keyboard
                                     || (mode == KeepAwakeMode::Combined && m_combinedKeyboardCheckBox->isChecked()));
    const bool hasPendingChanges = hasPendingSettingsChanges();

    m_startButton->setEnabled(editable);
    m_stopButton->setEnabled(running);
    m_applyButton->setEnabled(editable && hasPendingChanges);
    m_modeComboBox->setEnabled(editable);
    m_idleThresholdSpinBox->setEnabled(editable);
    m_actionIntervalSpinBox->setEnabled(editable);
    m_autoStartCheckBox->setEnabled(editable);
    m_minimizeToTrayCheckBox->setEnabled(editable);

    m_combinedMouseMoveCheckBox->setEnabled(combinedEnabled);
    m_combinedMouseWheelCheckBox->setEnabled(combinedEnabled);
    m_combinedKeyboardCheckBox->setEnabled(combinedEnabled);

    m_mouseMoveModeComboBox->setEnabled(mouseMoveEnabled);
    m_mouseMovePixelsSpinBox->setEnabled(mouseMoveEnabled);
    m_mouseWheelModeComboBox->setEnabled(mouseWheelEnabled);
    m_mouseWheelDeltaSpinBox->setEnabled(mouseWheelEnabled);
    m_keyboardKeyComboBox->setEnabled(keyboardEnabled);

    if (!supported) {
        updateStateText(QString::fromUtf8("当前平台不支持实际防睡眠，仅支持 Windows / Actual keep-awake is supported on Windows only"));
    }
}

// 响应托盘图标双击 / Restore the window when the tray icon is double-clicked.
void MainWindow::onTrayIconActivated(QSystemTrayIcon::ActivationReason reason) {
    if (reason == QSystemTrayIcon::DoubleClick || reason == QSystemTrayIcon::Trigger) {
        restoreFromTray();
    }
}

// 从托盘恢复主窗口 / Restore the main window from the tray.
void MainWindow::restoreFromTray() {
    showNormal();
    raise();
    activateWindow();
}

// 隐藏主窗口到系统托盘 / Hide the main window to the system tray.
void MainWindow::minimizeToTray() {
    hide();
    if (m_trayIcon != 0) {
        m_trayIcon->showMessage(QString::fromUtf8("WakeGuard"),
                                QString::fromUtf8("程序已最小化到托盘 / The application has been minimized to tray."),
                                QSystemTrayIcon::Information,
                                3000);
    }
}

// 创建主界面 / Create the main window widgets and layouts.
void MainWindow::setupUi() {
    setWindowTitle(QString::fromUtf8("WakeGuard - Windows 防睡眠工具 / Windows Keep-Awake Tool"));
    resize(720, 520);
    setWindowIcon(style()->standardIcon(QStyle::SP_ComputerIcon));

    QWidget *centralWidget = new QWidget(this);
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);

    QGroupBox *statusGroup = new QGroupBox(QString::fromUtf8("运行状态 / Runtime Status"), centralWidget);
    QFormLayout *statusLayout = new QFormLayout(statusGroup);
    m_statusValueLabel = new QLabel(QString::fromUtf8("已停止 / Stopped"), statusGroup);
    m_idleValueLabel = new QLabel(QString::fromUtf8("0 秒 / 0 seconds"), statusGroup);
    statusLayout->addRow(QString::fromUtf8("当前状态 / Current state"), m_statusValueLabel);
    statusLayout->addRow(QString::fromUtf8("空闲时间 / Idle time"), m_idleValueLabel);

    QGroupBox *generalGroup = new QGroupBox(QString::fromUtf8("通用设置 / General Settings"), centralWidget);
    QFormLayout *generalLayout = new QFormLayout(generalGroup);
    m_modeComboBox = new QComboBox(generalGroup);
    m_modeComboBox->addItem(QString::fromUtf8("原生防睡眠 / Native keep-awake"), static_cast<int>(KeepAwakeMode::Native));
    m_modeComboBox->addItem(QString::fromUtf8("鼠标滑动 / Mouse move"), static_cast<int>(KeepAwakeMode::MouseMove));
    m_modeComboBox->addItem(QString::fromUtf8("鼠标滚动 / Mouse wheel"), static_cast<int>(KeepAwakeMode::MouseWheel));
    m_modeComboBox->addItem(QString::fromUtf8("键盘操作 / Keyboard input"), static_cast<int>(KeepAwakeMode::Keyboard));
    m_modeComboBox->addItem(QString::fromUtf8("综合模式 / Combined mode"), static_cast<int>(KeepAwakeMode::Combined));

    m_idleThresholdSpinBox = new QSpinBox(generalGroup);
    m_idleThresholdSpinBox->setRange(5, 24 * 60 * 60);
    m_idleThresholdSpinBox->setSuffix(QString::fromUtf8(" 秒 / s"));

    m_actionIntervalSpinBox = new QSpinBox(generalGroup);
    m_actionIntervalSpinBox->setRange(1, 24 * 60 * 60);
    m_actionIntervalSpinBox->setSuffix(QString::fromUtf8(" 秒 / s"));

    m_autoStartCheckBox = new QCheckBox(QString::fromUtf8("开机启动 / Start with Windows"), generalGroup);
    m_minimizeToTrayCheckBox = new QCheckBox(QString::fromUtf8("最小化到托盘 / Minimize to tray"), generalGroup);

    generalLayout->addRow(QString::fromUtf8("防睡眠模式 / Keep-awake mode"), m_modeComboBox);
    generalLayout->addRow(QString::fromUtf8("空闲阈值 / Idle threshold"), m_idleThresholdSpinBox);
    generalLayout->addRow(QString::fromUtf8("执行周期 / Action interval"), m_actionIntervalSpinBox);
    generalLayout->addRow(QString(), m_autoStartCheckBox);
    generalLayout->addRow(QString(), m_minimizeToTrayCheckBox);

    QGroupBox *combinedGroup = new QGroupBox(QString::fromUtf8("综合模式 / Combined Mode"), centralWidget);
    QVBoxLayout *combinedLayout = new QVBoxLayout(combinedGroup);
    m_combinedMouseMoveCheckBox = new QCheckBox(QString::fromUtf8("启用鼠标滑动 / Enable mouse move"), combinedGroup);
    m_combinedMouseWheelCheckBox = new QCheckBox(QString::fromUtf8("启用鼠标滚动 / Enable mouse wheel"), combinedGroup);
    m_combinedKeyboardCheckBox = new QCheckBox(QString::fromUtf8("启用键盘操作 / Enable keyboard input"), combinedGroup);
    combinedLayout->addWidget(m_combinedMouseMoveCheckBox);
    combinedLayout->addWidget(m_combinedMouseWheelCheckBox);
    combinedLayout->addWidget(m_combinedKeyboardCheckBox);

    QGroupBox *mouseMoveGroup = new QGroupBox(QString::fromUtf8("鼠标滑动模式 / Mouse Move Mode"), centralWidget);
    QFormLayout *mouseMoveLayout = new QFormLayout(mouseMoveGroup);
    m_mouseMoveModeComboBox = new QComboBox(mouseMoveGroup);
    m_mouseMoveModeComboBox->addItem(QString::fromUtf8("左右微移 / Left-right"), static_cast<int>(MouseMoveMode::LeftRight));
    m_mouseMoveModeComboBox->addItem(QString::fromUtf8("上下微移 / Up-down"), static_cast<int>(MouseMoveMode::UpDown));
    m_mouseMoveModeComboBox->addItem(QString::fromUtf8("对角微移 / Diagonal"), static_cast<int>(MouseMoveMode::Diagonal));
    m_mouseMoveModeComboBox->addItem(QString::fromUtf8("移动后复位 / Move and restore"), static_cast<int>(MouseMoveMode::Restore));
    m_mouseMovePixelsSpinBox = new QSpinBox(mouseMoveGroup);
    m_mouseMovePixelsSpinBox->setRange(1, 20);
    m_mouseMovePixelsSpinBox->setSuffix(QString::fromUtf8(" 像素 / px"));
    mouseMoveLayout->addRow(QString::fromUtf8("滑动模式 / Move pattern"), m_mouseMoveModeComboBox);
    mouseMoveLayout->addRow(QString::fromUtf8("位移像素 / Move pixels"), m_mouseMovePixelsSpinBox);

    QGroupBox *mouseWheelGroup = new QGroupBox(QString::fromUtf8("鼠标滚动模式 / Mouse Wheel Mode"), centralWidget);
    QFormLayout *mouseWheelLayout = new QFormLayout(mouseWheelGroup);
    m_mouseWheelModeComboBox = new QComboBox(mouseWheelGroup);
    m_mouseWheelModeComboBox->addItem(QString::fromUtf8("向上滚动 / Scroll up"), static_cast<int>(MouseWheelMode::Up));
    m_mouseWheelModeComboBox->addItem(QString::fromUtf8("向下滚动 / Scroll down"), static_cast<int>(MouseWheelMode::Down));
    m_mouseWheelModeComboBox->addItem(QString::fromUtf8("交替滚动 / Alternate"), static_cast<int>(MouseWheelMode::Alternate));
    m_mouseWheelDeltaSpinBox = new QSpinBox(mouseWheelGroup);
    m_mouseWheelDeltaSpinBox->setRange(120, 960);
    m_mouseWheelDeltaSpinBox->setSingleStep(120);
    m_mouseWheelDeltaSpinBox->setSuffix(QString::fromUtf8(" 单位 / units"));
    mouseWheelLayout->addRow(QString::fromUtf8("滚动模式 / Wheel pattern"), m_mouseWheelModeComboBox);
    mouseWheelLayout->addRow(QString::fromUtf8("滚动增量 / Wheel delta"), m_mouseWheelDeltaSpinBox);

    QGroupBox *keyboardGroup = new QGroupBox(QString::fromUtf8("键盘模式 / Keyboard Mode"), centralWidget);
    QFormLayout *keyboardLayout = new QFormLayout(keyboardGroup);
    m_keyboardKeyComboBox = new QComboBox(keyboardGroup);
    populateKeyboardKeys();
    keyboardLayout->addRow(QString::fromUtf8("指定按键 / Target key"), m_keyboardKeyComboBox);

    QHBoxLayout *buttonLayout = new QHBoxLayout();
    m_applyButton = new QPushButton(QString::fromUtf8("应用设置 / Apply"), centralWidget);
    m_startButton = new QPushButton(QString::fromUtf8("启动 / Start"), centralWidget);
    m_stopButton = new QPushButton(QString::fromUtf8("停止 / Stop"), centralWidget);
    buttonLayout->addStretch();
    buttonLayout->addWidget(m_applyButton);
    buttonLayout->addWidget(m_startButton);
    buttonLayout->addWidget(m_stopButton);

    mainLayout->addWidget(statusGroup);
    mainLayout->addWidget(generalGroup);
    mainLayout->addWidget(combinedGroup);
    mainLayout->addWidget(mouseMoveGroup);
    mainLayout->addWidget(mouseWheelGroup);
    mainLayout->addWidget(keyboardGroup);
    mainLayout->addLayout(buttonLayout);

    setCentralWidget(centralWidget);
    statusBar()->showMessage(QString::fromUtf8("准备就绪 / Ready"));
}

// 建立主窗口的信号槽连接 / Set up signal-slot connections for the main window.
void MainWindow::setupConnections() {
    connect(m_applyButton, SIGNAL(clicked()), this, SLOT(applySettingsFromUi()));
    connect(m_startButton, SIGNAL(clicked()), this, SLOT(startMonitoring()));
    connect(m_stopButton, SIGNAL(clicked()), this, SLOT(stopMonitoring()));
    connect(m_modeComboBox, SIGNAL(currentIndexChanged(int)), this, SLOT(updateModeControls()));
    connect(m_idleThresholdSpinBox, SIGNAL(valueChanged(int)), this, SLOT(updateModeControls()));
    connect(m_actionIntervalSpinBox, SIGNAL(valueChanged(int)), this, SLOT(updateModeControls()));
    connect(m_mouseMoveModeComboBox, SIGNAL(currentIndexChanged(int)), this, SLOT(updateModeControls()));
    connect(m_mouseMovePixelsSpinBox, SIGNAL(valueChanged(int)), this, SLOT(updateModeControls()));
    connect(m_mouseWheelModeComboBox, SIGNAL(currentIndexChanged(int)), this, SLOT(updateModeControls()));
    connect(m_mouseWheelDeltaSpinBox, SIGNAL(valueChanged(int)), this, SLOT(updateModeControls()));
    connect(m_keyboardKeyComboBox, SIGNAL(currentIndexChanged(int)), this, SLOT(updateModeControls()));
    connect(m_combinedMouseMoveCheckBox, SIGNAL(toggled(bool)), this, SLOT(updateModeControls()));
    connect(m_combinedMouseWheelCheckBox, SIGNAL(toggled(bool)), this, SLOT(updateModeControls()));
    connect(m_combinedKeyboardCheckBox, SIGNAL(toggled(bool)), this, SLOT(updateModeControls()));
    connect(m_autoStartCheckBox, SIGNAL(toggled(bool)), this, SLOT(updateModeControls()));
    connect(m_minimizeToTrayCheckBox, SIGNAL(toggled(bool)), this, SLOT(updateModeControls()));

    connect(&m_controller, SIGNAL(settingsChanged(AppSettings)), this, SLOT(loadSettingsToUi(AppSettings)));
    connect(&m_controller, SIGNAL(stateTextChanged(QString)), this, SLOT(updateStateText(QString)));
    connect(&m_controller, SIGNAL(idleTimeChanged(qint64)), this, SLOT(updateIdleTime(qint64)));
}

// 初始化托盘图标和菜单 / Initialize the tray icon and its menu.
void MainWindow::setupTray() {
    m_trayIcon = new QSystemTrayIcon(this);
    m_trayIcon->setIcon(windowIcon());

    QMenu *trayMenu = new QMenu(this);
    m_showAction = trayMenu->addAction(QString::fromUtf8("显示主窗口 / Show"));
    m_startAction = trayMenu->addAction(QString::fromUtf8("启动 / Start"));
    m_stopAction = trayMenu->addAction(QString::fromUtf8("停止 / Stop"));
    trayMenu->addSeparator();
    m_quitAction = trayMenu->addAction(QString::fromUtf8("退出 / Quit"));

    m_trayIcon->setContextMenu(trayMenu);
    m_trayIcon->show();

    connect(m_trayIcon, SIGNAL(activated(QSystemTrayIcon::ActivationReason)),
            this, SLOT(onTrayIconActivated(QSystemTrayIcon::ActivationReason)));
    connect(m_showAction, SIGNAL(triggered()), this, SLOT(restoreFromTray()));
    connect(m_startAction, SIGNAL(triggered()), this, SLOT(startMonitoring()));
    connect(m_stopAction, SIGNAL(triggered()), this, SLOT(stopMonitoring()));
    connect(m_quitAction, SIGNAL(triggered()), this, SLOT(quitApplication()));
}

// 填充可选虚拟键列表 / Populate the selectable virtual-key list.
void MainWindow::populateKeyboardKeys() {
    m_keyboardKeyComboBox->addItem(QString::fromUtf8("F13"), 0x7C);
    m_keyboardKeyComboBox->addItem(QString::fromUtf8("F14"), 0x7D);
    m_keyboardKeyComboBox->addItem(QString::fromUtf8("F15"), 0x7E);
    m_keyboardKeyComboBox->addItem(QString::fromUtf8("F16"), 0x7F);
    m_keyboardKeyComboBox->addItem(QString::fromUtf8("F17"), 0x80);
    m_keyboardKeyComboBox->addItem(QString::fromUtf8("F18"), 0x81);
    m_keyboardKeyComboBox->addItem(QString::fromUtf8("F19"), 0x82);
    m_keyboardKeyComboBox->addItem(QString::fromUtf8("F20"), 0x83);
    m_keyboardKeyComboBox->addItem(QString::fromUtf8("F21"), 0x84);
    m_keyboardKeyComboBox->addItem(QString::fromUtf8("F22"), 0x85);
    m_keyboardKeyComboBox->addItem(QString::fromUtf8("F23"), 0x86);
    m_keyboardKeyComboBox->addItem(QString::fromUtf8("F24 (推荐 / Recommended)"), 0x87);
}
