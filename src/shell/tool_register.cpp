#include "tool_register.h"

#include "pictures.h"
#include "tool_words.h"

#include <QAction>
#include <QSignalBlocker>

#include <algorithm>
#include <functional>
#include <string>
#include <utility>

namespace {

/** Asks for one of the things that a tool can use. */
QString askFor(ToolRegister::Uses uses) {
    if (uses & ToolRegister::Edge)
        return uses & ToolRegister::Face ? ToolRegister::tr("Select a face or an edge first") : ToolRegister::tr("Select an edge first");
    if (uses & ToolRegister::FlatFace)
        return uses & ToolRegister::RoundFace ? ToolRegister::tr("Select a face first") : ToolRegister::tr("Select a flat face first");
    if (uses & ToolRegister::RoundFace)
        return ToolRegister::tr("Select a round face first");
    if (uses & ToolRegister::Body)
        return ToolRegister::tr("Select a body first");
    if (uses & ToolRegister::Sketch)
        return ToolRegister::tr("Select a sketch first");
    if (uses & ToolRegister::Vertex)
        return ToolRegister::tr("Select a corner first");
    return ToolRegister::tr("Click beside the model first, so that nothing is selected");
}

/** Whether the item of a body in the selection is a sketch: the selection holds a sketch as a body with its ID (R-SKT-047 C1). */
bool isSketch(const Project &project, const std::string &id) {
    return std::ranges::any_of(project.parts(), [&](const Project::Part &part) {
        return std::ranges::any_of(part.features, [&](const Project::Feature &feature) {
            return feature.type == QLatin1String("sketch") && feature.id.toStdString() == id;
        });
    });
}

} // namespace

ToolRegister::ToolRegister(Project &project, const ProjectTypes &types, Selection &selection, QObject *parent)
    : QObject(parent), m_project(project), m_types(types), m_selection(selection) {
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
            case render::Kind::body: selected |= isSketch(m_project, item.body) ? Sketch : Body; break; // R-SKT-047 C1
            }
        }
        m_selected = selected ? selected : Uses(Nothing);
        readSelection();
    };
    connect(&selection, &Selection::changed, this, read);
    connect(&project, &Project::bodiesChanged, this, read); // a face may have become round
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
            if (tool.action)
                continue;
            const auto words = wordsOf(id);
            tool.uses = words.uses;
            tool.asks = words.asks;
            tool.action = makeAction(id);
            tool.action->setShortcut(words.key);
            if (!words.picture.isEmpty())
                tool.action->setIcon(pictureIcon(words.picture)); // for menus; the toolbar draws its own (R-TYPE-012 C1)
        }
    };
    take(m_types.common());
    for (const auto &type : m_types.types())
        take(type.tools);
    for (const auto &set : m_types.toolSets())
        take(set.tools);
    readSelection();
}

QAction *ToolRegister::makeAction(const QString &id) {
    auto *action = new QAction(this);
    action->setObjectName(QStringLiteral("tool-") + id);
    action->setMenuRole(QAction::NoRole);
    action->setCheckable(true);
    connect(action, &QAction::toggled, this, [this, id](bool on) { toggle(id, on); });
    return action;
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
    // A tool may be called by what it does to flat faces (ToolWords::onFlatFaces).
    const auto onFlatFaces = m_selected == FlatFace ? wordsOf(id).onFlatFaces : QString();
    auto name = onFlatFaces.isEmpty() ? tool.name : onFlatFaces;
    tool.action->setIconText(name);
    tool.action->setText(name.replace(QLatin1Char('&'), QLatin1String("&&")));
    const bool free = heldFor(id).isEmpty();
    if (const auto key = m_held.isEmpty() ? QKeySequence(wordsOf(id).key) : QKeySequence(); m_free.contains(id) && tool.action->shortcut() != key)
        tool.action->setShortcut(key); // the keys inside a sketch are the sketch's, such as Shift+M for Midpoint (UXR-SHELL-003 C2)
    tool.action->setEnabled(tool.start && free && (canUse(tool) || id == m_active));
    tool.action->setToolTip(!tool.start      ? tr("%1 comes in a later version").arg(tool.action->iconText())
                            : free && canUse(tool) ? (needs(id).isEmpty() ? tool.action->iconText() : needs(id))
                                           : whyNot(id));
}

void ToolRegister::add(const QString &id, const QString &name, Uses uses) {
    auto &tool = m_tools[id];
    tool = {name, uses, uses & Nothing ? Uses() : uses, makeAction(id), {}, {}};
    m_added << id;
    showTool(id);
    emit changed();
}

void ToolRegister::build(const QString &id, std::function<void()> start, std::function<void()> end, const QObject *owner) {
    const auto found = m_tools.find(id);
    Q_ASSERT(found != m_tools.end() && start);
    found->start = std::move(start);
    found->end = std::move(end);
    if (owner)
        connect(owner, &QObject::destroyed, this, [this, id] { forget(id); });
    showTool(id);
    emit changed();
}

/** The owner of a tool is gone, and often a whole window with it. So this tells nobody: they may be half deleted. */
void ToolRegister::forget(const QString &id) {
    auto &tool = m_tools[id];
    tool.start = tool.end = {};
    if (m_active == id)
        m_active.clear();
    m_held.clear(); // what held the tools was its mode
    m_heldOnes.remove(id);
    const QSignalBlocker quiet(tool.action);
    tool.action->setChecked(false);
    showTool(id);
}

void ToolRegister::hold(const QString &why) {
    if (why == m_held)
        return;
    if (!why.isEmpty())
        endActive();
    m_held = why;
    readSelection();
    emit changed();
}

void ToolRegister::holdOne(const QString &id, const QString &why) {
    if (why == m_heldOnes.value(id))
        return;
    if (!why.isEmpty() && m_active == id)
        endActive();
    if (why.isEmpty())
        m_heldOnes.remove(id);
    else
        m_heldOnes.insert(id, why);
    readSelection();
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
    take(m_types.common()); // first in every type (R-TYPE-017 C3); its own come after, so a narrow bar moves those into "More" first (C4)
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
    if (found == m_tools.cend())
        return {};
    if (const auto held = heldFor(id); !held.isEmpty())
        return held;
    return canUse(*found) ? QString() : askFor(found->uses);
}

QString ToolRegister::needs(const QString &id) const {
    const auto found = m_tools.constFind(id);
    if (found == m_tools.cend() || !found->asks || (m_selected & found->uses & ~Uses(Nothing)))
        return {};
    return askFor(found->asks);
}

bool ToolRegister::isBuilt(const QString &id) const {
    const auto found = m_tools.constFind(id);
    return found != m_tools.cend() && found->start;
}

void ToolRegister::start(const QString &id) {
    if (!isBuilt(id) || !heldFor(id).isEmpty())
        return;
    if (!whyNot(id).isEmpty())
        m_selection.clear();
    m_tools[id].action->setChecked(true); // nothing more when it is the active one already
}

QList<ToolRegister::Group> ToolRegister::groups() const {
    QHash<QString, int> types; // how many built-in types have a tool
    QSet<QString> ofSets;
    for (const auto &type : m_types.types())
        if (type.basedOn == type.id)
            for (const auto &tool : type.tools)
                ++types[tool.id];
    for (const auto &set : m_types.toolSets())
        for (const auto &tool : set.tools)
            ofSets << tool.id;

    Group common{tr("All crafts"), {}};
    QList<Group> crafts;
    QSet<QString> listed;
    for (const auto &tool : m_types.common()) { // they begin All crafts (R-TYPE-017 C5)
        common.tools << tool.id;
        listed << tool.id;
    }
    const auto take = [&](const QString &name, const QList<ProjectTypes::Named> &tools) {
        Group craft{name, {}};
        for (const auto &tool : tools) {
            if (listed.contains(tool.id))
                continue;
            listed << tool.id;
            (types[tool.id] > 1 && !ofSets.contains(tool.id) ? common : craft).tools << tool.id;
        }
        if (!craft.tools.isEmpty())
            crafts << craft;
    };
    for (const auto &type : m_types.types())
        take(type.name, type.tools);
    for (const auto &set : m_types.toolSets())
        take(set.name, set.tools);
    common.tools << m_added;
    crafts.prepend(common);
    return crafts;
}

void ToolRegister::toggle(const QString &id, bool on) {
    if (!on) {
        if (id == m_active)
            endActive(); // a second click on its button
        return;
    }
    if (!m_anywhere.contains(id))
        emit modelWanted(); // which may end the active tool, but never this one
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
