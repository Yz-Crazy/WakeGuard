#pragma once

#include "Types.h"

class QSettings;

namespace SettingsManager {
AppSettings load();
bool save(const AppSettings &settings);
AppSettings loadFrom(const QSettings &store);
bool saveTo(QSettings &store, const AppSettings &settings);
}
