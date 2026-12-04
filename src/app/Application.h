#pragma once

#include <QObject>

#include "core/Settings.h"

class KDBusService;
class QLockFile;

namespace pastelkeys {

class InputController;
class KeyboardWindow;
class TrayController;

// Owns the long-lived application objects and the single-instance lifecycle.
class Application : public QObject {
    Q_OBJECT
public:
    explicit Application(QObject* parent = nullptr);
    ~Application() override;

    // Returns false when this process is a duplicate instance and should exit.
    bool start();

private:
    Settings settings_;
    InputController* input_ = nullptr;
    KeyboardWindow* window_ = nullptr;
    TrayController* tray_ = nullptr;
    KDBusService* service_ = nullptr;
    QLockFile* lock_ = nullptr;
};

} // namespace pastelkeys
