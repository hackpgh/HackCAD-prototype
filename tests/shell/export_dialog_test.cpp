// The Export dialog and the open edges it shows: R-XCH-003 TC-1 to TC-3, R-XCH-002 TC-3; 3MF for a slicer: R-XCH-005 TC-2.
#include "dialogs.h"
#include "export_dialog.h"
#include "export_mode.h"
#include "export_preview.h"
#include "imported.h"
#include "model.h"
#include "printer_profiles.h"
#include "settings.h"
#include "slicers.h"
#include "start_window.h"
#include "theme.h"
#include "viewport.h"

#include "hackcad/hc_api.h"

#include <QAbstractButton>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QThread>
#include <QtTest>

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <functional>
#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

QByteArray contentsOf(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

// A saved 3D print project pocket-arcade with these bodies, each a block, in a window.
struct Arcade {
    QTemporaryDir folder;
    Project project;
    Settings settings{QDir(folder.path()).filePath(u"settings.json"_s)};
    std::unique_ptr<StartWindow> window;

    explicit Arcade(const QList<QByteArray> &names, const QByteArray &size = R"("width":40,"depth":40,"distance":10)") {
        settings.setProfileFolder(QDir(folder.path()).filePath(u"profile"_s));
        settings.setShowsGrid(false);
        project.create(u"print3d"_s);
        int part = 0;
        for (const auto &name : names) {
            const auto id = QByteArray::number(++part);
            if (!runCommand(project, "create_part", R"({"name":")" + name + "\"}") ||
                !runCommand(project, "add_extrude", R"({"part":"part-)" + id + "\"," + size + "}"))
                qWarning("The model of the test was not made");
        }
        QDir(folder.path()).mkdir(u"models"_s);
        if (!project.save(path(u"pocket-arcade.hackcad"_s)))
            qWarning("The project of the test was not saved");
        window = std::make_unique<StartWindow>(project, settings);
        window->resize(1280, 800);
        window->show();
    }
    QString path(const QString &name = {}) const {
        return QDir(folder.path()).filePath(name.isEmpty() ? u"models"_s : u"models/"_s + name);
    }
    QStringList files() const {
        return QDir(path()).entryList({u"*.stl"_s, u"*.3mf"_s, u"*.step"_s, u"*.part"_s, u"*.tmp"_s}, QDir::Files | QDir::Hidden, QDir::Name);
    }
    ExportMode &mode() const { return *window->findChild<ExportMode *>(); }
    // Presses the shortcut, does this in the dialog and closes it when it is still there.
    bool withDialog(const std::function<void(ExportDialog &)> &act) const {
        return windowHasKeys(*window) && dialogCame<ExportDialog>([this] { QTest::keyClick(window.get(), Qt::Key_E, Qt::ControlModifier); },
                                                                  [&](ExportDialog &dialog) {
                                                                      QVERIFY(windowHasKeys(dialog));
                                                                      act(dialog);
                                                                  });
    }
};

// The one that can be seen, for what was replaced goes with the next events; else any.
template <typename Widget = QWidget> Widget *find(const QWidget &dialog, const QString &name) {
    const auto all = dialog.findChildren<Widget *>(name);
    const auto seen = std::find_if(all.cbegin(), all.cend(), [&](const Widget *one) { return one->isVisibleTo(&dialog); });
    return seen != all.cend() ? *seen : all.value(0);
}
template <typename Widget = QWidget> Widget &in(const QWidget &dialog, const QString &name) {
    auto *found = find<Widget>(dialog, name);
    if (!found)
        qFatal("There is no %s", qPrintable(name));
    return *found;
}
QAbstractButton &button(const QWidget &dialog, const QString &name) { return in<QAbstractButton>(dialog, name); }
QString textOf(const QWidget &dialog, const QString &label) {
    const auto *found = find<QLabel>(dialog, label);
    return found && found->isVisibleTo(&dialog) ? found->text() : QString();
}
bool triangles(const ExportDialog &dialog) {
    return QTest::qWaitFor([&] { return textOf(dialog, u"exportCount"_s).contains(u"triangles ·"_s); }, 15000);
}
QStringList namesIn(const QWidget &dialog) {
    QStringList names;
    for (int i = 0; const auto *row = dialog.findChild<QLineEdit *>(u"file-%1"_s.arg(i)); ++i)
        names << row->text();
    return names;
}
void press(const QWidget &dialog, const QString &name) { button(dialog, name).click(); }
// Presses Export and waits until the end of it stands in the dialog.
bool exported(const ExportDialog &dialog, const QString &note = u"exportSaved"_s) {
    press(dialog, u"exportFiles"_s);
    return QTest::qWaitFor([&] { return !textOf(dialog, note).isEmpty(); }, 15000);
}

} // namespace

class ExportDialogTest : public QObject {
    Q_OBJECT
  private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }
    void filesOfTheVisibleBodies();
    void selectedBodies();
    void namesOneFileAndInches();
    void previewFollowsTheChoices();
    void aBodyLargerThanTheBed();
    void filesThatAreThere();
    void cancelledAndFailed();
    void choicesAreRemembered();
    void openEdgesAreShown();
    void nothingToExport();
    void stepFiles();
    void threadsAndReferencesOfAStepFile();
    void aSlicerOpensThe3mfFile();
    void aProgramGetsTheFiles();
};

// R-XCH-003 TC-1: one file per body beside the project, with equal names numbered and "/" replaced.
void ExportDialogTest::filesOfTheVisibleBodies() {
    const Arcade at({"Front", "Back", "Lid/A", "Back"});
    const auto before = contentsOf(at.path(u"pocket-arcade.hackcad"_s));
    const auto came = at.withDialog([&](ExportDialog &dialog) {
        QVERIFY(triangles(dialog));
        QCOMPARE(textOf(dialog, u"whatToExport"_s), u"Every visible body"_s);
        QCOMPARE(in<QLineEdit>(dialog, u"exportFolder"_s).text(), QDir::toNativeSeparators(at.path()));
        const QStringList names{u"pocket-arcade-Front.stl"_s, u"pocket-arcade-Back.stl"_s, u"pocket-arcade-Lid-A.stl"_s,
                                u"pocket-arcade-Back-2.stl"_s};
        QCOMPARE(namesIn(dialog), names);
        QCOMPARE(textOf(dialog, u"exportCount"_s).section(u' ', 0, 0), u"48"_s);
        QVERIFY(exported(dialog));
        QCOMPARE(textOf(dialog, u"exportSaved"_s), u"4 files saved"_s);
        QCOMPARE(button(dialog, u"cancelExport"_s).text(), u"Close"_s);
        auto sorted = names;
        sorted.sort();
        auto files = at.files();
        files.sort();
        QCOMPARE(files, sorted);
        for (const auto &name : names)
            QCOMPARE(contentsOf(at.path(name)).size(), 84 + 12 * 50);
    });
    QVERIFY(came);
    QVERIFY(!at.project.saveState().unsaved); // exporting is no change of the project
    QCOMPARE(contentsOf(at.path(u"pocket-arcade.hackcad"_s)), before);
}

// R-XCH-003 C1: only the selected bodies are chosen; the others that can be seen are behind Change.
void ExportDialogTest::selectedBodies() {
    const Arcade at({"Front", "Back"});
    const auto view = QJsonDocument::fromJson(*at.project.query(u"export"_s)).object();
    const auto front = view[u"bodies"][0][u"id"].toString();
    at.window->selection().set({render::Item{.body = front.toStdString(), .kind = render::Kind::body, .number = 0}});
    QVERIFY(at.withDialog([&](ExportDialog &dialog) {
        QVERIFY(triangles(dialog));
        QCOMPARE(textOf(dialog, u"whatToExport"_s), u"1 body · Front"_s);
        QCOMPARE(namesIn(dialog), QStringList{u"pocket-arcade-Front.stl"_s});
        QVERIFY(!in(dialog, u"bodyList"_s).isVisible());
        press(dialog, u"changeBodies"_s);
        QVERIFY(in(dialog, u"bodyList"_s).isVisible());
        const auto boxes = in(dialog, u"bodyList"_s).findChildren<QCheckBox *>();
        QCOMPARE(boxes.size(), 2);
        boxes[1]->click();
        QCOMPARE(textOf(dialog, u"whatToExport"_s), u"2 bodies · Front, Back"_s);
        QCOMPARE(dialog.findChild<QLabel *>(u"whatToExport"_s)->accessibleName(), u"What to export: 2 bodies · Front, Back"_s);
        boxes[0]->click();
        boxes[1]->click();
        QCOMPARE(textOf(dialog, u"nothingToExport"_s), u"Choose at least one body"_s);
        QVERIFY(!button(dialog, u"exportFiles"_s).isEnabled());
    }));
}

// E4, E5 and E7: one file for all, inches, and names that the member types.
void ExportDialogTest::namesOneFileAndInches() {
    const Arcade at({"Front", "Back"});
    QVERIFY(at.withDialog([&](ExportDialog &dialog) {
        QVERIFY(triangles(dialog));
        auto &first = in<QLineEdit>(dialog, u"file-0"_s);
        first.setFocus();
        first.selectAll();
        QTest::keyClicks(&first, u"lid.v2"_s);
        QVERIFY(first.hasFocus());
        in<QLineEdit>(dialog, u"file-1"_s).setFocus();
        QCOMPARE(namesIn(dialog), (QStringList{u"lid.v2.stl"_s, u"pocket-arcade-Back.stl"_s}));
        press(dialog, u"DLG-EXPORT-01.E4"_s);
        QCOMPARE(namesIn(dialog), QStringList{u"pocket-arcade.stl"_s});
        press(dialog, u"inches"_s);
        QVERIFY(exported(dialog));
        QCOMPARE(at.files(), QStringList{u"pocket-arcade.stl"_s});
        QCOMPARE(contentsOf(at.path(u"pocket-arcade.stl"_s)).size(), 84 + 24 * 50);
        press(dialog, u"DLG-EXPORT-01.E4"_s);
        QVERIFY(textOf(dialog, u"exportSaved"_s).isEmpty()); // that was another export
        QVERIFY(exported(dialog));
        QVERIFY(at.files().contains(u"lid.v2.stl"_s));
    }));
}

// R-XCH-003 TC-2, the part of a body: the formats, and the count that follows the quality within a second.
void ExportDialogTest::previewFollowsTheChoices() {
    Arcade at({});
    QVERIFY(runCommand(at.project, "create_part", R"({"name":"Coin"})"));
    QVERIFY(runCommand(at.project, "add_sketch",
                       R"({"part":"part-1","entities":[{"id":"circle-1","kind":"circle","center":[0,0],"radius":20}],"constraints":[]})"));
    QVERIFY(runCommand(at.project, "add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":["circle-1"],"distance":10})"));
    QVERIFY(at.withDialog([&](ExportDialog &dialog) {
        QVERIFY(triangles(dialog));
        QVERIFY(button(dialog, u"format-stl"_s).isChecked());
        QVERIFY(button(dialog, u"format-3mf"_s).isEnabled());
        QCOMPARE(in<QComboBox>(dialog, u"DLG-EXPORT-01.E8"_s).currentText(), u"Don't open"_s); // no printer, so no slicer of it
        QVERIFY(!button(dialog, u"saveAndOpen"_s).isEnabled());
        QCOMPARE(button(dialog, u"saveAndOpen"_s).toolTip(), u"Choose a slicer under Open with first"_s);
        QVERIFY(button(dialog, u"quality-normal"_s).isChecked());
        QVERIFY(textOf(dialog, u"tolerance"_s).startsWith(QLocale().toString(0.1)));
        QCOMPARE(in<ExportPreview>(dialog, u"exportPicture"_s).bodyCount(), std::size_t(1));
        const auto count = [&] { return QLocale().toInt(textOf(dialog, u"exportCount"_s).section(u' ', 0, 0)); };
        const int normal = count();
        press(dialog, u"quality-fine"_s);
        QVERIFY(textOf(dialog, u"tolerance"_s).startsWith(QLocale().toString(0.02)));
        QVERIFY(triangles(dialog));
        QVERIFY2(count() > 2 * normal, qPrintable(u"%1 from %2"_s.arg(count()).arg(normal)));
        press(dialog, u"quality-normal"_s); // it is there from before
        QCOMPARE(count(), normal);
    }));
}

// R-XCH-003 TC-2, the bed: the warning has both sizes and does not stop the export; the way to Split leads there.
void ExportDialogTest::aBodyLargerThanTheBed() {
    Arcade at({"Lid"}, R"("width":262,"depth":40,"distance":10)");
    const PrinterProfiles profiles(at.settings);
    const auto *printer = profiles.find(u"prusa-mk4"_s);
    QVERIFY(printer);
    QVERIFY(
        runCommand(at.project, "set_printer", QJsonDocument(QJsonObject{{u"printer"_s, printer->source}}).toJson(QJsonDocument::Compact)));
    QVERIFY(at.withDialog([&](ExportDialog &dialog) {
        QVERIFY(triangles(dialog));
        const auto label = dialog.findChildren<QLabel *>(QRegularExpression(u"^tooLarge-"_s));
        QCOMPARE(label.size(), 1);
        QCOMPARE(label.first()->text(), u"Lid is 262 mm long; the Prusa MK4 bed is 250 mm"_s);
        QVERIFY(button(dialog, u"exportFiles"_s).isEnabled());
        auto &split = button(dialog, label.first()->objectName() + u"Use"_s);
        QCOMPARE(split.text(), u"Split for printing"_s);
        split.click();
        QVERIFY(!dialog.isVisible());
        QVERIFY(!dialog.splitBody().isEmpty());
    }));
    const auto &selected = at.window->selection().items();
    QCOMPARE(selected.size(), 1u);
}

// R-XCH-003 TC-3, the files that are there: they are never replaced without a yes.
void ExportDialogTest::filesThatAreThere() {
    const Arcade at({"Front", "Back"});
    const auto front = at.path(u"pocket-arcade-Front.stl"_s);
    QVERIFY(at.withDialog([&](ExportDialog &dialog) {
        QVERIFY(triangles(dialog));
        QVERIFY(exported(dialog));
        QFile old(front);
        QVERIFY(old.open(QIODevice::WriteOnly) && old.write("old") == 3);
        old.close();
        {
            const Answers no({u"Cancel"_s});
            press(dialog, u"exportFiles"_s);
            QCOMPARE(no.asked, QStringList{u"replaceFiles"_s});
            QCOMPARE(no.said.first(), u"Replace 2 files?"_s);
            QCOMPARE(at.files().size(), 2);
        }
        {
            const Answers both({u"Keep both"_s});
            press(dialog, u"exportFiles"_s);
            QTRY_COMPARE(at.files().size(), 4);
            QTRY_VERIFY(!textOf(dialog, u"exportSaved"_s).isEmpty());
        }
        QVERIFY(at.files().contains(u"pocket-arcade-Front-2.stl"_s) && at.files().contains(u"pocket-arcade-Back-2.stl"_s));
        QCOMPARE(contentsOf(front), "old");
        const Answers yes({u"Replace"_s});
        QVERIFY(exported(dialog));
        QTRY_COMPARE(contentsOf(front).size(), 84 + 12 * 50);
        QCOMPARE(at.files().size(), 4);
    }));
}

// R-XCH-003 TC-3, the ends without a file: Cancel half-way, and a folder that refuses.
void ExportDialogTest::cancelledAndFailed() {
    const Arcade at({"Front", "Back"});
    std::atomic<bool> isHalfWay = false;
    auto work = ExportDialog::systemWork();
    work.write = [&](hc_export &made, const ExportOptions &options, const ExportProgress &progress) {
        return writeExport(made, options, [&](std::size_t file, double done) {
            while (file == 1 && !progress(file, done)) { // a slow disk, until the member stops it
                isHalfWay = true;
                QThread::msleep(1);
            }
            return progress(file, done);
        });
    };
    const auto elsewhere = QDir(at.folder.path()).filePath(u"other"_s);
    QVERIFY(QDir().mkpath(elsewhere));
    work.askFolder = [&](QWidget &, const QString &) { return elsewhere; };
    at.mode().setWork(work);
    QVERIFY(at.withDialog([&](ExportDialog &dialog) {
        QVERIFY(triangles(dialog));
        press(dialog, u"exportFiles"_s);
        QTRY_VERIFY(isHalfWay);
        QTRY_COMPARE(in<QProgressBar>(dialog, u"progress-0"_s).value(), 100);
        QVERIFY(in(dialog, u"progress-1"_s).isVisible());
        QVERIFY(!button(dialog, u"exportFiles"_s).isEnabled());
        QTest::keyClick(&dialog, Qt::Key_Escape);
        QVERIFY(dialog.isVisible()); // until what was begun is gone
        QTRY_COMPARE(textOf(dialog, u"exportStopped"_s), u"Cancelled. No file was written"_s);
        QCOMPARE(at.files(), QStringList());
        QVERIFY(!in(dialog, u"progress-1"_s).isVisible());
    }));

    work.write = [](hc_export &, const ExportOptions &, const ExportProgress &) {
        return ExportEnd{.files = {}, .stopped = false, .problem = u"the disk is full"_s, .message = {}}; // the core's own test fills a disk
    };
    at.mode().setWork(work);
    QVERIFY(at.withDialog([&](ExportDialog &dialog) {
        QVERIFY(triangles(dialog));
        QVERIFY(exported(dialog, u"cannotSave"_s));
        QCOMPARE(textOf(dialog, u"cannotSave"_s), u"Can't save to %1: the disk is full"_s.arg(QDir::toNativeSeparators(at.path())));
        QCOMPARE(at.files(), QStringList());
        press(dialog, u"cannotSaveUse"_s);
        QCOMPARE(in<QLineEdit>(dialog, u"exportFolder"_s).text(), QDir::toNativeSeparators(elsewhere));
        QVERIFY(textOf(dialog, u"cannotSave"_s).isEmpty());
    }));

    // And the core itself, with a folder that is not there.
    at.mode().setWork(ExportDialog::systemWork());
    QVERIFY(at.withDialog([&](ExportDialog &dialog) {
        QVERIFY(triangles(dialog));
        auto &folder = in<QLineEdit>(dialog, u"exportFolder"_s);
        folder.setFocus();
        folder.selectAll();
        QTest::keyClicks(&folder, u"somewhere"_s);
        QVERIFY(!textOf(dialog, u"noFolder"_s).isEmpty());
        QVERIFY(!button(dialog, u"exportFiles"_s).isEnabled());
        folder.selectAll();
        QTest::keyClicks(&folder, QDir::toNativeSeparators(at.path(u"nowhere"_s)));
        QVERIFY(exported(dialog, u"cannotSave"_s));
        QVERIFY(!QDir(at.path(u"nowhere"_s)).exists());
    }));
}

// I3: the quality and the folder of the last export, for this project only.
void ExportDialogTest::choicesAreRemembered() {
    const Arcade at({"Front"});
    const auto elsewhere = QDir(at.folder.path()).filePath(u"other"_s);
    QVERIFY(QDir().mkpath(elsewhere));
    auto work = ExportDialog::systemWork();
    work.askFolder = [&](QWidget &, const QString &) { return elsewhere; };
    QString shown;
    work.showFolder = [&](const QString &folder) { shown = folder; };
    at.mode().setWork(work);
    QVERIFY(at.withDialog([&](ExportDialog &dialog) {
        press(dialog, u"browseFolder"_s);
        press(dialog, u"quality-draft"_s);
        QVERIFY(triangles(dialog));
        QVERIFY(exported(dialog));
        QCOMPARE(textOf(dialog, u"exportSaved"_s), u"pocket-arcade-Front.stl saved"_s);
        press(dialog, u"exportSavedUse"_s);
        QCOMPARE(shown, elsewhere);
    }));
    QVERIFY(at.withDialog([&](ExportDialog &dialog) {
        QVERIFY(button(dialog, u"quality-draft"_s).isChecked());
        QCOMPARE(in<QLineEdit>(dialog, u"exportFolder"_s).text(), QDir::toNativeSeparators(elsewhere));
        QVERIFY(triangles(dialog));
    }));
    QVERIFY(!at.settings.lastExport(at.path(u"another.hackcad"_s)));
}

// R-XCH-002 TC-3: a body with a missing triangle is named and left out; "Show me" closes the dialog and shows its three edges in red.
void ExportDialogTest::openEdgesAreShown() {
    const Arcade at({"Front", "Back"});
    auto work = ExportDialog::systemWork();
    work.make = [](const std::shared_ptr<hc_export> &taken, const std::atomic<bool> &stop) { // the core's own test breaks a mesh
        auto report = makeExport(taken, stop);
        report.bodies.first().openEdges = {{{0, 0, 10}, {4, 0, 10}}, {{4, 0, 10}, {0, 4, 10}}, {{0, 4, 10}, {0, 0, 10}}};
        return report;
    };
    at.mode().setWork(work);
    auto &viewport = *at.window->findChild<Viewport *>();
    QVERIFY(at.withDialog([&](ExportDialog &dialog) {
        QVERIFY(triangles(dialog));
        const auto label = dialog.findChildren<QLabel *>(QRegularExpression(u"^notClosed-"_s));
        QCOMPARE(label.size(), 1);
        QVERIFY(label.first()->text().startsWith(u"Front isn't a closed solid"_s));
        press(dialog, label.first()->objectName() + u"Use"_s);
        QVERIFY(!dialog.isVisible());
    }));
    auto &mode = at.mode();
    QVERIFY(mode.isShown());
    QVERIFY(mode.hint() && mode.hint()->startsWith(u"Front is open along the red edges"_s));
    render::View view;
    view.camera = viewport.place().camera;
    view.size = {double(viewport.width()), double(viewport.height())};
    mode.draw(view, viewColours(at.window->palette()));
    QCOMPARE(view.layers.size(), 1u);
    QVERIFY(view.layers.front().line.red > 0.5F && view.layers.front().line.blue < 0.5F);
    QVERIFY(view.layers.front().width > 2 && view.layers.front().over);
    QCOMPARE(view.labels.size(), 1u);
    for (const render::Vec3 corner : {render::Vec3{0, 0, 10}, {4, 0, 10}, {0, 4, 10}}) { // the view frames the hole
        const auto seen = viewport.place().camera.project(corner, view.size).at;
        QVERIFY(seen.x > 0 && seen.x < viewport.width() && seen.y > 0 && seen.y < viewport.height());
    }
    mode.escape();
    QVERIFY(!mode.isShown());
    QVERIFY(!mode.hint());
}

// S1: a project without a body.
void ExportDialogTest::nothingToExport() {
    const Arcade at({});
    QVERIFY(at.withDialog([](ExportDialog &dialog) {
        QCOMPARE(textOf(dialog, u"nothingToExport"_s), u"There's nothing to export yet. Reference parts are left out"_s);
        QVERIFY(!button(dialog, u"exportFiles"_s).isEnabled());
        QVERIFY(!button(dialog, u"changeBodies"_s).isEnabled());
    }));
}

// R-XCH-007 C1, C2: a STEP file is AP242 unless AP214 is chosen, has all bodies in one file at first, and is exact and in millimetres.
void ExportDialogTest::stepFiles() {
    const Arcade at({"Front", "Back"});
    QVERIFY(at.withDialog([&](ExportDialog &dialog) {
        QVERIFY(triangles(dialog));
        QVERIFY(!in(dialog, u"stepForm"_s).isVisible());
        press(dialog, u"inches"_s);
        press(dialog, u"format-step"_s);
        QCOMPARE(namesIn(dialog), QStringList{u"pocket-arcade.step"_s});
        QCOMPARE(textOf(dialog, u"exportCount"_s), u"12 faces · exact, in millimetres"_s);
        QVERIFY(in(dialog, u"stepForm"_s).isVisible());
        for (const auto &rests : {u"quality-normal"_s, u"millimetres"_s, u"inches"_s}) {
            QVERIFY(!button(dialog, rests).isEnabled());
            QVERIFY(!button(dialog, rests).toolTip().isEmpty());
        }
        QVERIFY(button(dialog, u"millimetres"_s).isChecked());
        QVERIFY(exported(dialog));
        QVERIFY(contentsOf(at.path(u"pocket-arcade.step"_s)).contains("AP242"));
        press(dialog, u"DLG-EXPORT-01.E4"_s);
        in<QComboBox>(dialog, u"stepForm"_s).setCurrentIndex(1);
        QCOMPARE(namesIn(dialog), (QStringList{u"pocket-arcade-Front.step"_s, u"pocket-arcade-Back.step"_s}));
        auto &first = in<QLineEdit>(dialog, u"file-0"_s);
        first.setFocus();
        first.selectAll();
        QTest::keyClicks(&first, u"lid.step"_s);
        QVERIFY(exported(dialog));
        QVERIFY(contentsOf(at.path(u"lid.step"_s)).contains("AUTOMOTIVE_DESIGN"));
        press(dialog, u"format-stl"_s); // what was chosen for it is still so
        QVERIFY(button(dialog, u"inches"_s).isChecked());
        QVERIFY(button(dialog, u"quality-normal"_s).isEnabled());
        QCOMPARE(namesIn(dialog), (QStringList{u"lid.stl"_s, u"pocket-arcade-Back.stl"_s}));
    }));
    QVERIFY(at.withDialog([&](ExportDialog &dialog) { // I3
        QVERIFY(button(dialog, u"format-step"_s).isChecked());
        QCOMPARE(in<QComboBox>(dialog, u"stepForm"_s).currentText(), u"AP214"_s);
        QVERIFY(in(dialog, u"stepForm"_s).isVisible());
    }));
}

// R-XCH-007 C4, C5: threads that are only shown are plain holes in the file, and references are not in it; both are said.
void ExportDialogTest::threadsAndReferencesOfAStepFile() {
    Arcade at({"Plate"});
    const QByteArray top = R"({"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"})";
    QVERIFY(runCommand(at.project, "add_hole",
                       R"({"part":"part-1","kind":"tapped","size":"M5","through":true,"positions":[{"x":10,"y":10}],"face":)" + top + "}"));
    QVERIFY(putFile(at.path(u"bracket.stl"_s), cubeStl(20)));
    QVERIFY(bringIn(at.project, at.path(u"bracket.stl"_s), true));
    QVERIFY(at.project.waitForRebuild());
    QVERIFY(at.withDialog([&](ExportDialog &dialog) {
        QVERIFY(triangles(dialog));
        QVERIFY(textOf(dialog, u"plainThreads"_s).isEmpty());
        QCOMPARE(namesIn(dialog), QStringList{u"pocket-arcade-Plate.stl"_s});
        QCOMPARE(textOf(dialog, u"referencesLeftOut"_s), u"Reference parts are left out"_s);
        press(dialog, u"format-step"_s);
        QCOMPARE(textOf(dialog, u"plainThreads"_s), u"1 thread is a plain hole in the file"_s);
        QCOMPARE(textOf(dialog, u"exportCount"_s), u"7 faces · exact, in millimetres"_s);
    }));
}

// R-XCH-005 TC-2: a stand-in registered as Bambu Studio, and the Bambu P1S + AMS as the printer. Save and open proposes Bambu Studio
// and gives the stand-in the path of a complete, readable 3MF file; once the stand-in is gone the file is saved all the same, and the
// note names its folder and offers Choose the program….
void ExportDialogTest::aSlicerOpensThe3mfFile() {
    Arcade at({"Front", "Back"});
    const PrinterProfiles profiles(at.settings);
    const auto *printer = profiles.find(u"bambu-p1s-ams"_s);
    QVERIFY(printer);
    QVERIFY(
        runCommand(at.project, "set_printer", QJsonDocument(QJsonObject{{u"printer"_s, printer->source}}).toJson(QJsonDocument::Compact)));
    QVERIFY(runCommand(at.project, "set_slot", R"({"body":"extrude-2","slot":2})")); // UC-EXPORT-03 X2: Front is in no slot of its own
    const auto standIn = QDir(at.folder.path()).filePath(u"stand-in-slicer"_s);
    QVERIFY(putFile(standIn, "a slicer"));
    at.settings.setSlicerProgram(u"bambustudio"_s, standIn);
    QStringList opened;
    QByteArray seen; // what the file held when the slicer got it
    auto work = ExportDialog::systemWork();
    work.findSlicer = slicers::chosen;
    work.openFiles = [&](const QString &program, const QStringList &files) {
        opened = files;
        seen = contentsOf(files.value(0));
        return program == standIn;
    };
    work.askProgram = [&](QWidget &, const QString &slicer) { return slicer == u"bambustudio"_s ? standIn : QString(); };
    at.mode().setWork(work);
    QVERIFY(at.withDialog([&](ExportDialog &dialog) {
        QVERIFY(triangles(dialog));
        QCOMPARE(in<QComboBox>(dialog, u"DLG-EXPORT-01.E8"_s).currentText(), u"Bambu Studio"_s);
        press(dialog, u"format-3mf"_s);
        QVERIFY(!button(dialog, u"DLG-EXPORT-01.E4"_s).isEnabled());
        QCOMPARE(button(dialog, u"DLG-EXPORT-01.E4"_s).toolTip(),
                 u"A 3MF file has every body once, on its plate; PrusaSlicer gets one file per plate"_s);
        QVERIFY(!button(dialog, u"inches"_s).isEnabled() && button(dialog, u"millimetres"_s).isChecked());
        QCOMPARE(namesIn(dialog), QStringList{u"pocket-arcade.3mf"_s});
        QCOMPARE(textOf(dialog, u"fileNote-0"_s), u"Front has no slot of its own, so it is printed from slot 1."_s);
        QVERIFY(textOf(dialog, u"fileNote-1"_s).isEmpty());
        QVERIFY(button(dialog, u"saveAndOpen"_s).isEnabled());
        press(dialog, u"saveAndOpen"_s);
        QVERIFY(QTest::qWaitFor([&] { return !textOf(dialog, u"exportSaved"_s).isEmpty(); }, 15000));
        const auto file = at.path(u"pocket-arcade.3mf"_s);
        QCOMPARE(opened, QStringList{file});
        QVERIFY(seen.startsWith("PK"));
        QCOMPARE(seen, contentsOf(file));
        QVERIFY(textOf(dialog, u"slicerMissing"_s).isEmpty());

        QVERIFY(QFile::remove(standIn));
        opened.clear();
        const Answers yes({u"Replace"_s});
        press(dialog, u"saveAndOpen"_s);
        const auto missing = u"Bambu Studio wasn't found. The files are saved in %1"_s.arg(QDir::toNativeSeparators(at.path()));
        QVERIFY(QTest::qWaitFor([&] { return textOf(dialog, u"slicerMissing"_s) == missing; }, 15000));
        QVERIFY(opened.isEmpty());
        QVERIFY(contentsOf(file).startsWith("PK"));
        QCOMPARE(button(dialog, u"slicerMissingUse"_s).text(), u"Choose the program…"_s);
        QVERIFY(putFile(standIn, "a slicer"));
        press(dialog, u"slicerMissingUse"_s);
        QCOMPARE(opened, QStringList{file});
        QCOMPARE(at.settings.slicerProgram(u"bambustudio"_s), standIn);
        QVERIFY(textOf(dialog, u"slicerMissing"_s).isEmpty());
    }));
}

// R-XCH-005 C4: the program of a slicer is started with the files and not waited for.
void ExportDialogTest::aProgramGetsTheFiles() {
#if defined(Q_OS_WIN)
    QSKIP("the stand-in is a shell script");
#else
    const QTemporaryDir folder;
    const auto record = QDir(folder.path()).filePath(u"got.txt"_s);
    const auto standIn = QDir(folder.path()).filePath(u"slicer.sh"_s);
    QVERIFY(putFile(standIn, "#!/bin/sh\nprintf '%s\\n' \"$@\" > \"$0.txt\"\nmv \"$0.txt\" '" + record.toUtf8() + "'\n"));
    QVERIFY(QFile::setPermissions(standIn, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner));
    const QStringList files{QDir(folder.path()).filePath(u"a plate.3mf"_s), QDir(folder.path()).filePath(u"b.3mf"_s)};
    QVERIFY(slicers::open(standIn, files));
    QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(record), 10000);
    QCOMPARE(QString::fromUtf8(contentsOf(record)), files.join(u'\n') + u'\n');
    QVERIFY(!slicers::open(QDir(folder.path()).filePath(u"nothing"_s), files));
#endif
}

QTEST_MAIN(ExportDialogTest)
#include "export_dialog_test.moc"
