#include "move_reference_dialog.h"

#include "cards.h"
#include "form_rows.h"
#include "imported_bodies.h"
#include "interface_scale.h"
#include "length_field.h"
#include "project.h"
#include "screen_part.h"
#include "sketch_command.h"
#include "theme.h"
#include "translations.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonObject>
#include <QLabel>
#include <QLatin1StringView>
#include <QPushButton>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <cstddef>

namespace {

constexpr std::size_t SHIFT = 9; ///< Where the shift begins in the numbers of a place.

} // namespace

MoveReferenceDialog::MoveReferenceDialog(Project &project, const ImportedBody &body, QWidget *parent)
    : QDialog(parent), m_project(project), m_id(body.id), m_command(body.isLibraryPart ? QStringLiteral("edit_part") : QStringLiteral("move_reference")), m_at(body.at), m_problem(new QLabel) {
    setObjectName(QStringLiteral("DLG-EXPORT-05"));
    setWindowTitle(tr("Move a reference"));
    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 16);
    setScaledSpacing(*layout, 10);
    layout->addWidget(boldLabel(tr("Move a reference")));
    auto *caption = quietLabel(tr("Where the zero point of the file is in the project"));
    caption->setWordWrap(true);
    layout->addWidget(caption);
    auto *fields = new QWidget;
    nameScreenPart(*fields, QLatin1StringView("DLG-EXPORT-05.E1"), tr("Position"));
    auto *form = new QGridLayout(fields);
    form->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*form, 8);
    form->setColumnStretch(1, 1);
    const std::array<QString, 3> axes{tr("X"), tr("Y"), tr("Z")};
    for (std::size_t axis = 0; axis < axes.size(); ++axis) {
        auto *field = m_fields[axis] = new LengthField(project);
        field->setObjectName(QStringLiteral("move") + QLatin1Char(char('X' + int(axis))));
        field->setLength(m_at[SHIFT + axis]);
        auto *row = newFormRow();
        row->addWidget(field, 1);
        addFormRow(*form, axes[axis], *field, row);
        connect(field, &QLineEdit::textEdited, m_problem, &QLabel::hide);
    }
    layout->addWidget(fields);
    m_problem->setObjectName(QStringLiteral("moveProblem"));
    showsWordsFrom(*m_problem, WordsFrom::core);
    m_problem->setTextFormat(Qt::PlainText);
    m_problem->setWordWrap(true);
    m_problem->hide();
    layout->addWidget(m_problem);
    layout->addStretch();
    auto *buttons = newFormRow();
    auto *cancel = new QPushButton(tr("Cancel")), *move = new QPushButton(tr("Move"));
    cancel->setObjectName(QStringLiteral("cancelMove"));
    cancel->setAutoDefault(false);
    nameScreenPart(*move, QLatin1StringView("DLG-EXPORT-05.E2"), tr("Move"));
    move->setDefault(true);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(move, &QPushButton::clicked, this, &QDialog::accept);
    buttons->addStretch();
    buttons->addWidget(cancel);
    buttons->addWidget(move);
    layout->addLayout(buttons);
    setScaledMinimumWidth(*this, 320);
    makeRoomToHit(*this);
    fitWhenScaled(*this, [this] { return naturalSize(*this); });
    m_fields.front()->setFocus();
    m_fields.front()->selectAll();
}

/** Moves it; stays when a field holds no length, or the project does not take the place. */
void MoveReferenceDialog::accept() {
    auto at = m_at;
    for (std::size_t axis = 0; axis < m_fields.size(); ++axis) {
        m_fields[axis]->read(); // a click on a button does not take the keys from the field on every system
        if (!m_fields[axis]->problem().isEmpty()) {
            m_fields[axis]->setFocus();
            return refuse(m_fields[axis]->problem());
        }
        at[SHIFT + axis] = m_fields[axis]->length();
    }
    if (at == m_at)
        return QDialog::accept(); // no step for nothing
    QJsonArray numbers;
    for (const double number : at)
        numbers << number;
    if (!m_project.execute(commandText(m_command, {{QStringLiteral("feature"), m_id}, {QStringLiteral("at"), numbers}}, newId())))
        return refuse(m_project.problem());
    QDialog::accept();
}

void MoveReferenceDialog::refuse(const QString &reason) {
    m_problem->setText(reason);
    auto colours = palette();
    colours.setColor(QPalette::WindowText, checkColour(palette()));
    m_problem->setPalette(colours);
    m_problem->show();
    const auto wanted = naturalSize(*this);
    resize(std::max(width(), wanted.width()), std::max(height(), wanted.height()));
    QAccessibleAnnouncementEvent event(this, reason);
    QAccessible::updateAccessibility(&event);
}
