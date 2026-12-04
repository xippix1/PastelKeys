#include "inject/ClipboardInjector.h"

#include <KSystemClipboard>
#include <QClipboard>
#include <QHash>
#include <QMimeData>
#include <QTimer>
#include <QUrl>

#include <linux/input-event-codes.h>

namespace pastelkeys {
namespace {

struct ClipSnapshot {
    QHash<QString, QByteArray> data;
    QList<QUrl> urls;
    bool hasUrls = false;
    bool valid = false;
};

ClipSnapshot snapshotClipboard(KSystemClipboard* cb) {
    ClipSnapshot s;
    const QMimeData* m = cb->mimeData(QClipboard::Clipboard);
    if (!m)
        return s;
    s.valid = true;
    const QStringList formats = m->formats();
    for (const QString& f : formats)
        s.data.insert(f, m->data(f));
    s.hasUrls = m->hasUrls();
    if (s.hasUrls)
        s.urls = m->urls();
    return s;
}

void restoreClipboard(const ClipSnapshot& s) {
    if (!s.valid)
        return;
    auto* cb = KSystemClipboard::instance();
    if (!cb)
        return;
    auto* m = new QMimeData();
    for (auto it = s.data.constBegin(); it != s.data.constEnd(); ++it)
        m->setData(it.key(), it.value());
    if (s.hasUrls)
        m->setUrls(s.urls);
    cb->setMimeData(m, QClipboard::Clipboard);
}

} // namespace

ClipboardInjector::ClipboardInjector(IInputBackend* keys) : keys_(keys) {}

bool ClipboardInjector::available() const {
    return KSystemClipboard::instance() != nullptr;
}

void ClipboardInjector::setPasteChord(bool ctrl, bool shift) {
    chordCtrl_ = ctrl;
    chordShift_ = shift;
}

bool ClipboardInjector::pasteText(const QString& text) {
    if (text.isEmpty() || !keys_ || !keys_->isReady() || !available())
        return false;

    auto* cb = KSystemClipboard::instance();
    if (!cb)
        return false;

    const ClipSnapshot snapshot = snapshotClipboard(cb);

    auto* data = new QMimeData();
    data->setText(text);
    cb->setMimeData(data, QClipboard::Clipboard);

    Modifiers modifiers;
    modifiers.ctrl = chordCtrl_;
    modifiers.shift = chordShift_;
    const bool sent = keys_->tapCombo(modifiers, KEY_V);

    // Restore shortly after the target consumes the paste, but only if the
    // clipboard still contains exactly our text. If there was no previous
    // clipboard content, clear ours instead of leaving the user's text around.
    QTimer::singleShot(180, [snapshot, text]() {
        auto* clip = KSystemClipboard::instance();
        if (!clip)
            return;
        const QMimeData* current = clip->mimeData(QClipboard::Clipboard);
        if (!current || !current->hasText() || current->text() != text)
            return;
        if (snapshot.valid)
            restoreClipboard(snapshot);
        else
            clip->clear(QClipboard::Clipboard);
    });

    return sent;
}

} // namespace pastelkeys
