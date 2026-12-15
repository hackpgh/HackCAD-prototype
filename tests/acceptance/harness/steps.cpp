#include "steps.h"

#include "driver.h"
#include "pictures.h"
#include "project.h"
#include "settings.h"
#include "start_screen.h"
#include "start_window.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>

using Qt::StringLiterals::operator""_s;

QString stepName(const Tutorial &tutorial, int number) {
    return u"%1.%2"_s.arg(tutorial.id).arg(number, 2, 10, QLatin1Char('0'));
}

namespace {

// The project that a step saved, in a folder of its own, so that the file keeps the name of the project.
QString savedResult(const QString &output, const QString &step) {
    const QDir folder(QDir(output).filePath(step));
    const auto files = folder.entryList({u"*.hackcad"_s}, QDir::Files);
    return files.size() == 1 ? folder.filePath(files.first()) : QString();
}

bool writeJson(const QString &path, const QJsonObject &object) {
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(QJsonDocument(object).toJson()) > 0;
}

QJsonObject readJson(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()).object() : QJsonObject();
}

// Brings the window to where the step before `number` left it. Gives why that failed, or nothing.
QString reachStart(const Tutorial &tutorial, int number, const StepOptions &options, StartWindow &window, Project &project,
                   Settings &settings, QString &start) {
    start = u"start screen"_s;
    if (number == 1)
        return {};
    const auto before = stepName(tutorial, number - 1);
    if (const auto saved = savedResult(options.output, before); !saved.isEmpty()) {
        start = u"saved"_s;
        settings.addRecent(saved); // as if the member had worked on it before; then it is the first in Recent
        Driver driver(window, project, u"%1 step %2, opening the result of %3"_s.arg(tutorial.id).arg(number).arg(before), options.limit);
        if (!driver.click(u"recent-1"_s))
            return driver.failure();
        if (window.startScreen().isVisible())
            return u"%1 step %2: recent-1 — expected the project of %3, actual Start screen"_s.arg(tutorial.id).arg(number).arg(before);
        return {};
    }
    start = u"replayed"_s;
    for (int earlier = 1; earlier < number; ++earlier) {
        Driver driver(window, project, u"%1 step %2 (replayed)"_s.arg(tutorial.id).arg(earlier), options.limit);
        if (!tutorial.steps[earlier - 1].script(driver))
            return driver.failure();
    }
    return {};
}

} // namespace

StepResult runStep(const Tutorial &tutorial, int number, const StepOptions &options) {
    StepResult result;
    result.name = stepName(tutorial, number);
    const QDir output(options.output);
    output.mkpath(u"."_s);
    for (const auto *suffix : {".new.png", ".baseline.png", ".diff.png", ".json"}) // what an earlier run left
        QFile::remove(output.filePath(result.name + QLatin1StringView(suffix)));
    QDir(output.filePath(result.name)).removeRecursively();

    Project project;
    Settings settings; // in memory: the member's own settings and recent projects are never read or changed
    StartWindow window(project, settings);
    if (options.beforeStep)
        options.beforeStep(window, project);
    window.resize(picture::width, picture::height);
    window.show();

    // The state checks.
    auto failure = reachStart(tutorial, number, options, window, project, settings, result.start);
    if (failure.isEmpty()) {
        Driver driver(window, project, u"%1 step %2"_s.arg(tutorial.id).arg(number), options.limit);
        if (!tutorial.steps[number - 1].script(driver))
            failure = driver.failure();
    }
    if (options.beforePicture)
        options.beforePicture(window);

    // The picture (R-APP-907 C1), kept in every case.
    const auto now = takeWindowPicture(window);
    const auto setup = pictureSetup(window);
    if (now.isNull() || !now.save(output.filePath(result.name + u".new.png"_s)))
        failure = failure.isEmpty() ? u"no picture of the window could be taken or saved"_s : failure;

    // Only a step that did what it should leaves a result for the next one (R-APP-906 C4).
    if (failure.isEmpty()) {
        const auto name = QJsonDocument::fromJson(project.query(u"project"_s).value_or("{}")).object().value(u"name"_s).toString();
        QDir().mkpath(output.filePath(result.name));
        const auto path = QDir(output.filePath(result.name)).filePath((name.isEmpty() ? result.name : name) + u".hackcad"_s);
        if (!project.save(path))
            failure = u"the result could not be saved for the next step: "_s + project.problem();
    }

    // The comparison (R-APP-907 C2, C3, C5), with the baseline of this system only.
    const QDir baselines(QDir(options.baselines).filePath(operatingSystem()));
    const auto baselinePath = baselines.filePath(result.name + u".png"_s);
    QJsonObject report{{u"step"_s, result.name}, {u"title"_s, tutorial.steps[number - 1].title}, {u"start"_s, result.start},
                       {u"setup"_s, setup}};
    if (!QFile::exists(baselinePath)) {
        result.picture = u"not accepted"_s;
    } else if (const auto accepted = readJson(baselines.filePath(result.name + u".json"_s)).value(u"setup"_s).toObject();
               !accepted.isEmpty() && accepted != setup) {
        // Drawn with other fonts or another 3D device, or by another Qt: the pixels would differ for reasons of no interest.
        result.picture = u"not comparable"_s;
        report[u"baselineSetup"_s] = accepted;
    } else {
        const QImage baseline(baselinePath);
        const auto comparison = compare(now, baseline);
        report[u"differing"_s] = comparison.differing;
        report[u"pixels"_s] = comparison.pixels;
        report[u"densest"_s] = comparison.densest;
        if (comparison.same) {
            result.picture = u"same"_s;
        } else {
            result.picture = u"differs"_s;
            report[u"difference"_s] = comparison.reason;
            baseline.save(output.filePath(result.name + u".baseline.png"_s)); // all three together (R-APP-907 C4)
            if (!comparison.difference.isNull())
                comparison.difference.save(output.filePath(result.name + u".diff.png"_s));
        }
    }
    report[u"picture"_s] = result.picture;
    report[u"checks"_s] = failure.isEmpty() ? u"passed"_s : u"failed"_s;
    if (!failure.isEmpty())
        report[u"failure"_s] = failure;
    writeJson(output.filePath(result.name + u".json"_s), report);

    if (failure.isEmpty() && result.picture == u"differs")
        failure = u"%1: the picture differs from the accepted one: %2; see %1.diff.png"_s.arg(result.name, report[u"difference"_s].toString());
    result.failure = failure;
    result.passed = failure.isEmpty();
    result.report = report;
    return result;
}
