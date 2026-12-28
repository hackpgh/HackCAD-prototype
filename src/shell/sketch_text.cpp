#include "sketch_text.h"

#include "drawing.h"
#include "overlay_ghost.h"
#include "project.h"
#include "sketch_command.h"
#include "sketch_geometry.h"
#include "theme.h"
#include "view_modes.h"

#include <QApplication>
#include <QColor>
#include <QMouseEvent>

#include <cmath>
#include <optional>
#include <utility>
#include <vector>

using namespace Qt::StringLiterals;

namespace {

render::Colour colour(const QColor &c) { return {float(c.redF()), float(c.greenF()), float(c.blueF()), 1}; }

} // namespace

SketchText::SketchText(Project &project, Viewport &viewport, QObject *parent) : SketchToolObject(parent), m_project(project), m_viewport(viewport) {
    viewport.addLayer(*this, Rank::SketchTools);
    connect(&m_blink, &QTimer::timeout, this, [this] {
        m_isMarkSeen = !m_isMarkSeen;
        m_viewport.update();
    });
}

void SketchText::use(const QString &, const SketchSelected &) {
    if (m_isOn)
        return end();
    if (!m_sketch)
        return;
    m_isOn = true;
    m_viewport.modes().set(ViewMode::Select);
    m_viewport.setFocus();
    emit changed();
}

// trace: R-SKT-042.C4
void SketchText::edit(const QString &line) {
    if (!m_sketch || !m_sketch->text(line))
        return;
    const auto from = placeOf(m_sketch->entities, line, u"start"_s), to = placeOf(m_sketch->entities, line, u"end"_s);
    if (!from || !to)
        return;
    const render::Vec2 way{to->x - from->x, to->y - from->y};
    const double length = std::hypot(way.x, way.y);
    m_isOn = true;
    begin({.line = line, .at = *from, .way = length > 0 ? render::Vec2{way.x / length, way.y / length} : render::Vec2{1, 0}, .outlines = {}, .height = length});
}

void SketchText::begin(const Open &text) {
    m_open = text;
    m_isMarkSeen = true;
    if (const int flash = QApplication::cursorFlashTime(); flash > 0) // else the member wants nothing to blink
        m_blink.start(flash / 2);
    m_viewport.update();
    emit changed();
    emit opened();
}

/** Puts the tool down, and changes nothing in the sketch. */
void SketchText::end() {
    m_blink.stop();
    m_isPressed = false;
    m_open.reset();
    if (!std::exchange(m_isOn, false))
        return;
    m_viewport.update();
    emit changed();
}

void SketchText::show(const QJsonArray &outlines, double height) {
    if (!m_open)
        return;
    m_open->outlines = outlines;
    m_open->height = height;
    m_viewport.update();
}

// trace: R-SKT-042.C1, C4
QString SketchText::write(QJsonObject args) {
    if (!m_open || !m_sketch)
        return {};
    const bool isNew = m_open->line.isEmpty();
    args.insert("feature"_L1, m_sketch->id);
    if (isNew)
        args.insert("at"_L1, writePoint(m_open->at));
    else
        args.insert("text"_L1, m_open->line);
    if (!m_project.execute(commandText(isNew ? u"add_sketch_text"_s : u"edit_sketch_text"_s, args, newId())))
        return m_project.problem();
    end();
    m_viewport.setFocus();
    return {};
}

bool SketchText::escape() {
    const bool was = m_isOn;
    end();
    if (was)
        m_viewport.setFocus();
    return was;
}

bool SketchText::enter() {
    const bool was = m_isOn; // else Enter would close the sketch too
    if (m_open)
        emit acceptWanted();
    return was;
}

QString SketchText::hint() const {
    if (!m_open)
        return tr("Click where the text goes");
    return m_open->line.isEmpty() ? tr("Type the text · Click moves it · Enter writes it · Esc cancels")
                                  : tr("Change the text · Enter keeps it · Esc leaves it as it was");
}

void SketchText::setSketch(const std::optional<SketchState> &sketch) {
    const bool isOther = !sketch || !m_sketch || sketch->id != m_sketch->id;
    m_sketch = sketch;
    if (isOther || (!edited().isEmpty() && !text())) // undo may have taken it
        end();
}

bool SketchText::press(const QMouseEvent &event, bool) {
    if (!m_isOn || !m_sketch || !edited().isEmpty() || event.button() != Qt::LeftButton || m_viewport.modes().isOn() ||
        m_viewport.isOnCorner(event.position()))
        return false;
    m_isPressed = true;
    return true;
}

bool SketchText::release(const QMouseEvent &event) {
    if (!std::exchange(m_isPressed, false) || !m_sketch)
        return true;
    const auto at = ghostPlace(m_viewport, *m_sketch, event.position(), m_open ? m_open->at : m_sketch->originAt());
    if (m_open)
        m_open->at = at;
    else
        begin({.line = {}, .at = at, .way = {1, 0}, .outlines = {}, .height = 0});
    m_viewport.update();
    emit placed();
    return true;
}

// trace: R-SKT-042.C1, C2
void SketchText::draw(render::View &view, const ViewColours &colours) {
    if (!m_open || !m_sketch || !isShown())
        return;
    const auto to = [&](double x, double y) { // the text runs along `way`
        const auto &[line, at, way, outlines, height] = *m_open;
        return render::Vec2{at.x + (way.x * x - way.y * y) * height, at.y + (way.y * x + way.x * y) * height};
    };
    render::Drawing lines(m_sketch->place);
    for (const auto &outline : std::as_const(m_open->outlines)) {
        std::vector<render::Vec2> points;
        for (const auto &corner : outline.toArray())
            points.push_back(to(corner[0].toDouble(), corner[1].toDouble()));
        if (points.size() < 2)
            continue;
        points.push_back(points.front());
        lines.line(points);
    }
    if (m_open->outlines.isEmpty() && m_isMarkSeen) // SCR-SKETCH-05.S1
        lines.line({to(0, 0), to(0, 1)});
    if (!lines.empty())
        view.layers.push_back({.body = lines.body(), .fill = {}, .line = colour(colours.sketchFree), .width = 2, .over = true});
}
