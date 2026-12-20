#include "condition_row.h"

#include "interface_scale.h"
#include "new_parameter_dialog.h"
#include "parameters.h"
#include "project.h"
#include "sketch_command.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QJsonObject>
#include <QLabel>
#include <QPointer>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QToolTip>
#include <QVBoxLayout>

#include <optional>

using namespace Qt::StringLiterals;

namespace {

constexpr int PARAMETER = Qt::UserRole, VALUE = Qt::UserRole + 1, NEW = Qt::UserRole + 2;

/** The yes/no parameters that a feature of this part can depend on: those of the project and those of the part. */
QList<ParameterShown> yesNoOf(const Project &project, const QString &part) {
    QList<ParameterShown> found;
    for (const auto &parameter : readParameters(project))
        if (parameter.kind == QLatin1StringView("yes_no") && (parameter.scope == PROJECT_SCOPE || (!part.isEmpty() && parameter.scope == part)))
            found << parameter;
    return found;
}

} // namespace

void ConditionList::showPopup() {
    m_fill();
    QComboBox::showPopup();
}

ConditionRow::ConditionRow(Project &project, QWidget *parent)
    : QWidget(parent), m_project(project), m_list(new ConditionList([this] { fill(); })), m_off(new QLabel(tr("Off at the moment"))) {
    setObjectName(u"conditionRow"_s);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 6);
    auto *line = new QFrame;
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    layout->addWidget(line);
    m_off->setForegroundRole(QPalette::PlaceholderText);
    m_off->setWordWrap(true);
    m_off->hide();
    m_off->setObjectName(u"conditionOff"_s); // S2
    m_off->setAccessibleName(tr("Off at the moment"));
    layout->addWidget(m_off);
    m_row = new QWidget;
    m_row->setAccessibleName(tr("Condition"));
    auto *across = new QHBoxLayout(m_row);
    across->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*across, 6);
    auto *name = new QLabel(tr("Only when:"));
    name->setBuddy(m_list);
    name->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred); // the dropdown gives way, not the words
    m_list->setObjectName(u"condition"_s);
    m_list->setMinimumContentsLength(4);
    m_list->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon); // a narrow panel: a long choice ends in "…"
    m_list->setAccessibleName(tr("Only when"));
    m_list->setToolTip(tr("Build this step only while a yes/no parameter has this value"));
    across->addWidget(name);
    across->addWidget(m_list, 1);
    layout->addWidget(m_row);
    connect(m_list, &QComboBox::activated, this, &ConditionRow::picked);
    connect(&m_project, &Project::changed, this, [this] { // a value set in the Parameters panel turns it off or on
        if (isVisible())
            showOff();
    });
}

void ConditionRow::showCondition(const std::optional<ConditionChoice> &condition, const QString &part) {
    m_chosen = condition;
    m_part = part;
    fill();
}

/** Fills the list with the parameters of the moment, on the condition that is chosen. */
// Every panel has a Condition row; only the one on the screen has the name of the element, E1.
void ConditionRow::showEvent(QShowEvent *event) {
    m_row->setObjectName(u"SCR-PARAM-04.E1"_s);
    QWidget::showEvent(event);
}

void ConditionRow::hideEvent(QHideEvent *event) {
    m_row->setObjectName({});
    QWidget::hideEvent(event);
}

void ConditionRow::fill() {
    const QSignalBlocker quiet(m_list);
    m_list->clear();
    m_list->addItem(tr("Always"));
    int at = 0;
    for (const auto &parameter : yesNoOf(m_project, m_part))
        for (const bool value : {true, false}) {
            m_list->addItem(value ? tr("%1 = yes").arg(parameter.name) : tr("%1 = no").arg(parameter.name));
            m_list->setItemData(m_list->count() - 1, parameter.id, PARAMETER);
            m_list->setItemData(m_list->count() - 1, value, VALUE);
            if (m_chosen && m_chosen->parameter == parameter.id && m_chosen->value == value)
                at = m_list->count() - 1;
        }
    m_list->insertSeparator(m_list->count());
    m_list->addItem(tr("New yes/no parameter…"));
    m_list->setItemData(m_list->count() - 1, true, NEW);
    m_list->setCurrentIndex(at);
    showOff();
}

void ConditionRow::picked(int index) {
    if (!m_list->itemData(index, NEW).toBool()) {
        const auto parameter = m_list->itemData(index, PARAMETER).toString();
        std::optional<ConditionChoice> choice;
        if (!parameter.isEmpty())
            choice = ConditionChoice{.parameter = parameter, .value = m_list->itemData(index, VALUE).toBool()};
        if (choice == m_chosen)
            return;
        m_chosen = choice;
        showOff();
        emit changed();
        return;
    }
    // E2: a name with DLG-PARAM-01, and a parameter of the project with Yes.
    const QPointer<ConditionRow> here(this);
    const auto given = askForName(m_project, {.label = tr("condition"), .formula = u"yes"_s, .shown = tr("yes"), .kind = u"yes_no"_s, .count = 1},
                                  *m_list);
    if (!here)
        return;
    const auto idOf = [this](const QString &name) {
        for (const auto &parameter : yesNoOf(m_project, m_part))
            if (parameter.name == name)
                return parameter.id;
        return QString();
    };
    QString id;
    if (given && !given->isThere &&
        m_project.execute(commandText(u"add_parameter"_s, {{u"name"_s, given->name}, {u"formula"_s, u"yes"_s}}, newId())))
        id = idOf(given->name);
    else if (given && given->isThere && (id = idOf(given->name)).isEmpty())
        QToolTip::showText(m_list->mapToGlobal(m_list->rect().bottomLeft()), tr("%1 is not a yes/no parameter").arg(given->name), m_list);
    else if (given && !given->isThere)
        QToolTip::showText(m_list->mapToGlobal(m_list->rect().bottomLeft()), m_project.problem(), m_list);
    if (!id.isEmpty() && ConditionChoice{.parameter = id, .value = true} != m_chosen) {
        m_chosen = ConditionChoice{.parameter = id, .value = true};
        fill();
        emit changed();
        return;
    }
    fill(); // cancelled: the condition that was chosen before
}

bool ConditionRow::isMet() const {
    if (!m_chosen)
        return true;
    for (const auto &parameter : readParameters(m_project))
        if (parameter.id == m_chosen->parameter)
            return (parameter.result.shown == QLatin1StringView("yes")) == m_chosen->value;
    return false;
}

void ConditionRow::showOff() { m_off->setVisible(!isMet()); }
