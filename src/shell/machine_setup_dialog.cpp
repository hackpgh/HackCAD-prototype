#include "machine_setup_dialog.h"

#include "air_cut_page.h"
#include "cards.h"
#include "form_rows.h"
#include "interface_scale.h"
#include "operation_panel_parts.h"
#include "screen_part.h"
#include "scroll_dialog.h"
#include "setup_field.h"
#include "steady_scroll_area.h"
#include "theme.h"
#include "translations.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QComboBox>
#include <QDate>
#include <QDir>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QStackedWidget>
#include <QTimer>
#include <QVBoxLayout>

#include <array>
#include <cstddef>
#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;
using setup_parts::lines, setup_parts::plainButton, setup_parts::say;

namespace {

/** A part of a page that a clause of the design describes. */
QVBoxLayout *addPart(QVBoxLayout &rows, QLatin1StringView clause, const QString &spoken) {
    auto *part = new QWidget;
    nameScreenPart(*part, clause, spoken);
    auto *own = new QVBoxLayout(part);
    own->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*own, 8);
    rows.addWidget(part);
    return own;
}

QVBoxLayout *newPage(QWidget &page) {
    auto *rows = new QVBoxLayout(&page);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 14);
    return rows;
}

QString day(const QString &date) {
    const auto read = QDate::fromString(date, Qt::ISODate);
    return read.isValid() ? QLocale().toString(read, QLocale::ShortFormat) : date;
}

/** Who saved a version of a machine, and what is different in it. */
// trace: R-CAM-029.C12
QString changeText(const QJsonObject &change) {
    auto text = MachineSetupDialog::tr("Version %1: %2, %3").arg(change["version"_L1].toInt()).arg(change["who"_L1].toString(), day(change["date"_L1].toString()));
    for (const auto &value : change["changes"_L1].toArray()) {
        const auto shown = [&value](QLatin1StringView of) {
            const auto one = value[of].toString();
            return one.isEmpty() ? MachineSetupDialog::tr("nothing") : one;
        };
        text += u"\n    "_s + MachineSetupDialog::tr("%1: was %2, now %3").arg(value["what"_L1].toString(), shown("old"_L1), shown("new"_L1));
    }
    return text;
}

} // namespace

MachineSetupDialog::MachineSetupDialog(Subject subject, MachineSetup::Places places, PostDialog::Work work, QWidget *parent)
    : QDialog(parent), m_subject(std::move(subject)), m_work(std::move(work)), m_setup(std::move(places)), m_heading(boldLabel({}, 2)), m_step(quietLabel({})), m_pages(new QStackedWidget) {
    setObjectName(u"DLG-CAM-04"_s);
    setWindowTitle(tr("Machine setup"));
    auto *content = new QWidget;
    auto *rows = new QVBoxLayout(content);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 10);
    auto *top = newFormRow();
    m_heading->setObjectName(u"setupHeading"_s);
    m_step->setObjectName(u"setupStep"_s);
    top->addWidget(m_heading, 1);
    top->addWidget(m_step);
    rows->addLayout(top);
    for (auto *page : {makeStart(), makeTravel(), makeSpindle(), makeBits(), makeAirCut(), makeResult()})
        m_pages->addWidget(page);
    rows->addWidget(m_pages, 1);
    m_problem = lines(u"setupProblem"_s);
    showsWordsFrom(*m_problem, WordsFrom::core);
    colourWords(*m_problem, wrongColour(palette()));
    rows->addWidget(m_problem);
    say(*m_problem, {});
    auto *scroll = scroll_dialog::fill(*this, content, makeButtons());
    m_scroll = scroll;
    connect(&m_setup, &MachineSetup::answered, this, &MachineSetupDialog::take);
    if (m_subject.machine.isEmpty())
        begin();
    else
        m_setup.open(m_subject.machine);
    m_wanted = [this, content, scroll] { return scroll_dialog::wantedSize(*this, *content, *scroll, *m_next, 560, 900); };
    scroll_dialog::fit(*this, m_wanted);
}

int MachineSetupDialog::step() const { return m_pages->currentIndex() + 1; }

SetupField *MachineSetupDialog::addField(QLayout &rows, int kind, const QString &field, const QString &label) {
    auto *made = new SetupField(SetupField::Kind(kind), field, label);
    m_fields.insert(field, made);
    connect(made, &SetupField::changed, this, [this](const QString &name, const QString &text) {
        m_asked = name;
        m_setup.set(name, text);
    });
    connect(made, &SetupField::typing, this, &MachineSetupDialog::refresh);
    rows.addWidget(made);
    return made;
}

// trace: DLG-CAM-04.E1, DLG-CAM-04.E12
QWidget *MachineSetupDialog::makeStart() {
    auto *page = new QWidget;
    auto *rows = newPage(*page);
    if (m_subject.machine.isEmpty()) {
        auto *part = addPart(*rows, "DLG-CAM-04.E1"_L1, tr("Start from"));
        auto *label = new QLabel(tr("Start from"));
        m_start = new QComboBox;
        m_start->setObjectName(u"setupStart"_s);
        operation_panel::mayBeNarrow(*m_start);
        showsWordsFrom(*m_start, WordsFrom::data);
        m_start->addItem(tr("Generic G-code machine"));
        for (const auto &machine : m_subject.machines)
            m_start->addItem(tr("Copy of %1").arg(machine["name"_L1].toString()));
        label->setBuddy(m_start);
        connect(m_start, &QComboBox::activated, this, &MachineSetupDialog::begin);
        part->addWidget(label);
        part->addWidget(m_start);
        m_startNote = quietLabel({});
        m_startNote->setObjectName(u"setupStartNote"_s);
        m_startNote->setWordWrap(true);
        part->addWidget(m_startNote);
    }
    addField(*addPart(*rows, "DLG-CAM-04.E12"_L1, tr("Name")), SetupField::Typed, u"name"_s, tr("Name"));
    rows->addStretch();
    return page;
}

/** Begins again with what is chosen; what came before is gone, for it was about another machine. */
void MachineSetupDialog::begin() {
    const int row = m_start->currentIndex();
    m_startNote->setText(row > 0 ? tr("The travel, the directions and corrections of the axes and the air-cut test are not copied: they are true only of the machine itself. "
                                      "The commands for a bit change are copied. They may hold positions of the other machine, and the air-cut test does not test them: compare them with this machine first.") : tr("Takes only the commands that every controller knows. All values are empty."));
    if (row > 0)
        m_setup.copy(m_subject.machines[row - 1]);
    else
        m_setup.begin();
}

// trace: DLG-CAM-04.E2, DLG-CAM-04.E3, R-CAM-029.C1, R-CAM-029.C3
QWidget *MachineSetupDialog::makeTravel() {
    auto *page = new QWidget;
    auto *rows = newPage(*page);
    auto *travel = addPart(*rows, "DLG-CAM-04.E2"_L1, tr("Travel"));
    m_jog = lines(u"setupJog"_s, tr("Move to one end, set the position to zero, move to the other end and type what you read."));
    travel->addWidget(m_jog);
    addField(*travel, SetupField::Typed, u"travel.x"_s, tr("Travel X"));
    addField(*travel, SetupField::Typed, u"travel.y"_s, tr("Travel Y"));
    addField(*travel, SetupField::Typed, u"travel.z"_s, tr("Travel Z"));
    auto *feeds = addPart(*rows, "DLG-CAM-04.E3"_L1, tr("Units and feeds"));
    addField(*feeds, SetupField::ChosenInRow, u"units"_s, tr("Units of its G-code"));
    addField(*feeds, SetupField::Typed, u"feed.xy"_s, tr("Highest feed X, Y"));
    addField(*feeds, SetupField::Typed, u"feed.z"_s, tr("Highest feed Z"));
    rows->addStretch();
    return page;
}

// trace: DLG-CAM-04.E4
QWidget *MachineSetupDialog::makeSpindle() {
    auto *page = new QWidget;
    auto *rows = newPage(*page);
    auto *part = addPart(*rows, "DLG-CAM-04.E4"_L1, tr("Spindle"));
    addField(*part, SetupField::Typed, u"spindle.lowest"_s, tr("Lowest speed"));
    addField(*part, SetupField::Typed, u"spindle.highest"_s, tr("Highest speed"));
    addField(*part, SetupField::ChosenInColumn, u"spindle.control"_s, tr("Who starts the spindle?"));
    rows->addStretch();
    return page;
}

// trace: DLG-CAM-04.E5, DLG-CAM-04.E6, DLG-CAM-04.E7
QWidget *MachineSetupDialog::makeBits() {
    auto *page = new QWidget;
    auto *rows = newPage(*page);
    auto *bits = addPart(*rows, "DLG-CAM-04.E5"_L1, tr("Bit changes"));
    addField(*bits, SetupField::ChosenInColumn, u"fileMode"_s, tr("Bits are changed"));
    addField(*bits, SetupField::ChosenInColumn, u"zRemeasure"_s, tr("Then Z is measured again with"));
    addField(*bits, SetupField::ChosenInColumn, u"bitsetterStart"_s, tr("Who starts the Bitsetter?"));
    auto *commands = addPart(*rows, "DLG-CAM-04.E6"_L1, tr("Bit-change commands"));
    commands->addWidget(new QLabel(tr("Bit-change commands")));
    m_commands = lines(u"setupCommands"_s);
    showsWordsFrom(*m_commands, WordsFrom::data);
    m_commands->setForegroundRole(QPalette::PlaceholderText);
    commands->addWidget(m_commands);
    auto *help = newFormRow();
    m_commandHelp = plainButton(tr("How staff set them up"), u"setupCommandHelp"_s);
    connect(m_commandHelp, &QPushButton::clicked, this, &MachineSetupDialog::showCommandHelp);
    help->addWidget(m_commandHelp);
    help->addStretch();
    commands->addLayout(help);
    auto *probe = addPart(*rows, "DLG-CAM-04.E7"_L1, tr("Probe"));
    addField(*probe, SetupField::ChosenInRow, u"probe"_s, tr("Is there a probe? It measures how flat a blank is."));
    auto *boards = addPart(*rows, "DLG-CAM-04.E13"_L1, tr("Circuit boards"));
    addField(*boards, SetupField::ChosenInRow, u"circuitBoards"_s, tr("Does it mill the circuit boards here? Mill this board then takes it without asking."));
    addField(*boards, SetupField::Typed, u"jumperHole"_s, tr("Hole for a jumper wire"))->setUsual(tr("0.9 mm"));
    addField(*boards, SetupField::Typed, u"jumperPad"_s, tr("Ring around it"))->setUsual(tr("2 mm"));
    rows->addStretch();
    return page;
}

QWidget *MachineSetupDialog::makeAirCut() {
    m_airCut = new AirCutPage;
    connect(m_airCut, &AirCutPage::saveWanted, this, [this] {
        const auto folder = m_work.askFolder(*this, m_subject.folder);
        if (folder.isEmpty())
            return;
        m_subject.folder = folder;
        saveTest();
    });
    connect(m_airCut, &AirCutPage::said, this, &MachineSetupDialog::bringInSight);
    connect(m_airCut, &AirCutPage::openWanted, this, [this] { m_work.openFolder(m_subject.folder); });
    connect(m_airCut, &AirCutPage::reported, this, [this](const QJsonObject &seen) {
        m_setup.report(seen);
        refresh();
    });
    return m_airCut;
}

void MachineSetupDialog::saveTest() {
    m_setup.test(m_subject.folder);
    refresh();
}

// trace: DLG-CAM-04.E10, DLG-CAM-04.E11
QWidget *MachineSetupDialog::makeResult() {
    auto *page = new QWidget;
    auto *rows = newPage(*page);
    auto *result = addPart(*rows, "DLG-CAM-04.E10"_L1, tr("Result"));
    m_result = boldLabel({}, 2);
    m_result->setObjectName(u"setupResult"_s);
    result->addWidget(m_result);
    m_missing = lines(u"setupMissing"_s);
    showsWordsFrom(*m_missing, WordsFrom::core);
    result->addWidget(m_missing);
    m_history = lines(u"setupHistory"_s);
    showsWordsFrom(*m_history, WordsFrom::data);
    result->addWidget(m_history);
    m_shareNote = lines(u"setupShareNote"_s);
    showsWordsFrom(*m_shareNote, WordsFrom::data);
    rows->addWidget(m_shareNote);
    auto *foot = newFormRow();
    m_share = plainButton(tr("Save to space library"), u"setupShare"_s);
    nameScreenPart(*m_share, "DLG-CAM-04.E11"_L1, tr("Save to space library"));
    connect(m_share, &QPushButton::clicked, this, [this] {
        m_setup.share(m_replaces);
        refresh();
    });
    foot->addWidget(m_share);
    foot->addStretch();
    rows->addLayout(foot);
    rows->addStretch();
    return page;
}

QLayout *MachineSetupDialog::makeButtons() {
    auto *row = newFormRow();
    m_close = plainButton(tr("Close"), u"setupClose"_s);
    m_close->setToolTip(tr("What you entered is kept"));
    connect(m_close, &QPushButton::clicked, this, &MachineSetupDialog::reject);
    m_back = plainButton(tr("Back"), u"setupBack"_s);
    connect(m_back, &QPushButton::clicked, this, [this] {
        commit();
        m_setup.keep();
        go(step() - 1);
    });
    m_next = plainButton(tr("Next"), u"setupNext"_s);
    m_next->setDefault(true);
    connect(m_next, &QPushButton::clicked, this, &MachineSetupDialog::goNext);
    row->addWidget(m_close);
    row->addStretch();
    row->addWidget(m_back);
    row->addWidget(m_next);
    return row;
}

/** Takes what was typed on this page and not given away yet, also when the field still has the keys. */
void MachineSetupDialog::commit() {
    for (auto *field : std::as_const(m_fields))
        if (m_pages->currentWidget()->isAncestorOf(field))
            field->commit();
}

/** The first value of a step without which it cannot be left; empty for none. */
QJsonObject MachineSetupDialog::stopper(int step) const {
    for (const auto &one : m_setup.answer()["open"_L1].toArray())
        if (one["step"_L1].toInt() == step && one["stops"_L1].toBool())
            return one.toObject();
    return {};
}

// trace: DLG-CAM-04.S1
void MachineSetupDialog::goNext() {
    if (step() == STEPS) {
        accept();
        return;
    }
    commit();
    refresh();
    if (!m_next->isEnabled())
        return; // a value was refused, or another one is missing
    m_setup.keep(step() == 1); // a machine that somebody named and went on with is there from now on
    go(step() + 1);
}

// trace: DLG-CAM-04.A1
void MachineSetupDialog::go(int step, bool focusField) {
    static const std::array HEADINGS{QT_TR_NOOP("Name and start"), QT_TR_NOOP("Travel, units and feeds"), QT_TR_NOOP("Spindle"), QT_TR_NOOP("Bit changes and probe"), QT_TR_NOOP("Air-cut test"), QT_TR_NOOP("Result")};
    m_pages->setCurrentIndex(step - 1);
    m_heading->setText(tr(HEADINGS[std::size_t(step - 1)]));
    m_step->setText(tr("step %1 of %2").arg(step).arg(STEPS));
    m_heading->setAccessibleName(tr("%1, step %2 of %3").arg(m_heading->text()).arg(step).arg(STEPS));
    say(*m_problem, {});
    m_replaces.clear();
    say(*m_shareNote, {});
    showStep();
    const auto wanted = stopper(step)["field"_L1].toString();
    if (auto *field = m_fields.value(wanted); field && (focusField || step > 1))
        field->takeFocus();
    else if (focusField)
        m_next->setFocus(Qt::OtherFocusReason);
    showTop();
    QAccessibleAnnouncementEvent event(this, m_heading->accessibleName());
    QAccessible::updateAccessibility(&event);
}

void MachineSetupDialog::take(const QString &action) {
    const auto &answer = m_setup.answer();
    const auto refusal = answer["refusal"_L1].toString();
    m_isLost = false;
    if (action == "set"_L1) {
        if (auto *field = m_fields.value(m_asked))
            field->refuse(answer["problems"_L1][m_asked].toString());
    } else if (action == "new"_L1 || action == "copy"_L1 || action == "open"_L1)
        for (auto *field : std::as_const(m_fields))
            field->refuse({});
    showFields();
    if (action == "test"_L1)
        takeTest();
    else if (action == "report"_L1)
        takeReport();
    else if (action == "share"_L1)
        takeShared();
    else
        say(*m_problem, refusal);
    if (std::exchange(m_isOpening, false)) {
        // trace: R-CAM-029.C7
        const auto open = answer["open"_L1].toArray();
        go(m_subject.machine.isEmpty() || open.isEmpty() ? 1 : open.first()["step"_L1].toInt(), true);
        // Only now is it known which fields this machine has. The layout knows them after this event.
        QTimer::singleShot(0, this, [this] { fitToScreen(*this, m_wanted()); });
    } else
        showStep();
    const bool isOnDisk = action == "keep"_L1 || action == "test"_L1 || action == "report"_L1 || action == "share"_L1;
    if (isOnDisk && (refusal.isEmpty() || action == "report"_L1)) // a bad result counts also when it could not be saved
        emit kept(m_setup.machine()["id"_L1].toString());
    if (m_isClosing && !m_setup.isRunning())
        // The setup is still in its own function; and what could not be kept stays in sight.
        QTimer::singleShot(0, this, [this, refusal] {
            m_isClosing = false;
            if (refusal.isEmpty())
                QDialog::done(Rejected);
            else {
                m_isLost = true;
                say(*m_problem, refusal + u'\n' + tr("Press Close again to close without keeping it."));
                refresh();
            }
        });
}

/** All steps are in one area that scrolls: a step would begin where somebody left the one before, with its heading out of sight. */
void MachineSetupDialog::showTop() {
    const auto go = [this] {
        m_scroll->horizontalScrollBar()->setValue(0);
        m_scroll->verticalScrollBar()->setValue(0);
    };
    go();
    QTimer::singleShot(0, m_scroll, go); // the layout of the new page comes after this event, and may move it
}

/** The window can be lower than its lines: what is new must not stay below its edge. */
void MachineSetupDialog::bringInSight(QWidget *line) {
    QTimer::singleShot(0, line, [this, line] { m_scroll->ensureWidgetVisible(line); });
}

void MachineSetupDialog::takeTest() {
    const auto &answer = m_setup.answer();
    const auto names = [&answer](QLatin1StringView of) {
        QStringList found;
        for (const auto &one : answer[of].toArray())
            found << one.toString();
        return found;
    };
    if (const auto files = names("files"_L1); !files.isEmpty())
        m_airCut->showSaved(QDir::toNativeSeparators(m_subject.folder), files.first(), names("earlier"_L1));
    if (const auto refusal = answer["refusal"_L1].toString(); !refusal.isEmpty())
        m_airCut->refuse(refusal);
    // The questions below it are in sight, and nothing gets smaller under the pointer. The layout knows the new lines after this event.
    QTimer::singleShot(0, this, [this] { fitToScreen(*this, m_wanted().expandedTo(size())); });
}

// trace: DLG-CAM-04.S2, DLG-CAM-04.S3
void MachineSetupDialog::takeReport() {
    const auto &answer = m_setup.answer();
    const auto refusal = answer["refusal"_L1].toString();
    QStringList sentences;
    for (const auto &one : answer["sentences"_L1].toArray())
        sentences << one.toString();
    const auto outcome = answer["outcome"_L1].toString();
    if (!outcome.isEmpty())
        m_airCut->showOutcome(sentences.join(u'\n'), outcome == "confirmed"_L1, outcome != "refused"_L1);
    if (!refusal.isEmpty()) {
        // trace: R-CAM-030.C14
        m_airCut->refuse(refusal);
        sentences.prepend(refusal);
    }
    if (outcome == "units"_L1) {
        // trace: R-CAM-030.C6
        go(2);
        say(*m_problem, sentences.join(u'\n'));
        bringInSight(m_problem);
        m_fields.value(u"units"_s)->takeFocus();
    }
    QAccessibleAnnouncementEvent event(this, sentences.join(u' '));
    QAccessible::updateAccessibility(&event);
}

/** Says that the space has it now, or who saved another version in between and what is different in that. */
// trace: R-CAM-029.C9, R-CAM-029.C11, R-CAM-029.C12
void MachineSetupDialog::takeShared() {
    const auto &answer = m_setup.answer();
    const auto refusal = answer["refusal"_L1].toString();
    m_replaces.clear();
    if (const auto newer = answer["newer"_L1].toObject(); !newer.isEmpty()) {
        m_replaces = newer["sharedAs"_L1].toString();
        m_replacedVersion = std::max(newer["version"_L1].toInt(), 1);
        const auto history = newer["history"_L1].toArray();
        const auto last = history.isEmpty() ? tr("Version %1").arg(m_replacedVersion) : changeText(history.last().toObject());
        say(*m_shareNote, tr("The space has another version of this machine than the one that yours is made from.\n%1\nTo save yours replaces it; the earlier version is kept in the folder \"machines-earlier\".").arg(last));
    } else
        say(*m_shareNote, refusal.isEmpty() ? tr("Saved to the space library. Every member of the space has this machine now.") : refusal);
    colourWords(*m_shareNote, refusal.isEmpty() && m_replaces.isEmpty() ? palette().color(QPalette::WindowText) : wrongColour(palette()));
    QAccessibleAnnouncementEvent event(this, m_shareNote->text());
    QAccessible::updateAccessibility(&event);
}

void MachineSetupDialog::showFields() {
    const auto &answer = m_setup.answer();
    const auto values = answer["fields"_L1].toObject();
    for (auto *field : std::as_const(m_fields))
        field->show(values[field->field()].toObject());
    const auto text = [&values](const QString &field) { return values[field]["text"_L1].toString(); };
    // One file for each bit begins with its own zero, so nothing is measured again within a file.
    const bool isWithin = text(u"fileMode"_s) != "bit"_L1;
    m_fields[u"zRemeasure"_s]->setVisible(isWithin);
    m_fields[u"bitsetterStart"_s]->setVisible(isWithin && text(u"zRemeasure"_s) == "bitsetter"_L1);
    const auto commands = answer["commands"_L1].toString();
    m_commands->setText(commands.isEmpty() ? tr("Not set up") : commands);
    m_commandHelp->setVisible(commands.isEmpty());
    m_airCut->show(m_setup.machine());
    showResult();
}

void MachineSetupDialog::showResult() {
    const auto &answer = m_setup.answer();
    const auto open = answer["open"_L1].toArray();
    m_result->setText(open.isEmpty() ? tr("Ready ✓") : tr("Not ready"));
    QStringList missing;
    for (const auto &one : open)
        missing << tr("Step %1: %2").arg(one["step"_L1].toInt()).arg(one["text"_L1].toString());
    if (!open.isEmpty())
        missing << tr("You can plan and simulate with this machine, but not post"); // trace: DLG-CAM-04.S4
    else if (m_setup.machine()["airCut"_L1].toString() != "confirmed"_L1)
        missing << tr("Nobody has run an air-cut test on this machine with HackCAD yet.");
    say(*m_missing, missing.join(u'\n'));
    QStringList history;
    for (const auto &one : m_setup.machine()["history"_L1].toArray())
        history.prepend(changeText(one.toObject()));
    say(*m_history, history.join(u'\n'));
}

/** Marks the first missing value of the page, and says what the buttons can do. */
void MachineSetupDialog::showStep() {
    const auto first = stopper(step())["field"_L1].toString();
    for (auto *field : std::as_const(m_fields))
        field->setMarked(field->field() == first);
    m_jog->setVisible(!first.startsWith("travel"_L1)); // the marked field says it then
    refresh();
}

void MachineSetupDialog::refresh() {
    const bool isBusy = m_setup.isRunning();
    bool isTyped = false, isRefused = false;
    for (const auto *field : std::as_const(m_fields))
        if (m_pages->currentWidget()->isAncestorOf(field)) {
            isTyped = isTyped || field->isPending();
            isRefused = isRefused || field->isRefused();
        }
    const bool isLast = step() == STEPS;
    m_back->setEnabled(step() > 1);
    m_next->setText(isLast ? tr("Done") : tr("Next"));
    m_next->setEnabled(isLast || (!isRefused && (isTyped || stopper(step()).isEmpty()))); // what is typed is looked at first
    m_airCut->setBusy(isBusy);
    if (m_start)
        m_start->setEnabled(m_setup.machine()["id"_L1].toString().isEmpty() && !isBusy);
    const bool isReady = m_setup.answer()["open"_L1].toArray().isEmpty();
    const bool hasSpace = !m_setup.places().space.isEmpty();
    m_share->setText(!m_replaces.isEmpty() ? tr("Replace version %1").arg(m_replacedVersion) : tr("Save to space library"));
    m_share->setAccessibleName(m_share->text());
    m_share->setEnabled(isReady && hasSpace && !isBusy);
    m_share->setToolTip(!isReady ? tr("Only a ready machine can be shared") : !hasSpace ? tr("Choose the folder of your space in the settings first") : tr("Every member of the space gets this machine, with your name and the date"));
}

/** What staff write into the file of the machine; HackCAD makes no form for commands that nobody here could check. */
// trace: DLG-CAM-04.E6
void MachineSetupDialog::showCommandHelp() {
    const auto machine = m_setup.machine();
    const auto file = machine["file"_L1].toString();
    const auto folder = QDir(m_setup.places().member).filePath(u"machines"_s);
    QMessageBox box(QMessageBox::Information, windowTitle(), tr("The commands for a bit change are written into the file of the machine"), QMessageBox::NoButton, this);
    box.setObjectName(u"setupCommandsHow"_s);
    box.setTextFormat(Qt::PlainText);
    const auto named = file.isEmpty() ? tr("the file with its name, which is there after you press Next") : file;
    box.setInformativeText(tr("Close this setup, then open %1 in the folder \"machines\" of your library with a text editor. Under \"template\", \"blocks\", write \"bit_change\": what the controller needs to lift the "
                              "bit clear, stop the spindle, pause and find Z again. {safe_height}, {tool_number} and {tool_name} are filled in by HackCAD. Take the lines from the manual of the controller, "
                              "and try them in air first. Finish the setup afterwards: HackCAD checks them again.")
                               .arg(named));
    auto *open = box.addButton(tr("Open folder"), QMessageBox::ActionRole);
    box.setDefaultButton(box.addButton(tr("Close"), QMessageBox::RejectRole));
    box.exec();
    if (box.clickedButton() == open)
        m_work.openFolder(folder);
}

// trace: DLG-CAM-04.I2, R-CAM-029.C8
void MachineSetupDialog::done(int result) {
    if (m_isClosing)
        return; // it goes as soon as the file is written
    if (m_isLost) {
        QDialog::done(result);
        return;
    }
    commit();
    m_setup.keep();
    if (m_setup.isRunning())
        m_isClosing = true;
    else
        QDialog::done(result);
}
