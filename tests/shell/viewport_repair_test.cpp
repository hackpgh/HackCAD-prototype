// The card that repairs a step, and what it shows in the view: DLG-MODEL-01, R-HIST-006 TC-3 and TC-6.
#include "../core/eval_fixtures.h"
#include "viewport_fixture.h"

#include "broken_project.h"
#include "interface_scale.h"
#include "rebuild_mode.h"
#include "repair_card.h"
#include "repair_mode.h"
#include "sketch_clash_card.h"
#include "sketch_mode.h"
#include "theme.h"
#include "workspace_frame.h"
#include "wrapped_label.h"

#include <QAbstractButton>
#include <QDir>
#include <QLabel>
#include <QLayout>
#include <QPushButton>
#include <QScopeGuard>
#include <QScrollArea>

#include <functional>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

class ViewportRepairTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void cleanup();
    void aGuessIsAccepted();
    void aFaceIsPickedAgain();
    void anEdgeIsPickedAgain();
    void aShapeKeepsItsForm();
    void theKeysAreEnough();
    void aFailedStep();
    void theCoachFindsASizeThatBuilds();
    void theCoachExplainsAnUnknownFailure();
    void suppressSkipsIt();
    void itGoesWhenSomethingElseStarts();
    void theViewShowsWhereItWas();
    void aCandidateIsOutlined();
    void itFits_data();
    void itFits();
    void itKeepsClear_data();
    void itKeepsClear();
    void itsColoursAreSeen();
    void pictures();
};

VIEWPORT_INIT_TEST_CASE(ViewportRepairTest)

namespace {

struct Broken : Opened {
    explicit Broken(const std::function<bool(Project &)> &how, QSize size = {1280, 800}) : Opened("", size) {
        if (!QTest::qWaitForWindowActive(&window))
            qWarning("the window did not become active");
        if (!how(project))
            qFatal("The project was not made: %s", qPrintable(project.problem()));
        QApplication::processEvents();
        turn();
    }
    void turn() { view.setCamera({{20, 10, 8}, -30, 35, 70, true}); }
    RepairCard &card() { return *view.findChild<RepairCard *>(); }
    RepairMode &mode() { return *window.findChild<RepairMode *>(); }
    template <typename Widget = QAbstractButton> Widget *find(const QString &name) { return card().findChild<Widget *>(name); }
    QString text(const QString &name) {
        const auto *label = find<QLabel>(name);
        return label->isVisible() ? label->text() : QString();
    }
    // As the click on "1 step to check" does it, or on the banner.
    void open() {
        mode().open();
        settle();
    }
    void press(const QString &button) {
        auto *one = find(button);
        QVERIFY2(one->isVisible() && one->isEnabled(), qPrintable(button));
        one->click();
        settle();
    }
    void settle() {
        QApplication::processEvents(); // what the buttons do is queued
        QVERIFY(project.waitForRebuild());
        QApplication::processEvents();
    }
    void key(Qt::Key key) {
        QTest::keyClick(window.focusWidget() ? window.focusWidget() : &view, key);
        settle();
    }
    QByteArray sketch() { return project.query(u"sketch"_s, R"({"sketch":"sketch-1"})").value_or(QByteArray()); }
    int toCheck() { return window.findChild<RebuildMode *>()->state().toCheck; }
};

bool loseAnEdge(Project &project) { return loseTheEdge(project, false); }
bool doubtAnEdge(Project &project) { return loseTheEdge(project, true); }

int count(const QImage &picture, const QColor &colour) {
    int found = 0;
    for (int y = 0; y < picture.height(); ++y)
        for (int x = 0; x < picture.width(); ++x)
            found += difference(picture.pixel(x, y), colour.rgb()) <= 12;
    return found;
}

} // namespace

void ViewportRepairTest::cleanup() {
    setInterfaceScale(100);
    useTheme(Theme::Light);
}

// DLG-MODEL-01.S4: a guess is in use nowhere until somebody says that it is right.
void ViewportRepairTest::aGuessIsAccepted() {
    Broken on(doubtTheFace);
    QCOMPARE(on.toCheck(), 1);
    QVERIFY(!on.card().isVisible());
    const auto before = on.sketch();
    on.open();
    QVERIFY(on.card().isVisible());
    QCOMPARE(on.text(u"DLG-MODEL-01.E1"_s), u"Check Sketch 1"_s);
    QVERIFY2(on.text(u"missingPart"_s).endsWith(u"was made by Extrude 1"_s), qPrintable(on.text(u"missingPart"_s)));
    QVERIFY2(on.text(u"closestMatch"_s).startsWith(u"Closest match: "_s), qPrintable(on.text(u"closestMatch"_s)));
    QCOMPARE(on.find(u"useCandidate"_s)->text(), u"Looks right"_s);
    QVERIFY(!on.mode().isPicking());
    QVERIFY(!on.find(u"followNothing"_s)->isVisible()); // a sketch lies on something
    QCOMPARE(on.sketch(), before);
    on.press(u"useCandidate"_s);
    QVERIFY(!on.card().isVisible()); // nothing is left to repair
    QCOMPARE(on.toCheck(), 0);
    on.project.undo();
    on.settle();
    QCOMPARE(on.sketch(), before);
    QCOMPARE(on.toCheck(), 1);
}

// DLG-MODEL-01.S3: without anything similar the next click in the model takes a face.
void ViewportRepairTest::aFaceIsPickedAgain() {
    Broken on(loseTheFace);
    const auto before = on.sketch();
    on.open();
    QVERIFY2(on.text(u"DLG-MODEL-01.E2"_s).contains(u"Extrude 2, which made this face, was deleted."_s), qPrintable(on.text(u"DLG-MODEL-01.E2"_s)));
    if (!on.mode().isPicking())
        on.press(u"pickAnother"_s);
    QVERIFY(on.mode().isPicking() && on.mode().hintIsNeeded());
    QVERIFY(on.mode().hint()->contains(u"flat face"_s));
    QVERIFY(on.find(u"pickAnother"_s)->isChecked());
    on.click({double(on.view.width()) - 30, double(on.view.height()) - 30}); // nothing is there
    on.settle();
    QVERIFY(!on.text(u"repairSaid"_s).isEmpty());
    QCOMPARE(on.sketch(), before);
    on.click(on.seen({30, 6, 10}));
    on.settle();
    QCOMPARE(on.toCheck(), 0);
    QVERIFY(!on.card().isVisible() && !on.mode().isPicking());
    QVERIFY(on.sketch().contains("extrude-1"));
    on.project.undo();
    on.settle();
    QCOMPARE(on.sketch(), before);
}

// Only edges can be taken for an edge; a face under the pointer is none.
void ViewportRepairTest::anEdgeIsPickedAgain() {
    Broken on(loseAnEdge);
    const auto before = on.sketch();
    on.open();
    if (!on.mode().isPicking())
        on.press(u"pickAnother"_s);
    on.click(on.seen({20, 10, 10})); // the middle of the upper side
    on.settle();
    QCOMPARE(on.sketch(), before);
    QVERIFY(on.mode().isPicking());
    on.click(on.seen({40, 8, 10}));
    on.settle();
    QCOMPARE(on.toCheck(), 0);
    QVERIFY(!on.card().isVisible());
    QVERIFY(on.sketch() != before);
}

void ViewportRepairTest::aShapeKeepsItsForm() {
    Broken on(doubtAnEdge);
    on.open();
    QCOMPARE(on.find(u"useCandidate"_s)->text(), u"Looks right"_s);
    on.press(u"followNothing"_s);
    QCOMPARE(on.toCheck(), 0);
    QVERIFY(!on.card().isVisible());
    on.project.undo();
    on.settle();
    QCOMPARE(on.toCheck(), 1);
}

// DLG-MODEL-01.A1, A2 and I4
void ViewportRepairTest::theKeysAreEnough() {
    Broken on(doubtTheFace);
    on.view.setFocus();
    const auto entries = on.mode().searchEntries();
    QCOMPARE(entries.size(), 1);
    QCOMPARE(entries.first().name, u"Check Sketch 1"_s);
    QVERIFY(on.mode().useEntry(entries.first().id));
    on.settle();
    QVERIFY(on.card().isEntered());
    for (const auto *button : on.card().findChildren<QAbstractButton *>())
        if (button->isVisible())
            QVERIFY2(!button->accessibleDescription().isEmpty() || !button->toolTip().isEmpty(), qPrintable(button->objectName()));
    QList<QWidget *> seen;
    for (int i = 0; i < 12 && !seen.contains(on.window.focusWidget()); ++i) {
        seen << on.window.focusWidget();
        QVERIFY(on.card().isAncestorOf(on.window.focusWidget()) && on.window.focusWidget()->isEnabled());
        on.key(Qt::Key_Tab);
    }
    QVERIFY(seen.size() >= 4);
    const int count = int(on.card().missing()->candidates.size());
    if (count > 1) {
        const auto first = on.text(u"closestMatch"_s);
        on.key(Qt::Key_Down);
        QVERIFY(on.text(u"closestMatch"_s) != first);
        on.key(Qt::Key_Up);
        QCOMPARE(on.text(u"closestMatch"_s), first);
    }
    on.press(u"pickAnother"_s);
    QVERIFY(on.mode().isPicking());
    on.key(Qt::Key_Escape); // first the picking ends, then the card goes
    QVERIFY(!on.mode().isPicking() && on.card().isVisible());
    on.key(Qt::Key_Escape);
    QVERIFY(!on.card().isVisible());
    QVERIFY(on.view.hasFocus());
    QCOMPARE(on.toCheck(), 1); // the mark stays
}

// DLG-MODEL-01.S1: what failed, why, and undo.
void ViewportRepairTest::aFailedStep() {
    Broken on([](Project &project) {
        return runCommand(project, "create_part", R"({"name":"Lid"})") && runCommand(project, "add_parameter", R"({"name":"lid","formula":"10 mm"})") &&
               runCommand(project, "add_extrude", R"({"part":"part-1","width":40.37,"depth":20,"distance":"lid"})") &&
               runCommand(project, "edit_parameter", R"({"parameter":"parameter-1","formula":"-5 mm"})");
    });
    auto *fix = on.window.findChild<QPushButton *>(u"fixStep"_s);
    QVERIFY(fix->isVisible() && fix->isEnabled());
    fix->click();
    on.settle();
    QCOMPARE(on.text(u"DLG-MODEL-01.E1"_s), u"Extrude 1 could not be built"_s);
    QVERIFY(on.text(u"DLG-MODEL-01.E2"_s).contains(u"distance"_s));
    QVERIFY(!on.card().findChild<QWidget *>(u"DLG-MODEL-01.E7"_s)->isVisible());
    QVERIFY(on.find(u"DLG-MODEL-01.E4"_s)->isEnabled()); // its settings, to change the distance
    const auto *suppress = on.find(u"DLG-MODEL-01.E5"_s);
    QVERIFY(suppress->isEnabled() && suppress->toolTip().contains(u"Extrude 1"_s));
    on.press(u"DLG-MODEL-01.E6"_s);
    QVERIFY(!on.card().isVisible());
    QVERIFY(on.window.findChild<RebuildMode *>()->state().toFix.isEmpty());
}

namespace {

void openTheCard(Broken &on) {
    auto *fix = on.window.findChild<QPushButton *>(u"fixStep"_s);
    QVERIFY(fix->isVisible() && fix->isEnabled());
    fix->click();
    on.settle();
}

} // namespace

// R-APP-017 TC-2: the coach measures the edge, offers the largest tidy size that builds, stays while the view turns and another
// part is renamed, and its fix is one change that Undo takes back.
void ViewportRepairTest::theCoachFindsASizeThatBuilds() {
    Broken on([](Project &project) { return roundThePlate(project, "4", 0); });
    openTheCard(on);
    QCOMPARE(on.text(u"DLG-MODEL-01.E1"_s), u"Fillet 1 could not be built"_s);
    QTRY_VERIFY(on.find(u"SCR-HELP-03.E3"_s)->isVisible());
    QCOMPARE(on.find(u"SCR-HELP-03.E3"_s)->text(), u"Try 2.5 mm"_s);
    const auto why = on.text(u"DLG-MODEL-01.E2"_s);
    QVERIFY2(why.contains(u"4 mm"_s) && why.contains(u"3 mm"_s), qPrintable(why));
    QVERIFY(on.find(u"DLG-MODEL-01.E4"_s)->isEnabled() && on.find(u"DLG-MODEL-01.E5"_s)->isEnabled());

    const auto camera = on.view.camera();
    on.drag(Qt::MiddleButton, {700, 200}, {760, 240});
    QVERIFY(!(on.view.camera() == camera));
    QVERIFY(runCommand(on.project, "rename_part", R"({"part":"part-2","name":"Cover"})"));
    on.settle();
    QVERIFY(on.card().isVisible());
    QTRY_VERIFY(on.find(u"SCR-HELP-03.E3"_s)->isVisible());

    on.press(u"SCR-HELP-03.E3"_s);
    QVERIFY(!on.card().isVisible());
    QVERIFY(on.window.findChild<RebuildMode *>()->state().toFix.isEmpty());
    on.project.undo();
    on.settle();
    QCOMPARE(on.window.findChild<RebuildMode *>()->state().toFix.size(), 1); // red again at 4 mm
}

// R-APP-017 TC-3: a failure of the kernel that the coach does not know is said in plain words; the steps after it are counted,
// Edit and Suppress are offered, and the text of the kernel shows only under Details.
void ViewportRepairTest::theCoachExplainsAnUnknownFailure() {
    const evals::Probed failing([](const eval::Step &step) -> std::optional<kernel::Failure> {
        if (step.id != "fillet-1")
            return std::nullopt;
        return kernel::Failure{.error = kernel::Error::kernel_failure, .reason = "BRep_API: command not done"};
    });
    Broken on([](Project &project) { return roundThePlate(project, "1", 2); });
    openTheCard(on);
    QTRY_VERIFY(on.find<QLabel>(u"laterSteps"_s)->isVisible());
    QCOMPARE(on.text(u"laterSteps"_s), u"2 more after it"_s);
    const auto why = on.text(u"DLG-MODEL-01.E2"_s);
    QVERIFY2(!why.isEmpty() && !why.contains(u"BRep"_s), qPrintable(why));
    QVERIFY(!on.find(u"SCR-HELP-03.E3"_s)->isVisible());
    QVERIFY(on.find(u"DLG-MODEL-01.E4"_s)->isEnabled() && on.find(u"DLG-MODEL-01.E5"_s)->isEnabled());
    QCOMPARE(on.text(u"technicalDetails"_s), QString());
    on.press(u"SCR-HELP-03.E6"_s);
    QVERIFY2(on.text(u"technicalDetails"_s).contains(u"BRep_API: command not done"_s), qPrintable(on.text(u"technicalDetails"_s)));
}

// DLG-MODEL-01.E5: Suppress skips the step, as one change, and the card goes as there is nothing left to fix.
void ViewportRepairTest::suppressSkipsIt() {
    Broken on([](Project &project) {
        return runCommand(project, "create_part", R"({"name":"Lid"})") && runCommand(project, "add_parameter", R"({"name":"lid","formula":"10 mm"})") &&
               runCommand(project, "add_extrude", R"({"part":"part-1","width":40.37,"depth":20,"distance":"lid"})") &&
               runCommand(project, "edit_parameter", R"({"parameter":"parameter-1","formula":"-5 mm"})");
    });
    on.window.findChild<QPushButton *>(u"fixStep"_s)->click();
    on.settle();
    on.press(u"DLG-MODEL-01.E5"_s);
    on.settle();
    QVERIFY(!on.card().isVisible());
    QVERIFY(on.window.findChild<RebuildMode *>()->state().toFix.isEmpty());
    const auto history = on.project.query(u"history"_s, "{}").value_or(QByteArray());
    QVERIFY2(history.contains(R"("suppressed":true)"), history.constData());
}

// DLG-MODEL-01.I1 and I3
void ViewportRepairTest::itGoesWhenSomethingElseStarts() {
    Broken on(loseTheFace);
    on.open();
    const auto camera = on.view.camera();
    on.drag(Qt::MiddleButton, {700, 200}, {760, 240}); // the view can still be turned
    QVERIFY(!(on.view.camera() == camera));
    QVERIFY(on.card().isVisible());
    on.window.findChild<WorkspaceFrame *>()->sketchMode().open(u"sketch-1"_s);
    QApplication::processEvents();
    QVERIFY(!on.card().isVisible());
    on.open(); // ends the sketch
    QVERIFY(on.card().isVisible());
    QVERIFY(!on.window.findChild<WorkspaceFrame *>()->sketchMode().sketch());
    on.press(u"DLG-MODEL-01.E4"_s);
    QVERIFY(!on.card().isVisible());
    QVERIFY(on.window.findChild<WorkspaceFrame *>()->sketchMode().sketch());
    on.open();
    on.project.create(u"print3d"_s);
    QApplication::processEvents();
    QVERIFY(!on.card().isVisible());
}

// DLG-MODEL-01.E8
void ViewportRepairTest::theViewShowsWhereItWas() {
    Broken on(doubtAnEdge);
    const auto amber = checkColour(on.view.palette());
    const int without = count(on.view.offScreen(), amber);
    on.open();
    const auto &part = *on.card().missing();
    QVERIFY(part.place && !part.candidates.isEmpty());
    const int with = count(on.view.offScreen(), amber);
    QVERIFY2(with > without + 50, qPrintable(u"%1 and %2"_s.arg(without).arg(with)));
    // The edge of the candidate, away from its ends.
    QVERIFY(hasColour(on.view.offScreen(), on.seen({40, 10, 10}) * on.view.devicePixelRatioF(), amber, 4, 40));
    on.mode().close();
    QCOMPARE(count(on.view.offScreen(), amber), without);
}

// The outline goes around the candidate, the right side, and around no other.
void ViewportRepairTest::aCandidateIsOutlined() {
    Broken on(doubtTheFace);
    on.open();
    const auto picture = on.view.offScreen();
    const auto isAmber = [&](const render::Vec3 &at) {
        return hasColour(picture, on.seen(at) * on.view.devicePixelRatioF(), checkColour(on.view.palette()), 4, 40);
    };
    for (const render::Vec3 at : {render::Vec3{40, 0, 5}, {40, 20, 5}, {40, 10, 10}, {40, 10, 0}})
        QVERIFY2(isAmber(at), qPrintable(u"%1 %2 %3"_s.arg(at.x).arg(at.y).arg(at.z)));
    for (const render::Vec3 at : {render::Vec3{20, 0, 0}, {20, 0, 10}, {20, 20, 10}})
        QVERIFY2(!isAmber(at), qPrintable(u"%1 %2 %3"_s.arg(at.x).arg(at.y).arg(at.z)));
}

void ViewportRepairTest::itFits_data() {
    QTest::addColumn<QSize>("size");
    QTest::addColumn<int>("scale");
    for (const auto size : {QSize(1024, 640), QSize(1280, 800)})
        for (const int scale : {100, 150, 200})
            QTest::addRow("%dx%d at %d", size.width(), size.height(), scale) << size << scale;
}

// With letters of many widths, as on other systems, every line of every text has its place.
void ViewportRepairTest::itFits() {
    QFETCH(const QSize, size);
    QFETCH(const int, scale);
    Broken on(doubtAnEdge, size);
    setInterfaceScale(scale);
    on.window.resize(size);
    QCoreApplication::processEvents();
    on.open();
    QCoreApplication::processEvents();
    const auto place = on.card().geometry();
    const auto told = u"card %1,%2 %3x%4 in %5x%6"_s.arg(place.x()).arg(place.y()).arg(place.width()).arg(place.height()).arg(on.view.width()).arg(on.view.height());
    QVERIFY2(on.view.rect().contains(place), qPrintable(told));
    if (scale != 100)
        return;
    for (int letters = 9; letters <= 22; ++letters) {
        for (auto *one : on.card().findChildren<QWidget *>()) {
            auto font = one->font();
            font.setPixelSize(letters);
            one->setFont(font);
        }
        const auto wanted = on.card().sizeIn({1200, 2000});
        on.card().resize(wanted);
        on.card().layout()->activate();
        for (const auto *button : on.card().findChildren<SentenceButton *>())
            if (button->isVisible())
                QVERIFY2(button->height() >= button->heightForWidth(button->width()), qPrintable(u"%1 px: %2"_s.arg(letters).arg(button->text())));
        for (const auto *label : on.card().findChildren<QLabel *>())
            if (label->isVisible() && label->wordWrap())
                QVERIFY2(label->height() >= label->heightForWidth(label->width()), qPrintable(u"%1 px: %2"_s.arg(letters).arg(label->text())));
    }
}

void ViewportRepairTest::itKeepsClear_data() {
    QTest::addColumn<QSize>("size");
    QTest::addColumn<int>("scale");
    QTest::addColumn<QString>("name");
    const std::pair<const char *, QString> names[] = {
        {"short names", {}},
        {"long names", u"Holder for the left half of the upper lid with two hinges and a lock that closes by itself"_s},
        {"names without spaces", u"Holder_for_the_left_half_of_the_upper_lid_with_two_hinges_and_a_lock_that_closes_by_itself"_s}};
    for (const auto size : {QSize(1024, 640), QSize(1280, 800)})
        for (const int scale : {100, 150, 200})
            for (const auto &[what, name] : names)
                QTest::addRow("%dx%d at %d, %s", size.width(), size.height(), scale, what) << size << scale << name;
}

// Whatever letters a system has and however long the names are: the card covers neither the widget in the corner nor its buttons, its own
// buttons are whole, and each text is whole or says the rest in its tooltip and to a screen reader.
void ViewportRepairTest::itKeepsClear() {
    QFETCH(const QSize, size);
    QFETCH(const int, scale);
    QFETCH(const QString, name);
    const auto usual = QApplication::font();
    const auto back = qScopeGuard([&] { QApplication::setFont(usual); });
    Broken on(doubtAnEdge, size);
    if (!name.isEmpty())
        for (const auto *step : {"sketch-1", "extrude-1"})
            QVERIFY(runCommand(on.project, "rename_feature", R"({"feature":")" + QByteArray(step) + R"(","name":")" + name.toUtf8() + step + R"("})"));
    setInterfaceScale(scale);
    on.window.resize(size);
    on.settle();
    on.open();
    auto &card = on.card();
    for (int percent = 100; percent <= 280; percent += 60) {
        auto letters = QApplication::font();
        letters.setLetterSpacing(QFont::PercentageSpacing, percent);
        QApplication::setFont(letters);
        on.view.resize(on.view.size() - QSize(1, 0)); // the window has no reason to place the card again
        for (int i = 0; i < 5; ++i)
            QApplication::processEvents();
        const auto place = card.geometry(), corner = on.view.corner().geometry();
        const auto told = u"letters of %1 %: card %2,%3 %4x%5, corner %6,%7 %8x%9"_s.arg(percent).arg(place.x()).arg(place.y()).arg(place.width()).arg(place.height())
                              .arg(corner.x()).arg(corner.y()).arg(corner.width()).arg(corner.height()) + u" in %1x%2: "_s.arg(on.view.width()).arg(on.view.height());
        QVERIFY2(on.view.rect().contains(place), qPrintable(told));
        QVERIFY2(!place.intersects(corner), qPrintable(told));
        QList<std::pair<QRect, QString>> parts;
        for (const auto *one : card.findChildren<QWidget *>()) {
            const auto *label = qobject_cast<const QLabel *>(one);
            const auto *button = qobject_cast<const QAbstractButton *>(one);
            if (!one->isVisible() || !(label || button))
                continue;
            const auto text = label ? label->text() : button->text();
            const auto *scroll = card.findChild<QScrollArea *>();
            const bool scrolls = scroll && scroll->widget()->isAncestorOf(one);
            const auto &within = scrolls ? *scroll->widget() : static_cast<const QWidget &>(card);
            const QRect at(one->mapTo(&within, QPoint()), one->size());
            QVERIFY2(within.rect().contains(at), qPrintable(told + text));
            parts.append({scrolls ? at.translated(0, card.height()) : at, text + one->objectName()}); // what scrolls passes below the title
            if (button && button->isEnabled()) { // the keyboard brings each of them into view
                const_cast<QAbstractButton *>(button)->setFocus(Qt::TabFocusReason);
                QVERIFY2(button->visibleRegion().boundingRect() == button->rect(), qPrintable(told + parts.last().second));
            }
            if (label && label->wordWrap())
                QVERIFY2(label->height() >= label->heightForWidth(label->width()) && label->accessibleName() == text &&
                             (label->toolTip().isEmpty() || label->toolTip() == text), qPrintable(told + text));
            if (const auto *lines = qobject_cast<const WrappedLabel *>(one))
                QVERIFY2((lines->shownText() == text) == lines->toolTip().isEmpty(), qPrintable(told + lines->shownText()));
            if (const auto *sentence = qobject_cast<const SentenceButton *>(one)) {
                QVERIFY2(sentence->height() >= sentence->heightForWidth(sentence->width()), qPrintable(told + text));
                for (const auto &word : text.split(u' '))
                    QVERIFY2(sentence->fontMetrics().horizontalAdvance(word) <= sentence->width() - scaled(20), qPrintable(told + text));
            }
        }
        for (qsizetype i = 0; i < parts.size(); ++i)
            for (qsizetype j = i + 1; j < parts.size(); ++j)
                QVERIFY2(!parts[i].first.intersects(parts[j].first), qPrintable(told + parts[i].second + u" and "_s + parts[j].second));
        if (name.isEmpty() && scale == 100 && percent == 100)
            for (const auto *label : card.findChildren<QLabel *>())
                QVERIFY2(label->toolTip().isEmpty(), qPrintable(told + label->text())); // nothing is shortened without need
    }
}

void ViewportRepairTest::itsColoursAreSeen() {
    Broken on(doubtAnEdge);
    on.open();
    for (const auto theme : {Theme::Light, Theme::Dark, Theme::HighContrast}) {
        useTheme(theme);
        QApplication::processEvents();
        const auto *title = on.find<QLabel>(u"DLG-MODEL-01.E1"_s);
        QTRY_COMPARE(title->palette().color(title->foregroundRole()), checkColour(on.card().palette()));
        const auto palette = QApplication::palette();
        const auto ground = palette.color(QPalette::Base);
        QVERIFY2(contrast(checkColour(palette), ground) >= 4.5, qPrintable(u"theme %1: %2"_s.arg(int(theme)).arg(contrast(checkColour(palette), ground))));
        QVERIFY(contrast(wrongColour(palette), ground) >= 4.5);
    }
}

// Only for people, in the folder that HACKCAD_REPAIR_PICTURES names.
void ViewportRepairTest::pictures() {
    if (!qEnvironmentVariableIsSet("HACKCAD_REPAIR_PICTURES"))
        QSKIP("HACKCAD_REPAIR_PICTURES names no folder");
    const QDir folder(qEnvironmentVariable("HACKCAD_REPAIR_PICTURES"));
    QVERIFY(folder.mkpath(u"."_s));
    const std::pair<Theme, const char *> looks[] = {{Theme::Light, "light"}, {Theme::Dark, "dark"}, {Theme::HighContrast, "high contrast"}};
    const std::pair<const char *, bool (*)(Project &)> kinds[] = {{"lost face", loseTheFace}, {"likely face", doubtTheFace}, {"lost edge", loseAnEdge}, {"likely edge", doubtAnEdge}};
    for (const int scale : {100, 200})
        for (const auto &[theme, look] : looks)
            for (const auto &[name, how] : kinds) {
                setInterfaceScale(scale);
                useTheme(theme);
                Broken on(how, scale > 100 ? QSize(1600, 1000) : QSize(1280, 800));
                on.open();
                on.view.offScreen();
                QApplication::processEvents();
                QVERIFY(on.window.grab().save(folder.filePath(u"%1 %2 %3.png"_s.arg(QLatin1StringView(name), QLatin1StringView(look)).arg(scale))));
            }
    const auto usual = QApplication::font();
    const auto back = qScopeGuard([&] { QApplication::setFont(usual); });
    useTheme(Theme::Light);
    for (const auto size : {QSize(1024, 640), QSize(1280, 800)})
        for (const int percent : {100, 150}) { // the smallest windows, long names, and letters as wide as those of another system
            auto letters = usual;
            letters.setLetterSpacing(QFont::PercentageSpacing, percent);
            QApplication::setFont(letters);
            Broken on(doubtAnEdge, size);
            for (const auto *step : {"sketch-1", "extrude-1"})
                QVERIFY(runCommand(on.project, "rename_feature",
                                   R"({"feature":")" + QByteArray(step) + R"(","name":"Holder for the left half of the upper lid with )" + step + R"("})"));
            on.window.resize(size);
            on.open();
            on.view.offScreen();
            QApplication::processEvents();
            QVERIFY(on.window.grab().save(folder.filePath(u"long names %1x%2 letters %3 200.png"_s.arg(size.width()).arg(size.height()).arg(percent))));
        }
}

QTEST_MAIN(ViewportRepairTest)
#include "viewport_repair_test.moc"
