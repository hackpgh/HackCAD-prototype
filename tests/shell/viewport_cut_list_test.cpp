// The tool Cut list in the window: the panel below the view with the cut list, the lumber order and the sheet layout, and what is
// saved and printed of them (R-WOOD-016 TC-4, R-WOOD-017 TC-4, R-WOOD-018 TC-4, SCR-WOOD-08).
#include "app_window.h"
#include "cabinet_table.h"
#include "cut_list_mode.h"
#include "cut_list_page.h"
#include "graphics.h"
#include "joinery_table.h"
#include "library_rail.h"
#include "lumber_order_page.h"
#include "page_printing.h"
#include "pdf_reader.h"
#include "selection.h"
#include "sheet_layout_page.h"
#include "stock_mode.h"
#include "theme.h"
#include "tool_register.h"
#include "viewport.h"
#include "viewport_fixture.h"
#include "waiting.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QTabBar>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QToolButton>
#include <QtTest>

#include <algorithm>
#include <optional>

namespace {

using namespace Qt::StringLiterals;
using joinery_table::INCH;
using joinery_table::run;

// A woodworking project whose panel Cut list opens, with a file and a printer of the test.
struct Shop {
    QTemporaryDir folder;
    AppWindow app{{}, u"woodworking"_s};
    Project &project = app.project;
    StartWindow &window = app.window;
    QString file = folder.filePath(u"list.csv"_s), suggested;
    QList<PaperPage> printed;

    Shop() {
        app.settings.setProfileFolder(folder.path());
        rail().readLibrary();
        [this] { QVERIFY(QTest::qWaitFor([this] { return !rail().isReading() && rail().parts(); }, 20000)); }();
        mode().setWork({.askFile = [this](QWidget & /*over*/, const QString &name) {
                            suggested = name;
                            return file;
                        },
                        .print = [this](QWidget & /*over*/, const QList<PaperPage> &pages, const QString & /*title*/) {
                            printed = pages;
                            return true;
                        }});
    }
    LibraryRail &rail() const { return *window.findChild<LibraryRail *>(); }
    CutListMode &mode() const { return *window.findChild<CutListMode *>(); }
    CutListPanel &panel() const { return mode().panel(); }
    CutListPage &list() const { return panel().list(); }
    LumberOrderPage &order() const { return panel().order(); }
    SheetLayoutPage &layout() const { return panel().layoutPage(); }
    Viewport &view() const { return window.viewport(); }

    bool ready() const { return project.waitForRebuild() && QTest::qWaitFor([this] { return !mode().isReading(); }, 30000); }
    // A stock of the library for the project and what is cut next.
    bool use(const QString &stock) const {
        window.findChild<StockMode *>()->use(stock);
        return project.waitForRebuild();
    }
    bool open() const {
        window.tools().start(u"cut_list"_s);
        settleLayout();
        return ready();
    }
    void click(const QString &button) const { QTest::mouseClick(panel().findChild<QAbstractButton *>(button), Qt::LeftButton); }
    void openTab(int tab) const {
        auto *tabs = panel().findChild<QTabBar *>(u"cutListTabs"_s);
        QTest::mouseClick(tabs, Qt::LeftButton, {}, tabs->tabRect(tab).center());
        settleLayout();
    }
    // The rows of a table, their cells between bars.
    static QStringList rows(const QTableWidget &table) {
        QStringList all;
        for (int row = 0; row < table.rowCount(); ++row) {
            QStringList cells;
            for (int column = 0; column < table.columnCount(); ++column)
                if (const auto *cell = table.item(row, column))
                    cells << cell->text();
            all << cells.join(u" | "_s);
        }
        return all;
    }
    static int rowOf(const QTableWidget &table, const QString &name) {
        for (int row = 0; row < table.rowCount(); ++row)
            if (table.item(row, 0)->text() == name)
                return row;
        return -1;
    }
    QStringList chosenRows() const {
        QStringList names;
        for (int row = 0; row < list().table().rowCount(); ++row)
            if (list().table().item(row, 0)->isSelected())
                names << list().table().item(row, 0)->text();
        return names;
    }
    void clickRow(const QTableWidget &table, int row) const {
        QTest::mouseClick(table.viewport(), Qt::LeftButton, {}, table.visualItemRect(table.item(row, 1) ? table.item(row, 1) : table.item(row, 0)).center());
        settleLayout();
    }
    QStringList selected() const {
        QStringList bodies;
        for (const auto &item : window.selection().items())
            bodies << QString::fromStdString(item.body);
        bodies.sort();
        return bodies;
    }
    QString words(const QString &name) const {
        const auto *label = panel().findChild<QLabel *>(name);
        return label->isVisible() ? label->text() : QString();
    }
};

} // namespace

class ViewportCutListTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void aRowAndItsParts();
    void nothingToCut();
    void aPartWithoutAStock();
    void aPartMadeAnotherWay();
    void theListFollowsTheModel();
    void theListsFollowTheAssembly();
    void roughSizes();
    void theTableIsSaved();
    void theWasteWithItsGrade();
    void theLayoutOfACabinet();
    void theLayoutCanBeStopped();
    void kerfAndGrain();
    void theMillStandOnOneSheet();
    void itClosesAgain();
    void theButtonsMakeRoomForTheTabs();
};

VIEWPORT_INIT_TEST_CASE(ViewportCutListTest)

// trace: R-WOOD-016.TC-4
void ViewportCutListTest::aRowAndItsParts() {
    Shop on;
    QVERIFY(cabinet_table::useLumber(on.project) && joinery_table::frame(on.project));
    QVERIFY(on.open());
    const auto &table = on.list().table();
    QStringList headings;
    for (int column = 0; column < table.columnCount(); ++column)
        headings << table.horizontalHeaderItem(column)->text();
    QCOMPARE(headings, QStringList({u"Part"_s, u"Qty"_s, u"Thickness"_s, u"Width"_s, u"Length"_s, u"Grain"_s, u"Notes"_s}));
    const auto legs = Shop::rowOf(table, u"Leg 1"_s);
    QVERIFY2(legs > 0, qPrintable(Shop::rows(table).join(u'\n')));
    QCOMPARE(table.item(legs, 1)->text(), u"4"_s);
    on.clickRow(table, legs);
    QCOMPARE(on.selected(), QStringList({u"extrude-1"_s, u"extrude-2"_s, u"extrude-3"_s, u"extrude-4"_s}));
    QCOMPARE(on.chosenRows(), QStringList{u"Leg 1"_s});

    // The front apron, beside its middle: there it stands before a chosen leg, which a click through it would take.
    const auto at = on.view().camera().project({14 * INCH, 0.25 * INCH, 27 * INCH}, {double(on.view().width()), double(on.view().height())}).at;
    QTest::mouseMove(&on.view(), QPoint(int(at.x), int(at.y)));
    QTest::mouseClick(&on.view(), Qt::LeftButton, {}, QPoint(int(at.x), int(at.y)));
    settleLayout();
    QCOMPARE(on.selected(), QStringList{u"extrude-5"_s});
    QCOMPARE(on.chosenRows(), QStringList{u"Apron, front"_s});
    QCOMPARE(table.item(table.selectionModel()->selectedRows().first().row(), 1)->text(), u"2"_s);
}

// SCR-WOOD-08 S1, S7.
void ViewportCutListTest::nothingToCut() {
    Shop on;
    QVERIFY(on.open());
    QVERIFY(on.mode().isShown());
    QCOMPARE(on.words(u"nothingToCut"_s), u"No parts to cut yet · Cut a part from stock"_s);
    QVERIFY(on.window.tools().active().isEmpty()); // the other tools work while it is open
    QVERIFY(on.view().height() > on.panel().height());
    // S7: the other two tabs name their first action as well.
    on.openTab(CutListPanel::Order);
    QCOMPARE(on.words(u"nothingToBuy"_s), u"Nothing to buy yet · Give the parts a stock"_s);
    on.openTab(CutListPanel::Layout);
    QVERIFY(on.ready());
    QCOMPARE(on.words(u"layoutState"_s), u"No parts from sheets · Give a part a sheet stock"_s);
}

// trace: R-WOOD-016.C5
void ViewportCutListTest::aPartWithoutAStock() {
    Shop on;
    QVERIFY(joinery_table::board(on.project, 1, u"Side"_s, {0, 0, 0}, {20, 10, 0.75}));
    QVERIFY(on.open());
    const auto &table = on.list().table();
    QCOMPARE(table.item(0, 0)->text(), u"Pick a stock"_s);
    QCOMPARE(table.item(0, 0)->foreground().color(), checkColour(on.list().palette()));
    on.clickRow(table, 0);
    QCOMPARE(on.selected(), QStringList{u"extrude-1"_s});
}

// trace: R-WOOD-016.TC-7
void ViewportCutListTest::aPartMadeAnotherWay() {
    Shop on;
    QVERIFY(joinery_table::board(on.project, 1, u"Side"_s, {0, 0, 0}, {20, 10, 0.75}));
    QVERIFY(joinery_table::board(on.project, 2, u"Bracket"_s, {30, 0, 0}, {2, 2, 0.75}));
    QVERIFY(on.use(u"mdf-3-4"_s));
    QVERIFY(run(on.project, u"add_stock_cut"_s, {{u"name"_s, u"Foot"_s}, {u"length"_s, u"2 in"_s}, {u"width"_s, u"2 in"_s}}));
    QVERIFY(on.open());
    QCOMPARE(on.words(u"notInCutList"_s), QString());
    QVERIFY(run(on.project, u"set_process"_s, {{u"bodies"_s, QJsonArray{u"extrude-2"_s, u"stock_cut-1"_s}}, {u"process"_s, u"print"_s}})); // the bracket never was a board
    QVERIFY(on.ready());
    QCOMPARE(on.words(u"notInCutList"_s), u"Made another way, not listed: Foot"_s);
    QCOMPARE(Shop::rowOf(on.list().table(), u"Foot"_s), -1);
}

// trace: R-WOOD-016.C1
void ViewportCutListTest::theListFollowsTheModel() {
    Shop on;
    QVERIFY(on.use(u"mdf-3-4"_s));
    QVERIFY(run(on.project, u"add_stock_cut"_s, {{u"name"_s, u"Shelf"_s}, {u"length"_s, u"24 in"_s}, {u"width"_s, u"12 in"_s}}));
    QVERIFY(on.open());
    const auto length = [&] { return on.list().table().item(1, 4)->text(); };
    QCOMPARE(length(), u"24 in"_s);
    QVERIFY(run(on.project, u"edit_stock_cut"_s, {{u"feature"_s, u"stock_cut-1"_s}, {u"length"_s, u"30 in"_s}}));
    QVERIFY(on.ready());
    QCOMPARE(length(), u"30 in"_s);
    QVERIFY2(on.list().table().item(0, 0)->text().endsWith(u" · 1 sheet, 48 × 96 in"_s), qPrintable(on.list().table().item(0, 0)->text()));
}

// SCR-WOOD-08 S2, S4: a placing alone changes what is cut, bought and laid out; what is not placed is named on each tab.
// trace: R-WOOD-016.C10, R-WOOD-017.C9, R-WOOD-018.C9, R-WOOD-018.C11
void ViewportCutListTest::theListsFollowTheAssembly() {
    using State = SheetLayoutPage::State;
    Shop on;
    QVERIFY(on.use(u"mdf-3-4"_s));
    for (const auto &name : {u"Shelf"_s, u"Spare"_s})
        QVERIFY(run(on.project, u"add_stock_cut"_s, {{u"name"_s, name}, {u"length"_s, name == u"Shelf"_s ? u"24 in"_s : u"20 in"_s}, {u"width"_s, u"12 in"_s}}));
    const auto place = [&] { return run(on.project, u"insert_instance"_s, {{u"part"_s, u"part-1"_s}}) && on.ready(); };
    const auto shelves = [&] { return on.list().table().item(Shop::rowOf(on.list().table(), u"Shelf"_s), 1)->text(); };
    QVERIFY(on.open());
    QCOMPARE(shelves(), u"1"_s);
    QCOMPARE(on.words(u"notInCutList"_s), QString());
    on.openTab(CutListPanel::Layout);
    QVERIFY(on.ready());
    QCOMPARE(on.layout().state(), State::current);
    QCOMPARE(on.words(u"notPlacedToCut"_s), QString());

    QVERIFY(place());
    QVERIFY(place());
    QCOMPARE(on.layout().state(), State::outOfDate);
    QCOMPARE(on.words(u"notPlacedToCut"_s), u"Not placed in Assembly, not counted: Spare"_s);
    on.openTab(CutListPanel::Order);
    QCOMPARE(on.words(u"notPlacedToCut"_s), u"Not placed in Assembly, not counted: Spare"_s);
    on.click(u"printCutList"_s);
    QVERIFY(!on.printed.isEmpty());
    const pdf::File printed(pagesToPdf(on.printed, u"Order"_s));
    QVERIFY2(printed.pages.first().words.contains(u"Not placed in Assembly, not counted: Spare"_s), qPrintable(printed.pages.first().words.join(u'\n')));
    on.openTab(CutListPanel::List);
    QCOMPARE(on.words(u"notPlacedToCut"_s), QString()); // the list says it below its rows
    QCOMPARE(on.words(u"notInCutList"_s), u"Not placed in Assembly, not listed: Spare"_s);
    QCOMPARE(shelves(), u"2"_s);
    QCOMPARE(Shop::rowOf(on.list().table(), u"Spare"_s), -1);
}

// trace: R-WOOD-016.C4
void ViewportCutListTest::roughSizes() {
    Shop on;
    QVERIFY(on.use(u"walnut-4-4"_s));
    QVERIFY(run(on.project, u"add_stock_cut"_s, {{u"name"_s, u"Apron"_s}, {u"length"_s, u"24 in"_s}, {u"width"_s, u"4 in"_s}}));
    QVERIFY(on.open());
    QCOMPARE(on.list().table().item(1, 4)->text(), u"24 in"_s);
    auto *rough = on.panel().findChild<QCheckBox *>(u"SCR-WOOD-08.E3"_s);
    QVERIFY(rough->isVisible());
    rough->click();
    QVERIFY(on.ready());
    QCOMPARE(on.list().table().item(1, 4)->text(), u"25 in"_s);
    on.openTab(CutListPanel::Order);
    QVERIFY(!rough->isVisible());
}

// trace: R-WOOD-016.C6
void ViewportCutListTest::theTableIsSaved() {
    Shop on;
    QVERIFY(on.use(u"mdf-3-4"_s));
    QVERIFY(run(on.project, u"add_stock_cut"_s, {{u"name"_s, u"=Shelf, \"top\""_s}, {u"length"_s, u"24 in"_s}, {u"width"_s, u"12 in"_s}}));
    QVERIFY(on.open());
    on.click(u"saveCutList"_s);
    QVERIFY(on.ready());
    QVERIFY2(on.suggested.endsWith(u"cut list.csv"_s), qPrintable(on.suggested));
    QCOMPARE(on.words(u"cutListSaid"_s), u"Saved as list.csv"_s);
    QFile file(on.file);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const auto text = QString::fromUtf8(file.readAll());
    QVERIFY2(text.startsWith(u"Part,Quantity,Stock,Thickness,"_s) && text.contains(u"\"'=Shelf, \"\"top\"\"\",1,"_s), qPrintable(text));

    on.file = on.folder.filePath(u"missing/list.csv"_s);
    on.click(u"saveCutList"_s);
    QVERIFY(on.ready());
    QVERIFY(!on.words(u"cutListSaid"_s).isEmpty() && !on.words(u"cutListSaid"_s).startsWith(u"Saved"_s));
    on.file.clear(); // Cancel
    on.click(u"saveCutList"_s);
    QVERIFY(on.ready());
    QCOMPARE(on.words(u"cutListSaid"_s), QString());

    on.click(u"printCutList"_s);
    QCOMPARE(on.printed.size(), 1);
    const pdf::File printed(pagesToPdf(on.printed, u"Cut list"_s));
    QVERIFY2(printed.pages.first().words.contains(u"24 in"_s), qPrintable(printed.pages.first().words.join(u'\n')));
}

// trace: R-WOOD-017.TC-4
void ViewportCutListTest::theWasteWithItsGrade() {
    Shop on;
    QVERIFY(on.use(u"walnut-4-4"_s));
    const std::array<std::array<QString, 3>, 8> cuts{{{u"Top"_s, u"44 in"_s, u"5.5 in"_s}, {u"Top"_s, u"44 in"_s, u"5.5 in"_s}, {u"Top"_s, u"44 in"_s, u"5.5 in"_s}, {u"Top"_s, u"44 in"_s, u"5.5 in"_s},
                                                      {u"Apron"_s, u"39.5 in"_s, u"4 in"_s}, {u"Apron"_s, u"39.5 in"_s, u"4 in"_s}, {u"Apron"_s, u"17.5 in"_s, u"4 in"_s}, {u"Apron"_s, u"17.5 in"_s, u"4 in"_s}}};
    for (const auto &cut : cuts)
        QVERIFY(run(on.project, u"add_stock_cut"_s, {{u"name"_s, cut[0]}, {u"length"_s, cut[1]}, {u"width"_s, cut[2]}}));
    QVERIFY(on.open());
    on.openTab(CutListPanel::Order);
    QCOMPARE(on.order().waste().currentText(), u"FAS · 20 %"_s);
    const auto &table = on.order().table();
    QVERIFY(table.isVisible());
    QCOMPARE(Shop::rows(table), QStringList{u"Walnut 4/4 | 12 board feet | 8"_s});
    QVERIFY2(table.item(0, 0)->toolTip().contains(u"12.18"_s), qPrintable(table.item(0, 0)->toolTip()));

    // Another grade, and a number of one's own (C3).
    auto &waste = on.order().waste();
    const auto type = [&](const QString &text) {
        waste.lineEdit()->setFocus();
        waste.lineEdit()->selectAll();
        QTest::keyClicks(waste.lineEdit(), text);
        QTest::keyClick(waste.lineEdit(), Qt::Key_Return);
        settleLayout();
        return on.ready();
    };
    QVERIFY(type(u"30"_s));
    QCOMPARE(waste.currentText(), u"#1 common · 30 %"_s);
    QCOMPARE(table.item(0, 1)->text(), u"13 board feet"_s);
    QVERIFY(type(u"12,5"_s));
    QCOMPARE(waste.currentText(), u"12.5 %"_s);
    QVERIFY(type(u"140"_s));
    QCOMPARE(waste.currentText(), u"12.5 %"_s);
    QCOMPARE(on.words(u"cutListSaid"_s), u"The waste must be from 0 to 100 percent."_s);
    QVERIFY(type(u"-5"_s));
    QCOMPARE(on.words(u"cutListSaid"_s), u"Type the waste as a number from 0 to 100"_s);
    QCOMPARE(waste.currentText(), u"12.5 %"_s);
}

// trace: R-WOOD-018.TC-4
void ViewportCutListTest::theLayoutOfACabinet() {
    Shop on;
    QVERIFY(cabinet_table::cabinet(on.project));
    // Drawn, as the tool Cut from stock does not take more than there is on a sheet.
    QVERIFY(run(on.project, u"create_part"_s, {{u"name"_s, u"Huge panel"_s}}));
    QVERIFY(run(on.project, u"add_extrude"_s, {{u"part"_s, on.project.parts().last().id}, {u"width"_s, u"100 in"_s}, {u"depth"_s, u"50 in"_s}, {u"distance"_s, u"0.71 in"_s}}));
    QVERIFY(on.open());
    using State = SheetLayoutPage::State;
    QCOMPARE(on.layout().state(), State::none); // it is worked out only when somebody looks
    on.openTab(CutListPanel::Layout);
    QVERIFY(on.ready());
    QCOMPARE(on.layout().state(), State::current);
    QVERIFY2(on.words(u"tooLargeForSheet"_s).startsWith(u"Huge panel · 100 × 50 in"_s), qPrintable(on.words(u"tooLargeForSheet"_s)));
    QCOMPARE(on.panel().findChild<QLabel *>(u"tooLargeForSheet"_s)->palette().color(QPalette::WindowText), wrongColour(on.panel().palette()));

    QStringList labels;
    qsizetype sheets = 0;
    for (const auto &stock : on.layout().layout()["stocks"_L1].toArray())
        for (const auto &sheet : stock["sheets"_L1].toArray()) {
            ++sheets;
            for (const auto &part : sheet["parts"_L1].toArray())
                labels << part["name"_L1].toString() + u" · "_s + part["size"_L1].toString();
        }
    QVERIFY(sheets >= 1 && labels.size() >= 5);
    on.click(u"printCutList"_s);
    QCOMPARE(on.printed.size(), sheets);
    const pdf::File printed(pagesToPdf(on.printed, u"Layout"_s));
    QCOMPARE(printed.pages.size(), sheets);
    QStringList words;
    for (const auto &page : printed.pages)
        words << page.words;
    for (const auto &label : labels)
        QVERIFY2(std::ranges::any_of(words, [&](const auto &word) { return word.contains(label) && word.contains(u"grain"_s); }), qPrintable(label + u" in\n"_s + words.join(u'\n')));

    QVERIFY(run(on.project, u"edit_cabinet"_s, {{u"feature"_s, u"cabinet-1"_s}, {u"width"_s, u"24 in"_s}}));
    QVERIFY(on.ready());
    QCOMPARE(on.layout().state(), State::outOfDate);
    QVERIFY(on.words(u"layoutState"_s).startsWith(u"Out of date"_s));
    QVERIFY(on.layout().canvas().isDimmed());
    on.printed.clear();
    on.click(u"printCutList"_s);
    QVERIFY(on.printed.isEmpty());
    QCOMPARE(on.words(u"cutListSaid"_s), u"There is no layout to print. Click Optimise first"_s);
    on.click(u"SCR-WOOD-08.E7"_s);
    QVERIFY(on.ready());
    QCOMPARE(on.layout().state(), State::current);
    QVERIFY(!on.layout().canvas().isDimmed());
}

// trace: R-WOOD-018.C7
void ViewportCutListTest::theLayoutCanBeStopped() {
    Shop on;
    QVERIFY(cabinet_table::useSheet(on.project));
    for (int i = 0; i < 40; ++i)
        QVERIFY(run(on.project, u"add_stock_cut"_s, {{u"name"_s, u"Panel %1"_s.arg(i)}, {u"length"_s, u"%1 in"_s.arg(11 + (i * 7) % 29)}, {u"width"_s, u"%1 in"_s.arg(6 + (i * 5) % 17)}}));
    QVERIFY(on.open());
    on.openTab(CutListPanel::Layout);
    auto *optimise = on.panel().findChild<QPushButton *>(u"SCR-WOOD-08.E7"_s);
    if (on.layout().state() == SheetLayoutPage::State::running) { // a fast computer may be done already
        QCOMPARE(optimise->text(), u"Cancel"_s);
        QTest::mouseClick(optimise, Qt::LeftButton);
        QCOMPARE(on.layout().state(), SheetLayoutPage::State::none);
        QCOMPARE(on.words(u"layoutState"_s), u"No layout yet · Click Optimise"_s);
    }
    QCOMPARE(optimise->text(), u"Optimise"_s);
    QTest::mouseClick(optimise, Qt::LeftButton);
    QVERIFY(on.ready());
    QCOMPARE(on.layout().state(), SheetLayoutPage::State::current);
    QVERIFY(on.panel().findChild<QListWidget *>(u"partsOnSheet"_s)->count() > 1);
}

// trace: R-WOOD-018.C1, C2
void ViewportCutListTest::kerfAndGrain() {
    Shop on;
    QVERIFY(cabinet_table::cabinet(on.project));
    QVERIFY(on.open());
    on.openTab(CutListPanel::Layout);
    QVERIFY(on.ready());
    auto *kerf = on.panel().findChild<QLineEdit *>(u"cutListKerf"_s);
    QCOMPARE(kerf->text(), u"1/8"_s);
    auto *grain = on.panel().findChild<QCheckBox *>(u"keepGrain"_s);
    QVERIFY(grain->isChecked());
    QTest::mouseClick(grain, Qt::LeftButton, {}, {6, grain->height() / 2});
    QVERIFY(on.ready());
    QCOMPARE(on.layout().state(), SheetLayoutPage::State::outOfDate);
    QVERIFY(!grain->isChecked());
    kerf->setFocus();
    kerf->selectAll();
    QTest::keyClicks(kerf, u"3 in"_s);
    QTest::keyClick(kerf, Qt::Key_Return);
    QVERIFY(on.ready());
    QCOMPARE(on.words(u"cutListSaid"_s), u"The kerf must be from 0 to 1 in."_s);
    QCOMPARE(kerf->text(), u"1/8"_s);
}

// The parts of a mill stand in 3/4 in plywood, with the sizes in inches: they lie on one sheet, and the grain of its drawer fronts
// runs one way, along them as they are chosen.
// trace: F-WOOD-7.AC3
void ViewportCutListTest::theMillStandOnOneSheet() {
    Shop on;
    QVERIFY(on.use(u"plywood-birch-3-4"_s));
    const std::array<std::array<QString, 3>, 12> cuts{{{u"Side"_s, u"30 in"_s, u"20 in"_s}, {u"Side"_s, u"30 in"_s, u"20 in"_s}, {u"Top"_s, u"24 in"_s, u"20 in"_s}, {u"Bottom"_s, u"22.5 in"_s, u"20 in"_s},
                                                       {u"Shelf"_s, u"22.5 in"_s, u"19 in"_s}, {u"Back rail"_s, u"22.5 in"_s, u"4 in"_s}, {u"Back rail"_s, u"22.5 in"_s, u"4 in"_s}, {u"Kick"_s, u"22.5 in"_s, u"3 in"_s},
                                                       {u"Drawer front"_s, u"23 in"_s, u"6 in"_s}, {u"Drawer front"_s, u"23 in"_s, u"6 in"_s}, {u"Drawer front"_s, u"23 in"_s, u"6 in"_s}, {u"Drawer front"_s, u"23 in"_s, u"6 in"_s}}};
    for (const auto &cut : cuts)
        QVERIFY(run(on.project, u"add_stock_cut"_s, {{u"name"_s, cut[0]}, {u"length"_s, cut[1]}, {u"width"_s, cut[2]}}));
    QVERIFY(on.open());
    on.openTab(CutListPanel::Layout);
    QVERIFY(on.ready());
    const auto stocks = on.layout().layout()["stocks"_L1].toArray();
    QCOMPARE(stocks.size(), 1);
    const auto sheets = stocks.first()["sheets"_L1].toArray();
    QCOMPARE(sheets.size(), 1);
    QCOMPARE(sheets.first()["parts"_L1].toArray().size(), 12);
    for (const auto &part : sheets.first()["parts"_L1].toArray())
        QVERIFY(!part["turned"_L1].toBool()); // the grain runs one way
}

// The button opens and closes it, as does the cross; another project starts without it.
void ViewportCutListTest::itClosesAgain() {
    Shop on;
    QVERIFY(on.open());
    QVERIFY(on.mode().isShown());
    QVERIFY(on.open());
    QVERIFY(!on.mode().isShown());
    QVERIFY(on.open());
    on.click(u"closeCutList"_s);
    QVERIFY(!on.mode().isShown());
    QVERIFY(on.open());
    on.window.files().create({u"woodworking"_s, u"other"_s, {}, {}});
    settleLayout();
    QVERIFY(!on.mode().isShown());
}

// SCR-WOOD-08 A1: no name of a tab is cut off or scrolled away when the window is narrow or the letters are wide.
void ViewportCutListTest::theButtonsMakeRoomForTheTabs() {
    Project project;
    CutListPanel panel(project);
    auto *tabs = panel.findChild<QTabBar *>(u"cutListTabs"_s);
    auto *save = panel.findChild<QPushButton *>(u"saveCutList"_s);
    const auto topOf = [&panel](const QWidget &widget) { return widget.mapTo(&panel, QPoint(0, widget.height() / 2)).y(); };
    const auto show = [&panel](int width) {
        panel.resize(width, panel.sizeHint().height());
        settleLayout();
    };
    panel.show();
    show(tabs->sizeHint().width() * 4);
    QVERIFY(topOf(*save) < tabs->mapTo(&panel, QPoint(0, tabs->height())).y()); // one row
    show(tabs->sizeHint().width() * 5 / 4);
    QVERIFY(topOf(*save) > tabs->mapTo(&panel, QPoint(0, tabs->height())).y()); // below the tabs
    QVERIFY(tabs->width() >= tabs->sizeHint().width());
    show(tabs->sizeHint().width() * 4);
    QVERIFY(topOf(*save) < tabs->mapTo(&panel, QPoint(0, tabs->height())).y()); // and back
}

QTEST_MAIN(ViewportCutListTest)
#include "viewport_cut_list_test.moc"
