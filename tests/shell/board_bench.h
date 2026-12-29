// The window of an electronics project with its board page, and what a test does there with the pointer and the keys.
#pragma once

#include "app_window.h"
#include "board_mode.h"
#include "board_page.h"
#include "board_panel.h"
#include "board_paper.h"
#include "graphics.h"
#include "joinery_table.h"
#include "library_rail.h"
#include "tool_register.h"
#include "viewport_fixture.h"
#include "waiting.h"

#include <QAbstractButton>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace board_bench {

using namespace Qt::StringLiterals;
using joinery_table::run;

struct Bench {
    QTemporaryDir folder;
    AppWindow app{{}, u"electronics"_s};
    Project &project = app.project;
    StartWindow &window = app.window;

    Bench() {
        app.settings.setProfileFolder(folder.path());
        rail().readLibrary();
        [this] { QVERIFY(QTest::qWaitFor([this] { return !rail().isReading() && rail().parts(); }, 20000)); }();
        [this] { QVERIFY(windowHasKeys(window)); }();
    }
    LibraryRail &rail() const { return *window.findChild<LibraryRail *>(); }
    BoardMode &mode() const { return *window.findChild<BoardMode *>(); }
    BoardPaper &paper() const { return mode().page().paper(); }
    BoardPanel &panel() const { return mode().panel(); }
    bool ready() const {
        settleLayout();
        const bool read = project.waitForRebuild() && QTest::qWaitFor([this] { return !mode().isReading(); }, 30000);
        settleLayout();
        return read;
    }
    bool make(const QString &type, const QJsonObject &args) const { return run(project, type, args); }
    bool change(const QString &type, QJsonObject args) const {
        args[u"layout"_s] = u"layout-1"_s;
        return run(project, type, args);
    }
    bool place(const QString &part, double x, double y) const { return change(u"place_on_board"_s, {{u"part"_s, part}, {u"x"_s, x}, {u"y"_s, y}}); }
    bool placeNew(const QString &library, double x, double y) const {
        return change(u"place_on_board"_s, {{u"library"_s, library}, {u"x"_s, x}, {u"y"_s, y}});
    }
    bool open() const {
        window.tools().start(u"place_part"_s);
        window.tools().endActive();
        return mode().isShown() && ready();
    }
    template <typename Widget> Widget *in(const QString &name) const { return panel().findChild<Widget *>(name); }
    void click(const QString &button) const {
        auto *found = mode().page().findChild<QAbstractButton *>(button);
        if (!found)
            found = in<QAbstractButton>(button);
        QVERIFY2(found, qPrintable(button));
        QTest::mouseClick(found, Qt::LeftButton);
        settleLayout();
    }
    void type(const QString &field, const QString &text, Qt::Key end = Qt::Key_Tab) const {
        auto *line = in<QLineEdit>(field);
        QVERIFY2(line, qPrintable(field));
        line->setFocus();
        line->selectAll();
        QTest::keyClicks(line, text);
        QTest::keyClick(line, end);
        settleLayout();
    }
    QPoint at(double x, double y) const { return paper().toWidget({x, y}).toPoint(); }
    // The pointer without a button down. QTest::mouseMove() would push the pointer of the computer, which may do nothing.
    void move(const QPointF &to) const {
        const QPointF there = at(to.x(), to.y());
        QMouseEvent event(QEvent::MouseMove, there, paper().mapToGlobal(there), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&paper(), &event);
    }
    void clickAt(double x, double y, Qt::MouseButton button = Qt::LeftButton) const {
        move({x, y});
        QTest::mouseClick(&paper(), button, {}, at(x, y));
        [this] { QVERIFY(ready()); }();
    }
    // Drags, and stays with the button down when `lets` is false.
    void drag(const QPointF &from, const QPointF &to, bool lets = true) const {
        QTest::mousePress(&paper(), Qt::LeftButton, {}, at(from.x(), from.y()));
        QTest::mouseMove(&paper(), at((from.x() + to.x()) / 2, (from.y() + to.y()) / 2));
        QTest::mouseMove(&paper(), at(to.x(), to.y()));
        [this] { QVERIFY(ready()); }();
        if (lets)
            letGo(to);
    }
    void letGo(const QPointF &to) const {
        QTest::mouseRelease(&paper(), Qt::LeftButton, {}, at(to.x(), to.y()));
        [this] { QVERIFY(ready()); }();
    }
    QString said() const { return mode().page().said(); }
    QString checked() const { return in<QLabel>(u"checkResult"_s)->text(); }
    QJsonObject part(const QString &id) const { return paper().part(id); }
    int boards() const {
        const auto text = project.query(u"netlist"_s, "{}");
        return static_cast<int>(QJsonDocument::fromJson(text.value_or("{}")).object()[u"layouts"].toArray().size());
    }
    // How often a line of the board changes to a colour and back: many times when it is drawn dashed.
    int dashes(const QPointF &from, const QPointF &to, const QColor &colour) const {
        const auto image = paper().grab().toImage();
        const auto start = paper().toWidget(from) * image.devicePixelRatio(), end = paper().toWidget(to) * image.devicePixelRatio();
        const int steps = static_cast<int>(QLineF(start, end).length());
        const QPointF across(-(end - start).y() / std::max(1, steps), (end - start).x() / std::max(1, steps));
        const int reach = static_cast<int>(std::ceil(4 * image.devicePixelRatio()));
        int turns = 0;
        bool was = false;
        for (int step = 0; step <= steps; ++step) {
            const auto pixel = start + (end - start) * step / std::max(1, steps);
            bool is = false;
            for (int beside = -reach; beside <= reach; ++beside)
                if (const auto spot = (pixel + across * beside / 2).toPoint(); image.valid(spot)) {
                    const auto found = image.pixelColor(spot);
                    is = is || std::abs(found.red() - colour.red()) + std::abs(found.green() - colour.green()) + std::abs(found.blue() - colour.blue()) < 40;
                }
            turns += is && !was ? 1 : 0;
            was = is;
        }
        return turns;
    }
};

} // namespace board_bench
