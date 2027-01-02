#include "motion_studies.h"

#include "mate_keeping.h"
#include "project.h"
#include "sketch_command.h"

#include <QJsonDocument>

#include <algorithm>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr int WAIT = 60; ///< Ms until it is looked again whether the model is at rest.
constexpr int TRIES = 3; ///< So often a run begins again because the model changed in the meantime.

MotionStudy studyIn(const QJsonValue &one) {
    MotionStudy study{.id = one["id"_L1].toString(), .kind = one["kind"_L1].toString(), .name = one["name"_L1].toString(), .mate = one["mate"_L1].toString(),
                      .plots = {}, .collisions = one["collisions"_L1].toBool(), .references = one["references"_L1].toBool(),
                      .rows = one["rows"_L1].toArray(), .key = one["key"_L1].toString()};
    for (const auto &plot : one["plots"_L1].toArray())
        study.plots << MotionWay::of(plot);
    return study;
}

MotionChoice choiceIn(const QJsonValue &one) {
    const auto number = [&one](QLatin1StringView name) { return one[name].isDouble() ? std::optional(one[name].toDouble()) : std::nullopt; };
    return {.way = MotionWay::of(one), .name = one["name"_L1].toString(), .value = one["value"_L1].toDouble(), .lowest = number("lowest"_L1),
            .highest = number("highest"_L1), .unit = MotionUnit::of(one)};
}

/** Whether two runs show the same curves. */
bool isSame(const MotionRun &one, const MotionRun &other) {
    return std::ranges::equal(one.tracks, other.tracks, [](const auto &a, const auto &b) { return a.way == b.way && a.values == b.values; });
}

} // namespace

QString MotionResult::headline() const {
    switch (check) {
    case Check::off:
        return MotionStudies::tr("Not checked: the collision check is off.");
    case Check::running:
        return MotionStudies::tr("Looking for collisions… Not checked yet.");
    case Check::done:
        return collisions.headline;
    case Check::stopped:
        return MotionStudies::tr("Not checked: the check was stopped.");
    case Check::failed:
        break;
    }
    return MotionStudies::tr("Not checked: the check did not come to an end.");
}

MotionStudies::MotionStudies(Project &project, const MateKeeping &keeping, QObject *parent)
    : QObject(parent), m_project(project), m_keeping(keeping),
      m_movement(project, u"motion_study"_s, [this](const QJsonObject &answer) { takeRun(answer); }),
      m_presses(project, u"button_presses"_s, [this](const QJsonObject &answer) { takePresses(answer); }),
      m_collisions(project, u"motion_collisions"_s, [this](const QJsonObject &answer) { takeCollisions(answer); }) {
    m_wait.setSingleShot(true);
    m_wait.setInterval(WAIT);
    connect(&m_wait, &QTimer::timeout, this, &MotionStudies::start);
    connect(&project, &Project::opened, this, &MotionStudies::forgetAll);
    connect(&project, &Project::changed, this, &MotionStudies::refresh);
    connect(&project, &Project::bodiesChanged, this, &MotionStudies::refresh);
    connect(&project, &Project::unitsChanged, this, &MotionStudies::refresh);
    connect(&project, &Project::rebuildMoved, this, &MotionStudies::refresh, Qt::QueuedConnection);
    refresh();
}

void MotionStudies::forgetAll() {
    cancel();
    m_results.clear();
    m_chosen.clear();
    m_problem.clear();
    refresh();
}

const MotionStudy *MotionStudies::chosen() const {
    const auto found = std::ranges::find(m_list, m_chosen, &MotionStudy::id);
    return found == m_list.end() ? nullptr : &*found;
}

const MotionResult *MotionStudies::result() const {
    const auto found = m_results.constFind(m_chosen);
    return found == m_results.cend() ? nullptr : &*found;
}

// trace: R-MOT-008.C4, R-MOT-008.C5
void MotionStudies::refresh() {
    const auto read = m_project.query(u"studies"_s);
    const auto answer = read ? QJsonDocument::fromJson(*read).object() : QJsonObject();
    m_list.clear();
    m_ways.clear();
    m_motors.clear();
    for (const auto &one : answer["studies"_L1].toArray())
        m_list << studyIn(one);
    for (const auto &one : answer["ways"_L1].toArray())
        m_ways << choiceIn(one);
    for (const auto &one : answer["motors"_L1].toArray())
        m_motors << std::pair(one["mate"_L1].toString(), one["name"_L1].toString());
    const auto isGone = [this](const QString &id) { return std::ranges::none_of(m_list, [&id](const auto &study) { return study.id == id; }); };
    m_results.removeIf([&isGone](const auto &one) { return isGone(one.key()); });
    if (isRunning() && isGone(m_running))
        cancel();
    if (isGone(m_chosen))
        m_chosen = m_list.isEmpty() ? QString() : m_list.last().id;
    for (const auto &study : std::as_const(m_list))
        if (const auto result = m_results.find(study.id); result != m_results.end()) {
            result->isOutOfDate = (result->run ? result->run->key : result->presses ? result->presses->key : QString()) != study.key;
            if (result->isOutOfDate && result->check == MotionResult::Check::running) { // it would say nothing about the model as it is now
                m_collisions.cancel();
                result->check = MotionResult::Check::stopped;
            }
        }
    emit listChanged();
    emit resultChanged();
}

void MotionStudies::choose(const QString &id) {
    if (id == m_chosen)
        return;
    cancel();
    m_chosen = id;
    m_problem.clear();
    emit listChanged();
    emit resultChanged();
}

QList<const MotionRun::Track *> MotionStudies::curves(const MotionRun &run) const {
    QList<const MotionRun::Track *> shown;
    if (const auto *study = chosen())
        for (const auto &way : study->plots)
            if (const auto *track = run.track(way))
                shown << track;
    if (shown.isEmpty())
        for (const int plot : run.plots)
            if (plot >= 0 && plot < run.tracks.size())
                shown << &run.tracks[plot];
    return shown;
}

bool MotionStudies::take(const QJsonObject &asked) {
    const auto kind = asked["kind"_L1].toString(), mate = asked["mate"_L1].toString();
    const auto same = std::ranges::find_if(m_list, [&](const auto &study) { return kind != u"custom" && study.kind == kind && study.mate == mate; });
    if (same != m_list.end()) {
        choose(QString(same->id));
        return true;
    }
    QStringList known;
    for (const auto &study : std::as_const(m_list))
        known << study.id;
    cancel();
    if (!m_project.execute(commandText(u"add_study"_s, asked, newId()))) {
        m_problem = m_project.problem();
        emit resultChanged();
        return false;
    }
    refresh();
    for (const auto &study : std::as_const(m_list))
        if (!known.contains(study.id))
            m_chosen = study.id;
    m_problem.clear();
    emit listChanged();
    emit resultChanged();
    return true;
}

bool MotionStudies::edit(QJsonObject change) {
    const auto *study = chosen();
    if (!study)
        return false;
    change.insert(u"study"_s, study->id);
    const bool done = m_project.execute(commandText(u"edit_study"_s, change, newId()));
    m_problem = done ? QString() : m_project.problem();
    emit resultChanged();
    return done;
}

void MotionStudies::remove() {
    if (!chosen())
        return;
    cancel();
    if (!m_project.execute(commandText(u"delete_studies"_s, QJsonObject{{u"studies"_s, QJsonArray{m_chosen}}}, newId()))) {
        m_problem = m_project.problem();
        emit resultChanged();
    }
}

// trace: R-MOT-008.C6
void MotionStudies::run(bool plays) {
    cancel();
    if (!chosen())
        return;
    m_running = m_chosen;
    m_plays = plays;
    m_tries = 0;
    m_problem.clear();
    start();
    emit resultChanged();
}

/** While the project rebuilds or its joints are being set right, it waits: a run of a model that is about to change says nothing. */
void MotionStudies::start() {
    if (!isRunning())
        return;
    const auto *study = chosen();
    const bool isAtRest = !m_project.rebuild().isRunning && !m_project.rebuildWaits() && !m_keeping.isRunning();
    if (!study || !isAtRest || !(study->presses() ? m_presses : m_movement).read({{u"study"_s, m_running}}))
        m_wait.start();
}

bool MotionStudies::isCurrent(const QString &key) const {
    const auto *study = chosen();
    return study && study->key == key;
}

void MotionStudies::again() {
    ++m_tries;
    start();
}

void MotionStudies::fail(const QString &why) {
    m_running.clear();
    m_problem = why;
    emit resultChanged();
}

// trace: R-MOT-008.C6, R-MOT-008.C7
void MotionStudies::takeRun(const QJsonObject &answer) {
    if (!isRunning())
        return;
    if (answer.isEmpty())
        return fail(tr("The motion could not be worked out. Nothing was moved and nothing was checked."));
    auto run = MotionRun::read(answer);
    if (!isCurrent(run.key) && m_tries < TRIES)
        return again();
    const auto id = std::exchange(m_running, {});
    auto &result = m_results[id];
    if (result.run && result.run->hasMoved() && !isSame(*result.run, run)) {
        result.before = std::exchange(result.run, std::nullopt);
        QStringList changed;
        for (auto one = run.parameters.cbegin(); one != run.parameters.cend(); ++one)
            if (const auto was = result.before->parameters.value(one.key()); !was.second.isEmpty() && was.second != one->second)
                changed << u"%1 %2"_s.arg(was.first, was.second);
        changed.sort();
        result.beforeName = changed.isEmpty() ? tr("before the change") : tr("before: %1", "the values that parameters had").arg(changed.join(u", "_s));
    }
    result.isOutOfDate = !isCurrent(run.key);
    result.run = std::move(run);
    result.collisions = {};
    result.check = MotionResult::Check::off;
    const auto *study = chosen();
    if (study && study->collisions)
        startCheck(false);
    emit resultChanged();
    emit moved(m_plays);
}

void MotionStudies::startCheck(bool complete) {
    auto &result = m_results[m_chosen];
    result.check = m_collisions.read({{u"study"_s, m_chosen}, {u"complete"_s, complete}}) ? MotionResult::Check::running : MotionResult::Check::failed;
}

// trace: R-MOT-009.C7
void MotionStudies::checkAll() {
    if (!result() || isRunning())
        return;
    startCheck(true);
    emit resultChanged();
}

// trace: R-MOT-009.C8
void MotionStudies::takeCollisions(const QJsonObject &answer) {
    const auto result = m_results.find(m_chosen);
    if (result == m_results.end() || !result->run)
        return;
    result->collisions = MotionCollisions::read(answer);
    result->check = MotionResult::Check::done;
    if (answer.isEmpty() || result->collisions.key != result->run->key) { // of another model than the movement that is shown
        result->collisions = {};
        result->check = MotionResult::Check::failed;
    }
    emit resultChanged();
    emit checked();
}

// trace: R-MOT-010.C6
void MotionStudies::takePresses(const QJsonObject &answer) {
    if (!isRunning())
        return;
    if (answer.isEmpty())
        return fail(tr("Not checked: whether the buttons reach their switches could not be worked out."));
    const auto presses = ButtonPresses::read(answer);
    if (!isCurrent(presses.key) && m_tries < TRIES)
        return again();
    auto &result = m_results[std::exchange(m_running, {})];
    result.isOutOfDate = !isCurrent(presses.key);
    result.presses = presses;
    emit resultChanged();
}

void MotionStudies::cancel() {
    const bool was = isRunning() || isChecking();
    m_wait.stop();
    m_movement.cancel();
    m_presses.cancel();
    m_collisions.cancel();
    m_running.clear();
    for (auto &result : m_results)
        if (result.check == MotionResult::Check::running)
            result.check = MotionResult::Check::stopped;
    if (was)
        emit resultChanged();
}
