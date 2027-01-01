// The setup sheet of a job that is posted, read back from its PDF (R-CAM-028, SCR-CAM-04).
#include "cam_shop.h"
#include "pdf_reader.h"
#include "setup_panel.h"
#include "setup_sheet.h"
#include "setup_work.h"

#include <QAbstractButton>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>

namespace {

using namespace Qt::StringLiterals;

const QString OVER_X = u"Turn the blank over so that the front edge goes to the back."_s;
const QStringList SAFETY{u"Eye and ear protection on"_s, u"Clamps and screws clear of the path"_s, u"Emergency stop within reach"_s, u"Another person present for a first run"_s};

/** What the core says of a job with these bits in each of its setups; a file for a setup, or one for each bit. */
struct Posted {
    bool isDryRun = false, measures = false, isByHand = true, isFileForBit = false;
    QList<QList<int>> bits; ///< The T-numbers for each setup.
    QString state = u"saved"_s;
    QJsonArray reasons = {};

    static QJsonObject bit(int number) {
        return {{u"number"_s, number}, {u"name"_s, u"Flat end mill %1 mm"_s.arg(number)}, {u"drawer"_s, u"B%1"_s.arg(number)}, {u"speed"_s, 16000 + number}, {u"out"_s, u"%1 mm"_s.arg(20 + number)}};
    }
    QJsonArray files(const CamJob &job) const {
        QJsonArray files;
        for (qsizetype i = 0; i < bits.size(); ++i) {
            QList<QJsonArray> each{{}};
            for (const int number : bits[i]) {
                if (isFileForBit && !each.last().isEmpty())
                    each << QJsonArray();
                each.last() << bit(number);
            }
            for (const auto &those : each)
                files << QJsonObject{{u"name"_s, u"top-%1%2.nc"_s.arg(files.size() + 1).arg(isDryRun ? u"-DRYRUN"_s : QString())}, {u"setup"_s, job.setups[i].id}, {u"number"_s, files.size() + 1}, {u"bits"_s, those}, {u"time"_s, u"12 min"_s}};
        }
        return files;
    }
    SetupSheet::Run run(const CamJob &job) const {
        QJsonArray room;
        for (const auto &setup : job.setups)
            room << QJsonObject{{u"setup"_s, setup.id}, {u"right"_s, u"21.13 in"_s}, {u"left"_s, u"0.13 in"_s}, {u"back"_s, u"15.13 in"_s}, {u"front"_s, u"0.13 in"_s}, {u"up"_s, u"0.39 in"_s}, {u"down"_s, u"25.05 mm"_s}};
        const QJsonObject report{{u"state"_s, state}, {u"dryRun"_s, isDryRun}, {u"byHand"_s, isByHand}, {u"measures"_s, measures}, {u"files"_s, state == u"blocked"_s ? QJsonArray() : files(job)}, {u"room"_s, room}, {u"reasons"_s, reasons}};
        SetupSheet::Run made{.project = u"Router table"_s, .date = u"31 December 2026"_s, .report = PostReport::from(QJsonDocument(report).toJson()), .saved = {}};
        for (const auto &file : made.report.files)
            made.saved << file.name;
        return made;
    }
};

/** The two setups of the router table with its zero on top at the front left, each with an operation for each bit. */
CamJob jobWith(const QList<QList<int>> &bits) {
    const cam_shop::Shop shop;
    CamJob job;
    [&] {
        shop.go();
        QVERIFY(shop.create());
        shop.button(u"cam-setup"_s).click();
        QVERIFY(shop.ready());
        const auto &panel = shop.mode().setups().panel();
        for (const auto &name : {u"flipX"_s, u"setupOk"_s}) {
            panel.findChild<QAbstractButton *>(name)->click();
            QVERIFY(shop.ready());
        }
        job = CamJob::from(shop.job());
        QCOMPARE(job.setups.size(), 2);
    }();
    for (qsizetype i = 0; i < bits.size() && i < job.setups.size(); ++i) {
        job.setups[i].operations.clear();
        for (const int number : bits[i])
            job.setups[i].operations << CamOperation{.id = u"cut-%1-%2"_s.arg(i).arg(number), .name = u"Pocket %1"_s.arg(number), .type = u"pocket"_s, .problem = {}, .tool = u"bit-%1"_s.arg(number),
                                                     .toolName = u"Flat end mill %1 mm"_s.arg(number), .toolNumber = number, .need = {}, .settings = {}, .geometry = {}, .state = OperationState::Ready,
                                                     .warnings = {}, .time = {}, .depth = {}, .cannotReach = {}};
    }
    return job;
}

/** The words of a page as somebody reads them: lines that were broken are joined. */
QString wordsOf(const pdf::Page &page) { return page.words.join(u' ').simplified(); }

pdf::File printed(const CamJob &job, const SetupSheet::Run &run, bool onLetter = true) { return pdf::File(pagesToPdf(SetupSheet::pages(job, run, onLetter), u"Setup sheet"_s)); }

} // namespace

class SetupSheetRunTest : public QObject {
    Q_OBJECT
private slots:
    void twoSetupsOnOnePage();
    void eachWayToChangeABit_data();
    void eachWayToChangeABit();
    void aCircuitBoardHasChecksOfItsOwn();
    void notReadyToRun();
    void eightBitsOnOnePage_data();
    void eightBitsOnOnePage();
    void whatDoesNotFitGoesOn();
};

// tests: R-CAM-028/TC-1
// trace: R-CAM-028.C1, R-CAM-028.C2, R-CAM-028.C3, R-CAM-028.C4, SCR-CAM-04.E1, SCR-CAM-04.E3, SCR-CAM-04.E4, SCR-CAM-04.E5, SCR-CAM-04.E6
void SetupSheetRunTest::twoSetupsOnOnePage() {
    const Posted posted{.bits = {{1, 2}, {3, 4}}};
    const auto job = jobWith(posted.bits);
    const auto file = printed(job, posted.run(job));
    QCOMPARE(file.problems, QStringList());
    QCOMPARE(file.pages.size(), 1);
    QVERIFY(std::abs(file.pages[0].size.width() - 215.9) < 0.5 && std::abs(file.pages[0].size.height() - 279.4) < 0.5);
    const auto words = wordsOf(file.pages[0]);
    const QStringList wanted{u"Router table"_s, job.machineName, u"top-1.nc"_s, u"top-2.nc"_s, u"12 min"_s, OVER_X, u"Zero"_s, u"21.13 in to the right (+X)"_s, u"15.13 in to the back (+Y)"_s, u"25.05 mm down (-Z)"_s,
                             u"touch off X and Y at the zero in the picture, then touch off Z on the top of the blank"_s, u"Switch the spindle on by hand only when the file stops and asks for it"_s,
                             u"HackCAD cannot see where the blank lies on the machine"_s};
    for (const auto &one : wanted + SAFETY)
        QVERIFY2(words.contains(one), qPrintable(one + u" is not in "_s + words));
    for (int bit = 1; bit <= 4; ++bit)
        for (const auto &one : {u"Flat end mill %1 mm"_s.arg(bit), u"B%1"_s.arg(bit), QLocale().toString(16000 + bit), u"%1 mm"_s.arg(20 + bit)})
            QVERIFY2(words.contains(one), qPrintable(one));
    QVERIFY(!words.contains(u"DRY RUN"_s) && !words.contains(u"NOT READY"_s));
    QVERIFY2(!words.contains(u"is safe"_s) && !words.contains(u"safe to"_s), "nobody can say that from here");
}

// tests: R-CAM-028/TC-4
// trace: R-CAM-028.C9, SCR-CAM-04.E6
void SetupSheetRunTest::aCircuitBoardHasChecksOfItsOwn() {
    const Posted posted{.bits = {{1, 2}, {3, 4}}};
    auto job = jobWith(posted.bits);
    const QStringList checks{u"do not blow or sweep"_s, u"fitting dust mask"_s, u"with a meter"_s, u"lies flat"_s};
    const auto plain = wordsOf(printed(job, posted.run(job)).pages[0]);
    for (const auto &one : checks)
        QVERIFY2(!plain.contains(one), qPrintable(one));
    job.setups[1].operations[0].type = u"isolation"_s;
    const auto file = printed(job, posted.run(job));
    QCOMPARE(file.pages.size(), 1);
    const auto words = wordsOf(file.pages[0]);
    for (const auto &one : checks)
        QVERIFY2(words.contains(one), qPrintable(one + u" is not in "_s + words));
    job.setups[1].operations[0].state = OperationState::Off;
    QVERIFY(!wordsOf(printed(job, posted.run(job)).pages[0]).contains(u"with a meter"_s));
}

void SetupSheetRunTest::eachWayToChangeABit_data() {
    QTest::addColumn<bool>("measures");
    QTest::addColumn<bool>("isFileForBit");
    QTest::addRow("the machine measures") << true << false;
    QTest::addRow("a file for each bit") << false << true;
    QTest::addRow("a pause and by hand") << false << false;
}

// tests: R-CAM-028/TC-2
// trace: R-CAM-028.C4, R-CAM-028.C5
void SetupSheetRunTest::eachWayToChangeABit() {
    QFETCH(const bool, measures);
    QFETCH(const bool, isFileForBit);
    const Posted posted{.isDryRun = true, .measures = measures, .isFileForBit = isFileForBit, .bits = {{1, 2, 3}}};
    auto job = jobWith(posted.bits);
    job.setups.resize(1);
    const auto run = posted.run(job);
    QCOMPARE(run.report.files.size(), isFileForBit ? 3 : 1);
    const auto file = printed(job, run);
    QCOMPARE(file.pages.size(), 1);
    const auto words = wordsOf(file.pages[0]);
    QVERIFY(words.contains(u"DRY RUN"_s) && words.contains(u"with the spindle off. They cut nothing."_s));
    QVERIFY(words.contains(u"Spindle switched off, and left off for the whole dry run"_s));
    QCOMPARE(words.contains(u"the machine measures each bit"_s), measures);
    QCOMPARE(words.count(u"touch off Z"_s), measures ? 1 : 3);
    QCOMPARE(words.count(u"When the file stops for the bit"_s), isFileForBit ? 0 : 2);
    const auto steps = SetupSheet::steps(job, 0, run);
    for (int i = 1; isFileForBit && i <= 3; ++i) { // before a file is run its own bit is set
        const auto step = steps.filter(u"Run top-%1-DRYRUN.nc."_s.arg(i));
        QCOMPARE(step.size(), 1);
        QVERIFY(step[0].contains(u"fit T%1,"_s.arg(i)) && step[0].indexOf(u"touch off Z"_s) < step[0].indexOf(u"Run top"_s));
    }
}

// tests: R-CAM-028/TC-3
// trace: R-CAM-028.C6, SCR-CAM-04.S2
void SetupSheetRunTest::notReadyToRun() {
    const auto gouge = u"Pocket in setup A: The bit goes 1 mm too deep."_s;
    const Posted posted{.bits = {{1}, {2}}, .state = u"blocked"_s, .reasons = {QJsonObject{{u"code"_s, u"finding"_s}, {u"text"_s, gouge}, {u"moment"_s, 3.5}}}};
    const auto job = jobWith(posted.bits);
    const auto run = posted.run(job);
    QVERIFY(!run.isReady());
    const auto file = printed(job, run);
    const auto words = wordsOf(file.pages[0]);
    QVERIFY(words.contains(u"NOT READY TO RUN"_s) && words.contains(gouge));
    QVERIFY(!words.contains(u".nc"_s) && !words.contains(u"Run "_s));
    // while it is still checked, and when that was stopped, it is no more ready
    for (const auto &state : {QString(), u"stopped"_s, u"something new"_s}) {
        auto other = posted;
        other.state = state;
        QVERIFY(!other.run(job).isReady());
    }
}

void SetupSheetRunTest::eightBitsOnOnePage_data() {
    QTest::addColumn<bool>("onLetter");
    QTest::addRow("Letter") << true;
    QTest::addRow("A4") << false;
}

// trace: R-CAM-028.C7
void SetupSheetRunTest::eightBitsOnOnePage() {
    QFETCH(const bool, onLetter);
    const Posted posted{.bits = {{1, 2, 3, 4}, {5, 6, 7, 8}}};
    const auto job = jobWith(posted.bits);
    const auto file = printed(job, posted.run(job), onLetter);
    QCOMPARE(file.pages.size(), 1);
    const auto words = wordsOf(file.pages[0]);
    for (int bit = 1; bit <= 8; ++bit)
        QVERIFY(words.contains(u"B%1"_s.arg(bit)) && words.contains(u"fit T%1,"_s.arg(bit)));
    for (const auto &line : SAFETY)
        QVERIFY(words.contains(line));
}

// trace: R-CAM-028.C8, SCR-CAM-04.S1
void SetupSheetRunTest::whatDoesNotFitGoesOn() {
    QList<int> many;
    for (int i = 1; i <= 24; ++i)
        many << i;
    const Posted posted{.bits = {many, many}};
    const auto job = jobWith(posted.bits);
    const auto file = printed(job, posted.run(job));
    QVERIFY(file.pages.size() > 1);
    for (qsizetype i = 0; i < file.pages.size(); ++i)
        QVERIFY(wordsOf(file.pages[i]).contains(u"Page %1 of %2 · %3"_s.arg(QString::number(i + 1), QString::number(file.pages.size()), job.name)));
}

QTEST_MAIN(SetupSheetRunTest)
#include "setup_sheet_run_test.moc"
