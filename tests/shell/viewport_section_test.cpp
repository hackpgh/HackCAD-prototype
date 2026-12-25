// The section view in the window: R-VIEW-006 TC-1 and TC-2, SCR-SHELL-07 S1 to S3, I1 to I3 and A1.
#include "viewport_fixture.h"

#include "export_job.h"
#include "length_field.h"
#include "section_mode.h"
#include "tool_register.h"
#include "view_pill.h"

#include <QAbstractButton>
#include <QAction>
#include <QFile>
#include <QLabel>
#include <QMenu>
#include <QTemporaryDir>
#include <QToolButton>

#include <atomic>
#include <cmath>
#include <optional>

using namespace Qt::StringLiterals;

class ViewportSectionTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void aWallMeasuredOnScreen();
    void onlyAView();
    void everyWayInOpensIt();
    void theArrowMovesThePlane();
    void typedAndSteppedOffsets();
    void aPlaneBesideTheModel();
    void aPickedFace();
    void escAndTools();
    void thePictureOfTheProjectIsWhole();
};

VIEWPORT_INIT_TEST_CASE(ViewportSectionTest)

namespace {

using Plane = SectionPanel::Plane;

// The window with a closed box of 40 mm with a wall of 2 mm, seen from the front, orthographic, at 10 px per mm.
struct Sectioned : Opened {
    Sectioned() : Opened(R"("width":40,"depth":40,"distance":40)", {1900, 1000}) {
        if (!QTest::qWaitForWindowActive(&window))
            qWarning("the window did not become active");
        settle();
        run("add_shell", R"({"part":"part-1","body":"extrude-1","faces":[],"wall":2})");
        middle = (view.scene().bounds()->low + view.scene().bounds()->high) * 0.5;
        front();
    }
    void run(const char *command, const QByteArray &arguments) {
        QVERIFY2(runCommand(project, command, arguments), qPrintable(project.problem()));
        settle();
    }
    void settle() {
        QVERIFY(project.waitForRebuild());
        QVERIFY(QTest::qWaitFor([&] { return !view.isMoving(); }));
        QApplication::processEvents();
    }
    void front() { look(StandardView::front, middle, view.height() / 10.0, false); }
    // From the right and above, where the arrow of a front plane is seen from the side.
    void turn() { view.setCamera({middle, -30, 35, 90, true}); }
    // A post of 5 mm beside the box, wholly in front of the middle plane: extrude-2.
    void post() {
        run("add_sketch", u"{\"part\":\"part-1\",\"entities\":[{\"id\":\"circle-1\",\"kind\":\"circle\",\"center\":[%1,%2],\"radius\":5}],\"constraints\":[]}"_s
                              .arg(middle.x + 32)
                              .arg(middle.y - 12)
                              .toUtf8());
        const auto read = QJsonDocument::fromJson(project.query(u"sketch"_s, R"({"sketch":"sketch-1"})").value_or(QByteArray()));
        run("add_extrude", (u"{\"part\":\"part-1\",\"sketch\":\"sketch-1\",\"regions\":[\"%1\"],\"operation\":\"new_body\",\"distance\":30}"_s.arg(
                                read["regions"_L1][0]["name"_L1].toString()))
                               .toUtf8());
        QVERIFY(view.scene().find("extrude-2"));
    }

    SectionMode &mode() { return *window.findChild<SectionMode *>(); }
    SectionPanel &panel() { return *window.findChild<SectionPanel *>(); }
    LengthField &offset() { return *panel().findChild<LengthField *>(); }
    void press(const QString &name) {
        auto *button = panel().findChild<QAbstractButton *>(name);
        QVERIFY2(button && button->isVisible(), qPrintable(name));
        button->click();
        QApplication::processEvents();
    }
    void choose(Plane plane) { press(u"sectionPlane%1"_s.arg(int(plane) + 1)); }
    void type(const QString &text) {
        offset().setFocus();
        offset().selectAll();
        QTest::keyClicks(&offset(), text);
        QTest::keyClick(&offset(), Qt::Key_Return);
        QApplication::processEvents();
    }
    void key(Qt::Key key) {
        QTest::keyClick(window.focusWidget() ? window.focusWidget() : &view, key);
        QApplication::processEvents();
    }
    // How far the cut plane stands along Y from the middle.
    double depth() const { return view.cut() ? std::abs(view.cut()->distance / view.cut()->normal.y - middle.y) : -1; }
    std::optional<Item> under(const Vec3 &point) const {
        const auto at = seen(point);
        const auto hit = view.scene().pick(view.camera(), size(), {at.x(), at.y()});
        return hit ? std::optional(hit->item) : std::nullopt;
    }
    QByteArray stl() {
        const QTemporaryDir folder;
        const std::atomic<bool> stop = false;
        auto report = makeExport(project.takeExport(exportRequest({u"extrude-1"_s, u"extrude-2"_s}, u"normal"_s)), stop);
        if (!report.made)
            return {};
        const auto end = writeExport(*report.made, {.project = u"box"_s, .format = u"stl"_s, .slicer = {}, .folder = folder.path(), .onePerBody = false, .names = {}},
                                     [](std::size_t, double) { return false; });
        QFile file(folder.filePath(end.files.value(0).name));
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }

    Vec3 middle;
};

} // namespace

void ViewportSectionTest::aWallMeasuredOnScreen() {
    Sectioned on;
    on.mode().open();
    QVERIFY(on.panel().isVisible());
    QCOMPARE(on.panel().shown().plane, Plane::Front); // the plane most square to the view
    QVERIFY(on.view.scene().slice());
    QCOMPARE_LT(on.depth(), 0.01);
    on.press(u"sectionDone"_s); // without the plane and its arrow, which lie over the cut
    on.front();
    const auto image = on.view.offScreen();
    const double dots = image.width() / on.size().width;
    const auto at = [&](double x, double z) { return on.seen(on.middle + Vec3{x, 0, z}) * dots; };

    // Both walls in a row above the middle, and the floor and the ceiling in a column, 20 px wide each at 10 px per mm between the
    // middles of their two outlines. What lies between the walls is the far wall seen from the inside, plain.
    const auto outline = [&](const QPointF &from, const QPointF &to) { // the middle of the first dark line on the way, in steps of a dot
        const int steps = int(QLineF(from, to).length());
        const auto isDark = [&](int i) { return qGray(image.pixel((from + (to - from) * i / steps).toPoint())) < 110; };
        int first = 0;
        while (first < steps && !isDark(first))
            ++first;
        int last = first;
        while (last < steps && isDark(last + 1))
            ++last;
        return from + (to - from) * (first + last) / 2 / steps;
    };
    for (const auto &[outside, inside] : {std::pair(at(-24, 7), at(-10, 7)), std::pair(at(24, 7), at(10, 7)), std::pair(at(7, -24), at(7, -10)), std::pair(at(7, 24), at(7, 10))}) {
        const double width = QLineF(outline(outside, inside), outline(inside, outside)).length() / dots;
        QVERIFY2(std::abs(width - 20) <= 1, qPrintable(u"%1 px"_s.arg(width)));
    }
    // The hatching: along the wall two colours take turns.
    int changes = 0;
    const int x = int(at(-19, 0).x());
    for (int y = int(at(0, 15).y()) + 1; y < int(at(0, -15).y()); ++y)
        changes += difference(image.pixel(x, y), image.pixel(x, y - 1)) > 15;
    QVERIFY2(changes > 20, qPrintable(QString::number(changes)));
    QCOMPARE(mainColours(image.copy(QRect(at(-15, 15).toPoint(), at(15, 2).toPoint())), 0.5).size(), 1U); // the inside is empty

    on.mode().chip().click();
    on.type(u"5"_s);
    QCOMPARE(on.panel().shown().offset, 5.0);
    QVERIFY2(std::abs(on.depth() - 5) < 0.01, qPrintable(QString::number(on.depth())));
    const double shown = on.view.cut()->normal.y;
    QVERIFY(shown < 0); // the near half is hidden
    on.press(u"SCR-SHELL-07.E4"_s);
    QVERIFY(on.view.cut()->normal.y > 0); // and now the far one
    QVERIFY2(std::abs(on.depth() - 5) < 0.01, qPrintable(QString::number(on.depth())));
    QCOMPARE(on.under(on.middle + Vec3{7, 0, 7}).value().kind, Kind::face); // the front wall
}

void ViewportSectionTest::onlyAView() {
    Sectioned on;
    on.post();
    const auto whole = on.stl();
    QVERIFY(whole.size() > 1000);
    const QTemporaryDir folder;
    QVERIFY(on.project.save(folder.filePath(u"box.hackcad"_s)));
    const auto last = on.project.undoStep()->name;
    on.turn();
    const auto before = on.view.offScreen();
    on.front();

    on.mode().open();
    on.choose(Plane::Front);
    QVERIFY(on.view.scene().slice());
    const auto place = on.middle + Vec3{33, -12, -5};
    QVERIFY(!on.under(place)); // the post is hidden, wholly
    on.click(on.seen(place));
    QVERIFY(on.selected().empty());
    QCOMPARE(on.stl(), whole);

    QVERIFY(!on.mode().chip().isVisible());
    on.press(u"sectionDone"_s);
    QVERIFY(!on.panel().isVisible());
    QVERIFY(on.view.scene().slice());
    QVERIFY(on.mode().chip().isVisible());
    QCOMPARE(on.mode().chip().text(), u"Section on"_s);
    QTest::mouseClick(&on.mode().chip(), Qt::LeftButton);
    QVERIFY(on.panel().isVisible());
    QVERIFY(!on.mode().chip().isVisible());
    on.press(u"sectionClose"_s);
    QVERIFY(!on.mode().isOn());
    QVERIFY(!on.view.cut());
    QVERIFY(!on.mode().chip().isVisible());
    QCOMPARE(on.under(place).value().body, "extrude-2");
    QVERIFY(!on.project.saveState().unsaved);
    QCOMPARE(on.project.undoStep()->name, last);
    on.turn();
    QCOMPARE(on.view.offScreen(), before); // both are whole
}

// SCR-SHELL-07 I1.
void ViewportSectionTest::everyWayInOpensIt() {
    Sectioned on;
    auto *action = on.window.findChild<QAction *>(u"viewSection"_s);
    QVERIFY(action && on.window.findChild<QMenu *>(u"viewMenu"_s)->actions().contains(action));
    action->trigger();
    QVERIFY(on.mode().isPanelOpen());
    QVERIFY(on.offset().hasFocus()); // a number can be typed at once
    on.press(u"sectionClose"_s);
    QVERIFY(on.view.hasFocus());
    const auto entries = on.mode().searchEntries();
    QCOMPARE(entries.size(), 1);
    QCOMPARE(entries.first().name, u"Section"_s);
    QVERIFY(on.mode().useEntry(entries.first().id));
    QVERIFY(on.mode().isPanelOpen());
    Opened empty(QByteArray{});
    QVERIFY(!empty.window.findChild<QAction *>(u"viewSection"_s)->isEnabled()); // nothing to cut
}

// SCR-SHELL-07 E2, I2: the arrow takes the plane along, and the slice and the field follow while it is dragged.
void ViewportSectionTest::theArrowMovesThePlane() {
    Sectioned on;
    on.mode().open();
    on.turn();
    // Finds the arrow by where a press is taken, near the middle of the plane.
    const auto from = on.seen(on.middle), to = on.seen(on.middle + Vec3{0, 10, 0});
    const auto along = (to - from) / QLineF(from, to).length();
    on.mouse(QEvent::MouseButtonPress, from + along * 20, Qt::LeftButton, Qt::LeftButton);
    on.mouse(QEvent::MouseMove, from + along * 20 + (to - from) / 2, Qt::NoButton, Qt::LeftButton);
    const double half = on.panel().shown().offset;
    QVERIFY2(half > 3 && half < 7, qPrintable(QString::number(half)));
    QVERIFY(std::abs(on.depth() - half) < 0.01); // before the button is let go
    on.mouse(QEvent::MouseMove, from + along * 20 + (to - from), Qt::NoButton, Qt::LeftButton);
    on.mouse(QEvent::MouseButtonRelease, from + along * 20 + (to - from), Qt::LeftButton, Qt::NoButton);
    QVERIFY(on.panel().shown().offset > half);
    QVERIFY(on.selected().empty());
}

// SCR-SHELL-07 E3, A1.
void ViewportSectionTest::typedAndSteppedOffsets() {
    Sectioned on;
    on.mode().open();
    on.type(u"-0.5in"_s);
    QVERIFY(std::abs(on.panel().shown().offset + 12.7) < 1e-6);
    QVERIFY(std::abs(on.depth() - 12.7) < 0.01);
    on.type(u"3"_s);
    on.offset().setFocus();
    on.key(Qt::Key_Up);
    QCOMPARE(on.panel().shown().offset, 4.0);
    on.key(Qt::Key_Down);
    on.key(Qt::Key_Down);
    QCOMPARE(on.panel().shown().offset, 2.0);
    QVERIFY(std::abs(on.depth() - 2) < 0.01);
    on.run("set_units", R"({"units":"in_decimals"})");
    on.offset().setFocus();
    on.key(Qt::Key_Up);
    QVERIFY2(std::abs(on.panel().shown().offset - 2 - 25.4 / 16) < 0.02, qPrintable(QString::number(on.panel().shown().offset)));
}

// SCR-SHELL-07 S2.
void ViewportSectionTest::aPlaneBesideTheModel() {
    Sectioned on;
    on.mode().open();
    QVERIFY(on.panel().shown().say.isEmpty());
    on.type(u"30"_s);
    QCOMPARE(on.panel().shown().say, u"The plane doesn't touch the model"_s);
    QVERIFY(on.panel().shown().isWrong);
    QVERIFY(!on.view.scene().slice()); // the whole model shows
    QVERIFY(on.under(on.middle + Vec3{5, -20, 5}));
    on.type(u"10"_s);
    QVERIFY(on.panel().shown().say.isEmpty());
}

// SCR-SHELL-07 E1, S3: a flat face becomes the plane, a curved one is refused and the plane stays.
void ViewportSectionTest::aPickedFace() {
    Sectioned on;
    on.post();
    on.mode().open();
    on.choose(Plane::Top);
    on.type(u"-14"_s); // through the post too, whose side is seen
    on.view.setCamera({on.middle, -30, 35, 110, true});
    const auto kept = on.view.cut();
    on.choose(Plane::Face);
    QCOMPARE(on.panel().shown().say, u"Click a flat face of the model"_s);
    on.click({5, on.size().height - 150}); // on nothing: it goes on waiting
    QCOMPARE(on.panel().shown().say, u"Click a flat face of the model"_s);
    std::optional<Vec3> side;
    for (int i = 0; i < 36 && !side; ++i) {
        const double turn = i * 10 / 57.29577951308232;
        const Vec3 point = on.middle + Vec3{32 + 5 * std::cos(turn), -12 + 5 * std::sin(turn), -14};
        if (const auto item = on.under(point); item && item->body == "extrude-2" && item->kind == Kind::face)
            side = point;
    }
    QVERIFY(side);
    on.click(on.seen(*side));
    QCOMPARE(on.panel().shown().say, u"Pick a flat face"_s);
    QCOMPARE(on.view.cut(), kept);
    const Vec3 wall = on.middle + Vec3{4, -20, -12};
    QCOMPARE(on.under(wall).value().kind, Kind::face);
    on.click(on.seen(wall));
    QCOMPARE(on.panel().shown().plane, Plane::Face);
    QCOMPARE(on.panel().shown().offset, 0.0);
    QVERIFY(on.panel().shown().say.isEmpty());
    QVERIFY(on.selected().empty());
    on.type(u"1"_s); // into the body
    QVERIFY(on.view.scene().slice());
    QVERIFY(std::abs(on.depth() - 19) < 0.01);
    on.choose(Plane::Face);
    on.choose(Plane::Right); // instead of a click
    QVERIFY(on.panel().shown().say.isEmpty());
    QVERIFY(std::abs(on.view.cut()->normal.x) > 0.9);
}

// SCR-SHELL-07 I3, and what a tool that starts does.
void ViewportSectionTest::escAndTools() {
    Sectioned on;
    on.mode().open();
    on.key(Qt::Key_Escape); // from the field
    QVERIFY(!on.mode().isPanelOpen() && !on.mode().isOn());
    on.mode().open();
    on.view.setFocus();
    on.key(Qt::Key_Escape); // from the view
    QVERIFY(!on.mode().isOn());
    on.mode().open();
    on.window.tools().start(u"measure"_s);
    QApplication::processEvents();
    QVERIFY(!on.mode().isPanelOpen());
    QVERIFY(on.mode().isOn()); // one can measure inside
    QVERIFY(on.mode().chip().isVisible());
    on.mode().open();
    QVERIFY(on.window.tools().active().isEmpty());
    on.project.create(u"print3d"_s); // another project starts whole
    QVERIFY(!on.mode().isOn());
    QVERIFY(!on.view.cut());
}

// R-VIEW-006 C5: the picture in the list of projects is not cut.
void ViewportSectionTest::thePictureOfTheProjectIsWhole() {
    Sectioned on;
    on.turn();
    const auto before = on.view.offScreen();
    on.mode().open();
    QVERIFY(on.view.offScreen() != before);
    QCOMPARE(on.view.wholePicture(), before);
    QVERIFY(on.view.scene().slice());
}

QTEST_MAIN(ViewportSectionTest)
#include "viewport_section_test.moc"
