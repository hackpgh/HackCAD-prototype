// The field for values: numbers, formulas, suggestions, problems and units (R-PRM-002 TC-3 and TC-4, SCR-PARAM-02).
#include "left_behind.h"
#include "parameters.h"
#include "value_field.h"

#include <QFrame>
#include <QHelpEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSignalSpy>
#include <QVBoxLayout>
#include <QtTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

bool add(Project &project, const QByteArray &name, const QByteArray &formula, const QByteArray &kind = "length") {
    return runCommand(project, "add_parameter", R"({"name":")" + name + R"(","formula":")" + formula + R"(","kind":")" + kind + "\"}");
}

ParameterShown named(const Project &project, const QString &name) {
    for (const auto &parameter : readParameters(project))
        if (parameter.name == name)
            return parameter;
    return {};
}

// A window with a field and something else that can have the focus.
struct Form {
    explicit Form(Project &project, const QString &kind = u"length"_s) : field(new ValueField(project, kind)) {
        auto *layout = new QVBoxLayout(&window);
        layout->addWidget(field);
        next = new QPushButton(u"Next"_s);
        layout->addWidget(next);
        window.resize(260, 200);
        window.show();
        next->setFocus();
    }
    bool ready() { return QTest::qWaitForWindowActive(&window); }
    void edit(const QString &text) const {
        field->line()->setFocus();
        field->line()->selectAll();
        QTest::keyClicks(field->line(), text);
    }
    void press(Qt::Key key) const { QTest::keyClick(field->line(), key); }
    QString text() const { return field->line()->text(); }
    QString below() const {
        for (const auto *label : field->findChildren<QLabel *>())
            if (label->parent() == field && label->isVisible())
                return label->text();
        return {};
    }
    QStringList offered() const {
        QStringList texts;
        const auto *list = field->findChild<QListWidget *>();
        for (int i = 0; list->isVisible() && i < list->count(); ++i)
            texts << list->item(i)->text();
        return texts;
    }
    // What the hover shows, line by line.
    QStringList hover() const {
        QHelpEvent event(QEvent::ToolTip, {5, 5}, field->line()->mapToGlobal(QPoint(5, 5)));
        QApplication::sendEvent(field->line(), &event);
        QStringList texts;
        for (const auto *label : field->findChild<QLabel *>(u"otherUses"_s)->window()->findChildren<QLabel *>())
            if (label->isVisible())
                texts << label->text().split(u'\n');
        return texts;
    }

    QWidget window;
    ValueField *field;
    QPushButton *next = nullptr;
};

} // namespace

class ValueFieldTest : public QObject {
    Q_OBJECT
private slots:
    void init() {
        project = std::make_unique<Project>();
        QVERIFY(project->create(u"print3d"_s));
    }

    void showsValuesInTheUnitsOfTheProject();
    void keepsSizesWhenTheUnitsChange();
    void showsTheNameAndTheOtherUses();
    void offersParametersWhileANameIsTyped();
    void unitsAreNotOfferedAsNames();
    void showsTheResultWhileAFormulaIsTyped();
    void saysWhatIsWrong();
    void enterTabAndEsc();
    void keepsWhatIsTypedWhenTheProjectChanges();
    void showsWhyTheProjectRefused();

private:
    std::unique_ptr<Project> project;
};

// R-PRM-002 TC-4
void ValueFieldTest::showsValuesInTheUnitsOfTheProject() {
    struct Case {
        QString type, units, typed, shown;
        QStringList hover;
    };
    const Case cases[] = {{u"woodworking"_s, {}, u"3/4"_s, u"3/4 in"_s, {u"19.05 mm"_s}},
                          {u"machining"_s, u"in_decimals"_s, u".75"_s, u"0.750 in"_s, {u"19.05 mm"_s}},
                          {u"print3d"_s, {}, u"19.05"_s, u"19.05 mm"_s, {u"0.75 in"_s}}};
    for (const auto &[type, units, typed, shown, hover] : cases) {
        QVERIFY(project->create(type, nullptr, units));
        Form form(*project);
        QVERIFY(form.ready());
        form.edit(typed);
        QCOMPARE(form.below(), u"= "_s + shown);
        form.next->setFocus();
        QCOMPARE(form.text(), shown);
        QCOMPARE(form.below(), QString());
        QCOMPARE(form.hover(), hover);
    }
    // A shown value that is rounded gives its other places on hover (UXR-PARAM-002 C2).
    QVERIFY(project->create(u"print3d"_s));
    Form form(*project);
    form.field->setFormula(u"10/3"_s);
    QCOMPARE(form.text(), u"3.33 mm"_s);
    QCOMPARE(form.hover().value(0), u"3.33333333 mm"_s);
}

// R-PRM-002 TC-3. An extrude stands in for the shell, which is not built yet.
void ValueFieldTest::keepsSizesWhenTheUnitsChange() {
    QVERIFY(add(*project, "wall", "2") && add(*project, "travel", "500", "number") && add(*project, "rail_len", "travel + 100", "number"));
    QVERIFY(runCommand(*project, "create_part", R"({"name":"Rail"})"));
    QVERIFY(runCommand(*project, "add_extrude", R"({"part":"part-1","width":"rail_len","depth":20,"distance":"wall"})"));
    const auto size = [&](double area) {
        for (std::uint32_t face = 1; face <= 6; ++face)
            if (const auto found = project->measureFace(u"extrude-1"_s, face); found && qAbs(found->area - area) < 1e-3)
                return true;
        return false;
    };
    QVERIFY(size(600 * 2) && size(600 * 20));
    Form form(*project);
    form.field->setOwner(named(*project, u"wall"_s).id);
    QCOMPARE(form.text(), u"2 mm"_s);

    QVERIFY(runCommand(*project, "set_units", R"({"units":"in_fractions"})"));
    QVERIFY(size(600 * 2) && size(600 * 20));
    QCOMPARE(form.text(), u"2 mm"_s);
    QCOMPARE(readFormula(*project, u"wall"_s).other, u"2 mm"_s);
    QCOMPARE(readFormula(*project, u"rail_len"_s, u"length"_s).other, u"600 mm"_s);
    QVERIFY(form.ready());
    form.field->line()->setFocus();
    QCOMPARE(form.text(), u"2 mm"_s); // a 2 would be read as inches

    QVERIFY(add(*project, "gap", "3"));
    QCOMPARE(named(*project, u"gap"_s).result.other, u"76.2 mm"_s);
}

// E4, E5 and A1
void ValueFieldTest::showsTheNameAndTheOtherUses() {
    QVERIFY(add(*project, "r_corner", "12") && add(*project, "height", "105"));
    QVERIFY(runCommand(*project, "create_part", R"({"name":"Body"})"));
    QVERIFY(runCommand(*project, "add_extrude", R"({"part":"part-1","width":"r_corner","depth":"r_corner","distance":40})"));
    QVERIFY(runCommand(*project, "add_extrude", R"({"part":"part-1","width":20,"depth":"r_corner","distance":"height"})"));
    Form form(*project);
    form.field->setOwner(u"extrude-2"_s);
    form.field->setFormula(u"r_corner"_s);
    QCOMPARE(form.text(), u"r_corner = 12 mm"_s);
    QCOMPARE(form.field->line()->objectName(), u"SCR-PARAM-02.E4"_s);
    QCOMPARE(form.field->line()->accessibleDescription(), u"from parameter r_corner"_s);
    QCOMPARE(form.field->line()->palette().color(QPalette::Text), QApplication::palette().color(QPalette::LinkVisited));
    const auto hover = form.hover();
    QCOMPARE(hover.size(), 2);
    QCOMPARE(hover[0], u"≈ 0.472 in"_s);
    QVERIFY2(hover[1].startsWith(u"r_corner: ") && !hover[1].contains(u", "), qPrintable(hover[1])); // the first extrude, once

    form.field->setFormula(u"=height - 20"_s);
    QCOMPARE(form.text(), u"height - 20 = 85 mm"_s);
    form.field->setFormula(u"20 + 5"_s);
    QCOMPARE(form.text(), u"20 + 5 = 25 mm"_s);
    QCOMPARE(form.field->line()->palette().color(QPalette::Text), QApplication::palette().color(QPalette::Text)); // no parameter
    form.field->setFormula(u"1 in"_s);
    QCOMPARE(form.text(), u"1 in"_s); // as typed, and what it is here on hover
    QCOMPARE(form.hover(), QStringList{u"25.4 mm"_s});
}

// E2
void ValueFieldTest::offersParametersWhileANameIsTyped() {
    QVERIFY(add(*project, "r_corner", "12") && add(*project, "r_grip", "30") && add(*project, "r_bend", "3") && add(*project, "wall", "2"));
    Form form(*project);
    QVERIFY(form.ready());
    QSignalSpy changes(form.field, &ValueField::formulaChanged);
    form.edit(u"="_s);
    QCOMPARE(form.offered().size(), 4);
    QTest::keyClicks(form.field->line(), u"r_"_s);
    QCOMPARE(form.offered(), QStringList({u"r_corner   12 mm"_s, u"r_grip   30 mm"_s, u"r_bend   3 mm"_s}));
    form.press(Qt::Key_Down);
    form.press(Qt::Key_Return);
    QCOMPARE(form.text(), u"=r_grip"_s);
    QCOMPARE(form.offered(), QStringList());
    QCOMPARE(form.below(), u"= 30 mm"_s);
    QCOMPARE(changes.size(), 0); // that Enter only chose the name
    QTest::keyClicks(form.field->line(), u" + W"_s);
    QCOMPARE(form.offered(), QStringList{u"wall   2 mm"_s});
    form.press(Qt::Key_Tab);
    QCOMPARE(form.text(), u"=r_grip + wall"_s);
    QVERIFY(form.field->line()->hasFocus());
    form.press(Qt::Key_Return);
    QCOMPARE(changes.size(), 1);

    form.edit(u"wall"_s); // a whole name needs no second Enter
    form.press(Qt::Key_Return);
    QCOMPARE(changes.size(), 2);
    QCOMPARE(form.field->formula(), u"wall"_s);

    form.edit(u"r"_s);
    form.press(Qt::Key_Escape); // closes the list, and only then restores
    QCOMPARE(form.offered(), QStringList());
    QCOMPARE(form.text(), u"r"_s);
    form.press(Qt::Key_Escape);
    QCOMPARE(form.text(), u"wall"_s);

    form.edit(u"r_g"_s); // with the mouse
    auto *list = form.field->findChild<QListWidget *>();
    QVERIFY(list->isVisible());
    QTest::mouseClick(list->viewport(), Qt::LeftButton, {}, list->visualItemRect(list->item(0)).center());
    QCOMPARE(form.text(), u"r_grip"_s);
    form.edit(u"r"_s);
    form.next->setFocus();
    QVERIFY(!list->isVisible());
}

void ValueFieldTest::unitsAreNotOfferedAsNames() {
    QVERIFY(add(*project, "mount", "12") && add(*project, "inner", "30"));
    Form form(*project);
    QVERIFY(form.ready());
    form.edit(u"5 m"_s);
    QCOMPARE(form.offered(), QStringList());
    form.edit(u"5 in"_s);
    form.press(Qt::Key_Return);
    QCOMPARE(form.field->formula(), u"5 in"_s);
    form.edit(u"5 * m"_s);
    QCOMPARE(form.offered().size(), 1);
}

// E3 and S1
void ValueFieldTest::showsTheResultWhileAFormulaIsTyped() {
    QVERIFY(add(*project, "height", "105"));
    Form form(*project);
    QVERIFY(form.ready());
    form.edit(u"height - "_s);
    QCOMPARE(form.below(), QString()); // not finished is not wrong
    QTest::keyClicks(form.field->line(), u"2"_s);
    QCOMPARE(form.below(), u"= 103 mm"_s);
    QTest::keyClicks(form.field->line(), u"0"_s);
    QCOMPARE(form.below(), u"= 85 mm"_s);
    QVERIFY(runCommand(*project, "edit_parameter", R"({"parameter":")" + named(*project, u"height"_s).id.toUtf8() + R"(","formula":"200"})"));
    QCOMPARE(form.text(), u"height - 20"_s);
    QCOMPARE(form.below(), u"= 180 mm"_s);
}

// S3, S4, S5 and A1
void ValueFieldTest::saysWhatIsWrong() {
    QVERIFY(add(*project, "a", "10") && add(*project, "b", "a + 1") && add(*project, "tilt", "30", "angle"));
    Form form(*project);
    QVERIFY(form.ready());
    form.field->setOwner(named(*project, u"a"_s).id);
    QSignalSpy changes(form.field, &ValueField::formulaChanged);
    const auto refused = [&](const QString &typed, const QString &problem) {
        form.edit(typed);
        form.press(Qt::Key_Escape); // the list
        if (form.text() != typed)
            form.edit(typed);
        form.press(Qt::Key_Return);
        QCOMPARE(form.text(), typed);
        QCOMPARE(form.below(), problem);
        QCOMPARE(form.field->problem(), problem);
        QCOMPARE(form.field->line()->accessibleDescription(), problem);
        QCOMPARE(form.field->formula(), u"10"_s);
    };
    refused(u"b + 1"_s, u"This goes round in a circle: a → b → a"_s);
    refused(u"tilt"_s, u"This needs a length, but the formula gives an angle"_s);
    refused(u"b *"_s, u"I don't understand this after 'b *'"_s);
    const auto red = [&] {
        const auto picture = form.field->line()->grab().toImage();
        const auto colour = picture.pixelColor(picture.width() / 2, 0);
        return colour.red() > 150 && colour.green() < 90;
    };
    QVERIFY(red());
    form.next->setFocus(); // the text stays, and so does the reason
    QCOMPARE(form.text(), u"b *"_s);
    QCOMPARE(form.below(), u"I don't understand this after 'b *'"_s);
    QVERIFY(red());
    QCOMPARE(changes.size(), 0);
    form.field->line()->setFocus();
    form.field->line()->end(false);
    QTest::keyClicks(form.field->line(), u" 2"_s);
    QCOMPARE(form.below(), u"This goes round in a circle: a → b → a"_s); // no longer what it was
    form.press(Qt::Key_Escape);
    QCOMPARE(form.text(), u"10"_s);
    QVERIFY(!red());
    QCOMPARE(form.field->problem(), QString());
}

// I1
void ValueFieldTest::enterTabAndEsc() {
    Form form(*project);
    QVERIFY(form.ready());
    QSignalSpy changes(form.field, &ValueField::formulaChanged);
    form.edit(u"20 + 5"_s);
    form.press(Qt::Key_Tab);
    QVERIFY(form.next->hasFocus());
    QCOMPARE(changes.size(), 1);
    QCOMPARE(changes.last().first().toString(), u"20 + 5"_s);
    QCOMPARE(form.text(), u"20 + 5 = 25 mm"_s);
    form.field->line()->setFocus();
    QCOMPARE(form.text(), u"20 + 5"_s); // as it was typed
    form.edit(u"7"_s);
    form.press(Qt::Key_Escape);
    QCOMPARE(form.text(), u"20 + 5"_s);
    form.next->setFocus();
    QCOMPARE(changes.size(), 1);
}

void ValueFieldTest::keepsWhatIsTypedWhenTheProjectChanges() {
    QVERIFY(add(*project, "wall", "2"));
    const auto id = named(*project, u"wall"_s).id;
    Form form(*project);
    QVERIFY(form.ready());
    form.field->setOwner(id);
    form.edit(u"4 + 1"_s);
    QVERIFY(runCommand(*project, "edit_parameter", R"({"parameter":")" + id.toUtf8() + R"(","formula":"3"})"));
    QCOMPARE(form.text(), u"4 + 1"_s);
    form.press(Qt::Key_Escape);
    QCOMPARE(form.text(), u"3"_s);
}

void ValueFieldTest::showsWhyTheProjectRefused() {
    Form form(*project);
    QVERIFY(form.ready());
    form.field->setFormula(u"2"_s);
    connect(form.field, &ValueField::formulaChanged, form.field, [&] { form.field->refuse(u"Too thick"_s); });
    form.edit(u"900"_s);
    form.next->setFocus();
    QCOMPARE(form.text(), u"900"_s);
    QCOMPARE(form.below(), u"Too thick"_s);
    QCOMPARE(form.field->formula(), u"2"_s);
    form.field->line()->setFocus();
    form.press(Qt::Key_Escape);
    QCOMPARE(form.text(), u"2"_s);
}

QTEST_MAIN(ValueFieldTest)
#include "value_field_test.moc"
