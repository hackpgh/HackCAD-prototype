#include "cam_paths.h"

#include <algorithm>
#include <cstddef>

using namespace Qt::StringLiterals;

namespace {

render::Lines linesOf(const QJsonValue &read) {
    render::Lines lines;
    for (const auto &one : read.toArray()) {
        const auto numbers = one.toArray();
        auto &line = lines.emplace_back();
        line.reserve(std::size_t(numbers.size()) / 3);
        for (qsizetype i = 0; i + 2 < numbers.size(); i += 3)
            line.push_back({numbers[i].toDouble(), numbers[i + 1].toDouble(), numbers[i + 2].toDouble()});
    }
    return lines;
}

OperationPath pathOf(const QJsonObject &read) {
    OperationPath path{.id = read["id"_L1].toString(), .cuts = linesOf(read["cuts"_L1]), .above = linesOf(read["above"_L1]), .unreached = {}};
    for (const auto &one : read["unreached"_L1].toArray())
        path.unreached << UnreachedPlace{.at = vectorOf(one["at"_L1]), .width = one["width"_L1].toDouble(), .isCorner = one["corner"_L1].toBool()};
    return path;
}

OperationState stateOf(const QString &word) {
    return word == "ready"_L1       ? OperationState::Ready
           : word == "problem"_L1   ? OperationState::Problem
           : word == "needs_bit"_L1 ? OperationState::NeedsBit
           : word == "off"_L1       ? OperationState::Off
                                    : OperationState::NoToolpath;
}

/** What the member reads of a path besides its state. */
void putPath(CamOperation &operation, const QJsonObject &read) {
    operation.state = stateOf(read["state"_L1].toString());
    if (operation.state == OperationState::Problem)
        operation.problem = read["problem"_L1].toString();
    operation.time = read["time"_L1].toString();
    operation.depth = read["depthText"_L1].toString();
    operation.layers = read["layers"_L1].toInt();
    for (const auto &warning : read["warnings"_L1].toArray())
        operation.warnings << warning.toString();
    operation.cannotReach = read["cannotReach"_L1].toString();
    for (const auto &one : read["unreached"_L1].toArray()) {
        auto &width = one["corner"_L1].toBool() ? operation.tightestCorner : operation.narrowestPlace;
        if (const double wide = one["width"_L1].toDouble(); wide > 0.1 && (width == 0 || wide < width)) // no bit gets into a sharp corner
            width = wide;
    }
}

} // namespace

CamPaths::CamPaths(Project &project, QObject *parent)
    : QObject(parent), m_reader(project, u"toolpaths"_s, [this](const QJsonObject &answer) { take(answer); }) {}

// trace: R-CAM-012.C3, C4, C7
void CamPaths::outdate() {
    if (m_job.isEmpty())
        return;
    m_reader.cancel();
    m_job.clear();
    m_isThere = false;
    m_answer = {};
    m_paths.clear();
    emit changed();
}

void CamPaths::read(const QString &job, const QJsonArray &machines) {
    if (job == m_job)
        return;
    outdate();
    if (!job.isEmpty() && m_reader.read({{u"job"_s, job}, {u"machines"_s, machines}}))
        m_job = job; // else the core is rebuilding, and the project says when it is done
}

void CamPaths::take(const QJsonObject &answer) {
    m_isThere = true;
    m_answer = answer["jobs"_L1].toArray().at(0).toObject();
    for (const auto &setup : m_answer["setups"_L1].toArray())
        for (const auto &operation : setup["operations"_L1].toArray())
            m_paths << pathOf(operation.toObject());
    emit changed();
}

// trace: R-CAM-009.C4, R-CAM-012.C6, SCR-CAM-01.E4
void CamPaths::putInto(CamJob &job) const {
    const auto setups = m_isThere && job.id == m_job ? m_answer["setups"_L1].toArray() : QJsonArray();
    const auto find = [](const QJsonArray &all, const QString &id) {
        const auto found = std::ranges::find_if(all, [&id](const QJsonValue &one) { return one["id"_L1].toString() == id; });
        return found == all.end() ? QJsonObject() : (*found).toObject();
    };
    for (auto &setup : job.setups) {
        const auto read = find(setups, setup.id);
        setup.missing = read["missing"_L1].toInt();
        setup.otherSide.clear();
        for (const auto &name : read["otherSide"_L1].toArray())
            setup.otherSide << name.toString();
        const auto operations = read["operations"_L1].toArray();
        for (auto &operation : setup.operations) {
            operation.warnings.clear();
            operation.cannotReach.clear();
            operation.tightestCorner = operation.narrowestPlace = 0;
            if (const auto path = find(operations, operation.id); !path.isEmpty())
                putPath(operation, path);
            else if (hasToolpath(operation.type) && operation.state != OperationState::Off && operation.state != OperationState::NeedsBit)
                operation.state = OperationState::Calculating;
        }
    }
}
