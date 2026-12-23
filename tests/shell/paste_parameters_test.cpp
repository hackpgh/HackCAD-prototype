// Pasting a set of parameters: the question, what each answer does, and what is refused (R-PRM-011 TC-3, DLG-PARAM-03).
#include "dialogs.h"
#include "left_behind.h"
#include "parameters.h"
#include "paste_parameters_dialog.h"

#include <QAbstractButton>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QtTest>

#include <functional>

namespace {

using Qt::StringLiterals::operator""_s;

void add(Project &project, const QByteArray &name, const QByteArray &formula, const QByteArray &kind = "length") {
    QVERIFY(runCommand(project, "add_parameter", R"({"name":")" + name + R"(","formula":")" + formula + R"(","kind":")" + kind + "\"}"));
}

// The set with all the parameters named, as Copy set writes it.
QString setOf(const Project &project, const QStringList &names) {
    QJsonArray ids;
    for (const auto &parameter : readParameters(project))
        if (names.contains(parameter.name))
            ids << parameter.id;
    const QJsonObject arguments{{u"parameters"_s, ids}, {u"name"_s, u"Gridfinity"_s}};
    return QJsonDocument::fromJson(project.query(u"parameter_set"_s, QJsonDocument(arguments).toJson()).value_or(QByteArray()))[u"text"].toString();
}

// What a project has: each name with its formula and result.
QStringList valuesOf(const Project &project) {
    QStringList all;
    for (const auto &one : readParameters(project))
        all << one.name + u" = "_s + one.text + u" = "_s + one.result.shown;
    return all;
}

template <class Part> Part *part(const QWidget &dialog, const QString &name) { return dialog.findChild<Part *>(name); }

QRadioButton *choice(const QWidget &dialog, const QString &text) {
    for (auto *button : dialog.findChildren<QRadioButton *>())
        if (button->text() == text)
            return button;
    return nullptr;
}

// Pastes and does something in the dialog; false when the dialog never came.
bool withDialog(Project &project, const QString &set, const std::function<void(PasteParametersDialog &)> &act, bool *added = nullptr) {
    return dialogCame<PasteParametersDialog>(
        [&] {
            QString problem;
            const bool done = pasteParameters(project, set, &problem, nullptr);
            if (added)
                *added = done;
        },
        act);
}

} // namespace

class PasteParametersTest : public QObject {
    Q_OBJECT
private slots:
    void aClashIsChosen_data();
    void aClashIsChosen();
    void cancelAddsNothing();
    void saysWhatComesAlong();
    void theSameAlready();
    void aNewNameThatCannotBe();
    void otherTextIsRefused_data();
    void otherTextIsRefused();
    void everyControlHasAName();
    void theGridfinitySetIsBuiltIn();
};

void PasteParametersTest::aClashIsChosen_data() {
    QTest::addColumn<QString>("take");
    QTest::addColumn<QStringList>("values");
    QTest::newRow("Keep mine") << u"Keep mine"_s << QStringList{u"grid = 25 = 25 mm"_s, u"cell = grid * 2 = 50 mm"_s};
    QTest::newRow("Use theirs") << u"Use theirs"_s << QStringList{u"grid = 42 = 42 mm"_s, u"cell = grid * 2 = 84 mm"_s};
    QTest::newRow("a new name") << u"Add as a new name"_s
                                << QStringList{u"grid = 25 = 25 mm"_s, u"grid_2 = 42 = 42 mm"_s, u"cell = grid_2 * 2 = 84 mm"_s};
}

// R-PRM-011 TC-3
void PasteParametersTest::aClashIsChosen() {
    QFETCH(const QString, take);
    QFETCH(const QStringList, values);
    Project from, to;
    add(from, "grid", "42");
    add(from, "cell", "grid * 2");
    add(to, "grid", "25");
    const auto set = setOf(from, {u"grid"_s, u"cell"_s});
    bool added = false;
    QVERIFY(withDialog(to, set, [&](PasteParametersDialog &dialog) {
        QCOMPARE(part<QLabel>(dialog, u"DLG-PARAM-03.E1"_s)->text(), u"Add 2 parameters from Gridfinity"_s);
        QCOMPARE(part<QLineEdit>(dialog, u"DLG-PARAM-03.E4"_s)->text(), u"Gridfinity"_s);
        QVERIFY(choice(dialog, u"Keep mine"_s)->isChecked()); // beforehand
        QCOMPARE(choice(dialog, u"Keep mine"_s)->accessibleDescription(), u"grid: yours is 25 mm, the set has 42 mm"_s);
        choice(dialog, take)->click();
        part<QPushButton>(dialog, u"addSet"_s)->click();
    }, &added));
    QVERIFY(added);
    auto now = valuesOf(to), wanted = values;
    now.sort();
    wanted.sort();
    QCOMPARE(now, wanted);
    for (const auto &one : readParameters(to))
        QCOMPARE(one.group, one.name == u"grid" ? QString() : u"Gridfinity"_s); // mine stays in its place
    to.undo(); // one step for all of it
    QCOMPARE(valuesOf(to), QStringList{u"grid = 25 = 25 mm"_s});
}

void PasteParametersTest::cancelAddsNothing() {
    Project from, to;
    add(from, "grid", "42");
    QVERIFY(withDialog(to, setOf(from, {u"grid"_s}), [](PasteParametersDialog &dialog) {
        QCOMPARE(part<QLabel>(dialog, u"DLG-PARAM-03.E1"_s)->text(), u"Add 1 parameter from Gridfinity"_s);
        QTest::keyClick(&dialog, Qt::Key_Escape);
    }));
    QVERIFY(valuesOf(to).isEmpty());
    QVERIFY(withDialog(to, setOf(from, {u"grid"_s}), [](PasteParametersDialog &dialog) { part<QPushButton>(dialog, u"cancelPaste"_s)->click(); }));
    QVERIFY(valuesOf(to).isEmpty());
}

// DLG-PARAM-03 S1; the project's own value of that name is used, and the dialog says it.
void PasteParametersTest::saysWhatComesAlong() {
    Project from, to;
    add(from, "wall", "1.2");
    add(from, "count", "3", "number");
    add(from, "grid", "wall * count");
    const auto set = setOf(from, {u"grid"_s});
    QVERIFY(withDialog(to, set, [](PasteParametersDialog &dialog) {
        const auto *rest = part<QLabel>(dialog, u"alongWithSet"_s);
        QVERIFY(rest->isVisible());
        QVERIFY2(rest->text().contains(u"Needs wall; it will be added as 1.2 mm"), qPrintable(rest->text()));
        QVERIFY2(rest->text().contains(u"Needs count; it will be added as the number 3"), qPrintable(rest->text()));
    }));
    add(to, "wall", "2");
    QVERIFY(withDialog(to, set, [](PasteParametersDialog &dialog) {
        const auto text = part<QLabel>(dialog, u"alongWithSet"_s)->text();
        QVERIFY2(text.contains(u"Uses the wall of this project") && !text.contains(u"Needs wall"), qPrintable(text));
        part<QPushButton>(dialog, u"addSet"_s)->click();
    }));
    QVERIFY(valuesOf(to).contains(u"grid = wall * count = 6 mm"_s));
}

// DLG-PARAM-03 S2
void PasteParametersTest::theSameAlready() {
    Project from;
    add(from, "grid", "42");
    QVERIFY(withDialog(from, setOf(from, {u"grid"_s}), [](PasteParametersDialog &dialog) {
        const auto *add = part<QPushButton>(dialog, u"addSet"_s);
        QVERIFY(!add->isEnabled());
        QCOMPARE(part<QLabel>(dialog, u"pasteProblem"_s)->text(), u"You already have all of these"_s);
        QCOMPARE(add->toolTip(), u"You already have all of these"_s);
    }));
}

void PasteParametersTest::aNewNameThatCannotBe() {
    Project from, to;
    add(from, "grid", "42");
    add(to, "grid", "25");
    add(to, "wall", "2");
    QVERIFY(withDialog(to, setOf(from, {u"grid"_s}), [](PasteParametersDialog &dialog) {
        auto *add = part<QPushButton>(dialog, u"addSet"_s);
        QVERIFY(!add->isEnabled()); // there is nothing to add while mine is kept
        auto *name = part<QWidget>(dialog, u"DLG-PARAM-03.E3"_s)->findChild<QLineEdit *>();
        QVERIFY(!name->isEnabled());
        choice(dialog, u"Add as a new name"_s)->click();
        QVERIFY(name->isEnabled());
        QCOMPARE(name->text(), u"grid_2"_s);
        QVERIFY(add->isEnabled());
        for (const auto &bad : {u"wall"_s, u"2 b"_s, QString()}) {
            name->setText(bad);
            QVERIFY2(!add->isEnabled(), qPrintable(bad));
            QVERIFY(part<QLabel>(dialog, u"pasteProblem"_s)->isVisible());
        }
        name->setText(u"raster"_s);
        QVERIFY(add->isEnabled());
        add->click();
    }));
    QVERIFY(valuesOf(to).contains(u"raster = 42 = 42 mm"_s));
}

void PasteParametersTest::otherTextIsRefused_data() {
    QTest::addColumn<QString>("text");
    QTest::newRow("nothing") << QString();
    QTest::newRow("a letter") << u"Dear Sir or Madam"_s;
    QTest::newRow("other JSON") << uR"({"parameters":[]})"_s;
}

// R-PRM-011 C7
void PasteParametersTest::otherTextIsRefused() {
    QFETCH(const QString, text);
    Project project;
    QString problem;
    QVERIFY(!pasteParameters(project, text, &problem, nullptr));
    QCOMPARE(problem, u"This isn't a set of parameters"_s);
    QVERIFY(!project.undoStep());
}

// DLG-PARAM-03 A1
void PasteParametersTest::everyControlHasAName() {
    Project from, to;
    add(from, "grid", "42");
    add(to, "grid", "25");
    QVERIFY(withDialog(to, setOf(from, {u"grid"_s}), [](PasteParametersDialog &dialog) {
        QCOMPARE(part<QWidget>(dialog, u"DLG-PARAM-03.E3"_s)->accessibleName(), u"grid: yours is 25 mm, the set has 42 mm"_s);
        for (const auto *field : dialog.findChildren<QLineEdit *>())
            QVERIFY(!field->accessibleName().isEmpty());
        for (const auto *button : dialog.findChildren<QAbstractButton *>())
            QVERIFY(!button->text().isEmpty());
    }));
}


// R-LIB-010 C4, C5: the Parameters panel's "Add the Gridfinity set…" shows the same dialog; a grid of the project's own is kept.
void PasteParametersTest::theGridfinitySetIsBuiltIn() {
    Project to;
    add(to, "grid", "50 mm");
    bool added = false;
    QVERIFY(dialogCame<PasteParametersDialog>(
        [&] {
            QString problem;
            added = pasteParameters(to, QJsonObject{{u"set"_s, u"Gridfinity"_s}}, &problem, nullptr);
        },
        [](PasteParametersDialog &dialog) {
            QCOMPARE(part<QLabel>(dialog, u"DLG-PARAM-03.E1"_s)->text(), u"Add 4 parameters from Gridfinity"_s);
            QVERIFY(choice(dialog, u"Keep mine"_s)->isChecked()); // the clash is listed
            part<QPushButton>(dialog, u"addSet"_s)->click();
        }));
    QVERIFY(added);
    const auto values = valuesOf(to);
    QVERIFY2(values.contains(u"grid = 50 mm = 50 mm"_s), qPrintable(values.join(u", ")));
    QVERIFY2(values.contains(u"unit_h = 7 mm = 7 mm"_s), qPrintable(values.join(u", ")));
    QVERIFY2(values.contains(u"r_cell = 4 mm = 4 mm"_s), qPrintable(values.join(u", ")));
    QVERIFY2(values.contains(u"base_h = 5 mm = 5 mm"_s), qPrintable(values.join(u", ")));
    to.undo(); // in one step
    QCOMPARE(valuesOf(to).size(), 1);
}

QTEST_MAIN(PasteParametersTest)
#include "paste_parameters_test.moc"
