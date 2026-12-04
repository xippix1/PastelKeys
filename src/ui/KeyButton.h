#pragma once

#include <QAbstractButton>
#include <QString>

#include "core/Layout.h"
#include "theme/Theme.h"

namespace pastelkeys {

// A single custom-painted keycap. Feel comes entirely from paintEvent, never
// from the default Qt widget style.
class KeyButton : public QAbstractButton {
    Q_OBJECT
public:
    KeyButton(const KeyDef& def, const Theme& theme, QWidget* parent = nullptr);

    // `latched` distinguishes a persistent sticky modifier (filled dot) from a
    // one-shot modifier (underline); it is ignored for non-modifier keys.
    void setActive(bool active, bool latched = false);
    bool isActive() const { return active_; }
    bool isLatched() const { return latched_; }
    void setDisplayLabel(const QString& label);
    const KeyDef& def() const { return def_; }

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    KeyDef def_;
    Theme theme_;
    bool active_ = false;
    bool latched_ = false;
    QString label_;
};

} // namespace pastelkeys
