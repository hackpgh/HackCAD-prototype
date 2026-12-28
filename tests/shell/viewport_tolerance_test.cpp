// The tool Tolerance in the window (R-MACH-002, R-MACH-003, SCR-MACH-02): a size chosen by its face, its label or the list, typed
// values, the fits by their purpose, values of one's own in place of those of a fit, and the same for a dimension on a sheet.
#include "../core/bore_and_pin.h"
#include "app_window.h"
#include "choice_button.h"
#include "drawing_window.h"
#include "fit_list.h"
#include "fit_picture.h"
#include "selection.h"
#include "sheet_tolerance.h"
#include "tolerance_mode.h"
#include "tolerance_panel.h"
#include "tool_register.h"
#include "value_field.h"
#include "viewport.h"
#include "viewport_fixture.h"
#include "waiting.h"

#include <QComboBox>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QtTest>

namespace {

using namespace Qt::StringLiterals;

// The bore and the pin in the window of a machining project.
struct Shop {
    AppWindow app{{}, u"machining"_s};
    Project &project = app.project;
    StartWindow &window = app.window;
    Viewport &view = *app.window.findChild<Viewport *>();
    ToleranceMode &mode = *app.window.findChild<ToleranceMode *>();
    TolerancePanel &panel = mode.panel();
    bool isMade = false;

    explicit Shop(const char *units = "mm") {
        isMade = true;
        for (const auto &command : bore_and_pin_commands(100))
            isMade = isMade && runWritten(project, command);
        isMade = isMade && runCommand(project, "set_units", QByteArray(R"({"units":")") + units + "\"}") && rebuilt(project);
        settleLayout();
    }
    template <typename Widget> Widget &at(const QString &name) const { return *panel.findChild<Widget *>(u"tolerance"_s + name); }
    // Whether the tool comes to a size of the model.
    bool open(const QString &feature, const QString &field) const {
        mode.openWith(feature, field);
        return QTest::qWaitFor([this] { return sizes().count() > 0 && sizes().currentIndex() >= 0; }, 20000);
    }
    QComboBox &sizes() const { return *app.find<QComboBox>(u"toleranceSize"_s); }
    QPushButton &type(const QString &name) const { return at<QPushButton>(u"Type-"_s + name); }
    QLineEdit &upper() const { return *at<ValueField>(u"Upper-length"_s).line(); }
    QLineEdit &lower() const { return *at<ValueField>(u"Lower-length"_s).line(); }
    static void write(QLineEdit &line, const QString &text) {
        line.setFocus();
        line.selectAll();
        QTest::keyClicks(&line, text);
    }
    QString problem() const { return at<QLabel>(u"Problem"_s).text(); }
    QString result() const { return at<QLabel>(u"Result-1"_s).text() + u'\n' + at<QLabel>(u"Result-2"_s).text() + u'\n' + at<QLabel>(u"Result-3"_s).text(); }
    bool ok() const { return at<QPushButton>(u"Ok"_s).isEnabled(); }
    QStringList codes(const QString &list) const {
        QStringList all;
        const auto &box = at<QComboBox>(list);
        for (int i = 0; i < box.count(); ++i)
            all << box.itemText(i);
        return all;
    }
    void pick(const QString &fit) const {
        auto &fits = *panel.findChild<FitList *>();
        for (int i = 0; i < fits.count(); ++i)
            if (fits.item(i)->data(Qt::AccessibleTextRole).toString().startsWith(fit + u','))
                return fits.setCurrentRow(i);
    }
    // The tolerance that the project has for a size.
    QJsonObject kept(const QString &feature, const QString &field) const {
        const auto text = project.query(u"tolerance"_s, QJsonDocument(QJsonObject{{u"feature"_s, feature}, {u"field"_s, field}}).toJson());
        return QJsonDocument::fromJson(text.value_or(QByteArray())).object()["now"_L1].toObject();
    }
};

} // namespace

class ViewportToleranceTest : public QObject {
    Q_OBJECT
private slots:
    void wrongLimitsAreRefused();
    void fitsByTheirPurpose();
    void aFaceALabelAndTheList();
    void valuesOfOnesOwn();
    void inInches();
    void outOfTheTable();
    void asksForTheSide();
    void theKeysReachEverything();
    void fromTheOpenSketch();
    void aDimensionOfTheSheet();
    void anotherSizeOfTheModel();
};

// R-MACH-002 TC-2 (C4), SCR-MACH-02.S2 and I3.
void ViewportToleranceTest::wrongLimitsAreRefused() {
    Shop on;
    QVERIFY(on.isMade);
    QVERIFY(on.open(u"hole-1"_s, u"diameter"_s));
    on.type(u"plusMinus"_s).click();
    QVERIFY(!on.ok()); // nothing is typed yet, and that is no mistake
    QCOMPARE(on.problem(), QString());
    on.write(on.upper(), u"0.05"_s);
    QCOMPARE(on.at<QLabel>(u"Span"_s).text(), u"21.95 to 22.05"_s);
    QTest::keyClick(&on.upper(), Qt::Key_Return);
    QCOMPARE(on.kept(u"hole-1"_s, u"diameter"_s)["type"_L1].toString(), u"plusMinus"_s);
    QVERIFY(on.mode.isOn()); // for the next size

    on.type(u"limits"_s).click();
    QCOMPARE(on.upper().text(), u"22.05"_s); // the same values, said another way
    QCOMPARE(on.lower().text(), u"21.95 mm"_s);
    on.write(on.upper(), u"21.9"_s);
    on.write(on.lower(), u"22.1"_s);
    QCOMPARE(on.problem(), u"The larger size goes on top"_s);
    QVERIFY(!on.ok());
    QTest::keyClick(&on.lower(), Qt::Key_Return);
    QCOMPARE(on.kept(u"hole-1"_s, u"diameter"_s)["type"_L1].toString(), u"plusMinus"_s);

    on.type(u"plusMinus"_s).click();
    on.write(on.upper(), u"-0.1"_s);
    QVERIFY(!on.problem().isEmpty());
    QVERIFY(!on.ok());
    on.mode.escape();
    QVERIFY(on.mode.isOn());
    QVERIFY(on.type(u"plusMinus"_s).isChecked());
    QCOMPARE(on.upper().text(), u"0.05"_s); // as it was
    on.mode.escape();
    QVERIFY(!on.mode.isOn());
    QCOMPARE(on.kept(u"hole-1"_s, u"diameter"_s)["upper"_L1].toString(), u"0.05"_s);
}

// R-MACH-003 TC-4 (C5, C6, C8).
void ViewportToleranceTest::fitsByTheirPurpose() {
    Shop on;
    QVERIFY(on.isMade);
    QVERIFY(on.open(u"hole-1"_s, u"diameter"_s));
    on.type(u"fit"_s).click();
    on.pick(u"Press"_s);
    QVERIFY(on.result().contains(u"overlap"_s, Qt::CaseInsensitive));
    on.pick(u"Sliding"_s);
    QCOMPARE(on.mode.labels(), QStringList{u"Ø22 H7"_s}); // before Enter (I2)
    QCOMPARE(on.codes(u"Hole"_s), QStringList({u"H7"_s, u"H8"_s, u"H9"_s, u"H11"_s}));
    QCOMPARE(on.result(), u"Hole 22.000 to 22.021 mm\nShaft 21.980 to 21.993 mm\nGap 0.007 to 0.041 mm"_s);
    QVERIFY(on.panel.findChild<FitPicture *>()->isVisible());
    QTest::keyClick(on.panel.findChild<FitList *>(), Qt::Key_Return);
    QCOMPARE(on.kept(u"hole-1"_s, u"diameter"_s)["code"_L1].toString(), u"H7"_s);

    QVERIFY(on.open(u"sketch-1"_s, u"across"_s));
    on.type(u"fit"_s).click();
    on.pick(u"Sliding"_s);
    QCOMPARE(on.codes(u"Shaft"_s), QStringList({u"c11"_s, u"d9"_s, u"f7"_s, u"g6"_s, u"h6"_s, u"k6"_s, u"n6"_s, u"p6"_s, u"s6"_s}));
    QTRY_VERIFY(on.mode.labels().contains(u"Ø22 g6"_s));
    on.at<QPushButton>(u"Ok"_s).click();
    QCOMPARE(on.kept(u"sketch-1"_s, u"across"_s)["code"_L1].toString(), u"g6"_s);

    QVERIFY(on.open(u"sketch-1"_s, u"edge"_s)); // S3
    QVERIFY(!on.type(u"fit"_s).isEnabled());
    QCOMPARE(on.at<QLabel>(u"Note"_s).text(), u"Fits are for holes and shafts"_s);
    on.type(u"plusMinus"_s).click();
    QVERIFY(on.upper().isVisible());
}

// SCR-MACH-02.I1: the bore that is selected, a label that is clicked, and the list.
void ViewportToleranceTest::aFaceALabelAndTheList() {
    Shop on;
    QVERIFY(on.isMade);
    QVERIFY(on.open(u"hole-1"_s, u"diameter"_s));
    on.type(u"fit"_s).click();
    on.at<QPushButton>(u"Ok"_s).click();
    on.window.tools().endActive();
    // Every face of the plate, until the one of the bore opens its size.
    auto &selection = on.window.selection();
    on.window.tools().start(u"tolerance"_s);
    QTRY_VERIFY(on.sizes().count() > 0);
    QVERIFY2(on.sizes().currentIndex() == -1, qPrintable(on.sizes().currentText() + QString::number(selection.items().size())));
    bool found = false;
    for (std::uint32_t face = 1; face <= 7 && !found; ++face) {
        selection.set({{.body = "extrude-1", .kind = render::Kind::face, .number = face}});
        found = on.sizes().currentText().endsWith(u"Ø22 H7"_s);
    }
    QVERIFY(found);
    QVERIFY(on.type(u"fit"_s).isChecked());
    selection.clear();
    on.window.tools().endActive();

    on.window.tools().start(u"tolerance"_s);
    QTRY_COMPARE(on.mode.labels(), QStringList{u"Ø22 H7"_s});
    QVERIFY(on.panel.isHidden()); // no size yet
    on.sizes().setCurrentIndex(0);
    Q_EMIT on.sizes().activated(0);
    QVERIFY(on.panel.isVisible());
    on.window.tools().endActive();

    // The label itself, and undo in the window.
    on.window.tools().start(u"tolerance"_s);
    QTRY_VERIFY(on.view.grab().width() > 0 && !on.mode.placeOf(u"hole-1"_s, u"diameter"_s).isEmpty());
    QTest::mouseClick(&on.view, Qt::LeftButton, {}, on.mode.placeOf(u"hole-1"_s, u"diameter"_s).center().toPoint());
    QCOMPARE(on.sizes().currentText(), u"Hole 1 · diameter · Ø22 H7"_s);
    on.project.undo();
    QTRY_COMPARE(on.mode.labels(), QStringList{u"Ø22"_s});
    QVERIFY(on.type(u"none"_s).isChecked());
    on.project.redo();
    QTRY_COMPARE(on.mode.labels(), QStringList{u"Ø22 H7"_s});
    QVERIFY(on.type(u"fit"_s).isChecked());
}

// UXR-MACH-001: where a value comes from, and one's own in its place with a way back.
void ViewportToleranceTest::valuesOfOnesOwn() {
    Shop on;
    QVERIFY(on.isMade);
    QVERIFY(on.open(u"hole-1"_s, u"diameter"_s));
    on.type(u"fit"_s).click();
    QVERIFY(on.at<QLabel>(u"Result-1"_s).toolTip().contains(u"ISO 286-2"_s));
    QVERIFY(on.panel.findChild<FitList *>()->item(0)->toolTip().contains(u"ISO 286-2"_s));
    on.type(u"deviations"_s).click();
    auto &back = on.at<QPushButton>(u"Back"_s);
    QVERIFY(back.isHidden()); // still those of the fit
    QCOMPARE(on.upper().text(), u"0.021"_s);
    on.write(on.upper(), u"0.03"_s);
    QVERIFY(back.isVisible());
    QCOMPARE(back.text(), u"Back to H7"_s);
    QVERIFY(on.at<QLabel>(u"Overtyped"_s).text().contains(u"H7 is +0.021 / 0"_s));
    on.at<QPushButton>(u"Ok"_s).click();
    QVERIFY(back.isVisible()); // it is kept that they are one's own
    back.click();
    QCOMPARE(on.mode.labels(), QStringList{u"Ø22 H7"_s});
}

// Sizes and limits in inches have four places; to switch from the fit to its values does not make them one's own.
void ViewportToleranceTest::inInches() {
    Shop on("in_decimals");
    QVERIFY(on.isMade);
    QVERIFY(on.open(u"hole-1"_s, u"diameter"_s));
    on.type(u"fit"_s).click();
    QVERIFY2(on.result().startsWith(u"Hole 0.8661 to 0.8670 in"_s), qPrintable(on.result()));
    for (const auto &way : {u"deviations"_s, u"limits"_s}) {
        on.type(way).click();
        QVERIFY2(on.at<QPushButton>(u"Back"_s).isHidden(), qPrintable(on.at<QLabel>(u"Overtyped"_s).text()));
    }
    on.write(on.upper(), u"0.8672"_s);
    QVERIFY(on.at<QPushButton>(u"Back"_s).isVisible());
}

// SCR-MACH-02.S1.
void ViewportToleranceTest::outOfTheTable() {
    Shop on;
    QVERIFY(on.isMade);
    QVERIFY(runCommand(on.project, "change_rule", R"({"feature":"sketch-1","rule":"across","value":140})"));
    QVERIFY(rebuilt(on.project));
    QVERIFY(on.open(u"sketch-1"_s, u"across"_s));
    QVERIFY(!on.type(u"fit"_s).isEnabled());
    QCOMPARE(on.at<QLabel>(u"Note"_s).text(), u"Fits cover sizes above 0 and up to 120 mm"_s);
    QVERIFY(on.type(u"plusMinus"_s).isEnabled());
}

// R-MACH-003 TC-5 (C9): a circle that no body uses yet is neither, so the panel asks.
void ViewportToleranceTest::asksForTheSide() {
    Shop on;
    QVERIFY(on.isMade);
    const auto sketch = R"({"part":"part-2","attachment":{"plane":"top","offset":0},"entities":[)" + drawings::circle("circle-1", 0, 90, 11) +
                        R"(],"constraints":[)" + drawings::size_rule("free", "diameter", drawings::ref("circle-1"), 22) + "]}";
    QVERIFY(runCommand(on.project, "add_sketch", QByteArray::fromStdString(sketch)));
    QVERIFY(rebuilt(on.project));
    QVERIFY(on.open(u"sketch-1"_s, u"across"_s));
    on.type(u"fit"_s).click();
    QVERIFY(!on.at<QPushButton>(u"Is-shaft"_s).isVisible()); // the pin is one
    QVERIFY(on.open(u"sketch-2"_s, u"free"_s));
    on.type(u"fit"_s).click();
    QVERIFY(on.at<QPushButton>(u"Is-hole"_s).isVisible());
    QVERIFY(on.at<QPushButton>(u"Is-shaft"_s).isVisible());
    on.at<QPushButton>(u"Is-shaft"_s).click();
    on.pick(u"Sliding"_s);
    on.at<QPushButton>(u"Ok"_s).click();
    QCOMPARE(on.kept(u"sketch-2"_s, u"free"_s)["code"_L1].toString(), u"g6"_s);
}

// SCR-MACH-02.A1: every row is read with its purpose, codes and limits, and every control has a name.
void ViewportToleranceTest::theKeysReachEverything() {
    Shop on;
    QVERIFY(on.isMade);
    QVERIFY(on.open(u"hole-1"_s, u"diameter"_s));
    on.type(u"fit"_s).click();
    const auto &fits = *on.panel.findChild<FitList *>();
    QCOMPARE(fits.count(), 9);
    for (int i = 0; i < fits.count(); ++i) {
        const auto words = fits.item(i)->data(Qt::AccessibleTextRole).toString();
        QVERIFY2(words.contains(u'H') && words.contains(u" to "_s), qPrintable(words));
    }
    for (const auto *control : on.panel.findChildren<QWidget *>())
        if (control->isVisible() && control->focusPolicy() != Qt::NoFocus && !qobject_cast<const QLabel *>(control)) {
            const auto *button = qobject_cast<const QPushButton *>(control);
            QVERIFY2(!control->accessibleName().isEmpty() || (button && !button->text().isEmpty()) || !control->objectName().startsWith("tolerance"_L1),
                     qPrintable(control->objectName()));
        }
    on.type(u"none"_s).setFocus();
    QTest::keyClick(&on.type(u"none"_s), Qt::Key_Return); // chooses it
    QVERIFY(on.type(u"none"_s).isChecked());
    QTest::keyClick(&on.type(u"none"_s), Qt::Key_Return); // and takes it
    QVERIFY(on.kept(u"hole-1"_s, u"diameter"_s).isEmpty());
}

// R-MACH-002 C1 in an open sketch: the tool works on a dimension of it and leaves the sketch open.
void ViewportToleranceTest::fromTheOpenSketch() {
    Shop on;
    QVERIFY(on.isMade);
    on.project.showPlace(u"sketch-1"_s, u"across"_s);
    QTRY_VERIFY(!on.window.tools().held().isEmpty());
    QVERIFY(on.open(u"sketch-1"_s, u"across"_s));
    on.type(u"fit"_s).click();
    on.pick(u"Locating"_s);
    on.at<QPushButton>(u"Ok"_s).click();
    QCOMPARE(on.kept(u"sketch-1"_s, u"across"_s)["code"_L1].toString(), u"h6"_s);
    on.mode.escape();
    QVERIFY(!on.mode.isOn());
    QVERIFY(!on.window.tools().held().isEmpty());
}

// R-MACH-002 C7: a dimension that only the sheet has.
void ViewportToleranceTest::aDimensionOfTheSheet() {
    Drawing app(drawings::plate_with_hole());
    QVERIFY(app.isMade);
    QVERIFY(app.startTool() && app.click({100, 140}) && app.click({100, 128}));
    app.tool().stop();
    app.paper().selectDimension(app.paper().dimensions().first().toObject()["id"_L1].toString());
    auto &box = *app.window.findChild<SheetTolerance *>();
    QVERIFY(box.isVisible());
    box.panel().findChild<QPushButton *>(u"sheetToleranceType-plusMinus"_s)->click();
    auto &line = *box.panel().findChild<ValueField *>(u"sheetToleranceUpper-length"_s)->line();
    line.setFocus();
    QTest::keyClicks(&line, u"0.2"_s);
    QTest::keyClick(&line, Qt::Key_Return);
    QVERIFY(app.isSettled());
    QCOMPARE(app.label(), u"60 ±0.2"_s);
    QVERIFY(!box.panel().isEdited());
}

// A dimension that came from the model has its tolerance there.
void ViewportToleranceTest::anotherSizeOfTheModel() {
    Drawing app(drawings::plate_with_hole());
    QVERIFY(app.isMade);
    auto &import = *drawingOf(app).sheetImport();
    import.start();
    QVERIFY(QTest::qWaitFor([&] { return !import.isRunning() && !app.page().isReading(); }, 20000));
    QVERIFY(!app.paper().dimensions().isEmpty());
    app.paper().selectDimension(app.paper().dimensions().first().toObject()["id"_L1].toString());
    auto &box = *app.window.findChild<SheetTolerance *>();
    QVERIFY(box.panel().isHidden());
    box.findChild<QPushButton *>(u"toleranceInModel"_s)->click();
    auto &mode = *app.window.findChild<ToleranceMode *>();
    QVERIFY(mode.isOn());
    QVERIFY(mode.panel().isVisible());
}

QTEST_MAIN(ViewportToleranceTest)
#include "viewport_tolerance_test.moc"
