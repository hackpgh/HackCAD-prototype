#include "tool_register.h"

#include <QAction>
#include <QSignalBlocker>

#include <algorithm>
#include <utility>

namespace {

/** What the tools can work on. All others of the project types start without a selection, or with bodies. */
ToolRegister::Uses usesOf(const QString &id) {
    static const QHash<QString, ToolRegister::Uses> uses{
        {QStringLiteral("sketch"), ToolRegister::Nothing | ToolRegister::FlatFace},
        {QStringLiteral("extrude"), ToolRegister::Nothing | ToolRegister::FlatFace},
        {QStringLiteral("hole"), ToolRegister::Nothing | ToolRegister::FlatFace},
        {QStringLiteral("edges"), ToolRegister::Nothing | ToolRegister::Face | ToolRegister::Edge},
    };
    return uses.value(id, ToolRegister::Nothing | ToolRegister::Body);
}

} // namespace

ToolRegister::ToolRegister(Project &project, const ProjectTypes &types, Selection &selection, QObject *parent)
    : QObject(parent), m_project(project), m_types(types) {
    const auto read = [this, &selection] {
        Uses selected;
        for (const auto &item : selection.items()) {
            switch (item.kind) {
            case render::Kind::face: {
                const auto face = m_project.measureFace(QString::fromStdString(item.body), item.number);
                selected |= face && face->flat ? FlatFace : RoundFace;
                break;
            }
            case render::Kind::edge: selected |= Edge; break;
            case render::Kind::vertex: selected |= Vertex; break;
            case render::Kind::body: selected |= Body; break;
            }
        }
        m_selected = selected ? selected : Uses(Nothing);
        readSelection();
    };
    connect(&selection, &Selection::changed, this, read);
    connect(&project, &Project::featuresChanged, this, read); // a face may have become round
    connect(&project, &Project::opened, this, &ToolRegister::endActive);
    connect(&project, &Project::changed, this, &ToolRegister::changed); // another type or other tool sets
    connect(&types, &ProjectTypes::changed, this, &ToolRegister::readTypes);
    readTypes();
}

/** Lists the tools of all types and tool sets. Tools that are there keep their action, because others hold it. */
void ToolRegister::readTypes() {
    const auto take = [this](const QList<ProjectTypes::Named> &tools) {
        for (const auto &[id, name] : tools) {
            auto &tool = m_tools[id];
            tool.name = name;
            tool.uses = usesOf(id);
            if (!tool.action) {
                tool.action = new QAction(this);
                tool.action->setObjectName(QStringLiteral("tool-") + id);
                tool.action->setMenuRole(QAction::NoRole);
                tool.action->setCheckable(true);
                connect(tool.action, &QAction::toggled, this, [this, id = id](bool on) { toggle(id, on); });
            }
        }
    };
    for (const auto &type : m_types.types())
        take(type.tools);
    for (const auto *id : {"motion", "electronics", "cnc", "print3d", "casting"})
        if (const auto *set = m_types.toolSet(QString::fromLatin1(id)))
            take(set->tools);
    readSelection();
}

/** Shows for all tools whether they can use the selection. */
void ToolRegister::readSelection() {
    for (auto it = m_tools.cbegin(); it != m_tools.cend(); ++it)
        showTool(it.key());
    emit changed();
}

bool ToolRegister::canUse(const Tool &tool) const { return (m_selected & ~tool.uses).toInt() == 0; }

void ToolRegister::showTool(const QString &id) {
    const auto &tool = m_tools[id];
    // Extrude is called by what it does to a face.
    auto name = id == QLatin1String("extrude") && m_selected == FlatFace ? tr("Push-pull") : tool.name;
    tool.action->setIconText(name);
    tool.action->setText(name.replace(QLatin1Char('&'), QLatin1String("&&")));
    tool.action->setEnabled(tool.start && (canUse(tool) || id == m_active));
    tool.action->setToolTip(!tool.start      ? tr("%1 comes in a later version").arg(tool.action->iconText())
                            : canUse(tool) ? tool.action->iconText()
                                           : whyNot(id));
}

void ToolRegister::add(const QString &id, const QString &name, Uses uses) {
    auto &tool = m_tools[id];
    tool = {name, uses, new QAction(this), {}, {}};
    tool.action->setObjectName(QStringLiteral("tool-") + id);
    tool.action->setCheckable(true);
    connect(tool.action, &QAction::toggled, this, [this, id](bool on) { toggle(id, on); });
    m_added << id;
    showTool(id);
    emit changed();
}

void ToolRegister::build(const QString &id, std::function<void()> start, std::function<void()> end) {
    const auto found = m_tools.find(id);
    Q_ASSERT(found != m_tools.end() && start);
    found->start = std::move(start);
    found->end = std::move(end);
    showTool(id);
    emit changed();
}

QStringList ToolRegister::tools(const QString &set) const {
    QStringList ids;
    const auto take = [&ids](const QList<ProjectTypes::Named> &tools) {
        for (const auto &tool : tools)
            ids << tool.id;
    };
    if (!set.isEmpty()) {
        if (const auto *found = m_types.toolSet(set))
            take(found->tools);
        return ids;
    }
    if (const auto *type = m_types.type(m_project.usedType(m_types.profiles())))
        take(type->tools);
    return ids + m_added;
}

QStringList ToolRegister::usableTools(const QString &set) const {
    auto ids = tools(set);
    if (!m_active.isEmpty() && !ids.contains(m_active))
        ids << m_active;
    ids.removeIf([this](const QString &id) { return id != m_active && !canUse(m_tools[id]); });
    return ids;
}

QAction *ToolRegister::action(const QString &id) const {
    const auto found = m_tools.constFind(id);
    return found == m_tools.cend() ? nullptr : found->action;
}

QString ToolRegister::whyNot(const QString &id) const {
    const auto found = m_tools.constFind(id);
    if (found == m_tools.cend() || canUse(*found))
        return {};
    const auto uses = found->uses;
    if (uses & Edge)
        return uses & Face ? tr("Select a face or an edge first") : tr("Select an edge first");
    if (uses & FlatFace)
        return uses & RoundFace ? tr("Select a face first") : tr("Select a flat face first");
    if (uses & RoundFace)
        return tr("Select a round face first");
    if (uses & Body)
        return tr("Select a body first");
    if (uses & Vertex)
        return tr("Select a corner first");
    return tr("Click beside the model first, so that nothing is selected");
}

void ToolRegister::toggle(const QString &id, bool on) {
    if (!on) {
        if (id == m_active)
            endActive(); // a second click on its button
        return;
    }
    endActive();
    m_active = id;
    const auto start = m_tools[id].start; // a copy, as starting it may change the list
    emit activeChanged();
    emit changed();
    if (start)
        start();
}

void ToolRegister::endActive() {
    if (m_active.isEmpty())
        return;
    const auto id = std::exchange(m_active, {});
    const auto &tool = m_tools[id];
    {
        const QSignalBlocker quiet(tool.action);
        tool.action->setChecked(false);
    }
    if (const auto end = tool.end)
        end();
    readSelection(); // which it may no longer be able to use
    emit activeChanged();
}
