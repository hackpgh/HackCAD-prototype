#include "make_it_move.h"

#include "assembly_work.h"
#include "body_processes.h"
#include "mate_mode.h"
#include "model_tree.h"
#include "project.h"
#include "properties_name.h"
#include "screen_part.h"
#include "selection.h"
#include "sketch_command.h"
#include "sketch_mode.h"
#include "sketch_part.h"
#include "tool_register.h"
#include "workspace_mode.h"
#include "workspace_tabs.h"

#include <QBoxLayout>
#include <QJsonObject>
#include <QStringList>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

MakeItMove::MakeItMove(const ModeHost &host, AssemblyWork &work, MateMode &mates, QObject *parent)
    : QObject(parent), m_project(host.project), m_selection(host.selection), m_tools(host.tools), m_tree(host.tree), m_workspaces(host.workspaces),
      m_sketch(&host.modes.find<SketchPart>()->mode()), m_work(work), m_mates(mates), m_button(new QPushButton(tr("Make it move"))) {
    nameScreenPart(*m_button, "SCR-ASM-01.E7"_L1, tr("Make it move"));
    m_button->setToolTip(tr("Goes to Assembly and joins this part to another, so that it slides, turns or stays with it"));
    m_button->hide();
    insertUnder(host.properties, u"processOfBody", *m_button);
    connect(m_button, &QPushButton::clicked, this, [this] { start(chosen()); });
    connect(&m_tree, &ModelTree::makeItMoveWanted, this, &MakeItMove::start);
    connect(&m_project, &Project::changed, this, &MakeItMove::refresh);
    connect(&m_selection, &Selection::changed, this, &MakeItMove::refresh);
    connect(&m_tree, &ModelTree::chosenChanged, this, &MakeItMove::refresh);
    connect(m_sketch, &SketchMode::changed, this, &MakeItMove::refresh);
    connect(&m_tools, &ToolRegister::activeChanged, this, &MakeItMove::refresh);
    connect(&m_workspaces, &WorkspaceSwitch::shown, this, &MakeItMove::refresh);
}

/** The part with this ID, or the one that a step belongs to. */
QString MakeItMove::partOf(const QString &id) const {
    for (const auto &part : m_project.parts())
        if (part.id == id || std::ranges::any_of(part.features, [&](const auto &step) { return step.id == id; }))
            return part.id;
    return {};
}

/** The part chosen in the tree, else the one whose body is selected alone. */
QString MakeItMove::chosen() const {
    if (!m_tree.chosenPart().isEmpty())
        return m_tree.chosenPart();
    const auto &items = m_selection.items();
    const auto id = items.size() == 1 && items.front().kind == render::Kind::body ? QString::fromStdString(items.front().body) : QString();
    return m_tree.processes().find(id) ? partOf(id) : QString(); // only of a body, not of a sketch
}

void MakeItMove::refresh() {
    if (m_button)
        m_button->setVisible(m_workspaces.workspace() == WorkspaceSwitch::Model && m_tools.active().isEmpty() && !m_sketch->sketch() && !chosen().isEmpty());
}

bool MakeItMove::start(const QString &id) {
    const auto part = partOf(id);
    if (part.isEmpty())
        return false;
    m_workspaces.go(WorkspaceSwitch::Assembly);
    if (!m_work.isShown())
        return false;
    const auto placed = [&]() -> QString {
        const auto found = std::ranges::find_if(m_work.list().places, [&](const auto &one) { return one.source == part; });
        return found == m_work.list().places.end() ? QString() : found->path;
    };
    if (placed().isEmpty()) {
        QStringList wanted;
        if (m_work.list().instances.isEmpty())
            for (const auto &one : m_work.list().sources)
                if (one.part != part)
                    wanted << one.part; // before it, as the first one placed stays still
        wanted << part;
        const auto group = newId();
        for (const auto &one : std::as_const(wanted))
            if (!m_work.run(u"insert_instance"_s, {{"part"_L1, one}}, group))
                return false;
    }
    const auto path = placed();
    if (path.isEmpty())
        return false;
    m_work.openGroup(AssemblyList::parentOf(path));
    m_mates.open(path);
    return true;
}
