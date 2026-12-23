#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QCloseEvent>
#include <QMainWindow>
#include <QSystemTrayIcon>

#include "AppController.h"

class QAction;
class QCheckBox;
class QComboBox;
class QLabel;
class QPushButton;
class QSpinBox;

// 主窗口，负责展示配置界面、状态信息和托盘交互 / Main window responsible for configuration UI, status display, and tray interaction.
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = 0);
    ~MainWindow();

protected:
    void changeEvent(QEvent *event) override;

    // 在关闭时根据设置决定退出还是最小化到托盘 / Decide whether to quit or minimize to tray on close.
    void closeEvent(QCloseEvent *event) override;

private slots:
    // 读取界面配置并应用 / Read settings from UI and apply them.
    void applySettingsFromUi();

    // 启动监控 / Start monitoring.
    void startMonitoring();

    // 停止监控 / Stop monitoring.
    void stopMonitoring();

    // 安全退出应用 / Quit the application without minimizing to tray.
    void quitApplication();

    // 同步控制器设置到界面 / Synchronize controller settings to the UI.
    void loadSettingsToUi(const AppSettings &settings);

    // 更新状态文本 / Update state text.
    void updateStateText(const QString &text);

    // 更新空闲时间显示 / Update idle duration display.
    void updateIdleTime(qint64 milliseconds);

    // 根据模式和运行状态调整控件可用性 / Update widget availability based on mode and runtime state.
    void updateModeControls();

    // 响应托盘激活事件 / React to tray activation events.
    void onTrayIconActivated(QSystemTrayIcon::ActivationReason reason);

    // 从托盘恢复窗口 / Restore the window from tray.
    void restoreFromTray();

    // 最小化到托盘 / Minimize the window to tray.
    void minimizeToTray();

private:
    bool canMinimizeToTray() const;

    // 初始化界面组件 / Initialize UI widgets.
    void setupUi();

    // 初始化信号槽连接 / Initialize signal-slot connections.
    void setupConnections();

    // 初始化系统托盘 / Initialize the system tray icon and menu.
    void setupTray();

    // 创建键盘虚拟键选项 / Create keyboard virtual-key options.
    void populateKeyboardKeys();

    // 从界面读取当前配置快照 / Build a settings snapshot from the current UI state.
    AppSettings buildSettingsFromUi() const;

    // 判断界面是否存在未保存修改 / Check whether the UI contains unsaved changes.
    bool hasPendingSettingsChanges() const;

    AppController m_controller;

    QLabel *m_statusValueLabel;
    QLabel *m_idleValueLabel;
    QComboBox *m_modeComboBox;
    QSpinBox *m_idleThresholdSpinBox;
    QSpinBox *m_actionIntervalSpinBox;
    QComboBox *m_mouseMoveModeComboBox;
    QSpinBox *m_mouseMovePixelsSpinBox;
    QComboBox *m_mouseWheelModeComboBox;
    QSpinBox *m_mouseWheelDeltaSpinBox;
    QComboBox *m_keyboardKeyComboBox;
    QCheckBox *m_combinedMouseMoveCheckBox;
    QCheckBox *m_combinedMouseWheelCheckBox;
    QCheckBox *m_combinedKeyboardCheckBox;
    QCheckBox *m_autoStartCheckBox;
    QCheckBox *m_minimizeToTrayCheckBox;
    QPushButton *m_applyButton;
    QPushButton *m_startButton;
    QPushButton *m_stopButton;
    QSystemTrayIcon *m_trayIcon;
    QAction *m_showAction;
    QAction *m_startAction;
    QAction *m_stopAction;
    QAction *m_quitAction;
    bool m_forceQuit;
};

#endif // MAINWINDOW_H
