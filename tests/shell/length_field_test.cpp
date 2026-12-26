// Lengths in the units of the project: the field and the units in the status bar (R-APP-009 TC-3, R-APP-010 C6).
#include "left_behind.h"
#include "length_field.h"
#include "status_bar.h"

#include <QMenu>
#include <QToolButton>
#include <QtTest>

namespace {

using Qt::StringLiterals::operator""_s;

constexpr auto MILLIMETRES = R"({"units":"mm"})";

QToolButton *unitsButton(StatusBar &bar) { return bar.findChild<QToolButton *>(u"SCR-SHELL-04.E2"_s); }

// Chooses something from the units in the status bar.
void choose(StatusBar &bar, const QString &text) {
    for (auto *action : unitsButton(bar)->menu()->actions())
        if (action->text() == text)
            action->trigger();
}

QStringList checkedUnits(StatusBar &bar) {
    QStringList checked;
    for (const auto *action : unitsButton(bar)->menu()->actions())
        if (action->isChecked())
            checked << action->text();
    return checked;
}

void type(LengthField &field, const QString &text) {
    field.setFocus();
    field.selectAll();
    QTest::keyClicks(&field, text);
    QTest::keyClick(&field, Qt::Key_Return);
}

} // namespace

class LengthFieldTest : public QObject {
    Q_OBJECT
private slots:
    void statusBarAndHover();
    void everyUnitInTheStatusBar();
    void choosingTheSameUnitsIsNoStep();
    void whatIsNoLengthChangesNothing();
    void aRoundedTextIsNotWrittenBack();
    void showsDecimalsWhereItIsAskedTo();
    void escapeBringsItBack();
    void whatIsBeingTypedStays();
};

// R-APP-009 TC-3
void LengthFieldTest::statusBarAndHover() {
    Project project;
    QVERIFY(project.create(u"woodworking"_s));
    QCOMPARE(project.units().id, u"in_fractions"_s);
    StatusBar bar(project);
    LengthField depth(project);
    depth.setLength(25);
    QCOMPARE(depth.text(), u"31/32"_s);
    QCOMPARE(depth.toolTip(), u"25 mm"_s);
    QCOMPARE(unitsButton(bar)->text(), u"in · 1/32"_s);

    choose(bar, u"Millimetres"_s);
    QCOMPARE(depth.text(), u"25"_s);
    QCOMPARE(unitsButton(bar)->text(), u"mm · 0.01"_s);

    project.undo();
    QCOMPARE(depth.text(), u"31/32"_s);
    QCOMPARE(unitsButton(bar)->text(), u"in · 1/32"_s);
    QCOMPARE(depth.length(), 25.0);
}

void LengthFieldTest::everyUnitInTheStatusBar() {
    Project project;
    QVERIFY(project.create(u"machining"_s));
    StatusBar bar(project);
    QCOMPARE(unitsButton(bar)->text(), u"in · 0.001"_s);
    QCOMPARE(checkedUnits(bar), QStringList{u"Inches (decimals)"_s});
    choose(bar, u"Millimetres"_s);
    QCOMPARE(unitsButton(bar)->text(), u"mm · 0.001"_s);
    QCOMPARE(checkedUnits(bar), QStringList{u"Millimetres"_s});
    choose(bar, u"Inches (fractions)"_s);
    QCOMPARE(unitsButton(bar)->text(), u"in · 1/32"_s);
    QCOMPARE(checkedUnits(bar), QStringList{u"Inches (fractions)"_s});
}

void LengthFieldTest::choosingTheSameUnitsIsNoStep() {
    Project project;
    StatusBar bar(project);
    choose(bar, u"Millimetres"_s);
    QVERIFY(!project.undoStep());
    QCOMPARE(checkedUnits(bar), QStringList{u"Millimetres"_s}); // a click must not uncheck it
}

// R-APP-010 TC-2, with a field
void LengthFieldTest::whatIsNoLengthChangesNothing() {
    Project project;
    QVERIFY(project.create(u"woodworking"_s));
    LengthField field(project);
    field.setLength(10);
    const QSignalSpy changes(&field, &LengthField::lengthChanged);
    const struct {
        QString typed, quoted;
    } cases[] = {{u"1 - 3/8"_s, u"1 - 3/8"_s},
                 {u"12 furlongs"_s, u"furlongs"_s},
                 {u"1.234,5"_s, u"1.234,5"_s},
                 {u"3/0"_s, u"3/0"_s}};
    for (const auto &[typed, quoted] : cases) {
        type(field, typed);
        QCOMPARE(field.length(), 10.0);
        QCOMPARE(field.text(), typed);
        QVERIFY2(field.problem().contains(quoted), qPrintable(field.problem()));
        QCOMPARE(field.accessibleDescription(), field.problem());
        QCOMPARE(field.palette().color(QPalette::Base), QColor(0xffc107));
    }
    field.clear();
    QTest::keyClick(&field, Qt::Key_Return);
    QVERIFY(field.problem().contains(u"nothing typed"_s));
    QCOMPARE(changes.size(), 0);

    type(field, u"1 3/8"_s);
    QVERIFY(field.problem().isEmpty());
    QCOMPARE(field.length(), 34.925);
    QCOMPARE(changes.size(), 1);
    QVERIFY(field.palette().color(QPalette::Base) != QColor(0xffc107));
}

// R-APP-009.C4
void LengthFieldTest::aRoundedTextIsNotWrittenBack() {
    Project project;
    QVERIFY(project.create(u"woodworking"_s));
    LengthField field(project);
    field.setLength(25);
    const QSignalSpy changes(&field, &LengthField::lengthChanged);
    type(field, u"31/32"_s);
    QCOMPARE(field.length(), 25.0);
    QCOMPARE(changes.size(), 0);
}

void LengthFieldTest::showsDecimalsWhereItIsAskedTo() {
    Project project;
    QVERIFY(project.create(u"woodworking"_s));
    LengthField field(project);
    field.showExactly();
    field.setLength(17.8); // 0.7008 in, which a fraction would call 11/16
    QCOMPARE(field.text(), u"0.701"_s);
    field.read();
    QCOMPARE(field.length(), 17.8);
    field.setLength(23 * 25.4 / 32);
    QCOMPARE(field.text(), u"23/32"_s);
}

void LengthFieldTest::escapeBringsItBack() {
    Project project;
    LengthField field(project);
    field.setLength(10);
    type(field, u"12 furlongs"_s);
    QVERIFY(!field.problem().isEmpty());
    QTest::keyClick(&field, Qt::Key_Escape);
    QCOMPARE(field.text(), u"10"_s);
    QVERIFY(field.problem().isEmpty());
}

void LengthFieldTest::whatIsBeingTypedStays() {
    Project project;
    QVERIFY(project.create(u"woodworking"_s));
    LengthField field(project);
    field.setLength(25.4);
    field.setFocus();
    field.selectAll();
    QTest::keyClicks(&field, u"2"_s);
    QVERIFY(runCommand(project, "set_units", MILLIMETRES));
    QCOMPARE(field.text(), u"2"_s);
    QTest::keyClick(&field, Qt::Key_Return);
    QCOMPARE(field.length(), 2.0);
}

QTEST_MAIN(LengthFieldTest)
#include "length_field_test.moc"
