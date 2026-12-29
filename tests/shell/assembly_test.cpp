// The Assembly workspace: the placed parts in the view and in the tree, sub-assemblies, and simplified ones (SCR-ASM-01 E1, E2, E4, S1
// to S3, I4, A2; R-ASM-001, R-ASM-002, R-ASM-003).
#include "assembly_mode.h"
#include "assembly_properties.h"
#include "assembly_tree.h"
#include "assembly_work.h"
#include "graphics.h"
#include "length_field.h"
#include "model.h"
#include "model_tree.h"
#include "status_block.h"
#include "viewport_fixture.h"
#include "waiting.h"
#include "workspace_frame.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMenu>
#include <QTemporaryDir>
#include <QTreeWidget>
#include <QtTest>

#include <cmath>
#include <memory>
#include <numbers>

using namespace Qt::StringLiterals;

namespace {

// A project with the blocks "Block" (40 x 40 x 10) and "Block" (20 x 20 x 20), and Assembly shown.
struct Assembled : Opened {
    WorkspaceFrame &frame = *window.findChild<WorkspaceFrame *>();
    AssemblyMode &mode = *frame.modes().find<AssemblyMode>();
    AssemblyWork &work = mode.work();

    Assembled() : Opened("", {1700, 1000}) { // wide enough for the panels to show
        addBlock(project, 1);
        addBlock(project, 2, R"("width":20,"depth":20,"distance":20)");
        runCommand(project, "rename_part", R"({"part":"part-1","name":"Plate"})");
        runCommand(project, "rename_part", R"({"part":"part-2","name":"Post"})");
        frame.setWorkspace(WorkspaceFrame::Assembly);
        settleLayout();
    }
    void run(const char *command, const QByteArray &args) { QVERIFY2(runCommand(project, command, args), qPrintable(project.problem())); }
    // Places a part with its middle here.
    void put(int part, double x, double y) {
        run("insert_instance", R"({"part":"part-)" + QByteArray::number(part) + R"(","at":[1,0,0,0,1,0,0,0,1,)" + QByteArray::number(x) + "," +
                                   QByteArray::number(y) + ",0]}");
    }
    // Plate and Post in the sub-assembly inst-3 "Gantry", and another plate beside it.
    void gantry() {
        put(1, 0, 0);
        put(2, 100, 0);
        run("create_assembly", R"({"name":"Gantry","instances":["inst-1","inst-2"]})");
        put(1, 0, 150);
        view.setCamera({{50, 75, 0}, 0, 90, 300, false});
        settleLayout();
    }
    QTreeWidget &rows() { return *window.findChild<QTreeWidget *>(u"assembly-rows"_s); }
    QStringList texts() {
        QStringList found;
        for (int i = 0; i < rows().topLevelItemCount(); ++i)
            found << rows().topLevelItem(i)->text(0);
        return found;
    }
    template <typename Widget> Widget &field(const char *name) { return *window.findChild<Widget *>(QLatin1StringView(name)); }
    QAction &action(const char *name) { return *window.findChild<QAction *>(QLatin1StringView(name)); }
    QString pill() { return frame.findChild<StatusBlock *>()->pill().text(); }
    void key(int key, Qt::KeyboardModifiers keys = {}) {
        QKeyEvent event(QEvent::KeyPress, key, keys);
        QApplication::sendEvent(&view, &event);
    }
    Vec3 shift(const QString &path) { return work.list().placementOf(path).shift; }
};

#define COMPARE_POINT(actual, x_, y_, z_)                                                                                                             \
    do {                                                                                                                                              \
        const Vec3 found_ = actual;                                                                                                                   \
        QVERIFY2(std::hypot(found_.x - (x_), found_.y - (y_), found_.z - (z_)) < 1e-3,                                                                \
                 qPrintable(u"%1, %2, %3"_s.arg(found_.x).arg(found_.y).arg(found_.z)));                                                              \
    } while (false)

} // namespace

class AssemblyTest : public QObject {
    Q_OBJECT
private slots:
    void beginsEmpty() { // S1
        Assembled app;
        QVERIFY(app.mode.isOpen());
        QVERIFY(app.work.scene().bodies().empty());
        QVERIFY(app.field<QLabel>("assembly-empty").isVisible());
        QVERIFY(app.mode.hint()->contains(u"Insert"_s));
        app.frame.setWorkspace(WorkspaceFrame::Model);
        QVERIFY(!app.mode.isOpen());
        QCOMPARE(app.view.scene().bodies().size(), std::size_t(2));
    }

    void insertsFromTheToolbar() { // E1, R-ASM-001 C1, C3
        Assembled app;
        auto &menu = app.field<QMenu>("assembly-sources");
        emit menu.aboutToShow();
        QAction *plate = nullptr;
        for (auto *one : menu.actions())
            if (one->text() == u"Plate"_s)
                plate = one;
        QVERIFY(plate);
        plate->trigger();
        plate->trigger();
        QCOMPARE(app.work.list().instances.size(), 2);
        QCOMPARE(app.texts(), QStringList{u"Plate × 2"_s});
        const auto &bodies = app.work.scene().bodies();
        QCOMPARE(bodies.size(), std::size_t(2));
        QCOMPARE(bodies.begin()->second.body.get(), bodies.rbegin()->second.body.get()); // R-ASM-003 C1: one mesh
        QVERIFY(app.shift(u"inst-2"_s).x >= 40);                                         // beside the first
        app.project.undo();
        QCOMPARE(app.work.list().instances.size(), 1);
    }

    void aChangeOfThePartShowsInEveryInstance() { // R-ASM-001 C2
        Assembled app;
        app.put(1, 0, 0);
        app.put(1, 100, 0);
        app.run("edit_extrude", R"({"feature":"extrude-1","distance":25})");
        QVERIFY(rebuilt(app.project));
        for (const auto &[id, placed] : app.work.scene().bodies())
            QVERIFY(std::abs(render::box_of(placed).high.z - 25) < 1e-3);
        COMPARE_POINT(app.shift(u"inst-2"_s), 100, 0, 0);
    }

    void choosesDragsAndNudges() { // A2, R-ASM-001 C6
        Assembled app;
        app.gantry();
        app.click(app.seen({0, 150, 10}));
        QCOMPARE(app.work.chosen(), QStringList{u"inst-4"_s});
        const auto from = app.seen({0, 150, 0});
        app.drag(Qt::LeftButton, from, from + QPointF(app.seen({30, 0, 0}) - app.seen({0, 0, 0})));
        const auto moved = app.shift(u"inst-4"_s);
        QVERIFY2(std::abs(moved.x - 30) < 1.5 && std::abs(moved.y - 150) < 1.5 && std::abs(moved.z) < 1e-6, qPrintable(QString::number(moved.x)));
        app.project.undo();
        COMPARE_POINT(app.shift(u"inst-4"_s), 0, 150, 0);

        app.key(Qt::Key_Right);
        app.key(Qt::Key_Right);
        const auto step = app.shift(u"inst-4"_s).x;
        QVERIFY(step > 0 && step < 5);
        app.project.undo(); // the two are one step
        COMPARE_POINT(app.shift(u"inst-4"_s), 0, 150, 0);
        app.key(Qt::Key_Delete);
        QCOMPARE(app.work.list().instances.size(), 3);
        app.project.undo();
        QCOMPARE(app.work.list().instances.size(), 4);
    }

    void aGroupMovesAsOne() { // R-ASM-002 C3
        Assembled app;
        app.gantry();
        app.click(app.seen({0, 0, 10}));
        QCOMPARE(app.work.chosen(), QStringList{u"inst-3"_s});
        QVERIFY(app.work.moveBy({150, 0, 0}));
        COMPARE_POINT(app.shift(u"inst-3/inst-1"_s), 150, 0, 0);
        COMPARE_POINT(app.shift(u"inst-3/inst-2"_s), 250, 0, 0);
    }

    void opensAGroupInPlace() { // R-ASM-002 TC-4: I4, C7
        Assembled app;
        app.gantry();
        QCOMPARE(app.texts(), (QStringList{u"Gantry · 2 parts"_s, u"Plate"_s}));
        emit app.rows().itemDoubleClicked(app.rows().topLevelItem(0), 0);
        QCOMPARE(app.work.open(), u"inst-3"_s);
        QCOMPARE(app.texts().first(), u"Gantry"_s);
        QCOMPARE(app.rows().topLevelItem(0)->childCount(), 2);
        app.click(app.seen({0, 0, 10}));
        QCOMPARE(app.work.chosen(), QStringList{u"inst-3/inst-1"_s});
        QVERIFY(app.mode.wantsEscape());
        app.mode.escape(); // lets go of the plate
        app.mode.escape(); // closes the group
        QVERIFY(app.work.open().isEmpty());
        app.doubleClick(app.seen({100, 0, 20})); // the same in the view
        QCOMPARE(app.work.open(), u"inst-3"_s);
    }

    void theRestIsDimmedWhileAGroupIsOpen() { // R-ASM-002 TC-4, C7
        if (const auto why = missingGraphics(); !why.isEmpty())
            QSKIP(qPrintable(why));
        Assembled app;
        app.gantry();
        const auto other = app.seen({0, 150, 10}).toPoint(), inside = app.seen({0, 0, 10}).toPoint();
        app.move({5, 5});
        const auto before = app.view.grab().toImage();
        const double ratio = double(before.width()) / app.view.width();
        app.work.openGroup(u"inst-3"_s);
        const auto during = app.view.grab().toImage();
        QVERIFY(difference(before.pixel(other * ratio), during.pixel(other * ratio)) > 20);
        QVERIFY(difference(before.pixel(inside * ratio), during.pixel(inside * ratio)) < 12);
        app.work.closeGroup();
        app.work.choose({});
        QVERIFY(difference(before.pixel(other * ratio), app.view.grab().toImage().pixel(other * ratio)) < 12);
    }

    void groupsAndDissolves() { // R-ASM-002 C1, C6
        Assembled app;
        app.put(1, 0, 0);
        app.put(2, 100, 20);
        app.work.choose({u"inst-1"_s, u"inst-2"_s});
        app.action("assembly-group").trigger();
        QCOMPARE(app.work.list().groups.size(), 1);
        QVERIFY(app.work.choseGroup());
        QVERIFY(app.work.moveBy({10, 0, 0}));
        app.action("assembly-dissolve").trigger();
        QCOMPARE(app.work.list().instances.size(), 2);
        COMPARE_POINT(app.shift(u"inst-2"_s), 110, 20, 0);
        QVERIFY(!app.action("assembly-dissolve").isEnabled());
    }

    void refusesAnAssemblyInsideItself() { // R-ASM-002 C5
        Assembled app;
        app.gantry();
        app.work.openGroup(u"inst-3"_s);
        const auto gantry = app.work.list().instance(u"inst-3"_s)->source;
        QVERIFY(!app.work.insert({{u"assembly"_s, gantry}}));
        QVERIFY(app.mode.hint()->contains(u"Gantry"_s));
    }

    void changesThePropertiesOfOne() { // R-ASM-001 C1
        Assembled app;
        app.put(1, 0, 0);
        app.work.choose({u"inst-1"_s});
        auto &x = app.field<LengthField>("assembly-position-x");
        QVERIFY(x.isVisible());
        emit x.lengthChanged(12);
        COMPARE_POINT(app.shift(u"inst-1"_s), 12, 0, 0);
        app.field<QDoubleSpinBox>("assembly-turn-z").setValue(90);
        const auto edge = app.work.list().placementOf(u"inst-1"_s).point({1, 0, 0});
        COMPARE_POINT(edge, 12, 1, 0);
        auto &as = app.field<QComboBox>("assembly-mode");
        as.setCurrentIndex(1);
        emit as.activated(1);
        QCOMPARE(app.work.list().instances.first().mode, u"reference"_s);
        app.field<QCheckBox>("assembly-shown").click();
        QVERIFY(app.work.list().instances.first().hidden);
        QVERIFY(app.work.scene().bodies().empty());
    }

    void anglesComeBack_data() {
        QTest::addColumn<QList<double>>("angles");
        QTest::newRow("one") << QList<double>{0, 0, 35};
        QTest::newRow("all") << QList<double>{20, -50, 130};
        QTest::newRow("on its side") << QList<double>{0, 90, 0};
        QTest::newRow("upside down") << QList<double>{180, 0, 0};
    }
    void anglesComeBack() {
        QFETCH(QList<double>, angles);
        const auto at = turnedBy({}, {angles[0], angles[1], angles[2]});
        const auto again = turnedBy({}, anglesOf(at));
        for (std::size_t i = 0; i < 9; ++i)
            QVERIFY(std::abs(at.turn[i] - again.turn[i]) < 1e-9);
    }

    void keepsAPartWithoutItsSource() { // S3, R-ASM-001 C4, C5
        Assembled app;
        app.put(1, 0, 0);
        app.put(2, 100, 0);
        app.run("delete_part", R"({"part":"part-1"})");
        QVERIFY(rebuilt(app.project));
        QCOMPARE(app.work.missing(), QStringList{u"inst-1"_s});
        QVERIFY2(app.pill().contains(u"1 missing"_s), qPrintable(app.pill()));
        app.work.choose({u"inst-1"_s});
        QVERIFY(app.field<QLabel>("assembly-missing").isVisible());
        auto &other = app.field<QComboBox>("assembly-other-part");
        const auto post = other.findText(u"Post"_s);
        QVERIFY(post > 0);
        other.setCurrentIndex(post);
        emit other.activated(post);
        QVERIFY(app.work.missing().isEmpty());
        COMPARE_POINT(app.shift(u"inst-1"_s), 0, 0, 0);
    }

    void drawsAFoldedGroupSimplified() { // R-ASM-003 TC-2: C4, C5, C7, S2
        Assembled app;
        QByteArray circles, regions; // a part with enough triangles to have a lighter mesh
        for (int i = 1; i <= 24; ++i) {
            const auto id = "\"circle-" + QByteArray::number(i) + '"';
            circles += (i > 1 ? "," : "") + (R"({"kind":"circle","radius":3,"center":[)" + QByteArray::number(i % 6 * 8) + ',' +
                                             QByteArray::number(i / 6 * 8) + R"(],"id":)" + id + '}');
            regions += (i > 1 ? "," : "") + id;
        }
        app.run("add_sketch", R"({"part":"part-2","constraints":[],"entities":[)" + circles + "]}");
        app.run("add_extrude", R"({"part":"part-2","sketch":"sketch-1","distance":40,"regions":[)" + regions + "]}");
        for (int i = 0; i < 24; ++i)
            app.put(2, 60. * (i % 6), 60. * (i / 6));
        QVERIFY(rebuilt(app.project));
        QByteArray all;
        for (int i = 1; i <= 24; ++i)
            all += (all.isEmpty() ? "\"inst-" : ",\"inst-") + QByteArray::number(i) + '"';
        app.run("create_assembly", R"({"name":"Gantry","instances":[)" + all + "]}");
        app.put(1, 500, 0);
        QCOMPARE(app.texts().first(), u"Gantry · 24 parts"_s);
        QVERIFY(app.work.simplified().isEmpty()); // nothing else is worked on
        const auto extent = [&app] {
            render::Bounds all{{1e9, 1e9, 1e9}, {-1e9, -1e9, -1e9}};
            for (const auto &[id, placed] : app.work.scene().bodies())
                if (id.starts_with("inst-25/")) {
                    const auto [low, high] = render::box_of(placed);
                    all.low = {std::min(all.low.x, low.x), std::min(all.low.y, low.y), std::min(all.low.z, low.z)};
                    all.high = {std::max(all.high.x, high.x), std::max(all.high.y, high.y), std::max(all.high.z, high.z)};
                }
            return all;
        };
        const auto full = extent();
        app.work.choose({u"inst-26"_s});
        QTRY_VERIFY(!app.work.isPreparing());
        QTRY_COMPARE(app.work.simplified(), QSet<QString>{u"inst-25"_s});
        QTRY_VERIFY2(app.pill().contains(u"Simplified: Gantry"_s), qPrintable(app.pill()));
        const auto light = extent();
        for (const auto &[a, b] : {std::pair{full.low, light.low}, {full.high, light.high}})
            QVERIFY(length(a - b) < 0.01 * length(full.high - full.low));
        app.work.choose({u"inst-25"_s});
        QVERIFY(app.work.simplified().isEmpty());
        QVERIFY(!app.pill().contains(u"Simplified"_s));
    }

    void savesAStepFile() { // R-ASM-003 C6
        Assembled app;
        app.gantry();
        QTemporaryDir folder;
        const auto path = folder.filePath(u"slider.step"_s);
        app.mode.setAskFile([&path](QWidget &, const QString &) { return path; });
        app.action("assembly-export").trigger();
        QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(path), 20000);
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const auto text = file.readAll();
        // Each source once, at three places.
        QCOMPARE(text.count("= PRODUCT('Plate'"), 1);
        QCOMPARE(text.count("= PRODUCT('Post'"), 1);
        QCOMPARE(text.count("NEXT_ASSEMBLY_USAGE_OCCURRENCE("), 3);
    }
};

QTEST_MAIN(AssemblyTest)
#include "assembly_test.moc"
