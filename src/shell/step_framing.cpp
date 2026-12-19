/**
 * @file
 * Brings a chosen step into view (R-VIEW-017, R-VIEW-018).
 */
#include "step_framing.h"

#include "project.h"
#include "selection.h"
#include "settings.h"
#include "sketch_canvas.h"
#include "step_pictures.h"
#include "viewport.h"

#include <QAction>
#include <QKeySequence>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <vector>

using render::Camera;
using render::Vec2;
using render::Vec3;

namespace {

/** How far the middle of the area may be from that of the view, as a part of its width and height (C4). */
constexpr double NEAR_MIDDLE = 0.15;
/** The room around the area, as a part of the smaller side of the view (C4, C6). */
constexpr double MARGIN = 0.075;

/** The rectangle on the screen that holds some points; nothing when one of them is behind the eye. */
std::optional<render::Rectangle> onScreen(const Camera &camera, const render::Size &size, const std::vector<Vec3> &points) {
    constexpr double FAR = std::numeric_limits<double>::max();
    render::Rectangle rectangle{.from = {FAR, FAR}, .to = {-FAR, -FAR}};
    for (const auto &point : points) {
        const auto seen = camera.project(point, size);
        if (camera.perspective && seen.depth <= 0)
            return std::nullopt;
        rectangle.from = {std::min(rectangle.from.x, seen.at.x), std::min(rectangle.from.y, seen.at.y)};
        rectangle.to = {std::max(rectangle.to.x, seen.at.x), std::max(rectangle.to.y, seen.at.y)};
    }
    return rectangle;
}

Vec2 middleOf(const render::Rectangle &rectangle) { return (rectangle.from + rectangle.to) * 0.5; }

/** The middle of the box around some points. */
Vec3 boxMiddle(const std::vector<Vec3> &points) {
    Vec3 low = points.front(), high = low;
    for (const auto &point : points) {
        low = {std::min(low.x, point.x), std::min(low.y, point.y), std::min(low.z, point.z)};
        high = {std::max(high.x, point.x), std::max(high.y, point.y), std::max(high.z, point.z)};
    }
    return (low + high) * 0.5;
}

/** The eight corners of a box. */
std::vector<Vec3> cornersOf(const render::Bounds &box) {
    std::vector<Vec3> corners;
    for (const double x : {box.low.x, box.high.x})
        for (const double y : {box.low.y, box.high.y})
            for (const double z : {box.low.z, box.high.z})
                corners.push_back({x, y, z});
    return corners;
}

} // namespace

std::optional<Camera> framedCamera(const Camera &camera, const render::Size &size, const std::vector<Vec3> &points, bool evenNearMiddle) {
    if (points.empty() || size.width < 1 || size.height < 1)
        return std::nullopt;
    const double margin = MARGIN * std::min(size.width, size.height);
    const Vec2 middle{size.width / 2, size.height / 2};
    if (const auto seen = evenNearMiddle ? std::nullopt : onScreen(camera, size, points)) { // C4
        const auto at = middleOf(*seen);
        if (std::abs(at.x - middle.x) <= NEAR_MIDDLE * size.width && std::abs(at.y - middle.y) <= NEAR_MIDDLE * size.height &&
            seen->from.x >= margin && seen->from.y >= margin && seen->to.x <= size.width - margin && seen->to.y <= size.height - margin)
            return std::nullopt;
    }
    // C5, C6: in perspective each change moves what is near and far differently, so the camera comes closer to its place in steps
    Camera to = camera;
    const auto like = boxMiddle(points);
    const double roomX = size.width - 2 * margin, roomY = size.height - 2 * margin;
    for (int step = 0; step < 60; ++step) {
        const auto seen = onScreen(to, size, points);
        if (!seen) { // something is behind the eye: back off first
            to.height *= 2;
            continue;
        }
        const auto at = middleOf(*seen);
        const double fill = std::max((seen->to.x - seen->from.x) / roomX, (seen->to.y - seen->from.y) / roomY);
        const double height = std::max(camera.height, to.height * fill);
        const bool placed = length(at - middle) < 0.1, sized = std::abs(height - to.height) <= 1e-5 * to.height;
        if (placed && sized)
            break;
        to.centre = to.unproject(at, like, size) + (to.centre - to.unproject(middle, like, size));
        to.height = height;
    }
    return to;
}

StepFraming::StepFraming(Project &project, Viewport &view, const StepPictures &pictures, Settings &settings, Selection &selection,
                         QObject *parent)
    : QObject(parent), m_project(project), m_view(view), m_pictures(pictures), m_settings(settings), m_selection(selection),
      m_bringAction(new QAction(tr("Bring into view"), &view)) {
    // Right after "Zoom to fit" in the View menu (R-VIEW-018 C1); no button in the view
    m_bringAction->setObjectName(QStringLiteral("SCR-SHELL-06.E14"));
    m_bringAction->setShortcut(QKeySequence(Qt::SHIFT | Qt::Key_F));
    m_bringAction->setToolTip(tr("Bring the chosen steps, else what is selected, else the whole model to the middle of the view"));
    connect(m_bringAction, &QAction::triggered, this, &StepFraming::bringIntoView);
    m_view.addViewAction(m_bringAction);
    m_view.setFramedPoints([this] { // C2
        QString part;
        const auto steps = chosenSteps(part);
        return steps.isEmpty() ? std::vector<Vec3>{} : areaOf(part, steps);
    });
    // Connected after the view, which takes the new bodies first: the move starts before they are first drawn (C8)
    connect(&m_project, &Project::bodiesChanged, this, [this] {
        if (!m_waits)
            return;
        m_waits = false;
        bringNow();
    });
    connect(&m_pictures, &StepPictures::shapesChanged, this, [this] {
        if (m_pending && !m_waits)
            bringNow();
    });
}

void StepFraming::bring(const QString &part, const QStringList &steps, bool afterRebuild) {
    if (const auto place = m_view.place(); place.untouched) // the first choice ends the framing of the whole model (R-VIEW-002 C9)
        m_view.setPlace({.camera = place.camera, .untouched = false});
    if (!m_settings.bringsStepIntoView()) { // R-VIEW-018 C4: the camera stays where it is
        m_pending = m_waits = false;
        return;
    }
    m_part = part;
    m_steps = steps;
    m_pending = true;
    m_asked = false;
    // The core reports the start of a rebuild when it is asked for, so one that is not running any more has ended already
    m_waits = afterRebuild && m_project.rebuild().isRunning;
    if (!m_waits)
        bringNow();
}

void StepFraming::bringIntoView() {
    QString part;
    const auto steps = chosenSteps(part);
    if (steps.isEmpty()) { // what is selected, else the whole model
        m_pending = m_waits = false;
        const render::Size size{.width = double(m_view.width()), .height = double(m_view.height())};
        if (const auto to = framedCamera(m_view.place().camera, size, m_view.pointsToFit(), true))
            m_view.goTo({.camera = *to, .untouched = false});
        return;
    }
    m_part = part;
    m_steps = steps;
    m_pending = m_asked = true;
    m_waits = m_project.rebuild().isRunning; // the steps of a rollback that is still being built
    if (!m_waits)
        bringNow();
}

QStringList StepFraming::chosenSteps(QString &part) const {
    QStringList steps;
    for (const auto &item : m_selection.items()) {
        if (item.kind != render::Kind::body)
            return {};
        const auto id = QString::fromStdString(item.body);
        const auto &parts = m_project.parts();
        const auto in = std::ranges::find_if(parts, [&id](const Project::Part &one) {
            return std::ranges::any_of(one.features, [&id](const auto &feature) { return feature.id == id; });
        });
        if (in == parts.end() || (!steps.isEmpty() && in->id != part))
            return {};
        part = in->id;
        steps << id;
    }
    return steps;
}

void StepFraming::bringNow() {
    if (!m_pending)
        return;
    const bool unread = std::ranges::any_of(m_steps, [this](const QString &step) { return !m_pictures.step(step); });
    if (unread && m_pictures.isReading())
        return; // until the shapes of the part are read
    m_pending = false;
    const render::Size size{.width = double(m_view.width()), .height = double(m_view.height())};
    if (const auto to = framedCamera(m_view.place().camera, size, areaOf(m_part, m_steps), m_asked))
        m_view.goTo({.camera = *to, .untouched = false});
}

std::vector<Vec3> StepFraming::areaOf(const QString &part, const QStringList &steps) const {
    std::vector<Vec3> points;
    for (const auto &step : steps) {
        auto more = stepArea(step);
        if (more.empty()) // C2: a step that shows nothing of its own shows the part
            return partArea(part);
        points.insert(points.end(), more.begin(), more.end());
    }
    return steps.isEmpty() ? partArea(part) : points;
}

std::vector<Vec3> StepFraming::stepArea(const QString &step) const {
    std::vector<Vec3> points;
    const auto *shape = m_pictures.step(step);
    if (!shape || !shape->isBuilt())
        return points;
    if (shape->type == u"sketch") {
        if (const auto sketch = readSketch(m_project, step))
            for (const auto &line : drawSketch(*sketch).lines)
                points.insert(points.end(), line.begin(), line.end());
        return points;
    }
    for (const auto &body : shape->bodies) {
        if (!body.mesh)
            continue;
        for (const int face : body.changed) {
            if (face < 0 || std::size_t(face) >= body.mesh->faces.size())
                continue;
            const auto range = body.mesh->faces[std::size_t(face)];
            for (auto i = range.first; i < range.first + range.count; ++i) {
                const auto &position = body.mesh->vertices[body.mesh->triangles[i]].position;
                points.push_back({.x = position[0], .y = position[1], .z = position[2]});
            }
        }
    }
    return points;
}

std::vector<Vec3> StepFraming::partArea(const QString &part) const {
    const auto found = std::ranges::find(m_project.parts(), part, &Project::Part::id);
    if (found == m_project.parts().end())
        return {};
    std::optional<render::Bounds> box;
    for (const auto &feature : found->features) {
        const auto *body = feature.type == u"sketch" ? nullptr : m_view.scene().find(feature.id.toStdString());
        if (!body || body->vertices.empty())
            continue;
        const auto &[low, high] = body->bounds;
        if (!box)
            box = render::Bounds{.low = low, .high = high};
        box->low = {.x = std::min(box->low.x, low.x), .y = std::min(box->low.y, low.y), .z = std::min(box->low.z, low.z)};
        box->high = {.x = std::max(box->high.x, high.x), .y = std::max(box->high.y, high.y), .z = std::max(box->high.z, high.z)};
    }
    return box ? cornersOf(*box) : std::vector<Vec3>{};
}
