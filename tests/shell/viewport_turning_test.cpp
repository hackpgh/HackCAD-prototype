// The turning profile in the window: the half outline against the centre line, its ghost, its sizes, the square top and Revolve leg
// (R-WOOD-013, SCR-WOOD-06).
#include "app_window.h"
#include "face_menu.h"
#include "sketch_mode.h"
#include "sketch_turning.h"
#include "step_edit.h"
#include "table_leg.h"
#include "theme.h"
#include "turning_panel.h"
#include "value_field.h"
#include "value_in_place.h"
#include "viewport_fixture.h"
#include "workspace_frame.h"

#include <QAccessible>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>

#include <algorithm>
#include <cmath>

class ViewportTurningTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void sizesAndFaultsWhileDrawing();
    void aSizeAsksForItsStation();
    void theMenuOfAFace();
    void theToolAsksForAFace();
    void squareAboveAndRevolve();
    void theStepOpensAgain();
};

VIEWPORT_INIT_TEST_CASE(ViewportTurningTest)

namespace {

using namespace Qt::StringLiterals;
using table_leg::INCH;

QStringList said; // what screen readers were told, through hear()

void hear(QAccessibleEvent *event) {
    if (event->type() == QAccessible::Announcement)
        said << static_cast<QAccessibleAnnouncementEvent *>(event)->message();
}

struct Turnery {
    AppWindow app{{}, u"woodworking"_s};
    Project &project = app.project;
    StartWindow &window = app.window;
    Viewport &view = window.viewport();

    SketchMode &mode() const { return window.frame().sketchMode(); }
    TurningPanel &panel() const { return *window.findChild<TurningPanel *>(); }
    template <typename Widget> Widget &in(const QString &name) const { return *panel().findChild<Widget *>(name); }
    QPushButton &revolve() const { return in<QPushButton>(u"turningRevolve"_s); }
    QString problem() const {
        const auto &label = in<QLabel>(u"turningProblem"_s);
        return label.isVisible() ? label.text() : QString();
    }
    QString hint() const { return window.findChild<QLabel *>(u"hint"_s)->text(); }
    bool opened() const {
        return QTest::qWaitFor([this] { return mode().sketch().has_value() && !view.isMoving(); }, 20000);
    }
    // The point of the open sketch, so far from the centre line and from the top end, in inches.
    QPointF at(double out, double down) const {
        const auto place = view.camera().project(mode().sketch()->place.at({out * INCH, -down * INCH}), {double(view.width()), double(view.height())}).at;
        return {place.x, place.y};
    }
    void mouse(QEvent::Type type, const QPointF &place, Qt::MouseButton button, Qt::MouseButtons buttons, Qt::KeyboardModifiers keys = {}) const {
        QMouseEvent event(type, place, view.mapToGlobal(place), button, buttons, keys);
        QApplication::sendEvent(&view, &event);
    }
    void click(const QPointF &place, Qt::KeyboardModifiers keys = {}) const {
        mouse(QEvent::MouseMove, place, Qt::NoButton, Qt::NoButton, keys);
        mouse(QEvent::MouseButtonPress, place, Qt::LeftButton, Qt::LeftButton, keys);
        mouse(QEvent::MouseButtonRelease, place, Qt::LeftButton, Qt::NoButton, keys);
    }
    void drag(const QPointF &from, const QPointF &to) const {
        mouse(QEvent::MouseMove, from, Qt::NoButton, Qt::NoButton);
        mouse(QEvent::MouseButtonPress, from, Qt::LeftButton, Qt::LeftButton);
        for (int i = 1; i <= 10; ++i)
            mouse(QEvent::MouseMove, from + (to - from) * i / 10, Qt::NoButton, Qt::LeftButton);
        mouse(QEvent::MouseButtonRelease, to, Qt::LeftButton, Qt::NoButton);
    }
    QLineEdit *sizeField() const {
        const auto *field = view.findChild<ValueInPlace *>();
        if (!field || !field->isOpen())
            return nullptr;
        for (const auto *value : field->findChildren<ValueField *>(u"value"_s))
            if (value->isVisible())
                return value->line();
        return nullptr;
    }
    void answer(const QString &text) const {
        auto *line = sizeField();
        QVERIFY(line);
        line->selectAll();
        QTest::keyClicks(line, text);
        QTest::keyClick(line, Qt::Key_Return);
    }
    QJsonObject shape(const QString &id) const {
        for (const auto &one : mode().sketch()->entities)
            if (one["id"_L1] == id)
                return one.toObject();
        return {};
    }
    // Where a place of the profile is, in inches from the centre line and from the top end.
    QPointF end(const QString &line, const QString &which = u"end"_s) const {
        const auto place = shape(line)[which].toArray();
        return {place[0].toDouble() / INCH, -place[1].toDouble() / INCH};
    }
    // What the sketch adds to the picture, as lines in the plane.
    render::View drawn() const {
        render::View seen;
        mode().draw(seen, ViewColours());
        return seen;
    }
    // Whether a dash of the other half is there, but for a gap between two dashes.
    bool ghostAt(double out, double down) const {
        const auto wanted = mode().sketch()->place.at({out * INCH, -down * INCH});
        const auto all = drawn();
        return std::ranges::any_of(all.layers, [&](const auto &layer) {
            return layer.body && std::ranges::any_of(layer.body->segments, [&](const auto &one) {
                       return length(Vec3{one.from[0], one.from[1], one.from[2]} - wanted) < 4 || length(Vec3{one.to[0], one.to[1], one.to[2]} - wanted) < 4;
                   });
        });
    }
    void setSquare(const QString &text) const {
        auto *line = in<ValueField>(u"turningSquare"_s).line();
        line->setFocus();
        line->selectAll();
        if (text.isEmpty())
            QTest::keyClick(line, Qt::Key_Delete);
        else
            QTest::keyClicks(line, text);
        QTest::keyClick(line, Qt::Key_Tab);
    }
};

// A blank with an open and still empty turning profile.
bool begun(const Turnery &on) {
    if (!table_leg::blank(on.project) || !table_leg::start(on.project))
        return false;
    on.mode().open(u"sketch-1"_s);
    return on.opened();
}

} // namespace

// R-WOOD-013 TC-3: C2, C3, C6.
void ViewportTurningTest::sizesAndFaultsWhileDrawing() {
    const Turnery on;
    QVERIFY2(begun(on), qPrintable(on.project.problem()));
    QVERIFY(on.panel().isVisible());
    QCOMPARE(on.problem(), QString()); // nothing is wrong before it has begun
    QVERIFY(!on.revolve().isEnabled());
    QCOMPARE(on.hint(), u"Press L and draw half of the outline, on one side of the centre line · Hold Alt for a slight taper"_s);

    on.mode().useTool(u"line"_s);
    on.click(on.at(0.6, 6), Qt::AltModifier); // without the rules that a line takes by itself
    on.click(on.at(0.9, 9), Qt::AltModifier);
    on.mode().useTool({});
    QCOMPARE(on.mode().sketch()->entities.size(), 2);
    const auto drawn = on.end(u"line-2"_s);
    QVERIFY(on.ghostAt(-drawn.x(), drawn.y())); // the other half is there at once
    QCOMPARE(on.problem(), u"Close the outline at the centre line"_s);

    on.mode().useTool(u"dimension"_s);
    on.click(on.at(drawn.x(), drawn.y()));
    on.click(on.at(1.8, drawn.y() + 0.5));
    on.answer(u"1 1/2"_s);
    QCOMPARE(on.end(u"line-2"_s).x(), 0.75);
    QVERIFY(on.ghostAt(-0.75, on.end(u"line-2"_s).y()));
    QTRY_VERIFY(on.sizeField());
    QTest::keyClick(on.sizeField(), Qt::Key_Escape); // no station
    QVERIFY(!on.sizeField());
    on.mode().useTool({});
    const auto rows = on.mode().rules().rows();
    const auto size = std::ranges::find_if(rows, [](const auto &row) { return row.isDimension(); });
    QVERIFY(size != rows.end());
    QVERIFY(joinery_table::run(on.project, u"change_rule"_s, {{u"feature"_s, u"sketch-1"_s}, {u"rule"_s, size->id()}, {u"value"_s, u"2 1/2 in"_s}}));
    QTRY_VERIFY(on.problem().contains(u"The blank is 2 1/4 in"_s));
    QVERIFY(on.hint().contains(u"The blank is 2 1/4 in"_s));
    QVERIFY(!on.revolve().isEnabled());

    const auto start = on.end(u"line-2"_s, u"start"_s);
    on.drag(on.at(start.x(), start.y()), on.at(-0.7, start.y()));
    QTRY_VERIFY(on.end(u"line-2"_s, u"start"_s).x() < 0);
    QTRY_VERIFY(on.problem().contains(u"Stay on one side of the centre line"_s));
    QVERIFY(!on.revolve().isEnabled());
}

// SCR-WOOD-06 I2, E3, A1: C2.
void ViewportTurningTest::aSizeAsksForItsStation() {
    const Turnery on;
    QVERIFY(begun(on));
    QVERIFY(table_leg::draw(on.project, table_leg::LEG));
    QCOMPARE(on.hint(), u"D, then a point of the outline, sets a diameter and its station"_s);
    on.mode().useTool(u"dimension"_s);
    const auto place = table_leg::LEG[3];
    on.click(on.at(place.first, place.second));
    on.click(on.at(2, place.second));
    on.answer(u"1 1/2"_s);
    QTRY_VERIFY(on.sizeField()); // the station, by itself
    on.answer(u"6"_s);
    QVERIFY(!on.sizeField());
    QCOMPARE(on.end(u"line-4"_s), QPointF(0.75, 6));

    // What a screen reader says of it, when the keys choose it.
    on.mode().useTool({});
    QAccessible::setActive(true);
    const auto before = QAccessible::installUpdateHandler(hear);
    said.clear();
    on.view.setFocus();
    QTest::keyClick(&on.view, Qt::Key_Tab);
    QAccessible::installUpdateHandler(before);
    QVERIFY2(said.contains(u"Diameter 1 1/2 inches at 6 inches from the top"_s), qPrintable(said.join(u'|')));
}

// SCR-WOOD-06 I1: C1.
void ViewportTurningTest::theMenuOfAFace() {
    const Turnery on;
    QVERIFY(table_leg::blank(on.project));
    QVERIFY(QTest::qWaitFor([&] { return on.view.scene().find("stock_cut-1") != nullptr; }, 20000));
    auto &faces = *on.window.findChild<FaceMenu *>();
    const auto entry = [&](int number) -> QAction * {
        if (!faces.showFor({.body = "stock_cut-1", .kind = render::Kind::face, .number = std::uint32_t(number)}, on.view.mapToGlobal(QPoint(50, 50))))
            return nullptr;
        return faces.menu()->findChild<QAction *>(u"turningProfile"_s);
    };
    bool started = false;
    for (int number = 0; number < 6 && !started; ++number) { // the two ends of the blank have no axis in them
        auto *profile = entry(number);
        QVERIFY(profile);
        QCOMPARE(profile->text(), u"Turning profile"_s);
        profile->trigger();
        faces.menu()->close();
        started = QTest::qWaitFor([&] { return on.mode().sketch().has_value(); }, 3000);
        if (!started)
            on.window.tools().endActive();
    }
    QVERIFY(started);
    QVERIFY(on.opened());
    QVERIFY(on.mode().turning().isOpen());
    QCOMPARE(on.shape(u"line-1"_s)["reference"_L1].toBool(), true);
    QCOMPARE(on.end(u"line-1"_s), QPointF(0, 18.25));
    // Leaving it with nothing drawn leaves no sketch behind.
    on.mode().finish();
    QTRY_COMPARE(on.project.parts().first().features.size(), 1);
}

void ViewportTurningTest::theToolAsksForAFace() {
    const Turnery on;
    QVERIFY(table_leg::blank(on.project));
    QVERIFY(QTest::qWaitFor([&] { return on.view.scene().find("stock_cut-1") != nullptr; }, 20000));
    on.view.zoomToFit();
    QVERIFY(QTest::qWaitFor([&] { return !on.view.isMoving(); }));
    on.window.tools().start(u"turning"_s);
    QCOMPARE(on.window.tools().active(), u"turning"_s);
    QVERIFY(on.hint().startsWith(u"Click a long side of a square blank"_s));
    on.click(QPointF(on.view.width() / 2.0, on.view.height() / 2.0));
    QVERIFY(on.opened());
    QVERIFY(on.mode().turning().isOpen());
}

// SCR-WOOD-06 E4, E5, I3: C4, C5.
void ViewportTurningTest::squareAboveAndRevolve() {
    const Turnery on;
    QVERIFY(table_leg::profile(on.project));
    on.mode().open(u"sketch-1"_s);
    QVERIFY(on.opened());
    QCOMPARE(on.problem(), QString()); // the outline is closed; without a square top the leg ends where it starts
    on.setSquare(u"4"_s);
    // The outline starts 5 in from the top: there is nothing between it and a square of 4 in.
    QVERIFY2(on.problem().startsWith(u"The outline starts 5 in from the top"_s), qPrintable(on.problem()));
    QVERIFY(!on.revolve().isEnabled());
    on.setSquare(u"5"_s);
    QCOMPARE(on.problem(), QString());
    QVERIFY(on.revolve().isEnabled());
    on.setSquare({}); // empty is round all over
    QVERIFY(on.revolve().isEnabled());
    QCOMPARE(on.mode().turning().square(), QString());
    on.setSquare(u"5"_s);
    on.revolve().click();
    QTRY_VERIFY(!on.mode().sketch());
    QVERIFY(on.project.waitForRebuild(120000));
    const auto &steps = on.project.parts().first().features;
    QCOMPARE(steps.last().type, u"turning"_s);
}

// R-HIST-013: the step opens its sketch again, and the field changes the step at once.
void ViewportTurningTest::theStepOpensAgain() {
    const Turnery on;
    QVERIFY(table_leg::turned(on.project));
    on.window.findChild<StepEdit *>()->edit(u"turning-1"_s);
    QVERIFY(on.opened());
    QCOMPARE(on.mode().sketch()->id, u"sketch-1"_s);
    QCOMPARE(on.in<ValueField>(u"turningSquare"_s).formula(), u"5 in"_s);
    on.setSquare(u"5 1/4"_s);
    QCOMPARE(on.problem(), QString());
    const auto now = QJsonDocument::fromJson(on.project.query(u"turning"_s, R"({"feature":"sketch-1"})").value_or(QByteArray())).object();
    QCOMPARE(now["square"_L1].toDouble(), 5.25 * INCH);
    QVERIFY(on.revolve().isEnabled());
    on.revolve().click();
    QTRY_VERIFY(!on.mode().sketch());
}

QTEST_MAIN(ViewportTurningTest)
#include "viewport_turning_test.moc"
