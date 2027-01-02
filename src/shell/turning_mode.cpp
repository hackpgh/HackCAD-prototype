#include "turning_mode.h"

#include "project.h"
#include "region_pick.h"
#include "selection.h"
#include "sketch_command.h"
#include "sketch_mode.h"
#include "sketch_part.h"
#include "step_edit.h"
#include "tool_register.h"
#include "turned_parts.h"
#include "viewport.h"

#include <QApplication>
#include <QJsonObject>
#include <QLineF>
#include <QMouseEvent>
#include <QSet>

#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

QSet<QString> sketchesOf(const Project &project) {
    QSet<QString> all;
    for (const auto &part : project.parts())
        for (const auto &feature : part.features)
            if (feature.type == "sketch"_L1)
                all << feature.id;
    return all;
}

} // namespace

TurningMode::TurningMode(const ModeHost &host) : m_host(host) {
    setParent(&host.owner);
    host.tools.build(u"turning"_s, [this] { begin(); }, [this] { end(); }, this);
    connect(&m_note, &SketchNote::changed, this, [this] { announce(); });
    host.modes.find<StepEdit>()->offer(u"turning"_s, [this](const QString &step) { // R-HIST-013
        const auto sketch = turned_parts::sketchOf(m_host.project, step);
        if (sketch.isEmpty())
            return false;
        m_host.showModel();
        m_host.modes.find<SketchPart>()->mode().open(sketch);
        return true;
    });
    host.viewport.addLayer(*this, Rank::ModelTool);
    join(host.modes);
}

void TurningMode::startOn(const render::Item &face) {
    m_host.selection.set({face});
    m_host.tools.start(u"turning"_s);
}

void TurningMode::begin() {
    m_note.clear();
    m_isOn = true;
    const auto items = m_host.selection.items();
    if (items.size() == 1 && items[0].kind == render::Kind::face)
        take(items[0]);
    announce();
}

void TurningMode::end() {
    m_isOn = false;
    m_pressed.reset();
    m_note.clear();
    announce();
}

std::optional<QString> TurningMode::hint() const {
    if (!m_isOn)
        return {};
    return m_note.text().isEmpty() ? tr("Click a long side of a square blank to draw its turning profile · Esc ends it") : m_note.text();
}

/** Why a face cannot be taken is a message, which stays in full (R-TYPE-014 C4). */
bool TurningMode::hintFades() const { return m_isOn && m_note.text().isEmpty(); }

bool TurningMode::press(const QMouseEvent &event, bool) {
    if (!m_isOn || event.button() != Qt::LeftButton)
        return false;
    m_pressed = event.position();
    return true;
}

bool TurningMode::release(const QMouseEvent &event) {
    const auto pressed = std::exchange(m_pressed, {});
    if (!pressed)
        return false;
    if (QLineF(*pressed, event.position()).length() < QApplication::startDragDistance())
        if (const auto hit = faceAt(m_host.viewport, event.position()))
            take(hit->item);
    return true;
}

// trace: R-WOOD-013.C1
void TurningMode::take(const render::Item &face) {
    QString why;
    const auto name = nameOfFace(m_host.project, face, &why)["face"_L1].toObject();
    if (name.isEmpty())
        return m_note.say(why.isEmpty() ? tr("Click a face of a part that was cut from a stock") : why);
    const auto before = sketchesOf(m_host.project);
    if (!m_host.project.execute(commandText(u"start_turning"_s, {{u"face"_s, name}}, newId())))
        return m_note.say(m_host.project.problem());
    const auto made = sketchesOf(m_host.project) - before;
    if (made.isEmpty())
        return;
    m_host.showModel();
    m_host.modes.find<SketchPart>()->mode().open(*made.cbegin()); // which ends this tool
}
