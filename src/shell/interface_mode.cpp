#include "interface_mode.h"

#include "interface_panel.h"
#include "project.h"
#include "sketch_command.h"
#include "sketch_mode.h"
#include "sketch_part.h"
#include "step_edit.h"
#include "viewport.h"
#include "workspace_tabs.h"

#include <QBoxLayout>
#include <QJsonDocument>

#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

/** The view `interface` of a joint, or of the one that a step or a sketch belongs to; its `joint` is null for none. */
QJsonObject interfaceOf(const Project &project, const QString &by, const QString &id) {
    const auto read = project.query(u"interface"_s, QJsonDocument(QJsonObject{{by, id}}).toJson(QJsonDocument::Compact));
    return read ? QJsonDocument::fromJson(*read).object() : QJsonObject();
}

} // namespace

InterfaceMode::InterfaceMode(const ModeHost &host)
    : m_host(host), m_sketch(host.modes.find<SketchPart>()->mode()), m_ghost(host.project, this),
      m_panel(new InterfacePanel(host.project, host.properties.parentWidget())) {
    setParent(&host.owner);
    m_panel->hide();
    host.modes.find<SketchPart>()->insertPanel(host.properties, *m_panel);
    host.modes.find<StepEdit>()->offer(u"interface"_s, [this](const QString &step) { // R-HIST-013
        const auto drawing = interfaceOf(m_host.project, u"feature"_s, step)[u"sketch"_s].toString();
        if (drawing.isEmpty())
            return false;
        m_host.showModel();
        m_sketch.open(drawing);
        return true;
    });
    connect(&m_sketch, &SketchMode::changed, this, &InterfaceMode::sketchChanged);
    connect(&host.project, &Project::changed, this, &InterfaceMode::projectChanged);
    connect(&m_ghost, &PreviewGhost::changed, this, &InterfaceMode::ghostChanged);
    connect(m_panel, &InterfacePanel::edited, this, [this] {
        m_isEdited = true;
        m_isAccepted = false;
        request();
    });
    connect(m_panel, &InterfacePanel::accepted, this, &InterfaceMode::accept);
    connect(m_panel, &InterfacePanel::cancelled, this, &InterfaceMode::cancel);
    host.onNarrowChanged([this] { m_openedProperties = isInUse() && m_host.openProperties(true); });
    host.viewport.addLayer(*this, Rank::ModelTool);
    join(host.modes);
}

InterfaceMode::~InterfaceMode() { delete m_panel.data(); } // the window may be deleting it already

InterfacePanel &InterfaceMode::panel() const { return *m_panel; }

// trace: R-SKT-045.C1
void InterfaceMode::open(const QString &mate) {
    auto joint = interfaceOf(m_host.project, u"mate"_s, mate);
    const bool isNew = joint[u"sketch"_s].toString().isEmpty();
    if (isNew) {
        if (!m_host.project.execute(commandText(u"add_interface_sketch"_s, {{u"mate"_s, mate}}, newId())))
            return emit refused(m_host.project.problem());
        joint = interfaceOf(m_host.project, u"mate"_s, mate);
    }
    const auto drawing = joint[u"sketch"_s].toString();
    m_host.showModel();
    m_sketch.open(drawing); // which opens the panel
    if (m_drawing != drawing)
        return;
    m_isFromAssembly = true;
    m_made = isNew ? drawing : QString();
}

void InterfaceMode::sketchChanged() {
    if (m_isApplying)
        return;
    const auto &sketch = m_sketch.sketch();
    if (isInUse() && sketch && sketch->id == m_drawing)
        return request();
    if (isInUse() && sketch)
        close(); // another sketch
    if (isInUse() && !m_isAccepted) { // Finish sketch, Esc or another tool: as OK, once the sketch mode is done
        m_isAccepted = true;
        QMetaObject::invokeMethod(this, [this] {
            if (m_isAccepted)
                accept();
        }, Qt::QueuedConnection);
    }
    if (!sketch || isInUse())
        return;
    const auto joint = interfaceOf(m_host.project, u"feature"_s, sketch->id);
    if (joint[u"sketch"_s].toString() == sketch->id)
        show(sketch->id, joint);
}

void InterfaceMode::show(const QString &drawing, const QJsonObject &joint) {
    m_drawing = drawing;
    m_step = joint[u"feature"_s].toString();
    m_made.clear();
    m_asked.clear();
    m_isEdited = m_isAccepted = m_isFromAssembly = false;
    m_panel->start(joint);
    m_panel->show();
    m_openedProperties = m_host.openProperties(true);
    request();
    announce();
}

void InterfaceMode::projectChanged() {
    if (!isInUse() || m_isApplying)
        return;
    const auto joint = interfaceOf(m_host.project, u"feature"_s, m_drawing);
    if (joint[u"sketch"_s].toString() != m_drawing)
        return close(); // undone, or the joint is gone
    m_step = joint[u"feature"_s].toString();
    m_panel->follow(joint);
    m_asked.clear();
    request();
}

/** Asks for the ghost of what the panel says now, once for each change. */
void InterfaceMode::request() {
    const auto drawn = readSketch(m_host.project, m_drawing);
    m_hasShape = drawn && !drawn->regions.empty();
    m_panel->warn(m_hasShape ? QString() : tr("Draw the shape of the join")); // S1
    if (!m_hasShape) {
        m_asked.clear();
        m_ghost.clear();
        m_panel->refuse({});
        return m_panel->setAcceptable(false);
    }
    auto args = m_panel->arguments();
    args.insert(m_step.isEmpty() ? u"sketch"_s : u"feature"_s, m_step.isEmpty() ? m_drawing : m_step);
    const auto asked = QJsonDocument(args).toJson(QJsonDocument::Compact);
    if (asked == m_asked)
        return;
    m_asked = asked;
    m_ghost.request(m_step.isEmpty() ? u"add_interface"_s : u"edit_interface"_s, args);
}

// trace: R-SKT-045.C8
void InterfaceMode::ghostChanged() {
    m_host.viewport.update();
    if (!isInUse() || !m_hasShape || !m_ghost.isCurrent())
        return;
    m_panel->refuse(m_ghost.reason());
    m_panel->setAcceptable(!m_ghost.blocks());
    if (m_isAccepted)
        apply();
}

/** OK, or Finish sketch: adds the shape and its cut when the ghost says that both are possible. */
void InterfaceMode::accept() {
    if (!isInUse())
        return;
    if (!m_hasShape && m_sketch.sketch()) // Enter in a field, while there is nothing to add
        return;
    if (!m_hasShape || (!m_step.isEmpty() && !m_isEdited)) // left empty, or both parts follow the sketch by themselves
        return goBack();
    if (!m_panel->enter()) {
        m_isAccepted = false;
        return;
    }
    m_isAccepted = true;
    request();
    if (m_isAccepted && m_ghost.isCurrent())
        apply();
}

void InterfaceMode::apply() {
    m_isAccepted = false;
    if (m_ghost.blocks()) {
        if (m_host.workspaces.workspace() != WorkspaceSwitch::Model)
            close(); // left by a click on another tab
        return;
    }
    auto args = m_panel->arguments();
    args.insert(m_step.isEmpty() ? u"sketch"_s : u"feature"_s, m_step.isEmpty() ? m_drawing : m_step);
    const auto type = m_step.isEmpty() ? u"add_interface"_s : u"edit_interface"_s;
    m_isApplying = true; // the change is not one to follow
    const bool isDone = m_host.project.execute(commandText(type, args, newId()));
    m_isApplying = false;
    if (isDone)
        return goBack();
    m_panel->refuse(m_host.project.problem());
}

void InterfaceMode::cancel() {
    const auto made = m_step.isEmpty() ? m_made : QString();
    goBack();
    if (!made.isEmpty() && readSketch(m_host.project, made)) // an empty one is gone already
        m_host.project.execute(commandText(u"delete_feature"_s, {{u"feature"_s, made}}, newId()));
}

/** Closes the panel and the sketch, and shows Assembly again when it began there. */
void InterfaceMode::goBack() {
    const bool toAssembly = m_isFromAssembly && m_host.workspaces.workspace() == WorkspaceSwitch::Model;
    close();
    m_sketch.finish();
    if (toAssembly)
        m_host.workspaces.go(WorkspaceSwitch::Assembly);
}

void InterfaceMode::close() {
    m_drawing.clear();
    m_step.clear();
    m_made.clear();
    m_asked.clear();
    m_isAccepted = m_isFromAssembly = false;
    m_ghost.clear();
    m_panel->hide();
    if (std::exchange(m_openedProperties, false))
        m_host.openProperties(false);
    m_host.viewport.update();
    announce();
}

std::optional<QString> InterfaceMode::hint() const {
    if (!isInUse())
        return {};
    return tr("The sketch is finished. Change the depth or the fit, and OK adds both sides · Esc leaves it out");
}

void InterfaceMode::projectStarted() {
    if (isInUse())
        close();
}

void InterfaceMode::workspaceLeft() {
    if (isInUse() && !m_isAccepted)
        close();
}

void InterfaceMode::draw(render::View &view, const ViewColours &colours) {
    if (isInUse())
        m_ghost.draw(view, colours);
}
