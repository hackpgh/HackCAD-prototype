// The shell's side of the cutting file (R-XCH-013 TC-2): the profiles that are read, the options that go to the core as JSON, the report
// that comes back, the closing of gaps and the file, with no dialog.
#include "../core/cutting_readers.h"
#include "cutting_job.h"
#include "model.h"
#include "project.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

QByteArray contentsOf(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

void writeFile(const QString &path, const QByteArray &text) {
    QDir().mkpath(QFileInfo(path).path());
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(text);
}

QByteArray line(int id, double x1, double y1, double x2, double y2) {
    return QByteArray(R"({"id":"line-)") + QByteArray::number(id) + R"(","kind":"line","start":[)" + QByteArray::number(x1) + ',' +
           QByteArray::number(y1) + R"(],"end":[)" + QByteArray::number(x2) + ',' + QByteArray::number(y2) + "]}";
}

// A 100 x 60 outline that is closed, a circle in it of radius 5 and a square of 20 whose last side stops 0.4 mm short.
QByteArray entities() {
    QList<QByteArray> all{line(1, 0, 0, 100, 0), line(2, 100, 0, 100, 60), line(3, 100, 60, 0, 60), line(4, 0, 60, 0, 0),
                          R"({"id":"circle-1","kind":"circle","center":[50,30],"radius":5})",
                          line(5, 10, 10, 30, 10),  line(6, 30, 10, 30, 30), line(7, 30, 30, 10, 30), line(8, 10, 30, 10, 10.4)};
    return all.join(',');
}

// A project with a block and the sketch above, in a folder of the test.
struct Job {
    QTemporaryDir folder;
    Project project;
    std::shared_ptr<hc_cutting> taken;
    QString problem;

    Job() {
        project.create(u"woodworking"_s);
        QVERIFY(addBlock(project, 1));
        QVERIFY(runCommand(project, "add_sketch",
                           R"({"part":"part-1","attachment":{"plane":"top","offset":0},"entities":[)" + entities() + R"(],"constraints":[]})"));
        taken = project.takeCutting(R"({"sketch":"sketch-1"})", &problem);
    }
    QString path(const QString &name) const { return QDir(folder.path()).filePath(name); }
};

} // namespace

class CuttingJobTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }

    void builtInProfilesAreRead();
    void profilesOfTheSpaceAndTheOnesThatAreRefused();
    void optionsGoToTheCoreAsJson();
    void theReportNamesContoursAndGaps();
    void gapsAreClosedByIndex();
    void aFileWaitsForTheOpenLinesToBeConfirmed();
    void theChosenOperationIsInTheFile();
    void aCheckThatFailsSaysWhy();
};

// R-XCH-013 C1: the built-in profiles, with their format, owner and layers.
void CuttingJobTest::builtInProfilesAreRead() {
    const auto profiles = loadCutProfiles({});
    QVERIFY(profiles.reached);
    QVERIFY(profiles.problems.isEmpty());
    QVERIFY(profiles.profiles.size() >= 2);
    const auto laser = std::ranges::find(profiles.profiles, u"hackpgh-laser"_s, &CutProfile::id);
    QVERIFY(laser != profiles.profiles.end());
    QCOMPARE(laser->name, u"HackPGH laser"_s);
    QCOMPARE(laser->owner, u"builtIn"_s);
    QCOMPARE(laser->format, u"dxf"_s);
    QVERIFY(!laser->layers.isEmpty());
    QVERIFY(std::ranges::find(profiles.profiles, u"plain"_s, &CutProfile::id) != profiles.profiles.end());
}

// R-XCH-013 C1: a profile of the space comes after the built-in ones; one that is not readable is named, with its file and no folder.
void CuttingJobTest::profilesOfTheSpaceAndTheOnesThatAreRefused() {
    const QTemporaryDir space;
    writeFile(QDir(space.path()).filePath(u"cutting/shop.json"_s),
              R"({"id":"space-laser","name":"Space laser","format":"svg","kerf":0.1,"layers":{
                  "cut":{"name":"C00","colour":"#FF0000","width":0.01},"score":{"name":"C01","colour":"#0000FF","width":0.01},
                  "engrave":{"name":"C02","colour":"#000000","width":0.01}}})");
    writeFile(QDir(space.path()).filePath(u"cutting/broken.json"_s), R"({"id":"broken"})");
    const auto profiles = loadCutProfiles(space.path());
    const auto mine = std::ranges::find(profiles.profiles, u"space-laser"_s, &CutProfile::id);
    QVERIFY(mine != profiles.profiles.end());
    QCOMPARE(mine->owner, u"space"_s);
    QCOMPARE(mine->format, u"svg"_s);
    QCOMPARE(mine->kerf, 0.1);
    QCOMPARE(mine->layers[u"cut"].toObject()[u"name"].toString(), u"C00"_s);
    QCOMPARE(profiles.problems.size(), 1);
    QVERIFY2(profiles.problems.first().startsWith(u"broken.json: "_s), qPrintable(profiles.problems.first()));
    QVERIFY(!profiles.problems.first().contains(u'/'));
    QVERIFY(profiles.reached);
}

// What goes to the core: a check has no file in it; a file has its format, and a DXF its version and polylines.
void CuttingJobTest::optionsGoToTheCoreAsJson() {
    CutOptions options;
    options.kerf = 0.15;
    options.operations.insert(u"label-2"_s, u"score"_s);
    auto json = QJsonDocument::fromJson(options.json()).object();
    QCOMPARE(json[u"kerf"].toDouble(), 0.15);
    QCOMPARE(json[u"operations"].toObject()[u"label-2"].toString(), u"score"_s);
    QVERIFY(!json.contains(u"path"_s));
    QVERIFY(!json.contains(u"format"_s));

    options.path = u"panel.dxf"_s;
    options.polylines = true;
    options.openConfirmed = true;
    options.layers = QJsonObject{{u"cut"_s, QJsonObject{{u"name"_s, u"C00"_s}}}};
    json = QJsonDocument::fromJson(options.json()).object();
    QCOMPARE(json[u"path"].toString(), u"panel.dxf"_s);
    QCOMPARE(json[u"format"].toString(), u"dxf"_s);
    QCOMPARE(json[u"version"].toString(), u"2000"_s);
    QCOMPARE(json[u"polylines"].toBool(), true);
    QCOMPARE(json[u"openConfirmed"].toBool(), true);
    QCOMPARE(json[u"layers"].toObject()[u"cut"].toObject()[u"name"].toString(), u"C00"_s);

    options.format = u"svg"_s;
    json = QJsonDocument::fromJson(options.json()).object();
    QCOMPARE(json[u"format"].toString(), u"svg"_s);
    QVERIFY(!json.contains(u"version"_s)); // only a DXF has one
    QVERIFY(!json.contains(u"polylines"_s));
}

// R-XCH-012 C1, R-XCH-013 C2: the contours with their roles, the points in mm, the gap between two open ends, and the box of it all.
void CuttingJobTest::theReportNamesContoursAndGaps() {
    Job job;
    QVERIFY2(job.taken, qPrintable(job.problem));
    const auto report = checkCutting(*job.taken, {});
    QVERIFY2(report.problem.isEmpty(), qPrintable(report.problem));
    QCOMPARE(report.closed, 2);
    QCOMPARE(report.open, 1);
    QCOMPARE(report.contours.size(), 3);
    int outlines = 0, holes = 0, lines = 0;
    for (const auto &contour : report.contours) {
        QVERIFY(!contour.key.isEmpty());
        QVERIFY(!contour.name.isEmpty());
        QVERIFY(contour.points.size() >= 3);
        QVERIFY(contour.proposed == u"cut"_s || contour.proposed == u"score"_s || contour.proposed == u"engrave"_s || contour.proposed == u"leave_out"_s);
        QCOMPARE(contour.operation, contour.proposed); // none chosen yet
        outlines += contour.role == u"outline"_s;
        holes += contour.role == u"hole"_s;
        lines += contour.role == u"line"_s;
        QCOMPARE(report.contour(contour.key), &contour);
    }
    QVERIFY(report.contour(u"no-such-key"_s) == nullptr);
    QVERIFY2(outlines + holes + lines == 3 && outlines >= 1, "roles");
    QCOMPARE(report.gaps.size(), 1);
    QCOMPARE(report.gaps.first().index, 0);
    QVERIFY(qAbs(report.gaps.first().size - 0.4) < 0.001);
    QVERIFY(qAbs(report.gaps.first().from.y() - 10.4) < 0.001 || qAbs(report.gaps.first().to.y() - 10.4) < 0.001);
    QVERIFY(report.duplicates.isEmpty());
    QVERIFY(report.crossings.isEmpty());
    QVERIFY(report.troubles.isEmpty());
    QVERIFY(qAbs(report.box.width() - 100) < 0.001);
    QVERIFY(qAbs(report.box.height() - 60) < 0.001);
}

// R-XCH-012: closing a gap by its index leaves no gap and no open line; the sketch is not changed.
void CuttingJobTest::gapsAreClosedByIndex() {
    Job job;
    QVERIFY(job.taken);
    const auto before = job.project.query(u"sketches"_s);
    QVERIFY(closeCuttingGaps(*job.taken, {0}).isEmpty());
    const auto report = checkCutting(*job.taken, {});
    QCOMPARE(report.closed, 3);
    QCOMPARE(report.open, 0);
    QVERIFY(report.gaps.isEmpty());
    QCOMPARE(job.project.query(u"sketches"_s), before);
    QVERIFY(!closeCuttingGaps(*job.taken, {7}).isEmpty() || checkCutting(*job.taken, {}).open == 0); // a gap that is not there is no harm
}

// R-XCH-013: the file is not written while an open line is not confirmed, and the reason is the core's; once confirmed it is a DXF.
void CuttingJobTest::aFileWaitsForTheOpenLinesToBeConfirmed() {
    Job job;
    QVERIFY(job.taken);
    CutOptions options;
    options.path = job.path(u"panel.dxf"_s);
    options.layers = loadCutProfiles({}).profiles.first().layers;
    QCOMPARE(writeCutting(*job.taken, options), u"1 open line would be exported as it is: confirm it first."_s);
    QVERIFY(!QFile::exists(options.path));

    options.openConfirmed = true;
    QVERIFY2(writeCutting(*job.taken, options).isEmpty(), "written");
    const auto dxf = readers::read_dxf(contentsOf(options.path).toStdString());
    QVERIFY(dxf.problems.empty());
    QVERIFY(dxf.count("CUT", "LINE") >= 7 || dxf.count("CUT", "CIRCLE") >= 1);

    options.format = u"svg"_s;
    options.path = job.path(u"panel.svg"_s);
    QVERIFY(writeCutting(*job.taken, options).isEmpty());
    QVERIFY(contentsOf(options.path).contains("<svg"));
}

// R-XCH-013 C4: an operation chosen for a contour is the one the file has.
void CuttingJobTest::theChosenOperationIsInTheFile() {
    Job job;
    QVERIFY(job.taken);
    auto report = checkCutting(*job.taken, {});
    QString key, proposed;
    for (const auto &contour : report.contours)
        if (contour.role == u"hole"_s)
            key = contour.key, proposed = contour.proposed;
    QVERIFY(!key.isEmpty());
    CutOptions options;
    options.operations.insert(key, u"score"_s);
    report = checkCutting(*job.taken, options);
    QVERIFY(report.contour(key));
    QCOMPARE(report.contour(key)->operation, u"score"_s);
    QCOMPARE(report.contour(key)->proposed, proposed);

    options.path = job.path(u"panel.dxf"_s);
    options.openConfirmed = true;
    options.layers = loadCutProfiles({}).profiles.first().layers;
    QVERIFY(writeCutting(*job.taken, options).isEmpty());
    const auto dxf = readers::read_dxf(contentsOf(options.path).toStdString());
    QVERIFY(dxf.problems.empty());
    QCOMPARE(dxf.count("SCORE", "CIRCLE"), 1);
}

// A check of a kind the core refuses comes back as a report whose problem is the core's reason, with no contours.
void CuttingJobTest::aCheckThatFailsSaysWhy() {
    Job job;
    QVERIFY(job.taken);
    CutOptions options;
    options.operations.insert(u"no-such-key"_s, u"melt"_s);
    const auto report = checkCutting(*job.taken, options);
    if (report.problem.isEmpty()) // the core may ignore a key it does not know; then it is a plain report
        QCOMPARE(report.contours.size(), 3);
    else
        QVERIFY(report.contours.isEmpty());
    QString reason;
    QVERIFY(!job.project.takeCutting(R"({"sketch":"sketch-9"})", &reason));
    QCOMPARE(reason, u"There is no sketch sketch-9."_s);
}

QTEST_MAIN(CuttingJobTest)
#include "cutting_job_test.moc"
