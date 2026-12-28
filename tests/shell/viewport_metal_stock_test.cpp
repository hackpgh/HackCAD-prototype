// The shelf Metal stock and the tool Metal bar in the window (R-MACH-001, SCR-MACH-01): sizes by shape and in the units of the
// project, the alloy, a bar from a double-click, from the keys and from a drag, its length, a part that takes another stock, an own size.
#include "app_window.h"
#include "graphics.h"
#include "interface_scale.h"
#include "left_behind.h"
#include "library_rail.h"
#include "metal_bar_mode.h"
#include "metal_bar_panel.h"
#include "metal_shelf.h"
#include "model_tree.h"
#include "preview_ghost.h"
#include "selection.h"
#include "sentence_button.h"
#include "stock_cards.h"
#include "stock_library.h"
#include "stock_mode.h"
#include "tool_register.h"
#include "value_field.h"
#include "viewport.h"
#include "viewport_fixture.h"
#include "waiting.h"

#include <QComboBox>
#include <QDropEvent>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMimeData>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>

namespace {

using namespace Qt::StringLiterals;

constexpr double INCH = 25.4;

// A project whose member keeps the own sizes in a folder of the test, with the metal shelf open.
struct Shop {
    QTemporaryDir folder;
    AppWindow app;
    Project &project = app.project;
    LibraryRail &rail = *app.window.findChild<LibraryRail *>();
    MetalShelf &shelf = rail.metalShelf();
    StartWindow &window = app.window;
    MetalBarMode &mode = *app.window.findChild<MetalBarMode *>();
    Viewport &view = *app.window.findChild<Viewport *>();

    explicit Shop(const QString &type = u"machining"_s) : app({}, type) {
        app.settings.setProfileFolder(folder.path());
        rail.readLibrary();
        if (QTest::qWaitFor([this] { return !rail.isReading() && rail.parts(); }, 20000))
            rail.openShelf(u"metal_stock"_s);
        settleLayout();
    }
    QListWidgetItem *row(const QString &words) const {
        const auto rows = shelf.sizes().findItems(words, Qt::MatchStartsWith);
        return rows.isEmpty() ? nullptr : rows.first();
    }
    QStringList rows() const {
        QStringList all;
        for (int i = 0; i < shelf.sizes().count(); ++i)
            all << shelf.sizes().item(i)->text();
        return all;
    }
    void choose(const QString &shape, const QString &size) const {
        shelf.shapeButton(shape)->click();
        shelf.sizes().setCurrentItem(row(size));
    }
    void doubleClick(const QString &size) const {
        shelf.sizes().scrollToItem(row(size));
        settleLayout();
        const auto at = shelf.sizes().visualItemRect(row(size)).center();
        QTest::mouseClick(shelf.sizes().viewport(), Qt::LeftButton, {}, at);
        QTest::mouseDClick(shelf.sizes().viewport(), Qt::LeftButton, {}, at);
        settleLayout();
    }
    void takeAlloy(const QString &alloy) const {
        shelf.alloys().setCurrentIndex(shelf.alloys().findText(alloy));
        emit shelf.alloys().activated(shelf.alloys().currentIndex());
    }
    bool isOn() const { return window.tools().active() == "metal_bar"_L1; }
    bool lengthHasKeys() const {
        return QTest::qWaitFor([this] { return QApplication::focusWidget() == mode.panel().length().line(); }, 5000);
    }
    static void type(const QString &text) { QTest::keyClicks(QApplication::focusWidget(), text); }
    static void key(Qt::Key key) { QTest::keyClick(QApplication::focusWidget(), key); }
    bool built() const { return QTest::qWaitFor([this] { return !isOn(); }, 20000) && rebuilt(project); }
    // The box around all parts, in mm.
    render::Vec3 size() const {
        const auto box = view.scene().bounds().value_or(render::Bounds{});
        return box.high - box.low;
    }
    QString problem() const { return app.find<QLabel>(u"metalBarProblem"_s)->text(); }
    // What the project says of the stock of a part.
    StockFacts stockOf(const QString &part) const {
        for (const auto &stock : readStocks(project).all)
            if (stock.parts.contains(part))
                return stock;
        return {};
    }
};

void compareSize(const render::Vec3 &found, double x, double y, double z) {
    QVERIFY2(qAbs(found.x - x) < 0.01 && qAbs(found.y - y) < 0.01 && qAbs(found.z - z) < 0.01,
             qPrintable(u"%1 × %2 × %3"_s.arg(found.x).arg(found.y).arg(found.z)));
}

} // namespace

class ViewportMetalStockTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void everyShapeHasItsSizes();
    void theUnitsOfTheProjectComeFirst();
    void sizesAreSpoken();
    void aBarFromADoubleClick();
    void aBarWithTheKeysAlone();
    void aBarDraggedIntoTheView();
    void noLength();
    void theAlloy();
    void theBarFollowsTheShelf();
    void aPlateIsCutToAWidth();
    void aTubeIsHollow();
    void aPartTakesAnotherStock();
    void aBarOpenedAgain();
    void sizesAreFound();
    void anOwnSize();
    void theShelfInAWoodProject();
    void theFirstBarIsInView();
};

VIEWPORT_INIT_TEST_CASE(ViewportMetalStockTest)

// SCR-MACH-01 E1 and E2, R-MACH-001 TC-1
void ViewportMetalStockTest::everyShapeHasItsSizes() {
    const Shop shop;
    QVERIFY(shop.shelf.isVisible());
    for (const auto *shape : {"bar", "plate", "round", "square", "tube", "angle"}) {
        auto *button = shop.shelf.shapeButton(QLatin1StringView(shape));
        QVERIFY(button && button->isVisible() && !button->icon().isNull());
        button->click();
        const auto rows = shop.rows();
        const auto metric = rows.indexOf(u"Metric"_s);
        QCOMPARE(rows.value(0), u"Inch"_s);
        QVERIFY2(metric > 5 && rows.size() - metric > 5, shape);
    }
}

// SCR-MACH-01 E2
void ViewportMetalStockTest::theUnitsOfTheProjectComeFirst() {
    const Shop shop;
    QCOMPARE(shop.rows().value(0), u"Inch"_s);
    QVERIFY(runCommand(shop.project, "set_units", R"({"units":"mm"})"));
    settleLayout();
    QCOMPARE(shop.rows().value(0), u"Metric"_s);
    QVERIFY(shop.rows().contains(u"Inch"_s));
}

// SCR-MACH-01 A1
void ViewportMetalStockTest::sizesAreSpoken() {
    const Shop shop;
    const auto spoken = [&](const QString &shape, const QString &size) {
        shop.shelf.shapeButton(shape)->click();
        const auto *row = shop.row(size);
        return row ? row->data(Qt::AccessibleTextRole).toString() : QString();
    };
    QCOMPARE(spoken(u"bar"_s, u"1/4 × 2 in"_s), u"Flat bar, one quarter by two inches"_s);
    QCOMPARE(spoken(u"bar"_s, u"6 × 50 mm"_s), u"Flat bar, 6 by 50 millimetres"_s);
    QVERIFY(spoken(u"tube"_s, u"Square 25 mm, wall 2 mm"_s).startsWith(u"Square tube, 25 millimetres, wall 2"_s));
}

// SCR-MACH-01 I1, R-MACH-001 TC-1: the bar lies at the origin and its length is ready to type
void ViewportMetalStockTest::aBarFromADoubleClick() {
    const Shop shop;
    shop.doubleClick(u"1/4 × 2 in"_s);
    QVERIFY(shop.isOn());
    QVERIFY(shop.lengthHasKeys());
    QVERIFY(shop.row(u"1/4 × 2 in"_s)->text().contains(u'\u2713'));
    Shop::type(u"7.5"_s); // over the first length
    Shop::key(Qt::Key_Return);
    QVERIFY(shop.built());
    QCOMPARE(shop.project.parts().size(), 1);
    compareSize(shop.size(), 7.5 * INCH, 2 * INCH, INCH / 4);
    const auto low = shop.view.scene().bounds()->low;
    QVERIFY(qAbs(low.x) < 0.01 && qAbs(low.y) < 0.01 && qAbs(low.z) < 0.01);
    const auto stock = shop.stockOf(shop.project.parts().first().id);
    QCOMPARE(stock.name, u"Flat bar 1/4 × 2 in, Aluminium 6061-T6"_s);
    QCOMPARE(stock.material, u"Aluminium 6061-T6"_s);
    shop.project.undo(); // one step back takes all of it away
    QVERIFY(rebuilt(shop.project));
    QVERIFY(shop.project.features().isEmpty());
}

void ViewportMetalStockTest::aBarWithTheKeysAlone() {
    const Shop shop;
    QVERIFY(windowHasKeys(shop.window));
    shop.choose(u"round"_s, u"1 in"_s);
    shop.shelf.sizes().setFocus();
    Shop::key(Qt::Key_Return);
    QVERIFY(shop.isOn());
    QVERIFY(shop.lengthHasKeys());
    Shop::type(u"=2 in * 2"_s); // a field that takes a formula (E4)
    Shop::key(Qt::Key_Return);
    QVERIFY(shop.built());
    QVERIFY(qAbs(shop.size().x - 4 * INCH) < 0.01);
}

void ViewportMetalStockTest::aBarDraggedIntoTheView() {
    const Shop shop;
    shop.choose(u"square"_s, u"1 in"_s);
    const std::unique_ptr<QMimeData> data(StockCards::dragData(shop.shelf.chosen()));
    const QPointF at(200, 200);
    QDragEnterEvent enter(at, Qt::CopyAction, data.get(), Qt::LeftButton, {});
    QApplication::sendEvent(&shop.view, &enter);
    QVERIFY(enter.isAccepted());
    QDropEvent drop(at, Qt::CopyAction, data.get(), Qt::LeftButton, {});
    QApplication::sendEvent(&shop.view, &drop);
    QVERIFY(shop.isOn());
    QVERIFY(shop.lengthHasKeys());
    Shop::key(Qt::Key_Return);
    QVERIFY(shop.built());
    compareSize(shop.size(), 6 * INCH, INCH, INCH);
}

// SCR-MACH-01 S2, R-MACH-001 TC-2
void ViewportMetalStockTest::noLength() {
    const Shop shop;
    shop.doubleClick(u"1/4 × 2 in"_s);
    QVERIFY(shop.lengthHasKeys());
    for (const auto &typed : {QString(), u"0"_s, u"-2"_s}) {
        shop.mode.panel().length().line()->selectAll();
        if (typed.isEmpty())
            Shop::key(Qt::Key_Backspace);
        else
            Shop::type(typed);
        QVERIFY2(QTest::qWaitFor([&] { return shop.problem() == "Enter a length"_L1; }, 10000), qPrintable(typed + u": "_s + shop.problem()));
        Shop::key(Qt::Key_Return);
        settleLayout();
        QVERIFY(shop.isOn());
        QVERIFY(shop.project.features().isEmpty());
        QCOMPARE(shop.problem(), u"Enter a length"_s);
    }
    shop.mode.panel().length().line()->selectAll();
    Shop::type(u"3"_s);
    QVERIFY(QTest::qWaitFor([&] { return shop.problem().isEmpty(); }, 10000));
    Shop::key(Qt::Key_Return);
    QVERIFY(shop.built());
    compareSize(shop.size(), 3 * INCH, 2 * INCH, INCH / 4);
}

// SCR-MACH-01 E3
void ViewportMetalStockTest::theAlloy() {
    const Shop shop;
    shop.choose(u"bar"_s, u"1/4 × 2 in"_s);
    QStringList alloys;
    for (int i = 0; i < shop.shelf.alloys().count(); ++i)
        alloys << shop.shelf.alloys().itemText(i);
    QCOMPARE(alloys, (QStringList{u"Aluminium 6061-T6"_s, u"Steel 1018"_s, u"Stainless 304"_s, u"Brass 360"_s}));
    shop.takeAlloy(u"Steel 1018"_s);
    shop.doubleClick(u"1/4 × 2 in"_s);
    QCOMPARE(shop.app.find<QLabel>(u"metalBarAlloy"_s)->text(), u"Steel 1018"_s);
    Shop::key(Qt::Key_Return);
    QVERIFY(shop.built());
    QCOMPARE(shop.stockOf(shop.project.parts().first().id).material, u"Steel 1018"_s);
    shop.shelf.sizes().setCurrentItem(shop.row(u"1/4 × 1 in"_s));
    QCOMPARE(shop.shelf.alloys().currentText(), u"Steel 1018"_s); // kept for the next size that comes in it
}

void ViewportMetalStockTest::theBarFollowsTheShelf() {
    const Shop shop;
    shop.doubleClick(u"1/4 × 2 in"_s);
    shop.shelf.sizes().setCurrentItem(shop.row(u"1/2 × 3 in"_s));
    shop.takeAlloy(u"Stainless 304"_s);
    QCOMPARE(shop.app.find<QLabel>(u"metalBarStock"_s)->text(), u"Flat bar 1/2 × 3 in"_s);
    QCOMPARE(shop.app.find<QLabel>(u"metalBarAlloy"_s)->text(), u"Stainless 304"_s);
    shop.mode.panel().accepted();
    QVERIFY(shop.built());
    compareSize(shop.size(), 6 * INCH, 3 * INCH, INCH / 2);
}

void ViewportMetalStockTest::aPlateIsCutToAWidth() {
    const Shop shop;
    shop.shelf.shapeButton(u"bar"_s)->click();
    shop.doubleClick(u"1/4 × 2 in"_s);
    QVERIFY(!shop.mode.panel().width().isVisible());
    shop.window.tools().endActive();
    shop.shelf.shapeButton(u"plate"_s)->click();
    shop.doubleClick(u"1/4 in"_s);
    QVERIFY(shop.mode.panel().width().isVisible());
    QVERIFY(shop.lengthHasKeys());
    Shop::type(u"5"_s);
    Shop::key(Qt::Key_Tab);
    Shop::type(u"3"_s);
    Shop::key(Qt::Key_Return);
    QVERIFY(shop.built());
    compareSize(shop.size(), 5 * INCH, 3 * INCH, INCH / 4);
}

// R-MACH-001 TC-1: C3
void ViewportMetalStockTest::aTubeIsHollow() {
    const Shop shop;
    shop.shelf.shapeButton(u"tube"_s)->click();
    shop.doubleClick(u"Square 25 mm, wall 2 mm"_s);
    Shop::key(Qt::Key_Return);
    QVERIFY(shop.built());
    const auto size = shop.size();
    QVERIFY(qAbs(size.y - 25) < 0.01 && qAbs(size.z - 25) < 0.01);
    QCOMPARE(shop.stockOf(shop.project.parts().first().id).form, u"square_tube"_s);
}

// SCR-MACH-01 I2
void ViewportMetalStockTest::aPartTakesAnotherStock() {
    const Shop shop;
    shop.doubleClick(u"1/4 × 2 in"_s);
    Shop::key(Qt::Key_Return);
    QVERIFY(shop.built());
    const auto part = shop.project.parts().first();
    QVERIFY(shop.app.window.findChild<ModelTree *>());
    shop.window.selection().set({{.body = part.features.first().id.toStdString()}});
    shop.shelf.sizes().setCurrentItem(shop.row(u"1/2 × 3 in"_s));
    shop.app.find<QPushButton>(u"metalUse"_s)->click();
    QVERIFY(rebuilt(shop.project));
    settleLayout();
    QVERIFY(!shop.isOn());
    QCOMPARE(shop.project.parts().size(), 1);
    QCOMPARE(shop.stockOf(part.id).name, u"Flat bar 1/2 × 3 in, Aluminium 6061-T6"_s);
    compareSize(shop.size(), 6 * INCH, 3 * INCH, INCH / 2);
    shop.window.selection().clear(); // nothing selected: a new part, beside the first
    shop.app.find<QPushButton>(u"metalUse"_s)->click();
    QVERIFY(shop.isOn());
    Shop::key(Qt::Key_Return);
    QVERIFY(shop.built());
    QCOMPARE(shop.project.parts().size(), 2);
    QVERIFY(shop.size().x > 12 * INCH);
}

void ViewportMetalStockTest::aBarOpenedAgain() {
    const Shop shop;
    shop.doubleClick(u"1/4 × 2 in"_s);
    Shop::key(Qt::Key_Return);
    QVERIFY(shop.built());
    QVERIFY(shop.mode.editStep(shop.project.parts().first().features.first().id, u"stock_bar"_s, u"metal_bar"_s));
    settleLayout();
    QVERIFY(shop.isOn());
    QCOMPARE(shop.app.find<QLabel>(u"metalBarStock"_s)->text(), u"Flat bar 1/4 × 2 in"_s);
    shop.shelf.sizes().setCurrentItem(shop.row(u"1/2 × 3 in"_s)); // only looked at: the part keeps its stock
    QCOMPARE(shop.app.find<QLabel>(u"metalBarStock"_s)->text(), u"Flat bar 1/4 × 2 in"_s);
    auto *line = shop.mode.panel().length().line();
    line->setFocus();
    line->selectAll();
    Shop::type(u"9"_s);
    Shop::key(Qt::Key_Return);
    QVERIFY(shop.built());
    QCOMPARE(shop.project.parts().size(), 1);
    compareSize(shop.size(), 9 * INCH, 2 * INCH, INCH / 4);
}

void ViewportMetalStockTest::sizesAreFound() {
    const Shop shop;
    for (const auto &words : {u"1/4 x 2"_s, u"1/4x2"_s, u"1/4 × 2"_s}) {
        shop.shelf.search().setText(words);
        QVERIFY2(shop.row(u"1/4 × 2 in"_s), qPrintable(words));
        QVERIFY(!shop.row(u"1/2 × 2 in"_s));
    }
    shop.shelf.search().clear();
    auto *all = shop.app.find<QLineEdit>(u"SCR-LIB-01.E1"_s); // the search of the whole library leads to the shelf
    QVERIFY(all);
    all->setText(u"6061"_s);
    settleLayout();
    auto *metals = shop.app.find<QPushButton>(u"metalSizes"_s);
    QVERIFY(metals->isVisible());
    QVERIFY(!shop.shelf.isVisible());
    metals->click();
    settleLayout();
    QVERIFY(shop.shelf.isVisible());
    QCOMPARE(shop.shelf.search().text(), u"6061"_s);
    QVERIFY(shop.row(u"1/4 × 2 in"_s));
}

// SCR-MACH-01 S1, R-MACH-001 C6
void ViewportMetalStockTest::anOwnSize() {
    const Shop shop;
    auto *none = shop.app.find<QPushButton>(u"metalNoSize"_s);
    QVERIFY(!none->isVisible());
    shop.shelf.search().setText(u"5/16 x 2-3/8"_s);
    QVERIFY(none->isVisible());
    none->click();
    settleLayout();
    auto *add = shop.app.find<QPushButton>(u"stockAdd"_s);
    QVERIFY(add && add->isVisible());
    QVERIFY(add->isEnabled());
}

void ViewportMetalStockTest::theShelfInAWoodProject() {
    const Shop shop(u"woodworking"_s);
    QVERIFY(shop.shelf.isVisible()); // on request; the shelves of the type stay those of wood
    QVERIFY(!shop.app.shelves().contains(u"Metal stock"_s));
    shop.doubleClick(u"1/4 × 2 in"_s);
    QVERIFY(shop.isOn());
    Shop::key(Qt::Key_Return);
    QVERIFY(shop.built());
    QVERIFY(shop.stockOf(shop.project.parts().first().id).isMetal());
}

void ViewportMetalStockTest::theFirstBarIsInView() {
    const Shop shop;
    shop.doubleClick(u"1/4 × 2 in"_s);
    QVERIFY(shop.lengthHasKeys());
    Shop::type(u"36"_s);
    QVERIFY(QTest::qWaitFor([&] {
        const render::Size size{double(shop.view.width()), double(shop.view.height())};
        const auto seen = shop.view.camera().project({36 * INCH, 2 * INCH, INCH / 4}, size).at;
        return QRectF(0, 0, size.width, size.height).contains(QPointF(seen.x, seen.y));
    }, 20000));
}

QTEST_MAIN(ViewportMetalStockTest)
#include "viewport_metal_stock_test.moc"
