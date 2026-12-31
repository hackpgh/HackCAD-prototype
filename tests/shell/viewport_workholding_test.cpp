// What holds the blank, in the panel of a job: clamps with their places, the face in the jaws of a vise from the view, and the grip that a
// member confirms (R-CAM-022, DLG-CAM-01 E6 and E7).
#include "cam_shop.h"
#include "workholding_field.h"

#include <QCheckBox>
#include <QLineEdit>
#include <QListWidget>
#include <QRadioButton>

namespace {

using namespace Qt::StringLiterals;
using cam_shop::Shop;
using joinery_table::INCH;

/** The table top on the CAM tab, with the panel of a new job. */
struct Holding : Shop {
    Holding() {
        [&] { QVERIFY(openPanel()); }();
    }
    void take(const QString &kind) const {
        in<QRadioButton>(kind).click();
        QVERIFY(ready());
    }
    QString said() const { return words(panel(), u"gripText"_s); }
    QCheckBox &checked() const { return in<QCheckBox>(u"gripChecked"_s); }
    void save() const {
        QTest::mouseClick(&ok(), Qt::LeftButton);
        QVERIFY(ready());
        QVERIFY2(!panel().isVisible(), qPrintable(words(panel(), u"jobProblem"_s)));
    }
    QJsonObject kept() const { return job()["setups"_L1][0]["workholding"_L1].toObject(); }
    QJsonObject grip() const { return job()["setups"_L1][0]["grip"_L1].toObject(); }
};

} // namespace

class ViewportWorkholdingTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void clampsAreWhereTheyWerePut();
    void theFaceInTheJaws();
    void aGripIsConfirmedForWhatItIs();
};

VIEWPORT_INIT_TEST_CASE(ViewportWorkholdingTest)

// trace: DLG-CAM-01.E6, R-CAM-022.C1
void ViewportWorkholdingTest::clampsAreWhereTheyWerePut() {
    const Holding shop;
    for (const auto *kind : {"holdClamps", "holdVise", "holdTape"})
        QVERIFY2(!shop.in<QRadioButton>(QString::fromLatin1(kind)).isChecked(), kind);
    QVERIFY(!shop.said().isEmpty());
    QVERIFY(shop.checked().isVisible() && !shop.checked().isChecked());
    shop.take(u"holdClamps"_s);
    auto &list = shop.in<QListWidget>(u"clampList"_s);
    QVERIFY(!list.isVisible());
    for (int i = 0; i < 2; ++i) {
        shop.in<QToolButton>(u"clampAdd"_s).click();
        QVERIFY(shop.ready());
    }
    QCOMPARE(list.count(), 2);
    QCOMPARE(list.currentRow(), 1);
    QVERIFY2(shop.said().startsWith(u"✓"_s), qPrintable(shop.said()));
    QVERIFY(!shop.checked().isVisible());
    shop.type(shop.in<LengthField>(u"clampY"_s), u"2 in"_s);
    shop.type(shop.in<LengthField>(u"clampHeight"_s), u"0"_s); // no clamp is flat
    QVERIFY(shop.in<LengthField>(u"clampHeight"_s).length() > 0.75 * INCH);
    shop.save();
    const auto clamps = shop.kept()["clamps"_L1].toArray();
    QCOMPARE(clamps.size(), 2);
    QVERIFY(clamps[0]["x"_L1].toDouble() < 0);
    QVERIFY(std::abs(clamps[1]["y"_L1].toDouble() - 2 * INCH) < 1e-6);
    QCOMPARE(shop.grip()["holds"_L1].toArray().size(), 2);
    // They are there again, and one goes.
    QVERIFY(shop.openPanel());
    QVERIFY(shop.in<QRadioButton>(u"holdClamps"_s).isChecked());
    QCOMPARE(list.count(), 2);
    shop.in<QToolButton>(u"clampRemove"_s).click();
    QVERIFY(shop.ready());
    shop.save();
    QCOMPARE(shop.kept()["clamps"_L1].toArray().size(), 1);
    QVERIFY(std::abs(shop.kept()["clamps"_L1][0]["y"_L1].toDouble() - 2 * INCH) < 1e-6);
}

// trace: DLG-CAM-01.E6, DLG-CAM-01.E7, R-CAM-022.C1, R-CAM-022.C2
void ViewportWorkholdingTest::theFaceInTheJaws() {
    const Holding shop;
    shop.take(u"holdVise"_s);
    QCOMPARE(shop.words(shop.panel(), u"jawFace"_s), u"Click the face that sits in the jaws"_s);
    QVERIFY(shop.panel().holding().isPicking());
    QVERIFY(!shop.said().startsWith(u"✓"_s));
    shop.look(StandardView::front, 20 * INCH, false);
    shop.click(shop.seen({10 * INCH, 0, 0.375 * INCH}));
    QCOMPARE(shop.words(shop.panel(), u"jawFace"_s), u"✓ 1 face"_s);
    QVERIFY(!shop.panel().holding().isPicking());
    // 3/4 in of a jaw of 25 mm.
    QVERIFY2(shop.said().startsWith(u"✓"_s), qPrintable(shop.said()));
    // Jaws of twice the height touch 38 % of theirs.
    shop.type(shop.in<LengthField>(u"jawHeight"_s), u"50 mm"_s);
    QVERIFY2(shop.said().contains("38 %"_L1), qPrintable(shop.said()));
    QVERIFY(shop.checked().isVisible());
    shop.save();
    QVERIFY(shop.kept()["face"_L1].isObject());
    QCOMPARE(shop.kept()["kind"_L1].toString(), u"vise"_s);
    QCOMPARE(shop.grip()["state"_L1].toString(), u"warned"_s);
    QCOMPARE(shop.grip()["holds"_L1].toArray().size(), 2);
}

// trace: DLG-CAM-01.E7, R-CAM-022.C4, R-CAM-022.C5, R-CAM-022.C6
void ViewportWorkholdingTest::aGripIsConfirmedForWhatItIs() {
    const Holding shop;
    shop.take(u"holdTape"_s);
    QVERIFY(!shop.said().startsWith(u"✓"_s));
    shop.checked().click();
    QVERIFY(shop.ready());
    QVERIFY(shop.checked().isChecked());
    shop.save();
    QVERIFY(shop.grip()["confirmed"_L1].toBool());
    QVERIFY(shop.openPanel());
    QVERIFY(shop.checked().isChecked());
    // Another blank is another grip.
    shop.type(shop.in<LengthField>(u"jobMargin"_s), u"0.9 in"_s);
    QVERIFY(!shop.checked().isChecked());
    shop.save();
    QVERIFY(!shop.grip()["confirmed"_L1].toBool());
}

QTEST_MAIN(ViewportWorkholdingTest)
#include "viewport_workholding_test.moc"
