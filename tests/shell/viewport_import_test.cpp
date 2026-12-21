// What came from files in the 3D view: a reference is grey and seen through, keeps its shape, and its corners attract the pointer of a
// sketch; a part has the colours of its file (R-XCH-008 TC-2, R-XCH-006 C2).
#include "drawn_fixture.h"
#include "imported.h"

#include "edges_mode.h"
#include "edges_panel.h"
#include "import_mode.h"
#include "imported_bodies.h"

#include <QLabel>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QVector3D>

#include <cmath>

using namespace Qt::StringLiterals;

namespace {

// Brings a cube in as a reference and moves it; its ID, or nothing when that failed.
QString reference(Project &project, const QTemporaryDir &folder, double size, const Vec3 &at) {
    const auto path = folder.filePath(u"bracket.stl"_s);
    if (!putFile(path, cubeStl(size)) || !bringIn(project, path, true))
        return {};
    const auto id = u"import-1"_s;
    const auto args = uR"({"feature":"%1","at":[1,0,0,0,1,0,0,0,1,%2,%3,%4]})"_s.arg(id).arg(at.x).arg(at.y).arg(at.z);
    return runCommand(project, "move_reference", args.toUtf8()) && project.waitForRebuild() ? id : QString();
}

ImportedBodies &imported(StartWindow &window) { return window.findChild<ImportMode *>()->bodies(); }

} // namespace

class ViewportImportTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void aReferenceIsSeenThrough();
    void aReferenceKeepsItsShape();
    void aLineEndsOnACornerOfTheMesh();
};

VIEWPORT_INIT_TEST_CASE(ViewportImportTest)

// C4 and C5: 40 % of a neutral grey in front of a block and of the background, where it was moved to, and gone while it is hidden.
void ViewportImportTest::aReferenceIsSeenThrough() {
    const QTemporaryDir folder;
    Opened on;
    const auto id = reference(on.project, folder, 30, {0, -40, 0});
    QVERIFY2(!id.isEmpty(), qPrintable(on.project.problem()));
    on.look(StandardView::front, {20, 0, 15}, 60, false);
    on.move({2, 2}); // the pointer is on nothing
    const auto shown = on.view.capture();
    const double ratio = shown.width() / on.size().width;
    const auto pixel = [&](const QImage &image, double x, double z) {
        const auto at = on.seen({x, -40, z}) * ratio;
        return image.pixel(int(at.x()), int(at.y()));
    };
    imported(on.window).setHidden(id, true);
    const auto without = on.view.capture();
    const auto apart = [&](const QImage &image) { // of the place before the block and of that beside it
        const auto block = pixel(image, 12, 6), free = pixel(image, 12, 22);
        return QVector3D(float(qRed(block) - qRed(free)), float(qGreen(block) - qGreen(free)), float(qBlue(block) - qBlue(free)));
    };
    QVERIFY2(apart(without).length() > 40, qPrintable(QString::number(apart(without).length())));
    const double opacity = 1 - double(apart(shown).length() / apart(without).length());
    QVERIFY2(std::abs(opacity - 0.4) <= 0.02, qPrintable(QString::number(opacity)));
    // Neutral: what the reference adds to the background is as much of each colour.
    const QColor before(pixel(without, 12, 22)), after(pixel(shown, 12, 22));
    const auto added = [](int with, int behind) { return (with - 0.6 * behind) / 0.4; };
    const double red = added(after.red(), before.red()), green = added(after.green(), before.green()), blue = added(after.blue(), before.blue());
    QVERIFY2(std::max({red, green, blue}) - std::min({red, green, blue}) < 8, qPrintable(u"%1 %2 %3"_s.arg(red).arg(green).arg(blue)));
    QVERIFY(pixel(without, 35, 22) == pixel(shown, 35, 22)); // beside it
    QVERIFY(on.view.renderer().mistakes().empty());
    imported(on.window).setHidden(id, false);
    QCOMPARE(on.view.capture(), shown);
}

// C5: Fillet on it says why it cannot, and makes no step.
void ViewportImportTest::aReferenceKeepsItsShape() {
    const QTemporaryDir folder;
    Opened on("");
    const auto id = reference(on.project, folder, 10, {10, 0, 0});
    QVERIFY2(!id.isEmpty(), qPrintable(on.project.problem()));
    QCOMPARE(on.window.viewport().scene().bodies().at(id.toStdString())->bounds.low.x, 10.0);
    if (!QTest::qWaitForWindowActive(&on.window))
        qWarning("the window did not become active");
    on.look(StandardView::isometric, {15, 5, 5}, 40, false);
    on.view.setFocus();
    QTest::keyClick(&on.view, Qt::Key_F);
    QApplication::processEvents();
    auto &mode = *on.window.findChild<EdgesMode *>();
    QVERIFY(mode.isOn());
    for (const auto &point : {Vec3{15, 0, 10}, Vec3{15, 0, 5}}) { // one of its edges and one of its faces
        mode.panel().refuse({});
        on.click(on.seen(point));
        QStringList said;
        for (const auto *label : mode.panel().findChildren<QLabel *>())
            if (label->isVisibleTo(&mode.panel()))
                said << label->text();
        QVERIFY2(said.join(u'|').contains(u"References can't be changed"_s), qPrintable(said.join(u'|')));
        QCOMPARE(mode.panel().edgeCount(), 0);
    }
}

// C6: the end of a line within reach of a corner is that corner, exactly; with Alt it is where the pointer is, and so it is when the
// reference is hidden.
void ViewportImportTest::aLineEndsOnACornerOfTheMesh() {
    const QTemporaryDir folder;
    Drawn on;
    const auto id = reference(on.project, folder, 30, {10, 10, -40});
    QVERIFY2(!id.isEmpty(), qPrintable(on.project.problem()));
    on.straight(); // the view had fitted itself to the new body
    const auto draw = [&on](double x, double y, Qt::KeyboardModifiers keys = {}) {
        on.press(Qt::Key_L);
        on.pick(-50, -20, keys);
        on.move(on.at(x, y));
        on.pick(x, y, keys);
        on.press(Qt::Key_Escape);
        on.press(Qt::Key_Escape);
        const auto lines = on.shapes(u"line"_s);
        return lines.isEmpty() ? Vec2{} : point(lines.last()["end"_L1]);
    };
    const auto snapped = draw(11, 41);
    QCOMPARE(snapped.x, 10.0);
    QCOMPARE(snapped.y, 40.0);
    const auto beside = draw(41, 11, Qt::AltModifier);
    QVERIFY(apart(beside, {41, 11}) < 0.3 && apart(beside, {40, 10}) > 0.5);
    imported(on.window).setHidden(id, true);
    const auto none = draw(38.5, 41.5);
    QVERIFY2(apart(none, {40, 40}) > 0.5, qPrintable(u"%1 %2"_s.arg(none.x).arg(none.y)));
}

QTEST_MAIN(ViewportImportTest)
#include "viewport_import_test.moc"
