#include "delete_parameter_dialog.h"

#include "interface_scale.h"
#include "screen_part.h"
#include "selection.h"
#include "sketch_command.h"
#include "translations.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QHBoxLayout>
#include <QJsonObject>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QRadioButton>
#include <QSet>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <iterator>
#include <utility>

namespace {

/** Runs the command `delete_parameter`; with a replacement when there is one. */
bool runDelete(Project &project, const QString &id, const QJsonObject &replacement) {
    QJsonObject arguments{{QStringLiteral("parameter"), id}};
    if (!replacement.isEmpty())
        arguments[QStringLiteral("replacement")] = replacement;
    return project.execute(commandText(QStringLiteral("delete_parameter"), arguments, {}));
}

/**
 * The parameters that can take the place of one: of its kind, not worked out from it, which would be a circle, and with a name
 * that stands for them wherever this one is used.
 */
QList<ParameterShown> replacementsOf(const ParameterShown &parameter, const QList<ParameterShown> &all) {
    QSet<QString> madeFromIt{parameter.id};
    for (bool more = true; more;) {
        more = false;
        for (const auto &one : all)
            if (madeFromIt.contains(one.id))
                for (const auto &use : one.uses)
                    if (use.parameter && !madeFromIt.contains(use.id)) {
                        madeFromIt.insert(use.id);
                        more = true;
                    }
    }
    // One of the project counts in all parts that have none of that name; one of a part only there.
    const auto countsForUsesOf = [&](const ParameterShown &one) {
        return std::all_of(parameter.uses.begin(), parameter.uses.end(), [&](const auto &use) {
            if (one.scope != PROJECT_SCOPE)
                return one.scope == use.part;
            return std::none_of(all.begin(), all.end(), [&](const auto &other) {
                return other.id != parameter.id && other.scope == use.part && other.scope != one.scope &&
                       other.name.compare(one.name, Qt::CaseInsensitive) == 0;
            });
        });
    };
    QList<ParameterShown> found;
    std::copy_if(all.begin(), all.end(), std::back_inserter(found),
                 [&](const auto &one) { return one.kind == parameter.kind && !madeFromIt.contains(one.id) && countsForUsesOf(one); });
    return found;
}

} // namespace

DeleteParameterDialog::DeleteParameterDialog(Project &project, Selection &selection, ParameterShown parameter, QWidget *parent)
    : QDialog(parent), m_project(project), m_selection(selection), m_parameter(std::move(parameter)),
      m_value(new QRadioButton(tr("Its value now"))), m_another(new QRadioButton(tr("Another parameter"))),
      m_others(new QComboBox), m_places(new QToolButton), m_uses(new QListWidget), m_problem(new QLabel),
      m_replace(new QPushButton(tr("Replace and delete"))) {
    setObjectName(QStringLiteral("DLG-PARAM-02"));
    setWindowTitle(tr("Delete a parameter in use"));
    setModal(true);
    const auto count = m_parameter.uses.size();
    auto *question = new QLabel((count == 1 ? tr("%1 is used in 1 place. What should replace it?").arg(m_parameter.name)
                                            : tr("%1 is used in %2 places. What should replace it?").arg(m_parameter.name).arg(count)));
    auto *value = new QLabel(tr("%1, as a plain number").arg(m_parameter.result.shown));
    auto bold = question->font();
    bold.setBold(true);
    question->setFont(bold);
    for (auto *label : {question, value, m_problem}) {
        label->setTextFormat(Qt::PlainText);
        label->setWordWrap(label != value);
    }
    value->setForegroundRole(QPalette::PlaceholderText);
    nameScreenPart(*question, QLatin1StringView("DLG-PARAM-02.E1"), question->text());
    m_value->setAccessibleDescription(value->text());

    for (const auto &other : replacementsOf(m_parameter, readParameters(project)))
        m_others->addItem(other.name + QStringLiteral("   ") + other.result.shown, other.id);
    m_others->setCurrentIndex(-1);
    setScaledMinimumWidth(*m_others, 180);
    m_others->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_others->setMinimumContentsLength(16);
    m_others->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon); // a long name ends in "…"
    const bool any = m_others->count() > 0;
    const auto none = m_parameter.kind == QLatin1StringView("length")  ? tr("No other length to use")
                      : m_parameter.kind == QLatin1StringView("angle") ? tr("No other angle to use")
                      : m_parameter.kind == QLatin1StringView("yes_no") ? tr("No other yes or no to use")
                                                                        : tr("No other number to use");
    m_others->setPlaceholderText(any ? tr("Pick one") : none);
    m_others->setAccessibleName(any ? m_another->text() : none);

    // Each choice is a part of its own, so the buttons do not exclude each other by themselves.
    auto *choices = new QButtonGroup(this);
    const auto choice = [&](QRadioButton *button, QWidget *beside, QLatin1StringView name, int stretch) {
        auto *row = new QWidget;
        auto *line = new QHBoxLayout(row);
        line->setContentsMargins(0, 0, 0, 0);
        setScaledSpacing(*line, 8);
        line->addWidget(button);
        line->addWidget(beside, stretch);
        line->addStretch(1);
        nameScreenPart(*row, name, button->text());
        choices->addButton(button);
        return row;
    };
    auto *rows = new QVBoxLayout;
    setScaledSpacing(*rows, 10);
    rows->addWidget(choice(m_value, value, QLatin1StringView("DLG-PARAM-02.E2"), 0));
    auto *another = choice(m_another, m_others, QLatin1StringView("DLG-PARAM-02.E3"), 2);
    another->setEnabled(any);
    rows->addWidget(another);

    m_places->setToolButtonStyle(Qt::ToolButtonTextOnly);
    m_places->setAutoRaise(true);
    m_places->setCheckable(true);
    nameScreenPart(*m_places, QLatin1StringView("DLG-PARAM-02.E4"), tr("Places (%1)").arg(count));
    m_uses->setObjectName(QStringLiteral("places"));
    showsWordsFrom(*m_uses, WordsFrom::data);
    m_uses->setAccessibleName(tr("Places"));
    m_uses->setTextElideMode(Qt::ElideRight);
    m_uses->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    for (const auto &use : std::as_const(m_parameter.uses)) {
        auto *item = new QListWidgetItem(placeOf(use), m_uses);
        item->setToolTip(item->text().toHtmlEscaped());
        item->setData(Qt::UserRole, use.id);
        item->setData(Qt::UserRole + 1, use.parameter);
    }
    constexpr int MOST = 6;
    whenScaled(*m_uses, [this, rows = int(std::clamp<qsizetype>(count, 1, MOST))] {
        m_uses->setFixedHeight(m_uses->sizeHintForRow(0) * rows + 2 * m_uses->frameWidth());
    });

    m_problem->setObjectName(QStringLiteral("deleteProblem"));
    m_problem->hide();

    auto *cancel = new QPushButton(tr("Cancel"));
    cancel->setAutoDefault(false);
    m_replace->setDefault(true);
    auto *buttons = new QWidget;
    auto *row = new QHBoxLayout(buttons);
    row->setContentsMargins(0, 0, 0, 0);
    row->addStretch();
    row->addWidget(cancel);
    row->addWidget(m_replace);
    nameScreenPart(*buttons, QLatin1StringView("DLG-PARAM-02.E5"), tr("Replace and delete, or cancel"));

    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 16);
    setScaledSpacing(*layout, 14);
    layout->addWidget(question);
    layout->addLayout(rows);
    layout->addWidget(m_places, 0, Qt::AlignLeft);
    layout->addWidget(m_uses);
    layout->addWidget(m_problem);
    layout->addWidget(buttons);
    setScaledMinimumWidth(*this, 480);
    makeRoomToHit(*this);
    fitWhenScaled(*this, [this] { return naturalSize(*this); });

    showPlaces(false);
    m_value->setChecked(true);
    m_value->setFocus();
    showChoice();
    connect(m_others, &QComboBox::activated, this, [this] { m_another->setChecked(true); });
    connect(choices, &QButtonGroup::buttonToggled, this, &DeleteParameterDialog::showChoice);
    connect(m_others, &QComboBox::currentIndexChanged, this, &DeleteParameterDialog::showChoice);
    connect(m_places, &QToolButton::toggled, this, &DeleteParameterDialog::showPlaces);
    connect(m_uses, &QListWidget::itemClicked, this, [this](const QListWidgetItem *item) {
        const auto id = item->data(Qt::UserRole).toString();
        if (item->data(Qt::UserRole + 1).toBool()) { // it is nowhere in the model, but has a row in the panel
            m_selection.clear();
            m_project.showPlace(id, {});
        } else {
            m_selection.set({{id.toStdString(), render::Kind::body, 0}});
        }
    });
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_replace, &QPushButton::clicked, this, &DeleteParameterDialog::replace);
}

/** Opens or closes the list of places. */
void DeleteParameterDialog::showPlaces(bool open) {
    m_places->setText((open ? QStringLiteral("▾ ") : QStringLiteral("▸ ")) + tr("Places (%1)").arg(m_parameter.uses.size()));
    m_uses->setVisible(open);
    if (isVisible())
        adjustSize();
}

/** Lets the button replace only when there is something to put in the parameter's place. */
void DeleteParameterDialog::showChoice() {
    const bool missing = m_another->isChecked() && m_others->currentIndex() < 0;
    m_replace->setEnabled(!missing);
    m_replace->setToolTip(missing ? tr("Pick a parameter first") : QString());
    m_problem->hide();
}

/** Deletes the parameter. The dialog stays open when the project refuses, and says why. */
void DeleteParameterDialog::replace() {
    const auto replacement = m_another->isChecked()
                                 ? QJsonObject{{QStringLiteral("parameter"), m_others->currentData().toString()}}
                                 : QJsonObject{{QStringLiteral("value"), QStringLiteral("now")}};
    if (runDelete(m_project, m_parameter.id, replacement)) {
        accept();
        return;
    }
    m_problem->setText(m_project.problem());
    m_problem->show();
}

bool deleteParameter(Project &project, Selection &selection, const QString &id, QWidget *parent) {
    const auto all = readParameters(project);
    const auto found = std::find_if(all.begin(), all.end(), [&](const auto &one) { return one.id == id; });
    if (found == all.end() || found->uses.isEmpty())
        return runDelete(project, id, {}); // says why when there is no such parameter
    return DeleteParameterDialog(project, selection, *found, parent).exec() == QDialog::Accepted;
}
