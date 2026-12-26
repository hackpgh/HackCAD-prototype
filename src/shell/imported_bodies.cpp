#include "imported_bodies.h"

#include "project.h"
#include "theme.h"
#include "viewport.h"

#include "renderer.h"

#include <QColor>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>
#include <cstddef>
#include <set>
#include <string>
#include <utility>

namespace {

render::Colour colourOf(const QColor &colour) { return {colour.redF(), colour.greenF(), colour.blueF(), colour.alphaF()}; }

ImportedBody bodyOf(const QJsonObject &json) {
    ImportedBody body{.id = json[QLatin1String("id")].toString(),
                      .part = json[QLatin1String("part")].toString(),
                      .file = json[QLatin1String("file")].toString(),
                      .colour = json[QLatin1String("colour")].toString(),
                      .isReference = json[QLatin1String("reference")].toBool(),
                      .isMesh = json[QLatin1String("mesh")].toBool()};
    const auto at = json[QLatin1String("at")].toArray();
    for (std::size_t i = 0; i < body.at.size(); ++i)
        body.at[i] = at.at(static_cast<qsizetype>(i)).toDouble();
    return body;
}

} // namespace

ImportedBodies::ImportedBodies(Project &project, Viewport &viewport, QObject *parent)
    : QObject(parent), m_project(project), m_viewport(viewport) {
    connect(&project, &Project::opened, this, [this] {
        m_hidden.clear();
        read();
    });
    connect(&project, &Project::changed, this, &ImportedBodies::read);
    connect(&project, &Project::bodiesChanged, this, &ImportedBodies::tellView);
    viewport.addLayer(*this, Rank::ImportedBodies);
    read();
}

const ImportedBody *ImportedBodies::find(const QString &id) const {
    const auto found = m_bodies.constFind(id);
    return found == m_bodies.constEnd() ? nullptr : &*found;
}

void ImportedBodies::setHidden(const QString &id, bool hidden) {
    const auto found = m_bodies.find(id);
    if (found == m_bodies.end() || !found->isReference || found->isHidden == hidden)
        return;
    found->isHidden = hidden;
    if (hidden)
        m_hidden.insert(id);
    else
        m_hidden.remove(id);
    tellView();
    emit changed();
}

void ImportedBodies::setChosenReferences(const QSet<QString> &ids) {
    if (ids == m_chosen)
        return;
    m_chosen = ids;
    m_viewport.update();
}

void ImportedBodies::read() {
    const bool none = std::ranges::none_of(m_project.parts(), [](const Project::Part &part) {
        return std::ranges::any_of(part.features, [](const Project::Feature &step) {
            return step.type == QLatin1String("import") || step.type == QLatin1String("library_part");
        });
    });
    if (none && m_bodies.isEmpty())
        return; // as in most projects, at each of their changes
    m_bodies.clear();
    if (const auto view = m_project.query(QStringLiteral("imports")))
        for (const auto &value : QJsonDocument::fromJson(*view).object()[QLatin1String("bodies")].toArray()) {
            auto body = bodyOf(value.toObject());
            body.isHidden = body.isReference && m_hidden.contains(body.id);
            m_bodies.insert(body.id, std::move(body));
        }
    if (const auto view = m_project.query(QStringLiteral("inserted_parts")))
        for (const auto &value : QJsonDocument::fromJson(*view).object()[QLatin1String("parts")].toArray()) {
            const auto one = value.toObject();
            if (one[QLatin1String("as")].toString() != QLatin1String("reference"))
                continue;
            auto body = bodyOf(QJsonObject{{QLatin1String("id"), one[QLatin1String("feature")]},
                                           {QLatin1String("part"), one[QLatin1String("in")]},
                                           {QLatin1String("file"), one[QLatin1String("name")]},
                                           {QLatin1String("reference"), true},
                                           {QLatin1String("at"), one[QLatin1String("at")]}});
            body.isLibraryPart = true;
            body.isHidden = m_hidden.contains(body.id);
            m_bodies.insert(body.id, std::move(body));
        }
    tellView();
    emit changed();
}

/** Tells the view what it does not draw, and which corners attract the pointer. */
void ImportedBodies::tellView() {
    std::set<std::string> hidden, meshes;
    for (const auto &body : std::as_const(m_bodies)) {
        if (body.isHidden)
            hidden.insert(body.id.toStdString());
        else if (body.isMesh)
            meshes.insert(body.id.toStdString());
    }
    m_viewport.setHidden(std::move(hidden));
    m_viewport.setSnapBodies(std::move(meshes));
    m_viewport.update();
}

void ImportedBodies::draw(render::View &view, const ViewColours &colours) {
    for (const auto &body : std::as_const(m_bodies)) {
        if (body.isReference)
            view.colours[body.id.toStdString()] = colourOf(colours.reference);
        else if (const QColor own(body.colour); own.isValid())
            view.colours[body.id.toStdString()] = colourOf(own);
    }
    for (const auto &id : std::as_const(m_chosen))
        view.colours[id.toStdString()] = colourOf(colours.reference);
}
