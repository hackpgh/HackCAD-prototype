// The bodies can be hidden while a sketch is open (R-SKT-048, SCR-SKETCH-01.E13, S10, I19, A4).
#include "drawn_fixture.h"
#include "bodies_button.h"
#include "interface_scale.h"
#include "sketch_project.h"
#include "theme.h"
#include "waiting.h"

#include <QAccessible>
#include <QFile>
#include <QHelpEvent>
#include <QLayout>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QToolTip>

#include <algorithm>
#include <cmath>

namespace {

const QString HIDE = u"Hide bodies: see only the sketch"_s, SHOW = u"Show bodies: see the sketch on the model"_s;

// Sketch 1 on the Top plane holds a rectangle of 100 x 60 mm from (0, 0), which Extrude 1 raises by 20 mm; it is open, seen from
// above, so that the body lies over it.
struct Hiding : Drawn {
    Hiding() {
        have("rectangle", "[0,0],[100,60]", "100,60");
        const auto text = project.query(u"sketch"_s, asked());
        const auto regions = QJsonDocument::fromJson(text.value_or(QByteArray())).object()["regions"_L1].toArray();
        QVERIFY(!regions.isEmpty());
        QVERIFY2(runCommand(project, "add_extrude",
                            R"({"part":"part-1","sketch":"sketch-1","regions":[")" + regions[0]["name"_L1].toString().toUtf8() + R"("],"distance":20})"),
                 qPrintable(project.problem()));
        QVERIFY(rebuilt(project));
        QTRY_VERIFY(!view.scene().bodies().empty());
        straight();
    }
    // Opens Sketch 2 on the Top plane, which comes after Extrude 1 and can project its edges, with a rectangle in it.
    void second() {
        openWith("");
        have("rectangle", "[10,10],[40,30]", "");
    }
    QWidget &row() { return *window.findChild<QWidget *>(u"SCR-SHELL-02.E10"_s); }
    BodiesButton &button() { return *window.findChild<BodiesButton *>(u"SCR-SKETCH-01.E13"_s); }
    // The tooltip that the pointer resting on the button brings.
    QString pointedTip() {
        QToolTip::hideText();
        QHelpEvent event(QEvent::ToolTip, button().rect().center(), button().mapToGlobal(button().rect().center()));
        QApplication::sendEvent(&button(), &event);
        return QToolTip::isVisible() ? QToolTip::text() : QString();
    }
    // The size of the bodies in the view, in mm, along x, y and z.
    Vec3 bodySize() {
        const auto bounds = view.scene().bounds();
        return bounds ? bounds->high - bounds->low : Vec3{};
    }
    // The dimension of 60 mm.
    QString sixty() {
        for (const auto &rule : constraints())
            if (rule["value"_L1].toDouble() == 60)
                return rule["id"_L1].toString();
        return {};
    }
    // What is under a place of the sketch, in the bodies that show.
    bool bodyAt(double x, double y, double reach = 0) {
        const auto place = at(x, y);
        return view.scene().pick(view.camera(), size(), {place.x(), place.y()}, reach).has_value();
    }
};

bool same(const Vec3 &a, const Vec3 &b) { return length(a - b) < 0.01; }

// Whether the colour of a picture at a place is about that one.
bool about(const QImage &image, QPoint at, const QColor &colour) {
    const QColor there = image.pixelColor(at);
    return std::abs(there.red() - colour.red()) + std::abs(there.green() - colour.green()) + std::abs(there.blue() - colour.blue()) < 24;
}

} // namespace

class ViewportBodiesTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void theButton();
    void onlyTheSketchStays();
    void theModelFollows();
    void projectShowsThem();
    void theChoiceIsTheMembers();
};

VIEWPORT_INIT_TEST_CASE(ViewportBodiesTest)

// R-SKT-048 TC-1, at 100 % and at 200 % interface scale
void ViewportBodiesTest::theButton() {
    for (const int scale : {100, 200}) {
        Hiding on;
        on.settings.setScale(scale);
        followAppearance(on.settings);
        QTRY_COMPARE(interfaceScale(), scale / 100.0);
        auto &button = on.button();
        QTRY_COMPARE(button.size(), QSize(24, 24) * (scale / 100));
        QVERIFY(button.isVisible());
        QVERIFY(button.text().isEmpty());
        const auto *layout = on.row().layout();
        QCOMPARE(layout->itemAt(layout->count() - 1)->widget(), &button); // at the right end
        const auto *marks = on.window.findChild<QWidget *>(u"SCR-SKETCH-01.E6"_s);
        const auto *style = on.window.findChild<QWidget *>(u"SCR-SKETCH-04.E6"_s);
        QVERIFY(marks->isVisible() && style->isVisible());
        QVERIFY(marks->geometry().right() < style->geometry().left() && style->geometry().right() < button.geometry().left());
        QCOMPARE(button.accessibleName(), u"Show bodies"_s);
        QVERIFY(button.isCheckable() && button.isChecked());
        QVERIFY(QAccessible::queryAccessibleInterface(&button)->state().checked);
        const auto ground = on.row().grab().toImage().scaled(on.row().size()).pixelColor(button.geometry().left() - 1, button.geometry().center().y());
        const QPoint inside(button.width() / 2, int(std::lround(2.5 * scale / 100))); // between the frame and the box
        auto look = button.grab().toImage().scaled(button.size());
        QVERIFY(about(look, inside, button.palette().color(QPalette::Highlight))); // framed and filled
        QCOMPARE(on.pointedTip(), HIDE);
        QCOMPARE(button.toolTip(), HIDE);

        QToolTip::hideText(); // by keyboard: Tab after the switch of the sizes
        on.window.findChild<QWidget *>(u"standardSizes"_s)->setFocus(Qt::TabFocusReason);
        QTest::keyClick(on.window.focusWidget(), Qt::Key_Tab);
        QCOMPARE(on.window.focusWidget(), &button);
        QTRY_VERIFY(QToolTip::isVisible());
        QCOMPARE(QToolTip::text(), HIDE);

        QTest::mouseClick(&button, Qt::LeftButton);
        QVERIFY(!button.isChecked());
        QVERIFY(!on.settings.showsBodiesInSketch());
        QVERIFY(!QAccessible::queryAccessibleInterface(&button)->state().checked);
        on.view.setFocus();
        look = button.grab().toImage().scaled(button.size());
        QVERIFY(about(look, inside, ground)); // without frame or background
        QCOMPARE(on.pointedTip(), SHOW);
        QToolTip::hideText();
        on.settings.setScale(100);
        followAppearance(on.settings);
    }
}

// R-SKT-048 TC-2
void ViewportBodiesTest::onlyTheSketchStays() {
    Hiding on;
    on.second();
    on.have("line", "[120,0],[120,40]", ""); // a line of its own, to be selected, beside the body
    on.tool(u"project"_s)->trigger();
    on.click(on.at(50, 60)); // the edge of the body at the back
    on.press(Qt::Key_Escape);
    QCOMPARE(linksOf(on.sketch()).size(), 1);
    on.pick(120, 20);
    const auto selected = on.mode().picks().items();
    QCOMPARE(selected.size(), 1);
    on.tool(u"line"_s)->trigger();
    QCOMPARE(on.mode().tool(), u"line"_s);
    QVERIFY(on.view.showsBodies());
    QVERIFY(on.bodyAt(50, 30));
    const auto camera = on.view.camera();
    const auto before = on.view.offScreen();

    QTest::mouseClick(&on.button(), Qt::LeftButton);
    QVERIFY(!on.view.showsBodies());
    QVERIFY(on.view.scene().bodies().empty());
    on.move(on.at(50, 31));
    on.move(on.at(50, 30));
    QVERIFY(!on.view.hovered());
    QVERIFY(!on.bodyAt(50, 30, 10));
    QVERIFY(!on.bodyAt(50, 60, 10)); // nor its edge
    QCOMPARE(on.view.camera().centre.x, camera.centre.x);
    QCOMPARE(on.view.camera().centre.y, camera.centre.y);
    QCOMPARE(on.view.camera().height, camera.height);
    QCOMPARE(on.mode().tool(), u"line"_s);
    QCOMPARE(on.mode().picks().items().size(), selected.size());
    QCOMPARE(linksOf(on.sketch()).size(), 1);
    QVERIFY(!on.mode().marks().marks().empty());
    const auto after = on.view.offScreen(); // the face of the body no longer covers the inside of the rectangle
    const auto middle = (on.at(50, 30) * (double(after.width()) / on.view.width())).toPoint(); // in pixels of the picture
    QVERIFY(after.pixelColor(middle) != before.pixelColor(middle));

    on.press(Qt::Key_Escape); // the tool
    on.mode().finish();
    QVERIFY(!on.mode().sketch());
    QVERIFY(on.view.showsBodies());
    QVERIFY(!on.view.scene().bodies().empty());
    QVERIFY(!on.button().isVisible());
    QVERIFY(!on.settings.showsBodiesInSketch()); // the next sketch opens without them
}

// R-SKT-048 TC-3
void ViewportBodiesTest::theModelFollows() {
    Hiding on;
    QVERIFY(same(on.bodySize(), {100, 60, 20}));
    QTest::mouseClick(&on.button(), Qt::LeftButton);
    QVERIFY(on.view.scene().bodies().empty());
    const auto rule = on.sixty();
    QVERIFY(!rule.isEmpty());
    QVERIFY2(runCommand(on.project, "change_rule", R"({"feature":"sketch-1","rule":")" + rule.toUtf8() + R"(","value":80})"),
             qPrintable(on.project.problem()));
    QVERIFY(rebuilt(on.project));
    QVERIFY(on.view.scene().bodies().empty());
    QSignalSpy rebuilds(&on.project, &Project::rebuildMoved);
    QTest::mouseClick(&on.button(), Qt::LeftButton);
    QVERIFY(same(on.bodySize(), {100, 80, 20}));
    QCOMPARE(rebuilds.size(), 0);
}

// R-SKT-048 TC-4
void ViewportBodiesTest::projectShowsThem() {
    Hiding on;
    on.second();
    QTest::mouseClick(&on.button(), Qt::LeftButton);
    QVERIFY(!on.view.showsBodies());
    on.tool(u"project"_s)->trigger();
    QVERIFY(on.view.showsBodies());
    on.click(on.at(50, 60));
    QCOMPARE(linksOf(on.sketch()).size(), 1);
    QVERIFY(on.view.showsBodies()); // it stays on
    on.press(Qt::Key_Escape);
    QVERIFY(on.mode().tool().isEmpty());
    QVERIFY(!on.view.showsBodies());
    QVERIFY(!on.button().isChecked());
    on.bar().use(u"sketch-project_from_part"_s); // the other way of Project
    QCOMPARE(on.mode().tool(), u"project_from_part"_s);
    QVERIFY(on.view.showsBodies());
    on.press(Qt::Key_Escape);
    QVERIFY(!on.view.showsBodies());
}

// R-SKT-048 TC-5
void ViewportBodiesTest::theChoiceIsTheMembers() {
    QTemporaryDir ana, ben, files;
    {
        Settings settings(ana.filePath(u"settings.ini"_s));
        QVERIFY(settings.showsBodiesInSketch());
        settings.setShowsBodiesInSketch(false);
    }
    QVERIFY(!Settings(ana.filePath(u"settings.ini"_s)).showsBodiesInSketch());
    QVERIFY(Settings(ben.filePath(u"settings.ini"_s)).showsBodiesInSketch());

    Hiding on;
    on.openWith(R"({"id":"l1","kind":"line","start":[0,80],"end":[40,80]})"); // sketch-2
    QVERIFY(on.view.showsBodies()); // a new member, as Ben
    const auto before = files.filePath(u"before.hcad"_s), after = files.filePath(u"after.hcad"_s);
    QVERIFY(on.project.save(before));
    QSignalSpy edits(&on.project, &Project::changed);
    on.settings.setShowsBodiesInSketch(false); // as Ana
    QVERIFY(!on.view.showsBodies());
    on.mode().finish();
    QVERIFY(on.view.showsBodies());
    on.mode().open(u"sketch-1"_s);
    QVERIFY(!on.view.showsBodies());
    QCOMPARE(edits.size(), 0);
    QVERIFY(on.project.save(after));
    QFile a(before), b(after);
    QVERIFY(a.open(QIODevice::ReadOnly) && b.open(QIODevice::ReadOnly));
    QVERIFY(a.readAll() == b.readAll()); // nothing of the choice

    on.mode().finish(); // another project
    QVERIFY(on.project.create(u"print3d"_s));
    runCommand(on.project, "create_part", R"({"name":"Part 1"})");
    runCommand(on.project, "add_extrude", R"({"part":"part-1","width":30,"depth":30,"distance":10})");
    runCommand(on.project, "add_sketch", R"({"part":"part-1","entities":[],"constraints":[]})");
    QVERIFY(rebuilt(on.project));
    QVERIFY(on.view.showsBodies());
    const auto features = on.project.features();
    const auto sketch = std::find_if(features.begin(), features.end(), [](const QString &id) { return id.startsWith(u"sketch-"_s); });
    QVERIFY(sketch != features.end());
    on.mode().open(*sketch);
    QVERIFY(on.mode().sketch());
    QVERIFY(!on.view.showsBodies());
}

QTEST_MAIN(ViewportBodiesTest)
#include "viewport_bodies_test.moc"
