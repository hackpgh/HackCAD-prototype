#include "simulated_job.h"

#include "cam_job.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>

#include <algorithm>
#include <cmath>

using namespace Qt::StringLiterals;

namespace {

SimulatedOperation operationFrom(const QJsonObject &read, const QString &setup, int number) {
    SimulatedOperation operation{.id = read["id"_L1].toString(), .name = read["name"_L1].toString(), .setup = setup, .number = number,
                                 .begin = read["begin"_L1].toDouble(), .end = read["end"_L1].toDouble(), .time = read["time"_L1].toString(), .bit = {}};
    for (const auto &one : read["bit"_L1].toArray())
        operation.bit << SimulatedPiece{.from = one["from"_L1].toDouble(), .radius = one["radius"_L1].toDouble(),
                                        .cuts = one["section"_L1] == "bit"_L1, .isHolder = one["section"_L1] == "holder"_L1};
    return operation;
}

QStringList remarksOf(const QJsonValue &read) {
    QStringList all;
    for (const auto &one : read.toArray())
        if (const auto text = one["text"_L1].toString(); !all.contains(text))
            all << text;
    return all;
}

} // namespace

SimulatedJob SimulatedJob::from(const QByteArray &report) {
    const auto read = QJsonDocument::fromJson(report).object();
    const auto outcome = read["outcome"_L1].toString();
    SimulatedJob job;
    job.isComplete = outcome == "passed"_L1 || outcome == "findings"_L1; // anything else must not count as one
    job.reason = read["reason"_L1].toString();
    if (!job.isComplete)
        return job;
    job.key = read["key"_L1].toString();
    job.length = read["length"_L1].toDouble();
    job.time = read["time"_L1].toString();
    int number = 0;
    for (const auto &one : read["setups"_L1].toArray()) {
        SimulatedSetup setup{.id = one["id"_L1].toString(), .name = one["name"_L1].toString(), .begin = one["begin"_L1].toDouble(),
                             .end = one["end"_L1].toDouble(), .time = one["time"_L1].toString(), .up = vectorOf(one["up"_L1]), .holds = SimulatedBox::listFrom(one["holds"_L1]), .operations = {}};
        for (const auto &operation : one["operations"_L1].toArray())
            setup.operations << operationFrom(operation.toObject(), setup.id, ++number);
        job.setups << setup;
    }
    for (const auto &one : read["findings"_L1].toArray())
        job.findings << SimulatedFinding{.kind = one["kind"_L1].toString(), .setup = one["setup"_L1].toString(), .operation = one["operation"_L1].toString(),
                                         .moment = one["moment"_L1].toDouble(), .at = vectorOf(one["at"_L1]), .around = SimulatedBox::from(one["around"_L1]), .text = one["text"_L1].toString()};
    std::ranges::stable_sort(job.findings, {}, &SimulatedFinding::moment);
    job.notes = remarksOf(read["notes"_L1]);
    job.unknown = remarksOf(read["unknown"_L1]);
    for (const auto &one : read["finished"_L1].toArray())
        job.sizes << FinishedSize{.name = one["name"_L1].toString(), .reached = one["reachedText"_L1].toString(), .asked = one["askedText"_L1].toString(),
                                  .isOff = one["off"_L1].toBool()};
    return job;
}

const SimulatedOperation *SimulatedJob::at(double seconds) const {
    const SimulatedOperation *last = nullptr;
    for (const auto &setup : setups)
        for (const auto &operation : setup.operations) {
            last = &operation;
            if (seconds < operation.end)
                return last;
        }
    return last;
}

const SimulatedOperation *SimulatedJob::operation(const QString &id) const {
    for (const auto &setup : setups)
        for (const auto &operation : setup.operations)
            if (operation.id == id)
                return &operation;
    return nullptr;
}

QString SimulatedJob::placeOf(const SimulatedFinding &finding) const {
    const auto *its = operation(finding.operation);
    const auto setup = std::ranges::find(setups, finding.setup, &SimulatedSetup::id);
    const auto name = setup == setups.end() ? QString() : setup->name;
    return its ? u"%1 %2 · %3"_s.arg(its->number).arg(its->name, name) : name;
}

QString troubleName(const QString &kind) {
    return kind == "gouge"_L1       ? QCoreApplication::translate("Simulation", "Gouge")
           : kind == "uncut"_L1     ? QCoreApplication::translate("Simulation", "Uncut material")
           : kind == "rapid"_L1     ? QCoreApplication::translate("Simulation", "Rapid move through stock")
           : kind == "too_short"_L1 ? QCoreApplication::translate("Simulation", "Bit too short")
           : kind == "clamp"_L1     ? QCoreApplication::translate("Simulation", "Too close to a clamp or pin")
           : kind == "travel"_L1    ? QCoreApplication::translate("Simulation", "Beyond the travel of the machine")
                                    : QCoreApplication::translate("Simulation", "Problem");
}

QString clockText(double seconds) {
    const auto whole = static_cast<qint64>(std::floor(seconds + 1e-6));
    const auto two = [](qint64 number) { return u"%1"_s.arg(number, 2, 10, QChar(u'0')); };
    return whole < 3600 ? u"%1:%2"_s.arg(whole / 60).arg(two(whole % 60)) : u"%1:%2:%3"_s.arg(whole / 3600).arg(two(whole / 60 % 60), two(whole % 60));
}

SimulatedMoment SimulatedMoment::from(const QByteArray &answer) {
    const auto read = QJsonDocument::fromJson(answer).object();
    SimulatedMoment moment{.seconds = read["seconds"_L1].toDouble(), .begin = read["begin"_L1].toDouble(), .end = read["end"_L1].toDouble(),
                           .next = read["next"_L1].toDouble(read["end"_L1].toDouble()), .setup = read["setup"_L1].toString(),
                           .operation = read["operation"_L1].toString(), .tip = vectorOf(read["tip"_L1]), .isChanging = read["changing"_L1].toBool(), .tiles = {}};
    for (const auto &tile : read["tiles"_L1].toArray())
        moment.tiles << static_cast<quint32>(tile.toInt());
    return moment;
}
