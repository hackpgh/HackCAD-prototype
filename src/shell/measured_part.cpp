#include "measured_part.h"

#include "library_parts.h"
#include "library_rail.h"

#include <QDate>
#include <QJsonDocument>

#include <utility>

using Qt::StringLiterals::operator""_s;

MeasuredPart::MeasuredPart(LibraryRail &rail, Ask ask, QObject *parent) : QObject(parent), m_rail(rail), m_ask(ask) {
    connect(&m_rail, &LibraryRail::spaceChanged, this, [this](const QJsonObject &change, const QString &refusal) {
        if (m_sent.isEmpty() || change[u"file"].toString() != m_sent)
            return;
        m_sent.clear();
        if (refusal.isEmpty())
            emit saved();
        else
            emit refused(refusal);
    });
}

QJsonObject MeasuredPart::ask(QJsonObject described) const {
    described.insert(u"date"_s, QDate::currentDate().toString(Qt::ISODate));
    const char *answer = nullptr;
    if (m_ask(QJsonDocument(described).toJson(QJsonDocument::Compact).constData(), &answer) != HC_OK)
        return {{u"problem"_s, QString::fromUtf8(hc_last_error())}};
    return QJsonDocument::fromJson(answer).object();
}

bool MeasuredPart::isTaken(const QString &id) const {
    const auto &parts = m_rail.parts();
    return parts && !id.isEmpty() && parts->part(id);
}

QString MeasuredPart::freeName(const QString &name) const {
    for (int number = 1;; ++number) {
        const auto tried = number == 1 ? name : name + u' ' + QString::number(number);
        // A plate needs a shape before it has an ID, and a display has none.
        auto described = m_ask == hc_measured_plate ? QJsonObject{{u"shape"_s, u"round"_s}, {u"count"_s, 1}} : QJsonObject{};
        described.insert(u"name"_s, tried);
        if (!isTaken(ask(std::move(described))[u"id"].toString()))
            return tried;
    }
}

void MeasuredPart::save(const QString &file) {
    if (file.isEmpty() || isSaving())
        return;
    m_sent = file;
    m_rail.changeSpace({{u"do"_s, u"save"_s}, {u"file"_s, m_sent}});
}
