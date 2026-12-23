#ifndef SETTINGSMANAGER_H
#define SETTINGSMANAGER_H

#include <QObject>

#include "Types.h"

class QSettings;

// 设置管理器，负责持久化应用配置 / Settings manager responsible for persisting application configuration.
class SettingsManager : public QObject {
    Q_OBJECT

public:
    explicit SettingsManager(QObject *parent = 0);

    // 读取配置 / Load settings from persistent storage.
    AppSettings load() const;

    // 保存配置 / Save settings to persistent storage.
    void save(const AppSettings &settings);

private:
    // 创建 QSettings 实例 / Create a QSettings instance.
    QSettings *createSettings() const;
};

#endif // SETTINGSMANAGER_H
