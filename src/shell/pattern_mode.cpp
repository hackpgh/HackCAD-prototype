#include "pattern_mode.h"

#include "preview_ghost.h"
#include "project.h"
#include "region_pick.h"
#include "selection.h"
#include "sketch_command.h"
#include "tool_register.h"
#include "viewport.h"

#include <QAction>
#include <QBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>

#include <optional>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_L1;
using Qt::StringLiterals::operator""_s;

/** Which part of the panel a tool has, by its ID; an idler end is started as Mirror. */
PatternPanel::Tool toolOf(const QString &id, bool idler) {
    if (id == u"combine"_s)
        return PatternPanel::Tool::Combine;
    if (id == u"mirror"_s)
        return idler ? PatternPanel::Tool::Idler : PatternPanel::Tool::Mirror;
    return PatternPanel::Tool::Pattern;
}

} // namespace

PatternMode::PatternMode(const ModeHost &host)
    : ModelOperationMode(host), m_panel(new PatternPanel(host.project, host.properties.parentWidget())),
      m_idler(new QAction(tr("Make this an idler end…"), this)) {
    setUp(u"pattern"_s, *m_panel, host);
    alsoBuild(u"mirror"_s);
    alsoBuild(u"combine"_s);
    connect(m_panel, &PatternPanel::accepted, this, [this] { commit(); });
    connect(m_panel, &PatternPanel::cancelled, this, [this] { m_tools.endActive(); });
    connect(m_panel, &PatternPanel::clearWanted, this, &PatternMode::clear);
    connect(m_panel, &PatternPanel::edited, this, [this] {
        show(); // R-FEAT-009 C1
    });
    // What is worth a look stands in amber under the fields while the ghost that says it is the current one (S3, S4).
    connect(&ghost(), &PreviewGhost::changed, this, [this] {
        if (!isOn() || !ghost().isCurrent())
            return;
        m_panel->warn(ghost().isFailed() ? QString() : ghost().check());
        m_panel->setAcceptable(!ghost().blocks());
    });
    // E11 and S5: on a mirrored motor mount only; elsewhere grey, and it says why.
    m_idler->setObjectName(u"SCR-MODEL-11.E11"_s);
    connect(m_idler, &QAction::triggered, this, [this] {
        m_idlerFor.clear();
        for (const auto &item : m_selection.items())
            if (item.kind == render::Kind::body)
                m_idlerFor = QString::fromStdString(item.body);
        if (!m_idlerFor.isEmpty())
            m_tools.start(u"mirror"_s);
    });
    opens(u"pattern"_s, u"pattern"_s); // R-HIST-013
    opens(u"mirror"_s, u"mirror"_s);
    opens(u"combine"_s, u"combine"_s);
    connect(&m_selection, &Selection::changed, this, &PatternMode::offerIdler);
    connect(&m_project, &Project::bodiesChanged, this, &PatternMode::offerIdler);
    offerIdler();
    join(host.modes);
}

PatternMode::~PatternMode() = default;

QList<ModeMenuItem> PatternMode::menuItems() const { return {{.menu = u"insertMenu"_s, .action = m_idler}}; }

/** Whether the one body that is selected is a mirror of a motor mount, which can be made an idler end (R-FEAT-020 C4). */
void PatternMode::offerIdler() {
    QString body;
    for (const auto &item : m_selection.items())
        if (item.kind == render::Kind::body)
            body = QString::fromStdString(item.body);
    QString why = tr("Works on a copy of a motor mount"); // S5
    if (!body.isEmpty()) {
        const auto text = m_project.query(u"idler_offer"_s, QJsonDocument(QJsonObject{{u"mirror"_s, body}}).toJson());
        const auto answer = QJsonDocument::fromJson(text.value_or(QByteArray())).object();
        if (answer[QLatin1String("enabled")].toBool())
            why.clear();
        else if (!answer[QLatin1String("why")].toString().isEmpty())
            why = answer[QLatin1String("why")].toString();
    }
    m_idler->setEnabled(why.isEmpty());
    const auto tip = why.isEmpty() ? tr("Adds a slot for the belt tensioner to this mirrored motor mount") : why;
    m_idler->setToolTip(tip);
    m_idler->setStatusTip(tip);
}

void PatternMode::begin() {
    const auto tool = toolOf(m_tools.active(), !m_idlerFor.isEmpty());
    m_panel->reset(tool);
    m_body.clear();
    m_part.clear();
    m_others.clear();
    m_face = {};
    if (tool == PatternPanel::Tool::Idler) {
        m_body = m_idlerFor;
        m_part = partOf(m_body);
    } else {
        for (const auto &item : m_selection.items()) // what is selected is what the tool works on (E1)
            if (item.kind == render::Kind::body)
                pickBody(QString::fromStdString(item.body));
    }
    m_panel->nameParts(true);
    m_panel->show();
    show();
}

/** The step opened again: its body, the others of Combine and the face of a mirror are what is picked (R-HIST-013). */
bool PatternMode::load(const QJsonObject &step) {
    const auto settings = step[QLatin1String("settings")].toObject();
    if (!m_panel->load(m_project, settings, step[QLatin1String("formulas")].toObject()))
        return false;
    m_part = step[QLatin1String("part")].toString();
    m_body = settings[QLatin1String("body")].toString();
    m_others.clear();
    for (const auto &other : settings[QLatin1String("others")].toArray())
        m_others << other.toString();
    m_face = settings[QLatin1String("face")].toObject();
    show();
    return true;
}

void PatternMode::forget() {
    m_panel->nameParts(false);
    m_body.clear();
    m_part.clear();
    m_idlerFor.clear();
    m_others.clear();
    m_face = {};
}

void PatternMode::clear() {
    m_body.clear();
    m_part.clear();
    m_others.clear();
    m_face = {};
    show();
}

/** Picks a body: the one that is repeated or mirrored, or of Combine the one kept first, then the others, a second click taking one away. */
void PatternMode::pickBody(const QString &body) {
    if (m_panel->tool() == PatternPanel::Tool::Combine && !m_body.isEmpty()) {
        if (body == m_body)
            return;
        if (m_others.contains(body))
            m_others.removeAll(body);
        else if (partOf(body) == m_part)
            m_others.append(body);
        else
            m_panel->refuse(tr("%1 is in another part. Combine bodies of one part").arg(nameOf(body)));
        return;
    }
    m_body = body;
    m_part = partOf(body);
    m_others.clear();
    m_face = {};
}

bool PatternMode::click(const QPointF &at) {
    if (!isOn())
        return false;
    const auto hit = faceAt(m_viewport, at);
    if (!hit || m_panel->tool() == PatternPanel::Tool::Idler)
        return true;
    const auto body = QString::fromStdString(hit->item.body);
    if (m_panel->tool() == PatternPanel::Tool::Mirror && m_panel->plane() == u"face"_s && !m_body.isEmpty()) {
        QString why;
        if (const auto face = faceName(hit->item, &why))
            m_face = *face;
        else
            m_panel->refuse(why);
    } else {
        pickBody(body);
    }
    show();
    return true;
}

QString PatternMode::nameOf(const QString &body) const {
    for (const auto &part : m_project.parts())
        for (const auto &feature : part.features)
            if (feature.id == body)
                return feature.name;
    return body;
}

/** Says what is picked, opens the panel over a narrow window once something is, and shows the ghost. */
void PatternMode::show() {
    if (!isOn())
        return;
    m_panel->showItems(m_body.isEmpty() ? QString() : tr("%1 (body)").arg(nameOf(m_body))); // "Cell (body)" (E1)
    QStringList others;
    for (const auto &other : std::as_const(m_others))
        others << nameOf(other);
    m_panel->showOthers(others.join(u", "_s));
    m_panel->showFace(m_face.isEmpty() ? QString() : tr("A face of %1").arg(nameOf(m_face[QLatin1String("feature")].toString())));
    if (!command(nullptr)) { // no ghost, and nothing to say about one
        m_panel->warn({});
        m_panel->setAcceptable(true);
    }
    present(!m_body.isEmpty(), [this] { m_panel->enter(); });
}

void PatternMode::draw(render::View &view, const ViewColours &colours) {
    if (isOn())
        drawGhost(view, colours);
}

/** What is still to be picked; empty when nothing is. */
QString PatternMode::missing() const {
    switch (m_panel->tool()) {
    case PatternPanel::Tool::Pattern:
        return m_body.isEmpty() ? tr("Click the body to repeat") : QString();
    case PatternPanel::Tool::Mirror:
        if (m_body.isEmpty())
            return tr("Click the body to mirror");
        return m_panel->plane() == u"face"_s && m_face.isEmpty() ? tr("Click the flat face to mirror across") : QString();
    case PatternPanel::Tool::Combine:
        if (m_body.isEmpty())
            return tr("Click the body that is kept");
        return m_others.isEmpty() ? tr("Click the bodies to join, cut or intersect with it") : QString();
    case PatternPanel::Tool::Idler: return {};
    }
    return {};
}

std::optional<QString> PatternMode::hint() const {
    if (!isOn())
        return {};
    if (const auto what = missing(); !what.isEmpty())
        return what;
    if (m_panel->tool() == PatternPanel::Tool::Combine)
        return tr("Click more bodies, or one again to take it away · Enter adds the step · Esc cancels");
    return tr("Enter adds the step · Esc cancels");
}

bool PatternMode::hintIsNeeded() const { return isOn() && !missing().isEmpty(); }

std::optional<bool> PatternMode::hasOwnPick(const QString &what) const {
    if (what == "others"_L1)
        return !m_others.isEmpty();
    return what == "picked"_L1 || what == "body"_L1 ? std::optional(!m_body.isEmpty()) : std::nullopt;
}

bool PatternMode::readFields() { return m_panel->read(); }

std::optional<ModelOperationMode::Command> PatternMode::command(QString *why) const {
    if (const auto what = missing(); !what.isEmpty()) {
        if (why)
            *why = what;
        return std::nullopt;
    }
    auto args = m_panel->arguments();
    args.insert(u"part"_s, m_part);
    switch (m_panel->tool()) {
    case PatternPanel::Tool::Pattern:
        args.insert(u"items"_s, u"body"_s);
        args.insert(u"body"_s, m_body);
        return Command{.type = u"add_pattern"_s, .args = args};
    case PatternPanel::Tool::Mirror:
        args.insert(u"items"_s, u"body"_s);
        args.insert(u"body"_s, m_body);
        if (args.contains(u"midPlane"_s)) { // the middle of the body itself (R-FEAT-019 C2)
            auto middle = args[u"midPlane"_s].toObject();
            middle.insert(u"body"_s, m_body);
            args.insert(u"midPlane"_s, middle);
        } else if (m_panel->plane() == u"face"_s) {
            args.insert(u"face"_s, m_face);
        }
        return Command{.type = u"add_mirror"_s, .args = args};
    case PatternPanel::Tool::Combine: {
        args.insert(u"body"_s, m_body);
        args.insert(u"others"_s, QJsonArray::fromStringList(m_others));
        return Command{.type = u"add_combine"_s, .args = args};
    }
    case PatternPanel::Tool::Idler:
        args.insert(u"mirror"_s, m_body);
        return Command{.type = u"add_idler_end"_s, .args = args};
    }
    return std::nullopt;
}

/** A mirror without Keep linked keeps the shape it has now, as a body of its own (R-FEAT-019 C5). */
void PatternMode::added(const QString &step) {
    if (m_panel->tool() != PatternPanel::Tool::Mirror || m_panel->keepLinked())
        return;
    if (!m_project.execute(commandText(u"edit_mirror"_s, {{u"feature"_s, step}, {u"keepLinked"_s, false}}, {})))
        m_panel->refuse(m_project.problem());
}

void PatternMode::refuse(const QString &reason) { m_panel->refuse(reason); }

QString PatternMode::saying(const QString &name) const {
    const auto total = m_panel->tool() == PatternPanel::Tool::Pattern ? m_panel->total() : QString();
    return total.isEmpty() ? tr("%1 added").arg(name) : tr("%1 added, %2").arg(name, total); // A1
}
