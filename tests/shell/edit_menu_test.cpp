// Undo and Redo in the Edit menu (R-APP-002 TC-3), checked without a display.
#include "project.h"
#include "start_window.h"
#include "workspace_frame.h"

#include <QAction>
#include <QtTest>

class EditMenuTest : public QObject {
    Q_OBJECT
private slots:
    void shortcutsAndMenuText();
    void saysWhatKindOfStep();
    void aRefusedCommandChangesNothing();
};

namespace {

// Runs a command with an ID of its own.
bool run(Project &project, const QByteArray &type, const QByteArray &args) {
    static int last = 0;
    return project.execute("{\"schema\":1,\"id\":\"" + QByteArray::number(++last) + "\",\"type\":\"" + type +
                           "\",\"args\":" + args + "}");
}

const QByteArray EXTRUDE = R"({"part":"part-1","width":40,"depth":20,"distance":10})";

} // namespace

void EditMenuTest::shortcutsAndMenuText() {
    Project project;
    Settings settings;
    StartWindow window(project, settings);
    const auto *undo = window.findChild<QAction *>(QStringLiteral("editUndo"));
    const auto *redo = window.findChild<QAction *>(QStringLiteral("editRedo"));
    QVERIFY(undo && redo);
    QCOMPARE(undo->text(), QStringLiteral("Undo"));
    QCOMPARE(redo->text(), QStringLiteral("Redo"));
    QVERIFY(!undo->isEnabled());
    QVERIFY(!redo->isEnabled());

    QVERIFY(run(project, "create_part", R"({"name":"Box"})"));
    QVERIFY(run(project, "add_extrude", EXTRUDE));
    QVERIFY(run(project, "add_extrude", EXTRUDE));
    window.show();
    QVERIFY(QTest::qWaitForWindowActive(&window));
    const auto press = [&](Qt::KeyboardModifiers keys) { QTest::keyClick(&window, Qt::Key_Z, keys); };

    QCOMPARE(undo->text(), QStringLiteral("Undo Extrude 2"));
    press(Qt::ControlModifier); // Cmd on macOS
    QCOMPARE(undo->text(), QStringLiteral("Undo Extrude 1"));
    QCOMPARE(redo->text(), QStringLiteral("Redo Extrude 2"));
    press(Qt::ControlModifier);
    QCOMPARE(redo->text(), QStringLiteral("Redo Extrude 1"));
    press(Qt::ControlModifier);
    QCOMPARE(undo->text(), QStringLiteral("Undo"));
    QVERIFY(!undo->isEnabled());
    press(Qt::ControlModifier); // nothing left
    QCOMPARE(redo->text(), QStringLiteral("Redo Create Box"));

    for (int i = 0; i < 3; ++i) {
        QVERIFY(redo->isEnabled());
        press(Qt::ControlModifier | Qt::ShiftModifier);
    }
    QCOMPARE(undo->text(), QStringLiteral("Undo Extrude 2"));
    QCOMPARE(redo->text(), QStringLiteral("Redo"));
    QVERIFY(!redo->isEnabled());

    window.frame().setWorkspace(WorkspaceFrame::Drawing); // the same steps in every workspace
    QCOMPARE(undo->text(), QStringLiteral("Undo Extrude 2"));
    press(Qt::ControlModifier);
    QCOMPARE(undo->text(), QStringLiteral("Undo Extrude 1"));
    QCOMPARE(window.frame().workspace(), WorkspaceFrame::Drawing);
    window.frame().setWorkspace(WorkspaceFrame::Model);
    QCOMPARE(redo->text(), QStringLiteral("Redo Extrude 2"));
    press(Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(undo->text(), QStringLiteral("Undo Extrude 2"));

    QVERIFY(run(project, "set_units", R"({"units":"in_fractions"})"));
    QCOMPARE(undo->text(), QStringLiteral("Undo Change Units"));
}

void EditMenuTest::saysWhatKindOfStep() {
    Project project;
    Settings settings;
    StartWindow window(project, settings);
    const auto *undo = window.findChild<QAction *>(QStringLiteral("editUndo"));
    QVERIFY(run(project, "create_part", R"({"name":"Top & bottom"})"));
    QCOMPARE(undo->text(), QStringLiteral("Undo Create Top && bottom"));
    QVERIFY(run(project, "add_extrude", EXTRUDE));
    QVERIFY(run(project, "edit_extrude", R"({"feature":"extrude-1","distance":12})"));
    QCOMPARE(undo->text(), QStringLiteral("Undo Edit Extrude 1"));
    QVERIFY(run(project, "rename_part", R"({"part":"part-1","name":"Base"})"));
    QCOMPARE(undo->text(), QStringLiteral("Undo Rename Base"));
    QVERIFY(run(project, "delete_part", R"({"part":"part-1"})"));
    QCOMPARE(undo->text(), QStringLiteral("Undo Delete Base"));
}

void EditMenuTest::aRefusedCommandChangesNothing() {
    Project project;
    QSignalSpy changes(&project, &Project::changed);
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("part-9")));
    QVERIFY(!run(project, "delete_part", R"({"part":"part-9"})"));
    QCOMPARE(changes.count(), 0);
    QVERIFY(!project.undoStep());
}

QTEST_MAIN(EditMenuTest)
#include "edit_menu_test.moc"
