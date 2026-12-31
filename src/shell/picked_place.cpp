#include "picked_place.h"

#include "assembly_work.h"
#include "project.h"
#include "renderer.h"
#include "viewport.h"

#include <QCoreApplication>
#include <QJsonDocument>

#include <optional>

using namespace Qt::StringLiterals;

namespace {

std::optional<render::Hit> hitAt(const Viewport &view, const AssemblyWork &work, const QPointF &at) {
    const auto hit = view.scene().pick(view.camera(), {double(view.width()), double(view.height())}, {at.x(), at.y()});
    if (!hit || AssemblyList::unitIn(assembly_scene::pathOf(hit->item.body), work.open()).isEmpty())
        return {};
    return hit;
}

} // namespace

std::optional<render::Item> PickedPlace::under(const Viewport &view, const AssemblyWork &work, const QPointF &at) {
    const auto hit = hitAt(view, work, at);
    return hit ? std::optional(hit->item) : std::nullopt;
}

std::optional<PickedPlace> PickedPlace::at(const Viewport &view, const AssemblyWork &work, const Project &project, const QPointF &at) {
    const auto hit = hitAt(view, work, at);
    if (!hit)
        return {};
    PickedPlace its;
    its.item = hit->item;
    its.point = hit->point;
    its.path = assembly_scene::pathOf(hit->item.body);
    const auto on = hit->item.kind == render::Kind::vertex ? u"corner"_s : hit->item.kind == render::Kind::edge ? u"edge"_s : u"face"_s;
    const QJsonObject asked{{"body"_L1, QString::fromStdString(assembly_scene::bodyOf(hit->item.body))}, {"on"_L1, on}, {"number"_L1, int(hit->item.number)}};
    QString why;
    const auto answer = project.query(u"mate_pick"_s, QJsonDocument(asked).toJson(QJsonDocument::Compact), &why);
    const auto found = QJsonDocument::fromJson(answer.value_or(QByteArray())).object();
    if (!answer || !found.contains("name"_L1)) {
        its.problem = answer ? found["reason"_L1].toString() : why;
        return its;
    }
    const auto *one = work.list().instance(its.path);
    its.pick = {{"on"_L1, on}, {"name"_L1, found["name"_L1]}, {"place"_L1, work.open().isEmpty() ? its.path : its.path.mid(work.open().size() + 1)}};
    its.words = QCoreApplication::translate("MateMode", "%1 · %2", "a part and what was picked on it").arg(one ? one->name : QString(), found["words"_L1].toString());
    its.sort = found["sort"_L1].toString();
    return its;
}
