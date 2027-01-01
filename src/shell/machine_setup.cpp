#include "machine_setup.h"

#include <hackcad/hc_api.h>

#include <QCoreApplication>
#include <QDate>
#include <QJsonDocument>

#include <utility>

using namespace Qt::StringLiterals;

namespace {

/** One step in the core; only a refusal when the core could not take the request. */
QJsonObject step(const QJsonObject &request) {
    const char *answer = nullptr;
    if (hc_set_up_machine(QJsonDocument(request).toJson(QJsonDocument::Compact).constData(), &answer) != HC_OK)
        return {{u"refusal"_s, QString::fromUtf8(hc_last_error())}};
    return QJsonDocument::fromJson(QByteArray(answer)).object();
}

/** Whether a step reads or writes files. */
bool needsFiles(const QString &action) { return action == "keep"_L1 || action == "test"_L1 || action == "report"_L1 || action == "share"_L1; }

} // namespace

MachineSetup::MachineSetup(Places places, QObject *parent)
    : QObject(parent), m_places(std::move(places)),
      m_job([](const QJsonObject &request, const JobToken &) { return step(request); }, [](const QJsonObject &) { return true; },
            [this](const QJsonObject &request, const QJsonObject &answer) {
                take(request, answer);
                next();
            }) {}

// trace: R-CAM-029.C8
MachineSetup::~MachineSetup() {
    if (m_isUnsaved && !m_job.isRunning()) // HackCAD is closed before the dialog was
        step(whole({{u"action"_s, u"keep"_s}}));
}

void MachineSetup::begin() { ask(u"new"_s); }

void MachineSetup::copy(const QJsonObject &machine) { ask(u"copy"_s, {{u"machine"_s, machine}}); }

void MachineSetup::open(const QJsonObject &machine) { ask(u"open"_s, {{u"machine"_s, machine}}); }

void MachineSetup::set(const QString &field, const QString &text) { ask(u"set"_s, {{u"values"_s, QJsonObject{{field, text}}}}); }

void MachineSetup::keep(bool always) {
    m_isUnsaved = m_isUnsaved || always;
    ask(u"keep"_s);
}

void MachineSetup::test(const QString &folder) { ask(u"test"_s, {{u"folder"_s, folder}}); }

void MachineSetup::report(const QJsonObject &seen) { ask(u"report"_s, {{u"report"_s, seen}}); }

void MachineSetup::share(const QString &replaces) { ask(u"share"_s, replaces.isEmpty() ? QJsonObject() : QJsonObject{{u"replaces"_s, replaces}}); }

void MachineSetup::ask(const QString &action, QJsonObject request) {
    request.insert(u"action"_s, action);
    m_waiting << request;
    next();
}

/** The request with the machine as it is now, and with what every step may need. */
QJsonObject MachineSetup::whole(QJsonObject request) const {
    if (!request.contains("machine"_L1) && m_answer.contains("machine"_L1))
        request.insert(u"machine"_s, machine());
    request.insert(u"member"_s, m_places.member);
    request.insert(u"space"_s, m_places.space);
    request.insert(u"who"_s, m_places.who);
    request.insert(u"date"_s, QDate::currentDate().toString(Qt::ISODate));
    request.insert(u"version"_s, QCoreApplication::applicationVersion());
    return request;
}

void MachineSetup::next() {
    while (!m_waiting.isEmpty() && !m_job.isRunning()) {
        const auto request = whole(m_waiting.takeFirst());
        const auto action = request["action"_L1].toString();
        if (action == "keep"_L1 && !m_isUnsaved)
            continue;
        if (needsFiles(action)) {
            m_job.start(request);
            return;
        }
        take(request, step(request));
    }
}

void MachineSetup::take(const QJsonObject &request, const QJsonObject &answer) {
    const auto action = request["action"_L1].toString();
    const bool isRefused = answer.contains("refusal"_L1);
    if (answer.contains("machine"_L1))
        m_answer = answer;
    else // the core did not take the request; the machine is as before
        m_answer.insert(u"refusal"_s, answer["refusal"_L1]);
    if (action == "set"_L1)
        m_isUnsaved = m_isUnsaved || answer["machine"_L1] != request["machine"_L1];
    else if (action == "report"_L1)
        m_isUnsaved = isRefused;
    else if (action == "test"_L1)
        m_isUnsaved = m_isUnsaved && (isRefused || answer.contains("existing"_L1));
    else if (action == "keep"_L1 || action == "share"_L1)
        m_isUnsaved = m_isUnsaved && (isRefused || answer.contains("newer"_L1));
    else
        m_isUnsaved = false;
    emit answered(action);
}
