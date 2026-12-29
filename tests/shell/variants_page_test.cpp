// The Variants tab of the Parameters panel (SCR-PARAM-03): R-PRM-014 TC-2, TC-4 and R-PRM-015 TC-1 to TC-4.
#include "graphics.h"
#include "interface_scale.h"
#include "settings.h"
#include "start_window.h"
#include "tool_register.h"
#include "value_field.h"
#include "variant_bins.h"
#include "variant_pictures.h"
#include "variants_page.h"
#include "variants_show.h"
#include "viewport.h"
#include "waiting.h"

#include <QAbstractButton>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QScrollArea>
#include <QScrollBar>
#include <QTabBar>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
#include <utility>
#include <vector>

namespace {

using Qt::StringLiterals::operator""_s;

const QStringList FOUR{u"Screws"_s, u"Bits"_s, u"Drivers"_s, u"Tools"_s};

// A 3D print project with the bins, in a window with the Parameters panel open at Variants.
struct Bins {
    QTemporaryDir folder;
    Project project;
    Settings settings{QDir(folder.path()).filePath(u"settings.json"_s)};
    std::unique_ptr<StartWindow> window;

    explicit Bins(BinsWith with = {}, bool printer = false) {
        settings.setProfileFolder(QDir(folder.path()).filePath(u"profile"_s));
        settings.setShowsGrid(false);
        project.create(u"print3d"_s);
        if (printer && !runCommand(project, "set_printer", R"({"printer":{"id":"mk4","name":"Prusa MK4","values":{"slip":0.2}}})"))
            qWarning("No printer");
        if (!makeBins(project, with))
            qWarning("The bins of the test were not made");
        window = std::make_unique<StartWindow>(project, settings);
        window->resize(1440, 900);
        window->show();
        openVariants();
    }
    void openVariants() const {
        window->tools().start(u"parameters"_s);
        window->findChild<QTabBar *>(u"SCR-PARAM-01.E8"_s)->setCurrentIndex(1);
        settleLayout();
    }
    VariantsPage &page() const { return *window->findChild<VariantsPage *>(); }
    VariantPictures &pictures() const { return *window->findChild<VariantPictures *>(); }
    QTableWidget &table() const { return *window->findChild<QTableWidget *>(u"SCR-PARAM-03.E2"_s); }
    Viewport &viewport() const { return *window->findChild<Viewport *>(); }
    QString id(const QString &variant) const { return page().variantId(variant); }
    QString value(const QString &name) const {
        for (const auto &one : readParameters(project))
            if (one.name == name)
                return one.text;
        return {};
    }
    QStringList sizes() const { return {value(u"units_x"_s), value(u"units_y"_s), value(u"units_h"_s)}; }
    // The formula that a row keeps for a parameter, as the core has it.
    QString stored(const QString &variant, const QString &parameter) const {
        const auto view = QJsonDocument::fromJson(project.query(u"variants"_s).value_or(QByteArray())).object();
        for (const auto &row : view[u"rows"].toArray())
            if (row[u"name"].toString() == variant)
                for (const auto &one : row[u"values"].toArray())
                    if (one[u"parameter"].toString() == parameterId(project, parameter))
                        return one[u"formula"].toString();
        return {};
    }
    // Clicks the name of a row, as the member brings the model to it.
    void click(const QString &variant) const {
        auto &list = table();
        const auto at = list.visualRect(list.model()->index(page().rowOf(id(variant)), 0)).center();
        QTest::mouseClick(list.viewport(), Qt::LeftButton, {}, at);
    }
    QStringList headings() const {
        QStringList names;
        for (int i = 0; i < table().columnCount(); ++i)
            names << table().horizontalHeaderItem(i)->text();
        return names;
    }
    ValueField *field(const QString &variant, const QString &parameter) const {
        return table().findChild<ValueField *>(u"cell:%1:%2"_s.arg(id(variant), parameterId(project, parameter)));
    }
    QString status(const QString &variant) const { return page().statusOf(id(variant)); }
    void editParameter(const QString &name, const QByteArray &formula) {
        QVERIFY(runCommand(project, "edit_parameter", R"({"parameter":")" + parameterId(project, name).toLatin1() + R"(","formula":")" + formula + "\"}"));
    }
};

bool hasGraphics() { return missingGraphics().isEmpty() || graphicsRequired(); }

class VariantsPageTest : public QObject {
    Q_OBJECT
private slots:
    // R-PRM-014 TC-2: printer values are not offered, a yes/no column has switches, cells refuse what a value field refuses.
    void columnsAndCells() {
        Bins bins({.wall = true}, true);
        const auto boxes = bins.window->findChild<QWidget *>(u"SCR-PARAM-03.E1"_s)->findChildren<QCheckBox *>();
        QVERIFY(!boxes.isEmpty());
        for (const auto *box : boxes)
            QVERIFY2(!box->text().contains(u"slip"_s), qPrintable(box->text()));
        QCOMPARE(bins.headings().mid(1, 6), (QStringList{u"units_x"_s, u"units_y"_s, u"units_h"_s, u"dividers"_s, u"magnets"_s, u"wall"_s}));
        auto *magnets = bins.table().findChild<QComboBox *>(u"cell:%1:%2"_s.arg(bins.id(u"Bits"_s), parameterId(bins.project, u"magnets"_s)));
        QVERIFY(magnets);
        QCOMPARE(magnets->currentText(), u"Yes"_s);
        magnets->setCurrentIndex(magnets->findText(u"No"_s));
        QVERIFY(rebuilt(bins.project));
        QCOMPARE(bins.stored(u"Bits"_s, u"magnets"_s), u"no"_s);

        for (const auto &[typed, why] : {std::pair{u"wall * 2"_s, u"wall"_s}, std::pair{u"15 deg"_s, u"angle"_s}}) {
            auto *wall = bins.field(u"Screws"_s, u"wall"_s);
            QVERIFY(wall);
            wall->line()->setFocus();
            wall->line()->selectAll();
            QTest::keyClicks(wall->line(), typed);
            QTest::keyClick(wall->line(), Qt::Key_Return);
            QVERIFY(rebuilt(bins.project));
            QVERIFY2(wall->problem().contains(why), qPrintable(typed + u" → "_s + wall->problem()));
            QCOMPARE(bins.stored(u"Screws"_s, u"wall"_s), u"1.2"_s);
        }
    }

    // R-PRM-014 TC-4: unticking a column removes its values, one undo brings them back; a project without parameters says what first.
    void untickColumn() {
        Bins bins;
        auto *dividers = bins.window->findChild<QCheckBox *>(u"vary:"_s + parameterId(bins.project, u"dividers"_s));
        QVERIFY(dividers && dividers->isChecked());
        dividers->click();
        QVERIFY(rebuilt(bins.project));
        settleLayout();
        QVERIFY(!bins.headings().contains(u"dividers"_s));
        bins.project.undo();
        QVERIFY(rebuilt(bins.project));
        settleLayout();
        QVERIFY(bins.headings().contains(u"dividers"_s));
        QStringList values;
        for (const auto &name : FOUR)
            values << bins.field(name, u"dividers"_s)->formula();
        QCOMPARE(values, (QStringList{u"0"_s, u"1"_s, u"0"_s, u"2"_s}));

        bins.project.create(u"print3d"_s);
        QVERIFY(rebuilt(bins.project));
        bins.openVariants();
        const auto *empty = bins.window->findChild<QLabel *>(u"variantsEmpty"_s);
        QVERIFY(empty && empty->isVisible());
        QVERIFY2(empty->text().contains(u"Name some sizes first"_s), qPrintable(empty->text()));
    }

    // R-PRM-015 TC-1: a click brings the model to a row, which is highlighted; a value changed by hand highlights none; undo goes back.
    void clickRow() {
        Bins bins;
        QCOMPARE(bins.page().highlighted(), bins.id(u"Bits"_s));
        bins.click(u"Tools"_s);
        QVERIFY(rebuilt(bins.project));
        settleLayout();
        QCOMPARE(bins.sizes(), (QStringList{u"3"_s, u"2"_s, u"6"_s}));
        QCOMPARE(bins.page().highlighted(), bins.id(u"Tools"_s));
        bins.editParameter(u"units_h"_s, "5");
        settleLayout();
        QCOMPARE(bins.page().highlighted(), QString());
        bins.project.undo();
        QVERIFY(rebuilt(bins.project));
        bins.project.undo();
        QVERIFY(rebuilt(bins.project));
        settleLayout();
        QCOMPARE(bins.sizes(), (QStringList{u"2"_s, u"1"_s, u"3"_s}));
        QCOMPARE(bins.page().highlighted(), bins.id(u"Bits"_s));
    }

    // R-PRM-015 TC-2: each row has its picture; the model is at a row's sizes within 400 ms, with less motion as well.
    void picturesAndMovement() {
        if (!hasGraphics())
            QSKIP(qPrintable(missingGraphics()));
        Bins bins;
        for (const auto &name : FOUR)
            QVERIFY2(QTest::qWaitFor([&] { return !bins.pictures().picture(bins.id(name)).isNull(); }, 20000), qPrintable(name));
        for (const auto &name : FOUR)
            QCOMPARE(bins.pictures().picture(bins.id(name)).deviceIndependentSize().toSize(), QSize(VariantPictures::WIDTH, VariantPictures::HEIGHT));
        for (const bool less : {false, true}) {
            bins.viewport().setWantsNoMotion([less] { return less; });
            const auto wanted = less ? u"Screws"_s : u"Drivers"_s;
            const double width = less ? 41.5 : 125.5;
            const auto shows = [&](double wide) {
                return QTest::qWaitFor(
                    [&] {
                        const auto *body = bins.viewport().bodies().find("extrude-1");
                        return body && std::abs(body->bounds.high.x - body->bounds.low.x - wide) < 0.01 && !bins.viewport().isMoving();
                    },
                    20000);
            };
            qint64 took = std::numeric_limits<qint64>::max();
            for (int run = 0; run < 5 && took > 400; ++run) { // the best of some, for a busy computer only adds to it
                if (run > 0) {
                    bins.click(less ? u"Drivers"_s : u"Screws"_s);
                    QVERIFY(shows(less ? 125.5 : 41.5));
                }
                QElapsedTimer clock;
                clock.start();
                bins.click(wanted);
                QVERIFY(shows(width));
                took = std::min(took, clock.elapsed());
            }
            QVERIFY2(took <= 400, qPrintable(u"%1 ms"_s.arg(took)));
        }
    }

    // #330: on the smallest window at 200 % the table shows a row (not only its scroll bars), and the pictures in it are as large as drawn.
    void aRowShowsOnTheSmallestWindow() {
        Bins bins;
        for (const int percent : {100, 200}) {
            setInterfaceScale(percent);
            bins.window->resize(1280, 800);
            settleLayout();
            auto &table = bins.table();
            QVERIFY(table.isVisible());
            const auto picture = scaled(QSize(VariantPictures::WIDTH, VariantPictures::HEIGHT));
            QCOMPARE(table.iconSize(), picture);
            const auto first = table.visualRect(table.model()->index(0, 0));
            QVERIFY2(first.height() >= picture.height(), qPrintable(u"row of %1 px"_s.arg(first.height())));
            QVERIFY2(table.viewport()->rect().contains(first),
                     qPrintable(u"At %1 %: the row %2 is not in the viewport %3x%4"_s.arg(percent).arg(first.height()).arg(table.viewport()->width()).arg(table.viewport()->height())));
            // where the panel is lower than the page, the page scrolls to it
            const auto *scroll = bins.page().findChild<QScrollArea *>(u"variantsScroll"_s);
            QVERIFY(scroll);
            const auto *bar = scroll->verticalScrollBar();
            QVERIFY2(bar->maximum() == 0 || bar->isVisible(), "the page cannot be scrolled");
            if (percent == 200)
                QVERIFY(bar->maximum() > 0);
        }
        setInterfaceScale(100);
    }

    // R-PRM-015 TC-3: Show all puts the bins side by side with their names, a tenth of the widest apart, while the model can be changed.
    void showAll() {
        if (!hasGraphics())
            QSKIP(qPrintable(missingGraphics()));
        Bins bins;
        QVERIFY(QTest::qWaitFor([&] { return !bins.pictures().isReading() && bins.pictures().shapes().size() == 4; }, 20000));
        bins.editParameter(u"dividers"_s, "3");
        QVERIFY(bins.pictures().isReading()); // the variants are built again beside the window
        bins.window->findChild<QAbstractButton *>(u"SCR-PARAM-03.E4"_s)->click();
        QVERIFY(runCommand(bins.project, "add_parameter", R"({"name":"lip","formula":"2","kind":"length"})")); // taken at once
        auto &show = *bins.window->findChild<VariantsShow *>();
        QVERIFY(QTest::qWaitFor([&] { return show.isShowing() && bins.viewport().scene().bodies().size() == 4; }, 20000));
        std::vector<std::pair<double, double>> spans;
        for (const auto &[id, body] : bins.viewport().scene().bodies())
            spans.emplace_back(body->bounds.low.x, body->bounds.high.x);
        std::ranges::sort(spans); // the meshes have floats: a thousandth of a mm is near enough
        for (std::size_t i = 1; i < spans.size(); ++i)
            QVERIFY2(spans[i].first - spans[i - 1].second >= 12.55 - 1e-3, qPrintable(QString::number(spans[i].first - spans[i - 1].second)));
        QCOMPARE(show.names(), FOUR);
        for (const auto &name : FOUR)
            QCOMPARE(bins.status(name), u"✓"_s);
        bins.window->findChild<QAbstractButton *>(u"SCR-PARAM-03.E4"_s)->click();
        QVERIFY(!show.isShowing());
    }

    // R-PRM-015 TC-4: a variant that cannot be built says why in its row, and the others are built all the same.
    void oneThatFails() {
        Bins bins({.wall = true, .fifth = true});
        QVERIFY(QTest::qWaitFor([&] { return !bins.pictures().isReading() && bins.pictures().shapes().size() == 5; }, 30000));
        settleLayout();
        for (const auto &name : FOUR)
            QCOMPARE(bins.status(name), u"✓"_s);
        const auto *thick = bins.pictures().shape(bins.id(u"Thick"_s));
        QVERIFY(thick && !thick->ok && !thick->reason.isEmpty());
        QCOMPARE(bins.status(u"Thick"_s), u"⚠ "_s + thick->reason);
        QVERIFY(bins.page().isRed(bins.id(u"Thick"_s)));
        QVERIFY(!bins.page().isRed(bins.id(u"Tools"_s)));
    }
};

} // namespace

QTEST_MAIN(VariantsPageTest)
#include "variants_page_test.moc"
