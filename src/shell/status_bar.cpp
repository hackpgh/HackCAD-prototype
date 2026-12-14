#include "status_bar.h"

#include "screen_part.h"

#include <QAccessible>
#include <QHBoxLayout>
#include <QLabel>

StatusBar::StatusBar(Project &project, QWidget *parent)
    : QStatusBar(parent), m_project(project), m_save(new QWidget), m_warning(new QLabel(QStringLiteral("!"))),
      m_state(new QLabel), m_copy(new QLabel) {
    nameScreenPart(*this, QLatin1StringView("SCR-SHELL-02.E12"), tr("Status bar"));
    nameScreenPart(*m_save, QLatin1StringView("SCR-SHELL-04.E1"), tr("Save state"));
    m_save->setAutoFillBackground(true);
    m_warning->setObjectName(QStringLiteral("saveWarning"));
    m_state->setObjectName(QStringLiteral("saveState"));
    m_copy->setObjectName(QStringLiteral("saveCopy"));
    auto bold = m_warning->font();
    bold.setBold(true);
    m_warning->setFont(bold);

    auto *layout = new QHBoxLayout(m_save);
    layout->setContentsMargins(6, 2, 6, 2);
    layout->setSpacing(4);
    for (auto *label : {m_warning, m_state, m_copy})
        layout->addWidget(label);
    addWidget(m_save);
    connect(&project, &Project::saveStateChanged, this, &StatusBar::showSaveState);
    showSaveState();
}

/** Writes the state, and says it to screen readers without interrupting them. */
void StatusBar::showSaveState() {
    const auto &state = m_project.saveState();
    const bool warn = !state.problem.isEmpty() && !state.saving;
    m_state->setText(warn           ? tr("Can't autosave: %1").arg(state.problem)
                     : state.saving ? tr("Saving…")
                     : state.unsaved ? tr("Unsaved changes")
                                     : tr("Saved"));
    const bool copied = !warn && !state.saving && state.copied.isValid();
    m_copy->setText(copied ? tr("· recovery copy %1").arg(state.copied.toString(QStringLiteral("HH:mm"))) : QString());
    m_copy->setVisible(copied);
    m_warning->setVisible(warn);

    QPalette colours; // the window's, or black on amber in both themes
    if (warn) {
        colours.setColor(QPalette::Window, QColor(0xffc107));
        colours.setColor(QPalette::WindowText, Qt::black);
    }
    m_save->setPalette(colours);
    if (state.saving)
        m_state->repaint(); // the window draws nothing while the core writes the file

    const auto text = (m_state->text() + QLatin1Char(' ') + m_copy->text()).trimmed();
    if (text == m_said)
        return;
    const bool first = m_said.isEmpty();
    m_said = text;
    m_save->setAccessibleDescription(text);
    if (!first) {
        QAccessibleAnnouncementEvent event(m_save, text); // polite unless told otherwise
        QAccessible::updateAccessibility(&event);
    }
}
