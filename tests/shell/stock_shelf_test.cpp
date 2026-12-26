// Lumber and sheet goods in the window (R-WOOD-001, R-WOOD-002, SCR-WOOD-01): the cards, using a stock, milling, other sizes, the
// list of the project's stock and the way from a value of a stock to its panel.
#include "app_window.h"
#include "graphics.h"
#include "library_rail.h"
#include "model_tree.h"
#include "parameters.h"
#include "selection.h"
#include "stock_cards.h"
#include "stock_library.h"
#include "stock_list.h"
#include "stock_mode.h"
#include "stock_panel.h"
#include "tool_register.h"
#include "value_field.h"
#include "viewport.h"
#include "viewport_fixture.h"
#include "waiting.h"

#include <QComboBox>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QMimeData>
#include <QPushButton>
#include <QRadioButton>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QToolButton>
#include <QTreeWidget>
#include <QtTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const QString MDF = u"mdf-3-4"_s, PLYWOOD = u"plywood-3-4"_s, BIRCH = u"plywood-birch-3-4"_s, WALNUT = u"walnut-4-4"_s;

// An empty Woodworking project with the shelf of sheet goods open, and a member's folder of its own.
struct Wood {
    QTemporaryDir folder;
    AppWindow app{{}, u"woodworking"_s};
    Project &project = app.project;

    Wood() {
        [this] {
            app.settings.setProfileFolder(folder.path());
            rail().readLibrary();
            QVERIFY(read());
            QVERIFY(shelf(u"Sheet goods"_s));
        }();
    }
    LibraryRail &rail() const { return *app.window.findChild<LibraryRail *>(); }
    StockCards &cards() const { return *app.find<StockCards>(u"SCR-WOOD-01.E1"_s); }
    StockMode &mode() const { return *app.window.findChild<StockMode *>(); }
    StockPanel &panel() const { return *app.window.findChild<StockPanel *>(); }
    StockList &list() const { return *app.window.findChild<StockList *>(); }
    Viewport &view() const { return *app.window.findChild<Viewport *>(); }
    bool read() const { return QTest::qWaitFor([this] { return !rail().isReading() && rail().parts(); }, 20000); }
    bool shelf(const QString &name) const {
        auto *tree = app.find<QTreeWidget>(u"SCR-LIB-01.E2"_s);
        const auto found = tree->findItems(name, Qt::MatchExactly);
        if (found.isEmpty())
            return false;
        tree->setCurrentItem(found.first());
        settleLayout();
        return true;
    }
    QListWidgetItem *card(const QString &id) const { return cards().card(id); }
    void doubleClick(const QString &id) const {
        cards().scrollToItem(card(id));
        const auto at = cards().visualItemRect(card(id)).topLeft() + QPoint(12, 12);
        QTest::mouseClick(cards().viewport(), Qt::LeftButton, {}, at);
        QTest::mouseDClick(cards().viewport(), Qt::LeftButton, {}, at);
    }
    ProjectStocks stocks() const { return readStocks(project); }
    QStringList parts(const QString &id) const {
        const auto all = stocks();
        const auto *one = all.find(id);
        return one ? one->parts : QStringList();
    }
    // The rows of the list "Stock", one text each.
    QStringList rows() const {
        QStringList rows;
        const auto &table = *app.find<QTableWidget>(u"stockTable"_s);
        for (int row = 0; row < table.rowCount(); ++row) {
            QStringList cells;
            for (int column = 0; column < table.columnCount(); ++column)
                cells << table.item(row, column)->text();
            rows << cells.join(u'|');
        }
        return rows;
    }
    bool selectPart(const QString &id) const {
        auto *tree = app.find<QTreeWidget>(u"parts"_s);
        for (auto *item : tree->findItems(u"*"_s, Qt::MatchWildcard | Qt::MatchRecursive))
            if (item->data(0, Qt::UserRole).toString() == id) {
                tree->setCurrentItem(item);
                return true;
            }
        return false;
    }
};

} // namespace

class StockShelfTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }
    void aCardShowsTheTrueSize();
    void everyShelfAndTheSearchHaveStock();
    void aSheetForThePartsAndForOne();
    void theButtonAndTheKeysUseAStock();
    void theProjectStock();
    void aCardDraggedIntoTheView();
    void aRoughBoardIsMilled();
    void otherSizesInTheProject();
    void otherSizesInTheLibrary();
    void aNewStockInTheLibrary();
    void theWayFromAValueToItsStock();
};

// R-WOOD-001 TC-3 (C7), SCR-WOOD-01 I3 and A1, UXR-WOOD-001 C2
void StockShelfTest::aCardShowsTheTrueSize() {
    Wood wood;
    const auto *card = wood.card(BIRCH);
    QVERIFY(card);
    const auto lines = card->text().split(u'\n');
    QCOMPARE(lines.value(0), u"Plywood, 3/4 in (birch)"_s);
    QVERIFY2(lines.value(1).startsWith(u"actual 0.71 in"_s), qPrintable(lines.value(1)));
    QCOMPARE(lines.value(1), u"actual 0.71 in · 48 × 96"_s);
    QVERIFY2(card->toolTip().startsWith(u"Sold as 3/4 in, really 0.71 in"_s), qPrintable(card->toolTip()));
    QCOMPARE(card->data(Qt::AccessibleTextRole).toString(), u"Plywood, 3/4 in (birch), actual 0.71 in · 48 × 96"_s);
    QVERIFY(!card->icon().isNull());
    QVERIFY(wood.card(PLYWOOD)->text().contains(u"actual 23/32 in"_s));
}

void StockShelfTest::everyShelfAndTheSearchHaveStock() {
    Wood wood;
    QVERIFY(!wood.card(WALNUT)); // sheets only
    QVERIFY(wood.shelf(u"Lumber"_s));
    QVERIFY(wood.card(WALNUT) && wood.card(u"softwood-2x4"_s) && !wood.card(MDF));
    QVERIFY(wood.shelf(u"All shelves"_s));
    QVERIFY(wood.card(WALNUT) && wood.card(MDF));
    auto *search = wood.app.find<QLineEdit>(u"SCR-LIB-01.E1"_s);
    search->setText(u"birch"_s);
    QVERIFY(wood.card(BIRCH) && !wood.card(MDF));
    QVERIFY(!wood.app.find(u"libraryNoMatch"_s)->isVisible());
    search->setText(u"no such thing"_s);
    QVERIFY(wood.app.find(u"libraryNoMatch"_s)->isVisible());
    QVERIFY(!wood.cards().isVisible());
}

// R-WOOD-002 TC-4 (C6, C7), SCR-WOOD-01 I1, E5 and S1
void StockShelfTest::aSheetForThePartsAndForOne() {
    Wood wood;
    QVERIFY(wood.list().isVisible());
    QCOMPARE(wood.app.find<QLabel>(u"noStock"_s)->text(), u"No stock yet · Pick a board or sheet and click Use this stock"_s);
    QVERIFY(wood.app.find<QLabel>(u"noStock"_s)->isVisible());

    wood.app.window.tools().hold(u"Finish the sketch first"_s); // as an open sketch does: the list is not over the drawing
    QVERIFY(!wood.list().isVisible());
    wood.app.window.tools().hold({});
    QVERIFY(wood.list().isVisible());

    wood.doubleClick(MDF);
    QCOMPARE(wood.stocks().laid, MDF);
    QCOMPARE(wood.stocks().next, MDF);
    QCOMPARE(wood.project.parts().size(), 0);
    const auto board = wood.mode().laidSize();
    QVERIFY(board);
    QCOMPARE(board->x, 96 * 25.4);
    QCOMPARE(board->y, 48 * 25.4);
    QCOMPARE(board->z, 0.75 * 25.4);
    QCOMPARE(wood.rows(), (QStringList{u"MDF, 3/4 in|3/4 in|—|0|parts drawn next, at the origin"_s}));
    QVERIFY(!wood.app.find<QLabel>(u"noStock"_s)->isVisible());

    QVERIFY(runCommand(wood.project, "create_part", R"({"name":"Shelf"})"));
    QVERIFY(runCommand(wood.project, "add_extrude", R"({"part":"part-1","width":600,"depth":300,"distance":19.05})"));
    QVERIFY(rebuilt(wood.project));
    QCOMPARE(wood.parts(MDF), QStringList{u"part-1"_s});
    QCOMPARE(wood.project.parts().size(), 1); // the sheet is no part

    QVERIFY(wood.selectPart(u"part-1"_s));
    wood.doubleClick(PLYWOOD);
    QCOMPARE(wood.parts(PLYWOOD), QStringList{u"part-1"_s});
    QCOMPARE(wood.stocks().laid, MDF); // it lies there until it is taken away
    QCOMPARE(wood.project.parts().size(), 1);
    wood.project.undo();
    QCOMPARE(wood.parts(MDF), QStringList{u"part-1"_s});

    wood.app.find<QPushButton>(u"takeBoardAway"_s)->click();
    QCOMPARE(wood.stocks().laid, QString());
    QVERIFY(!wood.mode().laidSize());
}

// SCR-WOOD-01 E2, and without a mouse
void StockShelfTest::theButtonAndTheKeysUseAStock() {
    Wood wood;
    auto *button = wood.cards().itemWidget(wood.card(MDF))->findChild<QPushButton *>(u"SCR-WOOD-01.E2"_s);
    QVERIFY(button);
    QCOMPARE(button->accessibleName(), u"Use this stock: MDF, 3/4 in"_s);
    button->click();
    QCOMPARE(wood.stocks().next, MDF);
    wood.cards().setCurrentItem(wood.card(PLYWOOD));
    wood.cards().setFocus();
    QTest::keyClick(&wood.cards(), Qt::Key_Return);
    QCOMPARE(wood.stocks().next, PLYWOOD);
    QVERIFY(wood.panel().isVisible());
    QCOMPARE(wood.panel().findChild<QLabel *>(u"stockName"_s)->text(), u"Plywood, 3/4 in"_s);
    QVERIFY(wood.mode().wantsEscape());
    wood.mode().escape();
    QVERIFY(!wood.panel().isVisible());
}

// SCR-WOOD-01 E3, R-WOOD-002 C2
void StockShelfTest::theProjectStock() {
    Wood wood;
    wood.mode().showStock(BIRCH);
    auto *set = wood.panel().findChild<QPushButton *>(u"SCR-WOOD-01.E3"_s);
    QVERIFY(set->isVisible() && set->isEnabled());
    set->click();
    QCOMPARE(wood.stocks().project, BIRCH);
    QVERIFY(!set->isEnabled());
    QVERIFY(wood.rows().value(0).endsWith(u"|✓ project stock"_s));
    QVERIFY(runCommand(wood.project, "create_part", R"({"name":"Side"})"));
    QCOMPARE(wood.parts(BIRCH), QStringList{u"part-1"_s});
    const auto thickness = readFormula(wood.project, u"stock.thickness"_s);
    QCOMPARE(thickness.shown, u"23/32 in"_s); // to the nearest 1/32 (UXR-WOOD-001 C1), and the true size with it
    QCOMPARE(thickness.exact, u"0.71 in"_s);
}

// SCR-WOOD-01 I2: the card says where it goes, and an empty model shows all of the board
void StockShelfTest::aCardDraggedIntoTheView() {
    Wood wood;
    const std::unique_ptr<QMimeData> data(StockCards::dragData(WALNUT));
    const QPointF at(200, 200);
    QDragEnterEvent enter(at, Qt::CopyAction, data.get(), Qt::LeftButton, {});
    QApplication::sendEvent(&wood.view(), &enter);
    QVERIFY(enter.isAccepted());
    QDropEvent drop(at, Qt::CopyAction, data.get(), Qt::LeftButton, {});
    QApplication::sendEvent(&wood.view(), &drop);
    QVERIFY(drop.isAccepted());
    QCOMPARE(wood.stocks().laid, WALNUT);
    QCOMPARE(wood.stocks().next, WALNUT);
    const auto size = wood.mode().laidSize();
    QVERIFY(size);
    for (const auto &corner : {render::Vec3{0, 0, 0}, *size}) {
        const auto seen = wood.view().camera().project(corner, {double(wood.view().width()), double(wood.view().height())});
        QVERIFY(QRectF(0, 0, wood.view().width(), wood.view().height()).contains(QPointF(seen.at.x, seen.at.y)));
    }
}

// SCR-WOOD-01 E4 and S3, R-WOOD-002 C4
void StockShelfTest::aRoughBoardIsMilled() {
    Wood wood;
    wood.mode().showStock(BIRCH);
    QVERIFY(!wood.panel().findChild<QWidget *>(u"SCR-WOOD-01.E4"_s)->isVisible()); // a sheet is not milled
    wood.mode().showStock(WALNUT);
    auto *mill = wood.panel().findChild<QWidget *>(u"SCR-WOOD-01.E4"_s);
    QVERIFY(mill->isVisible());
    QVERIFY(!mill->findChild<QRadioButton *>(u"millThickness"_s)->isEnabled()); // the project does not use it yet
    wood.mode().use(WALNUT);
    auto *thickness = mill->findChild<QRadioButton *>(u"millThickness"_s), *square = mill->findChild<QRadioButton *>(u"millSquare"_s);
    QVERIFY(thickness->isEnabled());
    thickness->click();
    auto *field = mill->findChild<ValueField *>();
    QVERIFY(field->isEnabled());
    const auto type = [&](const QString &text) {
        field->line()->setFocus();
        field->line()->selectAll();
        QTest::keyClicks(field->line(), text);
        QTest::keyClick(field->line(), Qt::Key_Return);
    };
    type(u"3/4"_s);
    QCOMPARE(wood.stocks().find(WALNUT)->milledText, u"3/4 in"_s);
    QCOMPARE(wood.rows().value(0).section(u'|', 1, 2), u"1 in|3/4 in"_s);
    type(u"2"_s);
    QCOMPARE(field->problem(), u"A board can't be milled thicker than it is"_s);
    QCOMPARE(wood.stocks().find(WALNUT)->milledText, u"3/4 in"_s);
    type(u"3/4"_s);
    square->click();
    QCOMPARE(wood.stocks().find(WALNUT)->milledKind, u"square"_s);
    QCOMPARE(wood.rows().value(0).section(u'|', 2, 2), u"3/4 in square"_s);
    mill->findChild<QRadioButton *>(u"millNone"_s)->click();
    QCOMPARE(wood.stocks().find(WALNUT)->milledKind, QString());
}

namespace {

// Types a size into the panel and saves.
void saveSize(const Wood &wood, const char16_t *field, const QString &text) {
    auto *line = wood.panel().findChild<QLineEdit *>(QStringView(field).toString());
    QVERIFY(line && line->isEnabled());
    line->setFocus();
    line->selectAll();
    QTest::keyClicks(line, text);
    QTest::keyClick(line, Qt::Key_Return);
}

QString said(const Wood &wood, const char16_t *label) {
    const auto *shown = wood.panel().findChild<QLabel *>(QStringView(label).toString());
    return shown && shown->isVisible() ? shown->text() : QString();
}

} // namespace

// SCR-WOOD-01 E6 and S2, R-WOOD-001 C6
void StockShelfTest::otherSizesInTheProject() {
    Wood wood;
    wood.mode().use(PLYWOOD);
    wood.mode().showStock(PLYWOOD);
    auto *keep = wood.panel().findChild<QComboBox *>(u"stockKeepIn"_s);
    QCOMPARE(keep->currentData().toString(), u"project"_s);
    saveSize(wood, u"stockThickness", u"0.7"_s);
    QCOMPARE(wood.stocks().find(PLYWOOD)->actual.thickness, 0.7 * 25.4);
    QCOMPARE(said(wood, u"stockEdited"), u"edited · library says 23/32 in"_s);
    QCOMPARE(wood.panel().findChild<QLineEdit *>(u"stockThickness"_s)->text(), u"0.7"_s); // not 11/16
    saveSize(wood, u"stockThickness", u"0"_s);
    QVERIFY2(said(wood, u"stockRefusal").contains(u"thickness"_s, Qt::CaseInsensitive), qPrintable(said(wood, u"stockRefusal")));
    QCOMPARE(wood.stocks().find(PLYWOOD)->actual.thickness, 0.7 * 25.4);
    auto *reset = wood.panel().findChild<QPushButton *>(u"stockReset"_s);
    QCOMPARE(reset->text(), u"Reset to library"_s);
    QVERIFY(reset->isEnabled());
    reset->click();
    QCOMPARE(wood.stocks().find(PLYWOOD)->actual.thickness, 23 * 25.4 / 32);
    QCOMPARE(said(wood, u"stockEdited"), QString());
}

// R-WOOD-001 C5: in the member's library, for every project
void StockShelfTest::otherSizesInTheLibrary() {
    Wood wood;
    wood.mode().showStock(BIRCH);
    auto *keep = wood.panel().findChild<QComboBox *>(u"stockKeepIn"_s);
    QCOMPARE(keep->currentData().toString(), u"mine"_s); // the project does not use it
    saveSize(wood, u"stockThickness", u"0.69"_s);
    QVERIFY(QTest::qWaitFor([&] { return wood.card(BIRCH) && wood.card(BIRCH)->text().contains(u"actual 0.69 in"_s); }, 20000));
    QVERIFY(said(wood, u"stockEdited").startsWith(u"edited · library says 0.71 in"_s));
    QVERIFY(!QDir(wood.folder.filePath(u"stock"_s)).entryList(QDir::Files).isEmpty());
    wood.panel().findChild<QPushButton *>(u"stockReset"_s)->click();
    QVERIFY(QTest::qWaitFor([&] { return wood.card(BIRCH) && wood.card(BIRCH)->text().contains(u"actual 0.71 in"_s); }, 20000));
    QVERIFY(QDir(wood.folder.filePath(u"stock"_s)).entryList(QDir::Files).isEmpty());
}

void StockShelfTest::aNewStockInTheLibrary() {
    Wood wood;
    wood.mode().showStock(MDF);
    auto *length = wood.panel().findChild<QLineEdit *>(u"stockLength"_s);
    length->setFocus();
    length->selectAll();
    QTest::keyClicks(length, u"48"_s);
    auto *name = wood.panel().findChild<QLineEdit *>(u"stockNewName"_s);
    name->setFocus();
    QTest::keyClicks(name, u"MDF half sheet"_s);
    wood.panel().findChild<QPushButton *>(u"stockAdd"_s)->click();
    const auto added = [&]() -> QListWidgetItem * {
        for (int i = 0; i < wood.cards().count(); ++i)
            if (wood.cards().item(i)->text().startsWith(u"MDF half sheet"_s))
                return wood.cards().item(i);
        return nullptr;
    };
    QVERIFY(QTest::qWaitFor([&] { return added() != nullptr; }, 20000));
    QVERIFY2(added()->text().contains(u"48 × 48"_s), qPrintable(added()->text()));
    QVERIFY(wood.card(MDF)->text().contains(u"48 × 96"_s)); // as it was
}

// SCR-PARAM-01 E6, R-PRM-010 C7
void StockShelfTest::theWayFromAValueToItsStock() {
    Wood wood;
    wood.mode().setProjectStock(BIRCH);
    auto &tools = wood.app.window.tools();
    tools.start(u"parameters"_s);
    QToolButton *from = nullptr;
    for (auto *button : wood.app.window.findChildren<QToolButton *>(u"SCR-PARAM-01.E6"_s))
        if (button->accessibleName() == u"From Plywood, 3/4 in (birch)"_s)
            from = button;
    QVERIFY(from);
    QVERIFY(from->isEnabled());
    from->click();
    QTRY_VERIFY(tools.active().isEmpty());
    QVERIFY(wood.panel().isVisible());
    QCOMPARE(wood.panel().findChild<QLabel *>(u"stockName"_s)->text(), u"Plywood, 3/4 in (birch)"_s);
}

QTEST_MAIN(StockShelfTest)
#include "stock_shelf_test.moc"
