// Export by process (SCR-WOOD-09.E4): R-FAB-003 TC-3 and C2, C4, C5 in the window.
#include "dialogs.h"
#include "export_mode.h"
#include "left_behind.h"
#include "mill_stand.h"
#include "pdf_reader.h"
#include "process_export_dialog.h"
#include "selection.h"
#include "settings.h"
#include "start_window.h"
#include "waiting.h"

#include <QAction>
#include <QCheckBox>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

class ProcessExportDialogTest : public QObject {
    Q_OBJECT
private slots:
    void theMillStand();
    void askedBeforeReplacing();
    void aRowSelectsItsBodies();
    void asOftenAsPlaced();
    void nothingToMake();
    void stoppedByCancel();
    void oneReferencePickedByHand();
};

namespace {

using Qt::StringLiterals::operator""_s;

struct Shop {
    QTemporaryDir folder;
    Project project;
    Settings settings{QDir(folder.path()).filePath(u"settings.json"_s)};
    std::unique_ptr<StartWindow> window;

    explicit Shop(bool stand = true) {
        settings.setProfileFolder(QDir(folder.path()).filePath(u"profile"_s));
        project.create(Project::Start{u"woodworking"_s, u"mill-stand"_s, {}, {u"electronics"_s}});
        if (stand && !makeMillStand(project))
            qWarning("The mill stand of the test was not made");
        QDir(folder.path()).mkdir(u"out"_s);
        window = std::make_unique<StartWindow>(project, settings);
        window->resize(1440, 900);
        window->show();
        auto work = ExportDialog::systemWork();
        work.askFolder = [this](QWidget &, const QString &) { return out(); };
        work.showFolder = [](const QString &) {};
        window->findChild<ExportMode *>()->setWork(work);
    }
    QString out() const { return QDir(folder.path()).filePath(u"out"_s); }
    QStringList files() const {
        QStringList names;
        for (QDirIterator at(out(), QDir::Files, QDirIterator::Subdirectories); at.hasNext();)
            names << QDir(out()).relativeFilePath(at.next());
        names.sort();
        return names;
    }
    // Opens it from the File menu, with the folder of the test.
    bool withDialog(const std::function<void(ProcessExportDialog &)> &act) const {
        auto *action = window->findChild<QAction *>(u"fileExportByProcess"_s);
        return action && windowHasKeys(*window) && dialogCame<ProcessExportDialog>([action] { action->trigger(); }, [&](ProcessExportDialog &dialog) {
                   QVERIFY(windowHasKeys(dialog));
                   in<QLineEdit>(dialog, u"processFolder"_s).setText(QDir::toNativeSeparators(out()));
                   act(dialog);
               });
    }
};

bool planned(const ProcessExportDialog &dialog) { return QTest::qWaitFor([&] { return dialog.isPlanned(); }, 60000); }
bool finished(const ProcessExportDialog &dialog) { return QTest::qWaitFor([&] { return dialog.isFinished(); }, 60000); }
QList<QAbstractButton *> rowsOf(const QWidget &dialog) { return dialog.findChildren<QAbstractButton *>(u"processRow"_s); }

} // namespace

// R-FAB-003 TC-3 (C6)
void ProcessExportDialogTest::theMillStand() {
    const Shop shop;
    QVERIFY(shop.withDialog([&](ProcessExportDialog &dialog) {
        QVERIFY(planned(dialog));
        const auto rows = rowsOf(dialog);
        QCOMPARE(rows.size(), 4);
        settleLayout();
        QCOMPARE(rows.last()->visibleRegion().boundingRect(), rows.last()->rect()); // the dialog has grown with its rows
        QStringList names;
        for (const auto *row : rows)
            names << row->accessibleName();
        QCOMPARE(names, (QStringList{u"Cut · 12 parts · cut-list.csv, plans.pdf"_s, u"Laser · 1 part · 1-8 in acrylic.dxf"_s,
                                     u"3D print · 3 parts · mill-stand.3mf"_s, u"Electronics · 1 list · wiring-list.csv"_s}));
        QVERIFY2(rows[0]->accessibleDescription().contains(u"Board × 12"_s), qPrintable(rows[0]->accessibleDescription()));
        QVERIFY(rows[2]->accessibleDescription().contains(u"Bracket × 3"_s));
        // S3: what cannot be written yet says so, and the others wait for Export all.
        QVERIFY(dialog.reasonOf(3).contains(u"cannot make this file yet"_s));
        for (const int made : {0, 1, 2})
            QVERIFY(dialog.reasonOf(made).isEmpty());
        QCOMPARE(shop.files(), QStringList()); // nothing yet

        in<QPushButton>(dialog, u"processExportAll"_s).click();
        QVERIFY(finished(dialog));
        QCOMPARE(shop.files(), (QStringList{u"mill-stand/cut/cut-list.csv"_s, u"mill-stand/cut/plans.pdf"_s, u"mill-stand/laser/1-8 in acrylic.dxf"_s, u"mill-stand/print/mill-stand.3mf"_s}));
        QVERIFY2(dialog.outcome().contains(u"4 files written"_s), qPrintable(dialog.outcome()));
        QFile written(shop.out() + u"/mill-stand/cut/plans.pdf"_s);
        QVERIFY(written.open(QIODevice::ReadOnly));
        const pdf::File plans(written.readAll()); // R-WOOD-019: the same pages as from Print plans
        QCOMPARE(plans.problems, QStringList());
        QVERIFY(plans.pages.size() >= 4);
        QVERIFY(plans.pages[0].words.contains(u"Sheet 1 of %1"_s.arg(plans.pages.size())));
        dialog.reject();
    }));
}

// C5, and the folder of the last time.
void ProcessExportDialogTest::askedBeforeReplacing() {
    const Shop shop;
    QDir(shop.out()).mkpath(u"mill-stand"_s);
    QFile notes(shop.out() + u"/mill-stand/notes.txt"_s);
    QVERIFY(notes.open(QIODevice::WriteOnly));
    notes.write("mine");
    notes.close();
    QVERIFY(shop.withDialog([&](ProcessExportDialog &dialog) {
        QVERIFY(planned(dialog));
        auto &question = in<QWidget>(dialog, u"processAsking"_s);
        QVERIFY(!question.isVisible());
        in<QPushButton>(dialog, u"processExportAll"_s).click();
        QTRY_VERIFY(question.isVisible());
        QCOMPARE(shop.files(), QStringList{u"mill-stand/notes.txt"_s});
        in<QPushButton>(dialog, u"processKeep"_s).click();
        QVERIFY(!question.isVisible());
        QVERIFY(!dialog.isFinished());
        in<QPushButton>(dialog, u"processExportAll"_s).click();
        QTRY_VERIFY(question.isVisible());
        in<QPushButton>(dialog, u"processReplace"_s).click();
        QVERIFY(finished(dialog));
        QCOMPARE(shop.files().size(), 5);
        QVERIFY(shop.files().contains(u"mill-stand/notes.txt"_s));
        dialog.reject();
    }));
}

// FL-WOOD-06: a row shows which bodies it means.
void ProcessExportDialogTest::aRowSelectsItsBodies() {
    const Shop shop;
    QVERIFY(shop.withDialog([&](ProcessExportDialog &dialog) {
        QVERIFY(planned(dialog));
        rowsOf(dialog)[2]->click();
        QStringList bodies;
        for (const auto &item : shop.window->selection().items())
            bodies << QString::fromStdString(item.body);
        bodies.sort();
        QCOMPARE(bodies, (QStringList{u"extrude-14"_s, u"extrude-15"_s, u"extrude-16"_s}));
        rowsOf(dialog)[3]->click(); // the wires are no bodies, so the choice stays
        QCOMPARE(shop.window->selection().items().size(), 3);
        dialog.reject();
    }));
}

// SCR-WOOD-09: a row counts what is made for the assembly and names what is not placed.
// trace: R-FAB-003.TC-5
void ProcessExportDialogTest::asOftenAsPlaced() {
    Shop shop(false);
    QVERIFY(runCommand(shop.project, "create_part", R"({"name":"Shelf"})") && runCommand(shop.project, "create_part", R"({"name":"Spare"})"));
    QVERIFY(runCommand(shop.project, "add_extrude", R"({"part":"part-1","width":"200","depth":"100","distance":"18"})"));
    QVERIFY(runCommand(shop.project, "add_extrude", R"({"part":"part-2","width":"200","depth":"100","distance":"18"})"));
    QVERIFY(runCommand(shop.project, "set_process", R"({"bodies":["extrude-1","extrude-2"],"process":"cut"})"));
    for (int i = 0; i < 3; ++i)
        QVERIFY(runCommand(shop.project, "insert_instance", R"({"part":"part-1"})"));
    QVERIFY(shop.withDialog([&](ProcessExportDialog &dialog) {
        QVERIFY(planned(dialog));
        QCOMPARE(rowsOf(dialog).size(), 1);
        const auto *row = rowsOf(dialog).first();
        QVERIFY2(row->accessibleName().startsWith(u"Cut · 3 parts · "_s), qPrintable(row->accessibleName()));
        QVERIFY2(row->accessibleDescription().contains(u"Shelf × 3 · Not placed in Assembly: Spare"_s), qPrintable(row->accessibleDescription()));
        dialog.reject();
    }));
}

void ProcessExportDialogTest::nothingToMake() {
    Shop shop(false);
    QVERIFY(runCommand(shop.project, "create_part", R"({"name":"Vise"})"));
    QVERIFY(runCommand(shop.project, "add_extrude", R"({"part":"part-1","width":"20","depth":"20","distance":"5"})"));
    QVERIFY(runCommand(shop.project, "set_process", R"({"bodies":["extrude-1"],"process":"ref"})"));
    QVERIFY(shop.withDialog([&](ProcessExportDialog &dialog) {
        QVERIFY(planned(dialog));
        QVERIFY(rowsOf(dialog).isEmpty());
        QVERIFY(in<QLabel>(dialog, u"processNothing"_s).isVisible());
        QVERIFY(!in<QPushButton>(dialog, u"processExportAll"_s).isEnabled());
        dialog.reject();
    }));
}

// Cancel right after Export all: either nothing was written, or all of it was; never half of it, and the window stays usable.
void ProcessExportDialogTest::stoppedByCancel() {
    const Shop shop;
    QVERIFY(shop.withDialog([&](ProcessExportDialog &dialog) {
        QVERIFY(planned(dialog));
        in<QPushButton>(dialog, u"processExportAll"_s).click();
        dialog.reject();
        QVERIFY(dialog.isVisible());
        QVERIFY(finished(dialog));
        QVERIFY(shop.files().isEmpty() || shop.files().size() == 3);
        dialog.reject();
    }));
}

// R-FAB-002 C1: a reference is not among what is exported, unless it alone is selected by hand.
void ProcessExportDialogTest::oneReferencePickedByHand() {
    Shop shop(false);
    QVERIFY(makeMillStand(shop.project, {"Vise", "Board"}));
    QVERIFY(runCommand(shop.project, "set_process", R"({"bodies":["extrude-1"],"process":"ref"})"));
    QVERIFY(shop.project.waitForRebuild());
    settleLayout();
    auto &selection = shop.window->selection();
    auto *action = shop.window->findChild<QAction *>(u"fileExport"_s);
    const auto offered = [&] {
        QStringList names;
        const bool came = dialogCame<ExportDialog>([action] { action->trigger(); }, [&](ExportDialog &dialog) {
            for (const auto *box : in(dialog, u"bodyList"_s).findChildren<QCheckBox *>())
                if (box->isChecked())
                    names << box->text();
            dialog.reject();
        });
        return came ? names : QStringList{u"no dialog"_s};
    };
    const auto pick = [&](const QStringList &ids) {
        std::vector<render::Item> items;
        for (const auto &id : ids)
            items.push_back({id.toStdString(), render::Kind::body, 0});
        selection.set(std::move(items));
    };
    pick({});
    QVERIFY(!offered().contains(u"Vise"_s));
    QCOMPARE(offered().size(), 5);
    pick({u"extrude-1"_s});
    QCOMPARE(offered(), QStringList{u"Vise"_s});
    pick({u"extrude-1"_s, u"extrude-2"_s});
    QCOMPARE(offered(), QStringList{u"Board"_s});
}

QTEST_MAIN(ProcessExportDialogTest)
#include "process_export_dialog_test.moc"
