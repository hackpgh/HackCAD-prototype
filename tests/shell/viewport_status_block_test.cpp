// The status block in the lower right corner of the 3D view: its counts, the list of references with what can be done with each, the
// state that a member last chose, and its place under the step preview (R-VIEW-005 TC-1 to TC-5, SCR-SHELL-08, UXR-SHELL-007 V1).
#include "drawn_fixture.h"
#include "interface_scale.h"
#include "reference_status.h"
#include "sketch_overlays.h"
#include "status_block.h"
#include "step_views.h"
#include "timeline.h"

#include <QAbstractButton>
#include <QEnterEvent>
#include <QLabel>
#include <QTemporaryDir>

#include <memory>

namespace {

const QByteArray OPENINGS = R"([{"id":"circle-1","kind":"circle","center":[-20,10],"radius":6}])";
const QByteArray LOGO = R"([{"id":"line-1","kind":"line","start":[20,10],"end":[40,10]},{"id":"line-2","kind":"line","start":[40,10],"end":[40,30]}])";

// A board with an empty outline (sketch-1), and a case with the sketches "Case openings" (sketch-2) and "Logo" (sketch-3).
void haveSketches(Project &project) {
    runCommand(project, "create_part", R"({"name":"Case, front shell"})");
    for (const auto &entities : {OPENINGS, LOGO})
        runCommand(project, "add_sketch", R"({"part":"part-2","constraints":[],"entities":)" + entities + "}");
    runCommand(project, "rename_feature", R"({"feature":"sketch-2","name":"Case openings"})");
    runCommand(project, "rename_feature", R"({"feature":"sketch-3","name":"Logo"})");
}

void send(QWidget &widget, QEvent::Type type) {
    if (type == QEvent::Enter) {
        QEnterEvent event(QPointF(5, 5), QPointF(5, 5), widget.mapToGlobal(QPointF(5, 5)));
        QApplication::sendEvent(&widget, &event);
    } else {
        QEvent event(type);
        QApplication::sendEvent(&widget, &event);
    }
}

StatusBlock &blockOf(StartWindow &window) { return *window.findChild<WorkspaceFrame *>()->findChild<StatusBlock *>(); }

struct Block : Drawn {
    Block() {
        haveSketches(project);
        QApplication::processEvents();
        straight();
    }
    StatusBlock &block() { return blockOf(window); }
    QAbstractButton &pill() { return block().pill(); }
    QWidget &panel() { return block().panel(); }
    void refer(const QByteArray &sketch) {
        QVERIFY2(runCommand(project, "show_overlay", R"({"feature":"sketch-1","sketch":")" + sketch + R"("})"), qPrintable(project.problem()));
    }
    // A part of the app that counts two free things and none that are unmade, as the assembly and the electronics will.
    void countOthers(QObject &owner) {
        block().add(owner, {[] { return QList<StatusBlock::Count>{{2, u"2 free"_s, u"2 free parts"_s}, {0, u"0 unmade"_s, u"0 unmade"_s}}; }});
    }
    QWidget *row(const QString &source) {
        for (const auto &one : sketch().overlays)
            if (one.sketch == source)
                return panel().findChild<QWidget *>(u"reference-row-"_s + one.id);
        return nullptr;
    }
    // Whether everything in the open list has its whole height.
    bool isWhole() {
        QApplication::processEvents();
        for (const auto *part : panel().findChildren<QWidget *>())
            if (part->isVisible() && (qobject_cast<const QLabel *>(part) || qobject_cast<const QAbstractButton *>(part)) &&
                part->height() < part->minimumSizeHint().height())
                return false;
        return true;
    }
    static QAbstractButton &button(QWidget *row, const char *name) { return *row->findChild<QAbstractButton *>(QLatin1StringView(name)); }
    static QString text(QWidget *row, const char *name) { return row->findChild<QLabel *>(QLatin1StringView(name))->text(); }
};

} // namespace

class ViewportStatusBlockTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void onlyWithSomethingToReport();
    void theListOfReferences();
    void whatCollapsesIt();
    void theStateAMemberChose();
    void aSourceThatGoes();
    void aLostSource();
    void underThePreview();
    void besideTheCornerOfALowView();
};

VIEWPORT_INIT_TEST_CASE(ViewportStatusBlockTest)

// R-VIEW-005 TC-1 (C1, C2, C7), SCR-SHELL-08.A1.
void ViewportStatusBlockTest::onlyWithSomethingToReport() {
    Block on;
    QVERIFY(!on.pill().isVisible());
    QVERIFY(!on.panel().isVisible());
    on.press(Qt::Key_B); // nothing to open
    QVERIFY(!on.block().isExpanded());

    on.refer("sketch-2");
    QVERIFY(on.pill().isVisible());
    QCOMPARE(on.pill().text(), u"1 REF"_s);
    QCOMPARE(on.pill().accessibleName(), u"View status: 1 reference, collapsed"_s);
    on.refer("sketch-3");
    QObject others;
    on.countOthers(others);
    QCOMPARE(on.pill().text(), u"2 REF · 2 free"_s);
    QCOMPARE(on.pill().accessibleName(), u"View status: 2 references, 2 free parts, collapsed"_s);
    QCOMPARE(on.pill().objectName(), u"SCR-SHELL-08.E1"_s);
    const auto corner = on.view.rect().bottomRight() - on.pill().geometry().bottomRight();
    QCOMPARE(corner, QPoint(scaled(12), scaled(12)));

    on.window.resize(1400, 860); // it keeps to the corner
    QTRY_COMPARE(on.view.rect().bottomRight() - on.pill().geometry().bottomRight(), corner);
    on.mode().finish(); // the references are those of the open sketch
    QCOMPARE(on.pill().text(), u"2 free"_s);
}

// TC-2 (C3, C4, C5), SCR-SHELL-08 S3, S4, I4.
void ViewportStatusBlockTest::theListOfReferences() {
    Block on;
    on.refer("sketch-2");
    on.refer("sketch-3");
    QObject others;
    on.countOthers(others);
    on.press(Qt::Key_B);
    QVERIFY(on.block().isExpanded() && on.panel().isVisible());
    QCOMPARE(on.pill().accessibleName(), u"View status: 2 references, 2 free parts, expanded"_s);
    QVERIFY(on.panel().geometry().bottom() < on.pill().geometry().top());
    QVERIFY(on.view.rect().contains(on.panel().geometry()));
    QVERIFY(on.isWhole());
    auto *openings = on.row(u"sketch-2"_s);
    QCOMPARE(on.text(openings, "referenceName"), u"Case openings"_s);
    QCOMPARE(on.text(openings, "referenceSource"), u"Case, front shell · linked"_s);
    QCOMPARE(on.text(on.row(u"sketch-3"_s), "referenceName"), u"Logo"_s);
    QCOMPARE(on.text(on.row(u"sketch-3"_s), "referenceSource"), u"Case, front shell · linked"_s);

    send(on.panel(), QEvent::Enter);
    auto &eye = on.button(openings, "referenceShown");
    QCOMPARE(eye.accessibleName(), u"Hide reference Case openings"_s);
    QTest::mouseClick(&eye, Qt::LeftButton);
    QVERIFY(on.sketch().overlays.front().hidden);
    openings = on.row(u"sketch-2"_s);
    QVERIFY(openings); // it stays in the list
    QCOMPARE(on.button(openings, "referenceShown").accessibleName(), u"Show reference Case openings"_s);
    QVERIFY(!openings->findChild<QLabel *>(u"referenceName"_s)->isEnabled()); // grey
    QCOMPARE(on.pill().text(), u"2 REF · 2 free"_s);
    on.button(openings, "referenceShown").setFocus(Qt::TabFocusReason);
    QTest::keyClick(&on.button(openings, "referenceShown"), Qt::Key_Space);
    QVERIFY(!on.sketch().overlays.front().hidden);
    QCOMPARE(QApplication::focusWidget(), &on.button(on.row(u"sketch-2"_s), "referenceShown")); // the keys stay where they were

    QTest::mouseClick(&on.button(on.row(u"sketch-3"_s), "referenceCopy"), Qt::LeftButton);
    int lines = 0; // the lines are the sketch's own, and no reference any more
    for (const auto &entity : on.sketch().entities)
        lines += entity.toObject()[u"kind"_s] == u"line"_s;
    QCOMPARE(lines, 2);
    QVERIFY(!on.row(u"sketch-3"_s));
    QCOMPARE(on.pill().text(), u"1 REF · 2 free"_s);
    QVERIFY(on.block().isExpanded()); // the list is shorter, but the pointer went nowhere
    QVERIFY(on.isWhole());

    on.move({20, 20});
    QTRY_VERIFY(!on.block().isExpanded());
    QVERIFY(!on.panel().isVisible() && on.pill().isVisible());

    QTest::mouseClick(&on.pill(), Qt::LeftButton);
    QVERIFY(on.panel().isVisible());
    QTest::mouseClick(&on.button(on.row(u"sketch-2"_s), "referenceRemove"), Qt::LeftButton);
    QVERIFY(on.sketch().overlays.empty());
    QCOMPARE(on.pill().text(), u"2 free"_s);
    QVERIFY(!on.panel().isVisible()); // there is no list left
    on.project.undo();
    QCOMPARE(on.pill().text(), u"1 REF · 2 free"_s);
}

// TC-4 (C3), SCR-SHELL-08.I2: B again, a click on the pill, the pointer leaving, and another tool.
void ViewportStatusBlockTest::whatCollapsesIt() {
    Block on;
    on.refer("sketch-2");
    on.press(Qt::Key_B);
    QVERIFY(on.panel().isVisible());
    on.press(Qt::Key_B);
    QVERIFY(!on.panel().isVisible());
    QTest::mouseClick(&on.pill(), Qt::LeftButton);
    QVERIFY(on.panel().isVisible());
    QTest::mouseClick(&on.pill(), Qt::LeftButton);
    QVERIFY(!on.panel().isVisible());

    on.press(Qt::Key_B);
    send(on.pill(), QEvent::Enter); // from the one to the other is not away
    send(on.pill(), QEvent::Leave);
    send(on.panel(), QEvent::Enter);
    QTest::qWait(StatusBlock::LEAVE * 2);
    QVERIFY(on.panel().isVisible());
    send(on.panel(), QEvent::Leave);
    QTRY_VERIFY(!on.panel().isVisible());

    on.press(Qt::Key_B);
    QVERIFY(on.panel().isVisible());
    on.mode().useTool(u"line"_s);
    QVERIFY(!on.panel().isVisible());
    QVERIFY(on.pill().isVisible());
}

// TC-3 (C6): the state is that of the last click or B, and each member's own.
void ViewportStatusBlockTest::theStateAMemberChose() {
    QTemporaryDir folder;
    const auto file = folder.filePath(u"board.hackcad"_s);
    {
        Project project;
        QVERIFY(project.create(u"print3d"_s));
        runCommand(project, "create_part", R"({"name":"Main board"})");
        runCommand(project, "add_sketch", R"({"part":"part-1","entities":[],"constraints":[]})");
        haveSketches(project);
        QVERIFY(runCommand(project, "show_overlay", R"({"feature":"sketch-1","sketch":"sketch-2"})"));
        QVERIFY(project.save(file));
    }
    const auto opened = [&](const QString &member, auto &&does) {
        Project project;
        Settings settings(folder.filePath(u"computer/settings.ini"_s));
        const auto profile = folder.filePath(member);
        QVERIFY(QDir().mkpath(profile));
        settings.setProfileFolder(profile);
        StartWindow window(project, settings);
        QVERIFY(project.open(file));
        window.resize(1280, 800);
        window.show();
        QVERIFY(QTest::qWaitForWindowActive(&window));
        window.findChild<WorkspaceFrame *>()->sketchMode().open(u"sketch-1"_s);
        QVERIFY(blockOf(window).pill().isVisible());
        does(window, settings);
        QTRY_VERIFY(settings.profile().isStored());
    };
    opened(u"Ana"_s, [](StartWindow &window, Settings &settings) {
        QVERIFY(!blockOf(window).isExpanded());
        QTest::keyClick(&window.viewport(), Qt::Key_B);
        QVERIFY(blockOf(window).isExpanded());
        send(blockOf(window).panel(), QEvent::Enter);
        send(blockOf(window).panel(), QEvent::Leave);
        QTRY_VERIFY(!blockOf(window).isExpanded());
        QVERIFY(settings.opensStatusBlock()); // moving away is no choice
    });
    opened(u"Ana"_s, [](StartWindow &window, Settings &) { QVERIFY(blockOf(window).panel().isVisible()); });
    opened(u"Ben"_s, [](StartWindow &window, Settings &) { QVERIFY(!blockOf(window).panel().isVisible()); });
}

// TC-5 (C2, C7): what a part of the app reported goes with it, and its section stands in the list.
void ViewportStatusBlockTest::aSourceThatGoes() {
    Block on;
    auto others = std::make_unique<QObject>();
    auto *list = new QLabel(u"Pi Zero"_s);
    list->show();
    int free = 1;
    on.block().add(*others, {[&] { return QList<StatusBlock::Count>{{free, u"%1 free"_s.arg(free), u"%1 free"_s.arg(free)}}; }, list});
    QCOMPARE(on.pill().text(), u"1 free"_s);
    on.press(Qt::Key_B);
    QVERIFY(list->isVisible());
    free = 3;
    on.block().refresh();
    QCOMPARE(on.pill().text(), u"3 free"_s);
    others.reset();
    QVERIFY(!on.pill().isVisible() && !on.panel().isVisible());
}

// TC-5 (C4), SCR-SHELL-08.E2.
void ViewportStatusBlockTest::aLostSource() {
    Block on;
    on.refer("sketch-3");
    QVERIFY2(runCommand(on.project, "delete_feature", R"({"feature":"sketch-3"})"), qPrintable(on.project.problem()));
    QVERIFY(on.sketch().overlays.front().lost);
    on.press(Qt::Key_B);
    QCOMPARE(on.pill().text(), u"1 REF"_s);
    QCOMPARE(on.text(on.row(on.sketch().overlays.front().sketch), "referenceSource"), u"Source lost"_s);
}

// UXR-SHELL-007 V1 at 1280 x 800: the step preview stands above the open block, and neither covers the middle of the view.
void ViewportStatusBlockTest::underThePreview() {
    Block on;
    on.refer("sketch-2");
    on.refer("sketch-3");
    on.press(Qt::Key_B);
    auto &views = *on.window.findChild<StepViews *>();
    emit on.window.findChild<Timeline *>()->stepHovered(u"sketch-1"_s);
    QTRY_VERIFY(views.preview() && views.preview()->isVisible());
    const auto middle = on.view.rect().center();
    const auto check = [&] {
        const auto preview = views.preview()->geometry();
        QVERIFY(!preview.intersects(on.pill().geometry()) && !preview.contains(middle) && on.view.rect().contains(preview));
        if (on.panel().isVisible())
            QVERIFY(!preview.intersects(on.panel().geometry()) && !on.panel().geometry().contains(middle));
    };
    check();
    const int above = views.preview()->y();
    on.press(Qt::Key_B); // it comes down when the block closes
    QVERIFY(views.preview()->y() > above);
    check();
}

// UXR-SHELL-007: where a table leaves the view no height for the view cube, its buttons and the pill, the pill stands beside them.
void ViewportStatusBlockTest::besideTheCornerOfALowView() {
    Block on;
    on.refer("sketch-2");
    const auto &corner = on.view.corner();
    const auto apart = [&on] { return on.view.rect().bottomRight() - on.pill().geometry().bottomRight(); };
    const auto usual = apart();
    const int high = on.view.height();
    on.view.setMinimumHeight(0);
    on.view.resize(on.view.width(), corner.geometry().bottom() + scaled(20));
    QVERIFY(!on.pill().geometry().intersects(corner.geometry()));
    QVERIFY(on.pill().geometry().right() < corner.x() && on.view.rect().contains(on.pill().geometry()));
    QCOMPARE(apart().y(), usual.y());
    on.view.resize(on.view.width(), high);
    QCOMPARE(apart(), usual);

    QWidget table(on.view.parentWidget()); // which has no room below the view and lies over its lower edge
    table.setGeometry(on.view.x(), on.view.geometry().bottom() - scaled(39), on.view.width(), scaled(80));
    table.show();
    on.view.resize(on.view.width(), high - 1);
    on.view.resize(on.view.width(), high);
    QTRY_COMPARE(apart(), usual + QPoint(0, scaled(40)));
}

QTEST_MAIN(ViewportStatusBlockTest)
#include "viewport_status_block_test.moc"
