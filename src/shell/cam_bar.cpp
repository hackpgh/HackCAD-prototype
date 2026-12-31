#include "cam_bar.h"

#include "bit_words.h"
#include "focus_tip.h"
#include "interface_scale.h"
#include "screen_part.h"
#include "tool_bar.h"
#include "tool_button.h"

#include <QAction>
#include <QCursor>
#include <QHBoxLayout>
#include <QMenu>
#include <QToolTip>

#include <utility>

using Qt::StringLiterals::operator""_s;

CamBar::CamBar(QWidget *parent)
    : QWidget(parent), m_job(new QAction(tr("Job setup"), this)), m_setup(new QAction(tr("Add setup"), this)), m_flips(new QMenu(this)), m_strip(new ToolStrip) {
    nameScreenPart(*this, QLatin1StringView("SCR-CAM-01.E1"), tr("CAM toolbar"));
    setProperty("takesToolbarPlace", true); // as high as the toolbar it stands for
    m_job->setObjectName(u"cam-job"_s);
    m_job->setToolTip(tr("%1\n%2").arg(m_job->text(), tr("Choose the machine, the blank and its zero.")));
    connect(m_job, &QAction::triggered, this, &CamBar::jobWanted);
    m_setup->setObjectName(u"cam-setup"_s);
    m_flips->setObjectName(u"camFlips"_s);
    for (const auto &[text, flip] : {std::pair{tr("Same side"), u"none"_s}, std::pair{tr("Flip on X"), u"x"_s}, std::pair{tr("Flip on Y"), u"y"_s}})
        connect(m_flips->addAction(text), &QAction::triggered, this, [this, flip] { emit setupWanted(flip); });

    const auto later = [this](const QString &text, const QString &name) {
        auto *action = new QAction(text, this);
        action->setObjectName(name);
        return action;
    };
    // Peck drill has no button: Drill comes up by itself in a deep hole.
    for (const auto *type : {"face", "pocket", "contour", "spot", "drill", "bore", "tap", "countersink", "engrave", "v_carve"}) {
        const auto id = QString::fromLatin1(type);
        auto *action = later(cutKind(id)->name, u"cam-"_s + QString(id).replace(u'_', u'-'));
        action->setData(id);
        connect(action, &QAction::triggered, this, [this, id] {
            if (m_hasJob)
                emit cutWanted(id);
        });
        m_cuts << action;
    }
    auto *relief = later(tr("Relief"), u"cam-relief"_s);
    m_cuts << relief;
    m_ends = {later(tr("Simulate"), u"cam-simulate"_s), later(tr("Post G-code"), u"cam-post"_s), later(tr("Setup sheet"), u"cam-setup-sheet"_s)};
    m_later = {relief, m_ends[1], m_ends[2]};
    connect(m_ends.first(), &QAction::triggered, this, [this] {
        if (m_hasJob)
            emit simulateWanted();
    });
    // A click says the same as the pointer; there is nothing to do yet.
    for (auto *action : QList<QAction *>{m_setup} + m_cuts + m_ends)
        connect(action, &QAction::triggered, this, [this, action] {
            if (const auto why = reason(action->objectName()); !why.isEmpty())
                QToolTip::showText(QCursor::pos(), why, this);
        });

    auto *layout = new QHBoxLayout(this);
    setScaledMargins(*layout, 6, 0, 6, 0);
    layout->addWidget(m_strip, 1);
    showJob(false);
    for (auto *button : m_strip->findChildren<ToolButton *>())
        showsTipOnFocus(*button);
}

QString CamBar::reason(const QString &action) const {
    if (action == m_job->objectName())
        return {};
    if (!m_hasJob)
        return tr("create a job first");
    for (const auto *one : m_later)
        if (one->objectName() == action)
            return tr("%1 comes in a later version").arg(one->text());
    return {};
}

// trace: R-CAM-001.C8, R-CAM-016.C2
void CamBar::showJob(bool hasJob) {
    if (std::exchange(m_hasJob, hasJob) == hasJob)
        return;
    m_setup->setMenu(hasJob ? m_flips : nullptr);
    m_setup->setToolTip(hasJob ? tr("%1\n%2").arg(m_setup->text(), tr("Cut the same blank again, as it lies or turned over."))
                               : tr("%1: %2").arg(m_setup->text(), reason(m_setup->objectName())));
    for (auto *action : m_cuts + m_ends) {
        const auto *kind = cutKind(action->data().toString());
        const auto why = reason(action->objectName());
        action->setToolTip(!hasJob ? tr("%1: %2").arg(action->text(), why) : why.isEmpty() && kind ? tr("%1\n%2").arg(action->text(), kind->line) : why);
    }
    if (hasJob)
        m_ends.first()->setToolTip(tr("%1\n%2").arg(m_ends.first()->text(), tr("Cut the blank on the screen first: every move is checked, and the time is worked out.")));
    const auto marked = hasJob ? m_later : QList<QAction *>{m_setup} + m_cuts + m_ends;
    m_strip->setTools({{.title = {}, .actions = {m_job, m_setup}}, {.title = {}, .actions = m_cuts}, {.title = {}, .actions = m_ends}}, m_job, marked);
}
