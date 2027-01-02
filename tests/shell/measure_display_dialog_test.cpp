// Measure my display (DLG-ELEC-08, R-ELEC-038 TC-2): seven readings typed with Enter, what cannot be, the way back, and the part that goes
// to My library.
#include "display_picture.h"
#include "library_rail.h"
#include "measure_display_dialog.h"
#include "project.h"
#include "project_types.h"
#include "settings.h"

#include <QDate>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include <cmath>
#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

// A project beside the built-in library and the empty library of a member.
struct Desk {
    QTemporaryDir folder;
    Settings settings{QDir(folder.path()).filePath(u"settings.json"_s)};
    ProjectTypes types{settings};
    Project project;
    std::unique_ptr<LibraryRail> rail;

    Desk() {
        QDir().mkpath(QDir(folder.path()).filePath(u"profile/library"_s));
        settings.setProfileFolder(QDir(folder.path()).filePath(u"profile"_s));
        project.create(u"electronics"_s);
        rail = std::make_unique<LibraryRail>(project, types, settings);
        rail->showShelves({});
        read();
    }
    void read() const { QVERIFY(QTest::qWaitFor([this] { return !rail->isReading() && rail->parts(); }, 20000)); }
};

struct Dialog {
    MeasureDisplayDialog dialog;
    explicit Dialog(Desk &desk) : dialog(desk.project, *desk.rail) {
        dialog.show();
        QVERIFY(QTest::qWaitForWindowActive(&dialog));
    }
    template <typename T = QWidget> T *find(const QString &name) const {
        auto *found = dialog.findChild<T *>(name);
        if (!found)
            qWarning() << "no" << name;
        return found;
    }
    QString words(const QString &name) const { return find<QLabel>(name)->text(); }
    QString hint() const { return words(u"displayHint"_s); }
    QString sentence() const { return words(u"DLG-ELEC-08.E3"_s); }
    bool canSave() const { return find<QPushButton>(u"saveDisplay"_s)->isEnabled(); }
    int step() const { return find<DisplayPicture>(u"DLG-ELEC-08.E1"_s)->next(); }
    // Types into whatever has the focus, as somebody at the bench does, and presses Enter.
    void enter(const QString &text) const {
        auto *field = qobject_cast<QLineEdit *>(dialog.focusWidget());
        QVERIFY(field);
        field->selectAll();
        QTest::keyClicks(field, text);
        QTest::keyClick(field, Qt::Key_Return);
    }
    void enterAll(const QStringList &texts) const {
        for (const auto &text : texts)
            enter(text);
    }
};

const QStringList OFF_CENTRE{u"121"_s, u"76"_s, u"8"_s, u"108"_s, u"65"_s, u"8.6"_s, u"4.1"_s};

} // namespace

class MeasureDisplayDialogTest : public QObject {
    Q_OBJECT
private slots:
    void sevenReadingsWithEnter();
    void whatCannotBe();
    void backKeepsWhatWasRead();
    void theOtherSidesOfTheCentre();
    void aNameThatIsTaken();
};

// R-ELEC-038 TC-2 (C3, C6), DLG-ELEC-08 E2, E3, I2, I3.
void MeasureDisplayDialogTest::sevenReadingsWithEnter() {
    Desk desk;
    Dialog dialog(desk);
    for (int i = 0; i < OFF_CENTRE.size(); ++i) {
        QCOMPARE(dialog.step(), i);
        QVERIFY(dialog.words(u"displayCount"_s).contains(QString::number(i + 1)));
        const auto *field = dialog.dialog.focusWidget();
        QVERIFY(!field->accessibleDescription().isEmpty()); // A1: how to measure is said with the field
        QCOMPARE(dialog.hint(), field->accessibleDescription());
        QVERIFY(!dialog.canSave());
        dialog.enter(OFF_CENTRE[i]);
    }
    QCOMPARE(dialog.sentence(), u"The picture is 2.1 mm right of centre and 1.4 mm above it."_s);
    QCOMPARE(dialog.find<QLineEdit>(u"displayName"_s)->text(), u"My display"_s);
    QVERIFY(dialog.canSave());

    QSignalSpy accepted(&dialog.dialog, &QDialog::accepted);
    QTest::keyClick(dialog.dialog.focusWidget(), Qt::Key_Return); // the name has the focus
    QVERIFY(accepted.wait(20000));
    QCOMPARE(dialog.dialog.part(), u"my-display"_s);
    desk.read();
    const auto *part = desk.rail->parts()->part(u"my-display"_s);
    QVERIFY(part);
    QCOMPARE(part->name, u"My display"_s);
    QCOMPARE(part->origin, u"member"_s);
    QCOMPARE(part->shelf, u"boards"_s);
    QCOMPARE(part->source, u"Measured by me, "_s + QDate::currentDate().toString(Qt::ISODate));
    const auto picture = QJsonDocument::fromJson(desk.rail->parts()->file(u"my-display"_s).toUtf8())[u"electronic"][u"picture"].toObject();
    QCOMPARE(picture[u"width"].toDouble(), 108.0);
    QVERIFY(std::abs(picture[u"right"].toDouble() - 2.1) < 1e-6);
    QVERIFY(std::abs(picture[u"up"].toDouble() - 1.4) < 1e-6);
}

// R-ELEC-038 TC-2 (C5), DLG-ELEC-08 S1, S2: refused with the amount, and the field stays.
void MeasureDisplayDialogTest::whatCannotBe() {
    Desk desk;
    Dialog dialog(desk);
    dialog.enter(u""_s);
    QCOMPARE(dialog.step(), 0);
    dialog.enter(u"0"_s);
    QCOMPARE(dialog.step(), 0);
    QVERIFY2(dialog.hint().contains(u"more than 0"_s), qPrintable(dialog.hint()));
    dialog.enterAll({u"121"_s, u"76"_s, u"8"_s, u"125"_s});
    QCOMPARE(dialog.step(), 3);
    QCOMPARE(dialog.hint(), u"The picture can't be wider than the display (121 mm)."_s);
    dialog.enterAll({u"108"_s, u"80"_s});
    QCOMPARE(dialog.step(), 4);
    QCOMPARE(dialog.hint(), u"The picture can't be higher than the display (76 mm)."_s);
    dialog.enterAll({u"65"_s, u"16"_s});
    QCOMPARE(dialog.step(), 5);
    QCOMPARE(dialog.hint(), u"These numbers put the picture 3 mm past the right edge."_s);
    QTest::keyClick(dialog.dialog.focusWidget(), Qt::Key_8); // typing shows again how to measure
    QVERIFY(dialog.hint().contains(u"depth rod"_s));
    dialog.enterAll({u"-1"_s});
    QVERIFY(dialog.hint().contains(u"less than 0"_s));
    dialog.enterAll({u"8.6"_s, u"12"_s});
    QCOMPARE(dialog.hint(), u"These numbers put the picture 1 mm past the bottom edge."_s);
    QVERIFY(!dialog.canSave());
    dialog.enter(u"4.1"_s);
    QVERIFY(dialog.canSave());
}

// DLG-ELEC-08 I2: Back returns one by one; a module made smaller afterwards is checked again on the way forward.
void MeasureDisplayDialogTest::backKeepsWhatWasRead() {
    Desk desk;
    Dialog dialog(desk);
    auto *back = dialog.find<QPushButton>(u"displayBack"_s);
    QVERIFY(!back->isEnabled());
    dialog.enterAll(OFF_CENTRE);
    for (int i = 0; i < OFF_CENTRE.size(); ++i)
        back->click();
    QCOMPARE(dialog.step(), 0);
    QVERIFY(!dialog.canSave());
    QCOMPARE(dialog.find<QLineEdit>(u"width"_s)->text(), u"121"_s);
    dialog.enter(u"100"_s);
    for (int i = 1; i < 3; ++i)
        QTest::keyClick(dialog.dialog.focusWidget(), Qt::Key_Return);
    QCOMPARE(dialog.step(), 3);
    QTest::keyClick(dialog.dialog.focusWidget(), Qt::Key_Return); // 108 wide on a display of 100
    QCOMPARE(dialog.step(), 3);
    QVERIFY(dialog.hint().contains(u"100 mm"_s));
}

void MeasureDisplayDialogTest::theOtherSidesOfTheCentre() {
    Desk desk;
    const auto sentence = [&desk](const QString &left, const QString &top) {
        Dialog dialog(desk);
        dialog.enterAll({u"100"_s, u"60"_s, u"3"_s, u"80"_s, u"40"_s, left, top});
        return dialog.sentence();
    };
    QCOMPARE(sentence(u"10"_s, u"10"_s), u"The picture is in the middle of the display."_s);
    QCOMPARE(sentence(u"8"_s, u"10"_s), u"The picture is 2 mm left of centre."_s);
    QCOMPARE(sentence(u"10"_s, u"13"_s), u"The picture is 3 mm below the centre."_s);
    QCOMPARE(sentence(u"8"_s, u"13"_s), u"The picture is 2 mm left of centre and 3 mm below it."_s);
}

void MeasureDisplayDialogTest::aNameThatIsTaken() {
    Desk desk;
    Dialog dialog(desk);
    dialog.enterAll(OFF_CENTRE);
    auto *name = dialog.find<QLineEdit>(u"displayName"_s);
    name->setText(u"Display Raspberry Pi Touch 7"_s);
    QVERIFY(!dialog.canSave());
    QVERIFY2(dialog.hint().contains(u"Choose another"_s), qPrintable(dialog.hint()));
    name->setText(u"  "_s);
    QVERIFY(!dialog.canSave());
    name->setText(u"Bench screen"_s);
    QVERIFY(dialog.canSave());
}

QTEST_MAIN(MeasureDisplayDialogTest)
#include "measure_display_dialog_test.moc"
