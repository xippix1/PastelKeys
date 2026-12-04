#pragma once

#include <QString>

namespace pastelkeys::autostart {

QString desktopFilePath();
bool isEnabled();
void setEnabled(bool enabled, const QString& execPath);

} // namespace pastelkeys::autostart
