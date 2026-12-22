#include "new_parameter_dialog.h"

#include "cards.h"
#include "interface_scale.h"
#include "popups.h"
#include "project.h"
#include "screen_part.h"
#include "theme.h"
#include "value_dialog.h"
#include "value_field.h"
#include "translations.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QCoreApplication>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include <algorithm>
#include <memory>
#include <optional>
#include <utility>

namespace {

/** What both questions have: rows, a line for what is wrong, and the buttons Create and Cancel. */
class Question : public QDialog {
    Q_DECLARE_TR_FUNCTIONS(NewParameterDialog)
public:
    explicit Question(QWidget &beside)
        : QDialog(beside.window()), m_layout(new QVBoxLayout(this)), m_problem(new QLabel), m_create(new QPushButton(tr("Create"))),
          m_buttons(new QWidget) {
        setObjectName(QStringLiteral("DLG-PARAM-01"));
        setWindowTitle(tr("New parameter"));
        setModal(true);
        setScaledMargins(*m_layout, 14);
        setScaledSpacing(*m_layout, 10);
        m_problem->setObjectName(QStringLiteral("newParameterProblem"));
        showsWordsFrom(*m_problem, WordsFrom::core);
        m_problem->setTextFormat(Qt::PlainText);
        m_problem->setWordWrap(true);
        m_problem->hide();
        auto *cancel = new QPushButton(tr("Cancel"));
        cancel->setAutoDefault(false);
        m_create->setDefault(true);
        auto *row = new QHBoxLayout(m_buttons);
        row->setContentsMargins(0, 0, 0, 0);
        row->addStretch();
        row->addWidget(cancel);
        row->addWidget(m_create);
        nameScreenPart(*m_buttons, QLatin1StringView("DLG-PARAM-01.E4"), tr("Create, or cancel"));
        connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
        connect(m_create, &QPushButton::clicked, this, [this] { create(); });
    }

protected:
    /** Adds what is below the rows. Call it at the end of the constructor. */
    void finish() {
        m_layout->addWidget(m_problem);
        m_layout->addWidget(m_buttons);
        setScaledMinimumWidth(*this, 340);
        makeRoomToHit(*this);
        fitWhenScaled(*this, [this] { return naturalSize(*this); });
    }

    void say(const QString &problem) {
        auto colours = palette();
        colours.setColor(QPalette::WindowText, wrongColour(palette()));
        m_problem->setPalette(colours);
        m_problem->setText(problem);
        m_problem->setVisible(!problem.isEmpty());
        fit();
        if (problem.isEmpty())
            return;
        QAccessibleAnnouncementEvent event(this, problem);
        QAccessible::updateAccessibility(&event);
    }

    /** The dialog is as high as what it says now. */
    void fit() {
        m_layout->activate();
        if (isVisible())
            fitToScreen(*this, naturalSize(*this));
    }

    virtual void create() = 0;

    QVBoxLayout *m_layout;
    QLabel *m_problem;
    QPushButton *m_create;
    QWidget *m_buttons;
};

/** Asks for the values of new names. */
class ValuesQuestion : public Question {
    Q_DECLARE_TR_FUNCTIONS(NewParameterDialog)
public:
    ValuesQuestion(Project &project, NewNames asked, QWidget &beside) : Question(beside), m_project(project), m_asked(std::move(asked)) {
        const auto all = readParameters(project);
        const bool parameter = std::any_of(all.begin(), all.end(), [&](const auto &one) { return one.id == m_asked.owner; });
        for (const auto &name : std::as_const(m_asked.names)) {
            auto *question = new QLabel(tr("%1 is new. Value?").arg(name.name));
            question->setTextFormat(Qt::PlainText);
            question->setWordWrap(true);
            auto bold = question->font();
            bold.setBold(true);
            question->setFont(bold);
            nameScreenPart(*question, QLatin1StringView("DLG-PARAM-01.E1"), question->text());
            auto *field = new ValueField(project, name.kind);
            field->setAsking(false);
            field->setLabel(question->text());
            if (!parameter) // the names of its part count first
                field->setOwner(m_asked.owner);
            nameScreenPart(*field, QLatin1StringView("DLG-PARAM-01.E2"), question->text());
            if (!m_asked.former.isEmpty() && readFormula(project, m_asked.former, name.kind, m_asked.owner).reason.isEmpty())
                field->setFormula(m_asked.former);
            connect(field, &ValueField::entered, this, [this, field] { next(*field); });
            closeOnEscape(*this, *field);
            m_layout->addWidget(question);
            m_layout->addWidget(field);
            m_fields << field;
        }
        finish();
        enter(*m_fields.first());
    }

    const QList<NewParameter> &given() const { return m_asked.names; }

protected:
    void create() override {
        for (qsizetype i = 0; i < m_fields.size(); ++i) {
            auto *field = m_fields[i];
            auto &name = m_asked.names[i];
            if (!field->enter())
                return enter(*field);
            name.formula = field->formula().trimmed();
            if (name.formula.isEmpty()) {
                say(tr("Give %1 a value first").arg(name.name));
                return enter(*field);
            }
        }
        const auto result = readFormula(m_project, m_asked.formula, m_asked.kind, m_asked.owner, m_asked.names);
        if (!result.reason.isEmpty())
            return say(result.reason);
        accept();
    }

private:
    static void enter(ValueField &field) {
        field.setFocus();
        field.line()->selectAll();
    }

    /** Enter goes to the next question, and after the last one it makes the parameters. */
    void next(const ValueField &from) {
        const auto i = m_fields.indexOf(&from);
        if (!from.formula().trimmed().isEmpty() && i + 1 < m_fields.size())
            enter(*m_fields[i + 1]);
        else
            create();
    }

    Project &m_project;
    NewNames m_asked;
    QList<ValueField *> m_fields;
};

/** Asks for the name of a size. */
class NameQuestion : public Question {
    Q_DECLARE_TR_FUNCTIONS(NewParameterDialog)
public:
    NameQuestion(Project &project, SizeToName size, QWidget &beside)
        : Question(beside), m_project(project), m_size(std::move(size)), m_name(new QLineEdit), m_there(new QWidget),
          m_use(new QPushButton(tr("Use it"))) {
        nameScreenPart(*m_name, QLatin1StringView("DLG-PARAM-01.E3"), tr("Name"));
        m_name->setText(suggestedName(project, m_size.label));
        m_name->selectAll();
        auto *value = new QLabel(m_size.shown);
        value->setTextFormat(Qt::PlainText);
        value->setWordWrap(true);
        nameScreenPart(*value, QLatin1StringView("DLG-PARAM-01.E2"), tr("Value: %1").arg(value->text()));
        auto *form = new QFormLayout;
        setScaledSpacing(*form, 8);
        form->addRow(tr("&Name"), m_name);
        form->addRow(tr("Value"), value);
        m_layout->addLayout(form);
        if (m_size.count > 1) {
            auto *note = quietLabel(tr("%1 sizes will use it").arg(m_size.count));
            note->setObjectName(QStringLiteral("newParameterNote"));
            m_layout->addWidget(note);
        }

        auto *another = new QPushButton(tr("Pick another name"));
        m_use->setObjectName(QStringLiteral("useExisting"));
        another->setObjectName(QStringLiteral("pickAnother"));
        for (auto *button : {m_use, another})
            button->setAutoDefault(false);
        auto *row = new QHBoxLayout(m_there);
        row->setContentsMargins(0, 0, 0, 0);
        setScaledSpacing(*row, 8);
        row->addWidget(m_use);
        row->addWidget(another);
        row->addStretch();
        m_there->hide();
        finish();
        m_layout->insertWidget(m_layout->indexOf(m_problem) + 1, m_there);
        m_name->setFocus();
        connect(m_name, &QLineEdit::textEdited, this, [this] {
            m_there->hide();
            say({});
        });
        connect(m_use, &QPushButton::clicked, this, [this] {
            m_isThere = true;
            accept();
        });
        connect(another, &QPushButton::clicked, this, [this] {
            m_name->setText(suggestedName(m_project, m_name->text()));
            m_name->selectAll();
            m_name->setFocus();
            m_there->hide();
            say({});
        });
    }

    GivenName given() const { return {m_found.isEmpty() ? m_name->text().trimmed() : m_found, m_isThere}; }

protected:
    void create() override {
        const auto name = m_name->text().trimmed();
        m_found.clear();
        for (const auto &parameter : readParameters(m_project)) {
            if (parameter.scope != PROJECT_SCOPE || parameter.name.compare(name, Qt::CaseInsensitive) != 0)
                continue;
            m_found = parameter.name;
            const bool fits = parameter.kind == m_size.kind;
            m_use->setEnabled(fits);
            m_use->setToolTip(fits ? QString() : tr("It is another kind of value"));
            m_there->show();
            m_name->setFocus();
            return say(tr("%1 exists already (%2)").arg(parameter.name, parameter.result.shown.isEmpty() ? parameter.last : parameter.result.shown));
        }
        auto problem = readFormula(m_project, name, {}, {}, {{name, m_size.formula, m_size.kind}}).reason;
        if (name.isEmpty())
            problem = tr("Give it a name first");
        if (problem.isEmpty())
            return accept();
        const auto better = suggestedName(m_project, name.isEmpty() ? m_size.label : name);
        m_name->setFocus();
        say(problem + QStringLiteral(". ") + tr("You could use %1").arg(better));
    }

private:
    Project &m_project;
    SizeToName m_size;
    QLineEdit *m_name;
    QWidget *m_there;
    QPushButton *m_use;
    QString m_found;
    bool m_isThere = false;
};

/** Shows a question under a place until it is answered. */
bool isAnswered(QDialog &question, const QWidget &beside, const QRect &place) {
    question.move(pointBelow(beside, question.size(), place));
    return question.exec() == QDialog::Accepted;
}

} // namespace

std::optional<QList<NewParameter>> askForNames(Project &project, const NewNames &asked, QWidget &beside) {
    ValuesQuestion question(project, asked, beside);
    if (!isAnswered(question, beside, onScreen(beside)))
        return std::nullopt;
    return question.given();
}

std::unique_ptr<QDialog> namesDialog(Project &project, const NewNames &asked, QWidget &beside) {
    return std::make_unique<ValuesQuestion>(project, asked, beside);
}

std::unique_ptr<QDialog> nameDialog(Project &project, const SizeToName &size, QWidget &parent) {
    return std::make_unique<NameQuestion>(project, size, parent);
}

std::optional<GivenName> askForName(Project &project, const SizeToName &size, QWidget &beside) {
    return askForName(project, size, beside, onScreen(beside));
}

std::optional<GivenName> askForName(Project &project, const SizeToName &size, QWidget &parent, const QRect &place) {
    NameQuestion question(project, size, parent);
    if (!isAnswered(question, parent, place))
        return std::nullopt;
    return question.given();
}
