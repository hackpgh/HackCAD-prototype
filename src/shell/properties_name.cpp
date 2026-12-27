#include "properties_name.h"

#include "body_processes.h"
#include "interface_scale.h"
#include "model_tree.h"
#include "name_field.h"
#include "process_chips.h"
#include "project.h"
#include "selection.h"
#include "sketch_mode.h"
#include "tool_register.h"
#include "workspace_mode.h"

#include <QBoxLayout>
#include <QLabel>

#include <algorithm>

namespace {

/** The object name of the row with the process, under which the lines about a body stand. */
const QString PROCESS_LINE = QStringLiteral("processOfBody");

} // namespace

void insertUnder(QBoxLayout &properties, QStringView above, QWidget &widget) {
    int row = 0;
    while (row < properties.count() && !(properties.itemAt(row)->widget() && properties.itemAt(row)->widget()->objectName() == above))
        ++row;
    properties.insertWidget(std::min(row + 1, properties.count()), &widget);
}

void putUnderProcess(QBoxLayout &properties, QLabel &line, const QString &name, const QString &accessibleName) {
    line.setObjectName(name);
    line.setAccessibleName(accessibleName);
    line.setWordWrap(true);
    line.hide();
    whenScaled(line, [&line] { line.setContentsMargins(scaled(8), 0, scaled(8), scaled(4)); });
    insertUnder(properties, PROCESS_LINE, line);
}

PropertiesName::PropertiesName(const ModeHost &host, const SketchMode &sketch)
    : QObject(&host.owner), m_project(host.project), m_selection(host.selection), m_tools(host.tools), m_tree(host.tree), m_sketch(sketch) {
    m_field = new NameField([this](const QString &name) { return m_id.isEmpty() ? QString() : renameIn(m_project, m_id, name); },
                            host.properties.parentWidget());
    m_field->hide();
    host.properties.insertWidget(0, m_field); // above the heading, the Corners panel and the Constraints of an open sketch
    m_process = new QWidget(host.properties.parentWidget());
    m_process->setObjectName(PROCESS_LINE);
    auto *row = new QHBoxLayout(m_process);
    setScaledMargins(*row, 8, 2, 8, 2);
    setScaledSpacing(*row, 8);
    m_chip = new ProcessChip;
    m_chip->setFocusPolicy(Qt::StrongFocus);
    row->addWidget(new QLabel(tr("Process:")));
    row->addWidget(m_chip);
    row->addStretch(1);
    m_process->hide();
    host.properties.insertWidget(1, m_process);
    connect(m_chip, &ProcessChip::clicked, this, [this] { m_tree.processes().openMenu(*m_chip); });
    connect(&m_tree.processes(), &BodyProcesses::changed, this, &PropertiesName::showProcess);
    connect(&m_project, &Project::changed, this, &PropertiesName::refresh);
    connect(&m_selection, &Selection::changed, this, &PropertiesName::refresh);
    connect(&m_tree, &ModelTree::chosenChanged, this, &PropertiesName::refresh);
    connect(&m_sketch, &SketchMode::changed, this, &PropertiesName::refresh);
    connect(&m_tools, &ToolRegister::activeChanged, this, &PropertiesName::refresh);
    refresh();
}

PropertiesName::~PropertiesName() {
    delete m_field;
    delete m_process;
}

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

/** The chip for the one body that is named, while no sketch is open. */
void PropertiesName::showProcess() {
    if (!m_process)
        return;
    const auto *body = m_tree.processes().find(m_id);
    if (body)
        m_chip->showProcess(body->id, body->process);
    m_process->setVisible(body != nullptr);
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
    showProcess();
}
