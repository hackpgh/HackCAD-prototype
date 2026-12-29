// The hint bar (SCR-HELP-01, R-APP-016): a hint for every tool and every workspace, which moves on as the work does.
#include "model.h"
#include "sketch_mode.h"
#include "value_field.h"
#include "viewport_fixture.h"
#include "waiting.h"
#include "workspace_frame.h"

#include <QAction>
#include <QElapsedTimer>
#include <QLabel>
#include <QLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>

#include <limits>

using namespace Qt::StringLiterals;

class HintsTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void everyToolAndWorkspaceHasOne();
    void theHintMovesOn();
    void emptyPanelsReasonsAndChoices();
};

VIEWPORT_INIT_TEST_CASE(HintsTest)

namespace {

QString hintOf(const StartWindow &window) { return window.findChild<QLabel *>(u"hint"_s)->text(); }

// One sentence of at most 90 characters: the parts after " · " are no sentences of their own.
QString wrongWith(const QString &hint) {
    static const QRegularExpression sentences(u"[.!?] +\\p{Lu}"_s);
    if (hint.isEmpty())
        return u"no hint"_s;
    if (hint.size() > 90)
        return u"%1 characters"_s.arg(hint.size());
    if (hint.contains(sentences))
        return u"more than one sentence"_s;
    return {};
}

const QList<WorkspaceFrame::Workspace> WORKSPACES{WorkspaceFrame::Model, WorkspaceFrame::Assembly, WorkspaceFrame::Drawing,
                                                 WorkspaceFrame::Cam, WorkspaceFrame::Print};

// A tool for the test: it recommends a size and asks a question with three answers in the hint bar.
class Asking : public QObject, public WorkspaceMode {
public:
    Asking(StartWindow &window, Project &project) {
        auto *properties = window.findChild<QLabel *>(u"propertiesText"_s)->parentWidget();
        field = new ValueField(project, u"length"_s, properties);
        properties->layout()->addWidget(field);
        field->recommend(u"3 mm"_s, u"fits the M3 screw"_s);
        join(window.frame().modes());
    }
    std::optional<QString> hint() const override { return u"Use the size of the hole?"_s; }
    QStringList choices() const override { return {u"Yes"_s, u"No"_s, u"Always"_s}; }
    void choose(int choice) override { chosen << choice; }

    ValueField *field;
    QList<int> chosen;
};

} // namespace

// R-APP-016 TC-1
void HintsTest::everyToolAndWorkspaceHasOne() {
    Opened on;
    QVERIFY(QTest::qWaitForWindowActive(&on.window));
    QStringList wrong;
    auto &tools = on.window.tools();
    for (const auto &group : tools.groups())
        for (const auto &id : group.tools) {
            if (!tools.isBuilt(id))
                continue;
            on.window.selection().clear();
            tools.start(id);
            QApplication::processEvents();
            const auto hint = hintOf(on.window);
            auto problem = wrongWith(hint);
            const auto key = tools.action(id)->shortcut().toString(QKeySequence::NativeText);
            if (problem.isEmpty() && !key.isEmpty() && !hint.contains(key))
                problem = u"without its key "_s + key;
            if (!problem.isEmpty())
                wrong << u"%1: %2 (\"%3\")"_s.arg(id, problem, hint);
            tools.endActive();
            QApplication::processEvents();
        }
    Opened empty("");
    for (auto *opened : {&on, &empty})
        for (const auto workspace : WORKSPACES) {
            opened->window.frame().setWorkspace(workspace);
            QApplication::processEvents();
            const auto hint = hintOf(opened->window);
            if (const auto problem = wrongWith(hint); !problem.isEmpty())
                wrong << u"workspace %1: %2 (\"%3\")"_s.arg(int(workspace)).arg(problem, hint);
        }
    QVERIFY2(wrong.isEmpty(), qPrintable(wrong.join(u'\n')));
}

// R-APP-016 TC-2: S asks for a plane or a face; a click on the Top plane names the first drawing action at once; Extrude without
// a selection asks for a profile in the hint bar, and no dialog opens.
void HintsTest::theHintMovesOn() {
    Opened on("");
    QVERIFY(QTest::qWaitForWindowActive(&on.window));
    on.window.selection().clear();
    QVERIFY2(hintOf(on.window).contains(u"plane"_s), qPrintable(hintOf(on.window)));
    QString hint;
    qint64 took = std::numeric_limits<qint64>::max();
    for (int run = 0; run < 5 && took > 100; ++run) { // the best of some, for a busy computer only adds to it
        if (run > 0) {
            on.window.frame().sketchMode().finish();
            on.window.selection().clear();
            settleLayout();
        }
        QTest::keyClick(&on.view, Qt::Key_S);
        hint = hintOf(on.window);
        QVERIFY2(hint.contains(u"plane"_s) && hint.contains(u"face"_s), qPrintable(hint));
        auto *top = on.window.findChild<QPushButton *>(u"planeTop"_s);
        QVERIFY(top && top->isVisible());
        QElapsedTimer clock;
        clock.start();
        QTest::mouseClick(top, Qt::LeftButton);
        QTRY_VERIFY(hintOf(on.window) != hint);
        took = clock.elapsed();
    }
    QVERIFY2(took <= 100, qPrintable(QString::number(took)));
    hint = hintOf(on.window);
    QVERIFY2(hint.contains(u"line"_s) && hint.contains(u'L'), qPrintable(hint));
    on.window.frame().sketchMode().finish();
    on.window.selection().clear();
    on.window.tools().start(u"extrude"_s);
    QApplication::processEvents();
    hint = hintOf(on.window);
    QVERIFY2(hint.contains(u"region"_s) && hint.endsWith(u" · E"_s), qPrintable(hint));
    QVERIFY(!QApplication::activeModalWidget());
    QVERIFY(!QApplication::activePopupWidget());
}

// R-APP-016 TC-3: every empty panel says what it is for and what to do first; a recommended value has its reason under it; a
// tool puts three choices into the hint bar, and hears which one is clicked.
void HintsTest::emptyPanelsReasonsAndChoices() {
    {
    Opened on("");
    QVERIFY(QTest::qWaitForWindowActive(&on.window));
    static const QRegularExpression empty(u"^(No|Nothing)\\b"_s);
    QStringList wrong;
    for (const auto workspace : WORKSPACES) {
        on.window.frame().setWorkspace(workspace);
        QApplication::processEvents();
        for (const auto *label : on.window.findChildren<QLabel *>()) {
            const auto text = label->text();
            if (!text.contains(empty) || text.contains(u"match"_s)) // a search that found nothing answers the search
                continue;
            const auto action = text.section(u" · "_s, 1);
            if (action.split(u' ', Qt::SkipEmptyParts).size() < 2)
                wrong << label->objectName() + u": "_s + text;
        }
    }
    wrong.removeDuplicates();
    QVERIFY2(wrong.isEmpty(), qPrintable(u"without a first action:\n"_s + wrong.join(u'\n')));
    }

    Opened on; // a project with a part, where the properties panel shows
    QVERIFY(QTest::qWaitForWindowActive(&on.window));

    on.window.frame().setWorkspace(WorkspaceFrame::Model);
    Asking tool(on.window, on.project);
    QApplication::processEvents();
    const auto *reason = tool.field->findChild<QLabel *>(u"recommendedBecause"_s);
    QVERIFY(reason->isVisibleTo(tool.field)); // the panel itself may be folded away in a small window
    QCOMPARE(reason->text(), u"fits the M3 screw"_s);
    QCOMPARE(tool.field->line()->text(), u"3 mm"_s);
    QVERIFY(tool.field->layout()->indexOf(reason) > tool.field->layout()->indexOf(tool.field->line())); // under the value
    QCOMPARE(hintOf(on.window), u"Use the size of the hole?"_s);
    QStringList said;
    for (int i = 1; i <= 3; ++i) {
        auto *button = on.window.findChild<QPushButton *>(u"hintChoice%1"_s.arg(i));
        QVERIFY(button && button->isVisible());
        said << button->text();
    }
    QCOMPARE(said, (QStringList{u"Yes"_s, u"No"_s, u"Always"_s}));
    QTest::mouseClick(on.window.findChild<QPushButton *>(u"hintChoice3"_s), Qt::LeftButton);
    QCOMPARE(tool.chosen, QList<int>{2});
}

QTEST_MAIN(HintsTest)
#include "hints_test.moc"
