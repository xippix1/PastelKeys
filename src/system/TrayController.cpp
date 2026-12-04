#include "system/TrayController.h"

#include "core/Settings.h"
#include "inject/InputController.h"
#include "system/Autostart.h"
#include "ui/KeyboardWindow.h"

#include <KStatusNotifierItem>

#include <QAction>
#include <QActionGroup>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QIcon>
#include <QMenu>
#include <QScreen>

namespace pastelkeys {
namespace {

struct SizePreset {
    const char* label;
    int width;
    int height;
};

constexpr SizePreset kSizePresets[] = {
    {"Compact 720x320", 720, 320},
    {"Standard 960x430", 960, 430},
    {"Large 1200x560", 1200, 560},
};

} // namespace

TrayController::TrayController(KeyboardWindow* window, InputController* input,
                               Settings* settings, QObject* parent)
    : QObject(parent), window_(window), input_(input), settings_(settings) {
    item_ = new KStatusNotifierItem(QStringLiteral("pastelkeys"), this);
    item_->setCategory(KStatusNotifierItem::ApplicationStatus);
    item_->setStatus(KStatusNotifierItem::Active);
    item_->setTitle(QStringLiteral("PastelKeys"));
    item_->setIconByName(QStringLiteral("pastelkeys"));
    item_->setToolTipIconByName(QStringLiteral("pastelkeys"));
    item_->setToolTipTitle(QStringLiteral("PastelKeys"));
    item_->setToolTipSubTitle(QStringLiteral("Floating on-screen keyboard"));

    rebuildMenu();
    item_->setContextMenu(menu_);

    connect(item_, &KStatusNotifierItem::activateRequested, this,
            [this](bool, const QPoint&) { window_->toggleVisible(); });
    connect(window_, &KeyboardWindow::visibilityChanged, this,
            [this](bool) { updateVisibilityAction(); });

    updateVisibilityAction();
}

void TrayController::rebuildMenu() {
    menu_ = new QMenu();
    connect(menu_, &QMenu::aboutToShow, this, [this]() {
        rebuildScreenMenu();
        updateOptionChecks();
    });

    showAction_ = menu_->addAction(QStringLiteral("Hide keyboard"));
    connect(showAction_, &QAction::triggered, this,
            [this]() { window_->toggleVisible(); });

    menu_->addSeparator();

    QMenu* themeMenu = menu_->addMenu(QStringLiteral("Theme"));
    auto* themeGroup = new QActionGroup(this);
    themeGroup->setExclusive(true);

    themeAutoAction_ = themeMenu->addAction(QStringLiteral("Follow system"));
    themeAutoAction_->setCheckable(true);
    themeGroup->addAction(themeAutoAction_);

    themeLightAction_ = themeMenu->addAction(QStringLiteral("Light"));
    themeLightAction_->setCheckable(true);
    themeGroup->addAction(themeLightAction_);

    themeDarkAction_ = themeMenu->addAction(QStringLiteral("Dark"));
    themeDarkAction_->setCheckable(true);
    themeGroup->addAction(themeDarkAction_);

    connect(themeAutoAction_, &QAction::triggered, this, [this]() {
        window_->setThemeMode(Settings::ThemeMode::Auto);
        updateOptionChecks();
    });
    connect(themeLightAction_, &QAction::triggered, this, [this]() {
        window_->setThemeMode(Settings::ThemeMode::Light);
        updateOptionChecks();
    });
    connect(themeDarkAction_, &QAction::triggered, this, [this]() {
        window_->setThemeMode(Settings::ThemeMode::Dark);
        updateOptionChecks();
    });

    QMenu* sizeMenu = menu_->addMenu(QStringLiteral("Size"));
    sizeSmallAction_ = sizeMenu->addAction(QString::fromLatin1(kSizePresets[0].label));
    sizeMediumAction_ = sizeMenu->addAction(QString::fromLatin1(kSizePresets[1].label));
    sizeLargeAction_ = sizeMenu->addAction(QString::fromLatin1(kSizePresets[2].label));
    QAction* const sizeActions[] = {sizeSmallAction_, sizeMediumAction_,
                                    sizeLargeAction_};
    for (int i = 0; i < 3; ++i) {
        sizeActions[i]->setCheckable(true);
        connect(sizeActions[i], &QAction::triggered, this, [this, i]() {
            window_->setKeyboardSize(kSizePresets[i].width,
                                     kSizePresets[i].height);
            updateOptionChecks();
        });
    }

    screenMenu_ = menu_->addMenu(QStringLiteral("Move to screen"));
    connect(screenMenu_, &QMenu::aboutToShow, this,
            [this]() { rebuildScreenMenu(); });

    menu_->addSeparator();

    autostartAction_ = menu_->addAction(QStringLiteral("Start at login"));
    autostartAction_->setCheckable(true);
    autostartAction_->setChecked(autostart::isEnabled());
    connect(autostartAction_, &QAction::toggled, this, [this](bool on) {
        autostart::setEnabled(on, QCoreApplication::applicationFilePath());
    });

    ctrlShiftPasteAction_ =
        menu_->addAction(QStringLiteral("Unicode: paste as Ctrl+Shift+V"));
    ctrlShiftPasteAction_->setCheckable(true);
    ctrlShiftPasteAction_->setChecked(
        settings_->pasteChord.contains(QLatin1String("shift")));
    connect(ctrlShiftPasteAction_, &QAction::toggled, this, [this](bool on) {
        settings_->pasteChord = on ? QStringLiteral("ctrl+shift+v")
                                   : QStringLiteral("ctrl+v");
        settings_->save();
        input_->setPasteChord(settings_->pasteChord);
    });

    menu_->addSeparator();

    QAction* resetModifiers =
        menu_->addAction(QStringLiteral("Reset modifiers"));
    connect(resetModifiers, &QAction::triggered, this,
            [this]() { window_->resetModifiers(); });

    QAction* resetPosition = menu_->addAction(QStringLiteral("Reset position"));
    connect(resetPosition, &QAction::triggered, this,
            [this]() { window_->resetGeometry(); });

    menu_->addSeparator();

    QAction* about = menu_->addAction(QStringLiteral("About PastelKeys"));
    connect(about, &QAction::triggered, this, [this]() {
        if (!item_)
            return;
        item_->showMessage(
            QStringLiteral("PastelKeys"),
            QStringLiteral("Version %1\nA floating pastel on-screen keyboard "
                           "for KDE Plasma 6 on Wayland.")
                .arg(QCoreApplication::applicationVersion()),
            QStringLiteral("pastelkeys"), 8000);
    });

    QAction* quit = menu_->addAction(QStringLiteral("Quit PastelKeys"));
    connect(quit, &QAction::triggered, this, [this]() {
        input_->releaseAll();
        QCoreApplication::quit();
    });

    updateOptionChecks();
}

void TrayController::rebuildScreenMenu() {
    if (!screenMenu_)
        return;
    screenMenu_->clear();

    const QList<QScreen*> screens = QGuiApplication::screens();
    for (QScreen* screen : screens) {
        const QString name = screen->name();
        QAction* action =
            screenMenu_->addAction(QStringLiteral("%1 (%2x%3)")
                                       .arg(name)
                                       .arg(screen->geometry().width())
                                       .arg(screen->geometry().height()));
        action->setCheckable(true);
        action->setChecked(name == window_->screenName());
        // Resolve by name at trigger time so unplugging a monitor cannot leave
        // a dangling QScreen pointer in the connection.
        connect(action, &QAction::triggered, this, [this, name]() {
            for (QScreen* candidate : QGuiApplication::screens()) {
                if (candidate->name() == name) {
                    window_->moveToScreen(candidate);
                    return;
                }
            }
        });
    }

    if (screens.isEmpty())
        screenMenu_->addAction(QStringLiteral("No screens detected"))
            ->setEnabled(false);
}

void TrayController::updateOptionChecks() {
    if (!settings_)
        return;

    if (themeAutoAction_)
        themeAutoAction_->setChecked(settings_->theme == Settings::ThemeMode::Auto);
    if (themeLightAction_)
        themeLightAction_->setChecked(settings_->theme == Settings::ThemeMode::Light);
    if (themeDarkAction_)
        themeDarkAction_->setChecked(settings_->theme == Settings::ThemeMode::Dark);

    QAction* const sizeActions[] = {sizeSmallAction_, sizeMediumAction_,
                                    sizeLargeAction_};
    for (int i = 0; i < 3; ++i) {
        if (!sizeActions[i])
            continue;
        sizeActions[i]->setChecked(settings_->width == kSizePresets[i].width &&
                                   settings_->height == kSizePresets[i].height);
    }

    if (ctrlShiftPasteAction_)
        ctrlShiftPasteAction_->setChecked(
            settings_->pasteChord.contains(QLatin1String("shift")));
}

void TrayController::updateVisibilityAction() {
    if (!showAction_)
        return;
    showAction_->setText(window_->isVisible() ? QStringLiteral("Hide keyboard")
                                              : QStringLiteral("Show keyboard"));
}

void TrayController::notifyInputUnavailable() {
    if (!item_)
        return;
    item_->showMessage(
        QStringLiteral("PastelKeys"),
        QStringLiteral("Typing is unavailable: %1").arg(input_->unavailableReason()),
        QStringLiteral("pastelkeys"), 8000);
}

} // namespace pastelkeys
