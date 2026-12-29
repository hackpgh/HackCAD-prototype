#include "machined_mode.h"

#include "finish_choice.h"
#include "interface_scale.h"
#include "machined_panel.h"
#include "project.h"
#include "region_pick.h"
#include "renderer.h"
#include "selection.h"
#include "settings.h"
#include "sketch_command.h"
#include "sketch_part.h"
#include "tool_register.h"
#include "viewport.h"
#include "workspace_tabs.h"

#include <QAction>
#include <QBoxLayout>
#include <QJsonArray>
#include <QJsonObject>
#include <QKeyEvent>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace {

using namespace Qt::StringLiterals;

constexpr render::Colour TINT{0.69F, 0.89F, 0.72F, 1}; // pale green, as design/screens/SCR-MACH-04 has it
constexpr std::uint32_t LOOKS = 256;                   // at so many triangles of a face at most, to find a place for its finish

render::Vec3 point(const float (&at)[3]) { return {at[0], at[1], at[2]}; }

} // namespace

MachinedMode::MachinedMode(const ModeHost &host)
    : m_host(host), m_viewport(host.viewport), m_sketch(host.modes.find<SketchPart>()), m_panel(new MachinedPanel),
      m_show(new QAction(tr("Show machined faces"), this)),
      m_reader(host.project, u"machined_faces"_s, [this](const QJsonObject &answer) { take(answer); }) {
    setParent(&host.owner);
    host.properties.insertWidget(host.properties.count() - 1, m_panel, 1);
    m_panel->hide();
    host.tools.build(u"mark_machined"_s, [this] { start(); }, [this] { end(); }, this);

    m_show->setObjectName(u"showMachinedFaces"_s);
    m_show->setCheckable(true);
    m_show->setChecked(host.settings.showsMachinedFaces());
    m_show->setToolTip(tr("The green tint and the finish on the faces that are marked as machined"));
    connect(m_show, &QAction::triggered, &host.settings, &Settings::setShowsMachinedFaces);
    connect(&host.settings, &Settings::machinedFacesChanged, this, [this] {
        m_show->setChecked(m_host.settings.showsMachinedFaces());
        m_viewport.update();
    });

    m_viewport.addLayer(*this, Rank::MachinedFaces);
    m_viewport.keep(*this);
    host.onNarrowChanged([this] { m_opened = m_isOn && m_host.openProperties(true); });
    connect(m_panel, &MachinedPanel::accepted, this, &MachinedMode::commit);
    connect(m_panel, &MachinedPanel::cancelled, this, &MachinedMode::endTool);
    connect(m_panel, &MachinedPanel::edited, this, &MachinedMode::show);
    connect(m_panel, &MachinedPanel::rowPicked, this, &MachinedMode::pickRow);
    connect(m_panel, &MachinedPanel::removeWanted, this, &MachinedMode::remove);
    connect(m_panel, &MachinedPanel::rowShown, this, [this](int row) {
        m_row = row < 0 ? std::nullopt : std::optional(row);
        m_viewport.update();
    });
    connect(&host.project, &Project::changed, this, &MachinedMode::read);
    connect(&host.project, &Project::bodiesChanged, this, &MachinedMode::read);
    connect(&host.project, &Project::rebuildMoved, this, [this] {
        if (m_isStale && !m_host.project.rebuild().isRunning)
            read(); // a rebuild that was stopped changes no body
    });
    connect(&host.workspaces, &WorkspaceSwitch::shown, this, [this] { m_viewport.update(); });
    join(host.modes);
}

void MachinedMode::start() {
    if (m_host.workspaces.workspace() != WorkspaceSwitch::Model) { // elsewhere a click is for the blank, the zero or a placed part
        m_host.workspaces.go(WorkspaceSwitch::Model);              // which ends the tool
        return m_host.tools.start(u"mark_machined"_s);
    }
    m_isOn = true;
    m_picked.clear();
    for (const auto &item : m_host.selection.items())
        if (item.kind == render::Kind::face)
            m_picked << Picked{QString::fromStdString(item.body), item.number};
    m_host.selection.clear(); // from here on the tool shows what is picked
    m_panel->refuse({});
    m_panel->show();
    m_panel->nameParts(true);
    m_opened = m_host.openProperties(true);
    read();
    show();
}

void MachinedMode::end() {
    m_isOn = false;
    m_picked.clear();
    m_row.reset();
    m_panel->hide();
    m_panel->nameParts(false);
    if (std::exchange(m_opened, false))
        m_host.openProperties(false);
    m_viewport.update();
    announce();
}

void MachinedMode::endTool() {
    if (m_isOn)
        m_host.tools.endActive();
}

void MachinedMode::commit() {
    if (!m_isOn || m_picked.isEmpty())
        return;
    QJsonArray faces;
    for (const auto &one : m_picked)
        faces << QJsonObject{{u"body"_s, one.body}, {u"face"_s, qint64(one.face)}};
    if (!m_host.project.execute(commandText(u"mark_machined"_s, {{u"faces"_s, faces}, {u"finish"_s, m_panel->finish().finish()}}, newId())))
        return m_panel->refuse(m_host.project.problem());
    endTool();
}

/** Asks for the marks; while the project rebuilds the last ones stay, and it is asked again when the bodies are there. */
void MachinedMode::read() {
    if (m_host.project.rebuild().isRunning || m_host.project.rebuildWaits()) { // a drag changes the sketch many times a second (R-HIST-016 C3)
        m_isStale = true;
        return; // again when it has ended, with bodiesChanged()
    }
    QJsonArray picked;
    for (const auto &one : m_picked)
        picked << QJsonObject{{u"body"_s, one.body}, {u"face"_s, qint64(one.face)}};
    m_isStale = !m_reader.read(picked.isEmpty() ? QJsonObject() : QJsonObject{{u"picked"_s, picked}});
}

void MachinedMode::take(const QJsonObject &answer) {
    m_marked.clear();
    for (const auto &value : answer["faces"_L1].toArray()) {
        const auto face = value.toObject();
        if (face["finish"_L1].toDouble() <= 0)
            continue; // only a datum
        MachinedFace one{.id = face["id"_L1].toString(), .name = face["name"_L1].toString(), .finish = face["finish"_L1].toDouble(),
                         .note = face["note"_L1].toString(), .body = face["body"_L1].toString(), .faces = {}};
        for (const auto &number : face["faces"_L1].toArray())
            one.faces << std::uint32_t(number.toInt());
        m_marked << one;
    }
    for (const auto &value : answer["picked"_L1].toArray()) {
        const auto face = value.toObject();
        for (auto &one : m_picked)
            if (one.body == face["body"_L1].toString() && one.face == std::uint32_t(face["face"_L1].toInt()))
                one.name = face["name"_L1].toString();
    }
    show();
}

bool MachinedMode::isPicked(const QString &body, const QList<std::uint32_t> &faces) const {
    return std::any_of(m_picked.begin(), m_picked.end(), [&](const Picked &one) { return one.body == body && faces.contains(one.face); });
}

/** The marked faces and then the picked ones that have no mark; a picked one shows the finish that OK gives it. */
void MachinedMode::show() {
    QList<MachinedFace> rows;
    const double finish = m_panel->finish().finish();
    for (auto one : m_marked) {
        one.isPicked = isPicked(one.body, one.faces);
        if (one.isPicked)
            one.finish = finish;
        rows << one;
    }
    for (const auto &one : m_picked) {
        const bool isMarked = std::any_of(m_marked.begin(), m_marked.end(), [&](const MachinedFace &marked) { return marked.body == one.body && marked.faces.contains(one.face); });
        if (!isMarked)
            rows << MachinedFace{.id = {}, .name = one.name.isEmpty() ? tr("Picked face") : one.name, .finish = finish, .note = {}, .body = one.body, .faces = {one.face}, .isPicked = true};
    }
    if (rows != m_panel->faces()) {
        m_row.reset();
        m_panel->showFaces(rows);
    }
    m_panel->setAcceptable(!m_picked.isEmpty());
    m_viewport.update();
    announce();
}

void MachinedMode::pick(const QString &body, std::uint32_t face) {
    m_panel->refuse({});
    if (m_picked.removeIf([&](const Picked &one) { return one.body == body && one.face == face; }) == 0) {
        for (const auto &one : m_marked)
            if (one.body == body && one.faces.contains(face))
                return unmark(one.id); // I2
        m_picked << Picked{body, face};
    }
    read();
    show();
}

/** Takes a marked face among the picked ones, to give it another finish, or out of them. */
void MachinedMode::pickRow(int row) {
    const auto face = m_panel->faces().value(row);
    if (face.body.isEmpty())
        return;
    if (m_picked.removeIf([&](const Picked &one) { return one.body == face.body && face.faces.contains(one.face); }) == 0) {
        if (m_picked.isEmpty())
            m_panel->finish().setFinish(face.finish);
        m_picked << Picked{face.body, face.faces.first(), face.name};
    }
    show();
}

void MachinedMode::remove(int row) {
    const auto face = m_panel->faces().value(row);
    if (face.id.isEmpty())
        return pickRow(row);
    unmark(face.id);
}

void MachinedMode::unmark(const QString &id) {
    if (!m_host.project.execute(commandText(u"unmark_machined"_s, {{u"marks"_s, QJsonArray{id}}}, newId())))
        m_panel->refuse(m_host.project.problem());
}

int MachinedMode::lost() const {
    return int(std::count_if(m_marked.begin(), m_marked.end(), [](const MachinedFace &one) { return one.body.isEmpty(); }));
}

std::optional<QString> MachinedMode::hint() const {
    if (!m_isOn)
        return std::nullopt;
    return m_marked.isEmpty() && m_picked.isEmpty() ? tr("Pick the faces that will be machined") : tr("Click a marked face again to remove its mark");
}

std::optional<ModeStatus> MachinedMode::status() const {
    const int count = lost();
    if (count == 0 || !isInView())
        return std::nullopt;
    return ModeStatus{count == 1 ? tr("1 machined face to check") : tr("%1 machined faces to check").arg(count), tr("Open the list of the machined faces")};
}

void MachinedMode::useStatus() {
    if (!m_isOn)
        m_host.tools.start(u"mark_machined"_s);
}

std::optional<QString> MachinedMode::properties() const { return m_isOn ? std::optional(QString()) : std::nullopt; }

std::optional<QString> MachinedMode::name() const { return m_isOn ? std::optional(tr("Mark as machined")) : std::nullopt; }

QList<ModeMenuItem> MachinedMode::menuItems() const { return {{u"viewMenu"_s, m_show}}; }

/** Whether the view shows the model as it is worked on: no open sketch, and none of the other workspaces. */
bool MachinedMode::isInView() const {
    return m_host.workspaces.workspace() == WorkspaceSwitch::Model && !(m_sketch && m_sketch->isOpen());
}

std::optional<render::Vec3> MachinedMode::placeOn(const render::View &view, const std::string &id, std::uint32_t face) const {
    const auto body = m_viewport.scene().find(id);
    if (!body || face >= body->faces.size() || body->faces[face].count < 3)
        return std::nullopt;
    const auto range = body->faces[face];
    const auto step = std::max(1U, range.count / 3 / LOOKS) * 3;
    struct Place {
        render::Vec3 at, out;
    };
    std::vector<Place> places;
    render::Vec3 middle{0, 0, 0};
    for (std::uint32_t i = range.first; i + 2 < range.first + range.count; i += step) {
        Place one{{0, 0, 0}, {0, 0, 0}};
        for (std::uint32_t k = 0; k < 3; ++k) {
            const auto &corner = body->vertices[body->triangles[i + k]];
            one.at = one.at + point(corner.position) * (1.0 / 3);
            one.out = one.out + point(corner.normal) * (1.0 / 3);
        }
        middle = middle + one.at;
        places.push_back(one);
    }
    middle = middle * (1.0 / double(places.size()));
    const double size = std::max(1e-9, render::length(body->bounds.high - body->bounds.low));
    const auto back = view.camera.back();
    const Place *best = nullptr;
    double most = 0;
    for (const auto &one : places) {
        const double facing = dot(one.out, back);
        const double value = facing - render::length(one.at - middle) / size; // near the middle of what looks to the eye
        if (facing > 0.05 && (!best || value > most)) {
            best = &one;
            most = value;
        }
    }
    return best ? std::optional(best->at) : std::nullopt;
}

void MachinedMode::drawLabel(render::View &view, const MachinedFace &face) {
    const auto place = placeOn(view, face.body.toStdString(), face.faces.first());
    if (!place)
        return;
    const auto at = view.camera.project(*place, {double(m_viewport.width()), double(m_viewport.height())});
    if (view.camera.perspective && at.depth <= 0)
        return;
    const auto text = finishText(face.finish);
    const double ratio = m_viewport.devicePixelRatio();
    auto &picture = m_pictures[text];
    if (!picture.first) {
        const auto image = valuePicture(u"√ "_s + text, false, ratio);
        picture = {renderImage(image), QSizeF(image.size()) / ratio};
    }
    const QPointF corner(at.at.x - picture.second.width() / 2, at.at.y - picture.second.height() / 2);
    view.labels.push_back({{std::round(corner.x() * ratio), std::round(corner.y() * ratio)}, picture.first});
    m_labels << text;
}

void MachinedMode::draw(render::View &view, const ViewColours &) {
    m_labels.clear();
    if (!isInView())
        return;
    const double ratio = m_viewport.devicePixelRatio();
    if (std::exchange(m_ratio, ratio) != ratio || m_pictures.size() > 200)
        m_pictures.clear();
    if (m_host.settings.showsMachinedFaces())
        for (const auto &face : m_marked) {
            if (face.body.isEmpty() || !m_viewport.scene().find(face.body.toStdString()))
                continue;
            for (const auto number : face.faces)
                view.face_colours.push_back({.body = face.body.toStdString(), .face = number, .colour = TINT});
            drawLabel(view, face);
        }
    if (!m_isOn)
        return;
    for (const auto &one : m_picked)
        view.selected.push_back({.body = one.body.toStdString(), .kind = render::Kind::face, .number = one.face});
    if (const auto face = m_panel->faces().value(m_row.value_or(-1)); !face.body.isEmpty())
        view.hovered = render::Item{.body = face.body.toStdString(), .kind = render::Kind::face, .number = face.faces.first()};
}

bool MachinedMode::click(const QPointF &at) {
    if (!m_isOn)
        return false;
    if (const auto hit = faceAt(m_viewport, at))
        pick(QString::fromStdString(hit->item.body), hit->item.number);
    return true;
}

bool MachinedMode::key(QKeyEvent &event) {
    const bool isEnter = event.key() == Qt::Key_Return || event.key() == Qt::Key_Enter, isEscape = event.key() == Qt::Key_Escape;
    if (!m_isOn || event.modifiers() & ~Qt::KeypadModifier || !(isEscape || isEnter))
        return false;
    event.accept();
    if (event.type() == QEvent::KeyPress)
        isEscape ? endTool() : commit();
    return true;
}
