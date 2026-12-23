#include "print_supports.h"

#include "print_meshes.h"
#include "project.h"
#include "theme.h"
#include "viewport.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <optional>
#include <utility>

using Qt::StringLiterals::operator""_s;

namespace {

/** How far the red surface lies off the faces it marks, in mm, so that it is seen over them. */
constexpr double LIFT = 0.05;

} // namespace

PrintSupports::PrintSupports(Project &project, Viewport &viewport, QObject *parent)
    : QObject(parent), m_project(project), m_viewport(viewport),
      m_job([](const Asked &asked, const JobToken &token) { return Project::readApart(*asked.apart, token.flag()); },
            [this](const Asked &asked) { return m_on && asked.bodies == m_bodies; },
            [this](const Asked &, std::optional<QByteArray> text) { found(text); }, QThread::LowPriority) {
    setShown(false);
    m_viewport.addLayer(*this, Rank::BedCheck);
}

PrintSupports::~PrintSupports() = default;

void PrintSupports::look(const QStringList &bodies) {
    QJsonObject args;
    if (!bodies.isEmpty())
        args.insert(u"bodies"_s, QJsonArray::fromStringList(bodies));
    QString reason;
    auto apart = m_project.queryApart(u"print_supports"_s, QJsonDocument(args).toJson(QJsonDocument::Compact), &reason);
    m_on = true;
    m_bodies = bodies;
    m_line = apart ? tr("Looking for overhangs…") : reason;
    m_tree.clear();
    setShown(true);
    if (apart)
        m_job.start({.bodies = bodies, .apart = std::move(apart)});
    emit changed();
}

void PrintSupports::stop() {
    m_job.cancel();
    m_on = false;
    m_line.clear();
    m_tree.clear();
    m_surfaces.clear();
    setShown(false);
    m_viewport.update();
    emit changed();
}

void PrintSupports::found(const std::optional<QByteArray> &text) {
    const auto json = QJsonDocument::fromJson(text.value_or(QByteArray())).object();
    m_surfaces.clear();
    int areas = 0;
    QStringList trees;
    for (const auto &value : json[u"bodies"].toArray()) {
        const auto body = value.toObject();
        areas += body[u"areas"].toInt();
        if (body[u"tree"].toBool())
            trees << body[u"name"].toString();
        const auto down = body[u"down"].toArray();
        const render::Vec3 lift{down[0].toDouble() * LIFT, down[1].toDouble() * LIFT, down[2].toDouble() * LIFT};
        if (auto surface = print_meshes::surfaceOf(body[u"triangles"].toArray(), body[u"hatch"].toArray(), lift))
            m_surfaces.push_back(std::move(surface));
    }
    if (!text)
        m_line = tr("The overhangs could not be found.");
    else if (areas == 0)
        m_line = tr("Supports: none needed");
    else
        m_line = areas == 1 ? tr("Supports needed: 1 area") : tr("Supports needed: %1 areas").arg(areas); // no plural forms without a translation
    m_tree = trees.isEmpty() ? QString()
                             : tr("Tree supports suit %1: the overhang is high over the bed, and a tree reaches it from one small foot.")
                                   .arg(trees.join(tr(", ")));
    m_viewport.update();
    emit changed();
}

void PrintSupports::draw(render::View &view, const ViewColours &colours) {
    const auto &red = colours.ghostFailed;
    for (const auto &surface : m_surfaces)
        view.layers.push_back({.body = surface,
                               .fill = render::Colour{red.redF(), red.greenF(), red.blueF(), 0.45},
                               .line = render::Colour{red.redF(), red.greenF(), red.blueF(), 1},
                               .width = 1.5,
                               .over = false});
}
