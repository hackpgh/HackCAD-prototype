// The full-size template of a turned part (R-WOOD-014): its PDF read back, its dialog DLG-WOOD-02 with the reminder, and the ways to it.
#include "dialogs.h"
#include "drawing_window.h"
#include "page_printing.h"
#include "pdf_reader.h"
#include "selection.h"
#include "table_leg.h"
#include "turning_template_dialog.h"
#include "turning_template_drawing.h"

#include <QAccessible>
#include <QAction>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QPrinter>
#include <QPushButton>
#include <QTableWidget>
#include <QTemporaryDir>

class TurningTemplateTest : public QObject {
    Q_OBJECT
private slots:
    void pdfIsAtFullSize();
    void tableHasTheStations();
    void remindsOfActualSizeEveryTime();
    void cancelledReminderPrintsNothing();
    void printerGetsTheSameDrawing();
    void aPrinterThatRefuses();
    void aFileThatCannotBeWritten();
    void tooWideForThePaper();
    void waysIn();
};

namespace {

// The window with a turned leg, whose template goes to a folder of its own and to no printer.
struct Lathe : AppWindow {
    explicit Lathe(bool (*make)(Project &) = &table_leg::turned) : AppWindow({}, u"woodworking"_s) {
        isMade = make(project);
        drawingOf(*this).setTemplateWork({.askFile = [this](QWidget &, const QString &name) {
                                              suggested = name;
                                              return file;
                                          },
                                          .print = [this](QWidget &, const QList<PaperPage> &pages, const QString &title) {
                                              printed << pages.size();
                                              titles << title;
                                              return takesIt;
                                          }});
    }
    void inTemplate(const std::function<void()> &open, const std::function<void(TurningTemplateDialog &)> &act) {
        inTheDialog<TurningTemplateDialog>([&act](TurningTemplateDialog &dialog) {
            QTRY_VERIFY_WITH_TIMEOUT(!dialog.isReading(), 20000);
            act(dialog);
            dialog.reject();
        });
        open();
        QCoreApplication::processEvents();
    }
    void inTemplate(const std::function<void(TurningTemplateDialog &)> &act) {
        inTemplate([this] { drawingOf(*this).openTemplate(); }, act);
    }
    QTemporaryDir folder;
    QString file = QDir(folder.path()).filePath(u"leg.pdf"_s), suggested;
    QList<qsizetype> printed;
    QStringList titles;
    bool takesIt = true, isMade = false;
};

pdf::File readBack(const QString &path) {
    QFile written(path);
    return pdf::File(written.open(QIODevice::ReadOnly) ? written.readAll() : QByteArray());
}

// A printer may write a space as another empty letter.
QStringList simple(QStringList words) {
    for (auto &word : words)
        word = word.simplified();
    return words;
}

// Where the marks of the stations of this diameter are, along the page: solid upright strokes that reach past the outline.
QList<double> uprights(const pdf::Page &page, double x, double off) {
    QList<double> found;
    for (const auto &stroke : page.strokes)
        if (std::abs(stroke.line.dx()) < 1e-3 && stroke.line.length() > 30 && std::abs(stroke.line.x1() - x) < off)
            found << stroke.line.x1();
    return found;
}

// The sides of the check square: two level and two upright strokes of exactly an inch, thinner than an outline.
int sidesOfAnInch(const pdf::Page &page) {
    int sides = 0;
    for (const auto &stroke : pdf::ofLength(page, 25.4, 0.0254)) // 72 pt ± 0.1 %
        sides += std::abs(stroke.width - 0.35) < 0.01 && (std::abs(stroke.line.dx()) < 1e-3 || std::abs(stroke.line.dy()) < 1e-3) ? 1 : 0;
    return sides;
}

// The buttons of the drawing toolbar for the template.
qsizetype buttonsOf(AppWindow &app) { return app.find<QAction>(u"drawing-turning-template"_s)->associatedObjects().size(); }

} // namespace

// R-WOOD-014 TC-1: C1, C2, C3
void TurningTemplateTest::pdfIsAtFullSize() {
    Lathe app;
    QVERIFY(app.isMade);
    app.inTemplate([](TurningTemplateDialog &) { pressInDialog(u"saveTemplate"_s); });
    QVERIFY2(app.suggested.endsWith(u"Leg turning template.pdf"_s), qPrintable(app.suggested));
    const auto file = readBack(app.file);
    QCOMPARE(file.problems, QStringList());
    QCOMPARE(file.pages.size(), 2);
    for (const auto &page : file.pages) {
        QVERIFY2(std::abs(page.size.width() - 279.4) < 0.1 && std::abs(page.size.height() - 215.9) < 0.1, qPrintable(QString::number(page.size.width())));
        QCOMPARE(sidesOfAnInch(page), 4);
        QVERIFY(page.words.contains(u"This square is 1 in"_s));
    }
    QVERIFY(file.pages[0].words.contains(u"page 1 of 2"_s));
    QVERIFY(file.pages[1].words.contains(u"page 2 of 2"_s));
    // A place of the leg is as far from the margin as from where its page begins: 0 on page 1, 9 1/2 in on page 2.
    const auto first = uprights(file.pages[0], (0.5 + 5.5) * 25.4, 0.05), second = uprights(file.pages[0], (0.5 + 7.5) * 25.4, 0.05);
    QVERIFY(!first.isEmpty());
    QVERIFY(!second.isEmpty());
    QVERIFY(std::abs((second.first() - first.first()) / pdf::MM - 144) < 0.1);
    QVERIFY(!uprights(file.pages[1], (0.5 + 17 - 9.5) * 25.4, 0.05).isEmpty());
    QVERIFY(file.catalogue().contains("/PrintScaling /None"));
}

// R-WOOD-014 TC-2: C4, as the dialog and the file show it
void TurningTemplateTest::tableHasTheStations() {
    Lathe app;
    QVERIFY(app.isMade);
    app.inTemplate([](TurningTemplateDialog &dialog) {
        const auto &table = in<QTableWidget>(dialog, u"DLG-WOOD-02.E3"_s);
        QCOMPARE(table.rowCount(), 5);
        QCOMPARE(table.horizontalHeaderItem(0)->text(), u"Station"_s);
        QCOMPARE(table.horizontalHeaderItem(1)->text(), u"From the top, in"_s);
        QCOMPARE(table.horizontalHeaderItem(2)->text(), u"Diameter, in"_s);
        QCOMPARE(table.item(1, 0)->text(), u"2"_s);
        QCOMPARE(table.item(1, 1)->text(), u"6 1/2"_s);
        QCOMPARE(table.item(1, 2)->text(), u"Ø1 1/2"_s);
        QCOMPARE(in<QLabel>(dialog, u"templatePages"_s).text(), u"2 pages"_s);
        pressInDialog(u"saveTemplate"_s);
    });
    QStringList words;
    for (const auto &page : readBack(app.file).pages)
        words << page.words;
    QVERIFY2(words.contains(u"6 1/2"_s) && words.contains(u"Ø1 1/2"_s), qPrintable(words.join(u'|')));
}

// R-WOOD-014 TC-3: C5
void TurningTemplateTest::remindsOfActualSizeEveryTime() {
    Lathe app;
    QVERIFY(app.isMade);
    app.inTemplate([&app](TurningTemplateDialog &) {
        for (int time = 1; time <= 2; ++time) {
            const auto before = app.printed.size();
            Answers answers({u"Continue"_s});
            pressInDialog(u"printTemplate"_s);
            QCOMPARE(answers.asked, QStringList{u"DLG-WOOD-02.S1"_s});
            QCOMPARE(answers.said.first(), u"In the print window choose Actual size, not Fit to page. Then measure the 1 in square."_s);
            QCOMPARE(app.printed.size(), before + 1);
        }
    });
    QCOMPARE(app.printed, (QList<qsizetype>{2, 2}));
    QCOMPARE(app.titles.first(), u"Leg turning template"_s);
}

void TurningTemplateTest::cancelledReminderPrintsNothing() {
    Lathe app;
    QVERIFY(app.isMade);
    app.inTemplate([](TurningTemplateDialog &) {
        const Answers answers({u"Cancel"_s});
        pressInDialog(u"printTemplate"_s);
        QVERIFY(answers.allUsed());
    });
    QVERIFY(app.printed.isEmpty());
}

// R-WOOD-014 C6: what a printer gets has the same strokes and words as the saved file
void TurningTemplateTest::printerGetsTheSameDrawing() {
    Lathe app;
    QVERIFY(app.isMade);
    const auto text = app.project.query(u"turning_template"_s, R"({"body":"stock_cut-1","paper":"Letter"})").value_or(QByteArray());
    const auto pages = TurningTemplateDrawing::pages(QJsonDocument::fromJson(text).object());
    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(app.file);
    setUpPrinter(printer, pages, u"Leg"_s);
    QVERIFY(drawOn(printer, pages));
    const auto paper = readBack(app.file), file = pdf::File(pagesToPdf(pages, u"Leg"_s));
    QCOMPARE(paper.pages.size(), 2);
    for (qsizetype i = 0; i < 2; ++i) {
        const auto &one = paper.pages[i], &other = file.pages[i];
        QVERIFY(std::abs(one.size.width() - other.size.width()) < 0.2 && std::abs(one.size.height() - other.size.height()) < 0.2);
        QCOMPARE(simple(one.words), simple(other.words));
        QCOMPARE(one.strokes.size(), other.strokes.size());
        for (qsizetype n = 0; n < one.strokes.size(); ++n)
            QVERIFY2(QLineF(one.strokes[n].line.p1(), other.strokes[n].line.p1()).length() < 0.1 &&
                         QLineF(one.strokes[n].line.p2(), other.strokes[n].line.p2()).length() < 0.1,
                     qPrintable(u"stroke %1 of page %2"_s.arg(n).arg(i + 1)));
    }
}

void TurningTemplateTest::aPrinterThatRefuses() {
    Lathe app;
    QVERIFY(app.isMade);
    app.takesIt = false;
    app.inTemplate([](TurningTemplateDialog &dialog) {
        const Answers answers({u"Continue"_s});
        pressInDialog(u"printTemplate"_s);
        QCOMPARE(in<QLabel>(dialog, u"templateProblem"_s).text(), u"The printer did not take the template. Save it as a PDF and print that"_s);
        QVERIFY(in(dialog, u"templateProblem"_s).isVisible());
    });
}

void TurningTemplateTest::aFileThatCannotBeWritten() {
    Lathe app;
    QVERIFY(app.isMade);
    app.file = QDir(app.folder.path()).filePath(u"taken.pdf"_s);
    QVERIFY(QDir().mkpath(app.file));
    app.inTemplate([](TurningTemplateDialog &dialog) {
        pressInDialog(u"saveTemplate"_s);
        QVERIFY(dialog.isVisible());
        QVERIFY(dialog.written().isEmpty());
        QCOMPARE(in<QLabel>(dialog, u"templateProblem"_s).text(), u"Close taken.pdf in the other program, or save under another name"_s);
    });
}

void TurningTemplateTest::tooWideForThePaper() {
    Lathe app([](Project &project) {
        return table_leg::blank(project, 7) && table_leg::start(project) && table_leg::draw(project, {{0, 0}, {3.4, 0}, {3.4, 18.25}, {0, 18.25}}) &&
               table_leg::run(project, u"add_turning"_s, {{u"sketch"_s, u"sketch-1"_s}}) && project.waitForRebuild();
    });
    QVERIFY(app.isMade);
    app.inTemplate([](TurningTemplateDialog &dialog) {
        QCOMPARE(in<QLabel>(dialog, u"templateProblem"_s).text(), u"This part is too wide for Letter paper. Choose Tabloid"_s);
        QVERIFY(!in(dialog, u"printTemplate"_s).isEnabled());
        in<QComboBox>(dialog, u"templatePaper"_s).setCurrentIndex(1);
        QTRY_VERIFY_WITH_TIMEOUT(!dialog.isReading(), 20000);
        QVERIFY(!in(dialog, u"templateProblem"_s).isVisible());
        QVERIFY(in(dialog, u"printTemplate"_s).isEnabled());
    });
}

// DLG-WOOD-02 I1: select the turned part, Drawing, Turning template
void TurningTemplateTest::waysIn() {
    AppWindow plain({}, u"woodworking"_s);
    QVERIFY(table_leg::profile(plain.project));
    plain.window.frame().setWorkspace(WorkspaceFrame::Drawing);
    QCOMPARE(buttonsOf(plain), 0);
    drawingOf(plain).openTemplate();
    QCOMPARE(drawingOf(plain).hint().value_or(QString()), u"There is no turned part yet: draw one with Turning profile in Model"_s);

    Lathe app;
    QVERIFY(app.isMade);
    app.window.selection().set({{.body = "stock_cut-1", .kind = render::Kind::body}});
    app.window.frame().setWorkspace(WorkspaceFrame::Drawing);
    QCOMPARE(buttonsOf(app), 1);
    bool came = false;
    app.inTemplate([&app] { app.find<QAction>(u"drawing-turning-template"_s)->trigger(); },
                   [&came](TurningTemplateDialog &dialog) {
                       came = true;
                       QCOMPARE(in<QTableWidget>(dialog, u"DLG-WOOD-02.E3"_s).rowCount(), 5);
                   });
    QVERIFY(came);
}

QTEST_MAIN(TurningTemplateTest)
#include "turning_template_test.moc"
