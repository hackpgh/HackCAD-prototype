// The CAM tab in the window: the job with its machine, blank and zero, its setups, and what the blank and the zero look like and do in
// the view (R-CAM-001 TC-4, R-CAM-002 TC-4 and TC-5, R-CAM-003 TC-3, SCR-CAM-01, DLG-CAM-01).
#include "app_window.h"
#include "blank_layer.h"
#include "cam_bar.h"
#include "cam_mode.h"
#include "cam_table.h"
#include "job_overview.h"
#include "job_panel.h"
#include "joinery_table.h"
#include "length_field.h"
#include "machined_mode.h"
#include "machined_panel.h"
#include "selection.h"
#include "setup_tree.h"
#include "theme.h"
#include "tool_button.h"
#include "tool_register.h"
#include "viewport.h"
#include "viewport_fixture.h"
#include "waiting.h"
#include "workspace_tabs.h"

#include <QComboBox>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QRadioButton>
#include <QTemporaryDir>
#include <QToolTip>
#include <QtTest>

#include <cmath>

namespace {

using namespace Qt::StringLiterals;
using joinery_table::INCH;
using joinery_table::run;

// A woodworking project with the top of a router table of 20 × 14 in as extrude-1, and the CAM tab.
struct Shop {
    QTemporaryDir folder;
    AppWindow app{{}, u"woodworking"_s};
    Project &project = app.project;
    StartWindow &window = app.window;

    explicit Shop(bool hasPart = true) {
        [&] {
            QVERIFY(cam_table::readLibraries(window, app.settings, folder.path()));
            if (hasPart)
                QVERIFY(cam_table::tableTop(project));
        }();
    }
    CamMode &mode() const { return *window.findChild<CamMode *>(); }
    JobPanel &panel() const { return mode().panel(); }
    JobOverview &overview() const { return mode().overview(); }
    BlankLayer &layer() const { return mode().layer(); }
    CamBar &bar() const { return *window.findChild<CamBar *>(); }
    Viewport &view() const { return window.viewport(); }

    bool ready() const {
        settleLayout();
        return project.waitForRebuild() && QTest::qWaitFor([this] { return !mode().isReading() && !mode().machines().isReading(); }, 30000);
    }
    void go() const {
        window.findChild<WorkspaceSwitch *>()->go(WorkspaceSwitch::Cam);
        QVERIFY(ready());
    }
    bool openPanel() const {
        window.tools().start(u"job_setup"_s);
        return ready() && panel().isVisible();
    }
    QPushButton &ok() const { return *panel().findChild<QPushButton *>(u"jobOk"_s); }
    bool create() const {
        if (!openPanel())
            return false;
        QTest::mouseClick(&ok(), Qt::LeftButton);
        return ready() && !panel().isVisible();
    }
    template <typename Widget> Widget &in(const QString &name) const { return *panel().findChild<Widget *>(name); }
    QString words(const QWidget &where, const QString &name) const {
        const auto *label = where.findChild<QLabel *>(name);
        return label && label->isVisible() ? label->text() : QString();
    }
    ToolButton &button(const QString &action) const {
        ToolButton *found = nullptr;
        for (auto *one : bar().findChildren<ToolButton *>())
            if (one->defaultAction() && one->defaultAction()->objectName() == action)
                found = one;
        return *found;
    }
    // Chooses an entry of a list as somebody does it.
    void choose(const QString &list, const QString &id) const {
        auto &box = in<QComboBox>(list);
        const int row = box.findData(id);
        QVERIFY2(row >= 0, qPrintable(id));
        box.setCurrentIndex(row);
        emit box.activated(row);
        QVERIFY(ready());
    }
    void type(LengthField &field, const QString &text) const {
        field.setFocus();
        field.selectAll();
        QTest::keyClicks(&field, text);
        QTest::keyClick(&field, Qt::Key_Return);
        QVERIFY(ready());
    }
    // What the project keeps.
    const QJsonObject job(int number = 0) const { // NOLINT(readability-const-return-type): or [] would write into it
        return QJsonDocument::fromJson(project.query(u"jobs"_s, u"{}"_s.toUtf8()).value_or(QByteArray())).object()["jobs"_L1].toArray().at(number).toObject();
    }
    void look(StandardView from, double height, bool perspective) const {
        const auto direction = render::direction(from);
        view().setCamera({{10 * INCH, 7 * INCH, 0.375 * INCH}, direction.azimuth, direction.elevation, height, perspective});
        settleLayout();
    }
    QPointF seen(const Vec3 &point) const {
        const auto at = view().camera().project(point, {double(view().width()), double(view().height())}).at;
        return {at.x, at.y};
    }
    void mouse(QEvent::Type type, const QPointF &at, Qt::MouseButton button, Qt::MouseButtons buttons) const {
        QMouseEvent event(type, at, view().mapToGlobal(at), button, buttons, {});
        QApplication::sendEvent(&view(), &event);
    }
    void click(const QPointF &at) const {
        mouse(QEvent::MouseMove, at, Qt::NoButton, Qt::NoButton);
        mouse(QEvent::MouseButtonPress, at, Qt::LeftButton, Qt::LeftButton);
        mouse(QEvent::MouseButtonRelease, at, Qt::LeftButton, Qt::NoButton);
        QVERIFY(ready());
    }
    void drag(const QPointF &from, const QPointF &to) const {
        mouse(QEvent::MouseButtonPress, from, Qt::LeftButton, Qt::LeftButton);
        for (int i = 1; i <= 10; ++i)
            mouse(QEvent::MouseMove, from + (to - from) * i / 10, Qt::NoButton, Qt::LeftButton);
        mouse(QEvent::MouseButtonRelease, to, Qt::LeftButton, Qt::NoButton);
        QVERIFY(ready());
    }
};

double apart(const QPointF &a, const QPointF &b) { const auto way = a - b; return std::hypot(way.x(), way.y()); }

} // namespace

class ViewportCamTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void beforeAndAfterAJob();
    void unknownTravelIsNoFit();
    void aMachineThatNoLibraryHas();
    void theBlankIsSeen();
    void theZeroAndItsExplanation();
    void theZeroIsDragged();
    void aPointIsPicked();
    void escapeLeavesNothing();
    void aSheetOfTheLibrary();
    void aJobIsChanged();
    void setupsAndOperations();
    void onlyOnTheCamTab();
    void markingFacesTakesNoClicks();
    void placedPartsAreLeftAlone();
    void aProjectWithoutAPart();
};

VIEWPORT_INIT_TEST_CASE(ViewportCamTest)

// trace: R-CAM-001.TC-4, C7, C8
void ViewportCamTest::beforeAndAfterAJob() {
    Shop shop;
    shop.go();
    QVERIFY(shop.bar().isVisible());
    QVERIFY(shop.overview().findChild<QLabel *>(u"camEmptyText"_s)->isVisible());
    auto &simulate = shop.button(u"cam-simulate"_s);
    QVERIFY(windowHasKeys(shop.window));
    simulate.setFocus(Qt::TabFocusReason);
    QVERIFY(simulate.hasFocus());
    QCOMPARE(shop.bar().reason(u"cam-simulate"_s), u"create a job first"_s);
    QVERIFY(QTest::qWaitFor([] { return QToolTip::text().contains("create a job first"_L1); }, 3000));
    QCOMPARE(shop.bar().reason(u"cam-setup"_s), u"create a job first"_s);
    QVERIFY(shop.bar().reason(u"cam-job"_s).isEmpty());

    QVERIFY(shop.create());
    QCOMPARE(shop.words(shop.overview(), u"SCR-CAM-01.E2"_s), u"Shapeoko 3 XL · 21 × 15 in · fits"_s);
    QVERIFY(shop.bar().reason(u"cam-setup"_s).isEmpty());
    QVERIFY(shop.button(u"cam-setup"_s).isEnabled());
    QCOMPARE(shop.bar().reason(u"cam-simulate"_s), u"Simulate comes in a later version"_s);
    QCOMPARE(shop.overview().setups().topLevelItemCount(), 1);
}

// trace: R-CAM-002.TC-4, C7, C8
void ViewportCamTest::unknownTravelIsNoFit() {
    Shop shop;
    QVERIFY(shop.openPanel());
    shop.choose(u"jobMachine"_s, u"old-mill"_s);
    QVERIFY2(shop.in<QComboBox>(u"jobMachine"_s).currentText().startsWith(u"Old mill · Not ready: travel missing"_s), qPrintable(shop.in<QComboBox>(u"jobMachine"_s).currentText()));
    QVERIFY(shop.words(shop.panel(), u"jobMachineNote"_s).contains("not post: travel X missing"_L1));
    auto size = shop.words(shop.panel(), u"DLG-CAM-01.E3"_s);
    QVERIFY2(size.contains(u"21 × 15 in"_s) && size.contains("Travel not known"_L1) && !size.contains(u'✓'), qPrintable(size));
    QVERIFY(shop.ok().isEnabled());

    shop.choose(u"jobMachine"_s, u"shapeoko-3-xl"_s);
    QCOMPARE(shop.words(shop.panel(), u"DLG-CAM-01.E3"_s), u"Blank 21 × 15 in, 3/4 in thick ✓\nTravel 32 × 16 in"_s);
    QCOMPARE(shop.in<QComboBox>(u"jobMachine"_s).currentText(), u"Shapeoko 3 XL · Ready"_s);
    // 40 × 15 in as a piece of a sheet.
    shop.in<QRadioButton>(u"blankItem"_s).click();
    shop.choose(u"jobItem"_s, u"mdf-3-4"_s);
    shop.type(shop.in<LengthField>(u"jobPieceX"_s), u"40 in"_s);
    shop.type(shop.in<LengthField>(u"jobPieceY"_s), u"15 in"_s);
    size = shop.words(shop.panel(), u"DLG-CAM-01.E3"_s);
    QVERIFY2(size.contains(u"40 × 15 in"_s) && size.contains(u"32 × 16 in"_s) && !size.contains(u'✓'), qPrintable(size));
    QCOMPARE(shop.in<QLabel>(u"DLG-CAM-01.E3"_s).palette().color(QPalette::WindowText), wrongColour(shop.panel().palette()));
    QCOMPARE(shop.words(shop.panel(), u"jobProblem"_s), u"The blank is 40 × 15 in. The Shapeoko 3 XL can move 32 × 16 in."_s);
    QVERIFY(!shop.ok().isEnabled());
}

// trace: R-CAM-001.C1
void ViewportCamTest::aMachineThatNoLibraryHas() {
    Shop shop;
    shop.go();
    QVERIFY(run(shop.project, u"add_job"_s, {{u"machine"_s, QJsonObject{{u"id"_s, u"big-router"_s}, {u"name"_s, u"Big router"_s}}}, {u"body"_s, u"extrude-1"_s}}));
    QVERIFY(shop.ready());
    QCOMPARE(shop.words(shop.overview(), u"camJobNote"_s), u"This machine is not in your library. Choose another one in Job setup."_s);
    QVERIFY(shop.openPanel());
    QCOMPARE(shop.in<QComboBox>(u"jobMachine"_s).currentText(), u"Big router · Missing"_s);
    QCOMPARE(shop.words(shop.panel(), u"jobMachineNote"_s), u"This machine is not in your library. Choose another one."_s);
}

// trace: R-CAM-002.TC-5, C9
void ViewportCamTest::theBlankIsSeen() {
    Shop shop;
    shop.go();
    QVERIFY(shop.create());
    const auto &blank = shop.layer().blank();
    QVERIFY(blank.has_value());
    QVERIFY(std::abs(blank->high.x - blank->low.x - 21 * INCH) < 1e-6);
    QVERIFY(std::abs(blank->low.x + 0.5 * INCH) < 1e-6);
    shop.look(StandardView::front, 24 * INCH, false);
    const auto picture = shop.view().capture().convertToFormat(QImage::Format_RGB32);
    const double ratio = double(picture.width()) / shop.view().width();
    const auto pixel = [&](double x, double z) {
        const auto at = shop.seen({x * INCH, -0.5 * INCH, z * INCH}) * ratio;
        return picture.pixel(qRound(at.x()), qRound(at.y()));
    };
    // Beside the part the blank is tinted, and nothing is outside of it.
    QVERIFY(difference(pixel(20.25, 0.3), pixel(21.5, 0.3)) > 5);
    QVERIFY(difference(pixel(-0.25, 0.3), pixel(-1.5, 0.3)) > 5);
    shop.click(shop.seen({10 * INCH, -0.5 * INCH, 0.375 * INCH}));
    QCOMPARE(shop.window.selection().items().size(), 1U);
    QCOMPARE(QString::fromStdString(shop.window.selection().items().front().body), u"extrude-1"_s);
}

// trace: R-CAM-003.TC-3, C4, C5
void ViewportCamTest::theZeroAndItsExplanation() {
    Shop shop;
    shop.go();
    QVERIFY(shop.create());
    const Vec3 corner{-0.5 * INCH, -0.5 * INCH, 0.75 * INCH};
    std::array<double, 3> before{};
    for (const double height : {800.0, 200.0}) {
        shop.look(StandardView::isometric, height, false);
        const auto marker = shop.layer().marker();
        QVERIFY(marker.has_value());
        QVERIFY2(apart((*marker)[0], shop.seen(corner)) < 0.5, "at the top front left corner");
        for (std::size_t i = 0; i < 3; ++i) {
            const double length = apart((*marker)[i + 1], (*marker)[0]);
            if (height > 500)
                before[i] = length;
            else
                QVERIFY2(std::abs(length - before[i]) <= 2, qPrintable(u"axis %1: %2, before %3"_s.arg(i).arg(length).arg(before[i])));
            QVERIFY(length > 15);
        }
    }
    QVERIFY(shop.openPanel());
    QVERIFY(windowHasKeys(shop.window));
    const QList<std::pair<QWidget *, QString>> fields{{&shop.in<QRadioButton>(u"zeroTop"_s), u"touch off the bit"_s}, {&shop.in<LengthField>(u"jobMargin"_s), u"It holds the tabs and the pins"_s}};
    for (const auto &[field, words] : fields) {
        QToolTip::hideText();
        shop.in<QLineEdit>(u"jobName"_s).setFocus();
        field->setFocus(Qt::TabFocusReason);
        QVERIFY2(QTest::qWaitFor([&words] { return QToolTip::text().contains(words); }, 3000), qPrintable(words));
        QVERIFY(field->accessibleDescription().contains(words));
    }
}

// SCR-CAM-01 E5
void ViewportCamTest::theZeroIsDragged() {
    Shop shop;
    shop.go();
    QVERIFY(shop.create());
    shop.look(StandardView::top, 20 * INCH, false);
    const auto from = shop.layer().marker()->front(), to = *shop.layer().placeAt(0, 0, true);
    shop.drag(from, to + QPointF(8, -6));
    QCOMPARE(shop.job()["zero"_L1].toObject(), (QJsonObject{{u"height"_s, u"top"_s}, {u"place"_s, u"center"_s}}));
    QVERIFY(apart(shop.layer().marker()->front(), to) < 0.5);
    shop.project.undo();
    QVERIFY(shop.ready());
    QVERIFY(apart(shop.layer().marker()->front(), from) < 0.5);
}

// DLG-CAM-01 E4, I2
void ViewportCamTest::aPointIsPicked() {
    Shop shop;
    QVERIFY(shop.openPanel());
    shop.look(StandardView::top, 20 * INCH, false);
    shop.click(*shop.layer().placeAt(1, -1, true));
    QVERIFY(shop.in<QRadioButton>(u"zero-front_right"_s).isChecked());
    QVERIFY(apart(shop.layer().marker()->front(), *shop.layer().placeAt(1, -1, true)) < 0.5);
    shop.in<QToolButton>(u"zeroPick"_s).click();
    shop.click(shop.seen({4.5 * INCH, 5.5 * INCH, 0.75 * INCH}));
    QVERIFY(!shop.panel().isPicking());
    QVERIFY(!shop.in<QRadioButton>(u"zeroTop"_s).isChecked());
    QVERIFY(shop.ok().isEnabled());
    QTest::mouseClick(&shop.ok(), Qt::LeftButton);
    QVERIFY(shop.ready());
    const auto at = shop.job()["zero"_L1]["at"_L1];
    QVERIFY(std::abs(at["x"_L1].toDouble() - 5 * INCH) < 1);
    QVERIFY(std::abs(at["y"_L1].toDouble() - 6 * INCH) < 1);
    QVERIFY(std::abs(at["z"_L1].toDouble() - 0.75 * INCH) < 1e-3);
}

// DLG-CAM-01 I1
void ViewportCamTest::escapeLeavesNothing() {
    Shop shop;
    QVERIFY(shop.openPanel());
    QVERIFY(shop.layer().blank().has_value());
    QVERIFY(windowHasKeys(shop.window));
    shop.view().setFocus();
    QTest::keyClick(&shop.view(), Qt::Key_Escape);
    QVERIFY(shop.ready());
    QVERIFY(!shop.panel().isVisible());
    QVERIFY(!shop.layer().blank().has_value());
    QVERIFY(shop.job().isEmpty());
}

// trace: R-CAM-002.C3
void ViewportCamTest::aSheetOfTheLibrary() {
    Shop shop;
    QVERIFY(shop.openPanel());
    shop.in<QRadioButton>(u"blankItem"_s).click();
    QVERIFY(shop.ready());
    QCOMPARE(shop.words(shop.panel(), u"jobProblem"_s), u"Choose the material of the blank"_s);
    QVERIFY(!shop.ok().isEnabled());
    shop.choose(u"jobItem"_s, u"mdf-3-4"_s);
    QVERIFY2(shop.ok().isEnabled(), qPrintable(shop.words(shop.panel(), u"jobProblem"_s)));
    QTest::mouseClick(&shop.ok(), Qt::LeftButton);
    QVERIFY(shop.ready());
    const auto blank = shop.job()["blank"_L1];
    QCOMPARE(blank["kind"_L1].toString(), u"item"_s);
    QVERIFY(std::abs(blank["alongX"_L1].toDouble() - 21 * INCH) < 1e-6);
    QCOMPARE(shop.words(shop.overview(), u"SCR-CAM-01.E2"_s), u"Shapeoko 3 XL · 21 × 15 in · fits"_s);
}

void ViewportCamTest::aJobIsChanged() {
    Shop shop;
    shop.go();
    QVERIFY(shop.create());
    QVERIFY(shop.openPanel());
    QCOMPARE(shop.ok().text(), u"Save"_s);
    QCOMPARE(shop.in<QLineEdit>(u"jobName"_s).text(), shop.project.name()); // DLG-CAM-01 E9: the first job starts with it
    // Nothing changed: Save closes and makes no step.
    const auto before = shop.job();
    QTest::mouseClick(&shop.ok(), Qt::LeftButton);
    QVERIFY(shop.ready());
    QVERIFY(!shop.panel().isVisible());
    QCOMPARE(shop.job(), before);
    QVERIFY(shop.openPanel());
    shop.type(shop.in<LengthField>(u"jobMargin"_s), u"3/4 in"_s);
    QTest::mouseClick(&shop.ok(), Qt::LeftButton);
    QVERIFY(shop.ready());
    QCOMPARE(shop.words(shop.overview(), u"SCR-CAM-01.E2"_s), u"Shapeoko 3 XL · 21 1/2 × 15 1/2 in · fits"_s);
    // Another one beside it, which is the one that is shown then.
    shop.overview().findChild<QPushButton *>(u"camNewJob"_s)->click();
    QVERIFY(shop.ready());
    QCOMPARE(shop.ok().text(), u"Create job"_s);
    QTest::mouseClick(&shop.ok(), Qt::LeftButton);
    QVERIFY(shop.ready());
    auto &jobs = *shop.overview().findChild<QComboBox *>(u"camJobs"_s);
    QVERIFY(jobs.isVisible());
    QCOMPARE(jobs.count(), 2);
    QCOMPARE(jobs.currentText(), u"Job 2"_s);
    shop.overview().findChild<QPushButton *>(u"camDeleteJob"_s)->click();
    QVERIFY(shop.ready());
    QVERIFY(!jobs.isVisible());
    QCOMPARE(shop.words(shop.overview(), u"SCR-CAM-01.E2"_s), u"Shapeoko 3 XL · 21 1/2 × 15 1/2 in · fits"_s);
}

// trace: R-CAM-001.C2, C5, SCR-CAM-01.A1, A2
void ViewportCamTest::setupsAndOperations() {
    Shop shop;
    shop.go();
    QVERIFY(shop.create());
    const auto actions = shop.button(u"cam-setup"_s).defaultAction()->menu()->actions();
    QCOMPARE(actions.size(), 3);
    actions[1]->trigger();
    QVERIFY(shop.ready());
    auto &tree = shop.overview().setups();
    QCOMPARE(tree.topLevelItemCount(), 2);
    QVERIFY2(tree.topLevelItem(1)->text(0).contains("bottom"_L1), qPrintable(tree.topLevelItem(1)->text(0)));
    // The blank seen from the second setup: Z of the machine points down into the model.
    QVERIFY(shop.layer().blank()->z.z > 0);
    tree.setCurrentItem(tree.topLevelItem(1));
    QVERIFY(shop.layer().blank()->z.z < 0);

    const auto setup = shop.job()["setups"_L1].toArray()[0].toObject()["id"_L1].toString();
    for (const auto &kind : {u"face"_s, u"pocket"_s})
        QVERIFY(run(shop.project, u"add_operation"_s, {{u"setup"_s, setup}, {u"type"_s, kind}}));
    QVERIFY(shop.ready());
    auto *first = tree.topLevelItem(0);
    QCOMPARE(first->childCount(), 2);
    QVERIFY2(first->child(1)->text(0).startsWith("2 Pocket"_L1) && first->child(1)->text(0).contains("needs a bit"_L1), qPrintable(first->child(1)->text(0)));
    QCOMPARE(first->child(1)->data(0, Qt::AccessibleTextRole).toString(), u"Pocket, needs a bit"_s);
    QVERIFY(!first->child(1)->icon(0).isNull());
    tree.setCurrentItem(first->child(1));
    QTest::keyClick(&tree, Qt::Key_Up, Qt::AltModifier);
    QVERIFY(shop.ready());
    QVERIFY(tree.topLevelItem(0)->child(0)->text(0).startsWith("1 Pocket"_L1));
    QVERIFY2(tree.currentItem() == tree.topLevelItem(0)->child(0), "what is chosen moves along");
    QTest::keyClick(&tree, Qt::Key_Delete);
    QVERIFY(shop.ready());
    QCOMPARE(tree.topLevelItem(0)->childCount(), 1);
}

void ViewportCamTest::onlyOnTheCamTab() {
    Shop shop;
    QVERIFY(!shop.bar().isVisible());
    QVERIFY(!shop.overview().isVisible());
    shop.go();
    QVERIFY(shop.create());
    QVERIFY(shop.layer().marker().has_value());
    shop.window.findChild<WorkspaceSwitch *>()->go(WorkspaceSwitch::Model);
    QVERIFY(shop.ready());
    QVERIFY(!shop.layer().marker().has_value());
    QVERIFY(!shop.bar().isVisible());
    QVERIFY(!shop.overview().isVisible());
}

// Mark as machined and the zero both take clicks on faces: each only in its own workspace (R-MACH-006, DLG-CAM-01 E4).
void ViewportCamTest::markingFacesTakesNoClicks() {
    Shop shop;
    auto &tabs = *shop.window.findChild<WorkspaceSwitch *>();
    auto &marking = *shop.window.findChild<MachinedMode *>();
    const Vec3 onTop{4.5 * INCH, 5.5 * INCH, 0.75 * INCH};
    shop.window.tools().start(u"mark_machined"_s);
    QVERIFY(marking.panel().isVisible());
    // The job takes the clicks from the tool.
    QVERIFY(shop.openPanel());
    QVERIFY(marking.panel().isHidden());
    shop.look(StandardView::top, 20 * INCH, false);
    shop.in<QToolButton>(u"zeroPick"_s).click();
    shop.click(shop.seen(onTop));
    QVERIFY(!shop.panel().isPicking());
    QTest::mouseClick(&shop.ok(), Qt::LeftButton);
    QVERIFY(shop.ready());
    const auto job = shop.job();
    QVERIFY(job["zero"_L1]["at"_L1].isObject());
    QVERIFY(marking.panel().faces().isEmpty());
    // Started while a job is set up, the tool goes to Model and takes them from the job.
    QVERIFY(shop.openPanel());
    shop.window.tools().start(u"mark_machined"_s);
    QVERIFY(shop.ready());
    QCOMPARE(tabs.workspace(), WorkspaceSwitch::Model);
    QCOMPARE(shop.window.tools().active(), u"mark_machined"_s);
    QVERIFY(marking.panel().isVisible());
    QVERIFY(!shop.panel().isVisible());
    shop.look(StandardView::top, 20 * INCH, false);
    shop.click(shop.seen(onTop));
    QVERIFY(QTest::qWaitFor([&] { return marking.isSettled(); }, 20000));
    QCOMPARE(marking.panel().faces().size(), 1);
    QTest::mouseClick(marking.panel().findChild<QPushButton *>(u"machinedOk"_s), Qt::LeftButton);
    QVERIFY(QTest::qWaitFor([&] { return marking.isSettled(); }, 20000));
    shop.view().offScreen();
    QCOMPARE(marking.labels().size(), 1);
    // On the CAM tab the mark is not shown, and the job is as it was.
    shop.go();
    shop.view().offScreen();
    QVERIFY(marking.labels().isEmpty());
    QCOMPARE(shop.job(), job);
}

// A job cuts the part as it is in Model, wherever and however often Assembly places it (R-CAM-001 C1, R-ASM-001 C1).
void ViewportCamTest::placedPartsAreLeftAlone() {
    Shop shop;
    for (const auto &at : {QJsonArray{1, 0, 0, 0, 1, 0, 0, 0, 1, 900, 0, 0}, QJsonArray{0, -1, 0, 1, 0, 0, 0, 0, 1, 0, 900, 40}})
        QVERIFY2(run(shop.project, u"insert_instance"_s, {{u"part"_s, u"part-1"_s}, {u"at"_s, at}}), qPrintable(shop.project.problem()));
    auto &tabs = *shop.window.findChild<WorkspaceSwitch *>();
    tabs.go(WorkspaceSwitch::Assembly);
    QVERIFY(shop.ready());
    QCOMPARE(shop.view().scene().bodies().size(), std::size_t(2));
    const auto placed = shop.view().scene().bodies().begin()->first;
    shop.window.selection().set({{placed, render::Kind::body, 0}});

    QVERIFY(shop.openPanel()); // straight from Assembly, with a placed part chosen there
    QCOMPARE(shop.view().scene().bodies().size(), std::size_t(1));
    QVERIFY(shop.view().scene().bodies().at("extrude-1").at.stays());
    QCOMPARE(shop.in<QComboBox>(u"jobBody"_s).count(), 1);
    QCOMPARE(shop.in<QComboBox>(u"jobBody"_s).currentData().toString(), u"extrude-1"_s);
    QCOMPARE(shop.words(shop.panel(), u"jobProblem"_s), QString());
    shop.in<QRadioButton>(u"blankBody"_s).click();
    QVERIFY(shop.ready());
    QCOMPARE(shop.in<QComboBox>(u"jobBlankBody"_s).count(), 0); // a placed part is no other body
    shop.in<QRadioButton>(u"blankMargin"_s).click();
    QVERIFY(shop.ready());
    QTest::mouseClick(&shop.ok(), Qt::LeftButton);
    QVERIFY(shop.ready());
    QCOMPARE(shop.job()["body"_L1].toString(), u"extrude-1"_s);
    const auto low = shop.layer().blank()->low, high = shop.layer().blank()->high;
    QVERIFY2(std::abs(low.x + INCH / 2) < 0.01 && std::abs(high.x - 20.5 * INCH) < 0.01, "around the part in Model");

    // Moving a placed part changes nothing that a toolpath comes from.
    const auto key = shop.job()["key"_L1].toString();
    const auto first = QString::fromStdString(placed.substr(0, placed.find(':')));
    QVERIFY2(run(shop.project, u"move_instances"_s, {{u"instances"_s, QJsonArray{first}}, {u"by"_s, QJsonArray{1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 70}}}), qPrintable(shop.project.problem()));
    QVERIFY(shop.ready());
    QCOMPARE(shop.job()["key"_L1].toString(), key);
    QCOMPARE(shop.layer().blank()->low, low);

    tabs.go(WorkspaceSwitch::Assembly);
    QVERIFY(shop.ready());
    QCOMPARE(shop.view().scene().bodies().size(), std::size_t(2));
    QVERIFY(!shop.layer().marker().has_value());
    QVERIFY(!shop.bar().isVisible());
}

void ViewportCamTest::aProjectWithoutAPart() {
    Shop shop(false);
    QVERIFY(shop.openPanel());
    QCOMPARE(shop.words(shop.panel(), u"jobProblem"_s), u"Draw a part first. A job cuts a body."_s);
    QVERIFY(!shop.ok().isEnabled());
}

QTEST_MAIN(ViewportCamTest)
#include "viewport_cam_test.moc"
