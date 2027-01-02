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
#include <QToolTip>

#include <utility>

using Qt::StringLiterals::operator""_s;

CamBar::CamBar(QWidget *parent)
    : QWidget(parent), m_job(new QAction(tr("Job setup"), this)), m_setup(new QAction(tr("Add setup"), this)),
      m_board(new QAction(tr("Import copper layers"), this)), m_relief(new QAction(tr("Relief"), this)), m_strip(new ToolStrip) {
    nameScreenPart(*this, QLatin1StringView("SCR-CAM-01.E1"), tr("CAM toolbar"));
    setProperty("takesToolbarPlace", true); // as high as the toolbar it stands for
    m_job->setObjectName(u"cam-job"_s);
    m_job->setToolTip(tr("%1\n%2").arg(m_job->text(), tr("Choose the machine, the blank and its zero.")));
    connect(m_job, &QAction::triggered, this, &CamBar::jobWanted);
    m_setup->setObjectName(u"cam-setup"_s);
    connect(m_setup, &QAction::triggered, this, [this] {
        if (m_hasJob)
            emit setupWanted();
    });
    m_board->setObjectName(u"cam-board"_s); // a job of its own, so it needs none
    m_board->setToolTip(tr("%1\n%2").arg(m_board->text(), tr("Mill a circuit board from the SVG or DXF files of its copper, holes and outline.")));
    connect(m_board, &QAction::triggered, this, &CamBar::boardWanted);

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
    m_relief->setObjectName(u"cam-relief"_s); // it makes a body, so it needs no job
    m_relief->setToolTip(tr("%1\n%2").arg(m_relief->text(), tr("Carve a grayscale picture, or the surface of a model. It makes a body; there are no cuts for it yet.")));
    connect(m_relief, &QAction::triggered, this, &CamBar::reliefWanted);
    m_ends = {later(tr("Simulate"), u"cam-simulate"_s), later(tr("Post G-code"), u"cam-post"_s), later(tr("Setup sheet"), u"cam-setup-sheet"_s)};
    connect(m_ends.first(), &QAction::triggered, this, [this] {
        if (m_hasJob)
            emit simulateWanted();
    });
    connect(m_ends[1], &QAction::triggered, this, [this] {
        if (m_hasJob)
            emit postWanted();
    });
    connect(m_ends.last(), &QAction::triggered, this, [this] {
        if (m_hasJob)
            emit sheetWanted();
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
    if (action == m_job->objectName() || action == m_board->objectName() || action == m_relief->objectName())
        return {};
    return m_hasJob ? QString() : tr("create a job first");
}

// trace: R-CAM-001.C8, R-CAM-016.C2
void CamBar::showJob(bool hasJob) {
    if (std::exchange(m_hasJob, hasJob) == hasJob)
        return;
    m_setup->setToolTip(hasJob ? tr("%1\n%2").arg(m_setup->text(), tr("Cut the same blank again, as it lies or turned over."))
                               : tr("%1: %2").arg(m_setup->text(), reason(m_setup->objectName())));
    for (auto *action : m_cuts + m_ends) {
        const auto *kind = cutKind(action->data().toString());
        const auto why = reason(action->objectName());
        action->setToolTip(!hasJob ? tr("%1: %2").arg(action->text(), why) : why.isEmpty() && kind ? tr("%1\n%2").arg(action->text(), kind->line) : why);
    }
    if (hasJob) {
        m_ends.first()->setToolTip(tr("%1\n%2").arg(m_ends.first()->text(), tr("Cut the blank on the screen first: every move is checked, and the time is worked out.")));
        m_ends[1]->setToolTip(tr("%1\n%2").arg(m_ends[1]->text(), tr("Make the files for the machine, or see what is still to do before.")));
        m_ends.last()->setToolTip(tr("%1\n%2").arg(m_ends.last()->text(), tr("Show how the blank lies, how it is turned over and where the pins are.")));
    }
    const auto marked = hasJob ? QList<QAction *>() : QList<QAction *>{m_setup} + m_cuts + m_ends;
    m_strip->setTools({{.title = {}, .actions = {m_job, m_setup, m_board}}, {.title = {}, .actions = m_cuts + QList<QAction *>{m_relief}}, {.title = {}, .actions = m_ends}}, m_job, marked);
}
