// The cutting file options, DLG-EXPORT-02: R-XCH-012 TC-1 and R-XCH-013 TC-2 in the app, the ways in (I1) and a source that cannot
// be cut (S6).
#include "../core/cutting_readers.h"
#include "cutting_dialog.h"
#include "cutting_preview.h"
#include "dialogs.h"
#include "export_dialog.h"
#include "export_mode.h"
#include "face_menu.h"
#include "model.h"
#include "model_tree.h"
#include "project.h"
#include "settings.h"
#include "start_window.h"
#include "waiting.h"

#include <QAbstractButton>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMenu>
#include <QStandardPaths>
#include <QStringList>
#include <QTemporaryDir>
#include <QTreeWidget>
#include <QtTest>

#include <algorithm>
#include <memory>
#include <optional>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

QByteArray contentsOf(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

// Line entities of a sketch through these points, numbered on from `first`.
QByteArray linesThrough(const QList<QPointF> &points, int &first) {
    QByteArray entities;
    for (qsizetype k = 0; k + 1 < points.size(); ++k) {
        const QJsonObject line{{u"id"_s, u"line-%1"_s.arg(++first)},
                               {u"kind"_s, u"line"_s},
                               {u"start"_s, QJsonArray{points[k].x(), points[k].y()}},
                               {u"end"_s, QJsonArray{points[k + 1].x(), points[k + 1].y()}}};
        entities += (entities.isEmpty() ? "" : ",") + QJsonDocument(line).toJson(QJsonDocument::Compact);
    }
    return entities;
}

bool addSketch(Project &project, const QByteArray &entities) {
    return runCommand(project, "add_sketch",
                      R"({"part":"part-1","attachment":{"plane":"top","offset":0},"entities":[)" + entities + R"(],"constraints":[]})");
}

// The four squares of R-XCH-012 TC-1: gaps of 0.0008, 0.008 and 0.4 mm, and one closed.
QByteArray fourSquares() {
    QByteArray entities;
    int number = 0;
    const double gaps[] = {0.0008, 0.008, 0.4, 0};
    for (int i = 0; i < 4; ++i) {
        const double x = i * 60.0;
        entities += (entities.isEmpty() ? "" : ",") + linesThrough({{x, 0}, {x + 50, 0}, {x + 50, 50}, {x, 50}, {x, gaps[i]}}, number);
    }
    return entities;
}

// The panel of R-XCH-013 TC-2: an outline, five holes and three labels, open lines.
QByteArray panel() {
    int number = 0;
    auto entities = linesThrough({{0, 0}, {200, 0}, {200, 100}, {0, 100}, {0, 0}}, number);
    for (int i = 0; i < 5; ++i)
        entities += R"(,{"id":"circle-)" + QByteArray::number(i + 1) + R"(","kind":"circle","center":[)" + QByteArray::number(100 + i * 20) +
                    R"(,40],"radius":5})";
    for (int i = 0; i < 3; ++i)
        entities += ',' + linesThrough({{20, 80.0 - i * 10}, {60, 80.0 - i * 10}}, number);
    return entities;
}

// A saved project with a block (part-1, extrude-1) and these sketches, beside its settings.
struct Panel {
    QTemporaryDir folder;
    QString settingsFile = QDir(folder.path()).filePath(u"settings.json"_s);
    Project project;
    Settings settings{settingsFile};
    QStringList questions; // what Join asked
    CuttingDialog::Work work;

    explicit Panel(const QList<QByteArray> &sketches) {
        settings.setProfileFolder(QDir(folder.path()).filePath(u"profile"_s));
        settings.setShowsGrid(false);
        project.create(u"woodworking"_s);
        if (!addBlock(project, 1))
            qWarning("The block of the test was not made");
        for (const auto &entities : sketches)
            if (!addSketch(project, entities))
                qWarning("A sketch of the test was not made");
        if (!project.save(path(u"panel.hackcad"_s)))
            qWarning("The project of the test was not saved");
        work.askFile = [this](QWidget &, const QString &suggested, const QString &format) {
            if (!suggested.endsWith(u'.' + format))
                qWarning("The suggested name has no .%s", qPrintable(format));
            return path(u"panel-cut"_s); // without its suffix, which the dialog adds
        };
        work.ask = [this](QWidget &, const QString &question) {
            questions << question;
            return false; // Leave it
        };
    }
    QString path(const QString &name) const { return QDir(folder.path()).filePath(name); }
    std::unique_ptr<CuttingDialog> open(const QByteArray &request, const QString &key, Project *in = nullptr, Settings *with = nullptr) {
        auto dialog = std::make_unique<CuttingDialog>(in ? *in : project, with ? *with : settings,
                                                      CuttingDialog::Source{.request = request, .key = key, .name = u"Panel"_s, .format = {}}, work);
        dialog->show();
        return dialog;
    }
};

QString textOf(const QWidget &dialog, const QString &label) {
    // A note that was replaced is hidden, and lives until the event loop deletes it.
    for (const auto *found : dialog.findChildren<QLabel *>(label))
        if (found->isVisibleTo(&dialog))
            return found->text();
    return {};
}

// Selects rows of the model tree, as clicks on them do.
void selectRows(const StartWindow &window, const QStringList &ids) {
    auto &parts = in<QTreeWidget>(window, u"parts"_s);
    parts.clearSelection();
    for (const auto &id : ids) {
        const auto rows = parts.findItems(u"*"_s, Qt::MatchWildcard | Qt::MatchRecursive);
        const auto row = std::ranges::find_if(rows, [&](const auto *one) { return one->data(0, Qt::UserRole).toString() == id; });
        QVERIFY(row != rows.end());
        (*row)->setSelected(true);
    }
}

bool shown(const QWidget &dialog, const QString &name) { return in(dialog, name).isVisibleTo(&dialog); }

// The operation list's choice for the contour of this name.
QComboBox *operationOf(const CuttingDialog &dialog, const QString &name) {
    for (const auto &contour : dialog.report().contours)
        if (contour.name == name)
            return in(dialog, u"contour-"_s + contour.key).findChild<QComboBox *>(u"operation"_s);
    return nullptr;
}

} // namespace

class CuttingDialogTest : public QObject {
    Q_OBJECT
  private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }
    void gapsAreJoinedWhenAsked();
    void operationsAreRemembered();
    void whatCannotBeCut();
    void waysIn();
    void aSelectedSketch();
    void aSketchWithoutABody();
};

// R-XCH-012 TC-1: the check shows the gaps; Join closes 0.008 mm without asking and asks for 0.4 mm; the file waits for the open
// line to be confirmed, and the sketch stays as it was.
void CuttingDialogTest::gapsAreJoinedWhenAsked() {
    Panel at({fourSquares()});
    const auto before = at.project.query(u"sketches"_s);
    auto dialog = at.open(R"({"sketch":"sketch-1"})", u"sketch-1"_s);
    QCOMPARE(dialog->objectName(), u"DLG-EXPORT-02"_s);
    QCOMPARE(dialog->windowTitle(), u"Cutting file options"_s);
    QCOMPARE(textOf(*dialog, u"contourCheck"_s), u"2 closed · 2 open"_s);
    QVERIFY(!shown(*dialog, u"contourTick"_s));
    QCOMPARE(dialog->report().gaps.size(), 2);
    QVERIFY(shown(*dialog, u"joinGaps"_s));
    QVERIFY(!in<QAbstractButton>(*dialog, u"exportCutting"_s).isEnabled());
    QCOMPARE(in<QCheckBox>(*dialog, u"openAgreed"_s).text(), u"2 open lines will be exported as they are"_s);
    QVERIFY(in<QAbstractButton>(*dialog, u"format-dxf"_s).isChecked()); // the profile's format
    QVERIFY(in<QAbstractButton>(*dialog, u"version-2000"_s).isChecked());

    in<QAbstractButton>(*dialog, u"joinGaps"_s).click();
    QCOMPARE(at.questions, QStringList{u"Close a 0.4 mm gap with a straight line?"_s});
    QCOMPARE(textOf(*dialog, u"contourCheck"_s), u"3 closed · 1 open"_s);
    QVERIFY(shown(*dialog, u"joinGaps"_s)); // the gap that was left
    auto &agreed = in<QCheckBox>(*dialog, u"openAgreed"_s);
    QVERIFY(agreed.isVisibleTo(dialog.get()));
    QCOMPARE(agreed.text(), u"1 open line will be exported as it is"_s);
    auto &exporting = in<QAbstractButton>(*dialog, u"exportCutting"_s);
    QVERIFY(!exporting.isEnabled());
    QVERIFY(!in<QAbstractButton>(*dialog, u"openWith"_s).isEnabled()); // comes later, and says so
    QVERIFY(!in<QAbstractButton>(*dialog, u"openWith"_s).toolTip().isEmpty());
    agreed.click();
    QVERIFY(exporting.isEnabled());
    exporting.click();
    QCOMPARE(dialog->written(), at.path(u"panel-cut.dxf"_s));
    QCOMPARE(dialog->result(), int(QDialog::Accepted));
    const auto dxf = readers::read_dxf(contentsOf(dialog->written()).toStdString());
    QVERIFY2(dxf.problems.empty(), dxf.problems.empty() ? "" : dxf.problems.front().c_str());
    QCOMPARE(dxf.count("CUT", "LINE"), 17); // the four squares and the line that closed the 0.008 mm gap

    QCOMPARE(at.project.query(u"sketches"_s), before);
    QVERIFY(!at.project.saveState().unsaved);
    auto again = at.open(R"({"sketch":"sketch-1"})", u"sketch-1"_s);
    QCOMPARE(textOf(*again, u"contourCheck"_s), u"2 closed · 2 open"_s);
}

// R-XCH-013 TC-2: a label set to Score is on the SCORE layer, and still Score with the same profile after the app starts again.
void CuttingDialogTest::operationsAreRemembered() {
    Panel at({panel()});
    {
        auto dialog = at.open(R"({"sketch":"sketch-1"})", u"sketch-1"_s);
        QCOMPARE(textOf(*dialog, u"contourCheck"_s), u"6 closed · 3 open"_s);
        QCOMPARE(in<QComboBox>(*dialog, u"DLG-EXPORT-02.E3"_s).currentText(), u"HackPGH laser"_s);
        auto *label = operationOf(*dialog, u"Line 2"_s);
        QVERIFY(label);
        QCOMPARE(label->currentData().toString(), u"engrave"_s);
        QCOMPARE(label->accessibleName(), u"Line 2"_s); // A1
        const auto score = label->findData(u"score"_s);
        label->setCurrentIndex(score);
        emit label->activated(score);
        QCOMPARE(operationOf(*dialog, u"Line 2"_s)->currentData().toString(), u"score"_s);
        in<QCheckBox>(*dialog, u"openAgreed"_s).click();
        in<QAbstractButton>(*dialog, u"exportCutting"_s).click();
        QVERIFY(!dialog->written().isEmpty());
        const auto dxf = readers::read_dxf(contentsOf(dialog->written()).toStdString());
        QVERIFY(dxf.problems.empty());
        QCOMPARE(dxf.count("SCORE", "LINE"), 1);
        QCOMPARE(dxf.count("ENGRAVE", "LINE"), 2);
        QCOMPARE(dxf.count("CUT", "CIRCLE"), 5);
    }
    // The app again: its settings from the file, the project opened from disk.
    Settings settings(at.settingsFile);
    Project project;
    QVERIFY(project.open(at.path(u"panel.hackcad"_s)));
    QVERIFY(rebuilt(project));
    auto dialog = at.open(R"({"sketch":"sketch-1"})", u"sketch-1"_s, &project, &settings);
    QCOMPARE(in<QComboBox>(*dialog, u"DLG-EXPORT-02.E3"_s).currentText(), u"HackPGH laser"_s);
    QCOMPARE(operationOf(*dialog, u"Line 2"_s)->currentData().toString(), u"score"_s);
    QCOMPARE(operationOf(*dialog, u"Line 1"_s)->currentData().toString(), u"engrave"_s);
}

// S6: a sketch that is not there and a face that is not flat say why, and Export waits.
void CuttingDialogTest::whatCannotBeCut() {
    Panel at({});
    auto missing = at.open(R"({"sketch":"sketch-9"})", u"sketch-9"_s);
    QCOMPARE(textOf(*missing, u"cuttingNote"_s), u"There is no sketch sketch-9."_s);
    QVERIFY(!shown(*missing, u"contourCheck"_s));
    QVERIFY(!in<QAbstractButton>(*missing, u"exportCutting"_s).isEnabled());

    const auto picked = at.project.query(u"edge_pick"_s, R"({"body":"extrude-1","edge":1,"chain":false})");
    const auto edge = QJsonDocument::fromJson(picked.value_or(QByteArray())).object()[u"edges"][0].toObject();
    QVERIFY(!edge.isEmpty());
    QVERIFY(runCommand(at.project, "add_fillet", R"({"part":"part-1","groups":[{"letter":"A","edges":[)" +
                                                     QJsonDocument(edge).toJson(QJsonDocument::Compact) + R"(]}],"sizeA":"2 mm"})"));
    QVERIFY(rebuilt(at.project));
    std::optional<QByteArray> round;
    const auto body = QJsonDocument::fromJson(at.project.query(u"export"_s).value_or(QByteArray())).object()[u"bodies"][0][u"id"].toString();
    for (int face = 1; face < 30 && !round; ++face) {
        const auto request = R"({"body":")" + body.toUtf8() + R"(","face":)" + QByteArray::number(face) + '}';
        QString reason;
        if (!at.project.takeCutting(request, &reason) && reason == u"Pick a flat face or a sketch."_s)
            round = request;
    }
    QVERIFY(round);
    auto curved = at.open(*round, u"round"_s);
    QCOMPARE(textOf(*curved, u"cuttingNote"_s), u"Pick a flat face or a sketch."_s);
    QVERIFY(!in<QAbstractButton>(*curved, u"exportCutting"_s).isEnabled());
}

// I1: DXF and SVG in the Export dialog with a face selected, Export for cutting in the menu of a face and of a sketch.
void CuttingDialogTest::waysIn() {
    Panel at({fourSquares()});
    StartWindow window(at.project, at.settings);
    window.resize(1280, 800);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QVERIFY(rebuilt(at.project));
    auto &mode = *window.findChild<ExportMode *>();
    mode.setCuttingWork(at.work);
    const auto top = faceOf(at.project, "extrude-1", 1600);
    QVERIFY(!top.body.empty());

    // Without a face, DXF is there but says what it needs.
    QVERIFY(dialogCame<ExportDialog>([&] { QTest::keyClick(&window, Qt::Key_E, Qt::ControlModifier); },
                                     [](ExportDialog &dialog) {
                                         auto &dxf = in<QAbstractButton>(dialog, u"format-dxf"_s);
                                         QVERIFY(!dxf.isEnabled());
                                         QVERIFY(dxf.toolTip().contains(u"select a flat face"_s));
                                     }));
    // With one, it goes on in the cutting dialog with SVG chosen.
    window.selection().set({top});
    QString title;
    inTheDialog<CuttingDialog>([&](CuttingDialog &dialog) {
        title = dialog.windowTitle();
        QVERIFY(in<QAbstractButton>(dialog, u"format-svg"_s).isChecked());
        QVERIFY(!in(dialog, u"DLG-EXPORT-02.E2"_s).isEnabled()); // DXF only
        QCOMPARE(textOf(dialog, u"contourCheck"_s), u"1 closed · 0 open"_s);
        QVERIFY(shown(dialog, u"contourTick"_s)); // E7: all closed
        in<QAbstractButton>(dialog, u"exportCutting"_s).click();
    });
    QVERIFY(windowHasKeys(window)); // again after the dialog before
    QVERIFY(dialogCame<ExportDialog>([&] { QTest::keyClick(&window, Qt::Key_E, Qt::ControlModifier); },
                                     [](ExportDialog &dialog) {
                                         auto &svg = in<QAbstractButton>(dialog, u"format-svg"_s);
                                         QVERIFY(svg.isEnabled());
                                         svg.click();
                                     }));
    QCOMPARE(title, u"Cutting file options"_s);
    const auto svg = contentsOf(at.path(u"panel-cut.svg"_s));
    QVERIFY(svg.startsWith("<?xml"));
    QVERIFY(svg.contains("width=\"40mm\""));

    // The menu of the face.
    auto &menus = *window.findChild<FaceMenu *>();
    QVERIFY(menus.showFor(top, {100, 100}));
    auto *forCutting = menus.menu()->findChild<QAction *>(u"exportForCutting"_s);
    QVERIFY(forCutting);
    QVERIFY(menus.menu()->findChild<QMenu *>(u"faceSteps"_s)); // the block's steps are in it too
    menus.menu()->close();
    bool came = false;
    inTheDialog<CuttingDialog>([&](CuttingDialog &dialog) {
        came = dialog.report().closed == 1;
        dialog.reject();
    });
    forCutting->trigger();
    QVERIFY(came);

    // The menu of a sketch in the model tree.
    auto *sketchMenu = window.findChild<ModelTree *>()->rowMenu(u"sketch-1"_s);
    QVERIFY(sketchMenu);
    auto *fromTree = sketchMenu->findChild<QAction *>(u"exportForCutting"_s);
    QVERIFY(fromTree);
    came = false;
    inTheDialog<CuttingDialog>([&](CuttingDialog &dialog) {
        came = dialog.report().closed == 2;
        dialog.reject();
    });
    fromTree->trigger();
    QTRY_VERIFY(came);
    delete sketchMenu;
}

// R-XCH-003 TC-2: a sketch that is selected alone offers DXF and SVG in the export dialog, which go on with the same options as its
// menu in the tree. With a second thing selected they are off, for a file has the lines of one source.
void CuttingDialogTest::aSelectedSketch() {
    Panel at({fourSquares(), panel()});
    StartWindow window(at.project, at.settings);
    window.resize(1280, 800);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QVERIFY(rebuilt(at.project));
    window.findChild<ExportMode *>()->setCuttingWork(at.work);
    // What the options are about, and how many contours they found.
    const auto optionsOf = [](const CuttingDialog &dialog) {
        QStringList texts;
        for (const auto *label : dialog.findChildren<QLabel *>())
            if (label->isVisibleTo(&dialog))
                texts << label->text();
        return texts;
    };

    QStringList fromMenu;
    const std::unique_ptr<QMenu> menu(window.findChild<ModelTree *>()->rowMenu(u"sketch-1"_s));
    QVERIFY(menu);
    inTheDialog<CuttingDialog>([&](CuttingDialog &dialog) {
        QCOMPARE(textOf(dialog, u"contourCheck"_s), u"2 closed · 2 open"_s);
        in<QAbstractButton>(dialog, u"format-dxf"_s).click();
        fromMenu = optionsOf(dialog);
        dialog.reject();
    });
    menu->findChild<QAction *>(u"exportForCutting"_s)->trigger();
    QTRY_VERIFY(!fromMenu.isEmpty());

    for (const auto &format : {u"dxf"_s, u"svg"_s}) {
        selectRows(window, {u"sketch-1"_s});
        QStringList fromSheet;
        inTheDialog<CuttingDialog>([&](CuttingDialog &dialog) {
            QVERIFY(in<QAbstractButton>(dialog, u"format-"_s + format).isChecked());
            in<QAbstractButton>(dialog, u"format-dxf"_s).click();
            fromSheet = optionsOf(dialog);
            dialog.reject();
        });
        QVERIFY(windowHasKeys(window));
        QVERIFY(dialogCame<ExportDialog>([&] { QTest::keyClick(&window, Qt::Key_E, Qt::ControlModifier); },
                                         [&](ExportDialog &dialog) {
                                             // As with a face, the other formats are for every body in the view.
                                             QCOMPARE(textOf(dialog, u"whatToExport"_s), u"Every visible body"_s);
                                             auto &button = in<QAbstractButton>(dialog, u"format-"_s + format);
                                             QVERIFY(button.isEnabled());
                                             QVERIFY(button.toolTip().contains(u"sketch"_s));
                                             button.click();
                                         }));
        QCOMPARE(fromSheet, fromMenu);
    }

    for (const auto &rows : {QStringList{u"sketch-1"_s, u"sketch-2"_s}, QStringList{u"sketch-1"_s, u"extrude-1"_s}}) {
        selectRows(window, rows);
        QCOMPARE(window.selection().items().size(), std::size_t(2));
        QVERIFY(windowHasKeys(window));
        QVERIFY(dialogCame<ExportDialog>([&] { QTest::keyClick(&window, Qt::Key_E, Qt::ControlModifier); },
                                         [&](ExportDialog &dialog) {
                                             QVERIFY(!in<QAbstractButton>(dialog, u"format-dxf"_s).isEnabled());
                                             QVERIFY(!in<QAbstractButton>(dialog, u"format-svg"_s).isEnabled());
                                             QCOMPARE(textOf(dialog, u"whatToExport"_s),
                                                      rows.contains(u"extrude-1"_s) ? u"1 body · Block"_s : u"Every visible body"_s);
                                         }));
    }
}

// A project that has nothing but a sketch: the dialog says what can be exported, instead of that there is nothing.
void CuttingDialogTest::aSketchWithoutABody() {
    Panel at({});
    QVERIFY(runCommand(at.project, "delete_feature", R"({"feature":"extrude-1"})"));
    QVERIFY(addSketch(at.project, fourSquares()));
    StartWindow window(at.project, at.settings);
    window.resize(1280, 800);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QVERIFY(rebuilt(at.project));
    window.findChild<ExportMode *>()->setCuttingWork(at.work);
    selectRows(window, {u"sketch-1"_s});
    bool came = false;
    inTheDialog<CuttingDialog>([&](CuttingDialog &dialog) {
        came = dialog.report().closed == 2;
        dialog.reject();
    });
    QVERIFY(windowHasKeys(window));
    QVERIFY(dialogCame<ExportDialog>([&] { QTest::keyClick(&window, Qt::Key_E, Qt::ControlModifier); },
                                     [](ExportDialog &dialog) {
                                         QCOMPARE(textOf(dialog, u"nothingToExport"_s),
                                                  u"There's no body to export. DXF and SVG save the lines of what you selected"_s);
                                         QVERIFY(!in<QAbstractButton>(dialog, u"exportFiles"_s).isEnabled());
                                         in<QAbstractButton>(dialog, u"format-dxf"_s).click();
                                     }));
    QVERIFY(came);
}

QTEST_MAIN(CuttingDialogTest)
#include "cutting_dialog_test.moc"
