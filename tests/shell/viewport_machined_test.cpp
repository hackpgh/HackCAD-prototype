// The tool Mark as machined in the window (R-MACH-006, SCR-MACH-04): the green faces with their finish, the list, marks that are
// taken away, another finish, and a mark whose face is gone.
#include "boxes.h"
#include "../core/marked_plate_commands.h"
#include "app_window.h"
#include "drawing_window.h"
#include "finish_choice.h"
#include "graphics.h"
#include "machined_mode.h"
#include "machined_panel.h"
#include "selection.h"
#include "settings.h"
#include "tool_register.h"
#include "viewport.h"
#include "viewport_fixture.h"
#include "waiting.h"
#include "workspace_mode.h"
#include "workspace_tabs.h"

#include <QAction>
#include <QDoubleSpinBox>
#include <QJsonDocument>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QTreeWidget>
#include <QtTest>

#include <algorithm>

namespace {

using namespace Qt::StringLiterals;

// The plate with a bore in the window of a machining project, seen from the front and above.
struct Shop {
    AppWindow app{{}, u"machining"_s};
    Project &project = app.project;
    StartWindow &window = app.window;
    Viewport &view = *app.window.findChild<Viewport *>();
    MachinedMode &mode = *app.window.findChild<MachinedMode *>();
    MachinedPanel &panel = mode.panel();
    bool isMade = false;

    explicit Shop(const std::vector<std::string> &commands = marked::plate_with_bore()) {
        isMade = true;
        for (const auto &command : commands)
            isMade = isMade && runWritten(project, command);
        isMade = isMade && rebuilt(project);
        app.settings.setShowsGrid(false);
        view.setCamera({{30, 30, 10}, -60, 50, 110, false});
        settleLayout();
    }
    QPoint seen(const render::Vec3 &point) const {
        const auto at = view.camera().project(point, {double(view.width()), double(view.height())}).at;
        return QPoint(int(at.x), int(at.y));
    }
    QPoint top() const { return seen({50, 50, 20}); }
    QPoint front() const { return seen({30, 0, 10}); }
    QPoint bore() const { return seen({30, 41, 18}); } // its wall at the back
    void click(const QPoint &at) const { QTest::mouseClick(&view, Qt::LeftButton, {}, at); }
    // The pointer goes where no face is highlighted below it. An event of its own: QTest sends none when the pointer is there already.
    void away() const {
        const QPoint at(3, 3);
        QMouseEvent move(QEvent::MouseMove, at, view.mapToGlobal(at), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
        QApplication::sendEvent(&view, &move);
    }
    void hover(int row) const {
        list().scrollToItem(list().topLevelItem(row));
        const QPoint at(5, list().visualItemRect(list().topLevelItem(row)).center().y());
        auto &rows = *list().viewport();
        QMouseEvent move(QEvent::MouseMove, at, rows.mapToGlobal(at), Qt::NoButton, Qt::NoButton, Qt::NoModifier); // the test screen is smaller than the window at 200 %
        QApplication::sendEvent(&rows, &move);
    }
    template <typename Widget> Widget &at(const QString &name) const { return *panel.findChild<Widget *>(name); }
    QTreeWidget &list() const { return *panel.findChild<QTreeWidget *>(); }
    QString row(int number) const { return number < list().topLevelItemCount() ? list().topLevelItem(number)->text(1) : QString(); }
    bool settled() const {
        return QTest::qWaitFor([this] { return mode.isSettled(); }, 20000);
    }
    bool start() const {
        window.tools().start(u"mark_machined"_s);
        return panel.isVisible() && settled();
    }
    QImage picture() const { return view.offScreen(); }
    QColor colour(const QPoint &at) const {
        const auto image = picture();
        return image.pixelColor(QPoint(at.x() * image.width() / view.width(), at.y() * image.height() / view.height()));
    }
    // Marks the top and the bore with the usual finish.
    bool markTwo() const {
        if (!start())
            return false;
        click(top());
        click(bore());
        if (!settled() || !at<QPushButton>(u"machinedOk"_s).isEnabled())
            return false;
        at<QPushButton>(u"machinedOk"_s).click();
        return settled();
    }
};

int greenness(const QColor &colour) { return colour.green() - std::max(colour.red(), colour.blue()); }
bool isGreen(const QColor &colour) { return colour.green() > colour.red() + 15 && colour.green() > colour.blue() + 15; }

} // namespace

class ViewportMachinedTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
        if (const auto why = missingGraphics(); !why.isEmpty()) {
            QVERIFY2(!graphicsRequired(), qPrintable(why));
            QSKIP(qPrintable(why));
        }
    }
    void greenWithItsFinishAndHighlighted();
    void inEveryDisplay_data() { everyDisplay(); }
    void inEveryDisplay();
    void selectedFacesInOneStep();
    void clickedAgainOrInTheList();
    void anotherFinish();
    void keys();
    void aMarkWhoseFaceIsGone();
    void onlyInTheModel();
    void notWhileARebuildWaits();
};

// TC-3 of R-MACH-006.
void ViewportMachinedTest::greenWithItsFinishAndHighlighted() {
    Shop shop;
    QVERIFY(shop.isMade);
    QVERIFY(!isGreen(shop.colour(shop.top())));
    QVERIFY(shop.markTwo());
    QVERIFY(isGreen(shop.colour(shop.top())));
    QVERIFY(isGreen(shop.colour(shop.bore())));
    QVERIFY(!isGreen(shop.colour(shop.front())));
    QCOMPARE(shop.mode.labels(), (QStringList{u"Ra 3.2"_s, u"Ra 3.2"_s}));

    auto &show = *shop.window.findChild<QAction *>(u"showMachinedFaces"_s);
    QVERIFY(show.isChecked());
    show.trigger();
    QVERIFY(!isGreen(shop.colour(shop.top())));
    QVERIFY(shop.mode.labels().isEmpty());
    show.trigger();

    QVERIFY(shop.start());
    QCOMPARE(shop.list().topLevelItemCount(), 2);
    QCOMPARE(shop.row(1), u"√ Ra 3.2"_s);
    const auto before = shop.colour(shop.bore()), other = shop.colour(shop.top());
    shop.hover(1);
    QTRY_VERIFY(shop.colour(shop.bore()) != before);
    QCOMPARE(shop.colour(shop.top()), other);
}

// R-VIEW-007 and R-VIEW-008: the tool takes the face in front, its finish is written there, and its green shows wherever faces do.
void ViewportMachinedTest::inEveryDisplay() {
    QFETCH(int, display);
    const bool hasFaces = render::Display(display) != render::Display::wireframe;
    Shop shop;
    QVERIFY(shop.isMade);
    shop.view.setDisplay(render::Display(display));
    const QPoint beside = shop.seen({50, 20, 20}); // away from what is written on the top
    const auto before = shop.colour(beside), front = shop.colour(shop.front());
    QVERIFY(shop.start());
    shop.click(shop.top());
    QVERIFY(shop.settled());
    QCOMPARE(shop.list().topLevelItemCount(), 1);
    QVERIFY2(shop.list().topLevelItem(0)->text(0).contains(u"top"_s, Qt::CaseInsensitive), qPrintable(shop.list().topLevelItem(0)->text(0)));
    shop.at<QPushButton>(u"machinedOk"_s).click();
    QVERIFY(shop.settled());
    shop.window.selection().clear();
    shop.away();
    savePicture(shop.window, u"machined-%1"_s.arg(display));
    shop.picture();
    QCOMPARE(shop.mode.labels(), QStringList{u"Ra 3.2"_s});
    const auto isTinted = [&] { return greenness(shop.colour(beside)) >= greenness(before) + 5; };
    QCOMPARE(isTinted(), hasFaces);
    QCOMPARE(shop.colour(shop.front()), front);

    auto &show = *shop.window.findChild<QAction *>(u"showMachinedFaces"_s);
    const auto marked = shop.picture();
    show.trigger();
    QVERIFY(shop.picture() != marked); // at least what is written
    QCOMPARE(shop.colour(beside), before);
    show.trigger();
    if (hasFaces) { // and faint, as a part in front of the selection
        shop.view.setInFront({"extrude-1"});
        QVERIFY(isTinted());
    }
}

void ViewportMachinedTest::selectedFacesInOneStep() {
    Shop shop;
    QVERIFY(shop.isMade);
    shop.click(shop.top());
    QTest::mouseClick(&shop.view, Qt::LeftButton, Qt::ShiftModifier, shop.front());
    QCOMPARE(shop.window.selection().items().size(), 2U);
    QVERIFY(shop.start());
    QCOMPARE(shop.list().topLevelItemCount(), 2);
    QVERIFY(!shop.list().topLevelItem(0)->text(0).contains(u"Picked"_s)); // by its name
    shop.at<QPushButton>(u"machinedOk"_s).click();
    QVERIFY(shop.settled());
    shop.picture();
    QCOMPARE(shop.mode.labels().size(), 2);
    shop.project.undo();
    QVERIFY(shop.settled());
    shop.picture();
    QVERIFY(shop.mode.labels().isEmpty());
    shop.project.redo();
    QVERIFY(shop.settled());
    shop.picture();
    QCOMPARE(shop.mode.labels().size(), 2);
}

void ViewportMachinedTest::clickedAgainOrInTheList() {
    Shop shop;
    QVERIFY(shop.isMade);
    QVERIFY(shop.start());
    QCOMPARE(shop.mode.hint().value(), u"Pick the faces that will be machined"_s);
    QVERIFY(!shop.at<QPushButton>(u"machinedOk"_s).isEnabled());
    QVERIFY(shop.at<QLabel>(u"machinedNone"_s).isVisible());
    QCOMPARE(shop.at<QLabel>(u"machinedNone"_s).text(), u"No face is marked yet · Click the faces in the model that a machine will cut to size"_s);
    shop.click(shop.front());
    shop.click(shop.front()); // picked and not picked
    QVERIFY(shop.settled());
    QCOMPARE(shop.list().topLevelItemCount(), 0);
    shop.at<QPushButton>(u"machinedCancel"_s).click();

    QVERIFY(shop.markTwo());
    QVERIFY(shop.start());
    QCOMPARE(shop.mode.hint().value(), u"Click a marked face again to remove its mark"_s);
    shop.click(shop.top());
    QVERIFY(shop.settled());
    QCOMPARE(shop.list().topLevelItemCount(), 1);
    QVERIFY(!isGreen(shop.colour(shop.top())));
    shop.list().setCurrentItem(shop.list().topLevelItem(0));
    QCOMPARE(shop.at<QPushButton>(u"machinedRemove"_s).text(), u"Remove mark"_s);
    shop.at<QPushButton>(u"machinedRemove"_s).click();
    QVERIFY(shop.settled());
    QCOMPARE(shop.list().topLevelItemCount(), 0);
}

void ViewportMachinedTest::anotherFinish() {
    Shop shop;
    QVERIFY(shop.isMade);
    QVERIFY(shop.markTwo());
    QVERIFY(shop.start());
    emit shop.list().itemClicked(shop.list().topLevelItem(1), 0);
    QVERIFY(shop.at<QPushButton>(u"machinedOk"_s).isEnabled());
    QCOMPARE(shop.at<QRadioButton>(u"machinedFinish-0.8"_s).text(), u"Ra 0.8 · smooth as ground"_s);
    QCOMPARE(shop.at<QRadioButton>(u"machinedFinish-6.3"_s).text(), u"Ra 6.3 · visible tool marks"_s);
    shop.at<QRadioButton>(u"machinedFinish-0.8"_s).click();
    QCOMPARE(shop.row(1), u"√ Ra 0.8"_s);
    shop.at<QRadioButton>(u"machinedFinish-other"_s).click();
    auto &value = shop.at<QDoubleSpinBox>(u"machinedFinishValue"_s);
    value.selectAll();
    QTest::keyClicks(&value, u"0.4"_s);
    QTest::keyClick(&value, Qt::Key_Return);
    QVERIFY(shop.settled());
    shop.picture();
    QCOMPARE(shop.mode.labels(), (QStringList{u"Ra 3.2"_s, u"Ra 0.4"_s}));
    QVERIFY(shop.panel.isHidden());
}

void ViewportMachinedTest::keys() {
    Shop shop;
    QVERIFY(shop.isMade);
    QVERIFY(shop.start());
    shop.click(shop.top());
    QTest::keyClick(&shop.view, Qt::Key_Escape);
    QVERIFY(shop.panel.isHidden());
    QVERIFY(shop.start());
    QCOMPARE(shop.list().topLevelItemCount(), 0);
    shop.click(shop.top());
    QTest::keyClick(&shop.view, Qt::Key_Return);
    QVERIFY(shop.panel.isHidden());
    QVERIFY(shop.settled());
    shop.away();
    shop.picture();
    QCOMPARE(shop.mode.labels(), QStringList{u"Ra 3.2"_s});
    QVERIFY(isGreen(shop.colour(shop.top())));
}

// C3: the mark stays in the list, says that it needs a look, and can be taken away there.
void ViewportMachinedTest::aMarkWhoseFaceIsGone() {
    Shop shop;
    QVERIFY(shop.isMade);
    QVERIFY(shop.markTwo());
    QVERIFY(!shop.mode.status());
    QVERIFY(runCommand(shop.project, "delete_feature", R"({"feature":"hole-1"})") && shop.settled());
    QCOMPARE(shop.mode.status().value().text, u"1 machined face to check"_s);
    shop.mode.useStatus();
    QVERIFY(shop.settled());
    QCOMPARE(shop.list().topLevelItemCount(), 2);
    QVERIFY(!shop.list().topLevelItem(1)->toolTip(0).isEmpty());
    QTest::keyClick(&shop.list(), Qt::Key_Home); // the first key only goes into the list
    QTest::keyClick(&shop.list(), Qt::Key_End);
    QTest::keyClick(&shop.list(), Qt::Key_Delete);
    QVERIFY(shop.settled());
    QCOMPARE(shop.list().topLevelItemCount(), 1);
    QVERIFY(!shop.mode.status());
}

void ViewportMachinedTest::onlyInTheModel() {
    Shop shop;
    QVERIFY(shop.isMade);
    QVERIFY(shop.markTwo());
    shop.window.findChild<WorkspaceSwitch *>()->go(WorkspaceSwitch::Assembly);
    shop.picture();
    QVERIFY(shop.mode.labels().isEmpty());
    shop.window.findChild<WorkspaceSwitch *>()->go(WorkspaceSwitch::Model);
    shop.picture();
    QCOMPARE(shop.mode.labels().size(), 2);
}

// A drag leaves its rebuild waiting (R-HIST-016 C3). The marks, which need the shapes, wait with it and are read when it has ended.
void ViewportMachinedTest::notWhileARebuildWaits() {
    Shop shop;
    QVERIFY(shop.isMade);
    QVERIFY(shop.markTwo());
    QVERIFY(shop.project.executeLater(R"({"schema":1,"id":"wait-1","type":"edit_extrude","args":{"feature":"extrude-1","width":67.31}})"));
    QVERIFY(shop.project.rebuildWaits());
    QTRY_VERIFY(!shop.mode.isSettled()); // it has heard of the change
    QVERIFY(!QTest::qWaitFor([&shop] { return shop.mode.isSettled(); }, 300)); // a reading would have ended by then
    QVERIFY(shop.project.rebuildWaits());
    shop.project.requestRebuild();
    QVERIFY(shop.settled());
    QVERIFY(!shop.project.rebuildWaits() && !shop.project.rebuild().isRunning);
    shop.picture();
    QCOMPARE(shop.mode.labels().size(), 2);
}

QTEST_MAIN(ViewportMachinedTest)
#include "viewport_machined_test.moc"
