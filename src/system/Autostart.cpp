#include "system/Autostart.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QTextStream>

namespace pastelkeys::autostart {

QString desktopFilePath() {
    const QString dir =
        QStandardPaths::writableLocation(QStandardPaths::ConfigLocation) +
        QStringLiteral("/autostart");
    return dir + QStringLiteral("/pastelkeys.desktop");
}

bool isEnabled() { return QFile::exists(desktopFilePath()); }

void setEnabled(bool enabled, const QString& execPath) {
    const QString path = desktopFilePath();
    if (!enabled) {
        QFile::remove(path);
        return;
    }
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
        return;
    QTextStream ts(&f);
    ts << "[Desktop Entry]\n"
       << "Type=Application\n"
       << "Name=PastelKeys\n"
       << "Comment=Floating on-screen keyboard\n"
       << "Exec=\"" << execPath << "\"\n"
       << "Icon=pastelkeys\n"
       << "Terminal=false\n"
       << "X-GNOME-Autostart-enabled=true\n"
       << "X-KDE-autostart-after=panel\n";
}

} // namespace pastelkeys::autostart
