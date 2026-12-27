#include "turned_parts.h"

#include "project.h"

#include <QJsonDocument>
#include <QString>

using Qt::StringLiterals::operator""_s;

namespace {

/** What a step that turns a part is. */
constexpr auto TYPE = QLatin1StringView("turning");

QJsonObject ask(const Project &project, const QString &view, const QJsonObject &args) {
    return QJsonDocument::fromJson(project.query(view, QJsonDocument(args).toJson(QJsonDocument::Compact)).value_or(QByteArray())).object();
}

} // namespace

bool turned_parts::any(const Project &project) {
    for (const auto &part : project.parts())
        for (const auto &feature : part.features)
            if (feature.type == TYPE)
                return true;
    return false;
}

QStringList turned_parts::bodies(const Project &project) {
    QStringList found;
    for (const auto &part : project.parts())
        for (const auto &feature : part.features)
            if (feature.type == TYPE)
                if (const auto body = read(project, sketchOf(project, feature.id))[u"body"].toString(); !body.isEmpty())
                    found << body;
    return found;
}

QString turned_parts::sketchOf(const Project &project, const QString &step) {
    return ask(project, u"step_settings"_s, {{u"feature"_s, step}})[u"settings"][u"sketch"].toString();
}

QJsonObject turned_parts::read(const Project &project, const QString &sketch, QJsonObject more) {
    more.insert(u"feature"_s, sketch);
    return ask(project, u"turning"_s, more);
}
