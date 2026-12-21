#include "panel_status.h"

#include "operation_panel_parts.h"
#include "theme.h"

#include <QFormLayout>
#include <QLabel>
#include <QPalette>
#include <QPushButton>
#include <QWidget>

void PanelStatus::attachStatus(QWidget &panel, QFormLayout &form, QLabel &problem, QLabel *warning, QPushButton &ok) {
    m_statusPanel = &panel;
    m_statusForm = &form;
    m_statusProblem = &problem;
    m_statusWarning = warning;
    m_statusOk = &ok;
}

void PanelStatus::refuse(const QString &reason) { operation_panel::showProblem(*m_statusProblem, *m_statusPanel, *m_statusForm, reason); }

QString PanelStatus::problem() const { return m_statusProblem->text(); }

void PanelStatus::warn(const QString &words) {
    if (!m_statusWarning)
        return;
    m_statusWarning->setText(words);
    QPalette palette = m_statusWarning->palette();
    palette.setColor(QPalette::WindowText, checkColour(m_statusPanel->palette()));
    m_statusWarning->setPalette(palette);
    m_statusForm->setRowVisible(m_statusWarning, !words.isEmpty());
}

QString PanelStatus::warning() const { return m_statusWarning ? m_statusWarning->text() : QString(); }

void PanelStatus::setAcceptable(bool acceptable) { m_statusOk->setEnabled(acceptable); }

bool PanelStatus::isAcceptable() const { return m_statusOk->isEnabled(); }
