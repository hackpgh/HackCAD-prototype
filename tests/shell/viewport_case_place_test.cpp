// The case around a board in the window (R-ELEC-029 TC-3): its outline to look at, a part that takes its place from an opening in it, and the
// chip that turns round which of the two follows the other; SCR-ELEC-02 E12, E13, I9, I10.
#include "board_bench.h"
#include "control_case.h"
#include "theme.h"

#include <QComboBox>
#include <QToolButton>

namespace {

using namespace Qt::StringLiterals;

const QString SCREEN = u"display-panel-5-inch-800x480"_s; // the middle of its picture is 2.14 mm above that of its outline

struct CaseBench : board_bench::Bench {
    bool board() const { return make(u"add_layout"_s, {{u"type"_s, u"milled"_s}, {u"width"_s, 220}, {u"height"_s, 88}, {u"copper"_s, 1}}); }
    /** A plate of 240 x 108 mm over the board with a window of 110 x 66 mm, whose middle is 4, 2. */
    bool cased() const { return control_case::plate(project, {-120, -54}, {120, 54}, 8, 2) && board() && window110(4); }
    bool window110(double x) const { return hole({x - 55, -31}, {x + 55, 35}); }
    bool hole(const QPointF &low, const QPointF &high) const {
        const int number = ++holes + 1;
        return module_case::cutOut(project, number, {{u"plane"_s, u"top"_s}, {u"offset"_s, 6}}, low, high, {{u"distance"_s, 10}});
    }
    mutable int holes = 0;

    QRectF outline() const {
        QRectF box;
        const auto lines = paper().caseAround()[u"outline"].toArray();
        for (const auto &line : lines)
            for (const auto &at : line.toArray())
                box |= QRectF(at[0].toDouble(), at[1].toDouble(), 1e-9, 1e-9);
        return box;
    }
    /** The middle of the picture of a display that is not turned, which is what goes behind a window (R-ELEC-038). */
    QPointF middle(const QString &id) const {
        QPolygonF points;
        const auto corners = part(id)[u"outline"].toArray();
        for (const auto &at : corners)
            points << QPointF(at[0].toDouble(), at[1].toDouble());
        return points.boundingRect().center() + QPointF(0, 2.14);
    }
    QString id() const { return paper().board()[u"parts"][0][u"part"].toString(); }
    QToolButton *chip() const {
        const auto all = paper().findChildren<QToolButton *>(u"SCR-ELEC-02.E13"_s);
        for (auto *one : all)
            if (one->isVisible())
                return one;
        return nullptr;
    }
    bool clickChip() const {
        auto *found = chip();
        if (!found)
            return false;
        QTest::mouseClick(found, Qt::LeftButton);
        return ready();
    }
    QComboBox &reference() const { return *mode().page().findChild<QComboBox *>(u"SCR-ELEC-02.E21"_s); }
    QAbstractButton *fix(const QString &text) const {
        const auto all = mode().page().findChildren<QAbstractButton *>();
        for (auto *one : all)
            if (one->text() == text && one->isVisible())
                return one;
        return nullptr;
    }
    bool start() const {
        window.tools().start(u"place_from_case"_s);
        return ready();
    }
    bool isNear(const QPointF &is, double x, double y) const { return QLineF(is, {x, y}).length() < 0.01; }
};

QColor violet(const BoardPaper &paper) { return viewColours(paper.palette()).overlay; }

} // namespace

class ViewportCasePlaceTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void aBoardWithoutACaseShowsWhereOneCouldBe();
    void aPartTakesItsPlaceFromAWindowAndTurnsRound();
    void whatFollowsMovesByItself();
    void aLoopIsRefusedWithBothNames();
    void theKeysPickAnOpening();
    void aSketchCanBeShownOverTheBoard();
    void aLostOpeningIsSaidOnce();
};

void ViewportCasePlaceTest::initTestCase() {
    if (const auto missing = missingGraphics(); !missing.isEmpty() && !graphicsRequired())
        QSKIP(qPrintable(missing));
}

// R-ELEC-029 TC-3, C1, C2
void ViewportCasePlaceTest::aBoardWithoutACaseShowsWhereOneCouldBe() {
    const CaseBench bench;
    QVERIFY(bench.board() && bench.open());
    QTRY_COMPARE(bench.paper().caseAround()[u"from"].toString(), u"stand_in"_s);
    QVERIFY(std::abs(bench.outline().width() - 240) < 0.01 && std::abs(bench.outline().height() - 108) < 0.01);
    const auto colour = violet(bench.paper());
    QVERIFY2(bench.dashes({-90, 54}, {90, 54}, colour) > 15, qPrintable(QString::number(bench.dashes({-90, 54}, {90, 54}, colour))));
    const auto read = [&bench] { return bench.project.query(u"board"_s, R"({"layout":"layout-1"})"); };
    const auto with = read();
    bench.reference().setCurrentIndex(1);
    QVERIFY(bench.ready());
    QCOMPARE(bench.reference().currentText(), u"No outline"_s);
    QCOMPARE(bench.dashes({-90, 50}, {90, 50}, colour), 0);
    QCOMPARE(read(), with);

    // The tool says that there is nothing to pick from, and leads to Enclosure.
    QVERIFY(bench.start());
    QVERIFY2(bench.said().startsWith(u"There is no case around this board yet."_s), qPrintable(bench.said()));
    QVERIFY(bench.fix(u"Make a case"_s));
}

// R-ELEC-029 TC-3, C3, C5, C7
void ViewportCasePlaceTest::aPartTakesItsPlaceFromAWindowAndTurnsRound() {
    const CaseBench bench;
    QVERIFY(bench.cased() && bench.placeNew(SCREEN, -60, -10) && bench.open());
    const auto id = bench.id();
    bench.paper().select({});
    QVERIFY(bench.start());
    bench.clickAt(-60, -10);
    QCOMPARE(bench.paper().selected(), id);
    bench.clickAt(50, 30);
    QVERIFY2(bench.isNear(bench.middle(id), 4, 2), qPrintable(bench.said()));
    QVERIFY(bench.window.tools().active().isEmpty());
    QVERIFY2(bench.said().contains(u"follows it when the case changes"_s), qPrintable(bench.said()));
    QVERIFY(bench.chip());
    QCOMPARE(bench.chip()->text(), u"Case → Part"_s);

    // It cannot be dragged away from there, and the way out is offered.
    bench.drag({4, 2}, {14, 2});
    QVERIFY(bench.isNear(bench.middle(id), 4, 2));
    QVERIFY2(bench.fix(u"Let go of the case"_s), qPrintable(bench.said()));

    QVERIFY(bench.clickChip());
    QVERIFY(bench.chip());
    QCOMPARE(bench.chip()->text(), u"Part → Case"_s);
    QVERIFY(bench.clickChip());
    QCOMPARE(bench.chip()->text(), u"Case → Part"_s);
}

// R-ELEC-029 C4, V1
void ViewportCasePlaceTest::whatFollowsMovesByItself() {
    const CaseBench bench;
    QVERIFY(bench.cased() && bench.placeNew(SCREEN, 0, 0) && bench.open());
    const auto id = bench.id();
    bench.paper().select(id);
    QVERIFY(bench.start());
    bench.clickAt(50, 30);
    QVERIFY(bench.isNear(bench.middle(id), 4, 2));

    QVERIFY(bench.make(u"attach_sketch"_s, {{u"feature"_s, u"sketch-2"_s}, {u"attachment"_s, QJsonObject{{u"plane"_s, u"top"_s}, {u"offset"_s, 6}, {u"shift"_s, QJsonArray{5, 0}}}}}));
    QTRY_VERIFY(bench.ready() && bench.isNear(bench.middle(id), 9, 2));
    bench.project.undo();
    QVERIFY(bench.ready());
    QVERIFY(bench.isNear(bench.middle(id), 4, 2));
    QVERIFY(bench.project.redoStep().has_value());

    // The other way round the window goes with the part.
    QVERIFY(bench.clickChip());
    QCOMPARE(bench.chip()->text(), u"Part → Case"_s);
    bench.drag({4, 2}, {10, 2});
    QVERIFY2(bench.isNear(bench.middle(id), 10, 2), qPrintable(bench.said()));
    QTRY_VERIFY(bench.ready() && bench.isNear({bench.paper().caseAround()[u"openings"][0][u"x"].toDouble(), bench.paper().caseAround()[u"openings"][0][u"y"].toDouble()}, 10, 2));
}

// R-ELEC-029 C6
void ViewportCasePlaceTest::aLoopIsRefusedWithBothNames() {
    const CaseBench bench;
    QVERIFY(control_case::plate(bench.project, {-120, -54}, {120, 54}, 8, 2) && bench.board() && bench.placeNew(u"tactile-button"_s, 60, 0));
    // The opening that Cutout makes for the button follows it already.
    QVERIFY(bench.make(u"add_board_cutouts"_s, {{u"part"_s, u"part-1"_s}, {u"body"_s, control_case::SHELL}, {u"board"_s, u"board-1"_s}, {u"from"_s, u"controls"_s},
                                               {u"caps"_s, QJsonArray{QJsonObject{{u"controls"_s, QJsonArray{bench.paper().board().isEmpty() ? u"S1"_s : bench.id()}}, {u"shape"_s, u"round"_s}, {u"size"_s, 9}}}}}));
    QVERIFY(bench.open());
    bench.paper().select(bench.id());
    QVERIFY(bench.start());
    bench.clickAt(60, 0);
    QVERIFY2(bench.said().contains(u"One of them has to come first. Nothing was changed."_s) && bench.said().contains(bench.id()), qPrintable(bench.said()));
    QVERIFY(!bench.said().contains(u"drive_cycle"_s));
    QVERIFY(!bench.chip());
}

void ViewportCasePlaceTest::theKeysPickAnOpening() {
    const CaseBench bench;
    QVERIFY(bench.cased() && bench.hole({-100, -10}, {-80, 10}) && bench.placeNew(SCREEN, 0, 0) && bench.open());
    bench.paper().select(bench.id());
    QVERIFY(bench.start());
    QCOMPARE(bench.paper().caseAround()[u"openings"].toArray().size(), 2);
    QTest::keyClick(&bench.paper(), Qt::Key_Right);
    QVERIFY2(bench.said().startsWith(u"Opening 1 of 2"_s), qPrintable(bench.said()));
    QTest::keyClick(&bench.paper(), Qt::Key_Left);
    QVERIFY2(bench.said().startsWith(u"Opening 2 of 2"_s), qPrintable(bench.said()));
    QTest::keyClick(&bench.paper(), Qt::Key_Return);
    QVERIFY(bench.ready());
    QVERIFY(bench.chip());
    QVERIFY(bench.isNear(bench.middle(bench.id()), -90, 0) || bench.isNear(bench.middle(bench.id()), 4, 2));
}

// SCR-ELEC-02 I10
void ViewportCasePlaceTest::aSketchCanBeShownOverTheBoard() {
    const CaseBench bench;
    QVERIFY(bench.cased() && bench.open());
    const int at = bench.reference().findText(u"Case and Sketch 2"_s);
    QVERIFY(at > 1);
    bench.reference().setCurrentIndex(at);
    QVERIFY(bench.ready());
    QVERIFY(!bench.paper().caseAround()[u"reference"].toArray().isEmpty());
    QVERIFY(bench.dashes({-40, 35}, {50, 35}, violet(bench.paper())) > 5);
    bench.reference().setCurrentIndex(0);
    QVERIFY(bench.ready());
    QVERIFY(bench.paper().caseAround()[u"reference"].toArray().isEmpty());
}

void ViewportCasePlaceTest::aLostOpeningIsSaidOnce() {
    const CaseBench bench;
    QVERIFY(bench.cased() && bench.placeNew(SCREEN, 0, 0) && bench.open());
    bench.paper().select(bench.id());
    QVERIFY(bench.start());
    bench.clickAt(50, 30);
    QVERIFY(bench.make(u"delete_feature"_s, {{u"feature"_s, u"extrude-2"_s}}) && bench.ready());
    QTRY_VERIFY2(bench.said().contains(u"is not found for sure"_s), qPrintable(bench.said()));
    QVERIFY(bench.chip() && bench.chip()->text().startsWith(u"⚠"_s));
    auto *fix = bench.fix(u"Let go of the case"_s);
    QVERIFY(fix);
    QTest::mouseClick(fix, Qt::LeftButton);
    QVERIFY(bench.ready());
    QVERIFY(!bench.chip());
}

QTEST_MAIN(ViewportCasePlaceTest)
#include "viewport_case_place_test.moc"
