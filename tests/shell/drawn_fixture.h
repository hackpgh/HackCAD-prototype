// A window with an open sketch that the tests draw in with the pointer and the keys. Used by viewport_drawing_test and
// viewport_edit_test.
#pragma once

#include "sketch_bar.h"
#include "sketch_mode.h"
#include "viewport_fixture.h"
#include "value_field.h"
#include "value_in_place.h"
#include "workspace_frame.h"

#include <QAction>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>

#include <cmath>

using namespace Qt::StringLiterals;

// A window with an empty sketch on the Top plane, seen from above, 4 pixels to the millimetre.
struct Drawn : Opened {
    explicit Drawn(QSize size = {1280, 800}) : Opened("", size) {
        if (!QTest::qWaitForWindowActive(&window)) // a key reaches a tool only in the active window
            qWarning("the window did not become active");
        runCommand(project, "create_part", R"({"name":"Part 1"})");
        runCommand(project, "add_sketch", R"({"part":"part-1","entities":[],"constraints":[]})");
        mode().open(u"sketch-1"_s);
        straight();
    }
    void straight() { view.setCamera({{0, 20, 0}, 0, 90, view.height() / 4.0, false}); }

    // Opens another sketch on the same plane, with these entities and constraints.
    void openWith(const QByteArray &entities, const QByteArray &constraints = {}) {
        QVERIFY2(runCommand(project, "add_sketch", R"({"part":"part-1","entities":[)" + entities + R"(],"constraints":[)" + constraints + "]}"),
                 qPrintable(project.problem()));
        mode().open(u"sketch-2"_s);
        straight();
    }
    // Draws a shape with a command, as a tool would.
    void have(const QByteArray &shape, const QByteArray &points, const QByteArray &values) {
        QVERIFY2(runCommand(project, "draw_shape",
                            R"({"feature":")" + sketch().id.toUtf8() + R"(","shape":")" + shape + R"(","points":[)" + points + R"(],"values":[)" +
                                values + R"(],"automatic":true,"reach":0.5})"),
                 qPrintable(project.problem()));
    }

    SketchMode &mode() { return window.findChild<WorkspaceFrame *>()->sketchMode(); }
    SketchBar &bar() { return *window.findChild<SketchBar *>(); }
    const SketchState &sketch() { return *mode().sketch(); }
    QPointF at(double x, double y) { return seen(mode().sketch()->place.at({x, y})); }
    void pick(double x, double y, Qt::KeyboardModifiers keys = {}) { click(at(x, y), keys); }
    void pull(double x, double y, double toX, double toY) { drag(Qt::LeftButton, at(x, y), at(toX, toY)); }
    void press(Qt::Key key, Qt::KeyboardModifiers keys = {}) {
        const auto there = [this] { return window.focusWidget() ? window.focusWidget() : &view; };
        QTest::keyClick(there(), key, keys);
        if (keys & Qt::ShiftModifier) // let go, or Qt takes it as held for the clicks that follow
            QTest::keyRelease(there(), Qt::Key_Shift);
    }
    void type(const QString &text, Qt::KeyboardModifiers keys = {}) {
        for (const auto letter : text)
            QTest::keyClick(window.focusWidget(), letter.toLatin1(), keys);
    }
    QString hint() const { return window.findChild<QLabel *>(u"hint"_s)->text(); }
    QList<QLineEdit *> fields() const {
        QList<QLineEdit *> found;
        for (auto *field : view.findChildren<QLineEdit *>(u"sketchValue"_s))
            if (field->isVisible())
                found << field;
        return found;
    }
    // The field on the label of a size, and its line; none while nobody is asked.
    ValueInPlace *inPlace() const {
        auto *field = view.findChild<ValueInPlace *>();
        return field->isOpen() ? field : nullptr;
    }
    QLineEdit *line() const {
        if (const auto *open = inPlace())
            for (const auto *field : open->findChildren<ValueField *>(u"value"_s))
                if (field->isVisible())
                    return field->line();
        return nullptr;
    }
    // Types over what that line has, and Enter; the keys go to where they are, as on a keyboard.
    void answer(const QString &text) {
        QVERIFY(line());
        QCOMPARE(window.focusWidget(), line());
        type(text);
        press(Qt::Key_Return);
    }
    QString reason() const {
        const auto *label = view.findChild<QLabel *>(u"sketchReason"_s);
        return label->isVisible() ? label->text() : QString();
    }
    QAction *tool(const QString &name) { return bar().findChild<QAction *>(u"sketch-"_s + name); }

    QList<QJsonObject> shapes(const QString &kind, bool construction = false) {
        QList<QJsonObject> found;
        for (const auto &value : mode().sketch()->entities)
            if (const auto shape = value.toObject(); shape["kind"_L1].toString() == kind && shape["construction"_L1].toBool() == construction)
                found << shape;
        return found;
    }
    QByteArray asked() { return R"({"sketch":")" + sketch().id.toUtf8() + R"("})"; }
    QJsonArray constraints() {
        const auto text = project.query(u"sketch"_s, asked());
        return QJsonDocument::fromJson(text.value_or(QByteArray())).object()["constraints"_L1].toArray();
    }
    QStringList rules() {
        QStringList found;
        for (const auto &value : constraints())
            found << value["type"_L1].toString();
        found.sort();
        return found;
    }
    QString state() {
        const auto text = project.query(u"sketch_state"_s, asked());
        return QJsonDocument::fromJson(text.value_or(QByteArray())).object()["state"_L1].toString();
    }
    QStringList signs() {
        QStringList found;
        for (const auto &mark : mode().drawing().marks())
            found << mark.rule;
        return found;
    }
};

inline Vec2 point(const QJsonValue &value) { return {value[0].toDouble(), value[1].toDouble()}; }
inline double apart(const Vec2 &a, const Vec2 &b) { return length(a - b); }
// The direction of a line, in degrees.
inline double slope(const QJsonObject &line) {
    const auto way = point(line["end"_L1]) - point(line["start"_L1]);
    return std::atan2(way.y, way.x) * 57.29577951308232;
}
