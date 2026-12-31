#include "simulation_panel.h"

#include "cards.h"
#include "interface_scale.h"
#include "operation_panel_parts.h"
#include "screen_part.h"
#include "theme.h"
#include "translations.h"

#include <QEvent>
#include <QGridLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>

#include <utility>

using namespace Qt::StringLiterals;

namespace {

QLabel *wrapped(const QString &text, WordsFrom from = WordsFrom::core) {
    auto *label = new QLabel(text);
    label->setWordWrap(true);
    showsWordsFrom(*label, from);
    return label;
}

/** A finding: what it is over where it is and how large (SCR-CAM-03 E4). */
QPushButton *findingCard(const SimulatedJob &job, const SimulatedFinding &finding) {
    const auto name = troubleName(finding.kind), where = u"%1 · %2"_s.arg(job.placeOf(finding), finding.text);
    auto *card = new CardButton(name, where, true);
    card->setCheckable(true);
    card->setToolTip(QCoreApplication::translate("SimulationPanel", "Shows the move and the place in the view"));
    auto *column = new QVBoxLayout(card);
    setScaledMargins(*column, 8, 6, 8, 6);
    setScaledSpacing(*column, 2);
    auto *title = boldLabel(u"▲ "_s + name);
    title->setObjectName(u"findingName"_s);
    column->addWidget(title);
    column->addWidget(wrapped(where));
    for (auto *label : card->findChildren<QLabel *>())
        label->setAttribute(Qt::WA_TransparentForMouseEvents);
    auto policy = card->sizePolicy();
    policy.setHorizontalPolicy(QSizePolicy::Expanding);
    policy.setHeightForWidth(true);
    card->setSizePolicy(policy);
    return card;
}

} // namespace

SimulationPanel::SimulationPanel(QWidget *parent)
    : QWidget(parent), m_line(wrapped({}, WordsFrom::data)), m_note(wrapped({})), m_progress(new QProgressBar), m_run(new QPushButton),
      m_cancel(new QPushButton(tr("Cancel"))), m_post(new QPushButton(tr("Post G-code"))), m_close(new QPushButton(tr("Close"))), m_all(new QWidget) {
    auto *layout = operation_panel::panelLayout(*this);
    m_note->setObjectName(u"simulationNote"_s);
    nameScreenPart(*m_line, "SCR-CAM-03.E5"_L1, tr("Result"));
    auto bold = m_line->font();
    bold.setBold(true);
    m_line->setFont(bold);
    layout->addWidget(m_line);
    layout->addWidget(m_note);
    m_progress->setRange(0, 100);
    m_progress->setAccessibleName(tr("How much is simulated"));
    layout->addWidget(m_progress);
    m_run->setObjectName(u"simulationRun"_s);
    m_cancel->setObjectName(u"simulationCancel"_s);
    m_close->setObjectName(u"simulationClose"_s);
    m_close->setToolTip(tr("Shows the job again. The result is kept."));
    layout->addWidget(m_run);
    layout->addWidget(m_cancel);

    auto *column = new QVBoxLayout(m_all);
    column->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*column, 10);
    m_findings = addGroup(*column, tr("Findings"), "SCR-CAM-03.E4"_L1);
    m_times = addGroup(*column, tr("Run time"), "SCR-CAM-03.E3"_L1);
    m_sizes = addGroup(*column, tr("Finished size"), "SCR-CAM-03.E6"_L1);
    m_unknown = addGroup(*column, tr("What this simulation does not know"), "SCR-CAM-03.E7"_L1);
    m_notes = addGroup(*column, tr("Good to know"), "SCR-CAM-03.E8"_L1);
    column->addStretch(1);
    operation_panel::addScrolled(*layout, m_all);
    m_post->setObjectName(u"simulationPost"_s);
    m_post->setToolTip(tr("Make the files for the machine, or see what is still to do before."));
    layout->addWidget(m_post);
    layout->addWidget(m_close);

    connect(m_run, &QPushButton::clicked, this, &SimulationPanel::simulateWanted);
    connect(m_cancel, &QPushButton::clicked, this, &SimulationPanel::cancelWanted);
    connect(m_post, &QPushButton::clicked, this, &SimulationPanel::postWanted);
    connect(m_close, &QPushButton::clicked, this, &SimulationPanel::closeWanted);
    show({});
}

SimulationPanel::Group SimulationPanel::addGroup(QVBoxLayout &column, const QString &heading, QLatin1StringView clause) {
    const Group group{.box = new QWidget, .rows = new QVBoxLayout};
    auto *all = new QVBoxLayout(group.box);
    all->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*all, 6);
    all->addWidget(operation_panel::headingOf(heading));
    all->addLayout(group.rows);
    setScaledSpacing(*group.rows, 6);
    if (!clause.isEmpty())
        nameScreenPart(*group.box, clause, heading);
    column.addWidget(group.box);
    return group;
}

void SimulationPanel::empty(Group &group) {
    while (auto *item = group.rows->takeAt(0)) {
        if (auto *widget = item->widget()) {
            widget->hide(); // a card may be sending the click that led here
            widget->deleteLater();
        }
        delete item;
    }
}

QString SimulationPanel::line() const { return m_line->text(); }

// trace: SCR-CAM-03.E5, S1, S2, S3, S4, S5
void SimulationPanel::show(const State &state) {
    const bool isThere = !state.isRunning && state.result;
    m_tone = Tone::quiet;
    QString line, note;
    if (state.isRunning) {
        note = tr("Simulating every move …");
    } else if (!isThere) {
        line = tr("Not simulated");
        note = !state.cannot.isEmpty() ? tr("It cannot be simulated yet: %1.").arg(state.cannot)
               : !state.reason.isEmpty() ? state.reason
                                         : tr("The simulation cuts the blank on the screen and checks every move, before a real bit does.");
    } else if (state.isOutOfDate) {
        line = tr("Changed since this simulation");
        note = !state.cannot.isEmpty() ? tr("What is below no longer counts, and the job cannot be simulated yet: %1.").arg(state.cannot)
                                       : tr("What is below no longer counts. Simulate again.");
    } else if (const auto count = int(state.result->findings.size()); count > 0) {
        line = count == 1 ? tr("1 problem. Posting is blocked.") : tr("%n problems. Posting is blocked.", nullptr, count);
        m_tone = Tone::wrong;
    } else if (!state.cannotPost.isEmpty()) {
        line = tr("0 warnings, but not ready to post");
        note = tr("Still to do: %1.").arg(state.cannotPost);
    } else {
        line = tr("0 warnings. Ready to post.");
        m_tone = Tone::right;
    }
    m_line->setText(m_tone == Tone::wrong ? u"▲ "_s + line : m_tone == Tone::right ? u"✓ "_s + line : line);
    m_line->setAccessibleName(line.isEmpty() ? tr("Result") : tr("Result: %1").arg(line));
    m_line->setVisible(!line.isEmpty());
    m_note->setText(note);
    m_note->setVisible(!note.isEmpty());
    m_progress->setVisible(state.isRunning);
    m_cancel->setVisible(state.isRunning);
    showProgress(state.progress);
    m_run->setText(isThere ? tr("Simulate again") : tr("Simulate"));
    m_run->setEnabled(state.cannot.isEmpty());
    m_run->setToolTip(state.cannot.isEmpty() ? tr("Checks every move of the job") : state.cannot);
    m_run->setVisible(!state.isRunning && (!isThere || state.isOutOfDate));
    m_all->setVisible(isThere);
    m_post->setVisible(isThere);
    if (isThere)
        showResult(*state.result);
    m_all->setEnabled(!state.isOutOfDate); // grey: it is no result any more
    colour();
}

void SimulationPanel::showProgress(double done) { m_progress->setValue(int(done * 100)); }

void SimulationPanel::showResult(const SimulatedJob &job) {
    if (m_result.key == job.key && m_result.findings.size() == job.findings.size() && m_result.length == job.length && !m_result.key.isEmpty())
        return; // the cards stay, with the focus in them
    m_result = job;
    for (auto *group : {&m_findings, &m_times, &m_sizes, &m_unknown, &m_notes})
        empty(*group);
    m_cards.clear();
    m_wrong.clear();
    for (qsizetype i = 0; i < job.findings.size(); ++i) {
        auto *card = findingCard(job, job.findings[i]);
        connect(card, &QPushButton::clicked, this, [this, i] { emit findingWanted(int(i)); });
        m_findings.rows->addWidget(card);
        m_wrong << card->findChild<QLabel *>(u"findingName"_s);
        m_cards << card;
    }
    m_findings.box->setVisible(!job.findings.isEmpty());

    auto *times = new QWidget;
    auto *grid = new QGridLayout(times);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setColumnStretch(0, 1);
    QStringList total;
    const auto addRow = [grid](const QString &name, const QString &time, bool isBold) {
        const int row = grid->rowCount();
        for (const auto &[column, text] : {std::pair{0, name}, std::pair{1, time}}) {
            auto *label = isBold ? boldLabel(text) : new QLabel(text);
            showsWordsFrom(*label, WordsFrom::data);
            label->setWordWrap(column == 0);
            grid->addWidget(label, row, column, column == 0 ? Qt::AlignLeft : Qt::AlignRight);
        }
    };
    for (const auto &setup : job.setups) {
        addRow(setup.name, setup.time, false);
        total << setup.time;
    }
    addRow(tr("Total"), total.join(u" + "_s), true);
    m_times.rows->addWidget(times);

    m_sizes.box->setVisible(!job.sizes.isEmpty());
    if (!job.sizes.isEmpty()) {
        auto *sizes = new QWidget;
        auto *table = new QGridLayout(sizes);
        table->setContentsMargins(0, 0, 0, 0);
        table->setColumnStretch(0, 1);
        table->addWidget(quietLabel(tr("Reached")), 0, 1, Qt::AlignRight);
        table->addWidget(quietLabel(tr("Asked")), 0, 2, Qt::AlignRight);
        for (const auto &size : job.sizes) {
            const int row = table->rowCount();
            auto *reached = size.isOff ? boldLabel(u"▲ "_s + size.reached) : new QLabel(size.reached);
            auto *asked = new QLabel(size.asked);
            showsWordsFrom(*reached, WordsFrom::data);
            showsWordsFrom(*asked, WordsFrom::data);
            if (size.isOff)
                m_wrong << reached;
            table->addWidget(wrapped(size.name), row, 0);
            table->addWidget(reached, row, 1, Qt::AlignRight | Qt::AlignTop);
            table->addWidget(asked, row, 2, Qt::AlignRight | Qt::AlignTop);
        }
        m_sizes.rows->addWidget(sizes);
    }
    for (const auto &[group, texts] : {std::pair{&m_unknown, &job.unknown}, std::pair{&m_notes, &job.notes}}) {
        for (const auto &text : *texts)
            group->rows->addWidget(wrapped(text));
        group->box->setVisible(!texts->isEmpty());
    }
}

void SimulationPanel::choose(int finding) {
    for (qsizetype i = 0; i < m_cards.size(); ++i)
        m_cards[i]->setChecked(i == finding);
}

void SimulationPanel::colour() {
    colourWords(*m_line, m_tone == Tone::wrong ? wrongColour(palette()) : m_tone == Tone::right ? rightColour(palette()) : palette().color(QPalette::WindowText));
    for (auto *label : std::as_const(m_wrong))
        colourWords(*label, m_all->isEnabled() ? wrongColour(palette()) : palette().color(QPalette::Disabled, QPalette::WindowText));
}

void SimulationPanel::changeEvent(QEvent *event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange)
        colour();
}
