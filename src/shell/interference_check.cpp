#include "interference_check.h"

#include "joint_ghost.h"
#include "project.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>

#include <algorithm>
#include <cmath>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

/** One decimal, or as many as a small volume needs to be seen. */
QString volumeNumber(double volume) {
    const int decimals = volume >= 100 ? 0 : volume >= 0.1 ? 1 : 3;
    return QString::number(volume, 'f', decimals);
}

} // namespace

FitPlace pairOf(const QJsonValue &one) {
    FitPlace place;
    place.first = one["first"_L1].toString();
    place.second = one["second"_L1].toString();
    place.firstName = one["firstName"_L1].toString();
    place.secondName = one["secondName"_L1].toString();
    place.at = vectorIn(one["at"_L1]);
    return place;
}

QList<FitPlace> overlapsOf(const QJsonValue &all) {
    QList<FitPlace> places;
    for (const auto &one : all.toArray()) {
        auto place = pairOf(one);
        const double volume = one["volume"_L1].toDouble();
        place.overlaps = true;
        place.size = QCoreApplication::translate("InterferenceCheck", "%1 mm³").arg(volumeNumber(volume));
        place.exact = volumeNumber(volume);
        place.reason = one["why"_L1].toString();
        place.block = boardPiece(vectorIn(one["low"_L1]), vectorIn(one["high"_L1]));
        const auto numbers = one["triangles"_L1].toArray();
        for (qsizetype i = 0; i + 2 < numbers.size(); i += 3)
            place.surface.push_back({numbers[i].toDouble(), numbers[i + 1].toDouble(), numbers[i + 2].toDouble()});
        places << place;
    }
    return places;
}

Interferences interferences(const QJsonObject &answer) {
    Interferences found;
    found.placed = answer["placed"_L1].toBool();
    found.checked = answer["checked"_L1].toInt();
    found.overlaps = overlapsOf(answer["overlaps"_L1]);
    found.meant = overlapsOf(answer["meant"_L1]);
    if (const auto one = answer["nearest"_L1]; one.isObject()) {
        found.nearest = pairOf(one);
        found.nearest->size = one["size"_L1]["text"_L1].toString();
        found.nearest->exact = one["size"_L1]["exact"_L1].toString();
        found.nearest->block = boardPiece(found.nearest->at, found.nearest->at);
    }
    for (const auto &one : answer["unchecked"_L1].toArray())
        found.unchecked << u"%1: %2"_s.arg(one["name"_L1].toString(), one["reason"_L1].toString());
    for (const auto &one : answer["notReached"_L1].toArray())
        found.notReached << one.toString();
    found.key = answer["key"_L1].toString();
    found.stand = {{u"placed"_s, answer["stand"_L1]}};
    return found;
}

QString spokenOverlap(const FitPlace &place) {
    return QCoreApplication::translate("InterferenceCheck", "%1 overlaps %2 by %3 cubic millimetres").arg(place.firstName, place.secondName, place.exact);
}

InterferenceCheck::InterferenceCheck(Project &project, QObject *parent)
    : QObject(parent), m_project(project), m_reader(project, u"interference"_s, [this](const QJsonObject &answer) { take(answer); }) {
    connect(&project, &Project::opened, this, &InterferenceCheck::clear);
    connect(&project, &Project::changed, this, &InterferenceCheck::compare);
    connect(&project, &Project::bodiesChanged, this, &InterferenceCheck::compare);
    connect(&project, &Project::rebuildMoved, this, [this] {
        if (m_isWanted && !m_reader.isRunning())
            read();
    }, Qt::QueuedConnection);
}

void InterferenceCheck::start(const QString &positions, bool references) {
    m_asked = {{u"positions"_s, positions}, {u"references"_s, references}};
    m_isWanted = true;
    m_hasFailed = false;
    read();
    emit changed();
}

void InterferenceCheck::read() {
    m_reader.read(m_asked); // while the project rebuilds the core refuses, and its end asks again
}

void InterferenceCheck::stop() {
    m_reader.cancel();
    if (std::exchange(m_isWanted, false))
        emit changed();
}

void InterferenceCheck::clear() {
    m_reader.cancel();
    m_isWanted = m_hasFailed = m_isOutOfDate = false;
    m_found.reset();
    emit changed();
}

void InterferenceCheck::take(const QJsonObject &answer) {
    m_isWanted = false;
    m_hasFailed = answer.isEmpty();
    if (!m_hasFailed) {
        m_found = interferences(answer);
        m_isOutOfDate = false;
        compare(); // the project may have changed while it ran
    }
    emit changed();
}

/** Asks for no shape, so it may follow every step of a drag (R-HIST-016 C3). */
void InterferenceCheck::compare() {
    if (!m_found)
        return;
    const auto now = QJsonDocument::fromJson(m_project.query(u"interference_key"_s).value_or(QByteArray()));
    const bool isOutOfDate = now["key"_L1].toString() != m_found->key;
    if (std::exchange(m_isOutOfDate, isOutOfDate) != isOutOfDate)
        emit changed();
}
