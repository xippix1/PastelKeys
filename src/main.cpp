#include "app/Application.h"
#include "inject/InputController.h"

#include <LayerShellQt/Window>

#include <QApplication>
#include <QDebug>
#include <QIcon>
#include <QStringList>
#include <QWidget>

#include <cstdio>

#ifndef PASTELKEYS_VERSION
#define PASTELKEYS_VERSION "1.0.0"
#endif

namespace {

int selfCheck() {
    pastelkeys::InputController input;
    input.start();

    QWidget probe;
    probe.setAttribute(Qt::WA_NativeWindow, true);
    probe.winId();
    bool layerShell = false;
    if (QWindow* handle = probe.windowHandle())
        layerShell = LayerShellQt::Window::get(handle) != nullptr;

    std::fprintf(stderr, "platform=%s\n",
                 qPrintable(QGuiApplication::platformName()));
    std::fprintf(stderr, "layer_shell=%s\n", layerShell ? "yes" : "no");
    std::fprintf(stderr, "uinput_available=%s\n",
                 input.available() ? "yes" : "no");
    if (!input.available())
        std::fprintf(stderr, "uinput_reason=%s\n",
                     qPrintable(input.unavailableReason()));
    std::fprintf(stderr, "uinput_ready=%s\n", input.ready() ? "yes" : "no");

    const bool wayland =
        QGuiApplication::platformName().startsWith(QLatin1String("wayland"));
    return (input.available() && (!wayland || layerShell)) ? 0 : 1;
}

} // namespace

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("PastelKeys"));
    QApplication::setApplicationDisplayName(QStringLiteral("PastelKeys"));
    QApplication::setApplicationVersion(QStringLiteral(PASTELKEYS_VERSION));
    QApplication::setOrganizationName(QStringLiteral("PastelKeys"));
    QApplication::setDesktopFileName(QStringLiteral("pastelkeys"));
    QApplication::setWindowIcon(
        QIcon(QStringLiteral(":/icons/hicolor/256x256/apps/pastelkeys.png")));

    const QStringList args = QCoreApplication::arguments();
    if (args.contains(QStringLiteral("--version"))) {
        std::printf("PastelKeys %s\n", PASTELKEYS_VERSION);
        return 0;
    }
    if (args.contains(QStringLiteral("--self-check")))
        return selfCheck();

    if (!QGuiApplication::platformName().startsWith(QLatin1String("wayland"))) {
        qCritical() << "PastelKeys requires a Wayland session (KDE Plasma 6). "
                       "Current platform:"
                    << QGuiApplication::platformName();
        return 2;
    }

    pastelkeys::Application application;
    if (!application.start())
        return 0;
    return app.exec();
}
