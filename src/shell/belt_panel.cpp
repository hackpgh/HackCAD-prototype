#include "belt_panel.h"

#include "length_field.h"
#include "project.h"
#include "screen_part.h"
#include "sentence_button.h"
#include "translations.h"
#include "wrapped_label.h"

#include <QComboBox>
#include <QFormLayout>
#include <QJsonArray>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include <array>
#include <initializer_list>
#include <tuple>

using namespace Qt::StringLiterals;
using namespace operation_panel;

namespace {

constexpr std::array MICROSTEPS{8, 16, 32};
constexpr int MICROSTEPPING = 16;

/** Words above a button that does something about them. */
QWidget *offerOf(WrappedLabel &words, QPushButton &button) {
    auto *row = new QWidget;
    auto *lines = new QVBoxLayout(row);
    lines->setContentsMargins(0, 0, 0, 0);
    words.keepAllLines();
    showsWordsFrom(words, WordsFrom::core);
    lines->addWidget(&words);
    lines->addWidget(&button, 0, Qt::AlignLeft);
    return row;
}

} // namespace

BeltPanel::BeltPanel(Project &project, QWidget *parent)
    : AssemblyToolPanel(parent), m_kind(new QComboBox), m_microsteps(new QComboBox), m_loop(new LengthField(project)), m_slot(new LengthField(project)),
      m_ratio(new QLabel), m_length(new QLabel), m_buy(new QLabel), m_firmware(new QLabel), m_problem(new QLabel), m_warning(new QLabel), m_move(new WrappedLabel),
      m_line(new WrappedLabel), m_lengths(new QWidget), m_steps(new QWidget), m_moveIt(new QPushButton(tr("Move it"))), m_lineUp(new QPushButton(tr("Line up pulleys"))) {
    auto *layout = panelLayout(*this);
    auto *fields = new QWidget;
    m_form = formOf(*fields);
    m_form->setRowWrapPolicy(QFormLayout::WrapLongRows);

    auto *picks = new QWidget;
    auto *rows = formOf(*picks);
    rows->setRowWrapPolicy(QFormLayout::WrapLongRows);
    const std::array names{tr("Pulley"), tr("Idler"), tr("Clamp on")};
    const std::array tips{tr("The pulley on the shaft of the motor"), tr("The pulley at the other end, which turns freely or drives a second shaft"),
                          tr("The part that the belt pulls, such as a carriage. The clamp is put on it.")};
    for (const auto pick : {Pulley, Idler, Clamp}) {
        auto *button = m_places[pick] = new SentenceButton;
        button->setObjectName(u"beltPick-"_s + QString::number(pick));
        button->setCheckable(true);
        button->setToolTip(tips[pick]);
        auto *label = new QLabel(names[pick]);
        label->setBuddy(button);
        rows->addRow(label, button);
        connect(button, &QPushButton::clicked, this, [this, pick] {
            m_wanted = pick;
            showPicks();
        });
    }
    nameScreenPart(*picks, "DLG-MOTION-02.E1"_L1, tr("Pulleys and clamp"));
    m_parts.append({picks, "DLG-MOTION-02.E1"_L1});
    m_form->addRow(picks);

    m_kind->setObjectName(u"beltKind"_s);
    m_kind->addItem(tr("Open belt with clamp"), false);
    m_kind->addItem(tr("Closed loop"), true);
    m_kind->setToolTip(tr("An open belt is cut to length and held by a clamp. A closed loop is bought in fixed lengths, and the idler is moved to fit it."));
    mayBeNarrow(*m_kind);
    addPart(m_parts, *m_form, tr("Belt"), m_kind, rowOf(m_kind), "DLG-MOTION-02.E2"_L1);

    m_loop->setObjectName(u"beltLoop"_s);
    m_loop->setAccessibleName(tr("Closed loop of"));
    m_loop->explain(tr("The nearest closed loop of the library, or type the length of one that you have"));
    m_loopRow = addPart(m_parts, *m_form, tr("Closed loop of"), m_loop, rowOf(m_loop), "DLG-MOTION-02.E7"_L1);
    m_slot->setObjectName(u"beltSlot"_s);
    m_slot->setAccessibleName(tr("Idler slot ±"));
    m_slot->explain(tr("How far the idler can be moved to each side. With it a loop that needs more is refused."));
    m_slotRow = addPart(m_parts, *m_form, tr("Idler slot ±"), m_slot, rowOf(m_slot), "DLG-MOTION-02.E8"_L1);

    m_ratio->setObjectName(u"beltRatio"_s);
    m_ratio->setWordWrap(true);
    m_ratioRow = addPart(m_parts, *m_form, tr("Ratio"), m_ratio, rowOf(m_ratio), "DLG-MOTION-02.E3"_L1);

    auto *lengths = new QVBoxLayout(m_lengths);
    lengths->setContentsMargins(0, 0, 0, 0);
    m_length->setObjectName(u"beltLength"_s);
    m_buy->setObjectName(u"beltBuy"_s);
    m_buy->setToolTip(tr("5 % more than the loop for the ends in the clamp, up to the next 50 mm"));
    auto bold = m_buy->font();
    bold.setBold(true);
    m_buy->setFont(bold);
    lengths->addWidget(m_length);
    lengths->addWidget(m_buy);
    addPart(m_parts, *m_form, tr("Length"), m_length, m_lengths, "DLG-MOTION-02.E4"_L1);

    auto *steps = formOf(*m_steps);
    steps->setRowWrapPolicy(QFormLayout::WrapLongRows);
    m_firmware->setObjectName(u"beltFirmware"_s);
    m_firmware->setWordWrap(true);
    showsWordsFrom(*m_firmware, WordsFrom::core);
    m_firmware->setTextInteractionFlags(Qt::TextSelectableByMouse);
    steps->addRow(headingOf(tr("For the firmware")));
    steps->addRow(m_firmware);
    m_microsteps->setObjectName(u"beltMicrosteps"_s);
    m_microsteps->setToolTip(tr("Into how many parts the driver board of the motor splits each step"));
    for (const int part : MICROSTEPS)
        m_microsteps->addItem(u"1/%1"_s.arg(part), part);
    auto *split = new QLabel(tr("Microstepping"));
    split->setBuddy(m_microsteps);
    steps->addRow(split, m_microsteps);
    nameScreenPart(*m_steps, "DLG-MOTION-02.E5"_L1, tr("For the firmware"));
    m_parts.append({m_steps, "DLG-MOTION-02.E5"_L1});
    m_form->addRow(m_steps);
    m_line->setObjectName(u"beltLine"_s);
    m_lineUp->setObjectName(u"beltLineUp"_s);
    m_lineUp->setToolTip(tr("Moves the other pulleys along their shafts to the level of that of the motor"));
    m_form->addRow(m_lineRow = offerOf(*m_line, *m_lineUp));
    m_move->setObjectName(u"beltMove"_s);
    m_moveIt->setObjectName(u"beltMoveIt"_s);
    m_moveIt->setToolTip(tr("Moves the idler so that the loop is tight"));
    m_moveRow = offerOf(*m_move, *m_moveIt);
    nameScreenPart(*m_moveRow, "DLG-MOTION-02.E6"_L1, tr("Move the idler"));
    m_parts.append({m_moveRow, "DLG-MOTION-02.E6"_L1});
    m_form->addRow(m_moveRow);
    addScrolled(*layout, fields);

    m_foot = addFoot(*layout);
    showsWordsFrom(*m_problem, WordsFrom::core);
    m_problem->setObjectName(u"beltProblem"_s);
    m_problem->setWordWrap(true);
    m_foot->addRow(m_problem);
    showsWordsFrom(*m_warning, WordsFrom::core);
    m_warning->setObjectName(u"beltWarning"_s);
    m_warning->setWordWrap(true);
    m_foot->addRow(m_warning);
    const auto buttons = addOkCancel(*layout, "belt"_L1);
    attachStatus(*this, *m_foot, *m_problem, m_warning, *buttons.ok);
    connect(buttons.ok, &QPushButton::clicked, this, &BeltPanel::accepted);
    connect(buttons.cancel, &QPushButton::clicked, this, &BeltPanel::cancelled);

    connect(m_kind, &QComboBox::activated, this, [this] {
        for (const auto &name : {"loop"_L1, "slot"_L1, "move_idler"_L1})
            m_asked.remove(name);
        showPicks();
        ask(u"closed"_s, isClosed());
    });
    connect(m_loop, &LengthField::lengthChanged, this, [this](double length) { ask(u"loop"_s, length); });
    connect(m_slot, &LengthField::lengthChanged, this, [this](double slot) { ask(u"slot"_s, slot); });
    connect(m_microsteps, &QComboBox::activated, this, [this] { ask(u"microsteps"_s, m_microsteps->currentData().toInt()); });
    connect(m_moveIt, &QPushButton::clicked, this, [this] { ask(u"move_idler"_s, true); });
    connect(m_lineUp, &QPushButton::clicked, this, [this] { ask(u"line_up"_s, true); });
    for (auto *field : std::initializer_list<QWidget *>{m_kind, m_loop, m_slot, m_microsteps})
        field->installEventFilter(this);
    begin();
    refuse({});
    warn({});
    nameParts(false);
}

void BeltPanel::begin() {
    m_isNew = true;
    m_asked = {};
    m_picked = {};
    m_fixed.clear();
    m_wanted = Pulley;
    m_kind->setCurrentIndex(0);
    m_microsteps->setCurrentIndex(m_microsteps->findData(MICROSTEPPING));
    m_slot->setLength(0);
    m_loop->setLength(0);
    showPicks();
    showResults({});
    setAcceptable(false);
}

void BeltPanel::change(const LinkList::Belt &belt, const QStringList &names) {
    begin();
    m_isNew = false;
    m_fixed = names;
    m_kind->setCurrentIndex(belt.isClosed ? 1 : 0);
    m_slot->setLength(belt.slot.value_or(0));
    showPicks();
}

void BeltPanel::enter() { m_isNew ? m_places[Pulley]->setFocus() : m_kind->setFocus(); }

bool BeltPanel::isClosed() const { return m_kind->currentData().toBool(); }

bool BeltPanel::isPlaced() const {
    return !m_isNew || (!m_picked[Pulley].id.isEmpty() && !m_picked[Idler].id.isEmpty() && (isClosed() || !m_picked[Clamp].id.isEmpty()));
}

void BeltPanel::take(const Picked &picked) {
    if (!m_isNew)
        return;
    m_picked[m_wanted] = picked;
    m_asked.remove("move_idler"_L1); // these were about the pulleys that were there
    m_asked.remove("line_up"_L1);
    for (const auto pick : {Clamp, Idler, Pulley})
        if (m_picked[pick].id.isEmpty())
            m_wanted = pick;
    showPicks();
    emit edited();
}

void BeltPanel::showPicks() {
    const std::array missing{tr("Click the pulley of the motor"), tr("Click the idler"), isClosed() ? tr("Click a part, if the belt pulls one") : tr("Click where the belt clamps")};
    const std::array names{tr("Pulley"), tr("Idler"), tr("Clamp on")};
    for (const auto pick : {Pulley, Idler, Clamp}) {
        auto *button = m_places[pick];
        const auto &its = m_isNew ? m_picked[pick].name : m_fixed.value(pick);
        button->setEnabled(m_isNew);
        button->setChecked(m_isNew && pick == m_wanted);
        button->setText(!its.isEmpty() ? its : m_isNew ? missing[pick] : tr("none", "no part is clamped"));
        button->setAccessibleName(its.isEmpty() ? missing[pick] : tr("%1: %2", "what was picked, as in: Idler: GT2 idler").arg(names[pick], its));
    }
    m_form->setRowVisible(m_loopRow, isClosed());
    m_form->setRowVisible(m_slotRow, isClosed());
}

QString BeltPanel::hint() const {
    if (!m_isNew)
        return tr("Change the belt, then OK");
    if (m_picked[Pulley].id.isEmpty() && m_wanted == Pulley)
        return tr("Click the pulley, then the idler, then where the belt clamps");
    if (isPlaced())
        return tr("OK makes the belt drive");
    return m_wanted == Pulley ? tr("Now click the pulley of the motor") : m_wanted == Idler ? tr("Now click the idler") : tr("Now click where the belt clamps");
}

void BeltPanel::ask(const QString &name, const QJsonValue &value) {
    if (m_isFilling)
        return;
    m_asked.insert(name, value);
    emit edited();
}

QJsonObject BeltPanel::arguments() const {
    auto all = m_asked;
    if (!m_isNew)
        return all;
    all.insert("pulley"_L1, m_picked[Pulley].id);
    all.insert("idlers"_L1, QJsonArray{m_picked[Idler].id});
    if (!m_picked[Clamp].id.isEmpty())
        all.insert("clamp"_L1, m_picked[Clamp].id);
    return all;
}

void BeltPanel::read() {
    for (auto *field : {m_loop, m_slot})
        if (field->hasFocus())
            field->read();
}

void BeltPanel::showResults(const QJsonObject &link) {
    const auto belt = link["belt"_L1].toObject();
    m_form->setRowVisible(m_ratioRow, !link.isEmpty());
    m_form->setRowVisible(m_lengths, belt.contains("loopText"_L1));
    m_form->setRowVisible(m_steps, link.contains("firmware"_L1));
    const auto amount = link["amount"_L1].toString();
    m_ratio->setText(link["turns"_L1].toBool() ? link["ratio"_L1].toString() : tr("%1 per motor turn", "how far a belt goes, such as 40 mm").arg(amount));
    m_length->setText(tr("Loop %1", "the length of a belt round its pulleys").arg(belt["loopText"_L1].toString()));
    m_buy->setText(belt.contains("stockText"_L1) ? tr("Buy the closed loop of %1").arg(belt["stockText"_L1].toString())
                                                 : tr("Buy %1", "a length of belt").arg(belt["buyText"_L1].toString()));
    m_buy->setVisible(belt.contains("stockText"_L1) || belt.contains("buyText"_L1));
    m_firmware->setText(link["firmware"_L1].toString());
    m_line->showText(belt["lineText"_L1].toString());
    m_form->setRowVisible(m_lineRow, belt.contains("lineText"_L1));
    m_move->showText(belt["moveText"_L1].toString());
    m_form->setRowVisible(m_moveRow, belt.contains("moveText"_L1));
}

void BeltPanel::show(const QJsonObject &plan) {
    m_isFilling = true;
    const bool fits = plan["fits"_L1].toBool();
    const auto link = plan["link"_L1].toObject();
    const auto belt = link["belt"_L1].toObject();
    showResults(link);
    if (fits) {
        if (belt.contains("stock"_L1))
            m_loop->setLength(belt["stock"_L1].toDouble());
        m_microsteps->setCurrentIndex(m_microsteps->findData(link["microsteps"_L1].toInt(MICROSTEPPING)));
    }
    QStringList remarks;
    const auto add = [&](const QJsonValue &list) {
        for (const auto &one : list.toArray())
            if (const auto words = one.toString(); !remarks.contains(words))
                remarks << words;
    };
    QStringList met;
    for (const auto &one : plan["blocked"_L1].toArray())
        met << one["name"_L1].toString();
    if (!met.isEmpty())
        remarks << tr("The belt runs into %1, drawn in red.", "one or more parts").arg(locale().createSeparatedList(met));
    add(belt["remarks"_L1]);
    add(plan["remarks"_L1]);
    warn(remarks.join(u' '));
    refuse(isPlaced() ? plan["reason"_L1].toString() : QString());
    setAcceptable(fits && isPlaced() && (m_isNew || !m_asked.isEmpty()));
    m_isFilling = false;
}

QString BeltPanel::sentence() const {
    QStringList all;
    for (const auto *label : std::initializer_list<const QLabel *>{m_problem, m_ratio, m_length, m_buy, m_firmware, m_line, m_move, m_warning})
        if (label->isVisibleTo(this) && !label->text().isEmpty())
            all << (label->text().endsWith(u'.') ? label->text() : label->text() + u'.');
    return all.join(u' ');
}

bool BeltPanel::eventFilter(QObject *watched, QEvent *event) {
    if (!isEnter(watched, event))
        return ToolPanel::eventFilter(watched, event);
    read();
    emit accepted();
    return true;
}
