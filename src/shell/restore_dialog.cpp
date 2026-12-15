#include "restore_dialog.h"

#include "interface_scale.h"
#include "screen_part.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

#include <utility>

namespace {

/** A time as people say it: without the date when it is today. */
QString spoken(const QDateTime &time) {
    const auto clock = time.toString(QStringLiteral("HH:mm"));
    if (time.date() == QDate::currentDate())
        return clock;
    return QLocale().toString(time.date(), QLocale::ShortFormat) + QLatin1Char(' ') + clock;
}

} // namespace

RestoreDialog::RestoreDialog(Project &project, Project::Recoverable found, QWidget *parent)
    : QDialog(parent), m_project(project), m_found(std::move(found)), m_text(new QLabel), m_details(new QLabel),
      m_restore(new QPushButton(tr("Restore"))),
      m_saved(new QPushButton(m_found.path.isEmpty() ? tr("Discard") : tr("Open last saved version"))),
      m_later(new QPushButton(tr("Decide later"))) {
    setObjectName(QStringLiteral("DLG-SHELL-02"));
    setWindowTitle(tr("Restore your work"));
    setModal(true);
    m_text->setText(tr("HackCAD closed unexpectedly. Your work on %1 was kept").arg(name()));
    const auto changes = m_found.changes == 1 ? tr("1 change") : tr("%1 changes").arg(m_found.changes);
    m_details->setText(tr("Last change %1 · %2 since you last saved").arg(spoken(m_found.lastChange), changes));
    nameScreenPart(*m_text, QLatin1StringView("DLG-SHELL-02.E1"), m_text->text());
    nameScreenPart(*m_details, QLatin1StringView("DLG-SHELL-02.E2"), m_details->text());
    nameScreenPart(*m_restore, QLatin1StringView("DLG-SHELL-02.E3"), m_restore->text());
    nameScreenPart(*m_saved, QLatin1StringView("DLG-SHELL-02.E4"), m_saved->text());
    nameScreenPart(*m_later, QLatin1StringView("DLG-SHELL-02.E5"), m_later->text());

    auto bold = m_text->font();
    bold.setBold(true);
    m_text->setFont(bold);
    for (auto *label : {m_text, m_details}) {
        label->setTextFormat(Qt::PlainText); // a project's name may look like HTML
        label->setWordWrap(true);
    }
    m_details->setForegroundRole(QPalette::PlaceholderText);

    // A button that looks like a link, because a link in a label has no name of its own for tests and screen readers.
    m_later->setFlat(true);
    m_later->setCursor(Qt::PointingHandCursor);
    auto underlined = m_later->font();
    underlined.setUnderline(true);
    m_later->setFont(underlined);
    auto colours = m_later->palette();
    colours.setColor(QPalette::ButtonText, colours.color(QPalette::Link));
    m_later->setPalette(colours);

    auto *buttons = new QHBoxLayout;
    buttons->addWidget(m_later);
    buttons->addStretch();
    buttons->addWidget(m_saved);
    buttons->addWidget(m_restore);
    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 16);
    setScaledSpacing(*layout, 14);
    layout->addWidget(m_text);
    layout->addWidget(m_details);
    layout->addLayout(buttons);
    setScaledMinimumWidth(*this, 580);
    makeRoomToHit(*this);
    fitWhenScaled(*this, [this] { return naturalSize(*this); });

    for (auto *button : {m_saved, m_later})
        button->setAutoDefault(false);
    m_restore->setDefault(true);
    m_restore->setFocus();
    connect(m_restore, &QPushButton::clicked, this, &RestoreDialog::restore);
    connect(m_saved, &QPushButton::clicked, this, &RestoreDialog::openSaved);
    connect(m_later, &QPushButton::clicked, this, &QDialog::reject); // and so does Esc
}

/** What to call the project. */
QString RestoreDialog::name() const { return m_found.name.isEmpty() ? tr("untitled") : m_found.name; }

/** Brings the project back, and stays open only to say what is missing. */
void RestoreDialog::restore() {
    const auto restored = m_project.restore(m_found.id);
    if (!restored) {
        showResult(tr("%1 can't be restored. %2").arg(name(), m_project.problem()));
        return;
    }
    m_answer = Answer::Opened;
    if (!restored->leftOut) {
        accept();
        return;
    }
    showResult(restored->leftOut == 1
                   ? tr("Restored up to %1. The last change couldn't be replayed").arg(spoken(restored->lastChange))
                   : tr("Restored up to %1. The last %2 changes couldn't be replayed")
                         .arg(spoken(restored->lastChange)).arg(restored->leftOut));
    m_saved->hide();
}

/** Opens the file as it was saved; without one, asks before the work is thrown away. */
void RestoreDialog::openSaved() {
    if (m_found.path.isEmpty()) {
        QMessageBox question(QMessageBox::Warning, windowTitle(),
                             tr("Discard work on %1? This can't be undone").arg(name()), QMessageBox::Cancel, this);
        question.setObjectName(QStringLiteral("discardQuestion"));
        question.setTextFormat(Qt::PlainText);
        const auto *discard = question.addButton(tr("Discard"), QMessageBox::DestructiveRole);
        question.setDefaultButton(QMessageBox::Cancel);
        question.exec();
        if (question.clickedButton() != discard)
            return;
        m_answer = Answer::Discarded;
    } else {
        if (!m_project.open(m_found.path)) {
            showResult(m_project.problem()); // the data stays, and "Restore" may still work
            m_restore->show();
            return;
        }
        m_answer = Answer::Opened;
    }
    m_project.discard(m_found.id);
    accept();
}

/** Shows how it went in the place of the question. */
void RestoreDialog::showResult(const QString &text) {
    m_text->setText(text);
    m_text->setAccessibleName(text);
    m_details->hide();
    m_restore->hide();
    m_later->setText(tr("Close"));
    m_later->setAccessibleName(m_later->text());
    m_later->setFocus();
}

void offerRecovery(Project &project, QWidget *parent) {
    for (const auto &found : project.recoverable()) {
        RestoreDialog dialog(project, found, parent);
        dialog.exec();
        if (dialog.answer() != RestoreDialog::Answer::Discarded)
            return;
    }
}
