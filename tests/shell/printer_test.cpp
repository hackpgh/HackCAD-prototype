// The printer of a 3D print project, its clearances and the bed check: R-PRT-001 TC-3, R-PRT-002 TC-4, R-PRT-003 TC-2.
#include "bed_line.h"
#include "dialogs.h"
#include "left_behind.h"
#include "printer_dialog.h"
#include "printer_profiles.h"
#include "settings.h"
#include "split_mode.h"
#include "start_window.h"
#include "theme.h"
#include "tool_register.h"
#include "workspace_tabs.h"

#include "renderer.h"

#include <QAbstractButton>
#include <QDate>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const QString MK4 = u"prusa-mk4"_s, P1S = u"bambu-p1s-ams"_s;

// A window with a new 3D print project, and a member whose profile folder is a folder of the test.
struct Window {
    QTemporaryDir folder;
    Project project;
    Settings settings{QDir(folder.path()).filePath(u"settings.json"_s)};
    std::unique_ptr<StartWindow> window;

    Window() {
        settings.setProfileFolder(QDir(folder.path()).filePath(u"profile"_s));
        settings.setShowsGrid(false);
        project.create(u"print3d"_s);
        window = std::make_unique<StartWindow>(project, settings);
        window->resize(1280, 800);
        window->show();
    }
    BedLine &bed() const { return *window->findChild<BedLine *>(); }
    QWidget *part(const QString &name) const { return window->findChild<QWidget *>(name); }
    // Lets the line follow what changed.
    void settle() const {
        QVERIFY(QTest::qWaitFor([this] { return !project.rebuild().isRunning; }, 15000));
        for (int i = 0; i < 5; ++i)
            QTest::qWait(20);
    }
};

const QLabel &labelIn(const QDialog &dialog, const QString &name) { return *dialog.findChild<QLabel *>(name); }

// A gap of a printer as the core reads it from these folders.
const PrinterProfiles::Gap *gapOf(const PrinterProfiles &profiles, const QString &printer, const QString &gap) {
    const auto *found = profiles.find(printer);
    return found ? found->gap(gap) : nullptr;
}

// The slip of a printer as it comes with HackCAD.
double shippedSlip(const QString &printer) {
    std::unique_ptr<hc_printers, void (*)(hc_printers *)> loaded(hc_load_printers(nullptr, nullptr), hc_free_printers);
    const auto json = QJsonDocument::fromJson(hc_printers_text(loaded.get())).object();
    for (const auto &value : json[u"printers"].toArray())
        if (value[u"id"].toString() == printer)
            return value[u"clearances"][u"slip"][u"value"].toDouble();
    return -1;
}

} // namespace

class PrinterTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }
    void chosenPrinterIsKept();
    void editingMakesACopy();
    void lineFollowsTheModel();
};

// R-PRT-001 TC-3: the cards read their bed and slots; the MK4 is chosen as one step of undo and kept in the file.
void PrinterTest::chosenPrinterIsKept() {
    Window at;
    QVERIFY(PrinterDialog::printerOf(at.project).isEmpty());
    QCOMPARE(at.bed().text(), u"Pick a printer to check the bed"_s);
    QVERIFY(at.part(u"SCR-SHELL-04.E5"_s)->isVisible());

    QString mk4, p1s;
    bool firstLine = false;
    inTheDialog<PrinterDialog>([&](PrinterDialog &dialog) {
        firstLine = dialog.findChild<QLabel *>(u"noPrinterYet"_s)->isVisible();
        mk4 = dialog.findChild<QAbstractButton *>(u"printer-"_s + MK4)->toolTip();
        p1s = dialog.findChild<QAbstractButton *>(u"printer-"_s + P1S)->toolTip();
        QTest::mouseClick(dialog.findChild<QAbstractButton *>(u"printer-"_s + MK4), Qt::LeftButton);
        QCOMPARE(labelIn(dialog, u"printerName"_s).text(), u"Prusa MK4"_s);
        QCOMPARE(labelIn(dialog, u"printerOwner"_s).text(), u"Comes with HackCAD"_s);
        pressInDialog(u"DLG-PRINT-01.E5"_s);
    });
    at.bed().choosePrinter();
    QVERIFY(firstLine);
    QCOMPARE(mk4, u"250 × 210 × 220 mm · 1 slot"_s);
    QCOMPARE(p1s, u"256 × 256 × 256 mm · 4 slots"_s);
    QCOMPARE(PrinterDialog::printerOf(at.project), MK4);
    at.settle();
    QCOMPARE(at.bed().text(), u"fits the Prusa MK4 (250 × 210)"_s);

    at.project.undo();
    QVERIFY(PrinterDialog::printerOf(at.project).isEmpty());
    at.project.redo();
    QCOMPARE(PrinterDialog::printerOf(at.project), MK4);

    const auto file = QDir(at.folder.path()).filePath(u"printer.hackcad"_s);
    QVERIFY2(at.project.save(file), qPrintable(at.project.problem()));
    at.project.close();
    QVERIFY(at.project.open(file));
    QCOMPARE(PrinterDialog::printerOf(at.project), MK4);
}

// R-PRT-002 TC-4: a gap out of range is refused; a changed one is kept as the member's own copy of that printer only.
void PrinterTest::editingMakesACopy() {
    Window at;
    QString refused, copyNote;
    bool saveRefused = false, copyNoteShown = false;
    inTheDialog<PrinterDialog>([&](PrinterDialog &dialog) {
        QTest::mouseClick(dialog.findChild<QAbstractButton *>(u"printer-"_s + MK4), Qt::LeftButton);
        auto *edit = dialog.findChild<QPushButton *>(u"DLG-PRINT-01.E4"_s);
        QCOMPARE(edit->text(), u"Edit clearances"_s);
        QTest::mouseClick(edit, Qt::LeftButton);
        QCOMPARE(edit->text(), u"Save to my printers"_s);
        copyNoteShown = dialog.findChild<QLabel *>(u"savedAsCopy"_s)->isVisible();
        copyNote = labelIn(dialog, u"savedAsCopy"_s).text();
        auto *slip = dialog.findChild<QLineEdit *>(u"gapField-slip"_s);
        QVERIFY(slip->isVisible());
        slip->selectAll();
        QTest::keyClicks(slip, u"2.5"_s);
        refused = labelIn(dialog, u"gapProblem"_s).text();
        saveRefused = !edit->isEnabled();
        slip->selectAll();
        QTest::keyClicks(slip, u"0.15"_s);
        QVERIFY(edit->isEnabled());
        QVERIFY(labelIn(dialog, u"gapProblem"_s).text().isEmpty());
        QTest::mouseClick(edit, Qt::LeftButton);
        QCOMPARE(labelIn(dialog, u"printerOwner"_s).text(), u"Your own profile"_s);
        QCOMPARE(labelIn(dialog, u"gap-slip"_s).text(), u"0.15 mm"_s);
        pressInDialog(u"cancelPrinter"_s);
    });
    at.bed().choosePrinter();
    QCOMPARE(refused, u"Enter a gap between 0 and 2 mm"_s);
    QVERIFY(saveRefused);
    QVERIFY(copyNoteShown);
    QCOMPARE(copyNote, u"Saved as your own copy"_s);
    QVERIFY(PrinterDialog::printerOf(at.project).isEmpty()); // Cancel chose none

    const PrinterProfiles profiles(at.settings);
    QVERIFY(QFile::exists(QDir(profiles.memberFolder()).filePath(u"printers/prusa-mk4.json"_s)));
    QCOMPARE(profiles.find(MK4)->owner, u"member"_s);
    const auto *slip = gapOf(profiles, MK4, u"slip"_s);
    QVERIFY(slip);
    QCOMPARE(slip->value, 0.15);
    QCOMPARE(slip->origin, u"edited"_s);
    QCOMPARE(slip->date, QDate::currentDate());
    QCOMPARE(gapOf(profiles, MK4, u"press"_s)->origin, u"default"_s);
    QCOMPARE(gapOf(profiles, P1S, u"slip"_s)->value, 0.2);
    QCOMPARE(profiles.find(P1S)->owner, u"builtIn"_s);
    QCOMPARE(shippedSlip(MK4), 0.2);
    QCOMPARE(shippedSlip(P1S), 0.2);
}

// R-PRT-003 TC-2: a baseplate of plate_x × plate_y cells of 42 mm on the MK4; 7 cells are 44 mm too wide, and 3 fit again.
void PrinterTest::lineFollowsTheModel() {
    Window at;
    const PrinterProfiles profiles(at.settings);
    QVERIFY(runCommand(at.project, "set_printer",
                       R"({"printer":)" + QJsonDocument(profiles.find(MK4)->source).toJson(QJsonDocument::Compact) + "}"));
    QVERIFY(runCommand(at.project, "add_parameter", R"({"name":"plate_x","formula":"3","kind":"number"})"));
    QVERIFY(runCommand(at.project, "add_parameter", R"({"name":"plate_y","formula":"2","kind":"number"})"));
    QVERIFY(runCommand(at.project, "create_part", R"({"name":"Baseplate"})"));
    QVERIFY(runCommand(at.project, "add_extrude",
                       R"({"part":"part-1","width":"plate_x * 42 mm","depth":"plate_y * 42 mm","distance":"5 mm"})"));
    at.settle();
    auto *line = at.part(u"bedCheck"_s);
    auto *split = at.part(u"bedSplit"_s), *orient = at.part(u"bedOrient"_s);
    QCOMPARE(at.bed().text(), u"fits the Prusa MK4 (250 × 210)"_s);
    QVERIFY(at.bed().unfit().isEmpty());
    QVERIFY(!split->isVisible() && !orient->isVisible());
    const auto fitting = line->palette().color(QPalette::WindowText);

    QVERIFY(runCommand(at.project, "edit_parameter", R"({"parameter":"parameter-1","formula":"7"})"));
    at.settle();
    QVERIFY2(at.bed().text().contains(u"44 mm"_s), qPrintable(at.bed().text()));
    QVERIFY(at.bed().text().contains(u"too wide"_s));
    QCOMPARE(line->palette().color(QPalette::WindowText), wrongColour(at.window->palette()));
    QVERIFY(fitting != wrongColour(at.window->palette()));
    QVERIFY(split->isVisible() && orient->isVisible());
    QVERIFY(split->isEnabled());
    QVERIFY(orient->isEnabled()); // Orient opens the cards on the Print tab since #50 (print_prep_test)
    QCOMPARE(at.bed().unfit().size(), 1);
    render::View view;
    at.bed().draw(view, viewColours(at.window->palette()));
    QCOMPARE(view.layers.size(), size_t(1));
    QCOMPARE(view.layers.front().width, 3.0);

    // Split is a tool of Model: from the Print tab it goes there with the body that does not fit (#395).
    auto &workspaces = *at.window->findChild<WorkspaceSwitch *>();
    const auto unfit = at.bed().unfit().first();
    workspaces.go(WorkspaceSwitch::Print);
    QVERIFY(split->isVisible());
    QTest::mouseClick(split, Qt::LeftButton);
    QCOMPARE(workspaces.workspace(), WorkspaceSwitch::Model);
    QCOMPARE(at.window->tools().active(), u"split"_s);
    QCOMPARE(at.window->findChild<SplitMode *>()->body(), unfit);
    at.window->tools().endActive();

    QVERIFY(runCommand(at.project, "edit_parameter", R"({"parameter":"parameter-1","formula":"3"})"));
    at.settle();
    QCOMPARE(at.bed().text(), u"fits the Prusa MK4 (250 × 210)"_s);
    QVERIFY(at.bed().unfit().isEmpty());
    QVERIFY(!split->isVisible() && !orient->isVisible());
    render::View after;
    at.bed().draw(after, viewColours(at.window->palette()));
    QVERIFY(after.layers.empty());
}

QTEST_MAIN(PrinterTest)
#include "printer_test.moc"
