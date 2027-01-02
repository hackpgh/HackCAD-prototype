#include "motion_run.h"

#include "assembly_work.h"
#include "interference_check.h"
#include "operation_panel_parts.h"

#include <QCoreApplication>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <utility>

using namespace Qt::StringLiterals;
using operation_panel::textsIn;

namespace {

/** "Knob: it could not be built", for each one. */
QStringList reasonsIn(const QJsonValue &list) {
    QStringList all;
    for (const auto &one : list.toArray())
        all << u"%1: %2"_s.arg(one["name"_L1].toString(), one["reason"_L1].toString());
    return all;
}

/** Makes a turn of one that was mixed from two that are close to each other: three directions of length 1, at right angles. */
void square(render::Placement &at) {
    auto &t = at.turn;
    auto x = render::normalized({t[0], t[3], t[6]});
    auto y = render::Vec3{t[1], t[4], t[7]};
    y = normalized(y - x * dot(x, y));
    const auto z = cross(x, y);
    t = {x.x, y.x, z.x, x.y, y.y, z.y, x.z, y.z, z.z};
}

MotionCollisions::Found foundIn(const QJsonValue &one, FitPlace place) {
    return {.place = std::move(place), .words = one["words"_L1].toString(), .time = one["time"_L1].toDouble(),
            .stand = AssemblyWork::placedIn({{u"placed"_s, one["stand"_L1]}}), .again = {}};
}

} // namespace

MotionWay MotionWay::of(const QJsonValue &one) { return {one["mate"_L1].toString(), one["freedom"_L1].toString()}; }
QJsonObject MotionWay::json() const { return {{u"mate"_s, mate}, {u"freedom"_s, freedom}}; }

MotionUnit MotionUnit::of(const QJsonValue &one) { return {one["unit"_L1].toString(), one["per"_L1].toDouble(1)}; }

QString MotionUnit::shown(double value) const {
    const int decimals = per > 1 ? 2 : 1;
    const double most = std::pow(10, decimals), rounded = std::round(value / per * most) / most;
    return QString::number(rounded == 0 ? 0 : rounded, 'f', decimals) + text; // never -0.0
}

double MotionRun::Track::at(double place) const {
    if (values.isEmpty())
        return 0;
    const auto first = std::clamp<qsizetype>(qsizetype(place), 0, values.size() - 1), next = std::min(first + 1, values.size() - 1);
    return std::lerp(values[first], values[next], std::clamp(place - double(first), 0.0, 1.0));
}

MotionRun MotionRun::read(const QJsonObject &answer) {
    MotionRun run;
    run.problem = answer["problem"_L1].toString();
    run.key = answer["key"_L1].toString();
    for (const auto &time : answer["times"_L1].toArray())
        run.times << time.toDouble();
    run.moved = textsIn(answer["moved"_L1]);
    run.frames = answer["frames"_L1].toArray();
    for (const auto &one : answer["tracks"_L1].toArray()) {
        Track track{.way = MotionWay::of(one),
                    .name = one["name"_L1].toString(),
                    .range = one["range"_L1].toString(),
                    .lowest = one["lowest"_L1].toDouble(),
                    .highest = one["highest"_L1].toDouble(),
                    .lowestWords = one["lowestWords"_L1].toString(),
                    .highestWords = one["highestWords"_L1].toString(),
                    .unit = MotionUnit::of(one),
                    .values = {}};
        for (const auto &value : one["values"_L1].toArray())
            track.values << value.toDouble();
        run.tracks << track;
    }
    for (const auto &one : answer["plots"_L1].toArray())
        run.plots << one.toInt();
    for (const auto &one : answer["halts"_L1].toArray())
        run.halts << Halt{one["time"_L1].toDouble(), one["words"_L1].toString()};
    run.notes = textsIn(answer["notes"_L1]);
    for (const auto &one : answer["parameters"_L1].toArray())
        run.parameters.insert(one["id"_L1].toString(), {one["name"_L1].toString(), one["value"_L1].toString()});
    return run;
}

double MotionRun::placeOf(double seconds) const {
    if (times.size() < 2 || seconds <= times.first())
        return 0;
    const auto next = std::ranges::lower_bound(times, seconds) - times.begin();
    if (next >= times.size())
        return double(times.size() - 1);
    const double before = times[next - 1], step = times[next] - before;
    return double(next - 1) + (step > 0 ? (seconds - before) / step : 1);
}

QHash<QString, render::Placement> MotionRun::standAt(double place) const {
    QHash<QString, render::Placement> stand;
    if (frames.isEmpty())
        return stand;
    const auto first = std::clamp<qsizetype>(qsizetype(place), 0, frames.size() - 1), next = std::min(first + 1, frames.size() - 1);
    const double share = std::clamp(place - double(first), 0.0, 1.0);
    const auto from = frames[first].toArray(), to = frames[next].toArray();
    for (qsizetype i = 0; i < moved.size() && 12 * (i + 1) <= from.size(); ++i) {
        std::array<double, 12> at;
        for (qsizetype n = 0; n < 12; ++n)
            at[std::size_t(n)] = std::lerp(from[12 * i + n].toDouble(), to[12 * i + n].toDouble(), share);
        auto placed = render::Placement::of(at);
        if (share > 0 && share < 1)
            square(placed);
        stand.insert(moved[i], placed);
    }
    return stand;
}

const MotionRun::Track *MotionRun::track(const MotionWay &way) const {
    const auto found = std::ranges::find(tracks, way, &Track::way);
    return found == tracks.end() ? nullptr : &*found;
}

MotionCollisions MotionCollisions::read(const QJsonObject &answer) {
    MotionCollisions all;
    all.verdict = answer["verdict"_L1].toString();
    all.headline = answer["headline"_L1].toString();
    all.key = answer["key"_L1].toString();
    const auto contacts = answer["contacts"_L1].toArray();
    const auto places = overlapsOf(contacts);
    for (qsizetype i = 0; i < contacts.size(); ++i) {
        auto found = foundIn(contacts[i], places[i]);
        for (const auto &time : contacts[i]["again"_L1].toArray())
            found.again << time.toDouble();
        all.contacts << found;
    }
    for (const auto &one : answer["clearances"_L1].toArray())
        all.clearances << foundIn(one, pairOf(one));
    all.already = overlapsOf(answer["already"_L1]);
    all.unchecked = reasonsIn(answer["unchecked"_L1]);
    all.notes = textsIn(answer["notes"_L1]);
    return all;
}

ButtonPresses ButtonPresses::read(const QJsonObject &answer) {
    ButtonPresses all;
    all.headline = answer["headline"_L1].toString();
    all.key = answer["key"_L1].toString();
    all.good = answer["good"_L1].toBool();
    for (const auto &one : answer["switches"_L1].toArray())
        all.switches << Switch{one["id"_L1].toString(), one["end"_L1].toString(), one["words"_L1].toString()};
    all.unchecked = reasonsIn(answer["unchecked"_L1]);
    return all;
}

QString secondsText(double seconds) { return QCoreApplication::translate("MotionRun", "%1 s", "a number of seconds").arg(seconds, 0, 'f', 2); }
