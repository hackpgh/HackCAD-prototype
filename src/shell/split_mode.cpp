#include "split_mode.h"

#include "preview_ghost.h"
#include "project.h"
#include "region_pick.h"
#include "selection.h"
#include "tool_register.h"
#include "viewport.h"

#include <QBoxLayout>
#include <QJsonObject>
#include <QList>

#include <optional>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

/** A length as a formula takes it, without the digits a float adds. */
QString number(double value) { return QString::number(value, 'g', 6); }

} // namespace

SplitMode::SplitMode(const ModeHost &host) : ModelOperationMode(host), m_panel(new SplitPanel(host.project, host.properties.parentWidget())) {
    setUp(u"split"_s, *m_panel, host);
    opens(u"split"_s, u"split"_s); // R-HIST-013
    opens(u"lip"_s, u"split"_s);
    connect(m_panel, &SplitPanel::accepted, this, [this] { commit(); });
    connect(m_panel, &SplitPanel::cancelled, this, [this] { m_tools.endActive(); });
    connect(m_panel, &SplitPanel::edited, this, [this] {
        placeMiddle();
        preview(); // R-FEAT-009 C1
        announce();
        m_viewport.update();
    });
    connect(&ghost(), &PreviewGhost::changed, this, [this] {
        if (isOn() && ghost().isCurrent())
            m_panel->setAcceptable(!ghost().blocks());
    });
    join(host.modes);
}

SplitMode::~SplitMode() = default;

void SplitMode::begin() {
    m_panel->reset();
    m_body.clear();
    m_part.clear();
    readSplits();
    m_panel->nameParts(true);
    m_panel->show();
    for (const auto &item : m_selection.items()) // I1: a body selected first, or the body of a face
        if (item.kind == render::Kind::body || item.kind == render::Kind::face)
            useBody(QString::fromStdString(item.body));
    show();
}

/** A split or a lip opened again: its settings; the body is the one it splits. */
bool SplitMode::load(const QJsonObject &step) {
    const auto settings = step[QLatin1String("settings")].toObject();
    m_panel->load(m_project, step[QLatin1String("type")].toString(), settings, step[QLatin1String("formulas")].toObject());
    m_part = step[QLatin1String("part")].toString();
    m_body = settings[QLatin1String("body")].toString();
    show();
    return true;
}

void SplitMode::forget() { m_panel->nameParts(false); }

void SplitMode::useBody(const QString &body) {
    if (body == m_body)
        return;
    m_body = body;
    m_part = partOf(body);
    placeMiddle();
}

/** The splits of all parts, for a lip (E9). */
void SplitMode::readSplits() {
    QList<Project::Feature> splits;
    for (const auto &part : m_project.parts())
        for (const auto &feature : part.features)
            if (feature.type == u"split"_s)
                splits.append(feature);
    m_panel->setSplits(splits);
}

/** The cut through the middle of the body along the normal of the plane, and an enclosure split half way up (E2, E7). */
void SplitMode::placeMiddle() {
    const auto *body = m_viewport.scene().find(m_body.toStdString());
    if (!body)
        return;
    const auto middle = (body->bounds.low + body->bounds.high) * 0.5;
    const auto plane = m_panel->plane();
    const double along = plane == u"top"_s ? middle.z : plane == u"front"_s ? middle.y : middle.x;
    m_panel->setMiddle(number(along), number(middle.z));
}

/** A click on a body picks it; with "A flat face…" the flat face clicked is the one to split along. */
bool SplitMode::click(const QPointF &at) {
    if (!isOn())
        return false;
    if (const auto hit = faceAt(m_viewport, at)) {
        if (m_panel->picksFace()) {
            QString why;
            const auto name = faceName(hit->item, &why, true);
            if (!name || name->isEmpty()) {
                m_panel->refuse(why);
                return true;
            }
            m_panel->setFace(*name);
        }
        useBody(QString::fromStdString(hit->item.body));
    }
    show();
    return true;
}

/** Opens the panel over a narrow window once there is a body, and shows the ghost. */
void SplitMode::show() {
    if (!isOn())
        return;
    if (m_body.isEmpty())
        m_panel->setAcceptable(true);
    if (openOver(!m_body.isEmpty()))
        m_panel->enter();
    preview();
    announce();
    m_viewport.update();
}

void SplitMode::draw(render::View &view, const ViewColours &colours) {
    if (isOn())
        drawGhost(view, colours);
}

std::optional<QString> SplitMode::hint() const {
    if (!isOn())
        return {};
    if (m_panel->kind() == u"lip"_s)
        return tr("Choose the split the lip goes on · Enter adds the lip");
    if (m_body.isEmpty())
        return tr("Click the body to split");
    if (m_panel->picksFace())
        return tr("Click the flat face to split along");
    return tr("Type the offset or choose the plane · Enter adds the step");
}

bool SplitMode::hintIsNeeded() const { return isOn() && m_body.isEmpty() && m_panel->kind() != u"lip"_s; }

bool SplitMode::readFields() { return m_panel->read(); }

std::optional<ModelOperationMode::Command> SplitMode::command(QString *why) const {
    const auto kind = m_panel->kind();
    auto args = m_panel->arguments();
    QString missing, part = m_part;
    if (kind == u"lip"_s) {
        const auto split = args[QLatin1String("split")].toString();
        for (const auto &one : m_project.parts())
            for (const auto &feature : one.features)
                if (feature.id == split)
                    part = one.id;
        if (split.isEmpty())
            missing = tr("Split a body first: a lip goes on the two halves of a split");
    } else if (m_body.isEmpty()) {
        missing = tr("Click the body to split");
    } else if (m_panel->picksFace()) {
        missing = tr("Click the flat face to split along");
    }
    if (!missing.isEmpty() || part.isEmpty()) {
        if (why)
            *why = missing;
        return std::nullopt;
    }
    args.insert(u"part"_s, part);
    if (kind != u"lip"_s)
        args.insert(u"body"_s, m_body);
    return Command{.type = m_panel->commandType(), .args = args};
}

void SplitMode::refuse(const QString &reason) { m_panel->refuse(reason); }

/** A1: the two halves are announced. */
QString SplitMode::saying(const QString &name) const {
    if (m_panel->kind() == u"enclosure"_s)
        return tr("Two-part enclosure added: Front shell and Back shell");
    if (m_panel->kind() == u"lip"_s)
        return tr("%1 added: the lip on one half, the groove on the other").arg(name);
    return tr("%1 added: the body is in two halves").arg(name);
}
