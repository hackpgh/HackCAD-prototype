#include "artwork_mode.h"

#include "drawing.h"
#include "drawing_drop.h"
#include "drawing_fields.h"
#include "edge_pick.h"
#include "extrude_arrow.h"
#include "interface_scale.h"
#include "place_fields.h"
#include "preview_ghost.h"
#include "project.h"
#include "region_pick.h"
#include "selection.h"
#include "sketch_canvas.h"
#include "stock_facts.h"
#include "text_fields.h"
#include "theme.h"
#include "tool_register.h"
#include "view_rings.h"
#include "viewport.h"

#include <QAbstractButton>
#include <QBoxLayout>
#include <QComboBox>
#include <QJsonArray>
#include <QJsonDocument>
#include <QMouseEvent>
#include <QToolButton>

#include <cmath>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

render::Size sizeOfView(const Viewport &view) { return {double(view.width()), double(view.height())}; }

} // namespace

ArtworkMode::ArtworkMode(const ModeHost &host)
    : ModelOperationMode(host), m_panel(new ArtworkPanel(host.project, host.settings, host.properties.parentWidget())), m_showModel(host.showModel) {
    setUp(u"text"_s, *m_panel, host);
    alsoBuild(u"engrave"_s);
    opens(u"artwork"_s, u"text"_s);
    connect(m_panel, &ArtworkPanel::accepted, this, [this] { commit(); });
    connect(m_panel, &ArtworkPanel::cancelled, this, [this] { m_tools.endActive(); });
    connect(m_panel, &ArtworkPanel::edited, this, [this] {
        refuse(m_panel->source() == "drawing"_L1 ? m_panel->drawing().problem() : QString());
        preview();
        allow();
        announce();
        m_viewport.update();
    });
    connect(&m_panel->sketchBox(), &QComboBox::activated, this, [this] { useSketch(m_panel->sketchBox().currentData().toString()); });
    connect(&m_panel->drawing().showButton(), &QAbstractButton::toggled, this, [this] { m_viewport.update(); });
    connect(&ghost(), &PreviewGhost::changed, this, [this] {
        if (!isOn() || !ghost().isCurrent())
            return;
        m_panel->warn(ghost().isFailed() ? QString() : ghost().check());
        m_panel->setAcceptable(!ghost().blocks());
        m_viewport.update();
    });
    m_panel->drawing().setAsk([this, &settings = host.settings] { return askForDrawing(m_project, settings, m_viewport); });
    new DrawingDrop(m_viewport, [this] { return m_tools.active() != "inlay"_L1; }, [this](const QString &path, const QPointF &at) { bringIn(path, at); },
                    this);
    join(host.modes);
}

ArtworkMode::~ArtworkMode() = default;

void ArtworkMode::begin() {
    m_panel->reset(m_tools.active() == "engrave"_L1);
    m_face = {};
    m_shown.reset();
    m_at.reset();
    m_dragged.reset();
    m_panel->nameParts(true);
    m_panel->show();
    readSketches();
    for (const auto &item : m_selection.items())
        if (item.kind == render::Kind::face && m_face.isEmpty()) {
            if (flatNormal(m_viewport.scene(), item)) // on a curved one the place has to be clicked
                pickFace(item, {});
        } else if (item.kind == render::Kind::body && m_panel->sketchBox().findData(QString::fromStdString(item.body)) >= 0) {
            useSketch(QString::fromStdString(item.body));
        }
    if (m_panel->source() == "text"_L1)
        m_panel->enter(); // the words can be typed at once
    show();
}

void ArtworkMode::forget() {
    m_panel->nameParts(false);
    m_panel->drawing().reset();
    m_shown.reset();
    m_dragged.reset();
}

bool ArtworkMode::load(const QJsonObject &step) {
    const auto settings = step["settings"_L1].toObject();
    readSketches();
    QJsonObject report;
    if (settings["source"_L1].toString() == "drawing"_L1) {
        const auto read = m_project.query(u"artwork"_s, QJsonDocument(QJsonObject{{u"feature"_s, step["id"_L1].toString(edited())}}).toJson());
        report = QJsonDocument::fromJson(read.value_or(QByteArray())).object()["report"_L1].toObject();
    }
    m_panel->load(settings, step["formulas"_L1].toObject(), report);
    m_face = settings["face"_L1].toObject();
    if (const auto at = settings["at"_L1].toArray(); !at.isEmpty())
        m_at = readVector(at);
    m_panel->setOnFlat(!m_at);
    show();
    return true;
}

void ArtworkMode::readSketches() {
    QList<std::pair<QString, QString>> sketches;
    for (const auto &part : m_project.parts())
        for (const auto &feature : part.features)
            if (feature.type == "sketch"_L1)
                if (const auto sketch = readSketch(m_project, feature.id); sketch && !sketch->regions.empty())
                    sketches.prepend({feature.id, feature.name});
    m_panel->setSketches(sketches);
}

/** Its closed shapes go on the face that the sketch lies on, unless another one is picked. */
void ArtworkMode::useSketch(const QString &sketch) {
    m_panel->useSketch(sketch);
    if (m_face.isEmpty())
        if (const auto state = readSketch(m_project, sketch); state && !state->lostFace)
            m_face = state->attachment["face"_L1].toObject();
    show();
}

void ArtworkMode::pickFace(const render::Item &face, const render::Vec3 &at) {
    QString why;
    const bool flat = flatNormal(m_viewport.scene(), face).has_value();
    const auto name = faceName(face, &why, false);
    if (!name) {
        refuse(why);
        return;
    }
    refuse({});
    m_face = *name;
    m_shown = face;
    m_at = flat ? std::nullopt : std::optional(at);
    m_panel->setOnFlat(flat);
}

/** A click on a round edge while a scale is made: its centre is zero (SCR-MODEL-14 E6). */
bool ArtworkMode::pickOpening(const QPointF &at) {
    if (m_panel->source() != "scale"_L1)
        return false;
    const auto edge = edge_pick::edgeAt(m_viewport, at);
    if (!edge)
        return false;
    QString why;
    const auto named = edge_pick::ask(
        m_project, u"edge_pick"_s, {{u"body"_s, edge->body}, {u"edge"_s, qint64(edge->number)}, {u"chain"_s, false}}, &why);
    if (!named || named->isEmpty()) {
        refuse(why);
        return true;
    }
    refuse({});
    if (m_face.isEmpty()) // the opening is in the face that is seen beside it
        if (const auto face = faceAt(m_viewport, at); face && flatNormal(m_viewport.scene(), face->item))
            pickFace(face->item, face->point);
    m_panel->setOpening(named->first().name);
    return true;
}

bool ArtworkMode::click(const QPointF &at) {
    if (!isOn())
        return false;
    if (pickOpening(at)) {
        show();
        return true;
    }
    if (const auto face = faceAt(m_viewport, at)) {
        pickFace(face->item, face->point);
        show();
    }
    return true;
}

void ArtworkMode::bringIn(const QString &path, const QPointF &at) {
    if (!isOn()) {
        m_showModel();
        m_selection.clear();
        m_tools.start(u"text"_s);
    }
    if (!isOn())
        return;
    if (const auto face = faceAt(m_viewport, at))
        pickFace(face->item, face->point);
    m_panel->setSource(u"drawing"_s);
    m_panel->drawing().read(path);
    show();
}

void ArtworkMode::show() {
    if (!isOn())
        return;
    present(!m_face.isEmpty(), [this] { m_panel->enter(); });
    allow();
}

/** OK works once there is something to put on a face, and the ghost is not red. */
void ArtworkMode::allow() { m_panel->setAcceptable(command(nullptr) && !ghost().blocks()); }

void ArtworkMode::draw(render::View &view, const ViewColours &colours) {
    if (!isOn())
        return;
    view.selected.clear();
    if (m_shown)
        view.selected.push_back(*m_shown);
    drawGhost(view, colours);
    if (!m_panel->drawing().showsEnds() || m_panel->source() != "drawing"_L1)
        return;
    render::Drawing ends(render::Plane{}); // R-FEAT-027 C4
    for (const auto &outline : ghost().marks()["open"_L1].toArray())
        for (const auto &end : outline.toArray())
            addRing(ends, m_viewport, readVector(end.toArray()), 7);
    addMarks(view, ends, colours.ghostCheck, 3);
}

/** The place on the face under the pointer, in mm from its middle; nothing while the artwork cannot be moved. */
std::optional<render::Vec2> ArtworkMode::onFace(const QPointF &at) const {
    const auto marks = m_dragged ? m_dragged->marks : ghost().marks();
    if (!marks.contains("low"_L1))
        return std::nullopt;
    const auto x = readVector(marks["xAxis"_L1].toArray()), y = readVector(marks["yAxis"_L1].toArray());
    const render::Plane plane{.origin = readVector(marks["origin"_L1].toArray()), .x = x, .normal = render::cross(x, y)};
    const auto met = render::meet(m_viewport.camera().ray({at.x(), at.y()}, sizeOfView(m_viewport)), plane);
    return met ? std::optional(plane.from(*met)) : std::nullopt;
}

bool ArtworkMode::press(const QMouseEvent &event, bool) {
    if (!mayAdd() || event.button() != Qt::LeftButton || event.modifiers() || m_panel->source() == "sketch"_L1)
        return false;
    const auto at = onFace(event.position());
    if (!at)
        return false;
    const auto marks = ghost().marks();
    const auto low = marks["low"_L1].toArray(), high = marks["high"_L1].toArray();
    if (at->x < low[0].toDouble() || at->x > high[0].toDouble() || at->y < low[1].toDouble() || at->y > high[1].toDouble())
        return false;
    if (m_panel->source() == "scale"_L1 && (m_panel->isFence() || edge_pick::edgeAt(m_viewport, event.position())))
        return false; // the click sets zero
    m_dragged = Dragged{.marks = marks, .from = m_panel->place().position(), .grabbed = *at};
    return true;
}

/** The artwork follows the pointer in steps of the zoom, and stops at the middle of the face on its way (SCR-MODEL-14 E5). */
void ArtworkMode::drag(const QPointF &at) {
    const auto to = onFace(at);
    if (!to)
        return;
    const double pixel = m_viewport.camera().pixel(readVector(m_dragged->marks["origin"_L1].toArray()), sizeOfView(m_viewport));
    const double step = ExtrudeArrow::step(pixel, !usesMillimetres(m_project)), reach = pixel * scaled(8);
    const auto snapped = [&](double value) { return std::abs(value) < reach ? 0 : std::round(value / step) * step; };
    const QPointF place(snapped(m_dragged->from.x() + to->x - m_dragged->grabbed.x), snapped(m_dragged->from.y() + to->y - m_dragged->grabbed.y));
    if (place != m_panel->place().position())
        m_panel->place().setPosition(place);
}

bool ArtworkMode::move(const QMouseEvent &event) {
    if (!isOn() || !m_dragged)
        return false;
    drag(event.position());
    return true;
}

bool ArtworkMode::release(const QMouseEvent &event) {
    if (!isOn() || !m_dragged)
        return false;
    drag(event.position());
    m_dragged.reset();
    return true;
}

void ArtworkMode::refuse(const QString &reason) { m_panel->refuse(reason); }

QString ArtworkMode::saying(const QString &name) const { return tr("%1 added").arg(name); }

bool ArtworkMode::readFields() { return m_panel->read(); }

std::optional<ModelOperationMode::Command> ArtworkMode::command(QString *why) const {
    QString missing = m_panel->missing();
    if (missing.isEmpty() && m_face.isEmpty())
        missing = tr("Click the face it goes on");
    if (lacks(missing, why))
        return std::nullopt;
    auto args = m_panel->arguments();
    args.insert("face"_L1, m_face);
    if (m_at)
        args.insert("at"_L1, QJsonArray{m_at->x, m_at->y, m_at->z});
    return Command{.type = u"add_artwork"_s, .args = args};
}

std::optional<QString> ArtworkMode::hint() const {
    if (!isOn())
        return {};
    if (m_panel->isFence())
        return tr("Pick the bit opening to set zero · rules run toward the fence");
    if (m_face.isEmpty())
        return m_panel->source() == "scale"_L1 ? tr("Click the face for the scale, or a round edge to set zero") : tr("Type text, or drop an SVG or DXF file on a face");
    if (!m_panel->missing().isEmpty())
        return m_panel->missing();
    if (m_at || m_panel->source() == "sketch"_L1)
        return tr("Click another face to move it · Enter adds the step · Esc cancels");
    return tr("Drag it to move it · it snaps to the middle of the face · Enter adds the step · Esc cancels");
}

bool ArtworkMode::hintIsNeeded() const { return isOn() && !command(nullptr); }

/** What stands in the way is a message, which stays in full (R-TYPE-014 C4). */
bool ArtworkMode::hintFades() const { return isOn() && (m_face.isEmpty() || m_panel->missing().isEmpty()); }

std::optional<bool> ArtworkMode::hasOwnPick(const QString &what) const {
    return what == "face"_L1 ? std::optional(!m_face.isEmpty()) : std::nullopt;
}
