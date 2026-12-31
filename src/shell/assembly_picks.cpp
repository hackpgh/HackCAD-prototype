#include "assembly_picks.h"

#include "assembly_work.h"
#include "ghosts.h"
#include "project.h"
#include "render_image.h"
#include "renderer.h"
#include "sketch_command.h"
#include "theme.h"
#include "viewport.h"

#include <QApplication>
#include <QKeyEvent>
#include <QLineF>
#include <QMouseEvent>

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_L1;
using render::Vec3;

/** How large the box of a missing part is drawn, in millimetres: nobody knows its size. */
constexpr double MISSING = 40;
/** The most missing parts that get their name in the view; the tree has them all. */
constexpr int NAMES = 12;
/** How much of a part shows while another sub-assembly is open. */
constexpr float DIMMED = 0.25F;
/** How squarely the view must look on a plane, as the cosine, for a drag to follow it. */
constexpr double SEEN = 0.35;

render::Colour colour(const QColor &c, float alpha = 1) { return {c.redF(), c.greenF(), c.blueF(), alpha}; }
render::Vec2 vec(const QPointF &p) { return {p.x(), p.y()}; }
render::Size sizeOf(const Viewport &view) { return {double(view.width()), double(view.height())}; }

/** The model axis that is nearest to a direction, that way round. */
Vec3 axisOf(const Vec3 &d) {
    const double x = std::abs(d.x), y = std::abs(d.y), z = std::abs(d.z);
    if (x >= y && x >= z)
        return {std::copysign(1.0, d.x), 0, 0};
    return y >= z ? Vec3{0, std::copysign(1.0, d.y), 0} : Vec3{0, 0, std::copysign(1.0, d.z)};
}

/** The edges of the box that stands for a missing part. */
void addBox(render::Lines &lines, const render::Placement &at) {
    const auto corner = [&](int i) { return at.point({i & 1 ? MISSING : 0, i & 2 ? MISSING : 0, i & 4 ? MISSING : 0}); };
    for (int from = 0; from < 8; ++from)
        for (const int step : {1, 2, 4})
            if (!(from & step))
                lines.push_back({corner(from), corner(from | step)});
}

} // namespace

AssemblyPicks::AssemblyPicks(Project &project, AssemblyWork &work, Viewport &view, QObject *parent)
    : QObject(parent), m_project(project), m_work(work), m_view(view) {
    setShown(false);
    connect(&work, &AssemblyWork::choiceChanged, this, [this] { m_nudged.clear(); });
    view.addLayer(*this, Rank::Assembly);
    view.setUnits([&work](const std::string &body) { return AssemblyList::unitIn(assembly_scene::pathOf(body), work.open()); });
    view.keep(*this);
}

AssemblyPicks::~AssemblyPicks() = default;

QString AssemblyPicks::unitAt(const QPointF &at) const {
    const auto hit = m_view.pickAt(at);
    return hit ? AssemblyList::unitIn(assembly_scene::pathOf(hit->item.body), m_work.open()) : QString();
}

/** From where the drag began to what is under the pointer on its plane; nothing when the pointer looks past it. */
std::optional<Vec3> AssemblyPicks::wayTo(const QPointF &at) const {
    const auto ray = m_view.camera().ray(vec(at), sizeOf(m_view));
    const double slope = render::dot(ray.direction, m_drag->normal);
    if (std::abs(slope) < 1e-6)
        return std::nullopt;
    const double along = render::dot(m_drag->from - ray.from, m_drag->normal) / slope;
    return ray.from + ray.direction * along - m_drag->from;
}

/**
 * The normal of the plane that a drag follows. A joined part follows the pointer best on the plane that its joint moves in: the one that
 * holds the line of a slider, or the one that a hinge turns in.
 */
Vec3 AssemblyPicks::planeOf() const {
    const auto back = m_view.camera().back();
    if (const auto *mate = m_work.leading()) {
        const auto axis = m_work.list().placementOf(m_work.place()).turned(mate->axis.turned({0, 0, 1}));
        const double slope = render::dot(back, axis);
        if (mate->type == "slider"_L1 || mate->type == "cylindrical"_L1) {
            const auto across = back - axis * slope;
            const double length = render::length(across);
            return length > 0.1 ? across * (1 / length) : back;
        }
        return mate->type != "ball"_L1 && std::abs(slope) > SEEN ? axis : back;
    }
    // Over the ground, unless one looks along it: then up and down, and to the side that faces the view.
    const double length = std::hypot(back.x, back.y);
    return std::abs(back.z) > SEEN ? Vec3{0, 0, 1} : Vec3{back.x / length, back.y / length, 0};
}

bool AssemblyPicks::press(const QMouseEvent &event, bool twice) {
    if (!isShown() || event.button() != Qt::LeftButton || event.modifiers() != Qt::NoModifier)
        return false;
    if (twice) {
        m_view.goBack(); // a click and then the double-click
        const auto unit = unitAt(event.position());
        if (unit.isEmpty() && !m_work.open().isEmpty())
            m_work.closeGroup();
        else if (!m_work.list().groupAt(unit).isEmpty())
            m_work.openGroup(unit);
        else {
            m_view.goBehind(event.position()); // as it was, for the view
            return false;
        }
        return true;
    }
    const auto hits = m_view.hitsAt(event.position()); // in x-ray also a chosen one behind others
    const auto hit = std::ranges::find_if(hits, [this](const render::Hit &one) {
        return m_work.chosen().contains(AssemblyList::unitIn(assembly_scene::pathOf(one.item.body), m_work.open()));
    });
    if (hit == hits.end())
        return false; // a drag that begins elsewhere turns the view
    m_drag = Drag{.pressed = event.position(), .from = hit->point, .normal = planeOf(), .way = {}, .moves = false};
    return true;
}

bool AssemblyPicks::move(const QMouseEvent &event) {
    if (!m_drag)
        return false;
    if (!m_drag->moves && QLineF(m_drag->pressed, event.position()).length() < QApplication::startDragDistance())
        return true;
    m_drag->moves = true;
    if (const auto way = wayTo(event.position())) {
        m_drag->way = *way;
        m_work.preview(*way, m_drag->from);
    }
    return true;
}

bool AssemblyPicks::release(const QMouseEvent &event) {
    const auto drag = std::exchange(m_drag, std::nullopt);
    if (!drag)
        return false;
    if (drag->moves) {
        if (m_work.moveBy(drag->way, drag->from) && m_work.chosen().size() == 1)
            emit letGo(QString(m_work.chosen().first()), event.position());
    } else
        click(drag->pressed); // on one of several, or to go on behind it
    return true;
}

bool AssemblyPicks::cancel() {
    if (!m_drag)
        return false;
    m_drag.reset();
    m_work.preview({});
    return true;
}

bool AssemblyPicks::click(const QPointF &at) {
    const auto unit = unitAt(at);
    if (QGuiApplication::keyboardModifiers().testFlag(Qt::ShiftModifier)) {
        if (!unit.isEmpty())
            m_work.toggle(unit);
    } else {
        m_work.choose(unit.isEmpty() ? QStringList() : QStringList{unit});
    }
    m_view.goBehind(at);
    return true;
}

bool AssemblyPicks::box(const render::Rectangle &area, bool crosses) {
    QStringList units;
    QSet<QString> seen;
    for (const auto &item : m_view.scene().inside(m_view.camera(), sizeOf(m_view), area, crosses)) {
        const auto unit = AssemblyList::unitIn(assembly_scene::pathOf(item.body), m_work.open());
        if (unit.isEmpty() || seen.contains(unit))
            continue;
        seen << unit;
        units << unit;
    }
    m_work.choose(units);
    return true;
}

bool AssemblyPicks::key(QKeyEvent &event) {
    if (!isShown() || event.type() == QEvent::KeyRelease || m_work.chosen().isEmpty())
        return false;
    const auto modifiers = event.modifiers() & ~Qt::KeypadModifier;
    const int key = event.key();
    const bool removes = (key == Qt::Key_Delete || key == Qt::Key_Backspace) && modifiers == Qt::NoModifier;
    const bool moves = (key == Qt::Key_Left || key == Qt::Key_Right || key == Qt::Key_Up || key == Qt::Key_Down || key == Qt::Key_PageUp ||
                        key == Qt::Key_PageDown) && (modifiers == Qt::NoModifier || modifiers == Qt::ShiftModifier);
    if ((!removes && !moves) || m_drag)
        return false;
    event.accept(); // instead of a shortcut
    if (event.type() != QEvent::KeyPress)
        return true;
    if (moves)
        nudge(key, modifiers == Qt::ShiftModifier);
    else if (!event.isAutoRepeat())
        m_work.remove();
    return true;
}

/** Moves the chosen ones by the display step, on the model axis that is nearest to where the arrow points (SCR-ASM-01 A2). */
void AssemblyPicks::nudge(int key, bool isLarge) {
    const double step = m_project.readLength(m_project.units().precision).value_or(0.1) * (isLarge ? 100 : 1);
    const auto right = axisOf(m_view.camera().right());
    auto up = m_view.camera().up();
    if (right.x != 0) // the two arrows never move along the same axis
        up.x = 0;
    if (right.y != 0)
        up.y = 0;
    auto way = [&]() -> Vec3 {
        switch (key) {
        case Qt::Key_Right: return right;
        case Qt::Key_Left: return right * -1;
        case Qt::Key_Up: return axisOf(up);
        case Qt::Key_Down: return axisOf(up) * -1;
        case Qt::Key_PageUp: return {0, 0, 1};
        default: return {0, 0, -1};
        }
    }();
    if (const auto *mate = m_work.leading(); mate && (mate->type == "slider"_L1 || mate->type == "cylindrical"_L1)) {
        // One step is one step along the line, however it lies.
        const auto line = m_work.list().placementOf(m_work.place()).turned(mate->axis.turned({0, 0, 1}));
        if (const double along = render::dot(line, way); std::abs(along) > 0.1)
            way = line * (along > 0 ? 1 : -1);
    }
    if (m_nudged.isEmpty())
        m_nudged = newId();
    m_work.moveBy(way * step, {}, m_nudged);
}

void AssemblyPicks::draw(render::View &view, const ViewColours &colours) {
    const auto &scene = m_view.scene();
    if (view.hovered) { // an instance lights up as a whole
        const auto path = assembly_scene::pathOf(view.hovered->body);
        if (AssemblyList::unitIn(path, m_work.open()).isEmpty())
            view.hovered.reset();
        else
            view.hovered = render::Item{view.hovered->body, render::Kind::body, 0};
    }
    for (const auto &one : scene.bodies()) {
        const auto found = view.colours.find(assembly_scene::bodyOf(one.first)); // the colour that it came with from a file
        auto shown = found != view.colours.end() ? found->second : colour(colours.face);
        const bool isDimmed = !m_work.open().isEmpty() && AssemblyList::unitIn(assembly_scene::pathOf(one.first), m_work.open()).isEmpty();
        if (isDimmed)
            shown.alpha = DIMMED;
        if (isDimmed || found != view.colours.end())
            view.colours[one.first] = shown;
    }
    drawMissing(view, colours);
}

void AssemblyPicks::drawMissing(render::View &view, const ViewColours &colours) {
    const auto missing = m_work.missing();
    if (missing.isEmpty())
        return m_notes.clear();
    render::Lines plain, chosen;
    for (const auto &path : missing) {
        const bool isChosen = std::ranges::any_of(m_work.chosen(), [&](const QString &one) { return path == one || path.startsWith(one + u'/'); });
        addBox(isChosen ? chosen : plain, m_work.list().placementOf(path));
    }
    for (const auto &[lines, line] : {std::pair{&plain, colours.reference}, std::pair{&chosen, colours.accent}})
        if (auto body = render::dashes(*lines, 3, 2))
            view.layers.push_back({.body = std::move(body), .fill = {}, .line = colour(line), .width = 1.5, .over = true});
    const double ratio = m_view.devicePixelRatio();
    for (const auto &path : missing.first(std::min<qsizetype>(missing.size(), NAMES))) {
        const auto *one = m_work.list().instance(path);
        const auto at = m_work.list().placementOf(path).point({MISSING / 2, MISSING / 2, MISSING});
        const auto seen = m_view.camera().project(at, sizeOf(m_view));
        auto &note = m_notes[path];
        const auto text = tr("%1 %2: missing", "a triangle, then the name of a part").arg(QChar(0x25B2)).arg(one ? one->name : QString());
        if (note.text != text || note.ratio != ratio)
            note = {.text = text, .ratio = ratio, .image = renderImage(valuePicture(text, false, ratio))};
        const auto &image = *note.image;
        view.labels.push_back({{seen.at.x * ratio - image.width / 2.0, seen.at.y * ratio - image.height - 4 * ratio}, note.image});
    }
}
