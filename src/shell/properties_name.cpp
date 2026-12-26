#include "properties_name.h"

#include "model_tree.h"
#include "name_field.h"
#include "project.h"
#include "selection.h"
#include "sketch_mode.h"
#include "tool_register.h"
#include "workspace_mode.h"

#include <QBoxLayout>

PropertiesName::PropertiesName(const ModeHost &host, const SketchMode &sketch)
    : QObject(&host.owner), m_project(host.project), m_selection(host.selection), m_tools(host.tools), m_tree(host.tree), m_sketch(sketch) {
    m_field = new NameField([this](const QString &name) { return m_id.isEmpty() ? QString() : renameIn(m_project, m_id, name); },
                            host.properties.parentWidget());
    m_field->hide();
    host.properties.insertWidget(0, m_field); // above the heading, the Corners panel and the Constraints of an open sketch
    connect(&m_project, &Project::changed, this, &PropertiesName::refresh);
    connect(&m_selection, &Selection::changed, this, &PropertiesName::refresh);
    connect(&m_tree, &ModelTree::chosenChanged, this, &PropertiesName::refresh);
    connect(&m_sketch, &SketchMode::changed, this, &PropertiesName::refresh);
    connect(&m_tools, &ToolRegister::activeChanged, this, &PropertiesName::refresh);
    refresh();
}

PropertiesName::~PropertiesName() { delete m_field; }

/** The open sketch; else, while no tool is active, the part chosen alone in the tree or the one step or sketch selected (C1, C4). */
QString PropertiesName::target() const {
    if (const auto &open = m_sketch.sketch())
        return open->id;
    if (m_isOther && m_isOther())
        return {};
    if (!m_tools.active().isEmpty())
        return {};
    if (!m_tree.chosenPart().isEmpty())
        return m_tree.chosenPart();
    const auto &items = m_selection.items();
    if (items.size() != 1 || items.front().kind != render::Kind::body)
        return {};
    return QString::fromStdString(items.front().body);
}

/** The name of a part or a feature; none when the project has no such thing. */
QString PropertiesName::nameOf(const QString &id) const {
    for (const auto &part : m_project.parts()) {
        if (part.id == id)
            return part.name;
        for (const auto &feature : part.features)
            if (feature.id == id)
                return feature.name;
    }
    return {};
}

void PropertiesName::refresh() {
    if (!m_field)
        return;
    auto id = target();
    const auto name = id.isEmpty() ? QString() : nameOf(id);
    if (name.isEmpty())
        id.clear();
    const bool another = id != m_id;
    m_id = id;
    if (!id.isEmpty())
        m_field->showName(name, another);
    else if (another)
        m_field->cancel();
    m_field->setVisible(!id.isEmpty());
}
