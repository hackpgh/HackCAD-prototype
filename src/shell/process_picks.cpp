#include "process_picks.h"

#include "flow_layout.h"
#include "interface_scale.h"
#include "process_chips.h"
#include "screen_part.h"

#include <QAccessible>
#include <QHBoxLayout>
#include <QLabel>
#include <QToolButton>
#include <QVBoxLayout>

#include <utility>

using Qt::StringLiterals::operator""_s;
using Qt::StringLiterals::operator""_L1;

ProcessPicks::ProcessPicks(QWidget *parent) : QWidget(parent), m_row(new QWidget), m_count(new QLabel) {
    nameScreenPart(*this, "SCR-ASM-01.E6"_L1, tr("Show parts by process"));
    auto *column = new QVBoxLayout(this);
    setScaledMargins(*column, 8, 6, 8, 4);
    setScaledSpacing(*column, 4);
    auto *line = new QHBoxLayout;
    line->addWidget(new QLabel(tr("Show")));
    line->addStretch();
    m_count->setObjectName(u"processCount"_s);
    line->addWidget(m_count);
    column->addLayout(line);
    new FlowLayout(m_row);
    column->addWidget(m_row);
    hide();
}

void ProcessPicks::setOffered(const QSet<QString> &processes) {
    QStringList offered;
    for (const auto &process : processNames())
        if (processes.contains(process))
            offered << process;
    m_chosen.intersect(processes);
    setVisible(!offered.isEmpty());
    if (offered == m_offered)
        return;
    m_offered = offered;
    for (auto *chip : std::as_const(m_chips)) {
        chip->hide();
        chip->deleteLater(); // it may be the one that was pressed
    }
    m_chips.clear();
    for (const auto &process : offered) {
        auto *chip = new QToolButton(m_row);
        chip->setObjectName(u"process-"_s + process);
        chip->setCheckable(true);
        chip->setChecked(m_chosen.contains(process));
        chip->setText(processWord(process));
        chip->setIcon(processIcon(process, *this));
        chip->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        chip->setFocusPolicy(Qt::StrongFocus);
        chip->setToolTip(tr("%1 · lists only these parts, several can be on").arg(processLine(process)));
        connect(chip, &QToolButton::toggled, this, [this, process](bool isOn) {
            if (isOn)
                m_chosen << process;
            else
                m_chosen.remove(process);
            emit changed();
            QAccessibleAnnouncementEvent said(this, m_chosen.isEmpty() ? tr("Showing all parts") : m_count->text());
            QAccessible::updateAccessibility(&said);
        });
        m_row->layout()->addWidget(chip);
        chip->show();
        m_chips << chip;
    }
}

void ProcessPicks::showCount(int shown, int total) {
    m_count->setText(tr("Showing %1 of %2").arg(QString::number(shown), QString::number(total)));
    m_count->setVisible(isOn());
}
