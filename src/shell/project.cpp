#include "project.h"

#include "hackcad/hc_api.h"

#include <QDebug>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

Project::Project(QObject *parent) : QObject(parent), m_context(hc_create()) { readEvents(); }

Project::~Project() { hc_destroy(m_context); }

bool Project::execute(const QByteArray &command) {
    return finish(hc_execute(m_context, command.constData(), nullptr));
}

void Project::undo() { finish(hc_undo(m_context, nullptr)); }

void Project::redo() { finish(hc_redo(m_context, nullptr)); }

/** Looks at how a call ended, and passes on what it changed. */
bool Project::finish(int status) {
    if (status != HC_OK) {
        qWarning() << "The core refused:" << hc_last_error();
        return false;
    }
    readEvents();
    return true;
}

/** Every event says what can be undone after it, so the last one counts. */
void Project::readEvents() {
    const char *text = nullptr;
    if (hc_poll_events(m_context, &text) != HC_OK) {
        qWarning() << "The core gave no events:" << hc_last_error();
        return;
    }
    const auto events = QJsonDocument::fromJson(text).array();
    if (events.isEmpty())
        return;
    const auto last = events.last().toObject();
    const auto step = [&](const QString &member) -> std::optional<Step> {
        if (!last.contains(member))
            return std::nullopt;
        const auto value = last[member].toObject();
        return Step{value[QStringLiteral("command")].toString(), value[QStringLiteral("name")].toString()};
    };
    m_undo = step(QStringLiteral("undo"));
    m_redo = step(QStringLiteral("redo"));
    emit changed();
}
