// The Import dialog, reading in a process of its own, dropped files, and references in the tree: R-XCH-006 TC-1, TC-3 and R-XCH-008
// TC-1 as far as the window has a part in them, DLG-EXPORT-04 and DLG-EXPORT-05.
#include "dialogs.h"
#include "import_dialog.h"
#include "import_mode.h"
#include "imported.h"
#include "imported_bodies.h"
#include "length_field.h"
#include "model_tree.h"
#include "move_reference_dialog.h"
#include "settings.h"
#include "start_window.h"
#include "viewport.h"
#include "waiting.h"

#include "../core/kicad/kicad_board.h"
#include "../core/mesh_text.h"
#include "../core/step_text.h"

#include <QAction>
#include <QComboBox>
#include <QDir>
#include <QDropEvent>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMenu>
#include <QMimeData>
#include <QPushButton>
#include <QRadioButton>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTimer>
#include <QTreeWidget>
#include <QUrl>
#include <QtTest>

#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace {

using Qt::StringLiterals::operator""_s;

const QString APP = QStringLiteral(HACKCAD_APP);

// As the app does it: another process of the app reads the file.
ImportRead readByApp(const QString &path, const ImportProgress &progress) { return readImport(path, APP, progress); }

QByteArray block(double width, double depth, double height) {
    using kernel::Line;
    const auto shape = kernel::extrude({.outer = {Line{{0, 0}, {width, 0}}, Line{{width, 0}, {width, depth}}, Line{{width, depth}, {0, depth}},
                                                  Line{{0, depth}, {0, 0}}},
                                        .holes = {},
                                        .plane = {}},
                                       {0, 0, 1}, height);
    return QByteArray::fromStdString(step_text::written({step_text::alone(step_text::made(shape))}));
}

// A new project in a window, and a folder with files.
struct Bench {
    QTemporaryDir folder;
    Project project;
    Settings settings{QDir(folder.path()).filePath(u"settings.json"_s)};
    std::unique_ptr<StartWindow> window;

    Bench() {
        settings.setProfileFolder(QDir(folder.path()).filePath(u"profile"_s));
        project.create(u"print3d"_s);
        window = std::make_unique<StartWindow>(project, settings);
        window->resize(1280, 800);
        window->show();
    }
    QString put(const QString &name, const QByteArray &bytes) const {
        const auto path = QDir(folder.path()).filePath(name);
        if (!putFile(path, bytes))
            qWarning("A file of the test was not written");
        return path;
    }
    ImportMode &mode() const { return *window->findChild<ImportMode *>(); }
    ModelTree &tree() const { return *window->findChild<ModelTree *>(); }
    int steps() const {
        int count = 0;
        for (const auto &part : project.parts())
            count += int(part.features.size());
        return count;
    }
};

QString textOf(const QWidget &dialog, const QString &label) {
    const auto *found = dialog.findChild<QLabel *>(label);
    return found && found->isVisibleTo(&dialog) ? found->text() : QString();
}
void typeInto(LengthField &field, const QString &text) {
    field.setFocus();
    field.selectAll();
    QTest::keyClicks(&field, text);
}
QPushButton &importButton(const QWidget &dialog) { return *dialog.findChild<QPushButton *>(u"DLG-EXPORT-04.E5"_s); }
bool isRead(const ImportDialog &dialog) {
    return QTest::qWaitFor([&] { return importButton(dialog).isEnabled() || !textOf(dialog, u"importProblem"_s).isEmpty(); }, 30000);
}

} // namespace

class ImportDialogTest : public QObject {
    Q_OBJECT
  private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }
    void aStepFileAsPart();
    void anAssembly();
    void aMeshAsksForItsUnits();
    void aFileThatSaysItsUnits();
    void damagedFiles_data();
    void damagedFiles();
    void someFacesFail();
    void theReaderFails();
    void aBoardIsReadToo();
    void cancelEndsTheReading();
    void aMeshMadeAndLargeNumbers();
    void menuSearchAndDrop();
    void aReferenceInTheTree();
};

// E1, E2, E5, S5 and I2: one part, its size in the units of the project, and one step to undo.
void ImportDialogTest::aStepFileAsPart() {
    Bench on;
    const auto path = on.put(u"bracket ä.step"_s, block(80, 40, 12));
    ImportDialog dialog(on.project, path, readByApp);
    dialog.show();
    QVERIFY(isRead(dialog));
    QCOMPARE(textOf(dialog, u"whatToImport"_s), u"bracket ä.step · 1 part"_s);
    QCOMPARE(textOf(dialog, u"importSize"_s), u"80 × 40 × 12 mm"_s);
    QVERIFY(dialog.findChild<QRadioButton *>(u"asPart"_s)->isChecked());
    QVERIFY(!dialog.findChild<QComboBox *>(u"fileUnits"_s)->isVisible());
    QVERIFY(textOf(dialog, u"oddSize"_s).isEmpty());
    QCOMPARE(on.steps(), 0);
    importButton(dialog).click();
    QCOMPARE(dialog.result(), int(QDialog::Accepted));
    QCOMPARE(on.steps(), 1);
    QCOMPARE(on.project.parts().size(), 1);
    QVERIFY(on.project.waitForRebuild());
    QCOMPARE(on.mode().bodies().all().size(), 1);
    QVERIFY(!on.mode().bodies().all().begin()->isReference);
    on.project.undo();
    QCOMPARE(on.project.parts().size(), 0);
    QVERIFY(on.mode().bodies().all().isEmpty());
}

// E1 and S5: a plate and four times the same screw.
void ImportDialogTest::anAssembly() {
    Bench on;
    const auto screw = step_text::cylinder(1.5, 8);
    std::vector<kernel::StepOut> bodies{step_text::alone(step_text::cylinder(30, 3))};
    bodies.front().part = "Plate";
    for (int i = 0; i < 4; ++i) {
        const auto at = kernel::shifted({10.0 * i, 0, 3});
        bodies.push_back({.part = "M3 & screw", .name = "Screw", .colour = {}, .shape = step_text::moved(screw, at), .source = "screw", .at = at});
    }
    ImportDialog dialog(on.project, on.put(u"lid.step"_s, QByteArray::fromStdString(step_text::written(bodies))), readByApp);
    dialog.show();
    QVERIFY(isRead(dialog));
    QCOMPARE(textOf(dialog, u"whatToImport"_s), u"lid.step · 2 parts, 5 bodies"_s);
    importButton(dialog).click();
    QVERIFY(on.project.waitForRebuild());
    QCOMPARE(on.mode().bodies().all().size(), 5);
    on.project.undo();
    QCOMPARE(on.steps(), 0);
}

// E3, S4 and A1: the size changes with the unit, and what is tiny is asked about.
void ImportDialogTest::aMeshAsksForItsUnits() {
    Bench on;
    ImportDialog dialog(on.project, on.put(u"dice.stl"_s, cubeStl(0.5)), readByApp);
    dialog.show();
    QVERIFY(isRead(dialog));
    QCOMPARE(textOf(dialog, u"whatToImport"_s), u"dice.stl · 1 mesh"_s);
    QCOMPARE(textOf(dialog, u"importSize"_s), u"0.5 × 0.5 × 0.5 mm"_s);
    QCOMPARE(textOf(dialog, u"oddSize"_s), u"That's very small. Are the units right?"_s);
    QVERIFY(!dialog.findChild<QRadioButton *>(u"asPart"_s)->isEnabled());
    QVERIFY(dialog.findChild<QRadioButton *>(u"asReference"_s)->isChecked());
    QCOMPARE(textOf(dialog, u"noFaces"_s), u"A mesh has no exact faces to change"_s);
    auto &units = *dialog.findChild<QComboBox *>(u"fileUnits"_s);
    QVERIFY(units.isVisible());
    QCOMPARE(units.currentText(), u"Millimetres"_s);
    units.setCurrentIndex(1);
    QCOMPARE(textOf(dialog, u"importSize"_s), u"12.7 × 12.7 × 12.7 mm"_s);
    QVERIFY(textOf(dialog, u"oddSize"_s).isEmpty());
    importButton(dialog).click();
    QVERIFY(on.project.waitForRebuild());
    const auto &bodies = on.mode().bodies().all();
    QCOMPARE(bodies.size(), 1);
    QVERIFY(bodies.begin()->isReference && bodies.begin()->isMesh);
    const auto mesh = on.project.mesh(bodies.begin()->id);
    QVERIFY(mesh);
    const render::Body body(*mesh);
    QVERIFY(std::abs(body.bounds.high.x - 12.7) < 1e-4);
}

// A 3MF file in inches asks nothing.
void ImportDialogTest::aFileThatSaysItsUnits() {
    Bench on;
    ImportDialog dialog(on.project, on.put(u"dice.3mf"_s, QByteArray::fromStdString(mesh_text::cube_3mf(R"( unit="inch")", 1))), readByApp);
    dialog.show();
    QVERIFY(isRead(dialog));
    QVERIFY(!dialog.findChild<QComboBox *>(u"fileUnits"_s)->isVisible());
    QCOMPARE(textOf(dialog, u"importSize"_s), u"25.4 × 25.4 × 25.4 mm"_s);
}

void ImportDialogTest::damagedFiles_data() {
    QTest::addColumn<QString>("name");
    QTest::addColumn<QByteArray>("bytes");
    const auto step = block(10, 10, 10);
    QTest::newRow("empty") << u"a.step"_s << QByteArray();
    QTest::newRow("cut off") << u"a.step"_s << step.left(step.size() / 2);
    QTest::newRow("a text") << u"a.stp"_s << QByteArray("Dear maker,\nthis is a letter.\n");
    QTest::newRow("an STL named STEP") << u"a.step"_s << cubeStl(5);
    QTest::newRow("a STEP named STL") << u"a.stl"_s << step;
    QTest::newRow("a STEP named 3MF") << u"a.3mf"_s << step;
    QTest::newRow("another kind") << u"a.dwg"_s << QByteArray("AC1032");
}

// S2 and R-XCH-006 TC-3: a reason, and nothing changes.
void ImportDialogTest::damagedFiles() {
    QFETCH(const QString, name);
    QFETCH(const QByteArray, bytes);
    Bench on;
    ImportDialog dialog(on.project, on.put(name, bytes), readByApp);
    dialog.show();
    QVERIFY(isRead(dialog));
    const auto said = textOf(dialog, u"importProblem"_s);
    QVERIFY2(said.startsWith(u"Can't read %1: "_s.arg(name)) && said.size() > name.size() + 20, qPrintable(said));
    QVERIFY(!importButton(dialog).isEnabled());
    dialog.accept(); // as Enter would
    QVERIFY(dialog.isVisible());
    QCOMPARE(on.steps(), 0);
}

// S3: how many faces could not be read, before anything is added.
void ImportDialogTest::someFacesFail() {
    Bench on;
    const auto bytes = QByteArray::fromStdString(step_text::with_unknown_surface(block(10, 10, 10).toStdString()));
    ImportDialog dialog(on.project, on.put(u"old.step"_s, bytes), readByApp);
    dialog.show();
    QVERIFY(isRead(dialog));
    QCOMPARE(textOf(dialog, u"facesFailed"_s), u"1 of 6 faces couldn't be read"_s);
    QCOMPARE(importButton(dialog).text(), u"Import anyway"_s);
    QCOMPARE(textOf(dialog, u"notClosed"_s), u"1 body is not closed and comes in as a surface"_s);
    importButton(dialog).click();
    QCOMPARE(on.steps(), 1);
}

// The process that reads ends without an answer, or cannot start: a reason, and the app goes on.
void ImportDialogTest::theReaderFails() {
    const QTemporaryDir folder;
    const auto path = folder.filePath(u"a.stl"_s);
    QVERIFY(putFile(path, cubeStl(5)));
    const auto none = readImport(path, folder.filePath(u"no such program"_s), {});
    QVERIFY(!none.import && !none.problem.isEmpty());
    // This test itself does not know the argument, and ends with a fault.
    const auto wrong = readImport(path, QCoreApplication::applicationFilePath(), {});
    QVERIFY(!wrong.import);
    QCOMPARE(wrong.problem, u"Its text is damaged."_s);
    const auto right = readImport(path, APP, {});
    QVERIFY2(right.import, qPrintable(right.problem));
    QCOMPARE(right.report.triangles, 12);
    QCOMPARE(right.report.file, u"a.stl"_s);
}

// A board from KiCad goes the same way, as it is foreign too (A-XCH-1.K6, R-ELEC-020).
void ImportDialogTest::aBoardIsReadToo() {
    const QTemporaryDir folder;
    const auto path = folder.filePath(u"arcade.kicad_pcb"_s);
    const auto text = kicad_board::pocket_arcade().text();
    QVERIFY(putFile(path, QByteArray::fromStdString(text)));
    const auto read = readBoard(path, APP, {});
    QVERIFY2(read.problem.isEmpty(), qPrintable(read.problem));
    QCOMPARE(read.file[u"board"][u"file"].toString(), u"arcade.kicad_pcb"_s);
    QVERIFY(putFile(path, QByteArray::fromStdString(text.substr(0, text.size() / 2))));
    const auto half = readBoard(path, APP, {});
    QVERIFY(half.file.isEmpty());
    QVERIFY2(half.problem.startsWith(u"Line "_s), qPrintable(half.problem));
    const auto wrong = readBoard(path, QCoreApplication::applicationFilePath(), {}); // it does not know the argument
    QVERIFY(wrong.file.isEmpty() && !wrong.problem.isEmpty());
    const auto stopped = readBoard(path, APP, [](double) { return true; });
    QVERIFY(stopped.file.isEmpty() && stopped.problem.isEmpty());
}

// S1 and R-XCH-006 TC-3 step 4: Cancel in a large file takes 2 s at most, and nothing changes.
void ImportDialogTest::cancelEndsTheReading() {
    Bench on;
    std::string lines;
    lines.reserve(60'000'000);
    for (int i = 0; i < 1'200'000; ++i)
        lines += "#" + std::to_string(1'000'000 + i) + "=CARTESIAN_POINT('',(1.,2.," + std::to_string(i) + ".));\n";
    const auto text = step_text::added(block(10, 10, 10).toStdString(), lines);
    ImportDialog dialog(on.project, on.put(u"huge.step"_s, QByteArray::fromStdString(text)), readByApp);
    dialog.show();
    QTest::qWait(1000);
    QVERIFY(!importButton(dialog).isEnabled());
    QVERIFY(dialog.findChild<QWidget *>(u"importProgress"_s)->isVisible());
    QElapsedTimer clock;
    clock.start();
    dialog.findChild<QPushButton *>(u"cancelImport"_s)->click();
    QVERIFY(!dialog.isVisible());
    QVERIFY(clock.elapsed() < 2000);
    QCOMPARE(on.steps(), 0);
    clock.restart(); // the thread ends too, and with it the other process
    ImportRead stopped = readImport(QDir(on.folder.path()).filePath(u"huge.step"_s), APP, [&](double) { return clock.elapsed() > 500; });
    QVERIFY(clock.elapsed() < 2500);
    QVERIFY(!stopped.import && stopped.problem.isEmpty());
}

// S4 on the other side, in a project in inches.
void ImportDialogTest::aMeshMadeAndLargeNumbers() {
    Bench on;
    QVERIFY(runCommand(on.project, "set_units", R"({"units":"in_decimals"})"));
    ImportDialog dialog(on.project, on.put(u"house.stl"_s, cubeStl(12700)), readByApp);
    dialog.show();
    QVERIFY(isRead(dialog));
    QCOMPARE(textOf(dialog, u"importSize"_s), u"500.000 × 500.000 × 500.000 in"_s);
    QCOMPARE(textOf(dialog, u"oddSize"_s), u"That's very large. Are the units right?"_s);
}

// I1: File > Import, the search, and files dropped on the view, one after the other; what HackCAD cannot read is not taken.
void ImportDialogTest::menuSearchAndDrop() {
    Bench on;
    const auto one = on.put(u"one.stl"_s, cubeStl(10)), two = on.put(u"Two.STEP"_s, block(5, 5, 5)), text = on.put(u"notes.txt"_s, "Hello");
    on.mode().setWork([one] { return one; }, readByApp);
    const auto take = [](ImportDialog &dialog) {
        QVERIFY(isRead(dialog));
        importButton(dialog).click();
    };
    QVERIFY(dialogCame<ImportDialog>([&] { on.window->findChild<QAction *>(u"fileImport"_s)->trigger(); }, take));
    QCOMPARE(on.steps(), 1);
    QVERIFY(!on.mode().searchEntries().isEmpty());
    QVERIFY(dialogCame<ImportDialog>([&] { on.mode().useEntry(on.mode().searchEntries().first().id); }, [](ImportDialog &dialog) { dialog.reject(); }));
    QCOMPARE(on.steps(), 1);

    auto &view = on.window->viewport();
    QVERIFY(view.acceptDrops());
    const auto dropped = [&view](const QList<QUrl> &urls) {
        QMimeData data;
        data.setUrls(urls);
        QDragEnterEvent enter(QPointF(50, 50), Qt::CopyAction | Qt::MoveAction, &data, Qt::LeftButton, {});
        QApplication::sendEvent(&view, &enter);
        if (!enter.isAccepted())
            return false;
        QDropEvent drop(QPointF(50, 50), Qt::CopyAction | Qt::MoveAction, &data, Qt::LeftButton, {});
        QApplication::sendEvent(&view, &drop);
        return drop.isAccepted() && drop.dropAction() == Qt::CopyAction;
    };
    QVERIFY(!dropped({QUrl::fromLocalFile(text)}));
    QVERIFY(!dropped({QUrl(u"https://example.org/one.stl"_s)}));
    QVERIFY(dropped({QUrl::fromLocalFile(one), QUrl::fromLocalFile(text), QUrl::fromLocalFile(two)}));
    for (int i = 0; i < 2; ++i) {
        const auto open = [] { return qobject_cast<ImportDialog *>(QApplication::activeModalWidget()); };
        QTimer::singleShot(20, on.window.get(), [&] {
            if (auto *dialog = open())
                take(*dialog);
        });
        QTRY_COMPARE_WITH_TIMEOUT(on.steps(), 2 + i, 30000);
        QTRY_VERIFY(!open() || i == 0);
    }
}

// S5 and R-XCH-008 C4, C5: the padlock, Move… and Hide of a reference, and that it cannot be changed.
void ImportDialogTest::aReferenceInTheTree() {
    Bench on;
    QVERIFY(bringIn(on.project, on.put(u"<b>dice.stl"_s, cubeStl(10)), true));
    QVERIFY(on.project.waitForRebuild());
    const auto id = on.mode().bodies().all().begin()->id;
    auto &tree = *on.tree().findChild<QTreeWidget *>(u"parts"_s);
    const auto row = [&tree] { return tree.topLevelItem(0)->child(0); };
    QVERIFY(!row()->icon(0).isNull());
    QCOMPARE(row()->data(0, Qt::AccessibleDescriptionRole).toString(), u"Reference from <b>dice.stl: it can be moved and hidden, not changed"_s);

    QVERIFY(windowHasKeys(*on.window));
    // Esc and an unchanged place make no step; 10 mm to the right is one.
    const auto openMove = [&] { emit on.tree().moveWanted(id); };
    QVERIFY(dialogCame<MoveReferenceDialog>(openMove, [](MoveReferenceDialog &dialog) { dialog.accept(); }));
    QVERIFY(dialogCame<MoveReferenceDialog>(openMove, [](MoveReferenceDialog &dialog) {
        typeInto(*dialog.findChild<LengthField *>(u"moveX"_s), u"abc"_s);
        dialog.accept();
        QVERIFY(dialog.isVisible());
        QVERIFY(!textOf(dialog, u"moveProblem"_s).isEmpty());
        dialog.reject();
    }));
    QCOMPARE(on.mode().bodies().find(id)->at[9], 0.0);
    QVERIFY(dialogCame<MoveReferenceDialog>(openMove, [](MoveReferenceDialog &dialog) {
        typeInto(*dialog.findChild<LengthField *>(u"moveX"_s), u"10"_s);
        dialog.accept();
    }));
    QCOMPARE(on.mode().bodies().find(id)->at[9], 10.0);
    QVERIFY(on.project.waitForRebuild());
    QCOMPARE(render::Body(*on.project.mesh(id)).bounds.low.x, 10.0);

    const auto shown = [&] { return on.window->viewport().scene().bodies().contains(id.toStdString()); };
    QTRY_VERIFY(shown());
    emit on.tree().hideWanted(id, true);
    QVERIFY(!shown());
    QCOMPARE(row()->data(0, Qt::AccessibleDescriptionRole).toString(), u"Hidden reference from <b>dice.stl"_s);
    emit on.tree().hideWanted(id, false);
    QVERIFY(shown());
}

QTEST_MAIN(ImportDialogTest)
#include "import_dialog_test.moc"
