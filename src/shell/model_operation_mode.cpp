#include "model_operation_mode.h"

#include "preview_ghost.h"
#include "project.h"
#include "rebuild_state.h"
#include "selection.h"
#include "sketch_command.h"
#include "tool_register.h"
#include "viewport.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QBoxLayout>
#include <QJsonDocument>
#include <QSet>
#include <QWidget>

#include <algorithm>
#include <optional>
#include <utility>

namespace {

/** The IDs of the features of a project. */
QSet<QString> featureIds(const Project &project) {
    QSet<QString> ids;
    for (const auto &part : project.parts())
        for (const auto &feature : part.features)
            ids.insert(feature.id);
    return ids;
}

} // namespace

ModelOperationMode::ModelOperationMode(const ModeHost &host)
    : m_project(host.project), m_selection(host.selection), m_tools(host.tools), m_viewport(host.viewport),
      m_preview(new PreviewGhost(host.project, this)), m_openProperties(host.openProperties) {
    setParent(&host.owner);
    connect(m_preview, &PreviewGhost::changed, this, [this] {
        if (m_on && m_preview->blocks() && m_waiting.isEmpty())
            refuse(m_preview->reason()); // the red ghost says why in one line (C6)
        else if (m_on && m_preview->isCurrent() && !m_preview->isFailed())
            refuse({});
        m_viewport.update();
    });
}

ModelOperationMode::~ModelOperationMode() = default;

void ModelOperationMode::setUp(const QString &tool, QWidget &panel, const ModeHost &host) {
    m_panel = &panel;
    host.properties.insertWidget(host.properties.count() - 1, &panel, 1);
    panel.hide();
    m_tools.build(tool, [this] { start(); }, [this] { end(); }, this);
    m_viewport.addLayer(*this, Rank::ModelTool);
    m_viewport.keep(*this);
    // The panels over the view close when the window becomes narrow or wide: the fields come back over the view if they are in use.
    host.onNarrowChanged([this] {
        m_opened = false;
        show();
    });
    connect(&m_project, &Project::bodiesChanged, this, &ModelOperationMode::rebuilt);
    connect(&m_project, &Project::featuresChanged, this, [this] {
        if (m_on)
            readSketches();
    });
}

void ModelOperationMode::alsoBuild(const QString &tool) {
    m_tools.build(tool, [this] { start(); }, [this] { end(); }, this);
}

QString ModelOperationMode::partOf(const QString &body) const {
    for (const auto &part : m_project.parts())
        for (const auto &feature : part.features)
            if (feature.id == body)
                return part.id;
    return {};
}

void ModelOperationMode::start() {
    m_on = true;
    m_waiting.clear();
    begin();
}

void ModelOperationMode::end() {
    m_on = false;
    if (m_opened)
        m_openProperties(false);
    m_opened = false;
    m_panel->hide();
    m_preview->clear();
    forget();
    m_viewport.update();
    announce();
}

std::optional<QJsonObject> ModelOperationMode::faceName(const render::Item &face, QString *why) const {
    const QJsonObject args{{QStringLiteral("body"), QString::fromStdString(face.body)}, {QStringLiteral("face"), double(face.number)}};
    const auto text = m_project.query(QStringLiteral("face_name"), QJsonDocument(args).toJson(), why);
    if (!text)
        return {};
    const auto answer = QJsonDocument::fromJson(*text).object();
    if (!answer[QLatin1String("flat")].toBool()) {
        *why = tr("This face is not flat. Click a flat one");
        return {};
    }
    return answer[QLatin1String("face")].toObject();
}

bool ModelOperationMode::openOver(bool picked) {
    // In a narrow window the fields are behind the rail: they come over the view once something is picked.
    if (!picked || !m_openProperties(true))
        return false;
    m_opened = true;
    return true;
}

void ModelOperationMode::commit() {
    if (!mayAdd() || !readFields())
        return;
    QString why;
    const auto step = command(&why);
    if (!step) {
        refuse(why);
        return;
    }
    if (m_preview->blocks()) { // Enter does nothing while the ghost is red (C6)
        refuse(m_preview->reason());
        return;
    }
    const auto before = featureIds(m_project);
    if (!m_project.execute(commandText(step->type, step->args, {}))) {
        refuse(m_project.problem());
        return;
    }
    refuse({});
    for (const auto &id : featureIds(m_project))
        if (!before.contains(id))
            m_waiting = id;
    if (!m_project.rebuild().isRunning)
        rebuilt();
}

void ModelOperationMode::preview() {
    if (!m_on || !m_waiting.isEmpty())
        return;
    if (const auto step = command(nullptr))
        m_preview->request(step->type, step->args);
    else if (m_preview->body() || m_preview->isFailed())
        m_preview->clear();
}

void ModelOperationMode::drawGhost(render::View &view, const ViewColours &colours) const {
    if (m_on && m_waiting.isEmpty())
        m_preview->draw(view, colours);
}

/** After a rebuild: the step that was added is taken back when it could not be built, and kept otherwise. */
void ModelOperationMode::rebuilt() {
    if (m_waiting.isEmpty() || m_project.rebuild().isRunning)
        return;
    const auto step = std::exchange(m_waiting, {});
    const auto state = readRebuildState(m_project.query(QStringLiteral("rebuild")).value_or(QByteArray()));
    const auto found = std::ranges::find(state.toFix, step, &StepToFix::id);
    if (found != state.toFix.end() && found->failed) {
        const auto reason = (found->reason + u' ' + found->advice).trimmed();
        m_project.undo();
        notBuilt(reason.isEmpty() ? tr("This step cannot be built.") : reason);
        return;
    }
    finish(step);
}

/** The step could be built: says so, ends the tool and selects the step. */
void ModelOperationMode::finish(const QString &step) {
    QString name = step;
    for (const auto &part : m_project.parts())
        for (const auto &feature : part.features)
            if (feature.id == step)
                name = feature.name;
    added(step);
    m_said = saying(name);
    QAccessibleAnnouncementEvent event(&m_viewport, m_said);
    QAccessible::updateAccessibility(&event);
    m_tools.endActive();
    m_selection.set({render::Item{.body = step.toStdString(), .kind = render::Kind::body, .number = 0}});
}

std::optional<QString> ModelOperationMode::properties() const {
    if (!m_on)
        return {};
    return QString();
}

void ModelOperationMode::projectStarted() {
    if (m_on)
        m_tools.endActive();
}

void ModelOperationMode::workspaceLeft() {
    if (m_on)
        m_tools.endActive();
}
