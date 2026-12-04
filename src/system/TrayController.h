#pragma once

#include <QObject>

class QAction;
class QActionGroup;
class QMenu;

class KStatusNotifierItem;

namespace pastelkeys {

class InputController;
class KeyboardWindow;
class Settings;

// System tray presence for Plasma via KStatusNotifierItem.
class TrayController : public QObject {
    Q_OBJECT
public:
    TrayController(KeyboardWindow* window, InputController* input,
                   Settings* settings, QObject* parent = nullptr);

    void notifyInputUnavailable();

private:
    void rebuildMenu();
    void rebuildScreenMenu();
    void updateVisibilityAction();
    void updateOptionChecks();

    KeyboardWindow* window_ = nullptr;
    InputController* input_ = nullptr;
    Settings* settings_ = nullptr;

    KStatusNotifierItem* item_ = nullptr;
    QMenu* menu_ = nullptr;
    QAction* showAction_ = nullptr;
    QAction* autostartAction_ = nullptr;
    QAction* ctrlShiftPasteAction_ = nullptr;
    QAction* themeAutoAction_ = nullptr;
    QAction* themeLightAction_ = nullptr;
    QAction* themeDarkAction_ = nullptr;
    QAction* sizeSmallAction_ = nullptr;
    QAction* sizeMediumAction_ = nullptr;
    QAction* sizeLargeAction_ = nullptr;
    QMenu* screenMenu_ = nullptr;
};

} // namespace pastelkeys
