#include "fit_test.h"

#include "project.h"
#include "sketch_command.h"

#include <algorithm>

using namespace Qt::StringLiterals;

FitTest::FitTest(Project &project, QObject *parent)
    : QObject(parent), m_project(project), m_reader(project, u"test_fit"_s, [this](const QJsonObject &answer) { take(answer); }) {
    m_soon.setSingleShot(true);
    m_soon.setInterval(0);
    connect(&m_soon, &QTimer::timeout, this, &FitTest::read);
    connect(&project, &Project::changed, this, &FitTest::ask);
    connect(&project, &Project::unitsChanged, this, &FitTest::ask);
    connect(&project, &Project::bodiesChanged, this, &FitTest::ask);
    connect(&project, &Project::opened, this, [this] {
        m_waiting.clear();
        ask();
    });
    const auto moved = [this] {
        if (!m_isCurrent && !m_reader.isRunning())
            m_soon.start();
        sendNext();
    };
    connect(&project, &Project::rebuildMoved, this, moved, Qt::QueuedConnection);
}

void FitTest::ask() {
    m_reader.cancel();
    const bool hasJoints = std::ranges::any_of(m_project.parts(), [](const auto &part) {
        return std::ranges::any_of(part.features, [](const auto &feature) { return feature.type == "joint"_L1; });
    });
    m_isCurrent = !hasJoints;
    m_hasFailed = false;
    if (hasJoints) {
        m_soon.start();
    } else {
        m_soon.stop();
        m_places.clear();
        m_joints = 0;
    }
    emit changed();
}

/** While the project rebuilds the core refuses, and its end asks again. */
void FitTest::read() {
    if (!m_isCurrent)
        m_reader.read({});
}

void FitTest::take(const QJsonObject &answer) {
    m_isCurrent = true;
    m_hasFailed = !answer.contains("places"_L1);
    m_places = fitPlaces(answer);
    m_joints = answer["joints"_L1].toInt();
    emit changed();
}

void FitTest::fix(const FitPlace &place) { send(u"fix_fit"_s, {{u"joint"_s, place.joint}}); }

void FitTest::send(const QString &type, const QJsonObject &args) {
    m_waiting.append({type, args});
    sendNext();
}

void FitTest::sendNext() {
    if (m_waiting.isEmpty() || m_project.rebuild().isRunning)
        return;
    const auto [type, args] = m_waiting.takeFirst();
    if (m_project.execute(commandText(type, args, newId())))
        emit done();
    else
        emit refused(m_project.problem());
}
