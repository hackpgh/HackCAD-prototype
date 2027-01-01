// Post G-code in a window: what is in the way with a button each, the files in the folder that the member chooses, the dry run that is
// on until somebody said that one went well, and files that no longer match their job (R-CAM-023, R-CAM-024, R-CAM-027, DLG-CAM-03).
#include "boxes.h"
#include "cam_simulating.h"
#include "dialogs.h"
#include "machine_library.h"
#include "post_desk.h"
#include "settings.h"
#include "setup_sheet_dialog.h"

#include <QCheckBox>
#include <QListWidget>
#include <QPlainTextEdit>

using namespace Qt::StringLiterals;
using cam_simulating::Simulating;
using joinery_table::run;

namespace {

/** The table top ready to be posted, with somebody who answers what the dialog asks. */
struct Posting : Simulating {
    QTemporaryDir files, other;
    mutable QStringList begunAt, opened; ///< The folders that the question began at, and those that were shown.
    mutable int asked = 0, cuts = 0;     ///< How often it was asked for files that are there, and whether to cut for real.
    mutable PostDialog::Existing existing = PostDialog::Existing::Cancel;
    mutable QString chosen;
    mutable bool isCut = false;

    Posting() {
        mode().posts().setWork({.askFolder =
                                    [this](QWidget &, const QString &folder) {
                                        begunAt << folder;
                                        return chosen;
                                    },
                                .askCut =
                                    [this](QWidget &, const QString &) {
                                        ++cuts;
                                        return isCut;
                                    },
                                .askExisting =
                                    [this](QWidget &, const QStringList &) {
                                        ++asked;
                                        return existing;
                                    },
                                .openFolder = [this](const QString &folder) { opened << folder; }});
    }
    PostDialog &dialog() const { return *mode().posts().dialog(); }
    bool isOpen() const { return mode().posts().dialog() != nullptr; }
    void post() const {
        QTest::mouseClick(&button(u"cam-post"_s), Qt::LeftButton);
        QVERIFY(ready());
        QVERIFY(isOpen() && dialog().isVisible());
    }
    void close() const {
        QVERIFY(press(dialog(), u"postClose"_s));
        QVERIFY(!isOpen());
    }
    template <typename Widget> Widget &item(const QString &name) const { return *dialog().findChild<Widget *>(name); }
    QPushButton *save() const {
        for (auto *one : dialog().findChildren<QPushButton *>())
            if (one->text() == "Save files"_L1 && one->isVisible())
                return one;
        return nullptr;
    }
    void saveFiles() const {
        QVERIFY(save() && save()->isEnabled());
        QTest::mouseClick(save(), Qt::LeftButton);
        QVERIFY(ready());
    }
    QList<QPushButton *> fixes() const {
        QList<QPushButton *> found;
        for (auto *one : dialog().findChildren<QPushButton *>(u"postFix"_s))
            if (one->isVisible())
                found << one;
        return found;
    }
    QStringList codes() const {
        QStringList found;
        for (const auto &reason : dialog().report().reasons)
            found << reason.code;
        return found;
    }
    bool isDry() const { return item<QCheckBox>(u"postDryRun"_s).isChecked(); }
    /** Holds the blank with tape and says that it is enough, as somebody who looked at it. */
    void hold() const {
        QVERIFY(run(project, u"change_setup"_s, {{u"setup"_s, u"setup-1"_s}, {u"workholding"_s, QJsonObject{{u"kind"_s, u"tape"_s}}}}));
        QVERIFY(ready());
        QVERIFY2(run(project, u"change_setup"_s, {{u"setup"_s, u"setup-1"_s}, {u"confirmGrip"_s, true}}), qPrintable(project.problem()));
        QVERIFY(ready());
    }
    /** Everything that is needed for files. */
    void prepare() const {
        hold();
        simulate();
        QVERIFY(ready());
        QVERIFY2(result().findings.isEmpty(), qPrintable(all()));
    }
    /** A machine of the member who is there, made from the Shapeoko. */
    bool addMachine(const QString &member, const QString &id, const QString &name, double travelZ, const QString &fileMode = u"setup"_s) const {
        QFile known(QStringLiteral(HACKCAD_DATA "/machines/shapeoko-3-xl.json")), own(member + u"/machines/%1.json"_s.arg(id));
        if (!QDir(member).mkpath(u"machines"_s) || !known.open(QIODevice::ReadOnly) || !own.open(QIODevice::WriteOnly))
            return false;
        auto machine = QJsonDocument::fromJson(known.readAll()).object();
        auto travel = machine["travel"_L1].toObject();
        travel["z"_L1] = travelZ;
        machine["travel"_L1] = travel;
        machine["id"_L1] = id;
        machine["fileMode"_L1] = fileMode;
        machine["name"_L1] = name;
        if (own.write(QJsonDocument(machine).toJson()) <= 0)
            return false;
        own.close();
        return true;
    }
    bool useMachine(const QString &id) const {
        const auto *machine = mode().machines().find(id);
        return machine && run(project, u"change_job"_s, {{u"job"_s, u"job-1"_s}, {u"machine"_s, QJsonObject{{u"id"_s, id}, {u"name"_s, machine->name}}}}) && ready();
    }
    bool readMachines() const {
        mode().machines().readAgain();
        return ready();
    }
    void shot(const QString &name) const { savePicture(dialog(), u"post-"_s + name); }
    static QStringList in(const QTemporaryDir &folder) { return QDir(folder.path()).entryList(QDir::Files, QDir::Name); }
};

// Presses a key in a message box. Escape presses its button as a finger would, which takes a tenth of a second.
void press(QMessageBox &box, Qt::Key key) {
    QTest::keyClick(&box, key);
    QTRY_VERIFY(!box.isVisible());
}

} // namespace

class ViewportPostTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void everyReasonHasAButton();
    void aFindingLeadsToItsMove();
    void filesGoWhereTheMemberSays();
    void filesThatAreThereAreAskedFor();
    void nothingIsSavedWhereItCannotBe();
    void aChangedJobIsTold();
    void filesOfAnEarlierPostAreNamed();
    void whatIsLeftIsRemembered();
    void aDryRunUntilOneWentWell();
    void onlyAClickCutsForReal();
    void enterAloneNeverCuts();
    void theSheetIsOfTheseFiles();
};

VIEWPORT_INIT_TEST_CASE(ViewportPostTest)

// trace: R-CAM-023.C12, C13, DLG-CAM-03.E5, S1, S2, I1, A1
// tests: R-CAM-023/TC-7
void ViewportPostTest::everyReasonHasAButton() {
    const Posting shop;
    shop.hold();
    QVERIFY2(run(shop.project, u"change_operation"_s, {{u"operation"_s, shop.id(u"pocket"_s)}, {u"tool"_s, QString()}}), qPrintable(shop.project.problem()));
    QVERIFY(shop.addMachine(shop.space.path(), u"unmeasured"_s, u"Unmeasured"_s, 0));
    QVERIFY(shop.readMachines());
    QVERIFY(shop.useMachine(u"unmeasured"_s));
    shop.post();
    QCOMPARE(shop.codes(), (QStringList{u"operation"_s, u"no_simulation"_s, u"machine_not_ready"_s}));
    QStringList words;
    for (const auto *fix : shop.fixes())
        words << fix->text();
    QCOMPARE(words, (QStringList{u"Open the cut"_s, u"Simulate"_s, u"Choose the machine"_s}));
    QCOMPARE(shop.words(shop.dialog(), u"postState"_s), u"This job cannot be posted yet"_s);
    QVERIFY(!shop.save());
    QVERIFY(!shop.item<QPlainTextEdit>(u"postHeading"_s).isVisible());
    QCOMPARE(shop.item<QWidget>(u"DLG-CAM-03.E5"_s).accessibleDescription(), u"3 things in the way"_s);
    shop.shot(u"blocked"_s);

    shop.fixes()[0]->click();
    QVERIFY(shop.ready());
    QVERIFY(!shop.isOpen());
    QVERIFY(shop.cut().isVisible());
    QCOMPARE(shop.cut().operation(), shop.id(u"pocket"_s));

    QVERIFY(shop.press(shop.cut(), u"cutCancel"_s));
    shop.post();
    shop.fixes()[2]->click();
    QVERIFY(shop.ready());
    QVERIFY(shop.panel().isVisible());
    QVERIFY(shop.press(shop.panel(), u"jobCancel"_s));
}

// trace: DLG-CAM-03.E5, R-CAM-023.C2
void ViewportPostTest::aFindingLeadsToItsMove() {
    const Posting shop;
    shop.Simulating::hold({cam_simulating::clampAt(3, 5), cam_simulating::clampAt(19, 13)});
    QVERIFY(run(shop.project, u"change_setup"_s, {{u"setup"_s, u"setup-1"_s}, {u"confirmGrip"_s, true}}));
    QVERIFY(shop.ready());
    shop.simulate();
    QVERIFY(!shop.result().findings.isEmpty());
    shop.post();
    QCOMPARE(shop.codes(), QStringList(shop.result().findings.size(), u"finding"_s));
    QVERIFY(!shop.save());
    const auto &last = shop.result().findings.last();
    QCOMPARE(shop.fixes().last()->text(), u"Go to the move"_s);
    shop.fixes().last()->click();
    QVERIFY(shop.ready());
    QVERIFY(shop.found().isVisible());
    QVERIFY(std::abs(shop.player().moment().seconds - last.moment) < 0.01);
}

// trace: R-CAM-024.C21, DLG-CAM-03.E1, E2, E3, E6, S3, S4
// tests: R-CAM-024/TC-9
void ViewportPostTest::filesGoWhereTheMemberSays() {
    const Posting shop;
    QVERIFY(QDir(shop.space.path()).mkpath(u"cnc"_s));
    const auto cnc = shop.space.filePath(u"cnc"_s);
    shop.prepare();
    shop.post();
    QCOMPARE(QDir(shop.dialog().folder()), QDir(cnc));
    QCOMPARE(shop.words(shop.dialog(), u"DLG-CAM-03.E1"_s), u"Shapeoko 3 XL · one file for each setup, with a pause for each bit"_s);
    const auto heading = shop.item<QPlainTextEdit>(u"postHeading"_s).toPlainText();
    QVERIFY2(heading.contains("DRY RUN"_L1), qPrintable(heading));
    shop.shot(u"ready"_s);
    shop.saveFiles();
    const auto first = QDir(cnc).entryList(QDir::Files);
    QCOMPARE(first.size(), 1);
    QCOMPARE(shop.words(shop.dialog(), u"postState"_s), u"1 file saved"_s);
    QVERIFY(shop.item<QListWidget>(u"DLG-CAM-03.E2"_s).item(0)->text().contains(first[0]));
    QCOMPARE(shop.words(shop.dialog(), u"postHeadingOf"_s), first[0] + u" starts with"_s);
    QVERIFY(!shop.save());
    shop.shot(u"saved"_s);
    QVERIFY(shop.press(shop.dialog(), u"postOpen"_s));
    QCOMPARE(shop.opened, QStringList{shop.dialog().folder()});

    shop.chosen = shop.other.path();
    QVERIFY(shop.press(shop.dialog(), u"postChange"_s));
    QCOMPARE(shop.begunAt, QStringList{cnc});
    shop.saveFiles();
    QCOMPARE(Posting::in(shop.other), first);
    QVERIFY(shop.item<QListWidget>(u"DLG-CAM-03.E2"_s).item(0)->text().contains(first[0]));
    QVERIFY(shop.press(shop.dialog(), u"postOpen"_s));
    QCOMPARE(shop.opened.last(), shop.other.path());
    shop.close();
    shop.post(); // the next one begins at the space's folder again
    QCOMPARE(QDir(shop.dialog().folder()), QDir(cnc));
    shop.close();

    QVERIFY(shop.addMachine(shop.space.path(), u"by-bit"_s, u"By bit"_s, 76, u"bit"_s));
    QVERIFY(shop.readMachines());
    QVERIFY(shop.useMachine(u"by-bit"_s));
    shop.post();
    QCOMPARE(shop.words(shop.dialog(), u"DLG-CAM-03.E1"_s), u"By bit · one file for each bit"_s);
}

// trace: DLG-CAM-03.I3, R-CAM-024.C20
void ViewportPostTest::filesThatAreThereAreAskedFor() {
    const Posting shop;
    shop.prepare();
    shop.chosen = shop.files.path();
    shop.post();
    QVERIFY(shop.press(shop.dialog(), u"postChange"_s));
    shop.saveFiles();
    const auto names = Posting::in(shop.files);
    QCOMPARE(names.size(), 1);
    const auto path = shop.files.filePath(names[0]);
    const auto mark = [&] {
        QFile file(path);
        return file.open(QIODevice::WriteOnly) && file.write("mine") == 4;
    };
    const auto read = [&] {
        QFile file(path);
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    };
    shop.close();
    QVERIFY(mark());
    for (const auto answer : {PostDialog::Existing::Cancel, PostDialog::Existing::Rename, PostDialog::Existing::Replace}) {
        shop.asked = 0;
        shop.existing = answer;
        shop.post();
        QVERIFY(shop.press(shop.dialog(), u"postChange"_s));
        shop.saveFiles();
        QTRY_COMPARE(shop.asked, 1);
        QVERIFY(shop.ready());
        QCOMPARE(read() == "mine", answer != PostDialog::Existing::Replace);
        QCOMPARE(Posting::in(shop.files).size(), answer == PostDialog::Existing::Cancel ? 1 : 2);
        QCOMPARE(shop.save() != nullptr, answer == PostDialog::Existing::Cancel);
        shop.close();
    }
    // The question itself: Enter keeps what is there.
    const auto ask = [&shop](Qt::Key key) {
        inTheDialog<QMessageBox>([key](QMessageBox &box) { press(box, key); });
        return PostDialog::systemWork().askExisting(shop.window, {u"table.nc"_s});
    };
    QCOMPARE(ask(Qt::Key_Return), PostDialog::Existing::Rename);
    QCOMPARE(ask(Qt::Key_Escape), PostDialog::Existing::Cancel);
}

// trace: DLG-CAM-03.S5
void ViewportPostTest::nothingIsSavedWhereItCannotBe() {
    const Posting shop;
    shop.prepare();
    shop.chosen = shop.files.filePath(u"gone"_s);
    shop.post();
    QVERIFY(shop.press(shop.dialog(), u"postChange"_s));
    shop.saveFiles();
    QCOMPARE(shop.words(shop.dialog(), u"postState"_s), u"Nothing was saved"_s);
    QVERIFY(!shop.words(shop.dialog(), u"postProblem"_s).isEmpty());
    QVERIFY(shop.item<QPushButton>(u"postChange"_s).isVisible());
    shop.shot(u"failed"_s);
    QVERIFY(shop.save()); // to try again
    QVERIFY(shop.mode().posts().posted().isEmpty());
}

// trace: R-CAM-023.C14, C15, DLG-CAM-03.S6
// tests: R-CAM-023/TC-8
void ViewportPostTest::aChangedJobIsTold() {
    const Posting shop;
    shop.prepare();
    shop.post();
    shop.saveFiles();
    shop.close();
    shop.post();
    QVERIFY(shop.words(shop.dialog(), u"postOld"_s).isEmpty());
    shop.close();
    QVERIFY(run(shop.project, u"change_operation"_s, {{u"operation"_s, shop.id(u"pocket"_s)}, {u"settings"_s, QJsonObject{{u"depth"_s, 0.25 * joinery_table::INCH}}}}));
    QVERIFY(shop.ready());
    shop.post();
    const auto told = shop.words(shop.dialog(), u"postOld"_s);
    QVERIFY2(told.startsWith("The files from "_L1) && told.contains("no longer match this job. Do not run them."_L1), qPrintable(told));
    QVERIFY(told.contains(QLocale().toString(QDate::currentDate(), QLocale::ShortFormat)));
    QCOMPARE(shop.codes(), QStringList{u"old_simulation"_s});
    QVERIFY(!shop.save());
    shop.shot(u"old"_s);
}

// trace: R-CAM-023.C16, DLG-CAM-03.S7
void ViewportPostTest::filesOfAnEarlierPostAreNamed() {
    Posting shop;
    shop.existing = PostDialog::Existing::Replace;
    QVERIFY(shop.addMachine(shop.space.path(), u"by-bit"_s, u"By bit"_s, 76, u"bit"_s));
    QVERIFY(shop.readMachines());
    QVERIFY(shop.useMachine(u"by-bit"_s));
    shop.prepare();
    shop.post();
    const auto stale = [&shop] { return shop.words(shop.dialog(), u"postStale"_s); };
    const auto beside = [&shop] { return shop.words(shop.dialog(), u"postBeside"_s); };
    QCOMPARE(stale() + beside(), QString());
    shop.saveFiles();
    QCOMPARE(stale() + beside(), QString());
    const QDir folder(shop.dialog().folder());
    const auto first = folder.entryList({u"*.nc"_s}, QDir::Files, QDir::Name);
    QCOMPARE(first.size(), 2);
    shop.close();

    // One bit less: what the second one had is of no use any more, and easily started.
    QVERIFY(run(shop.project, u"delete_operation"_s, {{u"operation"_s, shop.id(u"contour"_s)}}));
    QVERIFY(shop.ready());
    shop.post(); // not simulated again, so that nothing can be posted
    for (const auto &name : first)
        QVERIFY2(stale().contains(name) && stale().contains("Do not run them."_L1), qPrintable(stale()));
    shop.close();
    shop.simulate();
    shop.post();
    QVERIFY2(!stale().contains(first[0]) && stale().contains(first[1]), qPrintable(stale()));
    shop.saveFiles();
    QTRY_COMPARE(shop.asked, 1);
    QVERIFY(shop.ready());
    QCOMPARE(shop.dialog().report().saved, QStringList{first[0]});
    QVERIFY2(!stale().contains(first[0]) && stale().contains(first[1]), qPrintable(stale()));
    QCOMPARE(beside(), QString());
    shop.shot(u"left"_s);
    QCOMPARE(folder.entryList({u"*.nc"_s}, QDir::Files, QDir::Name), first); // it deletes nothing
    shop.close();

    // The files that cut are named beside those of a dry run, and the other way round.
    shop.post();
    shop.item<QCheckBox>(u"DLG-CAM-03.E8"_s).click();
    shop.close();
    shop.post();
    QVERIFY(!shop.isDry());
    QVERIFY2(beside().contains(first[0]) && !beside().contains(first[1]), qPrintable(beside()));
    QVERIFY2(stale().contains(first[1]), qPrintable(stale()));
    shop.saveFiles();
    const auto cutting = shop.dialog().report().saved;
    QCOMPARE(cutting.size(), 1);
    QVERIFY(beside().contains(first[0]));
    QVERIFY(shop.item<QCheckBox>(u"postDryRun"_s).isEnabled());
    shop.item<QCheckBox>(u"postDryRun"_s).click();
    QVERIFY(shop.ready());
    QVERIFY(shop.isDry());
    QVERIFY2(beside().contains(cutting[0]) && !beside().contains(first[0]), qPrintable(beside()));
    shop.close();

    // Whoever deleted it is not told of it.
    QVERIFY(QFile::remove(folder.filePath(first[1])));
    shop.post();
    QCOMPARE(stale(), QString());
}

void ViewportPostTest::whatIsLeftIsRemembered() {
    const QTemporaryDir folder, other;
    for (const auto *name : {"one.nc", "two.nc", "three.nc"}) {
        QFile file(folder.filePath(QString::fromLatin1(name)));
        QVERIFY(file.open(QIODevice::WriteOnly));
    }
    PostedFiles files{.key = u"b"_s, .when = QDateTime::currentDateTime(), .folder = folder.path(), .names = {u"one.nc"_s, u"two.nc"_s}, .isDryRun = true, .older = {}};
    files.older = {{.key = u"a"_s, .folder = folder.path(), .name = u"two.nc"_s, .isDryRun = false},
                   {.key = u"a"_s, .folder = folder.path(), .name = u"three.nc"_s, .isDryRun = false},
                   {.key = u"a"_s, .folder = folder.path(), .name = u"gone.nc"_s, .isDryRun = false},
                   {.key = u"a"_s, .folder = folder.filePath(u"card"_s), .name = u"four.nc"_s, .isDryRun = false}};
    const auto names = [](const QList<PostedFile> &left) {
        QStringList all;
        for (const auto &one : left)
            all << one.key + u' ' + one.name;
        return all;
    };
    const auto read = PostedFiles::from(files.json());
    QCOMPARE(read.names, files.names);
    QCOMPARE(names(read.older), names(files.older));
    QVERIFY(read.isDryRun && !read.older[0].isDryRun);
    // What was written last is what is there; a card that is not in the computer may come back.
    QCOMPARE(names(read.besides(folder.path(), {u"one.nc"_s})), (QStringList{u"a three.nc"_s, u"a four.nc"_s, u"b two.nc"_s}));
    QCOMPARE(names(read.besides(other.path(), {u"one.nc"_s})).size(), 4);
}

// trace: R-CAM-027.C7, C8, C9, DLG-CAM-03.E4, E8
// tests: R-CAM-027/TC-2
void ViewportPostTest::aDryRunUntilOneWentWell() {
    Posting shop;
    const QTemporaryDir first, second;
    for (const auto *member : {&first, &second})
        QVERIFY(shop.addMachine(member->path(), u"other-router"_s, u"Other router"_s, 76));
    const auto isDryFor = [&](const QTemporaryDir &member) {
        shop.app.settings.setProfileFolder(member.path());
        [&] {
            QVERIFY(shop.readMachines());
            shop.post();
        }();
        const bool isDry = shop.isDry();
        [&] { shop.close(); }();
        return isDry;
    };
    shop.prepare();
    QVERIFY(isDryFor(second));
    shop.post();
    QVERIFY(!shop.item<QCheckBox>(u"DLG-CAM-03.E8"_s).isVisible()); // there was none yet
    shop.saveFiles();
    QVERIFY(shop.item<QCheckBox>(u"DLG-CAM-03.E8"_s).isVisible());
    QVERIFY(!shop.item<QCheckBox>(u"DLG-CAM-03.E8"_s).isChecked());
    shop.item<QCheckBox>(u"DLG-CAM-03.E8"_s).click();
    QVERIFY(shop.isDry()); // the switch does not move by itself
    QVERIFY(!shop.item<QLabel>(u"postDryRunWhy"_s).isVisible());
    shop.close();

    QVERIFY(isDryFor(first));
    QVERIFY(!isDryFor(second));
    QVERIFY(shop.useMachine(u"other-router"_s));
    QVERIFY(isDryFor(second));
    QVERIFY(shop.useMachine(u"shapeoko-3-xl"_s));
    QVERIFY(!isDryFor(second));
    QVERIFY(shop.addMachine(second.path(), u"shapeoko-3-xl"_s, u"Shapeoko 3 XL"_s, 80));
    QVERIFY(isDryFor(second));
    QCOMPARE(shop.cuts, 0);
}

// trace: R-CAM-027.C12, C13, DLG-CAM-03.I2, A2, UXR-CAM-001
// tests: R-CAM-027/TC-4
void ViewportPostTest::onlyAClickCutsForReal() {
    const Posting shop;
    shop.prepare();
    shop.mode().posts().setWork(PostDialog::systemWork());
    shop.post();
    QVERIFY(shop.item<QLabel>(u"postUntested"_s).isVisible());
    QVERIFY(shop.words(shop.dialog(), u"postUntested"_s).startsWith("Nobody has checked the directions, units and lengths of this machine"_L1));
    auto &dryRun = shop.item<QCheckBox>(u"postDryRun"_s);
    for (const auto key : {Qt::Key_Return, Qt::Key_Escape}) {
        inTheDialog<QMessageBox>([key](QMessageBox &box) {
            QVERIFY(box.informativeText().contains("Nobody has checked the directions, units and lengths of this machine"_L1));
            QCOMPARE(box.text(), u"Cut for real on your first run?"_s);
            press(box, key);
        });
        dryRun.click();
        QVERIFY(shop.ready());
        QVERIFY(dryRun.isChecked());
        QVERIFY(shop.dialog().report().isDryRun);
    }
    inTheDialog<QMessageBox>([](QMessageBox &box) { // also with the focus on the other button
        for (auto *button : box.buttons())
            if (button->text() == "Cut for real"_L1)
                button->setFocus();
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Return);
    });
    dryRun.click();
    QVERIFY(dryRun.isChecked());
    inTheDialog<QMessageBox>([](QMessageBox &box) {
        for (auto *button : box.buttons())
            if (button->text() == "Cut for real"_L1)
                button->click();
    });
    dryRun.click();
    QVERIFY(shop.ready());
    QVERIFY(!dryRun.isChecked());
    QVERIFY(!shop.dialog().report().isDryRun);
    QVERIFY(!shop.item<QPlainTextEdit>(u"postHeading"_s).toPlainText().contains("DRY RUN"_L1));
    QCOMPARE(shop.words(shop.dialog(), u"postDryRunWords"_s), u"The files cut for real: the spindle turns and the bit goes into the blank."_s);
    shop.shot(u"real"_s);
}

// trace: UXR-CAM-001.V1, DLG-CAM-03.A2
void ViewportPostTest::enterAloneNeverCuts() {
    const Posting shop;
    shop.prepare();
    shop.chosen = shop.files.path();
    shop.isCut = true; // whoever is asked would cut
    shop.post();
    QVERIFY(shop.press(shop.dialog(), u"postChange"_s));
    for (int i = 0; i < 5 && shop.isOpen(); ++i) {
        QTest::keyClick(&shop.dialog(), Qt::Key_Return);
        QVERIFY(shop.ready());
    }
    QCOMPARE(shop.cuts, 0);
    const auto names = Posting::in(shop.files);
    QCOMPARE(names.size(), 1);
    QVERIFY2(names[0].contains("DRYRUN"_L1), qPrintable(names[0]));
}

// trace: SCR-CAM-04.I1, E1, R-CAM-028.C1, C2, C5
void ViewportPostTest::theSheetIsOfTheseFiles() {
    const Posting shop;
    shop.prepare();
    shop.post();
    shop.saveFiles();
    const auto name = shop.dialog().report().saved.value(0);
    QVERIFY(shop.press(shop.dialog(), u"postSheet"_s));
    auto *sheet = shop.mode().posts().sheet();
    QVERIFY(sheet && sheet->isVisible());
    QCOMPARE(shop.words(*sheet, u"setupSheetState"_s), u"The sheet belongs to the files that you saved last."_s);
    QVERIFY(sheet->findChild<QPushButton *>(u"setupSheetPrint"_s)->isVisible());
    const auto said = sheet->findChild<QWidget *>(u"SCR-CAM-04.E4"_s)->accessibleDescription();
    QVERIFY2(said.startsWith("Dry run"_L1) && said.contains(name) && said.contains("drawer B3"_L1) && said.contains("Nobody has checked the directions"_L1) && said.contains("Free space needed from the zero"_L1), qPrintable(said));
    QCOMPARE(sheet->pages().size(), 1);
    savePicture(*sheet, u"post-sheet"_s);
}

QTEST_MAIN(ViewportPostTest)
#include "viewport_post_test.moc"
