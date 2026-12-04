#include "app/Application.h"

#include "inject/InputController.h"
#include "system/TrayController.h"
#include "ui/KeyboardWindow.h"

#include <KDBusService>

#include <QDebug>
#include <QDir>
#include <QLockFile>
#include <QStandardPaths>
#include <QStringList>

namespace pastelkeys {

Application::Application(QObject* parent) : QObject(parent) {}

Application::~Application() { delete window_; }

bool Application::start() {
    settings_.load();

    // Unique-mode D-Bus activation. DontExitOnFailedRegistration lets us fall
    // back to a QLockFile when the session bus is unavailable.
    service_ = new KDBusService(
        KDBusService::Unique | KDBusService::NoExitOnFailure, this);

    QString runtimeDir =
        QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (runtimeDir.isEmpty())
        runtimeDir = QDir::tempPath();
    QDir().mkpath(runtimeDir);
    lock_ = new QLockFile(runtimeDir + QStringLiteral("/pastelkeys.lock"));
    lock_->setStaleLockTime(0);

    if (!lock_->tryLock(100)) {
        qInfo() << "PastelKeys is already running; activating the existing "
                   "instance.";
        return false;
    }

    if (!service_->isRegistered()) {
        qWarning() << "D-Bus activation is unavailable; relying on the lock "
                      "file to prevent duplicate instances.";
    }

    input_ = new InputController(this);
    input_->setPasteChord(settings_.pasteChord);
    input_->start();

    window_ = new KeyboardWindow(&settings_, input_);
    window_->prepare();
    window_->showKeyboard();

    tray_ = new TrayController(window_, input_, &settings_, this);

    connect(service_, &KDBusService::activateRequested, this,
            [this](const QStringList& arguments, const QString&) {
                if (!window_)
                    return;
                if (arguments.contains(QStringLiteral("--hide")))
                    window_->hideKeyboard();
                else if (arguments.contains(QStringLiteral("--show")))
                    window_->showKeyboard();
                else
                    window_->toggleVisible();
            });

    if (!input_->available())
        tray_->notifyInputUnavailable();

    return true;
}

} // namespace pastelkeys
