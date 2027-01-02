#include "motion_card.h"

#include "empty_menu.h"
#include "interface_scale.h"
#include "motion_graph.h"
#include "motion_studies.h"
#include "operation_panel_parts.h"
#include "screen_part.h"
#include "translations.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

namespace {

constexpr int MOST = 6; ///< Curves that the core keeps for a study; more could not be told apart.

} // namespace

MotionCard::MotionCard(MotionPlayer &player, QWidget *parent)
    : QWidget(parent), m_joints(new QMenu(this)), m_choose(new QToolButton), m_again(new QPushButton(tr("Run again"))), m_ranges(new QLabel),
      m_graph(new MotionGraph(player)), m_scrubber(new MotionScrubber(player, *m_graph)) {
    nameScreenPart(*this, QLatin1StringView("SCR-MOTION-01.E3"), tr("Plot of the motion study"));
    nameScreenPart(*m_scrubber, QLatin1StringView("SCR-MOTION-01.E4"), tr("Scrubber"));
    nameScreenPart(*m_again, QLatin1StringView("SCR-MOTION-01.E8"), m_again->text());
    setAutoFillBackground(true);
    m_scrubber->setToolTip(tr("Drag to move the model to any moment"));
    m_again->setToolTip(tr("Something was changed since this run: it shows the model as it was"));
    m_again->setDefault(true);
    m_again->hide();
    m_joints->setObjectName(u"motionJoints"_s);
    m_choose->setObjectName(u"motionPlot"_s);
    operation_panel::opensMenu(*m_choose, tr("Plot"), *m_joints);
    m_choose->setToolTip(tr("Which joints are plotted"));
    m_ranges->setObjectName(u"motionRanges"_s);
    m_ranges->setTextFormat(Qt::RichText);
    m_ranges->setWordWrap(true);
    showsWordsFrom(*m_ranges, WordsFrom::core);
    auto *column = new QVBoxLayout(this);
    setScaledMargins(*column, 8, 4, 8, 4);
    setScaledSpacing(*column, 2);
    auto *head = new QHBoxLayout;
    setScaledSpacing(*head, 8);
    head->addWidget(m_choose, 0, Qt::AlignTop);
    head->addWidget(m_ranges, 1);
    head->addWidget(m_again, 0, Qt::AlignTop);
    column->addLayout(head);
    column->addWidget(m_graph);
    column->addWidget(m_scrubber);
    connect(m_again, &QPushButton::clicked, this, &MotionCard::runWanted);
    hide();
}

// trace: R-MOT-008.C2, R-MOT-008.C5, R-MOT-008.C7, SCR-MOTION-01.S4
void MotionCard::showStudies(const MotionStudies &studies) {
    const auto *result = studies.result();
    const bool hasRun = result && result->run && result->run->hasMoved();
    setVisible(hasRun);
    if (!hasRun) {
        m_graph->show({}, 0, false);
        return;
    }
    const auto &run = *result->run;
    const auto shown = studies.curves(run);
    QList<MotionCurve> curves, earlier;
    QStringList lines;
    for (const auto *track : shown) {
        curves << MotionCurve{.name = track->name, .unit = track->unit, .times = run.times, .values = track->values};
        auto line = tr("%1: lowest %2 · highest %3, <b>%4</b>", "%1 is a joint, %4 is such as 'swings 43°'")
                        .arg(track->name.toHtmlEscaped(), track->lowestWords.toHtmlEscaped(), track->highestWords.toHtmlEscaped(), track->range.toHtmlEscaped());
        if (const auto *was = result->before ? result->before->track(track->way) : nullptr) {
            earlier << MotionCurve{.name = shown.size() == 1 ? result->beforeName : tr("%1 before", "a joint").arg(track->name),
                                   .unit = was->unit, .times = result->before->times, .values = was->values, .isBefore = true};
            line += u" · %1, %2"_s.arg(result->beforeName.toHtmlEscaped(), was->range.toHtmlEscaped());
        }
        lines << line;
    }
    const auto text = lines.join(u"<br>"_s);
    if (m_ranges->text() != text)
        m_ranges->setText(text);
    m_graph->show(curves + earlier, run.length(), result->isOutOfDate);
    m_graph->setAccessibleName(tr("Curves over time"));
    m_again->setVisible(result->isOutOfDate);
    m_again->setEnabled(!studies.isRunning());
    listJoints(studies, shown);
}

/** The joints that moved, with a mark on those that are plotted. */
void MotionCard::listJoints(const MotionStudies &studies, const QList<const MotionRun::Track *> &shown) {
    if (m_joints->isVisible())
        return; // it is being used
    emptyMenu(*m_joints);
    QList<MotionWay> ways;
    for (const auto *track : shown)
        ways << track->way;
    for (const auto &track : studies.result()->run->tracks) {
        const bool isShown = ways.contains(track.way);
        auto *action = m_joints->addAction(QString(track.name).replace(u'&', u"&&"_s));
        action->setCheckable(true);
        action->setChecked(isShown);
        action->setEnabled(isShown ? ways.size() > 1 : ways.size() < MOST);
        connect(action, &QAction::triggered, this, [this, ways, way = track.way, isShown]() mutable {
            if (isShown)
                ways.removeOne(way);
            else
                ways << way;
            emit curvesWanted(ways);
        });
    }
    const auto words = shown.size() == 1 ? tr("Plot: %1").arg(shown.first()->name) : tr("Plot: %1 joints").arg(shown.size());
    m_choose->setAccessibleName(words);
}
