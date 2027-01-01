#include "post_report.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>

#include <optional>

using namespace Qt::StringLiterals;

namespace {

QStringList textsOf(const QJsonValue &list) {
    QStringList texts;
    for (const auto &one : list.toArray())
        texts << one.toString();
    return texts;
}

PostFile fileFrom(const QJsonObject &read) {
    PostFile file{.name = read["name"_L1].toString(), .setup = read["setup"_L1].toString(), .time = read["time"_L1].toString(), .heading = textsOf(read["heading"_L1]), .bits = {}};
    for (const auto &bit : read["bits"_L1].toArray())
        file.bits << PostBit{.number = bit["number"_L1].toInt(), .name = bit["name"_L1].toString(), .drawer = bit["drawer"_L1].toString(), .out = bit["out"_L1].toString(), .speed = bit["speed"_L1].toDouble()};
    return file;
}

} // namespace

PostReport PostReport::from(const QByteArray &report) {
    const auto read = QJsonDocument::fromJson(report).object();
    PostReport result;
    result.state = read["state"_L1].toString();
    result.isDryRun = read["dryRun"_L1].toBool(true);
    result.isByHand = read["byHand"_L1].toBool();
    result.measures = read["measures"_L1].toBool();
    for (const auto &one : read["reasons"_L1].toArray())
        result.reasons << PostReason{.code = one["code"_L1].toString(), .text = one["text"_L1].toString(), .setup = one["setup"_L1].toString(), .operation = one["operation"_L1].toString(),
                                     .value = one["value"_L1].toString(), .moment = one["moment"_L1].isDouble() ? std::optional(one["moment"_L1].toDouble()) : std::nullopt};
    for (const auto &one : read["files"_L1].toArray())
        result.files << fileFrom(one.toObject());
    for (const auto &one : read["room"_L1].toArray())
        result.room << PostRoom{.setup = one["setup"_L1].toString(), .right = one["right"_L1].toString(), .left = one["left"_L1].toString(), .back = one["back"_L1].toString(),
                                .front = one["front"_L1].toString(), .up = one["up"_L1].toString(), .down = one["down"_L1].toString(), .raised = one["raised"_L1].toString()};
    result.notes = textsOf(read["notes"_L1]);
    result.saved = textsOf(read["saved"_L1]);
    result.existing = textsOf(read["existing"_L1]);
    result.untested = read["untested"_L1].toString();
    result.problem = read["problem"_L1].toString();
    result.key = read["postKey"_L1].toString();
    result.trialKey = read["trialKey"_L1].toString();
    return result;
}

// trace: R-CAM-023.C12
PostFix fixOf(const PostReason &reason) {
    if (reason.code == "job_out_of_date"_L1)
        return PostFix::UpdateBoard;
    if (reason.code == "board_gone"_L1)
        return PostFix::OtherBoard;
    if (reason.code == "no_simulation"_L1 || reason.code == "old_simulation"_L1)
        return PostFix::Simulate;
    if (reason.code == "finding"_L1 && reason.moment)
        return PostFix::Finding;
    if (reason.code.startsWith("machine_"_L1) || reason.code == "template"_L1)
        return PostFix::Machine;
    if (!reason.operation.isEmpty())
        return PostFix::Operation;
    if (reason.code == "grip"_L1 || reason.code == "z_travel"_L1) // what holds the blank is chosen with the job
        return PostFix::Job;
    return reason.code == "pins"_L1 || !reason.setup.isEmpty() ? PostFix::Setup : PostFix::Job;
}

QString fixWords(PostFix fix) {
    switch (fix) {
    case PostFix::Simulate:
        return QCoreApplication::translate("PostReport", "Simulate");
    case PostFix::Finding:
        return QCoreApplication::translate("PostReport", "Go to the move");
    case PostFix::Operation:
        return QCoreApplication::translate("PostReport", "Open the cut");
    case PostFix::Setup:
        return QCoreApplication::translate("PostReport", "Open the setup");
    case PostFix::Machine:
        return QCoreApplication::translate("PostReport", "Choose the machine");
    case PostFix::UpdateBoard:
        return QCoreApplication::translate("PostReport", "Update job");
    case PostFix::OtherBoard:
        return QCoreApplication::translate("PostReport", "Choose another board");
    case PostFix::Job:
        break;
    }
    return QCoreApplication::translate("PostReport", "Open Job setup");
}
