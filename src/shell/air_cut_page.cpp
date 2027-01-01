#include "air_cut_page.h"

#include "cards.h"
#include "form_rows.h"
#include "interface_scale.h"
#include "screen_part.h"
#include "setup_field.h"
#include "theme.h"
#include "translations.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QRadioButton>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;
using setup_parts::lines, setup_parts::plainButton, setup_parts::say;

namespace {

enum Answer { Yes = 1, No = 0 };

/** A length in mm as somebody writes it here, also with "mm" behind it. Another unit is not guessed. */
std::optional<double> millimetres(const QLineEdit &edit) {
    auto text = edit.text().trimmed();
    if (text.endsWith("mm"_L1))
        text = text.chopped(2).trimmed();
    bool isNumber = false;
    auto value = QLocale().toDouble(text, &isNumber);
    if (!isNumber)
        value = QLocale::c().toDouble(text, &isNumber);
    return isNumber && value > 0 && value < 100000 ? std::optional(value) : std::nullopt;
}

} // namespace

AirCutPage::AirCutPage(QWidget *parent) : QWidget(parent) {
    auto *rows = new QVBoxLayout(this);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 12);
    m_state = lines(u"airCutState"_s);
    rows->addWidget(m_state);
    rows->addWidget(makeTest());
    rows->addWidget(makeAnswers());
    m_outcome = lines(u"airCutOutcome"_s);
    showsWordsFrom(*m_outcome, WordsFrom::core);
    rows->addWidget(m_outcome);
    rows->addStretch();
    say(*m_outcome, {});
    refresh();
}

// trace: DLG-CAM-04.E8, R-CAM-030.C1
QWidget *AirCutPage::makeTest() {
    auto *part = new QWidget;
    nameScreenPart(*part, "DLG-CAM-04.E8"_L1, tr("Air-cut test"));
    auto *rows = new QVBoxLayout(part);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 6);
    rows->addWidget(lines(u"airCutWhat"_s, tr("A 50 mm square, a 50 mm circle and a 20 mm Z move. The spindle stays off, and the shapes are drawn 10 mm above zero.")));
    m_how = lines(u"airCutHow"_s);
    rows->addWidget(m_how);
    // trace: R-CAM-030.C1
    say(*m_how, tr("Take the bit out. A pen in its place draws the square. Jog X, Y and Z to about the middle of the machine and set the zero of all three there. Then measure the free room with a ruler from its tip, whatever is typed in as the travel: "
                   "60 mm each way along X and Y, 45 mm up and 30 mm down. With less than 30 mm in any direction, do not run it."));
    // The moves of the file, in its order and in the words of its first lines (steps_for() and AIR_BEGINNING in the core).
    rows->addWidget(lines(u"airCutFirst"_s, tr("Keep a hand on the emergency stop. The machine does this:\n"
                                               "1. Z goes up 1 mm, slowly, X goes right 1 mm and Y goes back 1 mm. After each it stands still for 5 seconds. Then it holds at stop 1.\n"
                                               "Stop at once if one goes the wrong way, goes much farther than 1 mm, or does not stand still after the first millimeter.\n"
                                               "2. Z goes up 4 mm, X goes right 4 mm and Y goes back 4 mm. It holds at stop 2. Each is now 5 mm from the zero. End the test if one is more than 6 mm. Read the height of Z.\n"
                                               "3. Z goes up 20 mm. It holds at stop 3. Read the height of Z again. If it is 20 mm higher, lay a board with paper under the pen, 15 mm below its tip.\n"
                                               "4. It goes to the front-left corner. Z goes down 15 mm. It draws the square and the circle. Z goes up 15 mm. Nothing stops in between: measure the square only after the end of the file.")));
    rows->addWidget(lines(u"airCutStops"_s, tr("At a stop it stands still until you press resume on the controller. Take your hands away first; the line at the stop says where it goes next. "
                                               "If it moves on by itself at a stop, stop it, and do not cut with files from HackCAD on this machine: it would not hold for a bit change either.")));
    auto *buttons = newFormRow();
    m_save = plainButton(tr("Save test file"), u"airCutSave"_s);
    connect(m_save, &QPushButton::clicked, this, &AirCutPage::saveWanted);
    m_open = plainButton(tr("Open folder"), u"airCutOpen"_s);
    connect(m_open, &QPushButton::clicked, this, &AirCutPage::openWanted);
    m_open->hide();
    buttons->addWidget(m_save);
    buttons->addWidget(m_open);
    buttons->addStretch();
    rows->addLayout(buttons);
    m_saved = lines(u"airCutSaved"_s);
    showsWordsFrom(*m_saved, WordsFrom::data);
    rows->addWidget(m_saved);
    m_older = lines(u"airCutOlder"_s);
    showsWordsFrom(*m_older, WordsFrom::data);
    rows->addWidget(m_older);
    m_problem = lines(u"airCutProblem"_s);
    showsWordsFrom(*m_problem, WordsFrom::core);
    rows->addWidget(m_problem);
    say(*m_saved, {});
    say(*m_older, {});
    say(*m_problem, {});
    return part;
}

QLineEdit *AirCutPage::addField(QLayout &row, const QString &text, const QString &name, bool isLength) {
    auto *label = new QLabel(text);
    auto *edit = new QLineEdit;
    edit->setObjectName(name);
    edit->setAccessibleName(isLength ? tr("%1 in mm").arg(text) : text);
    whenScaled(*edit, [edit] { edit->setFixedWidth(scaled(72)); });
    label->setBuddy(edit);
    connect(edit, &QLineEdit::textEdited, this, &AirCutPage::refresh);
    row.addWidget(label);
    row.addWidget(edit);
    if (isLength)
        row.addWidget(new QLabel(u"mm"_s));
    return edit;
}

/** Two round buttons for a question, of which none is chosen before somebody answers it. */
QButtonGroup *AirCutPage::pair(QLayout &row, const QString &name, const QString &yes, const QString &no, const QString &spoken) {
    auto *group = new QButtonGroup(this);
    for (const auto &[id, text] : {std::pair{Yes, yes}, std::pair{No, no}}) {
        auto *button = new QRadioButton(text);
        button->setObjectName(name + (id == Yes ? u"Yes"_s : u"No"_s));
        button->setAccessibleName(tr("%1: %2").arg(spoken, text));
        group->addButton(button, id);
        row.addWidget(button);
    }
    connect(group, &QButtonGroup::idClicked, this, &AirCutPage::refresh);
    return group;
}

// trace: DLG-CAM-04.E9
QWidget *AirCutPage::makeAnswers() {
    auto *part = new QWidget;
    nameScreenPart(*part, "DLG-CAM-04.E9"_L1, tr("What happened?"));
    auto *rows = new QVBoxLayout(part);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 6);
    rows->addWidget(boldLabel(tr("What happened?")));
    auto *test = newFormRow();
    m_number = addField(*test, tr("Number of the test that you ran"), u"airCutNumber"_s, false);
    test->addStretch();
    rows->addLayout(test);
    rows->addWidget(lines(u"airCutNumberFrom"_s, tr("It is in the first line of the file on the controller.")));
    m_tooFar = new QCheckBox(tr("It went much too far, so I stopped it"));
    m_tooFar->setObjectName(u"airCutTooFar"_s);
    connect(m_tooFar, &QCheckBox::toggled, this, &AirCutPage::refresh);
    rows->addWidget(m_tooFar);
    rows->addWidget(lines(u"airCutWays"_s, tr("Answer by where the bit goes over the work: first up, then to the right, then to the back, away from you. "
                                              "When the table moves instead, the table goes the other way: for the bit to go to the back, the table comes toward you.")));
    const std::array<QString, 3> axes{u"X"_s, u"Y"_s, u"Z"_s};
    const std::array<QString, 3> ways{tr("X, to the right"), tr("Y, to the back"), tr("Z, up first")};
    for (std::size_t axis = 0; axis < axes.size(); ++axis) {
        auto *row = newFormRow();
        auto *name = new QLabel(ways[axis]);
        whenScaled(*name, [name] { name->setMinimumWidth(scaled(96)); });
        row->addWidget(name);
        m_ways[axis] = pair(*row, u"airCutWay"_s + axes[axis], tr("Moved the right way"), tr("Moved the wrong way"), axes[axis]);
        row->addStretch();
        rows->addLayout(row);
    }
    rows->addWidget(lines(u"airCutMeasure"_s, tr("Measure the square that the pen drew, after the end of the file. "
                                                 "The numbers on the screen of the controller prove nothing.")));
    rows->addWidget(lines(u"airCutMeasureZ"_s, tr("For Z, read the height at stop 2 and at stop 3, while it stands still. The second is 20 mm higher. "
                                                  "A ruler reads to about half a millimeter, so HackCAD takes 0.5 mm as right and corrects nothing smaller.")));
    auto *sizes = newFormRow();
    m_width = addField(*sizes, tr("Measured width"), u"airCutWidth"_s);
    m_depth = addField(*sizes, tr("depth"), u"airCutDepth"_s);
    sizes->addStretch();
    rows->addLayout(sizes);
    auto *drop = newFormRow(); // in a row of its own, so that the window need not be wider than its text
    m_height = addField(*drop, tr("Z between stop 2 and stop 3"), u"airCutHeight"_s);
    drop->addStretch();
    rows->addLayout(drop);
    auto *circle = newFormRow();
    circle->addWidget(new QLabel(tr("The circle was round")));
    m_round = pair(*circle, u"airCutRound"_s, tr("Yes"), tr("No"), tr("The circle was round"));
    circle->addStretch();
    rows->addLayout(circle);
    auto *foot = newFormRow();
    m_check = plainButton(tr("Check the result"), u"airCutCheck"_s);
    connect(m_check, &QPushButton::clicked, this, [this] {
        QJsonObject seen{{u"test"_s, m_number->text().trimmed()}, {u"tooFar"_s, m_tooFar->isChecked()}};
        const std::array<QString, 3> names{u"x"_s, u"y"_s, u"z"_s};
        for (const auto &[name, group] : {std::pair{names[0], m_ways[0]}, std::pair{names[1], m_ways[1]}, std::pair{names[2], m_ways[2]}, std::pair{u"round"_s, m_round}})
            if (group->checkedId() >= 0) // nobody has to have seen an axis move when the test was stopped
                seen.insert(name, group->checkedId() == Yes);
        for (const auto &[name, edit] : {std::pair{u"width"_s, m_width}, std::pair{u"depth"_s, m_depth}, std::pair{u"height"_s, m_height}})
            if (const auto length = millimetres(*edit))
                seen.insert(name, *length);
        emit reported(seen);
    });
    m_hint = quietLabel({});
    m_hint->setObjectName(u"airCutHint"_s);
    m_hint->setWordWrap(true);
    foot->addWidget(m_check);
    foot->addWidget(m_hint, 1);
    rows->addLayout(foot);
    return part;
}

void AirCutPage::show(const QJsonObject &machine) {
    const auto state = machine["airCut"_L1].toString();
    m_isWaiting = !machine["airCutTest"_L1].toString().isEmpty();
    QStringList known;
    // trace: R-CAM-030.C13
    if (const auto failure = machine["spaceFailure"_L1].toString(); !failure.isEmpty())
        known << tr("Another member tested this machine, and the test %1. Your version of it is not ready until you save a new test file and that test confirms it.").arg(failure);
    else if (state == "confirmed"_L1)
        known << tr("The air-cut test of this machine is confirmed.");
    else if (state != "outstanding"_L1)
        known << tr("Nobody has run an air-cut test on this machine with HackCAD yet.");
    if (m_isWaiting) // trace: R-CAM-030.C12
        known << tr("A test file was saved for this machine, and nobody has reported what it showed. If somebody ran it, report it below.");
    say(*m_state, known.join(u' '));
    refresh();
}

// trace: R-CAM-030.C7
void AirCutPage::showSaved(const QString &folder, const QString &file, const QStringList &earlier) {
    say(*m_problem, {});
    say(*m_outcome, {});
    say(*m_saved, tr("Saved as %1 in %2").arg(file, folder));
    say(*m_older, earlier.isEmpty() ? QString() : tr("Older test files in this folder: %1. Do not run them. HackCAD does not delete them.").arg(earlier.join(u", "_s)));
    m_open->show();
    clear();
}

void AirCutPage::refuse(const QString &problem) {
    say(*m_problem, problem);
    colourWords(*m_problem, wrongColour(palette()));
    emit said(m_problem);
}

void AirCutPage::showOutcome(const QString &sentences, bool isGood, bool isCounted) {
    say(*m_problem, {});
    say(*m_outcome, sentences);
    colourWords(*m_outcome, isGood ? palette().color(QPalette::WindowText) : wrongColour(palette()));
    if (isCounted) { // the file of that test has no more answers to give
        for (auto *line : {m_saved, m_older})
            say(*line, {});
        m_open->hide();
        clear();
    }
    emit said(m_outcome);
}

void AirCutPage::setBusy(bool isBusy) {
    m_isBusy = isBusy;
    refresh();
}

void AirCutPage::clear() {
    for (auto *group : {m_ways[0], m_ways[1], m_ways[2], m_round}) {
        group->setExclusive(false);
        for (auto *button : group->buttons())
            button->setChecked(false);
        group->setExclusive(true);
    }
    m_tooFar->setChecked(false);
    for (auto *edit : {m_number, m_width, m_depth, m_height})
        edit->clear();
    refresh();
}

/** The questions are there once a test file was saved for the machine as it is now. After a wrong way or one much too far the run was stopped, so what was seen until then is enough. */
void AirCutPage::refresh() {
    if (!m_check)
        return; // still being made
    const auto isAny = [this](int answer) { return std::ranges::any_of(m_ways, [answer](const auto *group) { return group->checkedId() == answer; }); };
    const auto isSize = [](const QLineEdit &edit, bool isNeeded) { return millimetres(edit) || (!isNeeded && edit.text().trimmed().isEmpty()); };
    const bool isStopped = isAny(No) || m_tooFar->isChecked();
    const bool isAnswered = !m_number->text().trimmed().isEmpty() && (isStopped || (!isAny(-1) && m_round->checkedId() >= 0)) && isSize(*m_width, !isStopped) && isSize(*m_depth, !isStopped) &&
                            isSize(*m_height, !isStopped);
    m_save->setEnabled(!m_isBusy);
    for (auto *group : {m_ways[0], m_ways[1], m_ways[2], m_round})
        for (auto *button : group->buttons())
            button->setEnabled(m_isWaiting);
    m_tooFar->setEnabled(m_isWaiting);
    for (auto *edit : {m_number, m_width, m_depth, m_height})
        edit->setEnabled(m_isWaiting);
    m_check->setEnabled(m_isWaiting && isAnswered && !m_isBusy);
    m_hint->setText(!m_isWaiting ? tr("Save the test file and run it first") : isAnswered ? QString() : tr("Answer everything above"));
}
