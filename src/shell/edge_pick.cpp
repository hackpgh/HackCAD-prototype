#include "edge_pick.h"

#include "interface_scale.h"
#include "project.h"
#include "viewport.h"

#include <QJsonArray>
#include <QJsonDocument>

#include <cstdint>
#include <functional>
#include <optional>

namespace edge_pick {

using Qt::StringLiterals::operator""_s;

std::optional<Hit> edgeAt(const Viewport &viewport, const QPointF &at) {
    const render::Size size{double(viewport.width()), double(viewport.height())};
    const auto hit = viewport.scene().pick(viewport.camera(), size, {at.x(), at.y()}, scaled(render::Scene::REACH));
    if (!hit || hit->item.kind != render::Kind::edge)
        return std::nullopt;
    return Hit{.body = QString::fromStdString(hit->item.body), .number = hit->item.number};
}

bool takeClick(const Viewport &viewport, const QPointF &at, const std::function<void(const Hit &)> &then) {
    if (const auto hit = edgeAt(viewport, at))
        then(*hit);
    return true;
}

std::optional<QList<PickedEdge>> ask(Project &project, const QString &view, const QJsonObject &args, QString *problem) {
    QString why;
    const auto text = project.query(view, QJsonDocument(args).toJson(), &why);
    const auto answer = QJsonDocument::fromJson(text.value_or(QByteArray())).object();
    if (!text || answer.contains(u"problem"_s)) {
        *problem = text ? answer[u"problem"_s].toString() : why;
        return std::nullopt;
    }
    const auto names = answer[u"edges"_s].toArray();
    const auto numbers = answer[u"numbers"_s].toArray();
    QList<PickedEdge> edges;
    for (qsizetype i = 0; i < names.size() && i < numbers.size(); ++i)
        edges.append({.name = names[i].toObject(), .number = std::uint32_t(numbers[i].toInt())});
    return edges;
}

} // namespace edge_pick
