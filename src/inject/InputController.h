#pragma once

#include <QObject>
#include <QString>

#include "inject/ClipboardInjector.h"
#include "inject/UinputBackend.h"

namespace pastelkeys {

// Routes semantic input requests from the UI to the injection backends and
// transparently handles the Unicode clipboard fallback.
class InputController : public QObject {
    Q_OBJECT
public:
    explicit InputController(QObject* parent = nullptr);

    void start();

    bool available() const { return uinput_.isAvailable(); }
    QString unavailableReason() const { return uinput_.unavailableReason(); }
    bool ready() const { return uinput_.isReady(); }

    void setPasteChord(const QString& chord);
    void sendText(const QString& text,
                  const Modifiers& modifiers = Modifiers{});
    void sendControl(const QString& name,
                     const Modifiers& modifiers = Modifiers{});
    void releaseAll();

signals:
    void statusChanged();

private:
    UinputBackend uinput_;
    ClipboardInjector clipboard_;
};

} // namespace pastelkeys
