// The printed plans (R-WOOD-019): the dialog DLG-WOOD-03 with its choice, order and warning, its PDF read back, and the ways to it.
#include "bookshelf.h"
#include "dialogs.h"
#include "drawing_window.h"
#include "pdf_reader.h"
#include "plan_set_dialog.h"
#include "plan_thumbnails.h"
#include "sketch_command.h"
#include "steady_scroll_area.h"

#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QPushButton>
#include <QScrollBar>
#include <QTemporaryDir>

class PlanSetTest : public QObject {
    Q_OBJECT
private slots:
    void theBookshelf();
    void warnsAndExports();
    void theTemplateIsAtFullSize();
    void theChoiceIsKeptWithTheProject();
    void cancelChangesNothing();
    void openedWhileTheModelIsRebuilt();
    void keysMoveASheet();
    void lookFirst();
    void theOrderFromTestFit();
    void onlyWhatIsPlaced();
    void nothingToPrint();
    void aFileThatCannotBeWritten();
    void waysIn();
};

namespace {

// The window with a model; the PDF goes to a folder of its own.
struct Shop : AppWindow {
    explicit Shop(const std::function<bool(Project &)> &make, const QString &type = u"woodworking"_s) : AppWindow({}, type) {
        isMade = make(project);
        drawingOf(*this).setPlansFile([this](QWidget &, const QString &name) {
            suggested = name;
            return file;
        });
    }
    void inPlans(const std::function<void(PlanSetDialog &)> &act, const std::function<void()> &open = {}) {
        bool came = false;
        inTheDialog<PlanSetDialog>([&](PlanSetDialog &dialog) {
            came = true;
            dialog.setAttribute(Qt::WA_DeleteOnClose, false); // it is looked at after it has closed
            QTRY_VERIFY_WITH_TIMEOUT(!dialog.isWorking(), 60000);
            act(dialog);
            dialog.reject();
            dialog.deleteLater();
        });
        if (open)
            open();
        else
            drawingOf(*this).openPlans();
        QTRY_VERIFY(came);
        QCoreApplication::processEvents();
    }
    QTemporaryDir folder;
    QString file = QDir(folder.path()).filePath(u"plans.pdf"_s), suggested;
    bool isMade = false;
};

pdf::File readBack(const QString &path) {
    QFile written(path);
    return pdf::File(written.open(QIODevice::ReadOnly) ? written.readAll() : QByteArray());
}

bool settled(const PlanSetDialog &dialog) {
    return QTest::qWaitFor([&] { return !dialog.isWorking(); }, 60000);
}
bool save(const PlanSetDialog &dialog) {
    pressInDialog(u"DLG-WOOD-03.E5"_s);
    return QTest::qWaitFor([&] { return !dialog.written().isEmpty() || in<QLabel>(dialog, u"planProblem"_s).isVisible(); }, 60000);
}
void tick(PlanSetDialog &dialog, const QString &sheet) {
    auto &box = in<QCheckBox>(dialog, u"plan-"_s + sheet);
    QTest::mouseClick(&box, Qt::LeftButton, {}, {8, box.height() / 2});
}
PlanThumbnails &previewOf(const PlanSetDialog &dialog) { return in<PlanThumbnails>(dialog, u"planPreview"_s); }
QStringList names(const PlanSetDialog &dialog) {
    QStringList all;
    for (int i = 0; i < previewOf(dialog).count(); ++i)
        all << previewOf(dialog).item(i)->text();
    return all;
}
QString pagesOf(const PlanSetDialog &dialog) { return in<QLabel>(dialog, u"planPages"_s).text(); }

// Drags a page with the pointer to the left edge of another one.
void drag(PlanThumbnails &preview, int page, int before) {
    preview.scrollToItem(preview.item(before));
    const auto from = preview.visualItemRect(preview.item(page)).center();
    const auto place = preview.visualItemRect(preview.item(before));
    const QPoint to(place.left() + 4, place.center().y());
    QTest::mousePress(preview.viewport(), Qt::LeftButton, {}, from);
    for (int i = 1; i <= 4; ++i) {
        const QPointF at = QPointF(from) + QPointF(to - from) * i / 4;
        QMouseEvent move(QEvent::MouseMove, at, preview.viewport()->mapToGlobal(at), Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(preview.viewport(), &move);
    }
    QTest::mouseRelease(preview.viewport(), Qt::LeftButton, {}, to);
}

} // namespace

// R-WOOD-019 TC-1: C1, C2, C3, C5 as the file has them
void PlanSetTest::theBookshelf() {
    Shop app([](Project &project) { return bookshelf::make(project); });
    QVERIFY(app.isMade);
    app.inPlans([](PlanSetDialog &dialog) {
        QCOMPARE(names(dialog), (QStringList{u"1 Overall"_s, u"2 Exploded"_s, u"3 Side"_s, u"4 Shelf"_s, u"5 Joinery details"_s, u"6 Cut list"_s, u"7 Sheet layout"_s}));
        QCOMPARE(pagesOf(dialog), u"7 pages"_s);
        const auto &preview = previewOf(dialog);
        QVERIFY(preview.visualItemRect(preview.item(0)).height() > preview.iconSize().height()); // the whole picture and its name
        QCOMPARE(preview.visualItemRect(preview.item(2)).top(), preview.visualItemRect(preview.item(0)).top()); // three in a row
        QVERIFY(!in(dialog, u"planWarning"_s).isVisible());
        QVERIFY(!in(dialog, u"DLG-WOOD-03.E3"_s).isVisible()); // no part has a curved edge
        QVERIFY(!in(dialog, u"planUnfinished"_s).isVisible());
        QVERIFY(save(dialog));
    });
    QVERIFY2(app.suggested.endsWith(u"plans.pdf"_s), qPrintable(app.suggested));
    const auto file = readBack(app.file);
    QCOMPARE(file.problems, QStringList());
    QCOMPARE(file.pages.size(), 7);
    for (int i = 0; i < 7; ++i) {
        const auto points = file.pages[i].size / pdf::MM;
        QVERIFY2((std::abs(points.width() - 612) < 0.5 && std::abs(points.height() - 792) < 0.5) || (std::abs(points.width() - 792) < 0.5 && std::abs(points.height() - 612) < 0.5),
                 qPrintable(u"%1 x %2"_s.arg(points.width()).arg(points.height())));
        QVERIFY2(file.pages[i].words.contains(u"Sheet %1 of 7"_s.arg(i + 1)), qPrintable(file.pages[i].words.join(u'|')));
    }
    QVERIFY2(file.pages[3].words.contains(u"24 1/2"_s), qPrintable(file.pages[3].words.join(u'|')));
    const auto [used, embedded] = file.fonts();
    QCOMPARE(embedded, used);
}

// R-WOOD-019 TC-3: C7; DLG-WOOD-03: S2, I2, E4
void PlanSetTest::warnsAndExports() {
    Shop app([](Project &project) { return bookshelf::make(project, bookshelf::SHORT); });
    QVERIFY(app.isMade);
    app.inPlans([](PlanSetDialog &dialog) {
        const auto before = names(dialog);
        QVERIFY(in(dialog, u"planWarning"_s).isVisible());
        QCOMPARE(in<QLabel>(dialog, u"planUnfit"_s).text(), u"1 place doesn't fit"_s);
        QCOMPARE(in<QLabel>(dialog, u"planUnfinished"_s).text(), u"Cannot be computed, no page and not in the cut list: Side 2, Shelf 3"_s); // the dado does not hold
        QVERIFY(in(dialog, u"planUnfinished"_s).isVisible());
        tick(dialog, u"cut_list"_s);
        QCOMPARE(pagesOf(dialog), u"%1 pages"_s.arg(before.size() - 1)); // at once
        QVERIFY(settled(dialog));
        QCOMPARE(names(dialog).size(), before.size() - 1);
        drag(previewOf(dialog), 1, 0);
        QVERIFY(settled(dialog));
        QCOMPARE(names(dialog)[0], u"1 Exploded"_s);
        QCOMPARE(names(dialog)[1], u"2 Overall"_s);
        QVERIFY(in(dialog, u"planWarning"_s).isVisible());
        QVERIFY(in<QPushButton>(dialog, u"DLG-WOOD-03.E5"_s).isEnabled());
        QVERIFY(save(dialog));
    });
    const auto file = readBack(app.file);
    QCOMPARE(file.pages.size(), 6); // all but the cut list
    QVERIFY(file.pages[0].words.contains(u"Sheet 1 of 6"_s));
    QVERIFY2(file.pages[0].words.contains(u"Exploded"_s), qPrintable(file.pages[0].words.join(u'|')));
}

// R-WOOD-019.C4 with the lengths of the file; DLG-WOOD-03.E3, E2
void PlanSetTest::theTemplateIsAtFullSize() {
    Shop app([](Project &project) { return bookshelf::make(project) && bookshelf::leg(project); });
    QVERIFY(app.isMade);
    app.inPlans([](PlanSetDialog &dialog) {
        QVERIFY(in(dialog, u"DLG-WOOD-03.E3"_s).isVisible());
        QCOMPARE(names(dialog).filter(u"Leg 1:1"_s).size(), 2);
        QCOMPARE(dialog.findChild<SteadyScrollArea *>()->verticalScrollBar()->maximum(), 0); // the window has grown for all of it
        auto &paper = in<QComboBox>(dialog, u"DLG-WOOD-03.E2"_s);
        paper.setCurrentIndex(paper.findText(u"Tabloid"_s));
        QVERIFY(settled(dialog));
        QCOMPARE(names(dialog).filter(u"Leg 1:1"_s).size(), 1); // 16 in on 17 in
        paper.setCurrentIndex(paper.findText(u"Letter"_s));
        QVERIFY(settled(dialog));
        QVERIFY(save(dialog));
    });
    const auto file = readBack(app.file);
    QCOMPARE(file.pages.size(), 10);
    QVERIFY(file.catalogue().contains("/PrintScaling /None"));
    for (qsizetype i = 0; i < file.pages.size(); ++i) // C5, the template too
        QVERIFY2(file.pages[i].words.contains(u"Sheet %1 of 10"_s.arg(i + 1)), qPrintable(file.pages[i].words.join(u'|')));
    int ends = 0;
    for (const auto &page : file.pages.last(2)) {
        int sides = 0;
        for (const auto &stroke : pdf::ofLength(page, 25.4, 0.0254)) // 72 pt ± 0.1 %
            sides += std::abs(stroke.line.dx()) < 1e-3 || std::abs(stroke.line.dy()) < 1e-3 ? 1 : 0;
        QVERIFY2(sides >= 4, qPrintable(QString::number(sides))); // the check square
        ends += int(pdf::ofLength(page, 2 * 25.4, 0.05).size());
    }
    QVERIFY2(ends >= 2, qPrintable(QString::number(ends))); // the lower and the upper end of the leg, 2 in wide
}

// R-WOOD-019.C6; DLG-WOOD-03.I3
void PlanSetTest::theChoiceIsKeptWithTheProject() {
    Shop app([](Project &project) { return bookshelf::make(project); });
    QVERIFY(app.isMade);
    app.inPlans([](PlanSetDialog &dialog) {
        auto &paper = in<QComboBox>(dialog, u"DLG-WOOD-03.E2"_s);
        paper.setCurrentIndex(paper.findText(u"Tabloid"_s));
        tick(dialog, u"joinery"_s);
        QVERIFY(settled(dialog));
        drag(previewOf(dialog), 3, 2); // the shelf before the side
        QVERIFY(settled(dialog));
        QVERIFY(save(dialog));
    });
    const QStringList chosen{u"1 Overall"_s, u"2 Exploded"_s, u"3 Shelf"_s, u"4 Side"_s, u"5 Cut list"_s, u"6 Sheet layout"_s};
    app.inPlans([&](PlanSetDialog &dialog) {
        QCOMPARE(names(dialog), chosen);
        QCOMPARE(in<QComboBox>(dialog, u"DLG-WOOD-03.E2"_s).currentText(), u"Tabloid"_s);
        QVERIFY(!in<QCheckBox>(dialog, u"plan-joinery"_s).isChecked());
    });
    app.project.undo(); // one step
    app.inPlans([](PlanSetDialog &dialog) {
        QCOMPARE(names(dialog).size(), 7);
        QCOMPARE(in<QComboBox>(dialog, u"DLG-WOOD-03.E2"_s).currentText(), u"Letter"_s);
    });
}

void PlanSetTest::cancelChangesNothing() {
    Shop app([](Project &project) { return bookshelf::make(project); });
    QVERIFY(app.isMade);
    const auto before = app.project.query(u"history"_s).value_or("?");
    app.inPlans([](PlanSetDialog &dialog) {
        tick(dialog, u"cut_list"_s);
        QVERIFY(settled(dialog));
        pressInDialog(u"cancelPlans"_s);
    });
    QVERIFY(!QFile::exists(app.file));
    QCOMPARE(app.project.query(u"history"_s).value_or("??"), before);
    app.inPlans([](PlanSetDialog &dialog) { QCOMPARE(names(dialog).size(), 7); });
}

// The core has no pages while it rebuilds; they come afterwards.
void PlanSetTest::openedWhileTheModelIsRebuilt() {
    Shop app([](Project &project) { return bookshelf::make(project); });
    QVERIFY(app.isMade);
    app.project.undo(); // the last joint, without waiting
    app.inPlans([](PlanSetDialog &dialog) { QCOMPARE(names(dialog).size(), 9); }); // a side and a shelf are other parts now
}

// The order without a pointer
void PlanSetTest::keysMoveASheet() {
    Shop app([](Project &project) { return bookshelf::make(project); });
    QVERIFY(app.isMade);
    app.inPlans([](PlanSetDialog &dialog) {
        auto &preview = previewOf(dialog);
        preview.setCurrentRow(1);
        QTest::keyClick(&preview, Qt::Key_Left, Qt::AltModifier);
        QVERIFY(settled(dialog));
        QCOMPARE(names(dialog)[0], u"1 Exploded"_s);
        QCOMPARE(preview.currentRow(), 0); // it stays chosen
        QTest::keyClick(&preview, Qt::Key_Right, Qt::AltModifier);
        QVERIFY(settled(dialog));
        QCOMPARE(names(dialog)[1], u"2 Exploded"_s);
        // The last tick taken away leaves nothing to save.
        for (const auto &sheet : {u"overall"_s, u"exploded"_s, u"joinery"_s, u"cut_list"_s, u"sheet_layout"_s, u"part:extrude-1"_s, u"part:extrude-3"_s})
            tick(dialog, sheet);
        QVERIFY(settled(dialog));
        QCOMPARE(pagesOf(dialog), u"0 pages"_s);
        QVERIFY(!in<QPushButton>(dialog, u"DLG-WOOD-03.E5"_s).isEnabled());
        QCOMPARE(in<QPushButton>(dialog, u"DLG-WOOD-03.E5"_s).toolTip(), u"Tick a sheet first"_s);
    });
}

// DLG-WOOD-03.S2
void PlanSetTest::lookFirst() {
    Shop app([](Project &project) { return bookshelf::make(project, bookshelf::SHORT); });
    QVERIFY(app.isMade);
    app.window.frame().setWorkspace(WorkspaceFrame::Drawing);
    app.inPlans([](PlanSetDialog &) { pressInDialog(u"lookFirst"_s); });
    QTRY_COMPARE(app.window.tools().active(), u"exploded_view"_s);
    QCOMPARE(app.window.frame().workspace(), WorkspaceFrame::Model);
}

// SCR-WOOD-04.E5
void PlanSetTest::theOrderFromTestFit() {
    Shop app([](Project &project) {
        return bookshelf::make(project) && project.execute(commandText(u"set_plan_set"_s, {{u"leftOut"_s, QJsonArray{u"exploded"_s}}}, {}));
    });
    QVERIFY(app.isMade);
    app.window.tools().start(u"exploded_view"_s);
    auto &print = in<QPushButton>(app.window, u"SCR-WOOD-04.E5"_s);
    QTRY_VERIFY_WITH_TIMEOUT(print.isEnabled(), 20000);
    bool isTicked = false;
    app.inPlans([&](PlanSetDialog &dialog) {
        isTicked = in<QCheckBox>(dialog, u"plan-exploded"_s).isChecked();
        QVERIFY(names(dialog).contains(u"2 Exploded"_s));
    }, [&] { print.click(); });
    QVERIFY(isTicked);
    QCOMPARE(app.window.tools().active(), u"exploded_view"_s);
}

// DLG-WOOD-03.S1
// R-WOOD-019 C1, C8; DLG-WOOD-03 S3: only the parts that are placed have a page, the others are named
void PlanSetTest::onlyWhatIsPlaced() {
    Shop app([](Project &project) {
        return bookshelf::make(project) && runCommand(project, "insert_instance", R"({"part":"part-1"})") && runCommand(project, "insert_instance", R"({"part":"part-2"})");
    });
    QVERIFY(app.isMade);
    app.inPlans([](PlanSetDialog &dialog) {
        QVERIFY(in(dialog, u"planUnfinished"_s).isVisible());
        QCOMPARE(in<QLabel>(dialog, u"planUnfinished"_s).text(), u"Not placed in Assembly, no page and not in the cut list: Shelf, Shelf 2, Shelf 3"_s);
        QVERIFY(names(dialog).contains(u"3 Side"_s));
        QVERIFY2(!names(dialog).contains(u"4 Shelf"_s), qPrintable(names(dialog).join(u'|')));
    });
}

void PlanSetTest::nothingToPrint() {
    Shop app([](Project &) { return true; });
    app.inPlans([](PlanSetDialog &dialog) {
        QCOMPARE(in<QLabel>(dialog, u"planProblem"_s).text(), u"Make a part first"_s);
        QVERIFY(!in<QPushButton>(dialog, u"DLG-WOOD-03.E5"_s).isEnabled());
        QCOMPARE(previewOf(dialog).count(), 0);
    });
}

void PlanSetTest::aFileThatCannotBeWritten() {
    Shop app([](Project &project) { return bookshelf::make(project); });
    QVERIFY(app.isMade);
    app.file = QDir(app.folder.path()).filePath(u"no folder/plans.pdf"_s);
    app.inPlans([](PlanSetDialog &dialog) {
        tick(dialog, u"cut_list"_s);
        QVERIFY(settled(dialog));
        QVERIFY(save(dialog));
        QVERIFY(dialog.isVisible());
        QVERIFY(in<QLabel>(dialog, u"planProblem"_s).isVisible());
        QVERIFY(in<QPushButton>(dialog, u"DLG-WOOD-03.E5"_s).isEnabled());
    });
    app.inPlans([](PlanSetDialog &dialog) { QCOMPARE(names(dialog).size(), 7); }); // the choice is not kept
}

// DLG-WOOD-03.I1
void PlanSetTest::waysIn() {
    Shop app([](Project &project) { return bookshelf::make(project); });
    QVERIFY(app.isMade);
    int came = 0;
    app.inPlans([&](PlanSetDialog &) { ++came; }, [&app] { app.window.tools().start(u"print_plans"_s); });
    QCOMPARE(app.window.tools().active(), QString());
    app.window.frame().setWorkspace(WorkspaceFrame::Drawing);
    auto *button = app.find<QAction>(u"drawing-plan-set"_s);
    QVERIFY(button->isVisible());
    QCOMPARE(button->text(), u"Plan set"_s);
    app.inPlans([&](PlanSetDialog &) { ++came; }, [button] { button->trigger(); });
    QCOMPARE(came, 2);

    Shop other([](Project &) { return true; }, u"print3d"_s);
    other.window.frame().setWorkspace(WorkspaceFrame::Drawing);
    QCOMPARE(other.find<QAction>(u"drawing-plan-set"_s)->associatedObjects().size(), 0);
}

QTEST_MAIN(PlanSetTest)
#include "plan_set_test.moc"
