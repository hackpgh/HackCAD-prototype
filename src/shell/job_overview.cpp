#include "job_overview.h"

#include "bit_words.h"
#include "board_source.h"
#include "cards.h"
#include "interface_scale.h"
#include "screen_part.h"
#include "sentence_button.h"
#include "setup_tree.h"
#include "theme.h"
#include "translations.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {

QPushButton *buttonOf(const QString &text, const QString &name) {
    auto *button = new SentenceButton;
    button->setText(text);
    button->setObjectName(name);
    button->setAccessibleName(text);
    return button;
}

QLabel *noteOf(const QString &name, WordsFrom from) {
    auto *note = new QLabel;
    note->setObjectName(name);
    note->setWordWrap(true);
    showsWordsFrom(*note, from);
    return note;
}

QVBoxLayout *columnIn(QWidget &widget) {
    auto *column = new QVBoxLayout(&widget);
    setScaledMargins(*column, 0);
    setScaledSpacing(*column, 6);
    return column;
}

} // namespace

JobOverview::JobOverview(QWidget *parent)
    : QWidget(parent), m_empty(new QWidget), m_job(new QWidget), m_jobs(new QComboBox), m_line(new QLabel), m_note(new QLabel), m_next(quietLabel({}, true)),
      m_tools(noteOf(u"camTools"_s, WordsFrom::data)), m_gap(noteOf(u"camToolGap"_s, WordsFrom::core)), m_posted(new QLabel),
      m_notes(noteOf(u"camSetupNotes"_s, WordsFrom::core)), m_cut(noteOf(u"camCut"_s, WordsFrom::core)), m_trouble(noteOf(u"camCutTrouble"_s, WordsFrom::core)), m_changed(new QLabel(tr("Changed since the last simulation"))),
      m_renumber(buttonOf(tr("Renumber tools"), u"camRenumber"_s)),
      m_fromModel(buttonOf(tr("Cuts from the model"), u"camFromModel"_s)), m_simulate(buttonOf(tr("Simulate"), u"camSimulateAgain"_s)), m_setups(new SetupTree), m_source(new BoardSource) {
    auto *both = columnIn(*this);
    both->addWidget(m_empty);
    both->addWidget(m_job);

    auto *empty = columnIn(*m_empty);
    nameScreenPart(*m_empty, "camNoJob"_L1, tr("No job yet"));
    auto *why = new QLabel(tr("No job yet. A job tells HackCAD which machine and blank you are using · click Job setup"));
    why->setObjectName(u"camEmptyText"_s);
    why->setWordWrap(true);
    empty->addWidget(why);
    auto *setUp = buttonOf(tr("Job setup"), u"camJobSetup"_s);
    empty->addWidget(setUp);
    connect(setUp, &QPushButton::clicked, this, &JobOverview::setupWanted);

    auto *column = columnIn(*m_job);
    m_jobs->setObjectName(u"camJobs"_s);
    m_jobs->setAccessibleName(tr("Job"));
    showsWordsFrom(*m_jobs, WordsFrom::data);
    column->addWidget(m_jobs);
    m_line->setObjectName(u"SCR-CAM-01.E2"_s);
    m_line->setAccessibleName(tr("Machine and blank"));
    m_line->setWordWrap(true);
    showsWordsFrom(*m_line, WordsFrom::core);
    column->addWidget(m_line);
    m_note->setObjectName(u"camJobNote"_s);
    m_note->setWordWrap(true);
    showsWordsFrom(*m_note, WordsFrom::core);
    column->addWidget(m_note);
    column->addWidget(m_source);
    nameScreenPart(*m_setups, "SCR-CAM-01.E3"_L1, tr("Setups"));
    column->addWidget(m_setups);
    column->addWidget(m_notes);
    column->addWidget(m_cut);
    column->addWidget(m_trouble);
    connect(m_setups, &SetupTree::setupChosen, this, &JobOverview::showChosen);
    m_next->setObjectName(u"camNext"_s);
    m_next->setWordWrap(true);
    showsWordsFrom(*m_next, WordsFrom::data);
    column->addWidget(m_next);
    m_fromModel->setToolTip(tr("Adds a cut for every pocket, hole and outline of the model that this side reaches and that has none yet."));
    column->addWidget(m_fromModel);
    connect(m_fromModel, &QPushButton::clicked, this, &JobOverview::modelWanted);
    auto *cutting = buttonOf(tr("Plan a cut"), u"camPlanCut"_s);
    column->addWidget(cutting);
    connect(cutting, &QPushButton::clicked, this, &JobOverview::cutWanted);
    m_tools->setAccessibleName(tr("Tools of this job"));
    m_posted->setObjectName(u"camPostedOld"_s);
    m_posted->setWordWrap(true);
    m_posted->setText(tr("The posted files no longer match this job. Post them again before you cut."));
    for (auto *label : {m_tools, m_gap, m_posted})
        column->addWidget(label);
    column->addWidget(m_renumber);
    m_changed->setObjectName(u"camSimulationOld"_s);
    m_changed->setWordWrap(true);
    column->addWidget(m_changed);
    column->addWidget(m_simulate, 0, Qt::AlignLeft);
    connect(m_simulate, &QPushButton::clicked, this, &JobOverview::simulateWanted);
    showSimulationOld(false);
    connect(m_renumber, &QPushButton::clicked, this, &JobOverview::renumberWanted);
    auto *buttons = new QWidget;
    nameScreenPart(*buttons, "SCR-CAM-01.E9"_L1, tr("Buttons of the job"));
    auto *row = new QHBoxLayout(buttons);
    setScaledMargins(*row, 0);
    setScaledSpacing(*row, 6);
    auto *change = buttonOf(tr("Change"), u"camChangeJob"_s);
    auto *another = buttonOf(tr("New job"), u"camNewJob"_s);
    auto *removing = buttonOf(tr("Delete"), u"camDeleteJob"_s);
    change->setAccessibleName(tr("Change job"));
    removing->setAccessibleName(tr("Delete job"));
    for (auto *button : {change, another, removing})
        row->addWidget(button);
    column->addWidget(buttons);
    connect(change, &QPushButton::clicked, this, &JobOverview::setupWanted);
    connect(another, &QPushButton::clicked, this, &JobOverview::newWanted);
    connect(removing, &QPushButton::clicked, this, &JobOverview::deleteWanted);
    connect(m_jobs, &QComboBox::activated, this, [this] { emit jobChosen(m_jobs->currentData().toString()); });
    showJobs({}, {});
}

// trace: R-CAM-001.C3, C7, R-CAM-008.C7, C9
void JobOverview::showJobs(const QList<CamJob> &jobs, const QString &shown) {
    const auto job = std::ranges::find(jobs, shown, &CamJob::id);
    const bool hasJob = job != jobs.end();
    m_empty->setVisible(!hasJob);
    m_job->setVisible(hasJob);
    if (!hasJob)
        return;
    {
        const QSignalBlocker quiet(m_jobs);
        m_jobs->clear();
        for (const auto &one : jobs)
            m_jobs->addItem(one.name, one.id);
        m_jobs->setCurrentIndex(m_jobs->findData(shown));
    }
    m_jobs->setVisible(jobs.size() > 1);
    m_line->setText(job->line);
    m_source->showJob(*job);
    m_line->setToolTip(job->name);
    const bool isWrong = !job->problem.isEmpty() || !job->isFound;
    m_note->setText(!job->problem.isEmpty()  ? job->problem
                    : !job->isFound          ? tr("This machine is not in your library. Choose another one in Job setup.")
                    : !job->noPost.isEmpty() ? tr("You can plan and simulate this job, but not post it yet: %1.").arg(job->noPost)
                                             : QString());
    m_note->setVisible(!m_note->text().isEmpty());
    colourWords(*m_note, isWrong ? wrongColour(palette()) : checkColour(palette()));
    m_shown = *job;
    m_setups->showSetups(job->setups);
    QStringList tools;
    for (const auto &tool : job->tools)
        tools << tr("T%1 %2").arg(tool.number).arg(tool.name);
    m_tools->setText(tools.join(u'\n'));
    m_tools->setVisible(!tools.isEmpty());
    m_gap->setText(job->gap);
    colourWords(*m_posted, wrongColour(palette()));
    colourWords(*m_gap, checkColour(palette()));
    m_posted->setVisible(job->isPostOld);
    m_gap->setVisible(!job->gap.isEmpty());
    m_renumber->setVisible(!job->gap.isEmpty());
}

// trace: SCR-CAM-01.S4
void JobOverview::showSimulationOld(bool isOld) {
    colourWords(*m_changed, checkColour(palette()));
    m_changed->setVisible(isOld);
    m_simulate->setVisible(isOld);
}

/** What the chosen operation does and what is to be looked at, and what of the model its setup does not cut. */
// trace: R-CAM-009.C4, R-CAM-010.C7, R-CAM-011.C5
void JobOverview::showChosen() {
    const auto setup = std::ranges::find(m_shown.setups, m_setups->setup(), &CamSetup::id);
    const bool hasSetup = setup != m_shown.setups.end();
    const auto *operation = hasSetup ? operationOf(m_shown, m_setups->operation()) : nullptr;
    QStringList line, trouble;
    if (operation) {
        if (const auto *kind = cutKind(operation->type))
            line << tr("%1.").arg(kind->line);
        if (const auto path = pathLine(*operation); !path.isEmpty())
            line << path;
        if (operation->state == OperationState::Problem)
            trouble << operation->problem;
        trouble << operation->warnings;
        if (!operation->cannotReach.isEmpty())
            trouble << operation->cannotReach;
    }
    m_cut->setText(line.join(u' '));
    m_cut->setVisible(!line.isEmpty());
    m_trouble->setText(trouble.join(u' '));
    m_trouble->setVisible(!trouble.isEmpty());
    colourWords(*m_trouble, operation && operation->state == OperationState::Problem ? wrongColour(palette()) : checkColour(palette()));

    // trace: R-CAM-040.C7, C8
    m_notes->setText(hasSetup ? setup->notes.join(u'\n') : QString());
    m_notes->setVisible(!m_notes->text().isEmpty());
    colourWords(*m_notes, checkColour(palette()));

    QStringList next;
    const int missing = hasSetup ? setup->missing : 0;
    if (missing > 0)
        next << tr("%n shape(s) of the model have no cut yet.", nullptr, missing);
    else if (hasSetup && setup->operations.isEmpty())
        next << tr("No cuts yet. Plan a cut chooses what to cut, the bit and the speeds.");
    if (hasSetup && !setup->otherSide.isEmpty())
        next << tr("Only from the other side: %1. Turn the blank over with Add setup.").arg(setup->otherSide.join(tr(", ")));
    m_next->setText(next.join(u' '));
    m_next->setVisible(!next.isEmpty());
    m_fromModel->setVisible(missing > 0);
}
