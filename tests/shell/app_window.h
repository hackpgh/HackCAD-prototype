// The window of the app with a new project, for the tests of what is in it; each test derives and adds what it looks at.
#pragma once

#include "project.h"
#include "settings.h"
#include "start_window.h"

#include <QApplication>
#include <QFont>
#include <QTreeWidget>
#include <QString>
#include <QStringList>
#include <QWidget>

using Qt::StringLiterals::operator""_s;

// The app with a project of a type and its tool sets, in a large window.
struct AppWindow {
    Project project;
    Settings settings;
    StartWindow window{project, settings};

    explicit AppWindow(const QStringList &toolSets = {}, const QString &type = u"print3d"_s) {
        window.files().create({type, u"cam-slider"_s, {}, toolSets});
        window.resize(1600, 1000);
        window.show();
        QApplication::processEvents();
    }
    template <typename Widget = QWidget> Widget *find(const QString &name) const { return window.findChild<Widget *>(name); }
    // The names of the shelves of the library.
    QStringList shelves() const {
        QStringList names;
        const auto *tree = find<QTreeWidget>(u"SCR-LIB-01.E2"_s);
        for (int i = 0; i < tree->topLevelItemCount(); ++i)
            names << tree->topLevelItem(i)->text(0);
        return names;
    }
};

// Another font for the whole app, until the end of a test.
struct AppFont {
    QFont usual = QApplication::font();
    void set(double points) const {
        auto font = usual;
        font.setPointSizeF(points);
        QApplication::setFont(font);
        QApplication::processEvents();
    }
    AppFont() = default;
    AppFont(const AppFont &) = delete;
    AppFont &operator=(const AppFont &) = delete;
    ~AppFont() { QApplication::setFont(usual); }
};
