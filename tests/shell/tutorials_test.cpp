// The built-in tutorials in the window (R-APP-021, R-APP-022): one hand does each action of their files on the real controls.
#include "dialogs.h"
#include "drawing_mode.h"
#include "export_mode.h"
#include "interface_scale.h"
#include "left_behind.h"
#include "side_panel.h"
#include "tool_register.h"
#include "tutorial_mode.h"
#include "viewport_fixture.h"
#include "waiting.h"
#include "workspace_frame.h"
#include "workspace_mode.h"
#include "workspace_tabs.h"

#include <QAbstractButton>
#include <QAction>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QRegularExpression>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QToolButton>

using namespace Qt::StringLiterals;

class TutorialsTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void theControlsAreKnown();
    void playedToTheEnd_data();
    void playedToTheEnd();
    void pointsWithoutLocking();
    void saysAllInLargeLetters();
    void theArrowKeepsOffThePanel();
    void leftAndContinued();
    void offeredForTheChosenType();
    void looksBackAndShows();
    void saysTheWayBack();
    void theirOwnWorkIsNotTouched();
};

VIEWPORT_INIT_TEST_CASE(TutorialsTest)

namespace {

// The app at its start screen, with a folder of its own for the files.
struct School : Opened {
    School() : Opened({}, {1500, 950}) {
        project.close();
        settings.addRecent(folder.filePath(u"before.hackcad"_s)); // where new files go then: never the documents of whoever runs this
        auto exports = ExportDialog::systemWork();
        exports.askFolder = [this](QWidget &, const QString &) { return folder.path(); };
        exports.showFolder = [](const QString &) {};
        exports.openFiles = [](const QString &, const QStringList &) { return true; };
        mode().find<ExportMode>()->setWork(exports);
        PdfDialog::Work pdf;
        pdf.askFile = [this](QWidget &, const QString &) { return folder.filePath(u"drawing.pdf"_s); };
        mode().find<ExportMode>()->setPdfWork(pdf);
        mode().find<DrawingMode>()->setPlansFile([this](QWidget &, const QString &) { return folder.filePath(u"plans.pdf"_s); });
        settleLayout();
    }
    WorkspaceModes &mode() { return window.frame().modes(); }
    TutorialMode &tutorial() { return *mode().find<TutorialMode>(); }
    QPushButton &button(const QString &name) { return in<QPushButton>(window, name); }
    QJsonObject query(const QString &view, const QByteArray &args = "{}") {
        return QJsonDocument::fromJson(project.query(view, args).value_or(QByteArray())).object();
    }
    void begin(const QString &id) {
        in<QMenu>(window, u"helpMenu"_s); // it is there
        window.findChild<QAction *>(u"tutorial-"_s + id)->trigger();
        QVERIFY(tutorial().isOn());
        QVERIFY(windowHasKeys(window));
    }
    // The body and what it holds, for each body, and the names of the features.
    std::map<std::string, double> volumes() const {
        std::map<std::string, double> all;
        for (const auto &[id, body] : view.bodies().bodies())
            all[id] = volumeOf(*body);
        return all;
    }
    QStringList features() const {
        QStringList names;
        for (const auto *step : window.findChildren<QAbstractButton *>(QRegularExpression(u"^step-"_s)))
            names << step->objectName();
        return names;
    }
    QTemporaryDir folder;
};

// Does what the panel says with the mouse and the keys, one action after the other, also in dialogs, until an end or an action that
// changes nothing.
class Hand : public QObject {
public:
    explicit Hand(School &school) : m_school(school) {}

    // Plays until the step has this number; 0 is the end of the tutorial. Says what went wrong; empty for nothing.
    QString playTo(int step) {
        m_to = step;
        m_isOver = false;
        m_problem.clear();
        m_since.start();
        next();
        if (!QTest::qWaitFor([this] { return m_isOver; }, 240000))
            m_problem = u"Took too long at: "_s + m_last;
        m_isOver = true;
        return m_problem;
    }
    QStringList done; // what it did

private:
    void next() { QTimer::singleShot(60, this, &Hand::act); }

    void act() {
        auto &mode = m_school.tutorial();
        if (m_isOver)
            return;
        if (mode.step() == m_to && !QApplication::activeModalWidget()) {
            m_isOver = true;
            return;
        }
        next(); // first, as what follows may open a dialog and wait for it
        if (mode.step() == m_to) {
            QApplication::activeModalWidget()->close(); // the file is written
            return;
        }
        if (!m_school.project.waitForRebuild())
            return;
        const auto action = mode.action();
        const auto key = u"%1: %2 at %3,%4"_s.arg(mode.step()).arg(action.text).arg(int(action.place.area.x())).arg(int(action.place.area.y()));
        if (key != m_seen) { // it is done when it has stood still for a moment
            m_seen = key;
            m_quiet.start();
            return;
        }
        if (m_quiet.elapsed() < 250)
            return;
        if (key == m_last) {
            if (m_since.elapsed() > 20000)
                stop(u"Nothing happened after: "_s + m_last);
            return;
        }
        if (!action.place) {
            if (m_quiet.elapsed() > 5000)
                stop(u"No way on at: "_s + key);
            return;
        }
        m_last = key;
        m_since.start();
        if (done.count(key) > 3)
            return stop(u"Goes round in circles at: "_s + key);
        done << key;
        for (const auto *label : mode.panel().findChildren<QLabel *>())
            if (label->isVisible() && label->wordWrap() && label->height() < label->heightForWidth(label->width()))
                return stop(u"Words are cut in the panel, %1 of %2 high: "_s.arg(label->height()).arg(label->heightForWidth(label->width())) + label->text());
        use(action);
    }

    void use(const TutorialAction &action) {
        const auto &data = action.data;
        auto &place = action.place;
        const auto points = data["click"_L1].toArray();
        if (const auto at = data.contains("move"_L1) ? m_school.tutorial().controls().pointOf(data["move"_L1].toArray()) : std::nullopt)
            m_school.move(*at);
        if (data["control"_L1] == "view"_L1) {
            if (!place.isPoint)
                return stop(u"The place to click is not in the view: "_s + action.text);
            m_school.click(place.area.center());
        } else if (data.contains("choose"_L1)) {
            auto *list = qobject_cast<QComboBox *>(place.widget.data());
            const int entry = list->findData(data["choose"_L1].toString());
            list->setCurrentIndex(entry);
            emit list->activated(entry);
        } else if (data["control"_L1] == "step"_L1) {
            QTest::mouseDClick(place.widget, Qt::LeftButton, {}, place.area.center().toPoint()); // Qt sends the first click too
        } else if (!data.contains("keys"_L1)) {
            QTest::mouseClick(place.widget, Qt::LeftButton, {}, place.area.center().toPoint());
        }
        for (const auto letter : data["keys"_L1].toString()) {
            auto *into = QApplication::focusWidget();
            if (!into)
                return stop(u"Nothing has the keys: "_s + action.text);
            if (letter == '\t'_L1)
                QTest::keyClick(into, Qt::Key_Tab);
            else if (letter == '\n'_L1)
                QTest::keyClick(into, Qt::Key_Return);
            else
                QTest::keyClicks(into, letter);
        }
    }

    void stop(const QString &problem) {
        m_problem = problem;
        m_isOver = true;
        qWarning().noquote() << problem << "| keys at" << QApplication::focusWidget() << m_school.project.query(u"outline"_s).value_or(QByteArray());
        if (const auto picture = qEnvironmentVariable("HACKCAD_TUTORIAL_PICTURE"); !picture.isEmpty()) // for whoever mends it
            m_school.window.grab().save(picture);
        if (auto *dialog = QApplication::activeModalWidget())
            dialog->close();
    }

    School &m_school;
    int m_to = 0;
    bool m_isOver = false;
    QString m_problem, m_seen, m_last;
    QElapsedTimer m_quiet, m_since;
};

} // namespace

// The names in the core and the places in the window are the same list (R-APP-021 C7).
void TutorialsTest::theControlsAreKnown() {
    School at;
    QStringList known;
    for (const auto &name : at.query(u"tutorials"_s)[u"controls"].toArray())
        known << name.toString();
    known.sort();
    QVERIFY(!known.isEmpty());
    QCOMPARE(at.tutorial().controls().names(), known);
}

// R-APP-022 TC-1: each tutorial is done with the mouse and the keys, just as its texts say, and ends with its files.
void TutorialsTest::playedToTheEnd_data() {
    QTest::addColumn<QString>("id");
    for (const auto *id : {"phone-stand", "shelf", "esp32-case", "drilled-bracket"})
        QTest::newRow(id) << QString::fromLatin1(id);
}

void TutorialsTest::playedToTheEnd() {
    QFETCH(const QString, id);
    School at;
    at.begin(id);
    Hand hand(at);
    QCOMPARE(hand.playTo(0), QString());
    QVERIFY(at.tutorial().isFinished());
    QVERIFY(in(at.window, u"tutorialEnd"_s).isVisible());
    QVERIFY(at.settings.tutorial(id).isEmpty());
    QVERIFY(!QDir(at.folder.path()).entryList(id == u"phone-stand" || id == u"esp32-case" ? QStringList{u"*.stl"_s, u"*.3mf"_s} : QStringList{u"*.pdf"_s}).isEmpty());

    // R-APP-021 TC-3: skipping every step gives the same model.
    School other;
    other.begin(id);
    const auto steps = other.tutorial().panel().page().steps;
    for (int i = 0; i < steps; ++i)
        QTest::mouseClick(&other.button(u"tutorialOn"_s), Qt::LeftButton);
    QVERIFY(other.tutorial().isFinished());
    QVERIFY(rebuilt(at.project) && rebuilt(other.project));
    settleLayout();
    QCOMPARE(other.features(), at.features());
    const auto made = at.volumes(), skipped = other.volumes();
    QVERIFY(!made.empty());
    QCOMPARE(skipped.size(), made.size());
    for (const auto &[body, volume] : made)
        QVERIFY2(std::abs(skipped.at(body) - volume) < volume * 1e-6, qPrintable(u"%1: %2, not %3"_s.arg(QString::fromStdString(body)).arg(skipped.at(body), 0, 'f', 3).arg(volume, 0, 'f', 3)));
}

// R-APP-021 TC-2: the tab of the step opens, its tool has the ring, no tool is off, and what stands in the way can be undone.
// With letters of twice the size in a small window nothing of the step is cut off.
void TutorialsTest::saysAllInLargeLetters() {
    const auto normal = qScopeGuard([] { setInterfaceScale(100); });
    setInterfaceScale(200);
    School at;
    at.window.resize(1280, 800);
    at.begin(u"phone-stand"_s);
    at.tutorial().skip();
    QTRY_COMPARE(at.tutorial().step(), 2);
    QTRY_VERIFY(at.tutorial().panel().isVisible());
    const auto cut = [&at] {
        QStringList names;
        for (const auto *name : {"tutorialStep", "tutorialAction"})
            if (const auto &words = in(at.window, QLatin1StringView(name)); words.visibleRegion() != QRegion(words.rect()))
                names << words.objectName();
        for (const auto *label : at.tutorial().panel().findChildren<QLabel *>())
            if (label->isVisible() && label->height() < (label->wordWrap() ? label->heightForWidth(label->width()) : label->sizeHint().height()))
                names << label->objectName();
        for (const auto *button : at.tutorial().panel().findChildren<QPushButton *>())
            if (button->isVisible() && button->height() < button->sizeHint().height())
                names << button->objectName();
        return names.join(u' ');
    };
    QTRY_COMPARE(cut(), QString());
    QVERIFY2(at.view.height() >= 200, qPrintable(QString::number(at.view.height()))); // and there is room to work

    QVERIFY(runCommand(at.project, "delete_feature", R"({"feature":"sketch-1"})"));
    auto &undo = at.button(u"tutorialUndo"_s);
    QTRY_VERIFY(undo.isVisible() && undo.visibleRegion() == QRegion(undo.rect())); // the way back is in sight
}

void TutorialsTest::pointsWithoutLocking() {
    School at;
    at.begin(u"phone-stand"_s);
    auto &mode = at.tutorial();
    auto *area = at.window.findChild<PanelArea *>();
    at.window.resize(900, 700); // so narrow that the properties are folded away
    settleLayout();
    QVERIFY(area->isNarrow() && !area->isPanelOpen(PanelArea::Right));
    QTRY_VERIFY(mode.panel().isVisible()); // it is over the view then
    auto &workspaces = *at.window.findChild<WorkspaceSwitch *>();
    workspaces.go(WorkspaceSwitch::Drawing);
    QCOMPARE(workspaces.workspace(), WorkspaceSwitch::Drawing);
    QVERIFY(runCommand(at.project, "create_part", R"({"name":"Stand"})"));
    QVERIFY(runCommand(at.project, "add_sketch", R"({"part":"part-1","attachment":{"plane":"top"},"entities":[],"constraints":[]})"));
    QVERIFY(runCommand(at.project, "draw_shape", R"({"feature":"sketch-1","shape":"rectangle","points":[[0,0],[60,40]],"values":[80,60],"automatic":true})"));
    QTRY_COMPARE(mode.step(), 2);
    QTRY_COMPARE(workspaces.workspace(), WorkspaceSwitch::Model);
    QToolButton *extrude = nullptr;
    QTRY_VERIFY((extrude = qobject_cast<QToolButton *>(mode.pointer().place().widget.data())));
    QCOMPARE(extrude->defaultAction()->objectName(), at.window.tools().action(u"extrude"_s)->objectName());

    const auto usable = [&at] {
        QStringList on;
        for (const auto *action : at.window.findChildren<QAction *>())
            if (action->isEnabled() && !action->objectName().isEmpty() && action->objectName() != u"tutorialGoTo"_s)
                on << action->objectName();
        return on;
    };
    QVERIFY(!in(at.window, u"tutorialOff"_s).isVisible());
    QVERIFY(runCommand(at.project, "delete_feature", R"({"feature":"sketch-1"})"));
    QTRY_VERIFY(in(at.window, u"tutorialOff"_s).isVisible());
    QCOMPARE(mode.step(), 1);
    QTest::mouseClick(&at.button(u"tutorialUndo"_s), Qt::LeftButton);
    QCOMPARE(mode.step(), 2);
    QTRY_VERIFY(!in(at.window, u"tutorialOff"_s).isVisible());
    QVERIFY(at.features().contains(u"step-sketch-1"_s));

    const auto during = usable();
    QTest::mouseClick(&at.button(u"SCR-HELP-04.E5"_s), Qt::LeftButton);
    QVERIFY(!mode.isOn() && !mode.panel().isVisible() && !mode.pointer().place());
    QCOMPARE(usable(), during);
}

// R-APP-021 TC-3, SCR-HELP-04.S4: left at step 2, it goes on there after a restart, from the card of the start screen.
// In a narrow window the panel lies under the toolbar, where the arrow of a tool would be.
void TutorialsTest::theArrowKeepsOffThePanel() {
    int marked = 0;
    for (const auto &size : {QSize(900, 700), QSize(1100, 800)}) {
        School at;
        at.begin(u"phone-stand"_s);
        auto &mode = at.tutorial();
        at.window.resize(size);
        settleLayout();
        for (int step = mode.step(); step < 5; mode.skip(), ++step) {
            QTRY_COMPARE(mode.step(), step);
            QVERIFY(at.project.waitForRebuild());
            QTRY_VERIFY(mode.panel().isVisible());
            QTest::qWait(400); // the ring is put where its control is now a few times each second
            const auto arrow = mode.pointer().arrow();
            const auto &place = mode.pointer().place();
            if (!place || mode.panel().isAncestorOf(place.widget))
                continue;
            ++marked;
            const QRect panel(mode.panel().mapToGlobal(QPoint()), mode.panel().size());
            QVERIFY2(!arrow.isEmpty() && !arrow.intersects(panel),
                     qPrintable(u"%1 at step %2, the panel is at %3"_s.arg(place.widget->objectName()).arg(step).arg(panel.top())));
        }
    }
    QVERIFY(marked >= 3);
}

void TutorialsTest::leftAndContinued() {
    School at;
    auto &start = at.button(u"startTutorial"_s);
    QCOMPARE(start.text(), u"Start"_s);
    QVERIFY(!at.button(u"tutorialAgain"_s).isVisible());
    QTest::mouseClick(&start, Qt::LeftButton);
    QTRY_VERIFY(at.tutorial().isOn());
    QTest::mouseClick(&at.button(u"tutorialOn"_s), Qt::LeftButton);
    QCOMPARE(at.tutorial().step(), 2);
    const auto path = at.project.path();
    QVERIFY(QFileInfo::exists(path));
    QTest::mouseClick(&at.button(u"SCR-HELP-04.E5"_s), Qt::LeftButton);
    QCOMPARE(at.project.path(), path); // the project stays open

    School later; // its settings are read from the same place
    later.settings.keepTutorial(u"phone-stand"_s, at.settings.tutorial(u"phone-stand"_s));
    auto &on = later.button(u"startTutorial"_s);
    QCOMPARE(on.text(), u"Continue · 2 of 8"_s);
    QVERIFY(later.button(u"tutorialAgain"_s).isVisible());
    QTest::mouseClick(&on, Qt::LeftButton);
    QTRY_VERIFY(later.tutorial().isOn());
    QCOMPARE(later.tutorial().step(), 2);
    QCOMPARE(later.project.path(), path);
    QTRY_VERIFY(later.features().contains(u"step-sketch-1"_s));

    // Without its file it begins anew.
    School lost;
    lost.settings.keepTutorial(u"phone-stand"_s, {{u"path"_s, lost.folder.filePath(u"gone.hackcad"_s)}, {u"step"_s, 5}, {u"steps"_s, 8}});
    lost.begin(u"phone-stand"_s);
    QCOMPARE(lost.tutorial().step(), 1);
}

// SCR-SHELL-01.E10: the card has the tutorial of the type that is chosen; Help has them all.
void TutorialsTest::offeredForTheChosenType() {
    School at;
    const auto *offer = &in<QLabel>(at.window, u"tutorialOffer"_s);
    QStringList made;
    for (const auto *type : {"print3d", "woodworking", "electronics", "machining"}) {
        QTest::mouseClick(&in(at.window, u"type-"_s + QString::fromLatin1(type)), Qt::LeftButton);
        made << offer->text();
    }
    QCOMPARE(made, (QStringList{u"Make a phone stand"_s, u"Make a small shelf"_s, u"Make a case for an ESP32 board"_s, u"Make a drilled bracket"_s}));
    QCOMPARE(in<QMenu>(at.window, u"helpTutorials"_s).actions().size(), 4);
}

// SCR-HELP-04.E3, E4: Back shows a step again, Next comes on, and Show me changes nothing.
void TutorialsTest::looksBackAndShows() {
    School at;
    at.begin(u"phone-stand"_s);
    auto &mode = at.tutorial();
    auto &back = at.button(u"tutorialBack"_s), &on = at.button(u"tutorialOn"_s);
    QVERIFY(!back.isEnabled());
    QTest::mouseClick(&on, Qt::LeftButton);
    QTest::mouseClick(&on, Qt::LeftButton);
    QCOMPARE(mode.step(), 3);
    QTest::mouseClick(&back, Qt::LeftButton);
    QTest::mouseClick(&back, Qt::LeftButton);
    QCOMPARE(mode.panel().page().number, 1);
    QVERIFY(mode.panel().page().isBack && !mode.pointer().place());
    QTest::mouseClick(&on, Qt::LeftButton);
    QCOMPARE(mode.panel().page().number, 2);
    QTest::mouseClick(&on, Qt::LeftButton);
    QCOMPARE(mode.panel().page().number, 3);
    QVERIFY(!mode.panel().page().isBack);
    QCOMPARE(mode.step(), 3); // nothing was skipped on the way

    QTRY_VERIFY(!mode.action().data.isEmpty());
    QVERIFY(rebuilt(at.project));
    const auto before = at.query(u"outline"_s);
    QSignalSpy shown(&mode.pointer(), &TutorialPointer::shown);
    QTest::mouseClick(&at.button(u"SCR-HELP-04.E3"_s), Qt::LeftButton);
    QVERIFY(mode.pointer().isShowing());
    QVERIFY(shown.wait(20000));
    QCOMPARE(at.query(u"outline"_s), before);
    QVERIFY(at.window.tools().active().isEmpty());

    // The keys go to the marked control (A1).
    QVERIFY(windowHasKeys(at.window));
    at.window.findChild<QAction *>(u"tutorialGoTo"_s)->trigger();
    QCOMPARE(QApplication::focusWidget(), mode.pointer().place().widget.data());
}

// SCR-HELP-04.I3: a member who is somewhere else is told how to come back, never stopped.
void TutorialsTest::saysTheWayBack() {
    School at;
    at.begin(u"phone-stand"_s);
    auto &mode = at.tutorial();
    for (int i = 0; i < 4; ++i)
        QTest::mouseClick(&at.button(u"tutorialOn"_s), Qt::LeftButton);
    QCOMPARE(mode.step(), 5);
    QVERIFY(rebuilt(at.project));
    // The view from behind: the front cannot be clicked.
    at.view.turnTo(StandardView::back);
    QTRY_VERIFY2(mode.action().text.startsWith(u"The place to click is on a side that you do not see."_s), qPrintable(mode.action().text));
    at.view.turnTo(StandardView::isometric);
    QTRY_VERIFY(!at.view.isMoving() && mode.action().data["control"_L1] == "view"_L1);
    // Too near to see it: Show me takes the camera back.
    auto near_by = at.view.camera();
    near_by.centre = near_by.centre + Vec3{500, 500, 0};
    at.view.setCamera(near_by);
    QTRY_VERIFY2(mode.action().text.contains(u"Zoom to fit"_s), qPrintable(mode.action().text));
    at.view.zoomToFit();
    QTRY_VERIFY(!mode.action().text.contains(u"Zoom to fit"_s));
    // Another tool is open: the one of the step can be pressed all the same.
    at.window.tools().action(u"hole"_s)->trigger();
    QCOMPARE(at.window.tools().active(), u"hole"_s);
    QTRY_COMPARE(mode.action().data["control"_L1].toString(), u"extrude"_s);
    at.window.tools().endActive();
    // The timeline is rolled back.
    QVERIFY(runCommand(at.project, "roll_back", R"({"part":"part-1","at":"extrude-1"})"));
    QTRY_VERIFY2(mode.action().text.contains(u"arrow to the end"_s), qPrintable(mode.action().text));
    QTest::mouseClick(mode.action().place.widget, Qt::LeftButton);
    QTRY_COMPARE(mode.action().data["control"_L1].toString(), u"view"_s);
}

// FL-HELP-02 N1: a tutorial has a project and a file of its own.
void TutorialsTest::theirOwnWorkIsNotTouched() {
    School at;
    const auto own = at.folder.filePath(u"Phone stand.hackcad"_s);
    QVERIFY(at.project.create(u"print3d"_s));
    QVERIFY(runCommand(at.project, "create_part", R"({"name":"Mine"})"));
    QVERIFY(at.project.save(own));
    at.settings.addRecent(own);
    QFile file(own);
    QVERIFY(file.open(QFile::ReadOnly));
    const auto before = file.readAll();
    at.begin(u"phone-stand"_s);
    QVERIFY(at.project.path() != own);
    QTest::mouseClick(&at.button(u"tutorialOn"_s), Qt::LeftButton);
    QVERIFY(file.seek(0));
    QCOMPARE(file.readAll(), before);
    // Their own project opened again ends the tutorial; how far it came is kept.
    QVERIFY(at.project.open(own));
    QVERIFY(!at.tutorial().isOn());
    QCOMPARE(at.settings.tutorial(u"phone-stand"_s)["step"_L1].toInt(), 2);
}

QTEST_MAIN(TutorialsTest)
#include "tutorials_test.moc"
