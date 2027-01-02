#include "motion_panel.h"

#include "cards.h"
#include "empty_menu.h"
#include "interface_scale.h"
#include "motion_player.h"
#include "motion_table.h"
#include "operation_panel_parts.h"
#include "screen_part.h"
#include "sentence_button.h"
#include "theme.h"
#include "translations.h"

#include <QCheckBox>
#include <QComboBox>
#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QSignalBlocker>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>

using namespace Qt::StringLiterals;
using operation_panel::hiddenNote;
using operation_panel::showIn;

namespace {

constexpr int MOST_ROWS = 60; ///< Of one kind; of more it says how many.

/** A row of fields beside each other. */
QHBoxLayout *rowIn(QWidget &holder) {
    auto *row = new QHBoxLayout(&holder);
    row->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*row, 6);
    return row;
}

QVBoxLayout *columnIn(QWidget &holder) {
    auto *column = new QVBoxLayout(&holder);
    column->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*column, 5);
    return column;
}

} // namespace

MotionPanel::MotionPanel(Project &project, MotionPlayer &player, QWidget *parent)
    : QWidget(parent), m_project(project), m_player(player), m_kept(new QWidget), m_studies(new QComboBox), m_empty(hiddenNote(u"motionEmpty"_s, WordsFrom::core)),
      m_joint(new QPushButton(tr("Joint"))), m_travel(new SentenceButton), m_turn(new SentenceButton), m_press(new SentenceButton), m_custom(new SentenceButton),
      m_motors(new QMenu(this)), m_playing(new QWidget), m_play(new QPushButton(tr("▶ Play"))), m_pause(new QPushButton(tr("Pause"))), m_speed(new QComboBox),
      m_flags(new QWidget), m_collisions(new QCheckBox(tr("Collision check"))), m_references(new QCheckBox(tr("Include reference parts"))),
      m_problem(hiddenNote(u"motionProblem"_s, WordsFrom::core)), m_old(hiddenNote(u"motionOld"_s)), m_headline(hiddenNote(u"motionHeadline"_s, WordsFrom::core)),
      m_run(new QPushButton), m_stop(new QPushButton(tr("Stop"))), m_all(new SentenceButton), m_results(new QWidget), m_rows(new QVBoxLayout),
      m_table(new MotionTable(project)) {
    setObjectName(u"motionPanel"_s);
    auto *layout = operation_panel::panelLayout(*this);
    auto *fields = new QWidget;
    auto *column = new QVBoxLayout(fields);
    column->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*column, 8);
    column->addWidget(operation_panel::headingOf(tr("Motion")));

    nameScreenPart(*m_kept, QLatin1StringView("SCR-MOTION-01.E9"), tr("Motion studies of this project"));
    auto *kept = rowIn(*m_kept);
    m_studies->setObjectName(u"motionStudies"_s);
    m_studies->setAccessibleName(tr("Motion studies of this project"));
    m_studies->setToolTip(tr("The tests that were run are kept with the project, and can be run again"));
    showsWordsFrom(*m_studies, WordsFrom::core);
    operation_panel::mayBeNarrow(*m_studies);
    auto *cross = operation_panel::crossOf(tr("Delete this motion study"));
    cross->setObjectName(u"motionDelete"_s);
    kept->addWidget(m_studies, 1);
    kept->addWidget(cross);
    column->addWidget(m_kept);

    column->addWidget(m_empty);
    m_joint->setObjectName(u"motionJoint"_s);
    m_joint->setToolTip(tr("Joins two placed parts, so that one turns about the other or slides on it"));
    column->addWidget(m_joint);

    auto *tests = new QWidget;
    nameScreenPart(*tests, QLatin1StringView("SCR-MOTION-01.E1"), tr("Quick tests"));
    auto *buttons = columnIn(*tests);
    const auto offer = [buttons](QPushButton &button, const QString &name, const QString &words, const QString &tip) {
        button.setText(words);
        button.setObjectName(name);
        button.setToolTip(tip);
        buttons->addWidget(&button);
    };
    offer(*m_travel, u"motionTravel"_s, tr("Test full travel"), tr("Moves each joint from its lowest to its highest value and back, one after another and then all together"));
    offer(*m_turn, u"motionTurn"_s, tr("One turn of motor"), tr("Turns a motor round once, with everything that it moves"));
    offer(*m_press, u"motionPress"_s, tr("Press buttons"), tr("Presses each button cap down by the travel of its switch, and says whether it reaches the switch"));
    offer(*m_custom, u"motionCustom"_s, tr("Custom"), tr("Moves joints by a table of times and values"));
    m_motors->setObjectName(u"motionMotors"_s);
    column->addWidget(tests);

    nameScreenPart(*m_playing, QLatin1StringView("SCR-MOTION-01.E2"), tr("Playback"));
    auto *play = rowIn(*m_playing);
    m_play->setObjectName(u"motionPlay"_s);
    m_play->setAccessibleName(tr("Play"));
    m_pause->setObjectName(u"motionPause"_s);
    m_speed->setObjectName(u"motionSpeed"_s);
    m_speed->setAccessibleName(tr("Speed"));
    m_speed->setToolTip(tr("1× is as fast as in reality"));
    for (const double speed : MotionPlayer::speeds())
        m_speed->addItem(tr("%1×", "a speed").arg(speed), speed);
    m_speed->setCurrentIndex(int(MotionPlayer::speeds().indexOf(1)));
    play->addWidget(m_play, 1);
    play->addWidget(m_pause, 1);
    play->addWidget(m_speed);
    column->addWidget(m_playing);

    nameScreenPart(*m_flags, QLatin1StringView("SCR-MOTION-01.E5"), tr("What is checked"));
    auto *flags = columnIn(*m_flags);
    m_collisions->setObjectName(u"motionCollisions"_s);
    m_collisions->setToolTip(tr("Looks for parts that run into each other while they move"));
    m_references->setObjectName(u"motionReferences"_s);
    m_references->setToolTip(tr("Bought parts and models that only show what is around count too"));
    flags->addWidget(m_collisions);
    flags->addWidget(m_references);
    column->addWidget(m_flags);

    nameScreenPart(*m_results, QLatin1StringView("SCR-MOTION-01.E6"), tr("Results"));
    auto *results = columnIn(*m_results);
    results->addWidget(operation_panel::headingOf(tr("Results")));
    results->addWidget(m_old);
    results->addWidget(m_headline);
    results->addLayout(m_rows);
    m_rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*m_rows, 5);
    m_all->setText(tr("Show all collisions"));
    m_all->setObjectName(u"motionAll"_s);
    m_all->setToolTip(tr("Goes on after the first contact and looks for every pair of parts that touch; this can take a while"));
    results->addWidget(m_all);
    column->addWidget(m_problem);
    m_run->setObjectName(u"motionRun"_s);
    m_stop->setObjectName(u"motionStop"_s);
    m_stop->setToolTip(tr("Ends it; what was not looked at is then not checked"));
    column->addWidget(m_run);
    column->addWidget(m_results);
    column->addWidget(m_stop);
    nameScreenPart(*m_table, QLatin1StringView("SCR-MOTION-01.E7"), tr("Custom"));
    column->addWidget(m_table);
    operation_panel::addScrolled(*layout, fields);

    connect(m_studies, &QComboBox::activated, this, [this](int index) { emit studyWanted(m_studies->itemData(index).toString()); });
    connect(cross, &QToolButton::clicked, this, &MotionPanel::removeWanted);
    connect(m_joint, &QPushButton::clicked, this, &MotionPanel::jointWanted);
    connect(m_travel, &QPushButton::clicked, this, [this] { emit testWanted({{u"kind"_s, u"travel"_s}}); });
    connect(m_press, &QPushButton::clicked, this, [this] { emit testWanted({{u"kind"_s, u"press"_s}}); });
    connect(m_play, &QPushButton::clicked, &player, &MotionPlayer::play);
    connect(m_pause, &QPushButton::clicked, &player, &MotionPlayer::pause);
    connect(m_speed, &QComboBox::activated, &player, [this](int index) { m_player.setSpeed(m_speed->itemData(index).toDouble()); });
    connect(m_collisions, &QCheckBox::clicked, this, [this](bool isOn) { emit changeWanted({{u"collisions"_s, isOn}}); });
    connect(m_references, &QCheckBox::clicked, this, [this](bool isOn) { emit changeWanted({{u"references"_s, isOn}}); });
    connect(m_run, &QPushButton::clicked, this, &MotionPanel::runWanted);
    connect(m_stop, &QPushButton::clicked, this, &MotionPanel::stopWanted);
    connect(m_all, &QPushButton::clicked, this, &MotionPanel::allWanted);
    connect(m_table, &MotionTable::rowsWanted, this, [this](const QJsonArray &rows) { emit changeWanted({{u"rows"_s, rows}}); });
    connect(m_table, &MotionTable::refused, this, &MotionPanel::refuse);
    connect(&player, &MotionPlayer::stateChanged, this, &MotionPanel::showPlaying);
}

void MotionPanel::refuse(const QString &why) { showIn(*m_problem, why); }

// trace: SCR-MOTION-01.E1, SCR-MOTION-01.S1
void MotionPanel::showStudies(const MotionStudies &studies) {
    const bool canMove = !studies.ways().isEmpty(), isBusy = studies.isRunning();
    showIn(*m_empty, canMove ? QString() : tr("Nothing can move yet. Add a joint."));
    m_joint->setVisible(!canMove);
    m_travel->setVisible(canMove);
    m_turn->setVisible(canMove);
    m_custom->setVisible(canMove);
    listStudies(studies);
    listMotors(studies);
    const auto *study = studies.chosen();
    const auto *result = studies.result();
    const bool moves = study && !study->presses(), hasRun = result && result->run && result->run->hasMoved();
    m_playing->setVisible(moves && hasRun);
    m_flags->setVisible(moves);
    if (moves) {
        m_collisions->setChecked(study->collisions);
        m_references->setChecked(study->references);
        m_references->setEnabled(study->collisions);
    }
    // The card with the curves has the button when there is one.
    m_run->setVisible(study && !isBusy && (!result || (result->isOutOfDate && !hasRun)));
    m_run->setText(result ? tr("Run again") : tr("Run"));
    m_stop->setVisible(isBusy || studies.isChecking());
    m_stop->setText(isBusy ? tr("Stop") : tr("Stop the check"));
    refuse(studies.problem());
    showResults(studies);
    m_table->setVisible(study && study->kind == "custom"_L1);
    if (study && study->kind == "custom"_L1)
        m_table->showStudy(*study, studies.ways());
    showPlaying();
}

void MotionPanel::listStudies(const MotionStudies &studies) {
    const QSignalBlocker quiet(*m_studies);
    m_studies->clear();
    for (const auto &study : studies.list())
        m_studies->addItem(study.name, study.id);
    m_kept->setVisible(!studies.list().isEmpty());
    if (const auto *study = studies.chosen())
        m_studies->setCurrentIndex(m_studies->findData(study->id));
}

/** One motor turns at a click; with several a menu asks which one. */
void MotionPanel::listMotors(const MotionStudies &studies) {
    const auto &motors = studies.motors();
    const bool asks = motors.size() > 1;
    disconnect(m_turn, &QPushButton::clicked, this, nullptr);
    m_turn->setMenu(asks ? m_motors : nullptr);
    if (!m_motors->isVisible()) {
        emptyMenu(*m_motors);
        for (const auto &[mate, name] : motors)
            m_motors->addAction(QString(name).replace(u'&', u"&&"_s), this, [this, mate] { emit testWanted({{u"kind"_s, u"turn"_s}, {u"mate"_s, mate}}); });
    }
    if (!asks)
        connect(m_turn, &QPushButton::clicked, this, [this, mate = motors.value(0).first] {
            QJsonObject asked{{u"kind"_s, u"turn"_s}};
            if (!mate.isEmpty())
                asked.insert(u"mate"_s, mate);
            emit testWanted(asked); // without a motor the core says what to do
        });
    disconnect(m_custom, &QPushButton::clicked, this, nullptr);
    if (!studies.ways().isEmpty())
        connect(m_custom, &QPushButton::clicked, this, [this, way = studies.ways().first()] { emit testWanted({{u"kind"_s, u"custom"_s}, {u"rows"_s, MotionTable::start(way)}}); });
}

void MotionPanel::clearRows() {
    while (auto *item = m_rows->takeAt(0)) {
        if (auto *row = item->widget()) {
            row->hide();
            row->deleteLater(); // a click on it may have led here
        }
        delete item;
    }
}

void MotionPanel::addRow(const QString &words, const QColor &colour) {
    auto *row = new QLabel(words);
    row->setWordWrap(true);
    showsWordsFrom(*row, WordsFrom::core);
    if (colour.isValid())
        colourWords(*row, colour);
    m_rows->addWidget(row);
}

QPushButton *MotionPanel::addButton(const QString &words) {
    auto *row = new SentenceButton;
    row->setText(words);
    row->setProperty("motionRow", true);
    row->setToolTip(tr("Shows this moment"));
    showsWordsFrom(*row, WordsFrom::core);
    m_rows->addWidget(row);
    return row;
}

// trace: SCR-MOTION-01.E6, SCR-MOTION-01.S5, R-MOT-009.C8
void MotionPanel::showResults(const MotionStudies &studies) {
    clearRows();
    const auto *result = studies.result();
    m_results->setVisible(result);
    m_all->hide();
    if (!result)
        return;
    showIn(*m_old, result->isOutOfDate ? tr("Out of date: something was changed since. This is what was true before.") : QString());
    m_old->setVisible(result->isOutOfDate);
    colourWords(*m_old, checkColour(palette()));
    if (result->presses) {
        showPresses(*result->presses, result->isOutOfDate);
    } else if (result->run) {
        const auto &run = *result->run;
        if (!run.problem.isEmpty())
            addRow(run.problem, checkColour(palette()));
        for (const auto &halt : run.halts)
            addRow(u"■ "_s + halt.words, wrongColour(palette()));
        showCollisions(*result);
        for (const auto &note : run.notes)
            addRow(note);
    }
    m_headline->setEnabled(!result->isOutOfDate);
}

void MotionPanel::showPresses(const ButtonPresses &presses, bool isOld) {
    const bool isGood = !isOld && presses.good && presses.unchecked.isEmpty();
    showIn(*m_headline, (isGood ? u"✓ "_s : QString()) + presses.headline);
    colourWords(*m_headline, isGood ? rightColour(palette()) : checkColour(palette()));
    for (const auto &one : presses.switches) {
        const bool reaches = one.end == "reaches"_L1, isOpen = one.end == "unchecked"_L1;
        addRow((reaches ? u"✓ "_s : isOpen ? u"? "_s : u"✖ "_s) + one.words, reaches ? rightColour(palette()) : isOpen ? checkColour(palette()) : wrongColour(palette()));
    }
    for (const auto &one : presses.unchecked)
        addRow(tr("Not checked: %1").arg(one));
}

// trace: SCR-MOTION-01.S2, SCR-MOTION-01.S3, SCR-MOTION-01.I2, R-MOT-009.C6, R-MOT-009.C7
void MotionPanel::showCollisions(const MotionResult &result) {
    const bool isHit = result.check == MotionResult::Check::done && result.collisions.verdict == "collides"_L1, isClear = result.isClear() && !result.isOutOfDate;
    showIn(*m_headline, (isHit ? u"✖ "_s : isClear ? u"✓ "_s : QString()) + result.headline());
    colourWords(*m_headline, isHit ? wrongColour(palette()) : isClear ? rightColour(palette()) : checkColour(palette()));
    if (result.check != MotionResult::Check::done)
        return;
    const auto &found = result.collisions;
    const auto more = [this](qsizetype count) {
        if (count > MOST_ROWS)
            addRow(tr("and %1 more").arg(count - MOST_ROWS));
    };
    const auto list = [&](const QList<MotionCollisions::Found> &all, bool isContact) {
        for (const auto &one : all.first(std::min<qsizetype>(all.size(), MOST_ROWS))) {
            auto *row = addButton((isContact ? u"✖ "_s : QString()) + one.words);
            row->setEnabled(!result.isOutOfDate); // the parts stand elsewhere now
            connect(row, &QPushButton::clicked, this, [this, one, isContact] { emit foundWanted(one, isContact); });
        }
        more(all.size());
    };
    list(found.contacts, true);
    m_all->setVisible(!found.contacts.isEmpty() && !result.isOutOfDate);
    if (!found.already.isEmpty())
        addRow(tr("These overlap before anything moves, and were not followed:"), checkColour(palette()));
    for (const auto &place : found.already.first(std::min<qsizetype>(found.already.size(), MOST_ROWS))) {
        auto *row = addButton(tr("%1 and %2 · %3", "two parts and what they share").arg(place.firstName, place.secondName, place.size));
        row->setEnabled(!result.isOutOfDate);
        connect(row, &QPushButton::clicked, this, [this, place] { emit overlapWanted(place); });
    }
    more(found.already.size());
    if (!found.clearances.isEmpty())
        addRow(tr("Tight clearances"));
    list(found.clearances, false);
    for (const auto &one : found.unchecked)
        addRow(tr("Not checked: %1").arg(one), checkColour(palette()));
    for (const auto &note : found.notes)
        addRow(note);
}

void MotionPanel::showPlaying() {
    m_play->setDefault(!m_player.isPlaying());
    m_play->setToolTip(m_player.wantsNoMotion() ? tr("Goes through the motion in steps, one each second, as reduced motion is on") : tr("Plays the motion from here"));
    m_speed->setCurrentIndex(std::max(0, int(MotionPlayer::speeds().indexOf(m_player.speed()))));
}

void MotionPanel::changeEvent(QEvent *event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange)
        emit coloursChanged();
}
