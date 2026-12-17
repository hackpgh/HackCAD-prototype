// New names in a field, parameters made of sizes, and the uses of a value (R-PRM-006, R-PRM-007, R-PRM-008, DLG-PARAM-01).
#include "value_form.h"

#include <QMenu>
#include <QSignalSpy>

#include <memory>

using Qt::StringLiterals::operator""_s;

namespace {

// A window whose field is the distance of an extrude.
struct Extrude : Form {
    Extrude(Project &of, const QString &id, const QString &field_ = u"distance"_s) : Form(of), project(of) {
        field->setOwner(id, field_);
        field->setLabel(u"Distance"_s);
        field->setFormula(formulaNow(id, field_));
        QObject::connect(field, &ValueField::formulaChanged, field, [this, id, field_](const QString &formula) {
            QJsonObject arguments{{u"feature"_s, id}, {field_, formula}};
            if (!field->create().isEmpty())
                arguments[u"create"_s] = createArgument(field->create());
            if (!runCommand(project, "edit_extrude", QJsonDocument(arguments).toJson(QJsonDocument::Compact)))
                field->refuse(project.problem());
        });
    }
    QString formulaNow(const QString &id, const QString &name) const {
        for (const auto &one : readParameters(project))
            for (const auto &use : one.uses)
                if (use.id == id && use.field == name)
                    return one.name;
        return u"10"_s;
    }
    Project &project;
};

QStringList labels(const QDialog &dialog, const QString &name) {
    QStringList texts;
    for (const auto *label : dialog.findChildren<QLabel *>(name))
        if (label->isVisible())
            texts << label->text();
    return texts;
}

void choose(const ValueField &field, const QString &action) {
    QContextMenuEvent event(QContextMenuEvent::Mouse, {5, 5}, field.line()->mapToGlobal(QPoint(5, 5)));
    QApplication::sendEvent(field.line(), &event);
    auto *menu = field.line()->findChild<QMenu *>(u"valueMenu"_s);
    QVERIFY(menu);
    auto *found = menu->findChild<QAction *>(action);
    QVERIFY(found && found->isEnabled());
    menu->close();
    found->trigger();
}

} // namespace

class NewParameterTest : public QObject {
    Q_OBJECT
private slots:
    void init() {
        project = std::make_unique<Project>();
        QVERIFY(project->create(u"print3d"_s));
        QVERIFY(runCommand(*project, "create_part", R"({"name":"Body"})"));
        QVERIFY(runCommand(*project, "add_extrude", R"({"part":"part-1","width":20,"depth":30,"distance":10})"));
    }

    void aNewNameAsksForItsValue();
    void nothingIsMadeWithoutAYes();
    void suggestionsWithTheKeys();
    void twoNewNamesAndEsc();
    void everyNameGetsItsValue();
    void refusedTextStays();
    void aNameThatCannotHelpIsNotAskedFor();
    void fromALabel();
    void aNameThatExistsOrIsNone();
    void doubleClickChangesTheParameter();
    void namesAndFormulasAreAnnounced();

private:
    std::unique_ptr<Project> project;
};

// R-PRM-006 TC-1, in the field of an extrude.
void NewParameterTest::aNewNameAsksForItsValue() {
    Extrude form(*project, u"extrude-1"_s);
    QVERIFY(windowHasKeys(form.window));
    QSignalSpy entered(form.field, &ValueField::entered);
    form.edit(u"=grid"_s);
    inTheDialog([&](QDialog &dialog) {
        QCOMPARE(dialog.objectName(), u"DLG-PARAM-01"_s);
        QCOMPARE(labels(dialog, u"DLG-PARAM-01.E1"_s), QStringList{u"grid is new. Value?"_s});
        auto *line = fieldsIn(dialog).first()->line();
        QCOMPARE(line->text(), u"10"_s);
        QVERIFY(line->hasSelectedText());
        QTest::keyClick(line, Qt::Key_Return);
    });
    form.press(Qt::Key_Return);
    QCOMPARE(entered.size(), 1);
    QCOMPARE(named(*project, u"grid"_s).text, u"10"_s);
    QCOMPARE(named(*project, u"grid"_s).uses.size(), 1);
    QCOMPARE(form.field->formula(), u"=grid"_s);
    QVERIFY(windowHasKeys(form.window));
    form.next->setFocus();
    QCOMPARE(form.text(), u"grid = 10 mm"_s);
    project->undo();
    QVERIFY(readParameters(*project).isEmpty());
}

// Leaving the field never makes a parameter of a mistyped name.
void NewParameterTest::nothingIsMadeWithoutAYes() {
    QVERIFY(add(*project, "wall", "2"));
    Extrude form(*project, u"extrude-1"_s);
    QVERIFY(windowHasKeys(form.window));
    form.edit(u"wal * 2"_s);
    form.next->setFocus();
    QVERIFY(!QApplication::activeModalWidget());
    QCOMPARE(form.text(), u"wal * 2"_s);
    QCOMPARE(form.below(), u"wal is not a parameter yet. Press Enter to make it, or pick another name"_s);
    QCOMPARE(readParameters(*project).size(), 1);
    QCOMPARE(form.field->formula(), u"10"_s);
}

// R-PRM-006 TC-2
void NewParameterTest::suggestionsWithTheKeys() {
    QVERIFY(add(*project, "drywall", "12") && add(*project, "wall", "2") && add(*project, "wall_top", "3"));
    Extrude form(*project, u"extrude-1"_s);
    QVERIFY(windowHasKeys(form.window));
    form.edit(u"wa"_s);
    QCOMPARE(form.offered(), QStringList({u"wall   2 mm"_s, u"wall_top   3 mm"_s, u"drywall   12 mm"_s}));
    form.press(Qt::Key_Down);
    form.press(Qt::Key_Tab);
    QCOMPARE(form.text(), u"wall_top"_s);
    QCOMPARE(form.below(), u"= 3 mm"_s);
    // A new name that stands inside another one is not replaced by it.
    form.edit(u"rywal"_s);
    QCOMPARE(form.offered(), QStringList{u"drywall   12 mm"_s});
    inTheDialog([](QDialog &dialog) {
        QCOMPARE(labels(dialog, u"DLG-PARAM-01.E1"_s), QStringList{u"rywal is new. Value?"_s});
        dialog.reject();
    });
    form.press(Qt::Key_Return);
    QCOMPARE(form.text(), u"rywal"_s);
}

// R-PRM-006 TC-4
void NewParameterTest::twoNewNamesAndEsc() {
    Extrude form(*project, u"extrude-1"_s);
    QVERIFY(windowHasKeys(form.window));
    form.edit(u"=base_h + lip_h"_s);
    inTheDialog([](QDialog &dialog) {
        QCOMPARE(labels(dialog, u"DLG-PARAM-01.E1"_s), QStringList({u"base_h is new. Value?"_s, u"lip_h is new. Value?"_s}));
        const auto fields = fieldsIn(dialog);
        QCOMPARE(fields[0]->line()->text(), QString()); // 10 would be a guess
        QTest::keyClicks(fields[0]->line(), u"8"_s);
        QTest::keyClick(fields[0]->line(), Qt::Key_Return);
        QVERIFY(fields[1]->line()->hasFocus());
        QTest::keyClicks(fields[1]->line(), u"3"_s);
        QTest::keyClick(fields[1]->line(), Qt::Key_Escape);
    });
    form.press(Qt::Key_Return);
    QVERIFY(readParameters(*project).isEmpty());
    QCOMPARE(form.text(), u"=base_h + lip_h"_s);
    QVERIFY(windowHasKeys(form.window));
    QVERIFY(form.field->line()->hasFocus());
    QCOMPARE(form.field->formula(), u"10"_s);
}

void NewParameterTest::everyNameGetsItsValue() {
    Extrude form(*project, u"extrude-1"_s);
    QVERIFY(windowHasKeys(form.window));
    form.edit(u"=base_h + lip_h"_s);
    inTheDialog([](QDialog &dialog) {
        const auto fields = fieldsIn(dialog);
        auto *make = dialog.findChild<QWidget *>(u"DLG-PARAM-01.E4"_s)->findChildren<QPushButton *>().last();
        QTest::mouseClick(make, Qt::LeftButton);
        QCOMPARE(labels(dialog, u"newParameterProblem"_s), QStringList{u"Give base_h a value first"_s});
        QTest::keyClicks(fields[0]->line(), u"8"_s);
        QTest::keyClicks(fields[1]->line(), u"base_h"_s); // it is not there yet either
        QTest::mouseClick(make, Qt::LeftButton);
        QVERIFY(dialog.isVisible());
        fields[1]->line()->setFocus();
        fields[1]->line()->selectAll();
        QTest::keyClicks(fields[1]->line(), u"3 + 1"_s);
        QTest::keyClick(fields[1]->line(), Qt::Key_Return);
    });
    form.press(Qt::Key_Return);
    QCOMPARE(named(*project, u"lip_h"_s).text, u"3 + 1"_s);
    QCOMPARE(readFormula(*project, u"base_h + lip_h"_s).shown, u"12 mm"_s);
    project->undo();
    QVERIFY(readParameters(*project).isEmpty());
}

// R-PRM-006 TC-5
void NewParameterTest::refusedTextStays() {
    Extrude form(*project, u"extrude-1"_s);
    QVERIFY(windowHasKeys(form.window));
    form.edit(u"12 +"_s);
    form.press(Qt::Key_Return);
    QCOMPARE(form.text(), u"12 +"_s);
    QCOMPARE(form.below(), u"I don't understand this after '12 +'"_s);
    QCOMPARE(form.field->formula(), u"10"_s);
}

void NewParameterTest::aNameThatCannotHelpIsNotAskedFor() {
    Extrude form(*project, u"extrude-1"_s);
    QVERIFY(windowHasKeys(form.window));
    QVERIFY(add(*project, "tilt", "30", "angle"));
    form.edit(u"tilt + grid"_s);
    form.press(Qt::Key_Escape); // the list
    form.press(Qt::Key_Return);
    QVERIFY(!QApplication::activeModalWidget());
    QVERIFY(!form.below().isEmpty());
    QCOMPARE(readParameters(*project).size(), 1);
}

// R-PRM-007 TC-1; the fields of two extrudes stand in for the fillets, which are not built yet.
void NewParameterTest::fromALabel() {
    QVERIFY(runCommand(*project, "add_extrude", R"({"part":"part-1","width":12,"depth":12,"distance":12})"));
    const auto volume = [&] { return project->measureFace(u"extrude-1"_s, 1)->area; };
    const auto before = volume();
    Extrude first(*project, u"extrude-1"_s);
    first.field->setLabel(u"Corner radius"_s);
    QVERIFY(windowHasKeys(first.window));
    inTheDialog([](QDialog &dialog) {
        auto *name = dialog.findChild<QLineEdit *>(u"DLG-PARAM-01.E3"_s);
        QCOMPARE(name->text(), u"corner_radius"_s);
        QCOMPARE(labels(dialog, u"DLG-PARAM-01.E2"_s), QStringList{u"10 mm"_s});
        QTest::keyClick(name, Qt::Key_Return);
    });
    choose(*first.field, u"makeParameter"_s);
    QCOMPARE(first.text(), u"corner_radius = 10 mm"_s);
    QCOMPARE(named(*project, u"corner_radius"_s).text, u"10"_s);
    QCOMPARE(volume(), before);

    Extrude second(*project, u"extrude-2"_s);
    second.field->setLabel(u"Corner radius"_s);
    second.field->setFormula(u"12"_s);
    QVERIFY(windowHasKeys(second.window));
    inTheDialog([](QDialog &dialog) {
        auto *name = dialog.findChild<QLineEdit *>(u"DLG-PARAM-01.E3"_s);
        QCOMPARE(name->text(), u"corner_radius_2"_s);
        QTest::keyClick(name, Qt::Key_Return);
    });
    choose(*second.field, u"makeParameter"_s);
    QCOMPARE(readParameters(*project).size(), 2);
    QCOMPARE(volume(), before);
    project->undo();
    QCOMPARE(readParameters(*project).size(), 1);
    QCOMPARE(readParameters(*project).first().name, u"corner_radius"_s);
}

// DLG-PARAM-01 S1 and S2
void NewParameterTest::aNameThatExistsOrIsNone() {
    QVERIFY(add(*project, "wall", "2"));
    Extrude form(*project, u"extrude-1"_s);
    QVERIFY(windowHasKeys(form.window));
    inTheDialog([](QDialog &dialog) {
        auto *name = dialog.findChild<QLineEdit *>(u"DLG-PARAM-01.E3"_s);
        const auto type = [&](const QString &text) {
            name->selectAll();
            QTest::keyClicks(name, text);
            QTest::keyClick(name, Qt::Key_Return);
            return labels(dialog, u"newParameterProblem"_s).value(0);
        };
        name->clear();
        QVERIFY(type(QString()).startsWith(u"Give it a name first"));
        const auto bad = type(u"2nd wall"_s);
        QVERIFY2(bad.startsWith(u"A name starts with a letter") && bad.contains(u"You could use "), qPrintable(bad));
        QCOMPARE(type(u"Wall"_s), u"wall exists already (2 mm)"_s);
        auto *another = dialog.findChild<QPushButton *>(u"pickAnother"_s);
        QVERIFY(another->isVisible());
        another->click();
        QCOMPARE(name->text(), u"wall_2"_s);
        QVERIFY(!another->isVisible());
        type(u"wall"_s);
        dialog.findChild<QPushButton *>(u"useExisting"_s)->click();
    });
    choose(*form.field, u"makeParameter"_s);
    QCOMPARE(form.field->formula(), u"wall"_s);
    QCOMPARE(form.text(), u"wall = 2 mm"_s);
    QCOMPARE(readParameters(*project).size(), 1);
}

// R-PRM-008 C5: on "wall = 2 mm" a double click is for wall, and all that uses it follows.
void NewParameterTest::doubleClickChangesTheParameter() {
    QVERIFY(add(*project, "wall", "2"));
    QVERIFY(runCommand(*project, "edit_extrude", R"({"feature":"extrude-1","width":"wall","distance":"wall"})"));
    Extrude form(*project, u"extrude-1"_s);
    QVERIFY(windowHasKeys(form.window));
    QCOMPARE(form.text(), u"wall = 2 mm"_s);
    inTheDialog([](QDialog &dialog) {
        QCOMPARE(dialog.windowTitle(), u"wall"_s);
        QCOMPARE(labels(dialog, u"valueNote"_s), QStringList{u"Changes all 2 places where it is used"_s});
        auto *line = fieldsIn(dialog).first()->line();
        line->selectAll();
        QTest::keyClicks(line, u"3"_s);
        QTest::keyClick(line, Qt::Key_Return);
    });
    QTest::mouseClick(form.field->line(), Qt::LeftButton);
    QTest::mouseDClick(form.field->line(), Qt::LeftButton);
    QTRY_COMPARE(named(*project, u"wall"_s).text, u"3"_s);
    QVERIFY(windowHasKeys(form.window));
    form.next->setFocus();
    QCOMPARE(form.text(), u"wall = 3 mm"_s);

    form.edit(u"4"_s); // only this one
    form.press(Qt::Key_Return);
    QCOMPARE(named(*project, u"wall"_s).text, u"3"_s);
    QCOMPARE(named(*project, u"wall"_s).uses.size(), 1);
}

// R-PRM-008 TC-2
void NewParameterTest::namesAndFormulasAreAnnounced() {
    QVERIFY(add(*project, "wall", "2"));
    const auto purple = QApplication::palette().color(QPalette::LinkVisited);
    struct Case {
        QString formula, text, description;
        bool purple;
    };
    for (const auto &[formula, text, description, coloured] : {Case{u"=wall"_s, u"wall = 2 mm"_s, u"from parameter wall"_s, true},
                                                               Case{u"=wall * 2"_s, u"wall * 2 = 4 mm"_s, u"from parameter wall"_s, true},
                                                               Case{u"5"_s, u"5 mm"_s, {}, false}}) {
        Form form(*project);
        form.field->setFormula(formula);
        QCOMPARE(form.text(), text);
        QCOMPARE(form.field->line()->accessibleDescription(), description);
        QCOMPARE(form.field->line()->palette().color(QPalette::Text) == purple, coloured);
    }
}

QTEST_MAIN(NewParameterTest)
#include "new_parameter_test.moc"
