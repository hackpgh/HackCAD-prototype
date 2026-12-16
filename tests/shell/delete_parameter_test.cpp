// Deleting a parameter that is in use: the question, its choices and the places (R-PRM-004 TC-4, DLG-PARAM-02).
#include "delete_parameter_dialog.h"
#include "left_behind.h"
#include "parameters.h"
#include "selection.h"

#include <QComboBox>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QRadioButton>
#include <QTimer>
#include <QToolButton>
#include <QtTest>

#include <functional>
#include <memory>
#include <vector>

namespace {

using Qt::StringLiterals::operator""_s;

bool add(Project &project, const QByteArray &name, const QByteArray &formula, const QByteArray &kind = "length") {
    return runCommand(project, "add_parameter", R"({"name":")" + name + R"(","formula":")" + formula + R"(","kind":")" + kind + "\"}");
}

QStringList names(const Project &project) {
    QStringList all;
    for (const auto &parameter : readParameters(project))
        all << parameter.name;
    return all;
}

ParameterShown named(const Project &project, const QString &name) {
    for (const auto &parameter : readParameters(project))
        if (parameter.name == name)
            return parameter;
    return {};
}

QPushButton *button(const QDialog &dialog, const QString &text) {
    for (auto *one : dialog.findChildren<QPushButton *>())
        if (one->text() == text)
            return one;
    return nullptr;
}

// Deletes a parameter and does something in the dialog; false when the dialog never came.
bool withDialog(Project &project, Selection &selection, const QString &name, const std::function<void(DeleteParameterDialog &)> &act) {
    bool came = false;
    QTimer::singleShot(0, qApp, [&] {
        if (auto *dialog = qobject_cast<DeleteParameterDialog *>(QApplication::activeModalWidget())) {
            came = true;
            act(*dialog);
            dialog->reject(); // when it is still open
        }
    });
    deleteParameter(project, selection, named(project, name).id);
    QCoreApplication::processEvents();
    return came;
}

} // namespace

class DeleteParameterTest : public QObject {
    Q_OBJECT
private slots:
    void init();
    void asksOnlyForAParameterInUse();
    void anotherParameterTakesItsPlace();
    void offersNoneThatWouldMakeACircle();
    void saysWhenThereIsNoOther();

private:
    std::unique_ptr<Project> project;
    Selection selection;
};

// wall is used ten times: three blocks with three sizes each, and one parameter.
void DeleteParameterTest::init() {
    selection.clear();
    project = std::make_unique<Project>();
    QVERIFY(project->create(u"print3d"_s));
    QVERIFY(add(*project, "wall", "2") && add(*project, "spare", "5") && add(*project, "tilt", "30", "angle"));
    QVERIFY(runCommand(*project, "create_part", R"({"name":"Body"})"));
    for (int i = 0; i < 3; ++i)
        QVERIFY(runCommand(*project, "add_extrude", R"({"part":"part-1","width":"wall","depth":"wall * 2","distance":"wall + 1"})"));
}

// R-PRM-004 TC-4, S1 and I2. The tenth use comes after the first nine, so that the first place is a feature.
void DeleteParameterTest::asksOnlyForAParameterInUse() {
    QVERIFY(runCommand(*project, "add_extrude", R"({"part":"part-1","width":"wall","depth":20,"distance":30})"));
    QVERIFY(!withDialog(*project, selection, u"spare"_s, [](auto &) {}));
    QCOMPARE(names(*project), QStringList({u"wall"_s, u"tilt"_s}));
    QVERIFY(add(*project, "fit_slip", "0.2") && add(*project, "lid_h", "12"));

    QVERIFY(withDialog(*project, selection, u"wall"_s, [&](DeleteParameterDialog &dialog) {
        QCOMPARE(dialog.findChild<QLabel *>(u"DLG-PARAM-02.E1"_s)->text(), u"wall is used in 10 places. What should replace it?"_s);
        auto *value = dialog.findChild<QWidget *>(u"DLG-PARAM-02.E2"_s)->findChild<QRadioButton *>();
        QVERIFY(value->isChecked());
        QCOMPARE(dialog.focusWidget(), value);
        QCOMPARE(dialog.findChild<QWidget *>(u"DLG-PARAM-02.E2"_s)->findChild<QLabel *>()->text(), u"2 mm, as a plain number"_s);
        const auto *others = dialog.findChild<QComboBox *>();
        QCOMPARE(others->count(), 2);
        QCOMPARE(others->itemText(0), u"fit_slip   0.2 mm"_s);
        QCOMPARE(others->itemText(1), u"lid_h   12 mm"_s);
        QCOMPARE(others->currentIndex(), -1);

        auto *list = dialog.findChild<QListWidget *>(u"places"_s);
        QVERIFY(!list->isVisible());
        auto *places = dialog.findChild<QToolButton *>(u"DLG-PARAM-02.E4"_s);
        QCOMPARE(places->text(), u"▸ Places (10)"_s);
        QTest::mouseClick(places, Qt::LeftButton);
        QCOMPARE(places->text(), u"▾ Places (10)"_s);
        QVERIFY(list->isVisible());
        QCOMPARE(list->count(), 10);
        QTest::mouseClick(list->viewport(), Qt::LeftButton, {}, list->visualItemRect(list->item(0)).center());
        QCOMPARE(selection.items(), (std::vector<render::Item>{{"extrude-1", render::Kind::body, 0}}));
        QTest::mouseClick(button(dialog, u"Cancel"_s), Qt::LeftButton);
    }));
    QVERIFY(names(*project).contains(u"wall"_s));

    QVERIFY(withDialog(*project, selection, u"wall"_s,
                       [](DeleteParameterDialog &dialog) { QTest::keyClick(dialog.focusWidget(), Qt::Key_Return); }));
    QVERIFY(!names(*project).contains(u"wall"_s));
    project->undo();
    QCOMPARE(named(*project, u"wall"_s).uses.size(), 10);
}

// E3
void DeleteParameterTest::anotherParameterTakesItsPlace() {
    QVERIFY(withDialog(*project, selection, u"wall"_s, [](DeleteParameterDialog &dialog) {
        auto *others = dialog.findChild<QComboBox *>();
        auto *another = dialog.findChild<QWidget *>(u"DLG-PARAM-02.E3"_s)->findChild<QRadioButton *>();
        auto *replace = button(dialog, u"Replace and delete"_s);
        another->click();
        QVERIFY(!replace->isEnabled()); // none is picked yet
        dialog.findChild<QWidget *>(u"DLG-PARAM-02.E2"_s)->findChild<QRadioButton *>()->click();
        QVERIFY(replace->isEnabled());
        others->setFocus();
        QTest::keyClick(others, Qt::Key_Down); // picking one chooses it
        QVERIFY(another->isChecked());
        QCOMPARE(others->currentText(), u"spare   5 mm"_s);
        replace->click();
    }));
    QCOMPARE(names(*project), QStringList({u"spare"_s, u"tilt"_s}));
    QCOMPARE(named(*project, u"spare"_s).uses.size(), 9);
}

void DeleteParameterTest::offersNoneThatWouldMakeACircle() {
    QVERIFY(add(*project, "lid", "wall + 1") && add(*project, "box", "lid * 2"));
    QVERIFY(withDialog(*project, selection, u"wall"_s, [this](DeleteParameterDialog &dialog) {
        const auto *others = dialog.findChild<QComboBox *>();
        QCOMPARE(others->count(), 1);
        QCOMPARE(others->itemText(0), u"spare   5 mm"_s);
        auto *list = dialog.findChild<QListWidget *>(u"places"_s);
        selection.set({{"extrude-1", render::Kind::body, 0}});
        QString wanted;
        connect(project.get(), &Project::placeWanted, &dialog, [&wanted](const QString &id) { wanted = id; });
        emit list->itemClicked(list->item(0)); // lid, which is nowhere in the model, but has a row in the panel
        QVERIFY(selection.items().empty());
        QCOMPARE(wanted, named(*project, u"lid"_s).id);
    }));
}

// S2
void DeleteParameterTest::saysWhenThereIsNoOther() {
    QVERIFY(!withDialog(*project, selection, u"spare"_s, [](auto &) {}));
    QVERIFY(withDialog(*project, selection, u"wall"_s, [](DeleteParameterDialog &dialog) {
        auto *part = dialog.findChild<QWidget *>(u"DLG-PARAM-02.E3"_s);
        QVERIFY(!part->isEnabled());
        QCOMPARE(part->findChild<QComboBox *>()->placeholderText(), u"No other length to use"_s);
    }));
}

QTEST_MAIN(DeleteParameterTest)
#include "delete_parameter_test.moc"
