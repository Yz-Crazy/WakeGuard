// WakeGuard 应用程序入口 / Application entry point for WakeGuard.
#include <QApplication>

#include "src/MainWindow.h"

int main(int argc, char *argv[]) {
    // 创建 Qt 应用对象 / Create the Qt application object.
    QApplication app(argc, argv);
    QApplication::setApplicationName("WakeGuard");
    QApplication::setOrganizationName("WakeGuard");

    // 创建并显示主窗口 / Create and show the main window.
    MainWindow window;
    window.show();

    return app.exec();
}
