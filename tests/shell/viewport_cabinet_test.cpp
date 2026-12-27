// The tools Cabinet, Drawers and Panel from boards in the window (R-WOOD-008 to R-WOOD-010, DLG-WOOD-01, SCR-WOOD-05): the sizes and
// what is missing, the list of the panels with their joints and sheets, the pictures of the choices with the section, the slides, and
// the ends of the boards with a joint that is dragged.
#include "app_window.h"
#include "cabinet_facts.h"
#include "cabinet_mode.h"
#include "cabinet_table.h"
#include "drawer_section.h"
#include "drawers_mode.h"
#include "glue_up_mode.h"
#include "graphics.h"
#include "joint_mode.h"
#include "left_behind.h"
#include "library_parts.h"
#include "library_rail.h"
#include "selection.h"
#include "step_edit.h"
#include "stock_cuts.h"
#include "theme.h"
#include "tool_register.h"
#include "value_field.h"
#include "viewport.h"
#include "viewport_fixture.h"
#include "waiting.h"

#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QToolButton>
#include <QtTest>

#include <algorithm>

namespace {

using namespace Qt::StringLiterals;
using cabinet_table::INCH;

struct Shop {
    QTemporaryDir folder;
    AppWindow app{{}, u"woodworking"_s};
    Project &project = app.project;
    StartWindow &window = app.window;

    Shop() { app.settings.setProfileFolder(folder.path()); }
    template <typename Mode> Mode &mode() const { return *window.findChild<Mode *>(); }
    CabinetSection &section() const { return mode<CabinetFacts>().section(); }
    Viewport &view() const { return *window.findChild<Viewport *>(); }

    template <typename Mode> void start(const QString &tool) const {
        window.tools().start(tool);
        settleLayout();
        QVERIFY(answered<Mode>());
    }
    template <typename Mode> bool answered() const {
        return QTest::qWaitFor([this] { return mode<Mode>().isCurrent(); }, 20000);
    }
    bool built() const { return QTest::qWaitFor([this] { return window.tools().active().isEmpty(); }, 20000) && project.waitForRebuild(120000); }
    void type(ValueField *field, const QString &text) const {
        QVERIFY(field);
        field->line()->setFocus();
        field->line()->selectAll();
        QTest::keyClicks(field->line(), text);
        QTest::keyClick(field->line(), Qt::Key_Tab);
    }
    void select(const QString &body) const {
        QVERIFY(QTest::qWaitFor([&] { return view().scene().find(body.toStdString()) != nullptr; }, 20000));
        window.selection().set({{.body = body.toStdString(), .kind = render::Kind::body, .number = 0}});
        settleLayout();
    }
    QJsonObject cabinet() const { return cabinet_table::read(project, u"cabinets"_s)["cabinets"_L1][0].toObject(); }
    QJsonObject panel(const QString &role) const {
        for (const auto &one : cabinet()["panels"_L1].toArray())
            if (one["role"_L1] == role)
                return one.toObject();
        return {};
    }
    // The bodies that the list marks in the view.
    QStringList marked() const {
        render::View seen;
        ViewColours colours;
        colours.accentFace = QColor(0, 0, 255);
        mode<CabinetFacts>().draw(seen, colours);
        QStringList bodies;
        for (const auto &[body, colour] : seen.colours)
            if (colour.blue == 1 && colour.red == 0)
                bodies << QString::fromStdString(body);
        return bodies;
    }
    QPushButton *button(const QString &role, const QString &words) const {
        const auto *row = section().row(role);
        if (!row)
            return nullptr;
        for (auto *one : row->findChildren<QPushButton *>())
            if (one->text() == words)
                return one;
        return nullptr;
    }
};

void pointAt(QWidget *widget, bool there) {
    QEnterEvent enter({5, 5}, {5, 5}, widget->mapToGlobal(QPointF(5, 5)));
    QEvent leave(QEvent::Leave);
    QApplication::sendEvent(widget, there ? static_cast<QEvent *>(&enter) : &leave);
}

QToolButton *picture(const QWidget &panel, const QString &words) {
    for (auto *one : panel.findChildren<QToolButton *>())
        if (one->text() == words)
            return one;
    return nullptr;
}

QString words(const QWidget &panel, const QString &name) {
    const auto *label = panel.findChild<QLabel *>(name);
    return label ? label->text() : QString();
}

} // namespace

class ViewportCabinetTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void aSheetIsPickedFirst();
    void theSizeMakesFivePanels();
    void aSizeWithoutRoomIsRed();
    void aRowMarksItsPanel();
    void aPanelGetsAnotherSheet();
    void theJointOpensFromTheList();
    void theListLeadsToTheTools();
    void theSizeOpensAgain();
    void theChoicesShowTheirGaps();
    void drawersFromTheSelectedCabinet();
    void slidesThatAreTooLong();
    void drawersOpenAgain();
    void theBoardsOfAPanel();
    void lumberIsPickedFirst();
    void aJointIsDragged();
};

VIEWPORT_INIT_TEST_CASE(ViewportCabinetTest)

// DLG-WOOD-01 S1.
void ViewportCabinetTest::aSheetIsPickedFirst() {
    Shop shop;
    shop.start<CabinetMode>(u"cabinet"_s);
    auto &panel = shop.mode<CabinetMode>().panel();
    QCOMPARE(panel.problem(), u"Pick a sheet stock first"_s);
    QVERIFY(!panel.isAcceptable());
    QVERIFY(panel.shelf().isVisible());
    QVERIFY(cabinet_table::useSheet(shop.project));
    QVERIFY(QTest::qWaitFor([&] { return panel.isAcceptable(); }, 20000)); // the panel follows the project
    QVERIFY(panel.problem().isEmpty());
    QVERIFY(!panel.shelf().isVisible());
    QCOMPARE(words(panel, u"stockToUse"_s), u"Made from 3/4 in birch plywood"_s);
}

// R-WOOD-008 C1, C2, C6; DLG-WOOD-01 E1 to E3.
void ViewportCabinetTest::theSizeMakesFivePanels() {
    Shop shop;
    QVERIFY(cabinet_table::useSheet(shop.project));
    shop.start<CabinetMode>(u"cabinet"_s);
    auto &mode = shop.mode<CabinetMode>();
    shop.type(mode.panel().sizes().field(u"width"_s), u"24 in"_s);
    QVERIFY(shop.answered<CabinetMode>());
    QCOMPARE(mode.answer()["boards"_L1].toArray().size(), 5);
    emit mode.panel().accepted();
    QVERIFY(shop.built());
    QCOMPARE(shop.cabinet()["panels"_L1].toArray().size(), 5);
    QCOMPARE(shop.cabinet()["shown"_L1]["width"_L1]["text"_L1].toString(), u"24 in"_s);
    settleLayout();
    QVERIFY(!shop.section().isHidden()); // the new cabinet is selected
    for (const auto &role : {u"top"_s, u"bottom"_s, u"left"_s, u"right"_s, u"back"_s}) {
        QVERIFY(shop.section().row(role));
        QVERIFY(shop.button(role, u"Edit panel"_s));
    }
    shop.project.undo();
    QVERIFY(shop.cabinet().isEmpty()); // one step
}

// R-WOOD-008 C7; S2.
void ViewportCabinetTest::aSizeWithoutRoomIsRed() {
    Shop shop;
    QVERIFY(cabinet_table::useSheet(shop.project));
    shop.start<CabinetMode>(u"cabinet"_s);
    auto &panel = shop.mode<CabinetMode>().panel();
    shop.type(panel.sizes().field(u"width"_s), u"1.4 in"_s);
    QVERIFY(shop.answered<CabinetMode>());
    QVERIFY(!panel.isAcceptable());
    QVERIFY2(panel.problem().contains("width"_L1, Qt::CaseInsensitive), qPrintable(panel.problem()));
    QCOMPARE(shop.mode<CabinetMode>().answer()["field"_L1].toString(), u"width"_s);
}

// R-WOOD-008 TC-3; C6; I2, I3, A1.
void ViewportCabinetTest::aRowMarksItsPanel() {
    Shop shop;
    QVERIFY(cabinet_table::cabinet(shop.project));
    shop.select(u"cabinet-1"_s);
    QVERIFY(!shop.section().isHidden());
    QVERIFY(shop.marked().isEmpty());
    for (const auto &role : {u"top"_s, u"bottom"_s, u"left"_s, u"right"_s, u"back"_s}) {
        const auto body = shop.panel(role)["body"_L1].toString();
        pointAt(shop.section().row(role), true);
        QCOMPARE(shop.marked(), QStringList{body});
        pointAt(shop.section().row(role), false);
        QVERIFY(shop.marked().isEmpty());
        shop.button(role, u"Edit panel"_s)->setFocus(); // the keyboard marks it too
        QCOMPARE(shop.marked(), QStringList{body});
    }
    auto *top = shop.button(u"top"_s, u"Edit panel"_s);
    QCOMPARE(top->accessibleName(), u"Edit panel Top"_s);
    top->click();
    settleLayout();
    QCOMPARE(shop.section().edited(), shop.panel(u"top"_s)["feature"_L1].toString());
    QVERIFY(!shop.section().sheet().isHidden());
    QCOMPARE(QString::fromStdString(shop.window.selection().items().front().body), shop.panel(u"top"_s)["body"_L1].toString());
}

// R-WOOD-008 C5: another sheet and another front edge for one panel, each one step.
void ViewportCabinetTest::aPanelGetsAnotherSheet() {
    Shop shop;
    QVERIFY(cabinet_table::cabinet(shop.project));
    // The sheets that the project uses are offered; the back's is too thin for the groove that holds the back.
    auto half = cabinet_table::stock(u"own-half"_s, u"1/2 in plywood"_s, u"sheet"_s, {0.5, 48, 96});
    QVERIFY(cabinet_table::run(shop.project, u"edit_panel"_s, {{u"feature"_s, shop.panel(u"bottom"_s)["feature"_L1]}, {u"stock"_s, half}}));
    QVERIFY(shop.project.waitForRebuild());
    shop.select(u"cabinet-1"_s);
    shop.button(u"top"_s, u"Edit panel"_s)->click();
    auto &sheet = shop.section().sheet();
    QCOMPARE(sheet.currentText(), u"3/4 in birch plywood"_s);
    const int other = sheet.findText(u"1/2 in plywood"_s);
    QVERIFY(other >= 0);
    sheet.setCurrentIndex(other);
    emit sheet.activated(other);
    const auto stock = shop.panel(u"top"_s)["stock"_L1]["id"_L1].toString();
    QCOMPARE(stock, u"own-half"_s);
    shop.type(&shop.section().offset(), u"-1 in"_s); // at once: the model is still rebuilt
    QVERIFY(QTest::qWaitFor([&] { return std::abs(shop.panel(u"top"_s)["offset"_L1].toDouble() + INCH) < 1e-9; }, 20000));
    QVERIFY(shop.project.waitForRebuild());
    settleLayout();
    QVERIFY(shop.section().sheet().currentText().contains("1/2"_L1));
    shop.project.undo();
    QCOMPARE(shop.panel(u"top"_s)["offset"_L1].toDouble(), 0.0);
    QCOMPARE(shop.panel(u"top"_s)["stock"_L1]["id"_L1].toString(), stock);
    // The step in the timeline opens the same fields.
    shop.window.findChild<StepEdit *>()->edit(shop.panel(u"right"_s)["feature"_L1].toString());
    QCOMPARE(shop.section().edited(), shop.panel(u"right"_s)["feature"_L1].toString());
}

// DLG-WOOD-01 E3: the buttons under the list open the size and the drawers of this cabinet.
void ViewportCabinetTest::theListLeadsToTheTools() {
    Shop shop;
    QVERIFY(cabinet_table::cabinet(shop.project));
    for (const auto &[words, tool] : {std::pair(u"Change size"_s, u"cabinet"_s), std::pair(u"Add drawers"_s, u"drawers"_s)}) {
        shop.select(u"cabinet-1"_s);
        const auto buttons = shop.section().findChildren<QPushButton *>();
        const auto found = std::ranges::find_if(buttons, [&](const auto *one) { return one->text() == words; });
        QVERIFY(found != buttons.end());
        (*found)->click();
        QCOMPARE(shop.window.tools().active(), tool);
        shop.window.tools().endActive();
    }
}

void ViewportCabinetTest::theJointOpensFromTheList() {
    Shop shop;
    QVERIFY(cabinet_table::cabinet(shop.project));
    shop.select(u"cabinet-1"_s);
    QVERIFY(!shop.button(u"top"_s, u"Edit joint"_s)->isHidden());
    shop.button(u"top"_s, u"Edit joint"_s)->click();
    QCOMPARE(shop.window.tools().active(), u"joinery"_s);
    QVERIFY(shop.answered<JointMode>());
    QCOMPARE(shop.mode<JointMode>().panel().kind(), u"rabbet"_s);
    QVERIFY(shop.section().isHidden()); // while a tool is on
}

// C4, C5: the size opens again; what one panel has of its own stays.
void ViewportCabinetTest::theSizeOpensAgain() {
    Shop shop;
    QVERIFY(cabinet_table::cabinet(shop.project));
    const auto shelf = shop.panel(u"top"_s)["feature"_L1].toString();
    QVERIFY(cabinet_table::run(shop.project, u"edit_panel"_s, {{u"feature"_s, shelf}, {u"offset"_s, -10}}));
    QVERIFY(shop.project.waitForRebuild());
    QVERIFY(cabinet_table::run(shop.project, u"edit_panel"_s, {{u"feature"_s, u"cabinet-1"_s}, {u"offset"_s, 5}}));
    QVERIFY(shop.project.waitForRebuild());
    const auto before = shop.panel(u"left"_s);
    shop.select(u"cabinet-1"_s);
    shop.window.findChild<StepEdit *>()->edit(u"cabinet-1"_s);
    auto &panel = shop.mode<CabinetMode>().panel();
    QVERIFY(shop.answered<CabinetMode>());
    QCOMPARE(panel.sizes().field(u"depth"_s)->formula(), u"26 in"_s);
    shop.type(panel.sizes().field(u"height"_s), u"30 in"_s);
    QVERIFY(shop.answered<CabinetMode>());
    emit panel.accepted();
    QVERIFY(shop.built());
    QCOMPARE(shop.cabinet()["shown"_L1]["height"_L1]["text"_L1].toString(), u"30 in"_s);
    QCOMPARE(shop.panel(u"top"_s)["offset"_L1].toDouble(), -10.0);
    QCOMPARE(shop.panel(u"left"_s)["offset"_L1].toDouble(), before["offset"_L1].toDouble());
}

// R-WOOD-009 TC-4; C8; E4, E6, E7, A1.
void ViewportCabinetTest::theChoicesShowTheirGaps() {
    Shop shop;
    QVERIFY(cabinet_table::cabinet(shop.project));
    shop.start<DrawersMode>(u"drawers"_s); // the only cabinet needs no click
    auto &panel = shop.mode<DrawersMode>().panel();
    for (const auto &name : {u"Even"_s, u"Graduated"_s, u"Overlay"_s, u"Inset"_s}) {
        auto *choice = picture(panel, name);
        QVERIFY2(choice, qPrintable(name));
        QVERIFY(!choice->icon().isNull());
        pointAt(choice, true);
        QVERIFY(panel.section().isVisible());
        QCOMPARE(panel.section().labels(), (QStringList{u"1/2 in slide gap"_s, name == "Inset"_L1 ? u"1/8 in inside the sides"_s : u"3/8 in overlay"_s}));
        pointAt(choice, false);
    }
    QCOMPARE(panel.section().labels().last(), u"3/8 in overlay"_s); // the chosen one again
    QVERIFY(panel.section().accessibleName().contains("1/2 in slide gap"_L1));
}

// R-WOOD-009 C1 to C6; E5; I1.
void ViewportCabinetTest::drawersFromTheSelectedCabinet() {
    Shop shop;
    QVERIFY(cabinet_table::cabinet(shop.project));
    shop.select(u"cabinet-1"_s);
    shop.window.tools().start(u"drawers"_s);
    auto &mode = shop.mode<DrawersMode>();
    QCOMPARE(mode.cabinet(), u"cabinet-1"_s);
    const auto &rail = *shop.window.findChild<LibraryRail *>();
    QVERIFY(QTest::qWaitFor([&] { return rail.parts() != nullptr; }, 20000));
    QVERIFY(shop.answered<DrawersMode>());
    auto *slides = mode.panel().findChild<QComboBox *>();
    QVERIFY(QTest::qWaitFor([&] { return slides->count() > 5; }, 20000));
    QVERIFY(shop.answered<DrawersMode>());
    QCOMPARE(slides->currentText(), u"Longest that fits: 24 in"_s);
    QVERIFY(slides->findText(u"22 in, 1/2 in gap"_s) > 0);
    mode.panel().findChild<QSpinBox *>()->setValue(2);
    picture(mode.panel(), u"Graduated"_s)->click();
    QVERIFY(shop.answered<DrawersMode>());
    QVERIFY(words(mode.panel(), u"drawersOutcome"_s).startsWith("Fronts from the top: "_L1));
    emit mode.panel().accepted();
    QVERIFY(shop.built());
    const auto made = shop.cabinet()["drawers"_L1].toObject();
    QCOMPARE(made["count"_L1].toInt(), 2);
    QCOMPARE(made["heights"_L1].toString(), u"graduated"_s);
    QCOMPARE(made["slide"_L1].toString(), u"24 in"_s);
}

// R-WOOD-009 C7; S3.
void ViewportCabinetTest::slidesThatAreTooLong() {
    Shop shop;
    QVERIFY(cabinet_table::useSheet(shop.project));
    QVERIFY(cabinet_table::run(shop.project, u"add_cabinet"_s, {{u"width"_s, u"21 in"_s}, {u"depth"_s, u"20 in"_s}, {u"height"_s, u"27 in"_s}}));
    QVERIFY(shop.project.waitForRebuild());
    shop.window.tools().start(u"drawers"_s);
    auto &panel = shop.mode<DrawersMode>().panel();
    auto *slides = panel.findChild<QComboBox *>();
    QVERIFY(QTest::qWaitFor([&] { return slides->findText(u"22 in, 1/2 in gap"_s) > 0; }, 20000));
    slides->setCurrentIndex(slides->findText(u"22 in, 1/2 in gap"_s));
    emit slides->activated(slides->currentIndex());
    QVERIFY(shop.answered<DrawersMode>());
    QVERIFY(!panel.isAcceptable());
    QVERIFY2(panel.problem().contains("22 1/2 in"_L1), qPrintable(panel.problem()));
    QVERIFY(panel.shorter().isVisible());
    QCOMPARE(panel.shorter().text(), u"Use 18 in slides"_s);
    panel.shorter().click();
    QVERIFY(shop.answered<DrawersMode>());
    QVERIFY(panel.isAcceptable());
    QCOMPARE(slides->currentText(), u"18 in, 1/2 in gap"_s);
    QVERIFY(panel.shorter().isHidden());
}

void ViewportCabinetTest::drawersOpenAgain() {
    Shop shop;
    QVERIFY(cabinet_table::cabinet(shop.project));
    QVERIFY(cabinet_table::drawers(shop.project, 1));
    const auto slide = shop.cabinet()["drawers"_L1]["slide"_L1].toString();
    shop.window.findChild<StepEdit *>()->edit(shop.cabinet()["drawers"_L1]["feature"_L1].toString());
    QCOMPARE(shop.window.tools().active(), u"drawers"_s);
    auto &panel = shop.mode<DrawersMode>().panel();
    QVERIFY(shop.answered<DrawersMode>());
    QVERIFY(panel.findChild<QComboBox *>()->currentText().startsWith(slide));
    picture(panel, u"Inset"_s)->click();
    QVERIFY(shop.answered<DrawersMode>());
    emit panel.accepted();
    QVERIFY(shop.built());
    QCOMPARE(shop.cabinet()["drawers"_L1]["fronts"_L1].toString(), u"inset"_s);
    QCOMPARE(shop.cabinet()["drawers"_L1]["slide"_L1].toString(), slide);
}

// R-WOOD-010 TC-3; C1, C6; SCR-WOOD-05 E1 to E3, S1, A1.
void ViewportCabinetTest::theBoardsOfAPanel() {
    Shop shop;
    QVERIFY(cabinet_table::useLumber(shop.project));
    shop.start<GlueUpMode>(u"glue_up"_s);
    auto &panel = shop.mode<GlueUpMode>().panel();
    QCOMPARE(panel.ends().boards().size(), 4);
    QCOMPARE(words(panel, u"glueUpBoards"_s), u"4 boards, 5 1/2 in each"_s);
    QCOMPARE(words(panel, u"glueUpHint"_s), u"Alternating rings keep the top flatter"_s);
    QCOMPARE(panel.ends().accessibleName(), u"Board ends: 4 boards, their rings up and down in turn"_s);
    // The rings are seen: the wood of a board is not of one colour across its middle.
    const auto picture = panel.ends().grab().toImage();
    QSet<QRgb> colours;
    for (int x = picture.width() / 20; x < picture.width() / 5; ++x)
        colours << picture.pixel(x, picture.height() * 2 / 5);
    QVERIFY2(colours.size() > 3, qPrintable(QString::number(colours.size())));
    QVERIFY(panel.ends().boards()[0].ringsUp != panel.ends().boards()[1].ringsUp);
    shop.type(panel.sizes().field(u"width"_s), u"5 in"_s);
    QVERIFY(shop.answered<GlueUpMode>());
    QCOMPARE(panel.ends().boards().size(), 1);
    QCOMPARE(words(panel, u"glueUpHint"_s), u"One board is wide enough"_s);
    shop.type(panel.sizes().field(u"width"_s), u"22 in"_s);
    QVERIFY(shop.answered<GlueUpMode>());
    emit panel.accepted();
    QVERIFY(shop.built());
    settleLayout();
    const auto *made = shop.mode<StockCutFacts>().shown();
    QVERIFY(made);
    QCOMPARE(made->boards, u"4 boards, 5 1/2 in each"_s);
    QVERIFY(words(shop.window, u"stockOfBody"_s).contains(made->boards));
}

// S2.
void ViewportCabinetTest::lumberIsPickedFirst() {
    Shop shop;
    shop.start<GlueUpMode>(u"glue_up"_s);
    auto &panel = shop.mode<GlueUpMode>().panel();
    QCOMPARE(panel.problem(), u"Pick a lumber stock first"_s);
    QVERIFY(!panel.isAcceptable());
    QVERIFY(panel.shelf().isVisible());
}

// R-WOOD-010 C3; I2.
void ViewportCabinetTest::aJointIsDragged() {
    Shop shop;
    QVERIFY(cabinet_table::useLumber(shop.project));
    shop.start<GlueUpMode>(u"glue_up"_s);
    auto &mode = shop.mode<GlueUpMode>();
    const auto at = mode.answer()["at"_L1];
    const double x = at[0].toDouble() + 22 * INCH, y = at[1].toDouble() + 5.5 * INCH, z = 0.75 * INCH;
    auto camera = shop.view().camera();
    const std::array corners{Vec3{at[0].toDouble(), at[1].toDouble(), 0}, Vec3{at[0].toDouble() + 44 * INCH, at[1].toDouble() + 22 * INCH, z}};
    camera.fit(corners, {double(shop.view().width()), double(shop.view().height())});
    shop.view().setCamera(camera);
    const auto seen = [&](double across) {
        const auto place = shop.view().camera().project({x, across, z}, {double(shop.view().width()), double(shop.view().height())}).at;
        return QPointF(place.x, place.y).toPoint();
    };
    QTest::mousePress(&shop.view(), Qt::LeftButton, {}, seen(y));
    QTest::mouseMove(&shop.view(), seen(y + INCH));
    QTest::mouseRelease(&shop.view(), Qt::LeftButton, {}, seen(y + INCH));
    QCOMPARE(mode.moved().size(), 3);
    QVERIFY2(std::abs(mode.moved()[0] - INCH) < INCH / 2, qPrintable(QString::number(mode.moved()[0])));
    QVERIFY(shop.answered<GlueUpMode>());
    const double first = mode.panel().ends().boards()[0].width;
    QVERIFY(std::abs(first - 5.5 * INCH - mode.moved()[0]) < 1e-6);
    // Far past the next joint: the board beside it keeps 1 in, and this one is not wider than the lumber.
    QTest::mousePress(&shop.view(), Qt::LeftButton, {}, seen(y + mode.moved()[0]));
    QTest::mouseMove(&shop.view(), seen(y + 9 * INCH));
    QTest::mouseRelease(&shop.view(), Qt::LeftButton, {}, seen(y + 9 * INCH));
    QVERIFY(shop.answered<GlueUpMode>());
    QVERIFY2(mode.panel().isAcceptable(), qPrintable(mode.panel().problem()));
    QVERIFY(std::abs(mode.panel().ends().boards()[0].width - 7.25 * INCH) < 1e-6);
    emit mode.panel().accepted();
    QVERIFY(shop.built());
    const auto made = cabinet_table::read(shop.project, u"glue_ups"_s)["panels"_L1][0].toObject();
    QVERIFY(std::abs(made["boards"_L1][0]["width"_L1].toDouble() - 7.25 * INCH) < 1e-6);
    // Opened again it still has them.
    shop.window.findChild<StepEdit *>()->edit(made["feature"_L1].toString());
    QVERIFY(shop.answered<GlueUpMode>());
    QVERIFY(std::abs(mode.panel().ends().boards()[0].width - 7.25 * INCH) < 1e-6);
}

QTEST_MAIN(ViewportCabinetTest)
#include "viewport_cabinet_test.moc"
