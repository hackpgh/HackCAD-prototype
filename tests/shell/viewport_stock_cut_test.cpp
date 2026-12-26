// The tool Cut from stock in the window (R-WOOD-003, R-WOOD-004, SCR-WOOD-02): drawing on the sheet, the sizes, the grain and its
// arrow, the name, the saw cut, what is asked for when no stock is chosen, and what the properties say of the finished part.
#include "app_window.h"
#include "graphics.h"
#include "interface_scale.h"
#include "left_behind.h"
#include "library_rail.h"
#include "model_tree.h"
#include "parameters.h"
#include "selection.h"
#include "side_panel.h"
#include "sketch_values.h"
#include "stock_cut_mode.h"
#include "stock_cut_panel.h"
#include "stock_cuts.h"
#include "stock_library.h"
#include "stock_mode.h"
#include "tool_register.h"
#include "viewport.h"
#include "viewport_fixture.h"
#include "waiting.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QTemporaryDir>
#include <QtTest>

namespace {

using namespace Qt::StringLiterals;

const QString MDF = u"mdf-3-4"_s, BIRCH = u"plywood-birch-3-4"_s, PINE = u"softwood-2x4"_s;
constexpr double INCH = 25.4;

// An empty Woodworking project, with a member's folder and a folder of the space that belong to the test.
struct Shop {
    QTemporaryDir folder, space;
    AppWindow app{{}, u"woodworking"_s};
    Project &project = app.project;

    StartWindow &window = app.window;

    explicit Shop(const QByteArray &saw = {}) {
        [&] {
            app.settings.setProfileFolder(folder.path());
            if (!saw.isEmpty()) {
                QVERIFY(QDir(space.path()).mkpath(u"saws"_s));
                QFile file(space.filePath(u"saws/table-saw.json"_s));
                QVERIFY(file.open(QIODevice::WriteOnly));
                file.write(saw);
                file.close();
                app.settings.setSpaceFolder(space.path());
            }
            rail().readLibrary();
            QVERIFY(QTest::qWaitFor([this] { return !rail().isReading() && rail().parts(); }, 20000));
        }();
    }
    LibraryRail &rail() const { return *app.window.findChild<LibraryRail *>(); }
    StockCutMode &mode() const { return *app.window.findChild<StockCutMode *>(); }
    StockCutPanel &panel() const { return mode().panel(); }
    SketchValues &sizes() const { return mode().sizes(); }
    Viewport &view() const { return *app.window.findChild<Viewport *>(); }
    void use(const QString &stock) const { app.window.findChild<StockMode *>()->use(stock); }
    void start() const {
        window.tools().start(u"cut_from_stock"_s);
        settleLayout();
    }
    bool isOn() const { return window.tools().active() == "cut_from_stock"_L1; }
    // Where a point on top of the sheet is in the view; the sizes are in inches.
    QPointF seen(double x, double y) const {
        const render::Size size{double(view().width()), double(view().height())};
        const auto at = view().camera().project({x * INCH, y * INCH, mode().sheetTop()}, size).at;
        return {at.x, at.y};
    }
    void drag(double x, double y, double toX, double toY) const {
        const auto from = seen(x, y).toPoint(), to = seen(toX, toY).toPoint();
        QTest::mouseMove(&view(), from);
        QTest::mousePress(&view(), Qt::LeftButton, {}, from);
        QTest::mouseMove(&view(), (from + to) / 2);
        QTest::mouseMove(&view(), to);
        QTest::mouseRelease(&view(), Qt::LeftButton, {}, to);
    }
    static void type(const QString &text) { QTest::keyClicks(QApplication::focusWidget(), text); }
    static void key(Qt::Key key) { QTest::keyClick(QApplication::focusWidget(), key); }
    // The two sizes, typed after a drag, as somebody does it.
    void typeSizes(const QString &length, const QString &width) const {
        type(length);
        key(Qt::Key_Tab);
        type(width);
    }
    QJsonArray cuts() const { return QJsonDocument::fromJson(project.query(u"stock_cuts"_s).value_or(QByteArray())).object()["cuts"_L1].toArray(); }
    bool built() const { return QTest::qWaitFor([this] { return !isOn(); }, 20000); }
    QString words(const QString &name) const {
        const auto *label = app.find<QLabel>(name);
        return label ? label->text() : QString();
    }
};

} // namespace

class ViewportStockCutTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void aTableTopFromASheet();
    void asksForAStockFirst();
    void theGrainIsNamedByTheSides();
    void theGrainTurnsTheRectangle();
    void theSawIsThatOfTheSpace();
    void aBoardGivesTheWidth();
    void tooLongForTheSheet();
    void withTheKeysAlone();
    void theSizesStayBesideTheRectangle();
    void theSizesKeepOffThePanel();
    void escLeavesNothing();
    void aCutOpenedAgain();
    void theFinishedPartShowsItsGrain();
};

VIEWPORT_INIT_TEST_CASE(ViewportStockCutTest)

// R-WOOD-003 TC-1: C1, C3, C6.
void ViewportStockCutTest::aTableTopFromASheet() {
    Shop shop;
    shop.use(MDF);
    const auto before = shop.project.parts().size();
    shop.start();
    QVERIFY(shop.isOn());
    shop.drag(0, 0, 30, 20);
    QVERIFY(shop.mode().outline());
    QVERIFY(QTest::qWaitFor([&] { return shop.sizes().isAncestorOf(QApplication::focusWidget()); }, 5000));
    shop.typeSizes(u"20"_s, u"14"_s);
    auto *name = shop.app.find<QLineEdit>(u"SCR-WOOD-02.E4"_s);
    QVERIFY(name && name->isVisible());
    QCOMPARE(name->text(), u"Part 1"_s);
    name->setFocus();
    name->selectAll();
    QTest::keyClicks(name, u"Table top"_s);
    QTest::keyClick(name, Qt::Key_Return);
    QVERIFY(shop.built());
    QCOMPARE(shop.project.parts().size(), before + 1);
    const auto cuts = shop.cuts();
    QCOMPARE(cuts.size(), 1);
    QCOMPARE(cuts[0]["name"_L1].toString(), u"Table top"_s);
    QCOMPARE(cuts[0]["process"_L1].toString(), u"cut"_s);
    QCOMPARE(cuts[0]["stock"_L1]["id"_L1].toString(), MDF);
    const QJsonValue finished = cuts[0]["finished"_L1];
    QCOMPARE(finished["length"_L1].toDouble(), 20 * INCH);
    QCOMPARE(finished["width"_L1].toDouble(), 14 * INCH);
    QCOMPARE(finished["thickness"_L1].toDouble(), 0.75 * INCH);
    shop.project.undo();
    QCOMPARE(shop.project.parts().size(), before);
    QVERIFY(shop.cuts().isEmpty());
}

// R-WOOD-003 TC-3 and C7: the hint asks for a stock and the shelf opens; a stock that is used then is cut at once.
void ViewportStockCutTest::asksForAStockFirst() {
    Shop shop;
    shop.start();
    QCOMPARE(shop.mode().hint(), std::optional(u"Pick a stock first"_s));
    QCOMPARE(shop.rail().shelf(), u"sheet_goods"_s);
    QVERIFY(!shop.sizes().isVisible());
    shop.panel().accepted();
    QCOMPARE(shop.panel().problem(), u"Pick a stock first"_s);
    shop.use(MDF);
    QVERIFY(shop.isOn());
    QVERIFY(shop.panel().problem().isEmpty());
    QVERIFY(shop.sizes().isVisible());
    QVERIFY(shop.mode().hint()->startsWith(u"Drag a rectangle on the sheet"_s));
    QVERIFY(shop.panel().isVisible());
}

// R-WOOD-004 TC-1: C1, C2, C6.
void ViewportStockCutTest::theGrainIsNamedByTheSides() {
    Shop shop;
    shop.use(BIRCH);
    shop.start();
    shop.drag(0, 0, 30, 20);
    shop.typeSizes(u"20"_s, u"14"_s);
    auto &along = *shop.app.find<QRadioButton>(u"grainAlongLength"_s), &across = *shop.app.find<QRadioButton>(u"grainAlongWidth"_s);
    QCOMPARE(along.text(), u"along the 20 in side"_s);
    QCOMPARE(across.text(), u"along the 14 in side"_s);
    QVERIFY(along.isChecked()); // C3: as the grain of the sheet runs
    QVERIFY(shop.mode().grainArrow()); // before the part is there
    Shop::type(u"\b\b20"_s);
    QCOMPARE(along.text(), u"along the length"_s);
    QCOMPARE(across.text(), u"along the width"_s);
    shop.app.window.tools().endActive();

    shop.use(MDF);
    shop.start();
    QCOMPARE(shop.words(u"noGrain"_s), u"MDF has no grain"_s);
    shop.drag(0, 0, 30, 20);
    QVERIFY(!shop.mode().grainArrow());
    QVERIFY(!along.isChecked() && !across.isChecked());
    across.click(); // still taken when somebody wants one
    QVERIFY(shop.mode().grainArrow());
    shop.panel().accepted();
    QVERIFY(shop.built());
    QCOMPARE(shop.cuts()[0]["grain"_L1].toString(), u"width"_s);
}

// R-WOOD-004 C3: the grain of a sheet runs one way, so a part with its grain along the other side lies turned on it.
void ViewportStockCutTest::theGrainTurnsTheRectangle() {
    Shop shop;
    shop.use(BIRCH);
    shop.start();
    shop.drag(0, 0, 30, 20);
    shop.typeSizes(u"20"_s, u"14"_s);
    shop.app.find<QRadioButton>(u"grainAlongWidth"_s)->click();
    const auto outline = shop.mode().outline();
    QVERIFY(outline && outline->isTurned);
    QCOMPARE(outline->high().x, 14 * INCH);
    QCOMPARE(outline->high().y, 20 * INCH);
    shop.panel().accepted();
    QVERIFY(shop.built());
    QCOMPARE(shop.cuts().size(), 1);
    const QJsonValue cut = shop.cuts()[0];
    QCOMPARE(cut["grain"_L1].toString(), u"width"_s);
    QCOMPARE(cut["finished"_L1]["length"_L1].toDouble(), 20 * INCH);
    QVERIFY(qAbs(cut["arrow"_L1]["direction"_L1][0].toDouble()) > 0.999); // along the sheet
}

// R-WOOD-004 TC-3: C4, C5.
void ViewportStockCutTest::theSawIsThatOfTheSpace() {
    {
        Shop shop;
        shop.use(MDF);
        shop.start();
        QVERIFY(QTest::qWaitFor([&] { return shop.words(u"sawKerf"_s).startsWith(u"1/8 in"_s); }));
        QCOMPARE(shop.words(u"sawKerf"_s), u"1/8 in · from Table saw"_s);
        QVERIFY(shop.app.find<QLabel>(u"sawKerf"_s)->toolTip().contains(u"width of the blade"_s));
        QVERIFY(shop.app.find<QLabel>(u"sawGrain"_s)->toolTip().contains(u"grain"_s));
        QVERIFY(!shop.app.find<QLabel>(u"sawKerf"_s)->toolTip().contains(u'\n'));
    }
    Shop shop(R"({"id": "table-saw", "name": "Table saw", "kerf": 2.38125, "keepGrain": false})");
    shop.use(MDF);
    shop.start();
    QVERIFY(QTest::qWaitFor([&] { return shop.words(u"sawKerf"_s).startsWith(u"3/32 in"_s); }, 20000));
    shop.drag(0, 0, 30, 20);
    shop.panel().accepted();
    QVERIFY(shop.built());
    const QJsonValue saw = shop.cuts()[0]["saw"_L1];
    QCOMPARE(saw["kerf"_L1].toDouble(), 2.38125);
    QCOMPARE(saw["keepGrain"_L1].toBool(true), false);
}

// R-WOOD-003 C2: a board has its width; only the length is asked for.
void ViewportStockCutTest::aBoardGivesTheWidth() {
    Shop shop;
    shop.use(PINE);
    shop.start();
    QCOMPARE(shop.sizes().findChildren<QLineEdit *>().size(), 1);
    shop.drag(0, 0, 24, 1);
    Shop::type(u"18"_s);
    Shop::key(Qt::Key_Return);
    QVERIFY(shop.built());
    const QJsonValue finished = shop.cuts()[0]["finished"_L1];
    QCOMPARE(finished["length"_L1].toDouble(), 18 * INCH);
    QCOMPARE(finished["width"_L1].toDouble(), 3.5 * INCH);
    QCOMPARE(finished["thickness"_L1].toDouble(), 1.5 * INCH);
}

// R-WOOD-003 C4, SCR-WOOD-02.S2.
void ViewportStockCutTest::tooLongForTheSheet() {
    Shop shop;
    shop.use(BIRCH);
    shop.start();
    shop.drag(0, 0, 30, 20);
    shop.typeSizes(u"100"_s, u"14"_s);
    QTRY_COMPARE(shop.panel().problem(), u"Longer than the sheet (96 in)"_s);
    QVERIFY(shop.mode().isRefused());
    Shop::key(Qt::Key_Return);
    QVERIFY(shop.isOn());
    QVERIFY(shop.cuts().isEmpty());
    Shop::type(u"\b\b"_s); // the width again as drawn
    shop.sizes().enter();
    Shop::type(u"90"_s);
    QTRY_VERIFY(shop.panel().problem().isEmpty());
    QVERIFY(!shop.mode().isRefused());
}

// The tool works without the mouse: the rectangle lies at the corner of the sheet.
void ViewportStockCutTest::withTheKeysAlone() {
    Shop shop;
    shop.use(MDF);
    shop.start();
    shop.view().setFocus();
    QVERIFY(windowHasKeys(shop.view()));
    QTest::keyClick(&shop.view(), Qt::Key_2);
    Shop::type(u"0"_s);
    Shop::key(Qt::Key_Tab);
    Shop::type(u"14"_s);
    Shop::key(Qt::Key_Return);
    QVERIFY(shop.built());
    QCOMPARE(shop.cuts()[0]["finished"_L1]["length"_L1].toDouble(), 20 * INCH);
}

// SCR-WOOD-02.E1: the card stays at the rectangle when the camera moves and when the view gets another size, also while it has the focus.
void ViewportStockCutTest::theSizesStayBesideTheRectangle() {
    Shop shop;
    shop.use(MDF);
    shop.start();
    shop.drag(0, 0, 20, 14);
    QVERIFY(QTest::qWaitFor([&] { return shop.sizes().isEntered(); }, 5000));
    // How far the card is from the corner of the rectangle that is farthest to the right.
    const auto away = [&] {
        QPointF right(-1e9, 0);
        for (const auto &corner : {shop.seen(0, 0), shop.seen(20, 0), shop.seen(20, 14), shop.seen(0, 14)})
            if (corner.x() > right.x())
                right = corner;
        const auto card = shop.sizes().geometry();
        const double x = std::max({card.left() - right.x(), right.x() - card.right(), 0.0}), y = std::max({card.top() - right.y(), right.y() - card.bottom(), 0.0});
        return std::hypot(x, y);
    };
    const double closeBy = 60 * interfaceScale();
    QVERIFY2(away() < closeBy, qPrintable(QString::number(away())));
    const auto before = shop.sizes().pos();
    auto camera = shop.view().camera();
    camera.centre.x += 12 * INCH; // the sheet goes to the side
    shop.view().setCamera(camera);
    settleLayout();
    QVERIFY(shop.sizes().pos() != before);
    QVERIFY2(away() < closeBy, qPrintable(QString::number(away())));
    shop.window.resize(shop.window.width() + 160, shop.window.height() + 90);
    settleLayout();
    QVERIFY2(away() < closeBy, qPrintable(QString::number(away())));
    QVERIFY(shop.sizes().isEntered());
}

// UXR-WOOD-001: in a narrow window the properties lie over the view, and the fields stay free.
void ViewportStockCutTest::theSizesKeepOffThePanel() {
    Shop shop;
    shop.use(MDF);
    shop.start();
    shop.drag(0, 0, 20, 14);
    auto &area = *shop.app.window.findChild<PanelArea *>();
    area.setNarrow(true);
    area.openPanel(PanelArea::Right, true);
    settleLayout();
    QVERIFY(area.isPanelOpen(PanelArea::Right));
    const auto over = [&shop](const QWidget &widget) { return QRect(shop.view().mapFromGlobal(widget.mapToGlobal(QPoint())), widget.size()); };
    const auto panel = over(*area.panel(PanelArea::Right));
    QVERIFY(panel.intersects(shop.view().rect()));
    auto camera = shop.view().camera();
    // The right corner of the rectangle goes to the edge of the panel, where the sizes would be under it.
    for (int i = 0; i < 200 && shop.seen(20, 14).x() < panel.left() - 10; ++i) {
        camera.centre.x -= INCH;
        camera.centre.y -= INCH;
        shop.view().setCamera(camera);
    }
    settleLayout();
    QVERIFY(shop.seen(20, 14).x() >= panel.left() - 10);
    QVERIFY(shop.sizes().isVisible());
    const auto covered = shop.sizes().geometry() & panel;
    QVERIFY2(covered.isEmpty(), qPrintable(QStringLiteral("%1 x %2 px").arg(covered.width()).arg(covered.height())));
    QVERIFY(shop.view().rect().contains(shop.sizes().geometry()));
}

// SCR-WOOD-02.I3.
void ViewportStockCutTest::escLeavesNothing() {
    Shop shop;
    shop.use(MDF);
    const auto before = shop.project.parts().size();
    shop.start();
    shop.drag(0, 0, 30, 20);
    Shop::key(Qt::Key_Escape);
    QTRY_VERIFY(!shop.isOn());
    QCOMPARE(shop.project.parts().size(), before);
    QVERIFY(!shop.sizes().isVisible());
}

// R-WOOD-003 C1: the step opens again with its sizes, also a formula.
void ViewportStockCutTest::aCutOpenedAgain() {
    Shop shop;
    shop.use(BIRCH);
    QVERIFY(runCommand(shop.project, "add_stock_cut", R"({"length": "10 in * 2", "width": 355.6, "grain": "length"})"));
    QVERIFY(shop.project.waitForRebuild());
    const auto step = shop.cuts()[0]["body"_L1].toString();
    QVERIFY(shop.mode().editStep(step, u"stock_cut"_s, u"cut_from_stock"_s));
    settleLayout();
    const auto fields = shop.sizes().findChildren<QLineEdit *>();
    QCOMPARE(fields.size(), 2);
    QCOMPARE(fields[0]->text(), u"10 in * 2"_s);
    QVERIFY(!shop.app.find<QLineEdit>(u"SCR-WOOD-02.E4"_s) || !shop.app.find<QLineEdit>(u"SCR-WOOD-02.E4"_s)->isVisible());
    shop.app.find<QRadioButton>(u"grainAlongWidth"_s)->click();
    shop.panel().accepted();
    QVERIFY(shop.built());
    QCOMPARE(shop.cuts()[0]["grain"_L1].toString(), u"width"_s);
    QCOMPARE(shop.cuts()[0]["finished"_L1]["length"_L1].toDouble(), 20 * INCH);
}

// R-WOOD-004 C1 and R-WOOD-003 C5: the arrow and the finished size of the part that is selected.
void ViewportStockCutTest::theFinishedPartShowsItsGrain() {
    Shop shop;
    shop.use(BIRCH);
    shop.start();
    shop.drag(0, 0, 30, 20);
    shop.typeSizes(u"20"_s, u"14"_s);
    Shop::key(Qt::Key_Return);
    QVERIFY(shop.built());
    QVERIFY(shop.app.window.findChild<StockCutFacts *>()->shown()); // the tool leaves the part selected
    const auto line = shop.words(u"stockOfBody"_s);
    QVERIFY2(line.contains(u"20 in × 14 in"_s), qPrintable(line));
    QVERIFY2(line.contains(u"Plywood, 3/4 in (birch)"_s), qPrintable(line));
    QVERIFY2(line.contains(u"Grain along the 20 in side"_s), qPrintable(line));
    shop.window.selection().clear();
    QVERIFY(!shop.app.window.findChild<StockCutFacts *>()->shown());
}

QTEST_MAIN(ViewportStockCutTest)
#include "viewport_stock_cut_test.moc"
