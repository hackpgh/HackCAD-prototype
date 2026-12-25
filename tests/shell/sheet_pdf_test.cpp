// The PDF of drawing sheets (R-XCH-009), read back, and its options DLG-EXPORT-03 with the ways to them.
#include "../core/drawing_parts.h"
#include "dialogs.h"
#include "drawing_window.h"
#include "export_mode.h"
#include "pdf_dialog.h"
#include "pdf_reader.h"
#include "sheet_import.h"
#include "sheet_pdf.h"
#include "tool_register.h"

#include <QAction>
#include <QDir>
#include <QFile>
#include <QHashFunctions>
#include <QJsonArray>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QScopeGuard>
#include <QTemporaryDir>

class SheetPdfTest : public QObject {
    Q_OBJECT
private slots:
    void pagesAreAsLargeAsTheirSheets();
    void wordsAndLinesStayWhatTheyAre();
    void sameSheetsGiveTheSameFile();
    void sectionsAndDetailsAreInIt();
    void dialogShowsAndWritesThePages();
    void oneSheetAlone();
    void lostDimensionsAreLeftOut();
    void aFileThatCannotBeWritten();
    void withoutASheet();
    void waysIn();
};

namespace {

QJsonObject sheetOf(Project &project, const QString &id) {
    const auto args = QJsonDocument(QJsonObject{{u"sheet"_s, id}, {u"exported"_s, true}}).toJson(QJsonDocument::Compact);
    return QJsonDocument::fromJson(project.query(u"sheet"_s, args).value_or(QByteArray())).object();
}

// The plate of a test with two equal corners of 6, driven by r_corner, and a hole whose sides are hidden from the front.
std::vector<std::string> plateWithCorners() {
    auto work = drawings::plate_with_hole();
    work.push_back(commands::make("add_parameter", R"({"name":"r_corner","formula":"6 mm","kind":"length"})"));
    work.push_back(commands::make("add_fillet", R"({"part":"part-1","groups":[{"letter":"A","edges":[)"
                                                R"({"feature":"extrude-1","path":"extrude-1/line-1/side+extrude-1/line-2/side"},)"
                                                R"({"feature":"extrude-1","path":"extrude-1/line-2/side+extrude-1/line-3/side"}]}],"sizeA":"r_corner"})"));
    return work;
}

bool import(Drawing &app) {
    drawingOf(app).sheetImport()->start();
    return QTest::qWaitFor([&] { return !drawingOf(app).sheetImport()->isRunning() && !app.page().isReading(); }, 20000);
}

// A drawing whose PDF goes to a folder of its own.
struct Exported : Drawing {
    explicit Exported(const std::vector<std::string> &commands) : Drawing(commands) {
        ways().setPdfWork({.askFile = [this](QWidget &, const QString &name) {
            suggested = name;
            return file;
        }});
    }
    ExportMode &ways() { return *window.frame().modes().find<ExportMode>(); }
    // Opens the options as `open` does, waits for the pages, and does something there.
    void inOptions(const std::function<void()> &open, const std::function<void(PdfDialog &)> &act) {
        inTheDialog<PdfDialog>([&act](PdfDialog &dialog) {
            QTRY_VERIFY_WITH_TIMEOUT(!dialog.isReading() && (in(dialog, u"DLG-EXPORT-03.E4"_s).isEnabled() || dialog.findChild<QWidget *>(u"newDrawing"_s)), 20000);
            act(dialog);
        });
        open();
        QCoreApplication::processEvents();
    }
    void inOptions(const std::function<void(PdfDialog &)> &act) {
        inOptions([this] { ways().openPdf(); }, act);
    }
    pdf::File read() const {
        QFile written(file);
        return pdf::File(written.open(QIODevice::ReadOnly) ? written.readAll() : QByteArray());
    }
    QTemporaryDir folder;
    QString file = QDir(folder.path()).filePath(u"plate.pdf"_s), suggested;
};

} // namespace

// R-XCH-009 TC-1: C1, C2, C3, V1
void SheetPdfTest::pagesAreAsLargeAsTheirSheets() {
    Drawing app(drawings::router_table());
    QVERIFY(app.isMade);
    QVERIFY(runWritten(app.project, commands::part("Bar")));
    QVERIFY(runWritten(app.project, commands::extrude("part-2", 100, 20, 5)));
    QVERIFY(app.project.waitForRebuild());
    QVERIFY(runCommand(app.project, "add_sheet", R"({"parts":["part-2"],"size":"Letter","portrait":true,"projection":"third","layout":"plain",)"
                                                 R"("scale":1,"views":[{"kind":"top","x":105,"y":180}]})"));
    QVERIFY(runCommand(app.project, "add_sheet", R"({"parts":["part-1"],"size":"Tabloid","projection":"third","layout":"plain",)"
                                                 R"("scale":0.25,"views":[{"kind":"top","x":130,"y":180}]})"));
    const pdf::File file(sheetsToPdf({sheetOf(app.project, u"sheet-2"_s), sheetOf(app.project, u"sheet-3"_s)}, u"Table"_s));
    QCOMPARE(file.problems, QStringList());
    QCOMPARE(file.pages.size(), 2);
    const auto &letter = file.pages[0], &tabloid = file.pages[1];
    QVERIFY2(std::abs(letter.size.width() - 215.9) < 0.1 && std::abs(letter.size.height() - 279.4) < 0.1, qPrintable(QString::number(letter.size.width())));
    QVERIFY(std::abs(tabloid.size.width() - 431.8) < 0.1 && std::abs(tabloid.size.height() - 279.4) < 0.1);
    QVERIFY(pdf::ofLength(letter, 100, 0.1).size() >= 2);
    QVERIFY(pdf::ofLength(tabloid, 127, 0.1).size() >= 2);
    const auto edge = pdf::ofLength(letter, 100, 0.1).first().line;
    QVERIFY2(std::abs(edge.center().x() - 105) < 0.1, "where it is on the sheet");
    QVERIFY(!file.has("/Subtype /Image"));
}

// R-XCH-009 TC-2: C4 to C7; as built, "Ø22 H7" is typed into the title block, since a sheet has no notes yet
void SheetPdfTest::wordsAndLinesStayWhatTheyAre() {
    Drawing app(plateWithCorners());
    QVERIFY(app.isMade);
    app.settings.setDimensionStyle(DimensionStyle::Guided);
    QVERIFY(runCommand(app.project, "set_title_cell", R"({"sheet":"sheet-1","cell":"part","text":"Ø22 H7"})"));
    QVERIFY(hasRead(app.page()) && import(app));
    QVERIFY(runCommand(app.project, "add_sheet", R"({"parts":["part-1"],"size":"A4","projection":"third","layout":"plain",)"
                                                 R"("scale":0.25,"views":[{"kind":"front","x":100,"y":80}]})"));
    QVERIFY(runCommand(app.project, "add_sheet", R"({"parts":["part-1"],"size":"A4","projection":"third","layout":"plain",)"
                                                 R"("scale":1,"views":[{"kind":"front","x":100,"y":80}]})"));
    const pdf::File file(sheetsToPdf({sheetOf(app.project, u"sheet-1"_s), sheetOf(app.project, u"sheet-2"_s), sheetOf(app.project, u"sheet-3"_s)}, u"Plate"_s));
    QCOMPARE(file.problems, QStringList());
    QCOMPARE(file.pages.size(), 3);
    const auto [used, embedded] = file.fonts();
    QVERIFY(used > 0);
    QCOMPARE(embedded, used);
    const auto &words = file.pages[0].words;
    QVERIFY2(words.contains(u"Ø22 H7"_s), qPrintable(words.join(u" | "_s)));
    QVERIFY2(words.contains(u"2X R6"_s), qPrintable(words.join(u" | "_s)));
    QVERIFY(words.filter(u"r_corner"_s).isEmpty());
    for (const auto &page : file.pages) // a sign without a letter, as the colon that some fonts have between figures, is not found
        QVERIFY2(page.words.filter(u"?"_s).isEmpty(), qPrintable(page.words.join(u" | "_s)));
    QVERIFY(words.contains(u"1:2"_s));
    QVERIFY(file.catalogue().contains("/ViewerPreferences << /PrintScaling /None >>"));
    // The edges 60 long seen from the front, and the sides of the hole 10 deep, at 1:4 and at 1:1.
    const auto edgeAt = [&](int page, double scale) { return pdf::ofLength(file.pages[page], 60 * scale, 0.1).value(0); };
    const auto sideAt = [&](int page, double scale) {
        for (const auto &one : pdf::ofLength(file.pages[page], 10 * scale, 0.1))
            if (one.dashed)
                return one;
        return pdf::Stroke{};
    };
    const auto quarter = edgeAt(1, 0.25), whole = edgeAt(2, 1);
    QVERIFY(whole.width > 0.3 && !whole.dashed && !quarter.dashed);
    QVERIFY(std::abs(quarter.width - whole.width) < 0.001);
    QVERIFY(sideAt(2, 1).dashed && sideAt(1, 0.25).dashed);
    QVERIFY(std::abs(sideAt(1, 0.25).width - sideAt(2, 1).width) < 0.001);
}

// A-XCH-1 K2
void SheetPdfTest::sameSheetsGiveTheSameFile() {
    Drawing app(drawings::plate_with_hole());
    QVERIFY(app.isMade);
    QVERIFY(runCommand(app.project, "set_title_cell", R"({"sheet":"sheet-1","cell":"material","text":"鉄 Ж שלום ไทย 한국"})")); // several fonts
    const auto sheet = sheetOf(app.project, u"sheet-1"_s);
    const auto first = sheetsToPdf({sheet, sheet}, u"Plate & co"_s);
    QTest::qWait(1100); // a file with the time in it would be another one
    QHashSeed::setDeterministicGlobalSeed(); // as another run of the app has another order of its hashes
    const auto restore = qScopeGuard([] { QHashSeed::resetRandomGlobalSeed(); });
    QCOMPARE(sheetsToPdf({sheet, sheet}, u"Plate & co"_s), first);
    QVERIFY(sheetsToPdf({sheet}, u"Plate & co"_s) != first);
    QVERIFY(!first.contains("/CreationDate") && !first.contains("CreateDate"));
    QVERIFY(first.contains("Plate &amp; co"));
}

// R-DRW-006, R-DRW-007: the cut with its hatching and the detail go into the PDF as they are on the sheet.
void SheetPdfTest::sectionsAndDetailsAreInIt() {
    Drawing app(drawings::plate_with_hole());
    QVERIFY(app.isMade);
    const pdf::File before(sheetsToPdf({sheetOf(app.project, u"sheet-1"_s)}, u"Plate"_s));
    app.find<QAction>(u"drawing-section"_s)->trigger();
    QVERIFY(app.isSettled());
    QVERIFY(app.click({80, 150}) && app.click({120, 150}) && app.click({100, 185}));
    QTRY_VERIFY_WITH_TIMEOUT(app.paper().kinds().filter(u"section-"_s).size() == 1, 20000);
    app.find<QAction>(u"drawing-detail"_s)->trigger();
    QVERIFY(app.isSettled());
    QVERIFY(app.click({100, 150}) && app.click({104, 150}) && app.click({170, 100}));
    QTRY_VERIFY_WITH_TIMEOUT(app.paper().kinds().filter(u"detail-"_s).size() == 1, 20000);
    const pdf::File file(sheetsToPdf({sheetOf(app.project, u"sheet-1"_s)}, u"Plate"_s));
    const auto words = file.pages.value(0).words;
    QVERIFY2(!words.filter(u"A-A"_s).isEmpty(), qPrintable(words.join(u" | "_s)));
    QVERIFY(!words.filter(u"1:1"_s).isEmpty());
    QVERIFY(file.pages[0].strokes.size() > before.pages[0].strokes.size() + 4);
}

// DLG-EXPORT-03 E1, E2, E4, A1
void SheetPdfTest::dialogShowsAndWritesThePages() {
    Exported app(drawings::plate_with_hole());
    QVERIFY(app.isMade);
    QVERIFY(runWritten(app.project, commands::make("add_sheet", R"({"parts":["part-1"],"size":"Letter","projection":"third","layout":"plain",)"
                                                            R"("scale":0.25,"views":[{"kind":"top","x":100,"y":120}]})")));
    app.inOptions([&](PdfDialog &dialog) {
        QVERIFY(in<QRadioButton>(dialog, u"allSheets"_s).isChecked());
        QCOMPARE(in<QLabel>(dialog, u"pageNumber"_s).text(), u"Page 1 of 2"_s);
        QCOMPARE(in<QLabel>(dialog, u"pageScale"_s).text(), u"1:2 on A4"_s);
        QVERIFY(!in(dialog, u"pageBack"_s).isEnabled());
        in<QPushButton>(dialog, u"pageOn"_s).click();
        QCOMPARE(in<QLabel>(dialog, u"pageScale"_s).text(), u"1:4 on Letter"_s);
        QCOMPARE(dialog.said(), u"Page 2 of 2, 1:4 on Letter"_s);
        QVERIFY(!in(dialog, u"pageOn"_s).isEnabled());
        QCOMPARE(in<QLabel>(dialog, u"DLG-EXPORT-03.E3"_s).text(), u"Print at Actual size to keep the scale"_s);
        QVERIFY(!in(dialog, u"dimensionsToReview"_s).isVisible() && !in(dialog, u"pdfProblem"_s).isVisible());
        pressInDialog(u"DLG-EXPORT-03.E4"_s);
    });
    QVERIFY2(app.suggested.endsWith(u".pdf"_s), qPrintable(app.suggested));
    const auto file = app.read();
    QCOMPARE(file.pages.size(), 2);
    QVERIFY(std::abs(file.pages[0].size.width() - 297) < 0.1 && std::abs(file.pages[1].size.width() - 279.4) < 0.1);
}

// DLG-EXPORT-03 E1
void SheetPdfTest::oneSheetAlone() {
    Exported app(drawings::plate_with_hole());
    QVERIFY(app.isMade);
    QVERIFY(runWritten(app.project, commands::make("add_sheet", R"({"parts":["part-1"],"size":"Letter","projection":"third","layout":"plain",)"
                                                            R"("scale":0.25,"views":[{"kind":"top","x":100,"y":120}]})")));
    app.page().openSheet(u"sheet-2"_s);
    QVERIFY(hasRead(app.page()));
    app.file.chop(4); // the suffix, which the dialog adds
    app.inOptions([&](PdfDialog &dialog) {
        in<QRadioButton>(dialog, u"thisSheet"_s).click();
        QCOMPARE(in<QLabel>(dialog, u"pageNumber"_s).text(), u"Page 1 of 1"_s);
        QCOMPARE(in<QLabel>(dialog, u"pageScale"_s).text(), u"1:4 on Letter"_s);
        pressInDialog(u"DLG-EXPORT-03.E4"_s);
    });
    app.file += u".pdf"_s;
    QCOMPARE(app.read().pages.size(), 1);
    QVERIFY2(app.suggested.contains(u"Sheet 2"_s), qPrintable(app.suggested));
}

// DLG-EXPORT-03 S2; R-DRW-004 C4
void SheetPdfTest::lostDimensionsAreLeftOut() {
    Exported app(drawings::plate_with_hole());
    QVERIFY(app.isMade && import(app));
    QVERIFY(runCommand(app.project, "suppress_steps", R"({"features":["hole-1"],"suppressed":true})"));
    QVERIFY(app.project.waitForRebuild() && hasRead(app.page()));
    PdfDialog::Dimension shown;
    app.inOptions([&](PdfDialog &dialog) {
        const auto words = in<QLabel>(dialog, u"lostDimensions"_s).text();
        QVERIFY2(words.contains(u"a look"_s), qPrintable(words));
        QVERIFY(in(dialog, u"dimensionsToReview"_s).isVisible());
        pressInDialog(u"DLG-EXPORT-03.E4"_s); // still possible
    });
    const auto all = app.read().pages.value(0).words;
    QVERIFY(!all.isEmpty());
    QVERIFY2(all.filter(u"Ø8"_s).isEmpty(), qPrintable(all.join(u" | "_s)));
    app.inOptions([&](PdfDialog &dialog) {
        pressInDialog(u"showDimension"_s);
        shown = dialog.toShow();
    });
    QVERIFY(!shown.id.isEmpty());
    QTRY_COMPARE_WITH_TIMEOUT(app.paper().selectedDimension(), shown.id, 20000);
}

// DLG-EXPORT-03 S3
void SheetPdfTest::aFileThatCannotBeWritten() {
    Exported app(drawings::plate_with_hole());
    QVERIFY(app.isMade);
    const auto good = app.file;
    QVERIFY(QDir(app.folder.path()).mkdir(u"taken.pdf"_s)); // a folder has the name: nothing can replace it, on any system
    app.file = QDir(app.folder.path()).filePath(u"taken.pdf"_s);
    app.inOptions([&](PdfDialog &dialog) {
        pressInDialog(u"DLG-EXPORT-03.E4"_s);
        QVERIFY(dialog.isVisible() && dialog.written().isEmpty());
        QCOMPARE(in<QLabel>(dialog, u"pdfProblem"_s).text(), u"Close taken.pdf in the other program, or save under another name"_s);
        const auto &problem = in(dialog, u"pdfProblem"_s); // seen without scrolling, and said
        QTRY_COMPARE(problem.visibleRegion().boundingRect().size(), problem.size());
        QCOMPARE(dialog.said(), in<QLabel>(dialog, u"pdfProblem"_s).text());
        app.file = QDir(app.folder.path()).filePath(u"missing/plate.pdf"_s);
        pressInDialog(u"DLG-EXPORT-03.E4"_s);
        QCOMPARE(in<QLabel>(dialog, u"pdfProblem"_s).text(), u"Nothing can be saved in missing. Choose another folder"_s);
        app.file = good;
        pressInDialog(u"DLG-EXPORT-03.E4"_s);
        QVERIFY(!dialog.isVisible());
    });
    QCOMPARE(app.read().pages.size(), 1);
}

// DLG-EXPORT-03 S1
void SheetPdfTest::withoutASheet() {
    Exported app(drawings::plate_with_hole());
    QVERIFY(app.isMade && runCommand(app.project, "delete_sheet", R"({"sheet":"sheet-1"})"));
    app.window.frame().setWorkspace(WorkspaceFrame::Model);
    app.inOptions([&](PdfDialog &dialog) {
        QCOMPARE(in<QLabel>(dialog, u"noDrawing"_s).text(), u"There's no drawing yet"_s);
        QVERIFY(!in(dialog, u"DLG-EXPORT-03.E4"_s).isEnabled());
        pressInDialog(u"newDrawing"_s);
        QVERIFY(dialog.wantsNewSheet());
    });
    QCOMPARE(app.window.frame().workspace(), WorkspaceFrame::Drawing);
    QTRY_VERIFY(app.find(u"DLG-DRAW-01"_s));
    app.find<QDialog>(u"DLG-DRAW-01"_s)->reject();
}

// DLG-EXPORT-03 I1, SCR-DRAW-01 E4, I8
void SheetPdfTest::waysIn() {
    Exported app(drawings::plate_with_hole());
    QVERIFY(app.isMade);
    int came = 0;
    const auto count = [&](PdfDialog &dialog) {
        ++came;
        dialog.reject();
    };
    app.inOptions([&] { app.find<QAction>(u"drawing-export"_s)->trigger(); }, count);
    QCOMPARE(came, 1);
    app.inOptions([&] { app.find<QAction>(u"fileExport"_s)->trigger(); }, count);
    QCOMPARE(came, 2);
    app.inOptions([&] { app.ways().useEntry(u"exportPdf"_s); }, count);
    QCOMPARE(came, 3);
    app.window.frame().setWorkspace(WorkspaceFrame::Model);
    inTheDialog<ExportDialog>([&](ExportDialog &) {
        inTheDialog<PdfDialog>(count);
        pressInDialog(u"format-pdf"_s);
    });
    app.find<QAction>(u"fileExport"_s)->trigger();
    QTRY_COMPARE(came, 4);
}

QTEST_MAIN(SheetPdfTest)
#include "sheet_pdf_test.moc"
