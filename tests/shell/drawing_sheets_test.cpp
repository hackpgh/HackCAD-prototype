// The Drawing workspace (SCR-DRAW-01) and New sheet (DLG-DRAW-01): the sheet that a project's type chooses, views that stay in line
// when they are dragged, and a sheet that keeps its lines while its part fails or goes.
#include "app_window.h"
#include "drawing_mode.h"
#include "drawing_page.h"
#include "model.h"
#include "new_sheet_dialog.h"
#include "sheet_paper.h"
#include "waiting.h"
#include "workspace_frame.h"

#include <QAbstractButton>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QListWidget>
#include <QMouseEvent>
#include <QPushButton>
#include <QRegularExpression>
#include <QtTest>

class DrawingTest : public QObject {
    Q_OBJECT
private slots:
    void theTypeChoosesTheSheet();
    void theDialogOffersFourTemplatesAndTheSheetKeepsTheChosenOne();
    void aDraggedViewStaysInLine();
    void aSheetKeepsItsLines();
};

namespace {

DrawingPage &pageOf(AppWindow &app) { return *app.window.frame().modes().find<DrawingMode>()->page(); }

// Opens New sheet as its button does, and waits for its plan.
NewSheetDialog *openNewSheet(AppWindow &app) {
    app.window.frame().setWorkspace(WorkspaceFrame::Drawing);
    auto *button = app.find<QPushButton>(u"newSheet"_s);
    if (!button || !button->isVisible())
        return nullptr;
    QTest::mouseClick(button, Qt::LeftButton);
    auto *dialog = app.window.findChild<NewSheetDialog *>();
    if (!dialog || !QTest::qWaitFor([dialog] { return !dialog->isPlanning(); }, 10000))
        return nullptr;
    return dialog;
}

QString checkedSize(const NewSheetDialog &dialog) {
    const auto *sizes = dialog.findChild<QListWidget *>(u"sheetSizes"_s);
    return sizes && sizes->currentItem() ? sizes->currentItem()->text() : QString();
}

bool isThirdAngle(const NewSheetDialog &dialog) {
    const auto *third = dialog.findChild<QAbstractButton *>(u"third"_s);
    return third && third->isChecked();
}

// A sheet of a block in third angle, front, top and right, on A4 at 1:1.
bool addSheet(Project &project) {
    return runCommand(project, "add_sheet",
                      R"({"parts":["part-1"],"size":"A4","projection":"third","layout":"plain","scale":1,)"
                      R"("views":[{"kind":"front","x":100,"y":80},{"kind":"top","x":100,"y":150},{"kind":"right","x":180,"y":80}],)"
                      R"("date":"2026-12-22"})");
}

// Drags on the paper from one point to another, both in mm, with these keys held.
void drag(SheetPaper &paper, QPointF from, QPointF to, Qt::KeyboardModifiers keys) {
    const auto send = [&](QEvent::Type type, QPointF at, Qt::MouseButton button, Qt::MouseButtons held) {
        const auto screen = paper.screenAt(at);
        QMouseEvent event(type, screen, paper.mapToGlobal(screen), button, held, keys);
        QApplication::sendEvent(&paper, &event);
    };
    send(QEvent::MouseButtonPress, from, Qt::LeftButton, Qt::LeftButton);
    for (int step = 1; step <= 4; ++step)
        send(QEvent::MouseMove, from + (to - from) * step / 4, Qt::NoButton, Qt::LeftButton);
    send(QEvent::MouseButtonRelease, to, Qt::LeftButton, Qt::NoButton);
}

bool hasRead(DrawingPage &page) { return QTest::qWaitFor([&page] { return !page.isReading(); }, 20000); }

} // namespace

// R-DRW-001 TC-4
void DrawingTest::theTypeChoosesTheSheet() {
    AppWindow app({}, u"woodworking"_s); // in inches
    auto *empty = openNewSheet(app);
    QVERIFY(empty);
    QCOMPARE(checkedSize(*empty), u"Letter"_s);
    QVERIFY(isThirdAngle(*empty));
    QVERIFY(!empty->findChild<QPushButton *>(u"DLG-DRAW-01.E6"_s)->isEnabled());
    QVERIFY(empty->findChild<QLabel *>(u"sheetMessage"_s)->text().startsWith(u"Nothing to draw yet"_s));
    empty->reject();
    QApplication::processEvents();

    QVERIFY(addBlock(app.project, 1, R"("width":101.6,"depth":50.8,"distance":19.05)"));
    QVERIFY(rebuilt(app.project));
    auto *dialog = openNewSheet(app);
    QVERIFY(dialog);
    QCOMPARE(checkedSize(*dialog), u"Letter"_s);
    QVERIFY(isThirdAngle(*dialog));
    QVERIFY(dialog->findChild<QPushButton *>(u"DLG-DRAW-01.E6"_s)->isEnabled());
    QVERIFY(!dialog->findChild<QLabel *>(u"sheetScale"_s)->text().isEmpty());
    dialog->accept();
    auto &page = pageOf(app);
    QCOMPARE(page.sheetCount(), 1);
    QVERIFY(hasRead(page));
    QVERIFY(page.paper().linesOf(u"front"_s) > 0);
}

// R-DRW-001 TC-5 (C9): New sheet names the four templates, shows a scale before Create, and the sheet keeps the template chosen.
void DrawingTest::theDialogOffersFourTemplatesAndTheSheetKeepsTheChosenOne() {
    AppWindow app({}, u"woodworking"_s);
    QVERIFY(addBlock(app.project, 1));
    QVERIFY(rebuilt(app.project));
    auto *dialog = openNewSheet(app);
    QVERIFY(dialog);
    const QList<QPair<QString, QString>> templates{{u"plain"_s, u"Plain"_s},
                                                   {u"shop"_s, u"Shop drawing"_s},
                                                   {u"woodworking"_s, u"Woodworking plan"_s},
                                                   {u"casting"_s, u"Casting"_s}};
    for (const auto &[id, name] : templates) {
        const auto *button = dialog->findChild<QAbstractButton *>(u"layout-"_s + id);
        QVERIFY2(button, qPrintable(id));
        QCOMPARE(button->text(), name);
    }
    QCOMPARE(dialog->findChildren<QAbstractButton *>(QRegularExpression(u"^layout-"_s)).size(), 4);
    int checked = 0;
    for (const auto *button : dialog->findChildren<QAbstractButton *>(QRegularExpression(u"^layout-"_s)))
        checked += button->isChecked() ? 1 : 0; // one of them, the type's own
    QCOMPARE(checked, 1);
    QVERIFY(!dialog->findChild<QLabel *>(u"sheetScale"_s)->text().isEmpty()); // before Create

    dialog->findChild<QAbstractButton *>(u"layout-casting"_s)->click();
    QVERIFY(QTest::qWaitFor([dialog] { return !dialog->isPlanning(); }, 10000));
    QVERIFY(dialog->findChild<QAbstractButton *>(u"layout-casting"_s)->isChecked());
    QVERIFY(!dialog->findChild<QLabel *>(u"sheetScale"_s)->text().isEmpty());
    QVERIFY(dialog->findChild<QPushButton *>(u"DLG-DRAW-01.E6"_s)->isEnabled());
    dialog->accept();
    QVERIFY(!dialog->created().isEmpty());
    const auto read = app.project.query(u"sheet"_s, R"({"sheet":")" + dialog->created().toUtf8() + R"("})");
    QVERIFY(read);
    QCOMPARE(QJsonDocument::fromJson(*read).object()[u"layout"].toString(), u"casting"_s);
}

// R-DRW-002 TC-4
void DrawingTest::aDraggedViewStaysInLine() {
    AppWindow app;
    QVERIFY(addBlock(app.project, 1));
    QVERIFY(addSheet(app.project));
    app.window.frame().setWorkspace(WorkspaceFrame::Drawing);
    auto &page = pageOf(app);
    QVERIFY(hasRead(page));
    auto &paper = page.paper();
    const auto top = paper.boxOf(u"top"_s).center(), front = paper.boxOf(u"front"_s).center();
    QCOMPARE(top.x(), front.x());

    drag(paper, top, top + QPointF(30, 0), Qt::NoModifier);
    QVERIFY(hasRead(page));
    QVERIFY(qAbs(paper.boxOf(u"top"_s).center().x() - front.x()) < 0.01); // still over the front view

    drag(paper, top, top + QPointF(30, 0), Qt::AltModifier);
    QVERIFY(hasRead(page));
    QVERIFY(qAbs(paper.boxOf(u"top"_s).center().x() - (front.x() + 30)) < 0.6); // to the half millimetre
    QVERIFY(qAbs(paper.boxOf(u"front"_s).center().x() - front.x()) < 0.01);
}

// R-DRW-003 TC-3
void DrawingTest::aSheetKeepsItsLines() {
    AppWindow app;
    QVERIFY(addBlock(app.project, 1, R"("width":40,"depth":30,"distance":20)"));
    QVERIFY(addSheet(app.project));
    app.window.frame().setWorkspace(WorkspaceFrame::Drawing);
    auto &page = pageOf(app);
    QVERIFY(hasRead(page));
    auto &paper = page.paper();
    const int lines = paper.linesOf(u"front"_s);
    QVERIFY(lines > 0);

    QVERIFY(runCommand(app.project, "add_fillet", R"({"part":"part-1","groups":[{"letter":"A","edges":[{"feature":"extrude-1","path":)"
                                                  R"("extrude-1/line-1/side+extrude-1/line-2/side"}]}],"sizeA":50})"));
    QTRY_VERIFY_WITH_TIMEOUT(!page.isReading() && paper.messageOf(u"front"_s).contains(u"could not be rebuilt"_s), 20000);
    QCOMPARE(paper.linesOf(u"front"_s), lines);

    app.project.undo();
    QTRY_VERIFY_WITH_TIMEOUT(!page.isReading() && paper.messageOf(u"front"_s).isEmpty(), 20000);
    QCOMPARE(paper.linesOf(u"front"_s), lines);

    QVERIFY(runCommand(app.project, "delete_part", R"({"part":"part-1"})"));
    QTRY_VERIFY_WITH_TIMEOUT(!page.isReading() && paper.messageOf(u"front"_s) == u"The part was deleted"_s, 20000);
    QCOMPARE(paper.linesOf(u"front"_s), lines);

    const auto front = paper.screenAt(paper.boxOf(u"front"_s).center()).toPoint(); // the window takes clicks still
    QTest::mouseClick(&paper, Qt::LeftButton, {}, front);
    QCOMPARE(paper.selected(), u"front"_s);
}

QTEST_MAIN(DrawingTest)
#include "drawing_sheets_test.moc"
