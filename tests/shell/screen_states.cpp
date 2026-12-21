#include "screen_states.h"

#include "interface_scale.h"
#include "left_behind.h"
#include "printer_profiles.h"
#include "project.h"
#include "screen_check.h"
#include "settings.h"

#include <QApplication>
#include <QPainter>
#include <QTimer>
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

// A function-local static: a registration in another file may run before or after any other, and before this file's own objects.
std::vector<ScreenSetup> &registry() {
    static std::vector<ScreenSetup> screens;
    return screens;
}

} // namespace

bool ScreenSetup::knows(const QString &state) const {
    return state.isEmpty() || states.contains(state) ||
           std::any_of(statePrefixes.begin(), statePrefixes.end(), [&](const QString &prefix) { return state.startsWith(prefix); });
}

ScreenRegistration::ScreenRegistration(ScreenSetup setup) {
    registry().push_back(std::move(setup));
}

const std::vector<ScreenSetup> &registeredScreens() {
    return registry();
}

const ScreenSetup *setupOf(const QString &screen) {
    const auto &all = registry();
    const auto found = std::find_if(all.begin(), all.end(), [&](const ScreenSetup &setup) { return setup.id == screen; });
    return found == all.end() ? nullptr : &*found;
}

bool needsGraphics(const QString &screen) {
    const auto *setup = setupOf(screen);
    return setup && setup->needsGraphics;
}

bool addParameter(Project &project, const QByteArray &name, const QByteArray &formula) {
    return runCommand(project, "add_parameter", R"({"name":")" + name + R"(","formula":")" + formula + R"(","kind":"length"})");
}

bool choosePrinter(Project &project, const Settings &settings, const QString &id) {
    const PrinterProfiles profiles(settings);
    const auto *printer = profiles.find(id);
    return printer && runCommand(project, "set_printer", QJsonDocument(QJsonObject{{u"printer"_s, printer->source}}).toJson(QJsonDocument::Compact));
}

void addValue(Project &project, const QByteArray &name, const QByteArray &formula, const QByteArray &kind, const QByteArray &group,
              const QByteArray &more) {
    runCommand(project, "add_parameter", R"({"name":")" + name + R"(","formula":")" + formula + R"(","kind":")" + kind + '"'
               + (group.isEmpty() ? QByteArray() : R"(,"group":")" + group + '"') + more + '}');
}

Opened openScreen(const QString &screen, const QString &state) {
    Opened opened;
    const auto *setup = setupOf(screen);
    if (!setup || !setup->knows(state))
        return opened;
    opened.settings->setScale(int(std::lround(interfaceScale() * 100))); // what the member has when it looks like this
    setup->open(opened, state);
    if (opened.window && !setup->keepsRebuiltTimer) { // 'Rebuilt in' goes after five seconds: gone at once, a slow machine shows the same
        if (auto *timer = opened.window->findChild<QTimer *>(u"rebuiltTimer"_s)) {
            timer->setInterval(0);
            while (timer->isActive())
                QApplication::processEvents();
        }
    }
    return opened;
}

QImage pictureOf(const Opened &opened, QSize size) {
    auto picture = takePicture(*opened.window, size);
    if (opened.popup) {
        auto *popup = opened.popup();
        if (!popup || !QTest::qWaitForWindowExposed(popup))
            return {};
        picture = opened.window->grab().toImage(); // opening it may have changed what is below
        QPainter painter(&picture);
        painter.drawPixmap(opened.window->mapFromGlobal(popup->pos()), popup->grab());
        for (auto *other : opened.window->findChildren<QWidget *>())
            if (other != popup && other->isWindow() && other->isVisible())
                painter.drawPixmap(opened.window->mapFromGlobal(other->pos()), other->grab());
    }
    return picture;
}

double contrast(const QColor &a, const QColor &b) {
    const auto luminance = [](const QColor &colour) {
        const auto linear = [](double part) { return part <= 0.04045 ? part / 12.92 : std::pow((part + 0.055) / 1.055, 2.4); };
        return 0.2126 * linear(colour.redF()) + 0.7152 * linear(colour.greenF()) + 0.0722 * linear(colour.blueF());
    };
    const auto [dark, light] = std::minmax({luminance(a), luminance(b)});
    return (light + 0.05) / (dark + 0.05);
}
