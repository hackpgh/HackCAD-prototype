#include "cam_job.h"

#include "bit_words.h"

#include <QJsonArray>

#include <QCoreApplication>

#include <algorithm>
#include <optional>

using namespace Qt::StringLiterals;

namespace {

struct JobWords {
    Q_DECLARE_TR_FUNCTIONS(JobWords)
};

CamOperation readOperation(const QJsonObject &read) {
    CamOperation operation{.id = read["id"_L1].toString(), .name = read["name"_L1].toString(), .type = read["type"_L1].toString(),
                           .problem = read["problem"_L1].toString(), .tool = read["tool"_L1].toString(), .toolName = read["toolName"_L1].toString(),
                           .toolNumber = read["toolNumber"_L1].toInt(), .need = read["need"_L1].toObject(), .settings = read["settings"_L1].toObject(), .geometry = read["geometry"_L1].toArray(),
                           .warnings = {}, .time = {}, .depth = {}, .cannotReach = {}};
    const auto state = read["state"_L1].toString();
    operation.state = !read["on"_L1].toBool(true) ? OperationState::Off
                      : state == "problem"_L1     ? OperationState::Problem
                      : state == "needs_bit"_L1   ? OperationState::NeedsBit
                                                  : OperationState::NoToolpath;
    return operation;
}

} // namespace

render::Vec3 vectorOf(const QJsonValue &read) { return {read["x"_L1].toDouble(), read["y"_L1].toDouble(), read["z"_L1].toDouble()}; }

bool hasToolpath(const QString &type) {
    const auto *kind = cutKind(type);
    return kind && !kind->pick.isEmpty();
}

const CamOperation *operationOf(const CamJob &job, const QString &id) {
    for (const auto &setup : job.setups)
        if (const auto found = std::ranges::find(setup.operations, id, &CamOperation::id); found != setup.operations.end())
            return &*found;
    return nullptr;
}

const CamSetup *setupOf(const CamJob &job, const QString &id) {
    const auto found = std::ranges::find(job.setups, id, &CamSetup::id);
    return found == job.setups.end() ? nullptr : &*found;
}

QString pathLine(const CamOperation &operation) {
    if (operation.state != OperationState::Ready)
        return {};
    const auto line = JobWords::tr("%1 deep from the top of the blank, in %n layer(s).", nullptr, operation.layers).arg(operation.depth);
    return operation.time.isEmpty() ? line : JobWords::tr("%1 About %2 of cutting.").arg(line, operation.time);
}

std::optional<BlankPlace> BlankPlace::from(const QJsonObject &box, const QJsonObject &frame) {
    if (box.isEmpty() || frame.isEmpty())
        return {};
    return BlankPlace{.low = vectorOf(box["low"_L1]), .high = vectorOf(box["high"_L1]), .origin = vectorOf(frame["origin"_L1]),
                      .x = vectorOf(frame["x"_L1]), .y = vectorOf(frame["y"_L1]), .z = vectorOf(frame["z"_L1])};
}

std::optional<CamGrip> CamGrip::from(const QJsonObject &read) {
    if (read.isEmpty())
        return {};
    CamGrip grip{.isEnough = read["state"_L1].toString() == "enough"_L1, .isConfirmed = read["confirmed"_L1].toBool(), .text = read["text"_L1].toString(),
                 .key = read["key"_L1].toString(), .reasons = {}, .holds = SimulatedBox::listFrom(read["holds"_L1])};
    for (const auto &reason : read["reasons"_L1].toArray())
        grip.reasons << reason.toString();
    return grip;
}

JobBoard JobBoard::from(const QJsonObject &read) {
    const auto state = read["state"_L1].toString();
    JobBoard board{.state = state == "current"_L1 ? State::Current : state == "out_of_date"_L1 ? State::OutOfDate : state == "gone"_L1 ? State::Gone : State::None,
                   .text = read["text"_L1].toString(), .layout = read["layout"_L1].toString(), .changes = {}, .others = {}};
    for (const auto &one : read["changes"_L1].toArray())
        board.changes << one.toString();
    for (const auto &one : read["others"_L1].toArray())
        board.others.append({one["id"_L1].toString(), one["name"_L1].toString()});
    return board;
}

CamJob CamJob::from(const QJsonObject &read) {
    CamJob job;
    job.id = read["id"_L1].toString();
    job.name = read["name"_L1].toString();
    job.body = read["body"_L1].toString();
    job.bodyName = read["bodyName"_L1].toString();
    job.board = JobBoard::from(read["board"_L1].toObject());
    job.line = read["line"_L1].toString();
    job.size = read["size"_L1].toString();
    job.problem = read["problem"_L1].toString();
    const auto machine = read["machine"_L1].toObject();
    job.machine = machine["id"_L1].toString();
    job.machineName = machine["name"_L1].toString();
    job.isFound = machine["found"_L1].toBool();
    job.isTooLarge = read["fit"_L1].toString() == "large"_L1;
    job.blank = read["blank"_L1].toObject();
    job.zero = read["zero"_L1].toObject();
    job.material = read["material"_L1].toObject();
    for (const auto &tool : read["tools"_L1].toArray())
        job.tools << CamTool{.number = tool["number"_L1].toInt(), .id = tool["id"_L1].toString(), .name = tool["name"_L1].toString(),
                             .kind = tool["kind"_L1].toString(), .drawer = tool["drawer"_L1].toString()};
    job.gap = read["gap"_L1].toString();
    job.key = read["key"_L1].toString();
    job.postKey = read["postKey"_L1].toString();
    job.isPostOld = read["posted"_L1].toString() == "out_of_date"_L1;
    const auto refusals = read["refusals"_L1].toObject();
    job.noSimulation = refusals["simulate"_L1].toString();
    job.noPost = refusals["post"_L1].toString();
    const auto box = read["box"_L1].toObject();
    for (const auto &one : read["setups"_L1].toArray()) {
        CamSetup setup{.id = one["id"_L1].toString(), .name = one["name"_L1].toString(), .isBottom = one["side"_L1].toString() == "bottom"_L1,
                       .flip = one["flip"_L1].toString(), .turn = one["turn"_L1].toObject(), .operations = {}, .place = BlankPlace::from(one["box"_L1].toObject(box), one["frame"_L1].toObject()), .notes = {}, .otherSide = {}};
        for (const auto &note : one["notes"_L1].toArray())
            setup.notes << note.toString();
        setup.heightZero = one["heightZero"_L1].toString();
        setup.workholding = one["workholding"_L1].toObject();
        setup.grip = CamGrip::from(one["grip"_L1].toObject());
        for (const auto &operation : one["operations"_L1].toArray())
            setup.operations << readOperation(operation.toObject());
        job.setups << setup;
    }
    return job;
}
