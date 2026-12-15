// The command search, SCR-SHELL-03: R-TYPE-008, and the shared names and keys of R-TYPE-006 TC-2.
#include "command_search.h"
#include "model.h"
#include "screen_part.h"
#include "settings_dialog.h"
#include "start_window.h"
#include "status_bar.h"
#include "tool_bar.h"
#include "viewport.h"
#include "workspace_frame.h"

#include <QAction>
#include <QCheckBox>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QScopeGuard>
#include <QThread>
#include <QToolButton>
#include <QtTest>

#include <algorithm>

namespace {

using Qt::StringLiterals::operator""_s;

// The app with a project of a type, and its search.
struct App {
    Project project;
    Settings settings;
    StartWindow window{project, settings};

    explicit App(const QString &type = u"print3d"_s) {
        window.files().create({type, u"cam-slider"_s, {}, {}});
        window.resize(1600, 1000);
        window.show();
        QApplication::processEvents();
    }
    template <typename Widget = QWidget> Widget *find(const QString &name) const { return window.findChild<Widget *>(name); }
    ToolRegister &tools() { return window.tools(); }
    QLineEdit *field() const { return find<QLineEdit>(u"SCR-SHELL-03.E1"_s); }
    QListWidget *list() const { return find<QListWidget>(u"SCR-SHELL-03.E2"_s); }
    QWidget *popup() const { return find(u"SCR-SHELL-03"_s); }
    void open(const QString &text = {}) {
        find<QAction>(u"commandSearch"_s)->trigger();
        field()->setText(text);
    }
    // All rows, also the headings.
    QStringList rows() const {
        QStringList result;
        for (int i = 0; i < list()->count(); ++i)
            result << list()->item(i)->text();
        return result;
    }
    // What the highlighted row says.
    QString current() const { return list()->currentItem() ? list()->currentItem()->data(Qt::AccessibleTextRole).toString() : QString(); }
    void press(Qt::Key key) const { QTest::keyClick(field(), key); }
    // Lets tools work, as their issues will; returns the names of those that were started.
    void build(const QStringList &ids) {
        for (const auto &id : ids)
            tools().build(id, [this, id] { started << id; }, [] {});
    }
    QStringList started;
};

SearchEntry entry(const QString &name, SearchEntry::Kind kind = SearchEntry::Tool, const QStringList &otherNames = {},
                  const QString &reason = {}, bool isHere = true) {
    SearchEntry made;
    made.kind = kind;
    made.id = made.name = name;
    made.otherNames = otherNames;
    made.reason = reason;
    made.isHere = isHere;
    return made;
}

QStringList namesOf(const QList<SearchEntry> &entries) {
    QStringList names;
    for (const auto &one : entries)
        names << one.name;
    return names;
}

const QString CTRL_K = QKeySequence(u"Ctrl+K"_s).toString(QKeySequence::NativeText);

} // namespace

class CommandSearchTest : public QObject {
    Q_OBJECT
private slots:
    void theOrderOfResults();
    void wordsInAnyOrderAndCase();
    void everyToolByItsName_data();
    void everyToolByItsName();
    void aPartOfAName();
    void itIsFast();
    void theProjectStaysAsItIs();
    void aToolFromAnotherWorkspace();
    void theLastFive();
    void nothingFound();
    void aToolThatIsNotBuilt();
    void shelvesAndSettings();
    void everyWorkspaceHasIt();
    void theKeysOfTheList();
    void theFocusComesBack();
    void typingIntoTheWindowField();
    void namesAndKeysAsOnTheToolbar();
    void itFitsIntoTheWindow();
};

void CommandSearchTest::theOrderOfResults() {
    // The exact name, names that begin, other names, words inside; whatever the order they come in.
    const QList<SearchEntry> entries{entry(u"Unhole"_s), entry(u"Make a hole"_s), entry(u"Drill"_s, SearchEntry::Tool, {u"hole"_s}),
                                     entry(u"Hole wizard"_s), entry(u"Hole"_s)};
    QCOMPARE(namesOf(search(entries, u"hole"_s)),
             QStringList({u"Hole"_s, u"Hole wizard"_s, u"Drill"_s, u"Make a hole"_s, u"Unhole"_s}));
    // What runs comes before what does not, and then what the project has; but a better match is always better.
    QCOMPARE(namesOf(search({entry(u"Cut a"_s, SearchEntry::Tool, {}, u"no"_s), entry(u"Cut b"_s, SearchEntry::Tool, {}, {}, false),
                             entry(u"Cut c"_s), entry(u"Cut"_s, SearchEntry::Tool, {}, u"no"_s, false)},
                            u"cut"_s)),
             QStringList({u"Cut"_s, u"Cut c"_s, u"Cut b"_s, u"Cut a"_s}));
    // The kind with the best match comes first, and stays together.
    const auto found = search({entry(u"Tape measure"_s), entry(u"Tapes"_s, SearchEntry::Library), entry(u"Tape"_s, SearchEntry::Setting),
                               entry(u"Red tape"_s, SearchEntry::Setting)},
                              u"tape"_s);
    QCOMPARE(namesOf(found), QStringList({u"Tape"_s, u"Red tape"_s, u"Tape measure"_s, u"Tapes"_s}));
}

void CommandSearchTest::wordsInAnyOrderAndCase() {
    const QList<SearchEntry> entries{entry(u"Screws and nuts"_s), entry(u"Hülse"_s)};
    QCOMPARE(namesOf(search(entries, u"NUTS scr"_s)), QStringList{u"Screws and nuts"_s});
    QCOMPARE(namesOf(search(entries, u"HÜLSE"_s)), QStringList{u"Hülse"_s});
    QCOMPARE(namesOf(search(entries, u"nuts bolts"_s)), QStringList());
    QCOMPARE(namesOf(search(entries, u" "_s)), QStringList());
}

void CommandSearchTest::everyToolByItsName_data() {
    QTest::addColumn<QString>("type");
    for (const char *type : {"woodworking", "print3d", "electronics", "machining"})
        QTest::newRow(type) << QString::fromLatin1(type);
}

// R-TYPE-008 TC-1: every tool, whatever the project is
void CommandSearchTest::everyToolByItsName() {
    QFETCH(QString, type);
    App app(type);
    int count = 0;
    for (const auto &craft : app.tools().groups()) {
        for (const auto &tool : craft.tools) {
            const auto name = app.tools().name(tool);
            app.open(name);
            QVERIFY2(app.list()->currentItem(), qPrintable(name));
            QCOMPARE(app.list()->currentItem()->text(), name);
            QCOMPARE(app.rows().first(), u"Tools"_s);
            QCOMPARE(app.list()->currentRow(), 1);
            ++count;
        }
    }
    QVERIFY(count >= 38);
    QCOMPARE(app.project.type(), type);
}

// R-TYPE-008 TC-1. The tool for fillets is called "Fillet and chamfer".
void CommandSearchTest::aPartOfAName() {
    App app;
    app.open(u"fil"_s);
    QCOMPARE(app.rows().at(1), u"Fillet and chamfer"_s);
    app.field()->setText(u"dowel"_s); // another name of a tool of another type
    QCOMPARE(app.rows().at(1), u"Joinery"_s);
    QVERIFY2(app.current().contains(u"Woodworking"_s), qPrintable(app.current()));
    app.field()->setText(u"lumber you can buy"_s); // words of its line
    QCOMPARE(app.rows().at(1), u"Cut from stock"_s);
}

// The best of three times, in milliseconds, from an empty field to the results of each text, the first key of the window among
// them. A computer that is busy with something else holds up the search too, so only the best time of a text says how fast it is.
QList<double> bestTimes(App &app, const QStringList &texts, const char *what) {
    QList<double> best(texts.size(), 1e9);
    QElapsedTimer timer;
    for (int round = 1; round <= 3; ++round) {
        QStringList times;
        for (qsizetype i = 0; i < texts.size(); ++i) {
            app.field()->clear();
            QApplication::processEvents();
            timer.start();
            app.field()->setText(texts[i]);
            QApplication::processEvents();
            const double took = double(timer.nsecsElapsed()) / 1e6;
            best[i] = std::min(best[i], took);
            times << u"“%1” %2"_s.arg(texts[i]).arg(took, 0, 'f', 1);
        }
        qInfo("%s, round %d, ms: %s", what, round, qPrintable(times.join(u", "_s)));
    }
    return best;
}

// R-TYPE-008 TC-1
void CommandSearchTest::itIsFast() {
    App app;
    // The member sees the window, and the search, before typing; their first showing is not a key's.
    QVERIFY(QTest::qWaitForWindowExposed(&app.window));
    app.open();
    QVERIFY(QTest::qWaitForWindowExposed(app.popup()));
    const QStringList texts{u"e"_s, u"fil"_s, u"a s"_s, u"qqq"_s};
    const auto best = bestTimes(app, texts, "search");
    for (qsizetype i = 0; i < texts.size(); ++i)
        QVERIFY2(best[i] < 100, qPrintable(u"“%1” took %2 ms at best"_s.arg(texts[i]).arg(best[i])));

    // A search that really takes longer is noticed.
    connect(app.field(), &QLineEdit::textChanged, app.field(), [](const QString &text) {
        if (!text.isEmpty())
            QThread::msleep(110);
    });
    for (const auto slow : bestTimes(app, {u"fil"_s}, "a search made slow on purpose"))
        QVERIFY2(slow >= 100, qPrintable(QString::number(slow)));
}

// R-TYPE-008 TC-1
void CommandSearchTest::theProjectStaysAsItIs() {
    App app;
    app.build({u"joinery"_s});
    app.open(u"joinery"_s);
    app.press(Qt::Key_Return);
    QCOMPARE(app.started, QStringList{u"joinery"_s});
    QCOMPARE(app.tools().active(), u"joinery"_s);
    QCOMPARE(app.project.type(), u"print3d"_s);
    QVERIFY(app.project.toolSets().isEmpty());
    QVERIFY(!app.project.undoStep());
}

// R-TYPE-008 TC-2
void CommandSearchTest::aToolFromAnotherWorkspace() {
    App app;
    QVERIFY(addBlock(app.project, 1));
    app.build({u"edges"_s});
    QVERIFY(QTest::qWaitForWindowActive(&app.window));
    auto &frame = app.window.frame();
    frame.setWorkspace(WorkspaceFrame::Drawing);
    QTest::keyClick(&app.window, Qt::Key_K, Qt::ControlModifier);
    QVERIFY(app.popup()->isVisible());
    QCOMPARE(QApplication::focusWidget(), app.field());
    QTest::keyClicks(app.field(), u"fillet"_s);
    QVERIFY2(app.current().contains(u", F"_s) && app.current().contains(u"Model"_s), qPrintable(app.current()));
    QVERIFY(app.current().endsWith(u"Select an edge first"_s));
    app.press(Qt::Key_Return);
    QVERIFY(!app.popup()->isVisible());
    QCOMPARE(frame.workspace(), WorkspaceFrame::Model);
    QCOMPARE(app.tools().active(), u"edges"_s);
    const auto hint = app.find<QLabel>(u"hint"_s)->text();
    QVERIFY2(hint.startsWith(u"Select an edge first"_s), qPrintable(hint));

    // In the Model workspace its name is no news.
    app.open(u"fillet"_s);
    QVERIFY(!app.current().contains(u"Model"_s));
}

// R-TYPE-008 TC-3
void CommandSearchTest::theLastFive() {
    App app;
    const QStringList used{u"sketch"_s, u"extrude"_s, u"edges"_s, u"shell"_s, u"hole"_s, u"pattern"_s};
    app.build(used);
    app.open();
    QCOMPARE(app.rows(), QStringList()); // none yet
    for (const auto &tool : used)
        app.tools().start(tool);
    app.open();
    QCOMPARE(app.rows(), QStringList({u"Recent"_s, u"Pattern"_s, u"Hole"_s, u"Shell"_s, u"Fillet and chamfer"_s, u"Extrude"_s}));
    app.press(Qt::Key_Down);
    app.press(Qt::Key_Return);
    QCOMPARE(app.started.last(), u"hole"_s);
    app.open();
    QCOMPARE(app.rows().mid(0, 3), QStringList({u"Recent"_s, u"Hole"_s, u"Pattern"_s}));
}

// R-TYPE-008 TC-3
void CommandSearchTest::nothingFound() {
    App app;
    app.open(u"qqq"_s);
    QCOMPARE(app.rows(), QStringList({u"Nothing matches “qqq”"_s, u"Browse all tools"_s}));
    app.press(Qt::Key_Return);
    QVERIFY(app.popup()->isVisible());
    QVERIFY(app.field()->text().isEmpty());
    qsizetype expected = 0;
    for (const auto &craft : app.tools().groups())
        expected += craft.tools.size() + 1;
    QCOMPARE(app.rows().size(), expected);
    QVERIFY(app.rows().contains(u"Woodworking"_s));
}

void CommandSearchTest::aToolThatIsNotBuilt() {
    App app;
    app.open(u"toolpaths"_s);
    QVERIFY2(app.current().endsWith(u"Comes in a later version"_s), qPrintable(app.current()));
    app.press(Qt::Key_Return);
    QVERIFY(app.popup()->isVisible());
    QCOMPARE(app.tools().active(), QString());
}

void CommandSearchTest::shelvesAndSettings() {
    App app;
    app.open(u"printer pro"_s);
    QCOMPARE(app.rows(), QStringList({u"Library"_s, u"Printer profiles"_s}));
    for (const auto &setting : SettingsDialog::searchEntries()) {
        app.open(setting.name);
        QCOMPARE(app.list()->currentItem()->text(), setting.name);
        QVERIFY(app.current().contains(setting.place));
        if (!setting.reason.isEmpty()) { // one that cannot be changed yet says so, and opens nothing
            QVERIFY2(app.current().endsWith(setting.reason), qPrintable(app.current()));
            app.press(Qt::Key_Return);
            QVERIFY(app.popup()->isVisible());
            continue;
        }
        bool found = false;
        QTimer::singleShot(0, &app.window, [&] {
            auto *dialog = qobject_cast<SettingsDialog *>(QApplication::activeModalWidget());
            QVERIFY(dialog);
            const auto closing = qScopeGuard([dialog] { dialog->close(); }); // also after a failure, or the test waits forever
            const auto *control = dialog->findChild<QWidget *>(setting.id);
            QVERIFY(control);
            QVERIFY(control->isVisible());
            QCOMPARE(dialog->focusWidget(), control);
            found = true;
        });
        app.press(Qt::Key_Return);
        QVERIFY2(found, qPrintable(setting.name));
        QVERIFY(!app.popup()->isVisible());
    }
}

// R-TYPE-008.C1
void CommandSearchTest::everyWorkspaceHasIt() {
    App app;
    QVERIFY(QTest::qWaitForWindowActive(&app.window));
    auto *shown = app.find<QLineEdit>(u"SCR-SHELL-02.E3"_s);
    for (const auto workspace : {WorkspaceFrame::Model, WorkspaceFrame::Assembly, WorkspaceFrame::Drawing, WorkspaceFrame::Print}) {
        app.window.frame().setWorkspace(workspace);
        QVERIFY(shown->isVisible());
        QVERIFY(shown->placeholderText().endsWith(CTRL_K));
        QTest::mouseClick(shown, Qt::LeftButton);
        QVERIFY(app.popup()->isVisible());
        app.press(Qt::Key_Escape);
        QVERIFY(!app.popup()->isVisible());
        QTest::keyClick(&app.window, Qt::Key_K, Qt::ControlModifier);
        QVERIFY(app.popup()->isVisible());
        app.popup()->close();
        QCOMPARE(app.window.frame().workspace(), workspace);
    }
}

void CommandSearchTest::theKeysOfTheList() {
    App app;
    app.open(u"fil"_s);
    const auto isHeading = [&](int row) { return !(app.list()->item(row)->flags() & Qt::ItemIsSelectable); };
    int rows = 0;
    for (int i = 0; i < app.list()->count(); ++i)
        rows += isHeading(i) ? 0 : 1;
    QVERIFY(rows > 2);
    for (int i = 0; i < rows + 3; ++i) {
        QVERIFY(!isHeading(app.list()->currentRow()));
        QVERIFY(app.field()->accessibleDescription().endsWith(app.current())); // what a screen reader says
        app.press(Qt::Key_Down);
    }
    QCOMPARE(app.list()->currentRow(), app.list()->count() - 1);
    app.press(Qt::Key_PageUp);
    app.press(Qt::Key_PageUp);
    QCOMPARE(app.list()->currentRow(), 1);
    app.press(Qt::Key_Up);
    QCOMPARE(app.list()->currentRow(), 1);
}

void CommandSearchTest::theFocusComesBack() {
    App app;
    QVERIFY(QTest::qWaitForWindowActive(&app.window));
    auto *view = &app.window.frame().viewport();
    view->setFocus();
    QCOMPARE(QApplication::focusWidget(), static_cast<QWidget *>(view));
    app.open(u"hole"_s);
    QCOMPARE(QApplication::focusWidget(), static_cast<QWidget *>(app.field()));
    app.press(Qt::Key_Escape);
    QTRY_COMPARE(QApplication::focusWidget(), static_cast<QWidget *>(view));
    app.open(); // the old text is gone
    QVERIFY(app.field()->text().isEmpty());
}

// A letter typed into the field of the window is the first one of the search, also when it is the key of a tool.
void CommandSearchTest::typingIntoTheWindowField() {
    App app;
    app.build({u"extrude"_s});
    QVERIFY(QTest::qWaitForWindowActive(&app.window));
    auto *shown = app.find<QLineEdit>(u"SCR-SHELL-02.E3"_s);
    for (const auto &[key, text] : {std::pair{Qt::Key_G, u"g"_s}, {Qt::Key_E, u"e"_s}}) {
        shown->setFocus(Qt::TabFocusReason);
        QTest::keyClick(shown, key);
        QVERIFY(app.popup()->isVisible());
        QCOMPARE(app.field()->text(), text);
        QTest::keyClicks(app.field(), u"g"_s); // and there neither
        QCOMPARE(app.field()->text(), text + u'g');
        QVERIFY(app.settings.isGuided());
        QVERIFY(app.started.isEmpty());
        app.press(Qt::Key_Escape);
    }
}

// R-TYPE-006 TC-2: the search and the toolbar say the same about a tool
void CommandSearchTest::namesAndKeysAsOnTheToolbar() {
    App app;
    app.build({u"extrude"_s, u"hole"_s, u"edges"_s});
    QVERIFY(addBlock(app.project, 1));
    int seen = 0;
    const auto check = [&] {
        for (const auto *button : app.find<ToolStrip>(u"SCR-SHELL-05.E2"_s)->findChildren<QToolButton *>()) {
            const auto *action = button->defaultAction();
            if (!action || button->objectName() == u"moreTools"_s)
                continue;
            for (const auto &id : app.tools().tools({})) {
                if (app.tools().action(id) != action)
                    continue;
                app.open(app.tools().name(id));
                QCOMPARE(app.list()->currentItem()->text(), app.tools().name(id));
                const auto key = action->shortcut().toString(QKeySequence::NativeText);
                QVERIFY(key.isEmpty() || app.current().contains(u", "_s + key));
                app.press(Qt::Key_Escape);
                ++seen;
            }
        }
    };
    check();
    QVERIFY(seen > 5);
    QVERIFY(app.tools().action(u"edges"_s)->shortcut() == QKeySequence(Qt::Key_F));
}

// Linux has wider letters, people may choose larger ones, and a window may be small.
void CommandSearchTest::itFitsIntoTheWindow() {
    const auto usual = QApplication::font();
    const auto back = qScopeGuard([&] { QApplication::setFont(usual); });
    for (const int larger : {0, 3, 8}) {
        auto font = usual;
        font.setPointSizeF(usual.pointSizeF() + larger);
        QApplication::setFont(font);
        App app;
        for (const QSize size : {QSize(1920, 1000), QSize(1280, 720), QSize(960, 600)}) {
            app.window.resize(size);
            QApplication::processEvents();
            for (const auto &text : {u""_s, u"e"_s, u"fillet"_s, u"qqq"_s}) {
                app.open(text);
                const QRect window(app.window.mapToGlobal(QPoint(0, 0)), app.window.size());
                const auto place = u"%1 pt larger, %2 px, \"%3\""_s.arg(larger).arg(app.window.width()).arg(text);
                QVERIFY2(window.contains(app.popup()->geometry()), qPrintable(place));
                QVERIFY2(app.popup()->height() > 30, qPrintable(place));
                for (int i = 0; i < app.list()->count(); ++i)
                    QVERIFY2(app.list()->sizeHintForRow(i) >= QFontMetrics(font).height(), qPrintable(place));
                app.press(Qt::Key_Escape);
            }
        }
    }
}

QTEST_MAIN(CommandSearchTest)
#include "command_search_test.moc"
