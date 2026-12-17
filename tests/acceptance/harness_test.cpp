// The acceptance harness itself: the tolerance, the 3D view in the picture, the evidence of a difference, a stuck or broken
// step, and a later step on its own (R-APP-906 TC-3, TC-4; R-APP-907 TC-1 to TC-3).
#include "../shell/graphics.h"
#include "../shell/left_behind.h"
#include "harness/driver.h"
#include "harness/pictures.h"
#include "harness/steps.h"
#include "tutorials/tutorials.h"

#include "start_screen.h"
#include "start_window.h"
#include "viewport.h"

#include <QFile>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QTimer>
#include <QToolButton>
#include <QtTest>

#include <algorithm>

using Qt::StringLiterals::operator""_s;

namespace {

const Tutorial &find(const QString &id) {
    static const auto all = tutorials();
    return *std::find_if(all.begin(), all.end(), [&](const Tutorial &t) { return t.id == id; });
}

// Create does nothing: the start screen asks for a project, and nobody listens.
void breakCreate(StartWindow &window, Project &) {
    QObject::disconnect(&window.startScreen(), &StartScreen::createWanted, &window, nullptr);
}

// Accepts a step's picture as tools/baselines.py does: the picture and the setup it was taken in.
void accept(const QString &output, const QString &baselines, const QString &step) {
    const QDir folder(QDir(baselines).filePath(operatingSystem()));
    folder.mkpath(u"."_s);
    QFile::remove(folder.filePath(step + u".png"_s));
    QVERIFY(QFile::copy(QDir(output).filePath(step + u".new.png"_s), folder.filePath(step + u".png"_s)));
    QFile report(QDir(output).filePath(step + u".json"_s));
    QVERIFY(report.open(QIODevice::ReadOnly));
    QFile setup(folder.filePath(step + u".json"_s));
    QVERIFY(setup.open(QIODevice::WriteOnly));
    setup.write(QJsonDocument(QJsonObject{{u"setup"_s, QJsonDocument::fromJson(report.readAll())[u"setup"_s]}}).toJson());
}

QImage changed(const QImage &image, int count, int by) {
    auto copy = image.copy();
    for (int i = 0; i < count; ++i) {
        const int x = i % copy.width(), y = i / copy.width();
        const auto colour = copy.pixelColor(x, y);
        copy.setPixelColor(x, y, QColor(std::min(255, colour.red() + by), colour.green(), colour.blue()));
    }
    return copy;
}

int red(const QImage &image, const QRect &area) {
    int count = 0;
    for (int y = area.top(); y <= area.bottom(); ++y)
        for (int x = area.left(); x <= area.right(); ++x)
            count += image.pixel(x, y) == qRgb(230, 0, 0);
    return count;
}

} // namespace

class HarnessTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { prepareForPictures(); }

    void toleranceDecides();
    void theViewIsInThePicture();
    void aDifferenceLeavesEvidence();
    void aBrokenStepExplainsItself();
    void aStuckStepExplainsItself();
    void aLaterStepRunsAlone();
    void everyStepHasACase();
};

// R-APP-907 TC-1
void HarnessTest::toleranceDecides() {
    QImage baseline(1440, 900, QImage::Format_RGB32);
    baseline.fill(QColor(100, 120, 140));
    QCOMPARE(qint64(baseline.width()) * baseline.height(), 1296000);

    QVERIFY(compare(baseline, baseline).same);
    const auto few = compare(changed(baseline, 1296, 20), baseline);
    QVERIFY2(few.same, qPrintable(few.reason));
    QCOMPARE(few.differing, 1296);

    const auto many = compare(changed(baseline, 1297, 20), baseline);
    QVERIFY(!many.same);
    QCOMPARE(many.differing, 1297);
    QVERIFY2(many.reason.contains(u"0.1%"), qPrintable(many.reason));
    QCOMPARE(many.difference.pixel(0, 0), qRgb(230, 0, 0));

    // A small change in one place: 64 pixels in a 32 × 32 square pass, 65 do not.
    const auto inSquare = [&](int count) {
        auto image = baseline.copy();
        for (int i = 0; i < count; ++i)
            image.setPixelColor(700 + i % 16, 400 + i / 16, QColor(100, 120, 170));
        return compare(image, baseline);
    };
    QVERIFY(inSquare(64).same);
    const auto dense = inSquare(65);
    QVERIFY(!dense.same);
    QCOMPARE(dense.densest, 65);
    QVERIFY2(dense.reason.contains(u"32 × 32 square"), qPrintable(dense.reason));

    auto slightly = baseline.copy();
    slightly.fill(QColor(108, 112, 148));
    QVERIFY(compare(slightly, baseline).same);
    slightly.fill(QColor(109, 120, 140));
    QVERIFY(!compare(slightly, baseline).same);

    const auto shorter = compare(baseline.copy(0, 0, 1440, 899), baseline);
    QVERIFY(!shorter.same);
    QVERIFY2(shorter.reason.contains(u"1440 × 899") && shorter.reason.contains(u"1440 × 900"), qPrintable(shorter.reason));
}

// R-APP-907 TC-2
void HarnessTest::theViewIsInThePicture() {
    if (const auto missing = missingGraphics(); !missing.isEmpty()) {
        if (graphicsRequired())
            QFAIL(qPrintable(missing));
        QSKIP(qPrintable(u"Nothing to draw the 3D view with: "_s + missing));
    }
    const auto centre = [](StartWindow &window) {
        auto &view = window.viewport();
        return view.mapTo(&window, view.rect().center());
    };
    Project empty;
    Settings settings;
    settings.setShowsPictures(false); // pictures of the steps make the timeline higher once there are steps (#33), and the view lower
    StartWindow emptyWindow(empty, settings);
    empty.create(u"print3d"_s);
    const auto background = takeWindowPicture(emptyWindow);

    Project project;
    StartWindow window(project, settings);
    project.create(u"print3d"_s);
    QVERIFY(runCommand(project, "create_part", R"({"name":"Box"})"));
    QVERIFY(runCommand(project, "add_extrude", R"({"part":"part-1","width":60,"depth":60,"distance":40})"));
    const auto first = takeWindowPicture(window);
    QCOMPARE(first.size(), QSize(1440, 900));
    QCOMPARE(first.devicePixelRatio(), 1.0);
    QCOMPARE(centre(window), centre(emptyWindow));
    // The box covers much of the view: a picture without the view, or with an empty one, fails here.
    const QRect view(window.viewport().mapTo(&window, QPoint()), window.viewport().size());
    qint64 covered = 0;
    for (int y = view.top(); y <= view.bottom(); ++y)
        for (int x = view.left(); x <= view.right(); ++x) {
            const QColor box = first.pixelColor(x, y), nothing = background.pixelColor(x, y);
            covered += std::abs(box.red() - nothing.red()) + std::abs(box.green() - nothing.green()) + std::abs(box.blue() - nothing.blue()) > 30;
        }
    QVERIFY2(covered * 5 > qint64(view.width()) * view.height(),
             qPrintable(u"the box changes %1 of the %2 pixels of the 3D view, fewer than a fifth"_s.arg(covered).arg(qint64(view.width()) * view.height())));
    QCOMPARE(takeWindowPicture(window), first);
    qInfo().noquote() << u"The 3D view was drawn by "_s + pictureSetup(window)[u"graphics"_s].toString();
}

// R-APP-907 TC-3 and TC-4, V1: no baseline, accepted, unchanged, a button moved, and back.
void HarnessTest::aDifferenceLeavesEvidence() {
    QTemporaryDir output, baselines;
    StepOptions options{output.path(), baselines.path()};
    const auto &bins = find(u"S7"_s);
    const QDir out(output.path());

    auto result = runStep(bins, 1, options);
    QVERIFY2(result.passed, qPrintable(result.failure));
    QCOMPARE(result.picture, u"not accepted"_s);
    QVERIFY(QFile::exists(out.filePath(u"S7.01.new.png"_s)));
    QCOMPARE(result.report[u"checks"_s].toString(), u"passed"_s);

    accept(output.path(), baselines.path(), u"S7.01"_s);
    result = runStep(bins, 1, options);
    QVERIFY2(result.passed, qPrintable(result.failure));
    QCOMPARE(result.picture, u"same"_s);
    QCOMPARE(result.report[u"differing"_s].toInteger(), 0);
    QVERIFY(!QFile::exists(out.filePath(u"S7.01.diff.png"_s)));

    QRect before, after;
    options.beforePicture = [&](StartWindow &window) {
        const auto *bar = window.findChild<QWidget *>(u"SCR-SHELL-02.E4"_s);
        QToolButton *button = nullptr; // the smallest, so that fewer than 0.1% of the pixels change: a picture card is larger (#38)
        for (auto *one : bar->findChildren<QToolButton *>())
            if (one->isVisible() && (!button || one->width() * one->height() < button->width() * button->height()))
                button = one;
        if (!button)
            return;
        before = QRect(button->mapTo(&window, QPoint()), button->size());
        button->move(button->pos() + QPoint(10, 0));
        after = before.translated(10, 0);
    };
    result = runStep(bins, 1, options);
    QVERIFY2(!before.isEmpty(), "the toolbar has no button to move");
    QVERIFY(!result.passed);
    QCOMPARE(result.picture, u"differs"_s);
    // Fewer than 0.1% of the pixels change, so it is the square around the button that tells.
    QVERIFY2(result.failure.startsWith(u"S7.01: the picture differs from the accepted one: "_s) && result.failure.contains(u"32 × 32 square"),
             qPrintable(result.failure));
    QCOMPARE(result.report[u"checks"_s].toString(), u"passed"_s); // the picture failed it, not what the core says
    for (const auto &file : {u"S7.01.new.png"_s, u"S7.01.baseline.png"_s, u"S7.01.diff.png"_s})
        QVERIFY2(QFile::exists(out.filePath(file)), qPrintable(file));
    const QImage difference(out.filePath(u"S7.01.diff.png"_s));
    QVERIFY(red(difference, before.adjusted(0, 0, -10, 0)) > 0); // where it was
    QVERIFY(red(difference, after.adjusted(10, 0, 0, 0)) > 0);   // and where it is
    QCOMPARE(red(difference, QRect(0, 0, 1440, 900)) - red(difference, before.united(after)), 0);

    options.beforePicture = {}; // back as it was
    result = runStep(bins, 1, options);
    QVERIFY2(result.passed, qPrintable(result.failure));
    QCOMPARE(result.picture, u"same"_s);
    QVERIFY(!QFile::exists(out.filePath(u"S7.01.diff.png"_s)));

    // R-APP-907 TC-5: a baseline drawn with another 3D device or other fonts is not compared, and says so.
    QFile setup(QDir(baselines.path()).filePath(operatingSystem() + u"/S7.01.json"_s));
    QVERIFY(setup.open(QIODevice::WriteOnly));
    setup.write(R"({"setup":{"os":"linux","qt":"6.0.0","graphics":"another","font":"Other 13 px"}})");
    setup.close();
    result = runStep(bins, 1, options);
    QVERIFY2(result.passed, qPrintable(result.failure));
    QCOMPARE(result.picture, u"not comparable"_s);
    QCOMPARE(result.report[u"baselineSetup"_s].toObject()[u"graphics"_s].toString(), u"another"_s);
    QCOMPARE(result.report[u"setup"_s].toObject()[u"os"_s].toString(), operatingSystem()); // both setups are in the report
    QVERIFY(QFile::exists(out.filePath(u"S7.01.new.png"_s)));
    QVERIFY(!QFile::exists(out.filePath(u"S7.01.diff.png"_s)));
}

// R-APP-906 TC-3, first half, and V1: without Create's action, all three tutorials fail and say why.
void HarnessTest::aBrokenStepExplainsItself() {
    QTemporaryDir output, baselines;
    for (const auto &id : {u"S2"_s, u"S7"_s, u"S8"_s}) {
        const auto result = runStep(find(id), 1, {output.path(), baselines.path(), Driver::defaultLimit, breakCreate});
        QVERIFY2(!result.passed, qPrintable(id));
        QCOMPARE(result.failure, id + u" step 1: SCR-SHELL-01.E5 — expected Model workspace, actual Start screen"_s);
        QCOMPARE(result.report[u"checks"_s].toString(), u"failed"_s);
        QVERIFY(QFile::exists(QDir(output.path()).filePath(id + u".01.new.png"_s))); // the picture is kept all the same
        QVERIFY(!QDir(QDir(output.path()).filePath(id + u".01"_s)).exists());       // and nothing for a next step
    }

    // A value of the core that is not the expected one names both.
    Project project;
    Settings settings;
    StartWindow window(project, settings);
    project.create(u"print3d"_s);
    Driver member(window, project, u"S7 step 1"_s);
    QVERIFY(member.expect(u"project"_s, u"units"_s, R"("mm")"));
    QVERIFY(!member.expect(u"project"_s, u"units"_s, R"("in_decimals")"));
    QCOMPARE(member.failure(), u"S7 step 1: project.units — expected \"in_decimals\", actual \"mm\""_s);
    Driver other(window, project, u"S7 step 1"_s);
    QVERIFY(!other.click(u"noSuchButton"_s));
    QCOMPARE(other.failure(), u"S7 step 1: there is no control named noSuchButton"_s);
}

// R-APP-906 TC-3, second half: a rebuild that never ends fails the step after the limit, naming the event.
void HarnessTest::aStuckStepExplainsItself() {
    QCOMPARE(Driver::defaultLimit, 30000);
    QCOMPARE(StepOptions{}.limit, Driver::defaultLimit);
    Project project;
    Settings settings;
    StartWindow window(project, settings);
    window.show();

    Driver stuck(window, project, u"Stuck step 1"_s, 300);
    QVERIFY(stuck.click(u"type-print3d"_s) && stuck.type(u"projectName"_s, u"stuck"_s) && stuck.click(u"SCR-SHELL-01.E5"_s));
    QElapsedTimer waited;
    waited.start();
    QVERIFY(!stuck.waitForRebuild()); // creating a project builds no shapes, so no rebuild ends
    QVERIFY(waited.elapsed() >= 300);
    QCOMPARE(stuck.failure(),
             u"Stuck step 1: waited 0.3 s after SCR-SHELL-01.E5 for the rebuild-finished event (Project::rebuilt), which did not come"_s);

    // One that comes, later than the action, ends the wait; and the next wait needs a new one.
    Driver building(window, project, u"Building step 1"_s, 5000);
    QTimer::singleShot(100, &project, [&] {
        runCommand(project, "create_part", R"({"name":"Box"})");
        runCommand(project, "add_extrude", R"({"part":"part-1","width":20,"depth":20,"distance":10})");
    });
    QVERIFY2(building.waitForRebuild(), qPrintable(building.failure()));
    Driver again(window, project, u"Building step 2"_s, 200);
    QVERIFY(again.click(u"SCR-SHELL-02.E1"_s));
    QVERIFY(!again.waitForRebuild());
}

// R-APP-906 TC-4
void HarnessTest::aLaterStepRunsAlone() {
    QTemporaryDir output, baselines;
    const StepOptions options{output.path(), baselines.path()};
    const auto &two = find(u"Sample"_s);
    auto first = runStep(two, 1, options);
    QVERIFY2(first.passed, qPrintable(first.failure));
    QVERIFY(QFile::exists(QDir(output.path()).filePath(u"Sample.01/two-steps.hackcad"_s)));

    auto second = runStep(two, 2, options);
    QVERIFY2(second.passed, qPrintable(second.failure));
    QCOMPARE(second.start, u"saved"_s);

    QVERIFY(QDir(QDir(output.path()).filePath(u"Sample.01"_s)).removeRecursively());
    second = runStep(two, 2, options);
    QVERIFY2(second.passed, qPrintable(second.failure));
    QCOMPARE(second.start, u"replayed"_s);
    QCOMPARE(second.report[u"start"_s].toString(), u"replayed"_s);
}

// R-APP-906 C1: CMakeLists.txt names one ctest case for each scripted step.
void HarnessTest::everyStepHasACase() {
    QStringList steps;
    for (const auto &tutorial : tutorials())
        for (int n = 1; n <= tutorial.steps.size(); ++n)
            steps << stepName(tutorial, n);
    QCOMPARE(QStringLiteral(HACKCAD_ACCEPTANCE_STEPS).split(u','), steps);
}

QTEST_MAIN(HarnessTest)
#include "harness_test.moc"
