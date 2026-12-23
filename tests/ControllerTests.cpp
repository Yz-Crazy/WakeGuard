#include "AppController.h"
#include <QCoreApplication>
#include <QDebug>

// Replace only the OS and storage calls. Tests never send input or change login settings.
static AppSettings stored;
static InputSample sample{10000, 10000};
static bool inputOk = true;
static bool storageOk = true;
static bool clockOk = true;
static bool nativeOk = true;
static int requests = 0;
static int releases = 0;
bool KeepAwakeEngine::setNative(bool enabled) {
    if (enabled) ++requests;
    else ++releases;
    return nativeOk;
}
static int saves = 0;
static int actions = 0;
static InputBatch lastBatch;

bool IdleMonitor::supported() { return true; }
std::optional<InputSample> IdleMonitor::read() {
    if (!clockOk) return std::nullopt;
    return sample;
}
bool InputSimulator::send(const InputBatch &batch, quint32 tick) {
    ++actions;
    lastBatch = batch;
    if (inputOk) sample.lastInput = tick;
    return inputOk;
}
AppSettings SettingsManager::load() { return stored; }
bool SettingsManager::save(const AppSettings &settings) {
    ++saves;
    stored = settings;
    return storageOk;
}
bool StartupManager::isEnabled() { return false; }
bool StartupManager::setEnabled(bool) { return false; }

#define CHECK(condition) do { if (!(condition)) { qCritical() << __LINE__ << #condition; return 1; } } while (false)

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    AppController controller;
    int changes = 0;
    int errors = 0;
    qint64 idle = -1;
    QObject::connect(&controller, &AppController::settingsChanged, [&] { ++changes; });
    QObject::connect(&controller, &AppController::errorOccurred, [&] { ++errors; });
    QObject::connect(&controller, &AppController::idleTimeChanged, [&](qint64 ms) { idle = ms; });
    controller.initialize();
    changes = 0;
    auto settings = controller.settings();
    settings.keepAwakeMode = KeepAwakeMode::Combined;
    settings.combinedUseMouseMove = settings.combinedUseMouseWheel = settings.combinedUseKeyboard = false;
    controller.start(settings);
    CHECK(controller.state() == ControllerState::Stopped && saves == 0 && errors == 1);

    settings.combinedUseKeyboard = true;
    controller.start(settings);
    CHECK(controller.state() == ControllerState::Monitoring && saves == 1 && changes == 1);
    auto advance = [&](quint64 ms) {
        sample.now += ms;
        return QMetaObject::invokeMethod(&controller, "poll");
    };
    CHECK(advance(299999) && actions == 0);
    CHECK(advance(1) && actions == 1 && lastBatch.key == 0x87 && lastBatch.wheel == 0);
    controller.start(settings);
    CHECK(saves == 1 && changes == 1 && controller.state() == ControllerState::Controlling);
    CHECK(advance(1000) && idle == 301000 && actions == 1);
    CHECK(advance(59000) && actions == 2 && idle == 360000);
    sample.lastInput += 1;
    CHECK(advance(1000) && idle == 999 && controller.state() == ControllerState::Monitoring);
    CHECK(advance(299001) && actions == 3);
    inputOk = false;
    CHECK(advance(60000) && controller.state() == ControllerState::Stopped && errors == 2);
    CHECK(!stored.enabled && idle == 0);
    controller.stop();
    CHECK(saves == 2 && changes == 2);

    sample.now = 0x100000100ULL;
    sample.lastInput = 0xffffff00;
    controller.start(settings);
    CHECK(advance(1000) && idle == 1512);
    clockOk = false;
    CHECK(advance(1000) && errors == 3 && controller.state() == ControllerState::Stopped);
    clockOk = true;
    settings.keepAwakeMode = KeepAwakeMode::Native;
    controller.start(settings);
    CHECK(advance(301000) && requests == 1);
    CHECK(advance(60000) && requests == 1);
    sample.lastInput = quint32(sample.now);
    CHECK(advance(1000) && releases == 1);
    controller.stop();
    CHECK(releases == 1);
    nativeOk = false;
    controller.start(settings);
    CHECK(advance(300000) && controller.state() == ControllerState::Stopped && errors == 4);
    CHECK(requests == 2 && releases == 1);
    inputOk = true;
    settings.keepAwakeMode = KeepAwakeMode::Combined;
    settings.combinedUseMouseMove = settings.combinedUseMouseWheel = true;
    controller.start(settings);
    CHECK(advance(1000) && lastBatch.dx == 1 && lastBatch.dy == 0);
    CHECK(lastBatch.key == 0x87 && lastBatch.wheel == -120);
    CHECK(advance(60000) && lastBatch.wheel == 120);
    controller.stop();
    settings.autoStart = true;
    controller.updateSettings(settings);
    CHECK(errors == 5 && !controller.settings().autoStart);
    settings.autoStart = false;
    storageOk = false;
    controller.updateSettings(settings);
    CHECK(errors == 6);
}
