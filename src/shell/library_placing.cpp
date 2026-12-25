#include "library_placing.h"

#include "drawing.h"
#include "library_drag.h"
#include "library_insert.h"
#include "library_rail.h"
#include "preview_ghost.h"
#include "project.h"
#include "region_pick.h"
#include "sketch_command.h"
#include "theme.h"
#include "tool_register.h"
#include "viewport.h"
#include "workspace_tabs.h"

#include <QDropEvent>
#include <QJsonArray>
#include <QJsonDocument>
#include <QKeyEvent>
#include <QMimeData>
#include <QToolTip>

#include <cmath>
#include <cstdint>
#include <memory>
#include <optional>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

constexpr print_meshes::Placement UPRIGHT{1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0};

render::Colour colour(const QColor &c, float alpha) { return {c.redF(), c.greenF(), c.blueF(), alpha}; }

/** The shortest turn that takes +Z to a direction, by rows; the core turns the part the same way when it is joined to the face. */
print_meshes::Placement turnedUp(const render::Vec3 &up) {
    if (up.z < -1 + 1e-9)
        return {-1, 0, 0, 0, 1, 0, 0, 0, -1, 0, 0, 0}; // half a turn about Y
    const double k = 1 / (1 + up.z);
    return {1 - up.x * up.x * k, -up.x * up.y * k, up.x, -up.x * up.y * k, 1 - up.y * up.y * k, up.y, -up.x, -up.y, up.z, 0, 0, 0};
}

/** The first seat of a part file, else its first connector, else its origin: what the core puts on the face (R-LIB-005 C6). */
render::Vec3 seatOf(const QString &file) {
    render::Vec3 seat;
    bool found = false;
    for (const auto &value : QJsonDocument::fromJson(file.toUtf8()).object()[QLatin1String("connectors")].toArray()) {
        const auto one = value.toObject();
        const bool isSeat = one[QLatin1String("kind")].toString() == QLatin1String("seat");
        if (found && !isSeat)
            continue;
        const auto at = one[QLatin1String("at")].toArray();
        seat = {at[0].toDouble(), at[1].toDouble(), at[2].toDouble()};
        found = true;
        if (isSeat)
            break;
    }
    return seat;
}

/** Which way a face looks where a point of it is, when the face is flat. */
std::optional<render::Vec3> normalOf(const render::Scene &scene, const render::Item &item) {
    const auto found = scene.bodies().find(item.body);
    if (found == scene.bodies().end() || item.number == 0 || item.number >= found->second->faces.size())
        return {};
    const auto &body = *found->second;
    const auto range = body.faces[item.number];
    std::optional<render::Vec3> first;
    for (std::uint32_t i = range.first; i < range.first + range.count; ++i) {
        const auto &n = body.vertices[body.triangles[i]].normal;
        const auto normal = render::normalized({n[0], n[1], n[2]});
        if (!first)
            first = normal;
        else if (render::dot(*first, normal) < 1 - 1e-5)
            return {};
    }
    return first;
}

} // namespace

LibraryPlacing::LibraryPlacing(const ModeHost &host)
    : m_project(host.project), m_tools(host.tools), m_viewport(host.viewport), m_library(host.library), m_workspaces(host.workspaces),
      m_ghost(new PreviewGhost(host.project, this)), m_at(UPRIGHT),
      m_building([](const Wanted &wanted, const JobToken &) { return wanted.parts->body(wanted.id, wanted.size); },
                 [this](const Wanted &wanted) { return isPlacing() && wanted.id == m_insertion.part && wanted.size == m_insertion.size; },
                 [this](const Wanted &, std::shared_ptr<const render::Body> shape) {
                     m_shape = std::move(shape);
                     m_placed = m_shape ? print_meshes::placedBody(*m_shape, m_at) : nullptr;
                     m_viewport.update();
                 }) {
    setParent(&host.owner);
    m_ghost->showCutsRed();
    m_viewport.setAcceptDrops(true);
    m_viewport.installEventFilter(this);
    m_viewport.addLayer(*this, Rank::LibraryPlacing);
    m_viewport.keep(*this);
    connect(m_ghost, &PreviewGhost::changed, this, [this] {
        m_viewport.update();
        announce(); // what the ghost says is in the hint
    });
    connect(&m_tools, &ToolRegister::activeChanged, this, [this] {
        if (!m_tools.active().isEmpty())
            cancel(); // the tool has the view now
    });
    connect(&m_project, &Project::changed, this, &LibraryPlacing::modelChanged);
    connect(&m_project, &Project::bodiesChanged, this, &LibraryPlacing::modelChanged);
    join(host.modes);
}

LibraryPlacing::~LibraryPlacing() = default;

/** On the Model tab, in a project, while no sketch is open. */
bool LibraryPlacing::canPlace() const {
    return !m_project.isClosed() && m_tools.held().isEmpty() && m_workspaces.workspace() == WorkspaceSwitch::Model && m_library.parts();
}

void LibraryPlacing::begin(const LibraryInsertion &insertion) {
    cancel();
    const auto args = LibraryInsert::arguments(*m_library.parts(), insertion);
    if (args.isEmpty())
        return; // the library no longer has it
    m_tools.endActive();
    m_insertion = insertion;
    m_args = args;
    m_seat = seatOf(args[QLatin1String("file")].toString());
    m_building.start({.parts = m_library.parts(), .id = insertion.part, .size = insertion.size});
    announce();
}

void LibraryPlacing::cancel() {
    if (!isPlacing())
        return;
    m_args = {};
    m_waits = false;
    m_body.clear();
    m_face.clear();
    m_shape.reset();
    m_placed.reset();
    m_building.cancel();
    m_ghost->clear();
    announce();
    m_viewport.update();
}

/** The core's name of a flat face, for a joint; empty when it has none, as a face of a mesh. */
QString LibraryPlacing::faceName(const render::Item &face) {
    const auto [known, isNew] = m_names.try_emplace({face.body, face.number});
    if (isNew) {
        const QJsonObject args{{u"body"_s, QString::fromStdString(face.body)}, {u"face"_s, double(face.number)}};
        const auto text = m_project.query(u"face_name"_s, QJsonDocument(args).toJson(QJsonDocument::Compact));
        const auto answer = QJsonDocument::fromJson(text.value_or(QByteArray())).object();
        const auto name = answer[QLatin1String("face")].toObject();
        if (answer[QLatin1String("flat")].toBool() && !name.isEmpty())
            known->second = name[QLatin1String("path")].toString();
    }
    return known->second;
}

void LibraryPlacing::moveTo(const QPointF &at) {
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    const auto wasOn = std::pair{m_body, m_face};
    m_body.clear();
    m_face.clear();
    if (const auto hit = faceAt(m_viewport, at)) {
        const auto up = normalOf(m_viewport.scene(), hit->item);
        if (const auto name = up ? faceName(hit->item) : QString(); !name.isEmpty()) {
            m_body = QString::fromStdString(hit->item.body);
            m_face = name;
        }
        stand(hit->point, up.value_or(render::Vec3{0, 0, 1}));
    } else { // S1: on the ground, or across the view where the ground is not in sight
        const auto &camera = m_viewport.camera();
        const auto ray = camera.ray({at.x(), at.y()}, size);
        auto point = render::meet(ray, {});
        if (!point || render::dot(*point - ray.from, ray.direction) <= 0)
            point = camera.unproject({at.x(), at.y()}, camera.centre, size);
        stand(*point, {0, 0, 1});
    }
    preview();
    if (wasOn != std::pair{m_body, m_face})
        announce();
}

void LibraryPlacing::stand(const render::Vec3 &point, const render::Vec3 &up) {
    m_at = turnedUp(up);
    const auto seat = print_meshes::placed(m_at, m_seat);
    m_at[9] = point.x - seat.x;
    m_at[10] = point.y - seat.y;
    m_at[11] = point.z - seat.z;
    m_placed = m_shape ? print_meshes::placedBody(*m_shape, m_at) : nullptr;
    m_viewport.update();
}

QJsonObject LibraryPlacing::command() const {
    auto args = m_args;
    QJsonArray at;
    for (const double number : m_at)
        at.append(number);
    args.insert(u"at"_s, at);
    if (isSeated())
        args.insert(u"joint"_s, QJsonObject{{u"body"_s, m_body}, {u"face"_s, m_face}});
    return args;
}

/** Asks for the ghost of the holes (E5); only a Footprint on a face cuts any. */
void LibraryPlacing::preview() {
    if (isSeated() && m_insertion.mode == u"footprint"_s)
        m_ghost->request(u"insert_part"_s, command());
    else if (m_ghost->body() || !m_ghost->isCurrent() || m_ghost->isFailed())
        m_ghost->clear();
}

bool LibraryPlacing::accept() {
    if (!m_waits)
        return false;
    m_isAccepting = true;
    const bool done = m_project.execute(commandText(u"insert_part"_s, command(), newId()));
    m_isAccepting = false;
    if (done) {
        cancel();
        return true;
    }
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    const auto seen = m_viewport.camera().project({m_at[9], m_at[10], m_at[11]}, size).at;
    QToolTip::showText(m_viewport.mapToGlobal(QPoint(int(seen.x), int(seen.y))), m_project.problem(), &m_viewport);
    return false;
}

void LibraryPlacing::escape() {
    if (!isSeated())
        return cancel();
    m_body.clear(); // it stays where it is, as a free part
    m_face.clear();
    preview();
    announce();
}

/** Another model: the names of its faces may be others, and the face that the part stands on may be gone. */
void LibraryPlacing::modelChanged() {
    m_names.clear();
    if (!isPlacing() || m_isAccepting)
        return;
    if (m_project.isClosed())
        return cancel();
    if (!isSeated())
        return;
    if (!m_viewport.bodies().bodies().contains(m_body.toStdString())) {
        m_body.clear();
        m_face.clear();
        announce();
    }
    preview();
}

std::optional<QString> LibraryPlacing::hint() const {
    if (!isPlacing())
        return {};
    const auto *part = m_library.parts() ? m_library.parts()->part(m_insertion.part) : nullptr;
    const auto name = part ? part->name : m_insertion.part;
    QString said;
    if (isSeated() && m_ghost->isCurrent())
        said = m_ghost->isFailed() ? m_ghost->reason() : m_ghost->check(); // S3
    const auto keys = !m_waits     ? tr("Drop %1 on a face, or beside the model").arg(name)
                      : isSeated() ? tr("Enter adds %1 here · click to move it · Esc takes it off the face").arg(name)
                                   : tr("Enter adds %1 here, free · click to move it · Esc removes it").arg(name);
    return said.isEmpty() ? keys : said + u" · "_s + keys;
}

void LibraryPlacing::draw(render::View &view, const ViewColours &colours) {
    if (!isPlacing())
        return;
    if (m_placed) {
        const auto &tint = m_insertion.mode == u"reference"_s ? colours.reference : colours.ghost;
        view.layers.push_back({.body = m_placed, .fill = colour(tint, 0.3F), .line = colour(tint, 1), .width = 1, .over = false});
    }
    m_ghost->draw(view, colours);
}

bool LibraryPlacing::click(const QPointF &at) {
    if (!m_waits)
        return false;
    moveTo(at);
    return true;
}

bool LibraryPlacing::key(QKeyEvent &event) {
    if (!m_waits || (event.key() != Qt::Key_Return && event.key() != Qt::Key_Enter) || event.modifiers() & ~Qt::KeypadModifier)
        return false;
    if (event.type() == QEvent::ShortcutOverride)
        event.accept();
    else if (event.type() == QEvent::KeyPress && !event.isAutoRepeat())
        accept();
    return true;
}

bool LibraryPlacing::eventFilter(QObject *watched, QEvent *event) {
    const auto type = event->type();
    if (watched != &m_viewport)
        return QObject::eventFilter(watched, event);
    if (type == QEvent::DragLeave) {
        if (isPlacing() && !m_waits)
            cancel();
        return false;
    }
    if (type != QEvent::DragEnter && type != QEvent::DragMove && type != QEvent::Drop)
        return QObject::eventFilter(watched, event);
    auto &drop = *static_cast<QDropEvent *>(event); // the base of all three
    const auto insertion = LibraryDrag::insertionIn(*drop.mimeData());
    if (insertion.part.isEmpty())
        return QObject::eventFilter(watched, event); // a file or a sketch
    if (!canPlace() || !(drop.possibleActions() & Qt::CopyAction)) {
        drop.ignore();
        return true;
    }
    if (type == QEvent::DragEnter || !isPlacing())
        begin(insertion);
    if (!isPlacing()) {
        drop.ignore();
        return true;
    }
    drop.setDropAction(Qt::CopyAction);
    drop.accept();
    moveTo(drop.position());
    if (type == QEvent::Drop) {
        m_waits = true;
        m_viewport.window()->activateWindow();
        m_viewport.setFocus(); // for Enter and Esc
        announce();
    }
    return true;
}
