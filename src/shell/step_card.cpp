#include "step_card.h"

#include "interface_scale.h"
#include "screen_part.h"
#include "sentence_button.h"
#include "wrapped_label.h"

#include <QAccessible>
#include <QEvent>
#include <QGridLayout>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

StepCard::StepCard(QWidget &panel) : m_panel(panel), m_line(new SentenceButton), m_list(new QWidget), m_rows(new QGridLayout(m_list)) {
    setObjectName(u"stepCard"_s);
    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 0);
    setScaledSpacing(*layout, 4);
    nameScreenPart(*m_line, "SCR-HELP-02.E2"_L1, tr("Progress"));
    m_line->setToolTip(tr("Show or hide all steps"));
    connect(m_line, &SentenceButton::clicked, this, [this] {
        m_isOpened = !m_isOpened;
        fit();
    });
    layout->addWidget(m_line);
    nameScreenPart(*m_list, "SCR-HELP-02.E1"_L1, tr("Steps"));
    setScaledMargins(*m_rows, 0);
    setScaledSpacing(*m_rows, 3);
    m_rows->setColumnStretch(1, 1);
    layout->addWidget(m_list);
    panel.installEventFilter(this);
    m_list->installEventFilter(this);
    whenScaled(*this, [this] { fit(); });
    hide();
}

int StepCard::current() const {
    const auto open = std::ranges::find_if(m_steps, [](const auto &step) { return !step.isDone; });
    return open == m_steps.end() ? -1 : int(open - m_steps.begin());
}

// trace: R-TYPE-013.C2, R-TYPE-014.C3, SCR-HELP-02.S1, SCR-HELP-02.S2, SCR-HELP-02.S3, SCR-HELP-02.S4
void StepCard::show(const QString &tool, const QList<StepTracker::State> &steps, const QString &end, Form form) {
    if (tool == m_tool && steps == m_steps && end == m_end && form == m_form)
        return;
    const bool isSame = tool == m_tool && form != Form::None && m_form != Form::None;
    if (!isSame)
        m_isOpened = false;
    m_tool = tool;
    m_end = end;
    m_form = form;
    const auto before = std::exchange(m_steps, steps);
    write();
    fit();
    if (isSame)
        tell(before);
}

void StepCard::write() {
    const int now = current();
    for (int i = 0; i < std::max(int(m_steps.size()), m_rows->count() / 2); ++i) {
        auto *mark = m_list->findChild<QLabel *>(u"stepMark%1"_s.arg(i + 1));
        auto *text = static_cast<WrappedLabel *>(m_list->findChild<QLabel *>(u"stepText%1"_s.arg(i + 1)));
        if (!mark) {
            mark = new QLabel;
            mark->setObjectName(u"stepMark%1"_s.arg(i + 1));
            text = new WrappedLabel;
            text->setObjectName(u"stepText%1"_s.arg(i + 1));
            m_rows->addWidget(mark, i, 0, Qt::AlignTop);
            m_rows->addWidget(text, i, 1);
        }
        const bool isThere = i < m_steps.size();
        mark->setVisible(isThere);
        text->showText(isThere ? m_steps[i].text : QString());
        if (!isThere)
            continue;
        const auto &step = m_steps[i];
        mark->setText(step.isDone ? u"✓"_s : QString::number(i + 1));
        for (auto *label : {mark, static_cast<QLabel *>(text)}) {
            auto font = label->font();
            font.setBold(i == now);
            label->setFont(font);
        }
        text->setAccessibleName(step.isDone ? tr("Step %1, done: %2").arg(i + 1).arg(step.text)
                                : i == now  ? tr("Step %1, next: %2").arg(i + 1).arg(step.text)
                                            : tr("Step %1: %2").arg(i + 1).arg(step.text));
    }
    m_line->setText(now < 0 ? tr("All steps done · %1").arg(m_end) : tr("Step %1 of %2 · %3").arg(now + 1).arg(m_steps.size()).arg(m_steps[now].text));
    m_line->setAccessibleName(m_line->text());
}

/** Shows the list, or the line where the list would push the fields away. */
void StepCard::fit() {
    setVisible(m_form != Form::None);
    if (m_form == Form::None)
        return;
    const auto margins = m_panel.layout() ? m_panel.layout()->contentsMargins() : QMargins();
    const int wide = std::max(1, m_panel.width() - margins.left() - margins.right());
    m_rows->activate();
    const int high = m_rows->hasHeightForWidth() ? m_rows->heightForWidth(wide) : m_rows->sizeHint().height();
    const bool isLine = m_form == Form::Line || 4 * high > m_panel.height();
    m_line->setVisible(isLine);
    m_list->setVisible(!isLine || m_isOpened);
}

bool StepCard::eventFilter(QObject *watched, QEvent *event) {
    // The rows get their new height after the card was told of larger letters.
    if ((watched == &m_panel && event->type() == QEvent::Resize) || (watched == m_list && event->type() == QEvent::LayoutRequest))
        fit();
    return QWidget::eventFilter(watched, event);
}

/** Says that a step was just done, and the next one. */
void StepCard::tell(const QList<StepTracker::State> &before) {
    if (!isVisible())
        return;
    for (int i = 0; i < m_steps.size(); ++i) {
        const auto was = std::ranges::find(before, m_steps[i].text, &StepTracker::State::text);
        if (!m_steps[i].isDone || was == before.end() || was->isDone)
            continue;
        const int now = current();
        QAccessibleAnnouncementEvent event(this, now < 0 ? tr("Step %1 done. All steps done").arg(i + 1)
                                                         : tr("Step %1 done. Step %2: %3").arg(i + 1).arg(now + 1).arg(m_steps[now].text));
        QAccessible::updateAccessibility(&event);
        return;
    }
}
