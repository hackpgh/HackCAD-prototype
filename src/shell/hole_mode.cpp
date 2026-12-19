#include "hole_mode.h"

#include "preview_ghost.h"
#include "project.h"
#include "region_pick.h"
#include "tool_register.h"
#include "viewport.h"

#include <QBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>

#include <optional>

namespace {

using Qt::StringLiterals::operator""_s;

} // namespace

HoleMode::HoleMode(const ModeHost &host) : ModelOperationMode(host), m_panel(new HolePanel(host.project, host.properties.parentWidget())) {
    setUp(u"hole"_s, *m_panel, host);
    opens(u"hole"_s, u"hole"_s); // R-HIST-013
    connect(m_panel, &HolePanel::accepted, this, [this] { commit(); });
    connect(m_panel, &HolePanel::cancelled, this, [this] { m_tools.endActive(); });
    connect(m_panel, &HolePanel::clearWanted, this, &HoleMode::clear);
    connect(m_panel, &HolePanel::edited, this, [this] {
        preview(); // R-FEAT-009 C1
        announce();
    });
    // What is worth a look stands in amber under the fields while the ghost that says it is the current one (S3, S4).
    connect(&ghost(), &PreviewGhost::changed, this, [this] {
        if (!isOn() || !ghost().isCurrent())
            return;
        m_panel->warn(ghost().isFailed() ? QString() : ghost().check());
        m_panel->setAcceptable(!ghost().blocks()); // a hole that misses the part cannot be added (S2)
    });
    join(host.modes);
}

HoleMode::~HoleMode() = default;

void HoleMode::begin() {
    if (!m_panel->hasSizes()) {
        const auto text = m_project.query(u"hole_sizes"_s);
        m_panel->setSizes(QJsonDocument::fromJson(text.value_or(QByteArray())).object()[QLatin1String("sizes")].toArray());
    }
    m_panel->reset();
    m_face = {};
    m_part.clear();
    m_panel->nameParts(true);
    m_panel->show();
    show();
}

/** The step opened again: its face and the places of its holes are what is picked (R-HIST-013). */
bool HoleMode::load(const QJsonObject &step) {
    const auto settings = step[QLatin1String("settings")].toObject();
    m_panel->load(m_project, settings, step[QLatin1String("formulas")].toObject());
    m_face = settings[QLatin1String("face")].toObject();
    m_part = step[QLatin1String("part")].toString();
    show();
    return true;
}

void HoleMode::forget() {
    m_panel->nameParts(false);
    m_face = {};
    m_part.clear();
}

void HoleMode::clear() {
    m_face = {};
    m_part.clear();
    m_panel->clearPositions();
    show();
}

/** A click on a flat face puts a hole there (C5): on the same face one more, on another face the first one there. */
bool HoleMode::click(const QPointF &at) {
    if (!isOn())
        return false;
    const auto hit = faceAt(m_viewport, at);
    if (!hit)
        return true;
    const QString body = QString::fromStdString(hit->item.body);
    const QJsonObject args{{u"body"_s, body},
                           {u"face"_s, double(hit->item.number)},
                           {u"at"_s, QJsonArray{hit->point.x, hit->point.y, hit->point.z}}};
    QString why;
    const auto text = m_project.query(u"hole_place"_s, QJsonDocument(args).toJson(), &why);
    const auto answer = QJsonDocument::fromJson(text.value_or(QByteArray())).object();
    if (!text || answer.contains(QLatin1String("problem"))) {
        m_panel->refuse(text ? answer[QLatin1String("problem")].toString() : why);
        return true;
    }
    const auto face = answer[QLatin1String("face")].toObject();
    if (face != m_face) {
        m_face = face;
        m_part = partOf(body);
        m_panel->clearPositions();
    }
    m_panel->addPosition({answer[QLatin1String("x")].toDouble(), answer[QLatin1String("y")].toDouble()});
    show();
    return true;
}

/** Opens the panel over a narrow window once a hole is placed, and shows the ghost. */
void HoleMode::show() {
    if (!isOn())
        return;
    if (m_panel->positions().isEmpty()) { // no ghost, and nothing to say about one
        m_panel->warn({});
        m_panel->setAcceptable(true);
    }
    if (openOver(!m_panel->positions().isEmpty()))
        m_panel->enter();
    preview();
    announce();
    m_viewport.update();
}

void HoleMode::draw(render::View &view, const ViewColours &colours) {
    if (isOn())
        drawGhost(view, colours);
}

std::optional<QString> HoleMode::hint() const {
    if (!isOn())
        return {};
    if (m_panel->positions().isEmpty())
        return tr("Click a face, a sketch point or a round edge"); // S1
    return tr("Click more places on the face to add holes · Enter adds the step · Esc cancels");
}

bool HoleMode::hintIsNeeded() const { return isOn() && m_panel->positions().isEmpty(); }

bool HoleMode::readFields() { return m_panel->read(); }

std::optional<ModelOperationMode::Command> HoleMode::command(QString *why) const {
    if (m_face.isEmpty() || m_panel->positions().isEmpty()) {
        if (why)
            *why = tr("Click a face, a sketch point or a round edge");
        return std::nullopt;
    }
    auto args = m_panel->arguments();
    QJsonArray positions;
    for (const auto &at : m_panel->positions())
        positions.append(QJsonObject{{u"x"_s, at.x()}, {u"y"_s, at.y()}});
    args.insert(u"part"_s, m_part);
    args.insert(u"face"_s, m_face);
    args.insert(u"positions"_s, positions);
    return Command{.type = u"add_hole"_s, .args = args};
}

void HoleMode::refuse(const QString &reason) { m_panel->refuse(reason); }

QString HoleMode::saying(const QString &name) const { return tr("%1 added").arg(name); }
