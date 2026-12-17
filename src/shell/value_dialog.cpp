#include "value_dialog.h"

#include "cards.h"
#include "interface_scale.h"
#include "name_list.h"
#include "popups.h"
#include "project.h"
#include "screen_part.h"
#include "sketch_command.h"
#include "value_field.h"

#include <QCoreApplication>
#include <QDialog>
#include <QEvent>
#include <QHBoxLayout>
#include <QJsonObject>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include <algorithm>
#include <optional>

namespace {

class ValueDialog : public QDialog {
    Q_DECLARE_TR_FUNCTIONS(ValueDialog)
public:
    ValueDialog(Project &project, const ValueToChange &value, QWidget &parent)
        : QDialog(parent.window()), m_value(value), m_field(new ValueField(project, value.kind)) {
        setObjectName(QStringLiteral("valueDialog"));
        setWindowTitle(value.title);
        setModal(true);
        auto *layout = new QVBoxLayout(this);
        setScaledMargins(*layout, 14);
        setScaledSpacing(*layout, 10);
        auto *label = new QLabel(value.title);
        label->setTextFormat(Qt::PlainText);
        label->setWordWrap(true);
        auto bold = label->font();
        bold.setBold(true);
        label->setFont(bold);
        m_field->setObjectName(QStringLiteral("value"));
        m_field->setOwner(value.owner, value.field);
        m_field->setLabel(value.title);
        m_field->setFormula(value.formula);
        layout->addWidget(label);
        layout->addWidget(m_field);
        if (!value.note.isEmpty()) {
            auto *note = quietLabel(value.note);
            note->setObjectName(QStringLiteral("valueNote"));
            note->setWordWrap(true);
            layout->addWidget(note);
        }
        auto *cancel = new QPushButton(tr("Cancel")), *ok = new QPushButton(tr("OK"));
        cancel->setAutoDefault(false);
        ok->setDefault(true);
        auto *row = new QHBoxLayout;
        row->addStretch();
        row->addWidget(cancel);
        row->addWidget(ok);
        layout->addLayout(row);
        setScaledMinimumWidth(*this, 340);
        makeRoomToHit(*this);
        fitWhenScaled(*this, [this] { return naturalSize(*this); });
        closeOnEscape(*this, *m_field);
        m_field->setFocus();
        m_field->line()->selectAll();
        connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
        connect(ok, &QPushButton::clicked, this, [this] {
            if (m_field->enter())
                accept();
        });
        connect(m_field, &ValueField::entered, this, &QDialog::accept);
        connect(m_field, &ValueField::formulaChanged, this, [this](const QString &formula) {
            if (const auto reason = m_value.apply(formula, m_field->create()); !reason.isEmpty())
                m_field->refuse(reason);
        });
    }

    void reject() override {
        m_field->blockSignals(true); // what was typed is not used when the line loses the focus
        QDialog::reject();
    }

private:
    ValueToChange m_value;
    ValueField *m_field;
};

} // namespace

void closeOnEscape(QDialog &dialog, ValueField &field) {
    /** Takes Esc before the field does, which would only put its value back. */
    class Escape : public QObject {
    public:
        Escape(QDialog &of, ValueField &from) : QObject(&from), m_dialog(of), m_names(from.findChild<NameList *>()) { from.line()->installEventFilter(this); }

    protected:
        bool eventFilter(QObject *object, QEvent *event) override {
            if (event->type() != QEvent::KeyPress || static_cast<QKeyEvent *>(event)->key() != Qt::Key_Escape || m_names->isVisible())
                return QObject::eventFilter(object, event);
            m_dialog.reject();
            return true;
        }

    private:
        QDialog &m_dialog;
        NameList *m_names;
    };
    new Escape(dialog, field);
}

void askForValue(Project &project, const ValueToChange &value, QWidget &parent, const QRect &place) {
    ValueDialog dialog(project, value, parent);
    dialog.move(pointBelow(parent, dialog.size(), place));
    dialog.exec();
}

std::optional<ValueToChange> parameterToChange(Project &project, const QString &id) {
    const auto all = readParameters(project);
    const auto found = std::find_if(all.begin(), all.end(), [&](const auto &one) { return one.id == id; });
    if (found == all.end())
        return {};
    const auto count = found->uses.size();
    ValueToChange value;
    value.title = found->name;
    value.note = count < 2 ? QString() : ValueField::tr("Changes all %1 places where it is used").arg(count);
    value.formula = found->text;
    value.kind = found->kind;
    value.owner = id;
    value.apply = [&project, id](const QString &formula, const QList<NewParameter> &create) {
        QJsonObject arguments{{QStringLiteral("parameter"), id}, {QStringLiteral("formula"), formula}};
        if (!create.isEmpty())
            arguments[QStringLiteral("create")] = createArgument(create);
        return project.execute(commandText(QStringLiteral("edit_parameter"), arguments, {})) ? QString() : project.problem();
    };
    return value;
}

void changeParameter(Project &project, const QString &id, QWidget &parent, const QRect &place) {
    if (const auto value = parameterToChange(project, id))
        askForValue(project, *value, parent, place);
}

void changeParameter(Project &project, const QString &name, const QString &owner, QWidget &beside) {
    for (const auto &one : namesFor(project, owner))
        if (one.name == name) {
            const auto id = one.value.id;
            return changeParameter(project, id, beside, onScreen(beside));
        }
}
