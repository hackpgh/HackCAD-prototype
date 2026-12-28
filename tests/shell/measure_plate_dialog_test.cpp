// Measure from my plate (DLG-LIB-03, R-LIB-016 TC-2 and TC-3): a round and a rectangular plate, what is still missing, holes over the
// edge, and the part that goes to My library; then its way there from the Router bases shelf (SCR-LIB-01.E7).
#include "library_rail.h"
#include "measure_plate_dialog.h"
#include "plate_picture.h"
#include "project.h"
#include "project_types.h"
#include "settings.h"

#include <QCheckBox>
#include <QDate>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QRadioButton>
#include <QSignalSpy>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

constexpr double INCH = 25.4;

// A woodworking project beside the built-in library and the empty library of a member.
struct Shop {
    QTemporaryDir folder;
    Settings settings{QDir(folder.path()).filePath(u"settings.json"_s)};
    ProjectTypes types{settings};
    Project project;
    std::unique_ptr<LibraryRail> rail;

    Shop() {
        QDir().mkpath(library());
        settings.setProfileFolder(QDir(folder.path()).filePath(u"profile"_s));
        project.create(Project::Start{u"woodworking"_s, u"bookshelf"_s, {}, {}});
        rail = std::make_unique<LibraryRail>(project, types, settings);
        rail->showShelves({});
        read();
    }
    QString library() const { return QDir(folder.path()).filePath(u"profile/library"_s); }
    void read() const { QVERIFY(QTest::qWaitFor([this] { return !rail->isReading() && rail->parts(); }, 20000)); }
};

struct Dialog {
    MeasurePlateDialog dialog;
    explicit Dialog(Shop &shop) : dialog(shop.project, *shop.rail) { dialog.show(); }
    template <typename T = QWidget> T *find(const QString &name) const {
        auto *found = dialog.findChild<T *>(name);
        if (!found)
            qWarning() << "no" << name;
        return found;
    }
    QLineEdit *field(const QString &measure) const { return find<QLineEdit>(measure); }
    void type(const QString &measure, const QString &text) const { field(measure)->setText(text); }
    QPushButton *save() const { return find<QPushButton>(u"savePlate"_s); }
    QString status() const { return find<QLabel>(u"plateStatus"_s)->text(); }
    const PlatePicture::Shown &picture() const { return find<PlatePicture>(u"DLG-LIB-03.E7"_s)->shown(); }
};

} // namespace

class MeasurePlateDialogTest : public QObject {
    Q_OBJECT
private slots:
    void aRoundPlateFromEdgeToEdge();
    void whatIsMissingIsNamed();
    void holesOverTheEdgeAreRed();
    void aRectangularPlateWithHolesByPlace();
    void tabFollowsTheNumbers();
    void aNameThatIsTaken();
    void whatCannotBeReadOrMade();
    void aFolderThatCannotBeWritten();
    void fromTheShelfToTheDetails();
};

// R-LIB-016 TC-2 (C3, C4, C6): 6 in across, four holes of 1/4 in, 5 3/4 in from edge to edge: a bolt circle of 5 1/2 in, and a part in
// My library that cuts the holes where the Milwaukee base of that circle has them.
void MeasurePlateDialogTest::aRoundPlateFromEdgeToEdge() {
    Shop shop;
    Dialog dialog(shop);
    QVERIFY(dialog.find<QRadioButton>(u"plateRound"_s)->isChecked());
    dialog.type(u"diameter"_s, u"6 in"_s);
    dialog.type(u"thickness"_s, u"1/4 in"_s);
    QCOMPARE(dialog.find<QSpinBox>(u"holeCount"_s)->value(), 4);
    dialog.type(u"hole"_s, u"1/4 in"_s);
    dialog.find<QCheckBox>(u"edgeToEdge"_s)->setChecked(true);
    dialog.type(u"circle"_s, u"5 3/4 in"_s);
    QVERIFY(std::abs(dialog.picture().circle - 5.5 * INCH) < 0.001); // C4
    QVERIFY(dialog.find<QLabel>(u"workedOutCircle"_s)->text().contains(u"5 1/2"_s));
    QVERIFY2(dialog.save()->isEnabled(), qPrintable(dialog.status()));
    QCOMPARE(dialog.field(u"plateName"_s)->text(), u"My router plate"_s);

    QSignalSpy accepted(&dialog.dialog, &QDialog::accepted);
    dialog.save()->click();
    QVERIFY(accepted.wait(20000));
    shop.read();
    const auto *part = shop.rail->parts()->part(u"my-router-plate"_s);
    QVERIFY(part);
    QCOMPARE(part->origin, u"member"_s);
    QCOMPARE(part->shelf, u"router_bases"_s);
    QCOMPARE(part->source, u"Measured by me, "_s + QDate::currentDate().toString(Qt::ISODate));
    QVERIFY(std::abs(part->hole - 0.25 * INCH) < 0.001);
    QCOMPARE(part->opening, 0.0);
    const auto *listed = shop.rail->parts()->part(u"router-base-milwaukee"_s);
    QVERIFY(listed);
    QCOMPARE(part->holes.size(), listed->holes.size());
    for (const auto &hole : part->holes)
        QVERIFY(std::ranges::any_of(listed->holes, [&hole](const QPointF &other) { return std::hypot(hole.x() - other.x(), hole.y() - other.y()) < 0.01; }));
}

// R-LIB-016 TC-3 (C5), DLG-LIB-03 S1: Save stays off, and the first measure that is missing is named and marked in the picture.
void MeasurePlateDialogTest::whatIsMissingIsNamed() {
    Shop shop;
    Dialog dialog(shop);
    const auto missing = [&dialog](const QString &measure, const QString &label) {
        return !dialog.save()->isEnabled() && dialog.picture().next == measure && dialog.status().contains(label) &&
               dialog.save()->toolTip() == dialog.status();
    };
    QVERIFY2(missing(u"diameter"_s, u"1 Diameter"_s), qPrintable(dialog.status()));
    dialog.type(u"diameter"_s, u"6 in"_s);
    QVERIFY2(missing(u"thickness"_s, u"2 Thickness"_s), qPrintable(dialog.status()));
    dialog.type(u"thickness"_s, u"1/4 in"_s);
    QVERIFY2(missing(u"hole"_s, u"3 Hole size"_s), qPrintable(dialog.status()));
    dialog.type(u"circle"_s, u"5 1/2 in"_s); // later ones do not hide it
    QVERIFY2(missing(u"hole"_s, u"3 Hole size"_s), qPrintable(dialog.status()));
    QVERIFY(dialog.find<PlatePicture>(u"DLG-LIB-03.E7"_s)->accessibleDescription().contains(u"3 Hole size"_s)); // not by colour alone
    dialog.type(u"hole"_s, u"3/16 in"_s);
    QVERIFY2(dialog.save()->isEnabled(), qPrintable(dialog.status()));
    dialog.type(u"plateName"_s, u"  "_s);
    QVERIFY2(missing(u"name"_s, u"Name"_s), qPrintable(dialog.status()));
}

// R-LIB-016 TC-3 (C5), DLG-LIB-03 S2: a bolt circle of 6 1/2 in does not fit on a plate of 6 in.
void MeasurePlateDialogTest::holesOverTheEdgeAreRed() {
    Shop shop;
    Dialog dialog(shop);
    dialog.type(u"diameter"_s, u"6 in"_s);
    dialog.type(u"thickness"_s, u"1/4 in"_s);
    dialog.type(u"hole"_s, u"3/16 in"_s);
    dialog.type(u"circle"_s, u"6 1/2 in"_s);
    QCOMPARE(dialog.picture().holes.size(), 4);
    for (const auto &hole : dialog.picture().holes)
        QVERIFY(hole.outside);
    QVERIFY2(dialog.status().contains(u"This hole is outside the plate"_s), qPrintable(dialog.status()));
    QVERIFY(!dialog.save()->isEnabled());
    dialog.type(u"circle"_s, u"5 1/2 in"_s);
    QVERIFY(dialog.save()->isEnabled());
}

// R-LIB-016 C3: width, height, corner radius and holes by X and Y; a change of the shape or of the way keeps what was typed.
void MeasurePlateDialogTest::aRectangularPlateWithHolesByPlace() {
    Shop shop;
    Dialog dialog(shop);
    dialog.find<QRadioButton>(u"plateRectangular"_s)->setChecked(true);
    QVERIFY(!dialog.field(u"diameter"_s)->isVisible());
    dialog.type(u"width"_s, u"9 1/4 in"_s);
    dialog.type(u"height"_s, u"11 3/4 in"_s);
    dialog.type(u"corner"_s, u"3/4 in"_s);
    dialog.type(u"thickness"_s, u"3/8 in"_s);
    dialog.type(u"hole"_s, u"3/16 in"_s);
    dialog.find<QSpinBox>(u"holeCount"_s)->setValue(3);
    QVERIFY(!dialog.find<QCheckBox>(u"edgeToEdge"_s)->isEnabled()); // no two of three holes are opposite
    dialog.find<QRadioButton>(u"holesByPlace"_s)->setChecked(true);
    QVERIFY(!dialog.field(u"circle"_s)->isVisible());
    QVERIFY(dialog.field(u"x3"_s)->isVisible() && !dialog.field(u"x4"_s)->isVisible());
    dialog.type(u"x1"_s, u"0"_s);
    QCOMPARE(dialog.picture().next, u"y"_s);
    QCOMPARE(dialog.picture().nextHole, 1);
    dialog.type(u"y1"_s, u"2 in"_s);
    dialog.type(u"x2"_s, u"-2 in"_s);
    dialog.type(u"y2"_s, u"-1 in"_s);
    dialog.type(u"x3"_s, u"2 in"_s);
    QVERIFY2(dialog.status().contains(u"Hole 3"_s), qPrintable(dialog.status()));
    dialog.type(u"y3"_s, u"-1 in"_s);
    dialog.type(u"opening"_s, u"1 1/4 in"_s);
    QVERIFY2(dialog.save()->isEnabled(), qPrintable(dialog.status()));

    dialog.find<QRadioButton>(u"plateRound"_s)->setChecked(true);
    QVERIFY(!dialog.save()->isEnabled());
    dialog.find<QRadioButton>(u"plateRectangular"_s)->setChecked(true);
    QCOMPARE(dialog.field(u"width"_s)->text(), u"9 1/4 in"_s);
    dialog.type(u"plateName"_s, u"Bench plate"_s);
    QSignalSpy accepted(&dialog.dialog, &QDialog::accepted);
    dialog.save()->click();
    QVERIFY(accepted.wait(20000));
    shop.read();
    const auto *part = shop.rail->parts()->part(u"bench-plate"_s);
    QVERIFY(part);
    QCOMPARE(part->holes.size(), 3);
    QVERIFY(std::abs(part->opening - 1.25 * INCH) < 0.001);
}

// DLG-LIB-03 I2 and A1: Tab goes through the measures as the picture numbers them; each one says how it is measured.
void MeasurePlateDialogTest::tabFollowsTheNumbers() {
    Shop shop;
    Dialog dialog(shop);
    for (const auto *shape : {"round", "rectangular"}) {
        const bool round = QLatin1StringView(shape) == QLatin1StringView("round");
        dialog.find<QRadioButton>(round ? u"plateRound"_s : u"plateRectangular"_s)->setChecked(true);
        const auto order = round ? QStringList{u"diameter"_s, u"thickness"_s, u"hole"_s, u"circle"_s, u"opening"_s, u"plateName"_s}
                                 : QStringList{u"width"_s, u"height"_s, u"corner"_s, u"thickness"_s, u"hole"_s, u"circle"_s, u"opening"_s, u"plateName"_s};
        QStringList reached;
        auto *at = static_cast<QWidget *>(dialog.field(order.front()));
        do {
            if (qobject_cast<QLineEdit *>(at) && at->isVisibleTo(&dialog.dialog) && order.contains(at->objectName()))
                reached << at->objectName();
            at = at->nextInFocusChain();
        } while (at != dialog.field(order.front()));
        QCOMPARE(reached, order);
        for (const auto &name : order)
            QVERIFY2(!dialog.field(name)->accessibleName().isEmpty() && dialog.field(name)->accessibleDescription().size() > 10, qPrintable(name));
    }
}

// R-LIB-016 C6: a plate never takes the place of another part; the name offered at first is a free one.
void MeasurePlateDialogTest::aNameThatIsTaken() {
    Shop shop;
    for (const auto &expected : {u"My router plate"_s, u"My router plate 2"_s}) {
        Dialog dialog(shop);
        QCOMPARE(dialog.field(u"plateName"_s)->text(), expected);
        dialog.type(u"diameter"_s, u"6 in"_s);
        dialog.type(u"thickness"_s, u"1/4 in"_s);
        dialog.type(u"hole"_s, u"3/16 in"_s);
        dialog.type(u"circle"_s, u"5 in"_s);
        if (expected.endsWith(u'2')) {
            dialog.type(u"plateName"_s, u"my Router plate"_s);
            QVERIFY(!dialog.save()->isEnabled());
            QVERIFY2(dialog.status().contains(u"already"_s), qPrintable(dialog.status()));
            return;
        }
        QSignalSpy accepted(&dialog.dialog, &QDialog::accepted);
        dialog.save()->click();
        QVERIFY(accepted.wait(20000));
        shop.read();
    }
}

void MeasurePlateDialogTest::whatCannotBeReadOrMade() {
    Shop shop;
    Dialog dialog(shop);
    dialog.type(u"diameter"_s, u"6 in"_s);
    dialog.type(u"thickness"_s, u"1/4 in"_s);
    dialog.type(u"hole"_s, u"3/16 in"_s);
    dialog.type(u"circle"_s, u"about five"_s);
    QVERIFY(!dialog.save()->isEnabled());
    QVERIFY2(dialog.status().contains(u"4 Bolt circle"_s), qPrintable(dialog.status()));
    dialog.type(u"circle"_s, u"5 in"_s);
    QVERIFY(dialog.save()->isEnabled());
    dialog.type(u"opening"_s, u"4 7/8 in"_s); // runs into the holes
    QVERIFY(!dialog.save()->isEnabled());
    QVERIFY(!dialog.status().isEmpty());
    dialog.type(u"opening"_s, {});
    QVERIFY(dialog.save()->isEnabled());
    dialog.find<QCheckBox>(u"edgeToEdge"_s)->setChecked(true);
    dialog.find<QSpinBox>(u"holeCount"_s)->setValue(3); // the tick does not count then
    QVERIFY2(dialog.save()->isEnabled(), qPrintable(dialog.status()));
    QVERIFY(std::abs(dialog.picture().circle - 5 * INCH) < 0.001);
}

// A refusal stays in the dialog, with what was typed.
void MeasurePlateDialogTest::aFolderThatCannotBeWritten() {
    Shop shop;
    Dialog dialog(shop);
    dialog.type(u"diameter"_s, u"6 in"_s);
    dialog.type(u"thickness"_s, u"1/4 in"_s);
    dialog.type(u"hole"_s, u"3/16 in"_s);
    dialog.type(u"circle"_s, u"5 in"_s);
    QVERIFY(QDir(shop.library()).removeRecursively());
    QFile blocking(shop.library()); // a file where the folder should be
    QVERIFY(blocking.open(QIODevice::WriteOnly));
    blocking.close();
    QSignalSpy changed(shop.rail.get(), &LibraryRail::spaceChanged);
    dialog.save()->click();
    QVERIFY(changed.wait(20000));
    QVERIFY(dialog.dialog.isVisible());
    auto *refused = dialog.find<QLabel>(u"plateRefusal"_s);
    QVERIFY(refused->isVisible() && !refused->text().isEmpty());
    QVERIFY(dialog.save()->isEnabled()); // to try again
}

// R-LIB-016 C1, SCR-LIB-01.E7: the shelf lists the bases, offers the dialog, and the details say the screw and the pattern.
void MeasurePlateDialogTest::fromTheShelfToTheDetails() {
    Shop shop;
    shop.rail->resize(320, 800);
    shop.rail->show();
    auto *button = shop.rail->findChild<QPushButton *>(u"SCR-LIB-01.E7"_s);
    QVERIFY(button);
    QVERIFY(!button->isVisible());
    shop.rail->openShelf(u"router_bases"_s);
    QVERIFY(button->isVisible());
    QSignalSpy wanted(shop.rail.get(), &LibraryRail::measureWanted);
    button->click();
    QCOMPARE(wanted.size(), 1);

    auto *cards = shop.rail->findChild<QListWidget *>(u"SCR-LIB-01.E3"_s);
    QVERIFY(cards->count() >= 20);
    for (int i = 0; i < cards->count(); ++i) {
        const auto lines = cards->item(i)->text().split(u'\n');
        QCOMPARE(lines.size(), 2);
        QVERIFY2(!lines.at(1).isEmpty(), qPrintable(lines.at(0)));
    }
    const auto found = cards->findItems(u"Milwaukee"_s, Qt::MatchContains);
    QCOMPARE(found.size(), 1);
    emit cards->itemClicked(found.front());
    auto &details = shop.rail->details();
    auto *pattern = details.findChild<QLabel *>(u"routerPattern"_s);
    QVERIFY(pattern && pattern->isVisible());
    for (const auto &expected : {u"#8-32"_s, u"4 holes"_s, u"5 1/2"_s, u"2 1/2"_s})
        QVERIFY2(pattern->text().contains(expected), qPrintable(pattern->text()));
    QVERIFY(!details.findChild<QWidget *>(u"librarySize"_s)->isVisible()); // it has no sizes to choose from
    shop.rail->openShelf(u"magnets"_s);
    QVERIFY(!button->isVisible());
}

QTEST_MAIN(MeasurePlateDialogTest)
#include "measure_plate_dialog_test.moc"
