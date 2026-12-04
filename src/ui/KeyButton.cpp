#include "ui/KeyButton.h"

#include "theme/Palette.h"

#include <QEnterEvent>
#include <QEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QPainterPath>

namespace pastelkeys {

KeyButton::KeyButton(const KeyDef& def, const Theme& theme, QWidget* parent)
    : QAbstractButton(parent), def_(def), theme_(theme) {
    setFocusPolicy(Qt::NoFocus);
    setAttribute(Qt::WA_Hover, true);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumHeight(theme::metrics::KeyMinHeight);
    setText(def.label);
    switch (def.type) {
    case KeyType::Char:
        setAccessibleName(def.label.isEmpty() ? def.id
                                              : (def.base.isEmpty() ? def.label
                                                                    : def.base));
        break;
    case KeyType::Space:     setAccessibleName(QStringLiteral("Space")); break;
    case KeyType::Hide:      setAccessibleName(QStringLiteral("Hide keyboard")); break;
    case KeyType::LayerNext: setAccessibleName(QStringLiteral("Switch layout")); break;
    case KeyType::Shift:     setAccessibleName(QStringLiteral("Shift")); break;
    case KeyType::Ctrl:      setAccessibleName(QStringLiteral("Control")); break;
    case KeyType::Alt:       setAccessibleName(QStringLiteral("Alt")); break;
    case KeyType::Super:     setAccessibleName(QStringLiteral("Super")); break;
    case KeyType::Caps:      setAccessibleName(QStringLiteral("Caps Lock")); break;
    case KeyType::Backspace: setAccessibleName(QStringLiteral("Backspace")); break;
    case KeyType::Enter:     setAccessibleName(QStringLiteral("Enter")); break;
    case KeyType::Tab:       setAccessibleName(QStringLiteral("Tab")); break;
    case KeyType::Escape:    setAccessibleName(QStringLiteral("Escape")); break;
    case KeyType::Spacer:    break;
    }
}

void KeyButton::setActive(bool active, bool latched) {
    if (active_ == active && latched_ == latched)
        return;
    active_ = active;
    latched_ = active && latched;
    update();
}

void KeyButton::setDisplayLabel(const QString& label) {
    if (label_ == label)
        return;
    label_ = label;
    if (def_.type == KeyType::Char)
        setAccessibleName(label.isEmpty() ? def_.id : label);
    update();
}

QSize KeyButton::sizeHint() const {
    return QSize(static_cast<int>(def_.units * 62.0), theme::metrics::KeyMinHeight);
}

void KeyButton::enterEvent(QEnterEvent* event) {
    QAbstractButton::enterEvent(event);
    update();
}

void KeyButton::leaveEvent(QEvent* event) {
    QAbstractButton::leaveEvent(event);
    update();
}

void KeyButton::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    QColor face = theme_.keyFace;
    QColor border = theme_.keyBorder;
    QColor text = theme_.keyText;

    if (def_.type == KeyType::Caps) {
        face = theme_.capsFace;
        border = theme_.capsBorder;
        text = theme_.capsText;
    } else if (def_.isEnter) {
        face = theme_.rose;
        border = theme_.rosePressed;
        text = theme_.roseText;
    } else if (def_.isModifier) {
        face = theme_.modFace;
        border = theme_.modBorder;
        text = theme_.modText;
    }

    if (active_) {
        if (def_.type == KeyType::Caps) {
            face = theme_.capsFacePressed;
            border = theme_.capsBorder;
            text = theme_.capsText;
        } else {
            face = theme_.accent;
            border = theme_.accentPressed;
            text = theme_.accentText;
        }
    }

    if (isDown()) {
        if (active_) {
            if (def_.type == KeyType::Caps) face = theme_.capsFacePressed;
            else face = theme_.accentPressed;
        } else if (def_.type == KeyType::Caps) face = theme_.capsFacePressed;
        else if (def_.isEnter) face = theme_.rosePressed;
        else if (def_.isModifier) face = theme_.modFacePressed;
        else                  face = theme_.keyFacePressed;
    } else if (underMouse()) {
        if (active_) {
            if (def_.type == KeyType::Caps) face = theme_.capsFaceHover;
            else face = theme_.accentHover;
        } else if (def_.type == KeyType::Caps) face = theme_.capsFaceHover;
        else if (def_.isEnter) face = theme_.roseHover;
        else if (def_.isModifier) face = theme_.modFaceHover;
        else                  face = theme_.keyFaceHover;
    }

    const qreal radius = theme_.keyRadius;
    QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);

    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(QPen(border, 1.0));
    p.setBrush(face);
    p.drawRoundedRect(r, radius, radius);

    // Subtle top highlight for a soft, tactile edge (no gradient/bevel).
    if (!isDown()) {
        QColor hl(255, 255, 255, active_ ? 34 : 26);
        p.setPen(QPen(hl, 1.0));
        p.drawLine(QPointF(r.left() + radius * 0.8, r.top() + 1.5),
                   QPointF(r.right() - radius * 0.8, r.top() + 1.5));
    }

    if (def_.type == KeyType::Space) {
        QColor pill = text;
        pill.setAlpha(150);
        const qreal w = r.width() * 0.30;
        QRectF pr(r.center().x() - w / 2.0, r.center().y() - 2.5, w, 5.0);
        p.setPen(Qt::NoPen);
        p.setBrush(pill);
        p.drawRoundedRect(pr, 2.5, 2.5);
        return;
    }

    QString label = label_;
    if (label.isEmpty())
        label = def_.label;

    QFont f = (label.size() > 1 && !def_.isLetter) ? theme_.smallFont : theme_.keyFont;
    p.setFont(f);
    p.setPen(text);
    p.drawText(rect(), Qt::AlignCenter, label);

    // Caps Lock uses its own dusty-blue cap and a filled lock badge, so it is
    // visually distinct from the terracotta sticky-modifier one-shot underline
    // and latched dot. This also keeps the state readable without relying on
    // color alone.
    if (def_.type == KeyType::Caps && active_) {
        const QColor badge = text;
        const qreal bx = r.right() - 17.0;
        const qreal by = r.top() + 6.0;
        p.setPen(QPen(badge, 1.6, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(QRectF(bx + 2.5, by - 2.0, 7.0, 7.0), 180 * 16, 180 * 16);
        p.setPen(Qt::NoPen);
        p.setBrush(badge);
        p.drawRoundedRect(QRectF(bx, by + 2.0, 12.0, 8.0), 2.0, 2.0);
    }

    // Sticky modifier state: underline = one-shot, dot = latched. Color is not
    // the only state cue, which keeps the keyboard usable for color-vision
    // deficiencies and monochrome screenshots.
    const bool sticky = def_.type == KeyType::Shift || def_.type == KeyType::Ctrl ||
                         def_.type == KeyType::Alt || def_.type == KeyType::Super;
    if (active_ && sticky) {
        if (latched_) {
            QColor dot = text;
            dot.setAlpha(200);
            p.setPen(Qt::NoPen);
            p.setBrush(dot);
            p.drawEllipse(QPointF(r.right() - 8.0, r.top() + 8.0), 2.6, 2.6);
        } else {
            QColor underline = text;
            underline.setAlpha(190);
            p.setPen(QPen(underline, 2.0, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(QPointF(r.center().x() - r.width() * 0.18, r.bottom() - 6.0),
                       QPointF(r.center().x() + r.width() * 0.18, r.bottom() - 6.0));
        }
    }
}

} // namespace pastelkeys
