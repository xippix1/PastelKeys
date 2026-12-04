#pragma once

#include <QSet>
#include <QString>

#include "inject/IInputBackend.h"

namespace pastelkeys {

// Primary injection backend: a virtual keyboard created through /dev/uinput.
// Delivers events through the kernel input stack, so it reaches whichever
// surface the compositor has focused (native Wayland, XWayland, X11, TTY).
class UinputBackend : public IInputBackend {
public:
    UinputBackend();
    ~UinputBackend() override;

    bool start() override;
    bool isAvailable() const override { return available_; }
    QString unavailableReason() const override { return reason_; }
    bool isReady() const override { return ready_; }

    bool tapChar(QChar c) override;
    bool tapCombo(const Modifiers& modifiers, int evdevCode) override;
    void releaseAll() override;

private:
    bool writeEvent(quint16 type, quint16 code, qint32 value);
    bool emitSync();
    void closeDevice(const QString& reason);

    int fd_ = -1;
    bool available_ = false;
    bool ready_ = false;
    QString reason_;
    QSet<int> down_; // key codes currently pressed, for guaranteed release
};

} // namespace pastelkeys
