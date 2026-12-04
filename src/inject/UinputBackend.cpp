#include "inject/UinputBackend.h"

#include <QThread>

#include "core/EvdevCodes.h"

#include <linux/input-event-codes.h>
#include <linux/uinput.h>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace pastelkeys {
namespace {

// A sub-frame pause keeps multi-character input ordered on compositors that
// coalesce events aggressively. It is small enough to remain invisible.
constexpr int kSettleUsec = 1200;
constexpr int kWriteRetryMs = 20;

} // namespace

UinputBackend::UinputBackend() = default;

UinputBackend::~UinputBackend() {
    releaseAll();
    if (fd_ >= 0) {
        ioctl(fd_, UI_DEV_DESTROY);
        ::close(fd_);
        fd_ = -1;
    }
}

void UinputBackend::closeDevice(const QString& reason) {
    if (fd_ >= 0) {
        ioctl(fd_, UI_DEV_DESTROY);
        ::close(fd_);
        fd_ = -1;
    }
    available_ = false;
    ready_ = false;
    down_.clear();
    reason_ = reason;
}

bool UinputBackend::writeEvent(quint16 type, quint16 code, qint32 value) {
    if (fd_ < 0)
        return false;

    struct input_event ev;
    std::memset(&ev, 0, sizeof(ev));
    ev.type = type;
    ev.code = code;
    ev.value = value;

    ssize_t written = 0;
    while (written < static_cast<ssize_t>(sizeof(ev))) {
        const ssize_t n =
            ::write(fd_, reinterpret_cast<const char*>(&ev) + written,
                    sizeof(ev) - written);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // The uinput queue is briefly full; wait for writability rather
                // than dropping a key event and leaving modifiers unbalanced.
                struct pollfd pfd {fd_, POLLOUT, 0};
                if (::poll(&pfd, 1, kWriteRetryMs) > 0)
                    continue;
            }
            return false;
        }
        if (n == 0)
            return false;
        written += n;
    }
    return true;
}

bool UinputBackend::emitSync() { return writeEvent(EV_SYN, SYN_REPORT, 0); }

bool UinputBackend::start() {
    if (fd_ >= 0) {
        available_ = true;
        ready_ = true;
        return true;
    }

    fd_ = ::open("/dev/uinput", O_WRONLY | O_NONBLOCK | O_CLOEXEC);
    if (fd_ < 0) {
        reason_ = QStringLiteral(
                      "Cannot open /dev/uinput: %1. PastelKeys needs permission "
                      "to create a virtual keyboard. Install the udev rule or "
                      "grant the active user access to /dev/uinput.")
                      .arg(QString::fromLocal8Bit(std::strerror(errno)));
        return false;
    }

    if (ioctl(fd_, UI_SET_EVBIT, EV_KEY) < 0 ||
        ioctl(fd_, UI_SET_EVBIT, EV_SYN) < 0) {
        closeDevice(QStringLiteral("Failed to enable uinput key events: %1")
                        .arg(QString::fromLocal8Bit(std::strerror(errno))));
        return false;
    }

    // Enable every key code the UI may emit. Individual reserved codes can
    // legitimately fail; only the event types above are required.
    for (int code = 0; code < 256; ++code)
        ioctl(fd_, UI_SET_KEYBIT, code);

    struct uinput_setup setup;
    std::memset(&setup, 0, sizeof(setup));
    setup.id.bustype = BUS_USB;
    setup.id.vendor = 0x1209;  // pid.codes community vendor id
    setup.id.product = 0x504b; // "PK"
    setup.id.version = 1;
    std::snprintf(setup.name, sizeof(setup.name), "%s",
                  "PastelKeys Virtual Keyboard");
    setup.ff_effects_max = 0;

    if (ioctl(fd_, UI_DEV_SETUP, &setup) < 0) {
        closeDevice(QStringLiteral("UI_DEV_SETUP failed: %1")
                        .arg(QString::fromLocal8Bit(std::strerror(errno))));
        return false;
    }
    if (ioctl(fd_, UI_DEV_CREATE) < 0) {
        closeDevice(QStringLiteral("UI_DEV_CREATE failed: %1")
                        .arg(QString::fromLocal8Bit(std::strerror(errno))));
        return false;
    }

    available_ = true;
    ready_ = true;
    reason_.clear();
    return true;
}

bool UinputBackend::tapCombo(const Modifiers& modifiers, int evdevCode) {
    if (!ready_ || evdevCode < 0)
        return false;

    bool ok = true;
    const auto press = [this, &ok](int code) {
        if (!writeEvent(EV_KEY, static_cast<quint16>(code), 1)) {
            ok = false;
            return;
        }
        down_.insert(code);
    };
    const auto release = [this](int code) {
        writeEvent(EV_KEY, static_cast<quint16>(code), 0);
        down_.remove(code);
    };

    if (modifiers.ctrl)
        press(KEY_LEFTCTRL);
    if (modifiers.alt)
        press(KEY_LEFTALT);
    if (modifiers.shift)
        press(KEY_LEFTSHIFT);
    if (modifiers.super)
        press(KEY_LEFTMETA);
    if (ok)
        press(evdevCode);
    ok = emitSync() && ok;

    // Release in the opposite order so the target sees a well-formed chord.
    release(evdevCode);
    if (modifiers.super)
        release(KEY_LEFTMETA);
    if (modifiers.shift)
        release(KEY_LEFTSHIFT);
    if (modifiers.alt)
        release(KEY_LEFTALT);
    if (modifiers.ctrl)
        release(KEY_LEFTCTRL);
    ok = emitSync() && ok;

    if (!ok)
        releaseAll();
    return ok;
}

bool UinputBackend::tapChar(QChar c) {
    const auto mapped = evdev::forAscii(c);
    if (!mapped)
        return false;

    Modifiers modifiers;
    modifiers.shift = mapped->shift;
    const bool ok = tapCombo(modifiers, mapped->code);
    if (ok)
        QThread::usleep(kSettleUsec);
    return ok;
}

void UinputBackend::releaseAll() {
    if (fd_ < 0) {
        down_.clear();
        return;
    }

    for (int code : down_)
        writeEvent(EV_KEY, static_cast<quint16>(code), 0);
    down_.clear();

    // Belt-and-braces: never leave a modifier logically down, even if a prior
    // write failed before the key could be tracked.
    writeEvent(EV_KEY, KEY_LEFTCTRL, 0);
    writeEvent(EV_KEY, KEY_LEFTSHIFT, 0);
    writeEvent(EV_KEY, KEY_LEFTALT, 0);
    writeEvent(EV_KEY, KEY_LEFTMETA, 0);
    emitSync();
}

} // namespace pastelkeys
