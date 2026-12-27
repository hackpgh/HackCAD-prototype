#include "length_fields.h"

#include "operation_panel_parts.h"
#include "project.h"
#include "step_edit.h"
#include "stock_facts.h"
#include "tool_panel.h"
#include "value_field.h"

#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>

#include <algorithm>

using namespace Qt::StringLiterals;

ValueField *LengthFields::add(QFormLayout &form, const QString &key, const QString &label, const QString &spoken, const QString &tip) {
    auto *field = new ValueField(m_project, u"length"_s);
    field->setLabel(spoken);
    field->line()->setAccessibleName(label);
    field->setToolTip(tip);
    QObject::connect(field, &ValueField::entered, &m_panel, &ToolPanel::accepted);
    QObject::connect(field->line(), &QLineEdit::textEdited, &m_panel, &ToolPanel::edited);
    auto *name = new QLabel(label);
    name->setBuddy(field->line());
    form.addRow(name, operation_panel::rowOf(field));
    m_rows.append({key, field});
    return field;
}

ValueField *LengthFields::field(const QString &key) const {
    const auto found = std::ranges::find(m_rows, key, &Row::key);
    return found == m_rows.end() ? nullptr : found->field;
}

void LengthFields::start(const QString &key, const QString &inches, const QString &millimetres) const {
    field(key)->setFormula(usesMillimetres(m_project) ? millimetres : inches);
}

void LengthFields::load(const QJsonObject &settings, const QJsonObject &formulas) const {
    for (const auto &row : m_rows)
        row.field->setFormula(settingText(m_project, settings, formulas, row.key));
}

bool LengthFields::enter() const {
    for (const auto &row : m_rows)
        if (!row.field->enter()) {
            row.field->line()->setFocus();
            return false;
        }
    return true;
}

void LengthFields::enterFirst() const {
    auto *line = m_rows.first().field->line();
    line->setFocus(Qt::TabFocusReason);
    line->selectAll();
}

bool LengthFields::isComplete() const {
    return std::ranges::none_of(m_rows, [](const Row &row) { return row.field->line()->text().trimmed().isEmpty() || row.field->liveFormula().isEmpty(); });
}

QJsonObject LengthFields::arguments() const {
    QJsonObject args;
    QList<NewParameter> create;
    for (const auto &row : m_rows) {
        args.insert(row.key, row.field->liveFormula());
        create.append(row.field->create());
    }
    if (!create.isEmpty())
        args.insert(u"create"_s, createArgument(create));
    return args;
}

void LengthFields::showUnfit(const QString &key) const {
    for (const auto &row : m_rows)
        row.field->showUnfit(!key.isEmpty() && row.key == key);
}
