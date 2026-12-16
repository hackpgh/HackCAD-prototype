// A sketch to measure in with the Dimension tool, and shapes and rules for it as a project has them.
#pragma once

#include "drawn_fixture.h"

#include <QMenu>

#include <algorithm>
#include <cmath>

inline const double TURN = 3.14159265358979323846 / 180;

inline QByteArray line(const char *id, double x, double y, double toX, double toY, const char *more = "") {
    const auto number = [](double value) { return QByteArray::number(value, 'g', 17); };
    return QByteArray(R"({"id":")") + id + R"(","kind":"line","start":[)" + number(x) + "," + number(y) + R"(],"end":[)" + number(toX) + "," + number(toY) + "]" + more + "}";
}
inline QByteArray circle(const char *id, double x, double y, double radius) {
    return QByteArray(R"({"id":")") + id + R"(","kind":"circle","center":[)" + QByteArray::number(x) + "," + QByteArray::number(y) + R"(],"radius":)" + QByteArray::number(radius) + "}";
}
inline QByteArray rule(const char *id, const char *type, const QByteArray &refs, const QByteArray &more = {}) {
    return QByteArray(R"({"id":")") + id + R"(","type":")" + type + R"(","refs":[)" + refs + "]" + more + "}";
}
inline QByteArray of(const char *entity, const char *at = nullptr) { return QByteArray(R"({"entity":")") + entity + (at ? QByteArray(R"(","at":")") + at : QByteArray()) + "\"}"; }

struct Measuring : Drawn {
    explicit Measuring(QSize size = {1280, 800}) : Drawn(size) {}

    SketchDimension &measuring() { return mode().findChild<SketchHelpers *>()->measuring; }
    const std::vector<SketchMarks::Mark> &marks() {
        view.offScreen();
        return mode().marks().marks();
    }
    // The dimensions there are, by what they say, in their order.
    QStringList sizes() {
        marks();
        QStringList texts;
        for (const auto &row : mode().rules().rows())
            if (row.isDimension())
                texts << markOf(row.id()).sign.text;
        return texts;
    }
    SketchMarks::Mark markOf(const QString &rule) {
        for (const auto &mark : marks())
            if (mark.rule == rule)
                return mark;
        return {};
    }
    SketchMarks::Mark saying(const QString &text) {
        for (const auto &mark : marks())
            if (mark.sign.text == text)
                return mark;
        return {};
    }
    // The ghost as it is drawn, the one that a click places first.
    std::vector<SketchSign> ghost() {
        view.offScreen();
        return measuring().signs();
    }
    QString first() {
        const auto all = ghost();
        return all.empty() ? QString() : all.front().text;
    }
    void point(double x, double y) { move(at(x, y)); }
    void rightClick(const QPointF &place) {
        move(place);
        mouse(QEvent::MouseButtonPress, place, Qt::RightButton, Qt::RightButton);
        mouse(QEvent::MouseButtonRelease, place, Qt::RightButton, Qt::NoButton);
    }
    QMenu *menu() const {
        for (auto *open : view.findChildren<QMenu *>(u"sizeMenu"_s))
            if (open->isVisible())
                return open;
        return nullptr;
    }
    // Takes an entry of the menu of a size, and closes the menu as the click would.
    void choose(const QString &text, const QString &name, const QString &entry = {}) {
        rightClick(saying(text).box.center());
        auto *open = menu();
        QVERIFY2(open, qPrintable(text));
        for (auto *action : open->findChildren<QAction *>(name))
            if (entry.isEmpty() || action->text() == entry) {
                QVERIFY(action->isEnabled());
                action->trigger();
                open->close();
                return;
            }
        QFAIL(qPrintable(name + u' ' + entry));
    }
    QJsonObject shape(const QString &id) { return entityOf(mode().sketch()->entities, id); }
    double radius(const QString &id) { return shape(id)["radius"_L1].toDouble(); }
    double length(const QString &id) {
        const auto one = shape(id);
        return apart(::point(one["start"_L1]), ::point(one["end"_L1]));
    }
    int dimensions() {
        const auto &rows = mode().rules().rows();
        return int(std::count_if(rows.begin(), rows.end(), [](const auto &row) { return row.isDimension(); }));
    }
};

// Two lines from (0,0), towards 0 and 105 degrees.
inline const QByteArray CORNER = line("line-1", 0, 0, 50, 0) + "," + line("line-2", 0, 0, 40 * std::cos(105 * TURN), 40 * std::sin(105 * TURN));
inline const QByteArray JOINED = rule("j-1", "coincident", of("line-1", "start") + "," + of("line-2", "start"));
inline const QByteArray HELD = JOINED + "," + rule("k-1", "lock", of("line-1", "start"), R"(,"locked":[0,0])") + "," + rule("k-2", "lock", of("line-1", "end"), R"(,"locked":[50,0])");

// What holds the edges of a slot together.
inline const QByteArray SLOT_RULES = rule("j-1", "coincident", of("line-1", "end") + "," + of("arc-2", "start")) + "," + rule("j-2", "coincident", of("arc-2", "end") + "," + of("line-3", "start")) + "," +
                              rule("j-3", "coincident", of("line-3", "end") + "," + of("arc-4", "start")) + "," + rule("j-4", "coincident", of("arc-4", "end") + "," + of("line-1", "start"));
