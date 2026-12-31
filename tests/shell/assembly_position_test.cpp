// Positioning parts by constraints in the Assembly workspace: the panel, what is picked, the card when two disagree, a target that is gone,
// and how the view, the tree and the status block show what is placed (SCR-ASM-04, SCR-ASM-01 E8, R-ASM-011, R-ASM-012, UXR-ASM-001).
#include "assembly_fixture.h"
#include "assembly_tree.h"
#include "assembly_scene.h"
#include "clash_card.h"
#include "explode_mode.h"
#include "mate_mode.h"
#include "placement_marks.h"
#include "position_mode.h"
#include "position_panel.h"
#include "sentence_button.h"
#include "theme.h"

#include <QAccessible>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QToolButton>
#include <QtTest>

#include <memory>

namespace {

/** What was read out last. */
QString g_said;
void hear(QAccessibleEvent *event) {
    if (event->type() == QAccessible::Announcement)
        g_said = static_cast<QAccessibleAnnouncementEvent *>(event)->message();
}

/** The front of a case, 120 x 60 x 3 with an opening of 70 x 40 whose middle is at (60, 30), a display of 72 x 44 and a button of 10 x 10. */
struct Case : Assembled {
    PositionMode &position = mode.position();
    PositionPanel &panel = position.panel();

    Case() {
        [&] {
            frame.setWorkspace(WorkspaceFrame::Model);
            QVERIFY(addBlock(project, 3, R"("width":120,"depth":60,"distance":3)"));
            QVERIFY(addBlock(project, 4, R"("width":72,"depth":44,"distance":4)"));
            QVERIFY(addBlock(project, 5, R"("width":10,"depth":10,"distance":5)"));
            run("rename_part", R"({"part":"part-3","name":"Case"})");
            run("rename_part", R"({"part":"part-4","name":"Display"})");
            run("rename_part", R"({"part":"part-5","name":"Button"})");
            run("add_sketch", R"({"part":"part-3","attachment":{"plane":"top","offset":3},"entities":[)"
                              R"({"id":"line-1","kind":"line","start":[25,10],"end":[95,10]},{"id":"line-2","kind":"line","start":[95,10],"end":[95,50]},)"
                              R"({"id":"line-3","kind":"line","start":[95,50],"end":[25,50]},{"id":"line-4","kind":"line","start":[25,50],"end":[25,10]}],"constraints":[]})");
            run("add_extrude", R"({"part":"part-3","sketch":"sketch-1","regions":["line-1+line-2+line-3+line-4"],"distance":10,"operation":"cut",)"
                               R"("body":"extrude-3","reverse":true})");
            run("rename_feature", R"({"feature":"extrude-6","name":"Screen window"})");
            QVERIFY(rebuilt(project));
            frame.setWorkspace(WorkspaceFrame::Assembly);
            put(3, 0, 0);
            look();
        }();
    }
    void look() {
        view.setCamera({{100, 40, 0}, 0, 90, 200, false});
        settleLayout();
    }
    // Where a part is drawn, which is elsewhere while something is tried.
    Vec3 shown(const QString &path) {
        for (const auto &[id, placed] : work.scene().bodies())
            if (assembly_scene::pathOf(id) == path)
                return placed.at.shift;
        return {};
    }
    bool tried() {
        return QTest::qWaitFor([this] { return !position.isTrying(); }, 20000);
    }
    void open() {
        action("assembly-position").trigger();
        QVERIFY(panel.isVisible() && position.isInUse());
    }
    void at(double x, double y, double z) {
        click(seen({x, y, z}));
        QVERIFY(tried());
    }
    void choose(const char *kind) {
        auto &button = field<QPushButton>((QByteArray("position-kind-") + kind).constData());
        QVERIFY2(button.isVisible() && button.isEnabled(), kind);
        button.click();
        QVERIFY(tried());
    }
    void type(const char *name, const QString &text) {
        auto &line = field<QWidget>(name);
        auto *edit = qobject_cast<QLineEdit *>(&line) ? qobject_cast<QLineEdit *>(&line) : line.findChild<QLineEdit *>();
        edit->setFocus();
        edit->selectAll();
        QTest::keyClick(edit, Qt::Key_Backspace);
        QTest::keyClicks(edit, text);
        QTest::keyClick(edit, Qt::Key_Tab);
        QVERIFY(tried());
    }
    void ok() {
        field<QPushButton>("positionOk").click();
        QVERIFY(tried());
    }
    bool isShown(const QString &name) {
        const auto *widget = window.findChild<QWidget *>(name);
        return widget && widget->isVisible();
    }
    QString words(const char *name) { return isShown(QLatin1StringView(name)) ? field<QWidget>(name).property("text").toString() : QString(); }
    QString state() {
        const auto *label = panel.findChild<QLabel *>(u"SCR-ASM-04.E4"_s);
        return label && label->isVisible() ? label->text() : QString();
    }
    QStringList rules() {
        QStringList all;
        for (const auto &one : work.placements().placings)
            all << one.words;
        return all;
    }
    ClashCard *card() {
        for (auto *one : window.findChildren<ClashCard *>())
            if (one->isVisible() && one->objectName() == u"SCR-ASM-04.E5"_s)
                return one;
        return nullptr;
    }
    // A button of that card, by the number that it has in the sketches' card.
    SentenceButton &way(int number) { return *card()->findChild<SentenceButton *>(u"DLG-SKETCH-03.E%1"_s.arg(number)); }
};

} // namespace

class AssemblyPositionTest : public QObject {
    Q_OBJECT
private slots:
    // SCR-ASM-04 S1, E1, E3, E4, I1; R-ASM-011 C1: a display is centred on the opening that is picked by its edge.
    void centresTheDisplayOnItsWindow() {
        Case app;
        app.put(4, 130, 50);
        app.open();
        QCOMPARE(app.words("positionNothing"), u"Select a part to position"_s);
        QVERIFY(app.position.hint().value_or(QString()).startsWith(u"Click the part to position"));
        app.at(170, 80, 4);
        QCOMPARE(app.words("positionTitle"), u"Position · Display"_s);
        QVERIFY2(app.state().contains(u"Free"), qPrintable(app.state()));
        QVERIFY(app.isShown(u"position-kind-lock"_s) && !app.isShown(u"position-kind-distance"_s));
        app.field<QPushButton>("positionAll").click();
        QVERIFY(app.isShown(u"position-kind-distance"_s) && !app.field<QWidget>("position-kind-distance").isEnabled());
        QVERIFY(!app.words("positionNeeds").isEmpty());
        app.field<QPushButton>("positionAll").click();
        app.at(60, 10, 3); // an edge of the opening
        app.choose("centre");
        QCOMPARE(app.rules(), QStringList{u"Display is centred on Screen window"_s});
        COMPARE_POINT(app.shift(u"inst-2"_s), 60 - 36, 30 - 22, 0);
        QVERIFY(app.isShown(u"position-placing-1"_s));
        QVERIFY2(app.state().contains(u"Partly placed"), qPrintable(app.state()));
        QVERIFY(app.words("positionProblem").isEmpty());
        app.project.undo();
        COMPARE_POINT(app.shift(u"inst-2"_s), 130, 50, 0);
        QVERIFY(app.position.isInUse());
    }

    // SCR-ASM-04 E2, E5; R-ASM-011 C5 to C7, TC-3: 30 mm beside 22 mm from the same edge is refused with the card, and nothing moves.
    void asksWhenTwoDistancesDisagree() {
        Case app;
        app.put(5, 150, 60);
        app.open();
        app.at(155, 65, 5);
        app.at(0, 30, 3);
        app.choose("distance");
        QVERIFY(app.isShown(u"positionLength"_s));
        QVERIFY(!app.isShown(u"position-way-x"_s)); // from an edge it is measured straight across
        QVERIFY(app.position.hint().value_or(QString()).startsWith(u"Type the distance"));
        app.type("positionLength", u"22"_s);
        COMPARE_POINT(app.shown(u"inst-2"_s), 17, 60, 0); // it shows where it would go
        COMPARE_POINT(app.shift(u"inst-2"_s), 150, 60, 0);
        QVERIFY(app.work.placements().placings.isEmpty());
        app.ok();
        QCOMPARE(app.work.placements().placings.size(), 1);
        const auto before = app.shift(u"inst-2"_s);
        app.at(0, 30, 3);
        app.choose("distance");
        app.type("positionLength", u"30"_s);
        app.ok();
        auto *card = app.card();
        QVERIFY(card);
        auto &keep = app.way(3);
        QVERIFY2(keep.text().contains(u"Keep 30") && keep.text().contains(u"22 mm"), qPrintable(keep.text()));
        COMPARE_POINT(app.shift(u"inst-2"_s), before.x, before.y, before.z);
        QCOMPARE(app.work.placements().placings.size(), 1);
        app.position.escape(); // the card goes first
        QVERIFY(!app.card() && app.position.isInUse());
        app.ok();
        QVERIFY(app.card());
        app.way(3).click();
        QVERIFY(app.tried());
        QCOMPARE(app.work.placements().placings.size(), 1);
        QCOMPARE(app.work.placements().placings.first().value.value_or(0), 30.0);
        COMPARE_POINT(app.shift(u"inst-2"_s), 25, 60, 0);
    }

    // SCR-ASM-04 E5: the old one stays, or the new one only measures.
    void keepsTheOldOneOrOnlyMeasures() {
        Case app;
        app.put(5, 150, 60);
        app.run("add_placing", R"({"kind":"lock","ends":[{"place":"inst-2"}]})");
        app.open();
        app.at(155, 65, 5);
        app.at(0, 30, 3);
        app.choose("distance");
        app.type("positionLength", u"30"_s);
        app.ok();
        QVERIFY(app.card());
        app.way(4).click();
        QVERIFY(app.tried());
        QCOMPARE(app.work.placements().placings.size(), 1);
        QVERIFY(!app.card());
        app.at(0, 30, 3);
        app.choose("distance");
        app.type("positionLength", u"30"_s);
        app.ok();
        QVERIFY(app.card());
        app.way(5).click();
        QVERIFY(app.tried());
        QCOMPARE(app.work.placements().placings.size(), 2);
        QVERIFY(app.work.placements().placings.last().isOff);
        COMPARE_POINT(app.shift(u"inst-2"_s), 150, 60, 0);
    }

    // SCR-ASM-04 E3, S2; R-ASM-011 C8, TC-4: the row turns red with Pick again, and the part stays.
    void keepsThePartWhenItsWindowGoes() {
        Case app;
        app.put(4, 130, 50);
        app.open();
        app.at(170, 80, 4);
        app.at(60, 10, 3);
        app.choose("centre");
        app.run("delete_feature", R"({"feature":"extrude-6"})");
        QVERIFY(rebuilt(app.project));
        QVERIFY(QTest::qWaitFor([&] { return app.isShown(u"positionAgain-placing-1"_s); }, 20000));
        COMPARE_POINT(app.shift(u"inst-2"_s), 24, 8, 0);
        QVERIFY2(app.words("positionProblem-placing-1").contains(u"Screen window is no longer there"), qPrintable(app.words("positionProblem-placing-1")));
        app.field<QPushButton>("positionAgain-placing-1").click();
        QVERIFY(app.tried());
        QVERIFY(app.position.hint().value_or(QString()).startsWith(u"Click what it holds to now"));
        app.at(110, 55, 3); // the front itself
        app.ok();
        QVERIFY(app.work.placements().placings.first().problem.isEmpty());
        QCOMPARE(app.rules().size(), 1);
        QVERIFY(!app.isShown(u"positionAgain-placing-1"_s));
    }

    // SCR-ASM-04 E3: Turn off, Edit and Delete, each one step to undo.
    void changesAConstraintInItsRow() {
        Case app;
        app.put(5, 150, 60);
        app.open();
        app.at(155, 65, 5);
        app.at(0, 30, 3);
        app.choose("distance");
        app.type("positionLength", u"22"_s);
        app.ok();
        app.field<QPushButton>("positionOff-placing-1").click();
        QVERIFY(app.work.placements().placings.first().isOff);
        QCOMPARE(app.field<QPushButton>("positionOff-placing-1").text(), u"Turn on"_s);
        app.field<QPushButton>("positionOff-placing-1").click();
        QVERIFY(!app.work.placements().placings.first().isOff);
        app.field<QPushButton>("positionEdit-placing-1").click();
        QVERIFY(app.tried());
        app.type("positionLength", u"40"_s);
        app.ok();
        QCOMPARE(app.work.placements().placings.first().value.value_or(0), 40.0);
        COMPARE_POINT(app.shift(u"inst-2"_s), 35, 60, 0);
        app.field<QPushButton>("positionDelete-placing-1").click();
        QVERIFY(app.work.placements().placings.isEmpty());
        app.project.undo();
        QCOMPARE(app.work.placements().placings.size(), 1);
        app.position.escape();
        QVERIFY(!app.position.isInUse() && !app.panel.isVisible());
    }

    // SCR-ASM-04 E2: how a distance is measured and how parts are aligned are said in words.
    void offersTheDirectionsInWords() {
        Case app;
        app.put(5, 130, 60);
        app.put(5, 160, 85);
        app.open();
        app.at(135, 65, 5);
        app.at(165, 90, 5);
        const auto words = [&app](const char *way) { return app.words((QByteArray("position-way-") + way).constData()); };
        app.choose("distance");
        QCOMPARE((QStringList{words("straight"), words("x"), words("y")}), (QStringList{u"Straight"_s, u"Across"_s, u"Up and down"_s}));
        app.position.escape(); // what is picked stays picked
        QVERIFY(app.tried());
        app.choose("align");
        QCOMPARE((QStringList{words("straight"), words("x"), words("y")}), (QStringList{QString(), u"Level"_s, u"One above the other"_s}));
        app.field<QPushButton>("position-way-y").click();
        QVERIFY(app.tried());
        app.ok();
        COMPARE_POINT(app.shift(u"inst-2"_s), 160, 60, 0);
    }

    // SCR-ASM-04 E1, E2; R-ASM-011 C1, C9, TC-2: buttons picked in the tree are spaced by a parameter.
    void spacesButtonsByAParameter() {
        Case app;
        app.run("add_parameter", R"({"name":"gap","formula":"12 mm"})");
        for (const double x : {130.0, 147.0, 170.0, 181.0})
            app.put(5, x, 60);
        app.open();
        for (const double x : {130.0, 147.0, 170.0, 181.0})
            app.at(x + 5, 65, 5);
        app.choose("spacing");
        app.type("positionLength", u"=gap"_s);
        app.ok();
        QCOMPARE(app.work.placements().placings.size(), 1);
        QCOMPARE(app.work.placements().placings.first().formula, u"=gap"_s);
        for (int i = 0; i < 4; ++i)
            COMPARE_POINT(app.shift(u"inst-%1"_s.arg(i + 2)), 130 + 12 * i, 60, 0);
        // without a value they are spread evenly between the first and the last
        app.field<QPushButton>("positionEdit-placing-1").click();
        app.type("positionLength", {});
        QVERIFY(app.panel.isAcceptable());
        app.ok();
        QVERIFY(!app.work.placements().placings.first().value);
    }

    // SCR-ASM-04 E1, E4, A1; R-ASM-012 C3: the state is read out when it changes, and the totals follow.
    void readsOutWhatIsPlaced() {
        Case app;
        app.put(5, 150, 60);
        app.put(5, 150, 20);
        QCOMPARE(app.pill(), u"1 placed · 2 free"_s);
        app.open();
        const auto before = QAccessible::installUpdateHandler(hear);
        app.at(155, 65, 5);
        app.choose("lock");
        QAccessible::installUpdateHandler(before);
        QCOMPARE(g_said, u"Button: Placed"_s);
        QCOMPARE(app.pill(), u"2 placed · 1 free"_s);
        app.at(155, 25, 5);
        app.at(0, 30, 3);
        QCOMPARE(app.panel.findChildren<QToolButton *>(QRegularExpression(u"^positionDrop-"_s)).size(), 3);
        app.field<QToolButton>("positionDrop-0").click();
        QVERIFY(app.tried());
        app.choose("distance");
        app.type("positionLength", u"40"_s);
        app.ok();
        QCOMPARE(app.pill(), u"2 placed · 1 partly placed"_s);
    }

    // SCR-ASM-04 I1: from a part's menu; the joint's panel and this one are never open together.
    void opensFromTheMenuOfAPart() {
        Case app;
        app.put(4, 130, 50);
        app.work.choose({u"inst-2"_s});
        const std::unique_ptr<QMenu> menu(app.window.findChild<AssemblyTree *>()->menu());
        auto *entry = menu->findChild<QAction *>(u"position-part"_s);
        QVERIFY(entry);
        app.mode.mates().openForChosen();
        QVERIFY(app.mode.mates().isInUse());
        entry->trigger();
        QVERIFY(app.position.isInUse() && !app.mode.mates().isInUse());
        QVERIFY(app.words("positionTitle").endsWith(u"Display"));
        app.mode.mates().openForChosen();
        QVERIFY(!app.position.isInUse());
    }

    // R-ASM-012 C1, C2, V1, TC-3; UXR-ASM-001; SCR-ASM-01 E8: the three states are told apart without colours.
    void showsTheThreeStatesWithoutColours() {
        Case app;
        for (const double x : {130.0, 150.0, 170.0})
            app.put(5, x, 60);
        const auto plain = app.texts();
        QVERIFY2(!plain.join(u'|').contains(u"free"), qPrintable(plain.join(u'|'))); // put together by hand it stays plain
        const auto drawn = [&] {
            render::View seen;
            seen.size = {double(app.view.width()), double(app.view.height())};
            seen.camera = app.view.camera();
            app.mode.marks().draw(seen, {});
            return std::array{seen.layers.size(), seen.labels.size(), seen.in_front.size()};
        };
        QCOMPARE(drawn(), (std::array<std::size_t, 3>{0, 0, 0}));
        app.run("add_placing", R"({"kind":"lock","ends":[{"place":"inst-2"}]})");
        app.run("add_placing", R"({"kind":"distance","along":"x","value":160,"ends":[{"place":"inst-3"},{"place":"inst-1"}]})");
        QCOMPARE(app.pill(), u"2 placed · 1 partly placed · 1 free"_s);
        QVERIFY2(app.texts().join(u'|').contains(u"1 free"), qPrintable(app.texts().join(u'|')));
        QCOMPARE(drawn(), (std::array<std::size_t, 3>{1, 1, 1})); // the arrows, the tag and the part that gets dashed edges
        app.mode.explode().open();
        QCOMPARE(drawn(), (std::array<std::size_t, 3>{0, 0, 0}));
        app.mode.explode().close();
        QCOMPARE(drawn()[1], std::size_t(1));

        app.view.setCamera({{195, 65, 0}, 0, 90, 130, false});
        settleLayout();
        QVERIFY(drawnAnew(app.view));
        const auto picture = app.view.grab().toImage().convertToFormat(QImage::Format_Grayscale8);
        const double ratio = picture.devicePixelRatio();
        // The share of dark places on the outline of a part's top, and inside it.
        const auto darkIn = [&](const QString &path, bool isOutline) {
            const auto low = app.shift(path);
            int dark = 0, all = 0;
            for (int step = 0; step < 200; ++step) {
                const double along = 0.3 + 9.4 * step / 200;
                for (const double side : isOutline ? std::vector{0.0, 10.0} : std::vector{2.0, 3.5, 6.5, 8.0}) {
                    const auto at = app.seen({low.x + side, low.y + along, 5}) * ratio;
                    int darkest = 255;
                    for (int x = -2; x <= 2; ++x)
                        darkest = std::min(darkest, qGray(picture.pixel(qRound(at.x()) + x, qRound(at.y()))));
                    dark += darkest < 150;
                    ++all;
                }
            }
            return double(dark) / all;
        };
        const double placed = darkIn(u"inst-2"_s, true), partly = darkIn(u"inst-3"_s, true), free = darkIn(u"inst-4"_s, true);
        const auto found = u"outline %1 %2 %3, inside %4 %5"_s.arg(placed).arg(partly).arg(free).arg(darkIn(u"inst-2"_s, false)).arg(darkIn(u"inst-3"_s, false));
        QVERIFY2(placed > 0.95 && partly > 0.9 && free < 0.85 && free > 0.2, qPrintable(found));
        QVERIFY2(darkIn(u"inst-2"_s, false) < 0.02 && darkIn(u"inst-3"_s, false) > 0.02, qPrintable(found));
    }

    // R-ASM-012 C4, C5, TC-2: a drag in the view only goes where the part is free to.
    void dragsOnlyInTheFreeWays() {
        Case app;
        app.put(5, 150, 60);
        app.put(5, 170, 20);
        app.run("add_placing", R"({"kind":"align","along":"x","ends":[{"place":"inst-2"},{"place":"inst-1"}]})");
        app.run("add_placing", R"({"kind":"lock","ends":[{"place":"inst-3"}]})");
        const auto drag = [&](const Vec3 &from, const Vec3 &to) {
            app.click(app.seen(from)); // only what is chosen is dragged
            app.drag(Qt::LeftButton, app.seen(from), app.seen(to));
        };
        const auto before = app.shift(u"inst-2"_s), still = app.shift(u"inst-3"_s);
        drag(before + Vec3{5, 5, 5}, before + Vec3{15, 12, 5});
        const auto after = app.shift(u"inst-2"_s);
        QVERIFY2(std::abs(after.y - before.y) < 1e-3 && std::abs(after.x - before.x - 10) < 0.5, qPrintable(u"%1 %2 "_s.arg(after.x - before.x).arg(after.y - before.y)));
        drag(still + Vec3{5, 5, 5}, still + Vec3{15, 12, 5});
        COMPARE_POINT(app.shift(u"inst-3"_s), still.x, still.y, still.z);
    }
};

QTEST_MAIN(AssemblyPositionTest)
#include "assembly_position_test.moc"
