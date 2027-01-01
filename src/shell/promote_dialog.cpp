#include "promote_dialog.h"

#include "board_rules_fields.h"
#include "board_words.h"
#include "cards.h"
#include "interface_scale.h"
#include "length_field.h"
#include "machine_library.h"
#include "operation_panel_parts.h"
#include "project.h"
#include "screen_part.h"
#include "scroll_dialog.h"
#include "steady_scroll_area.h"
#include "stock_facts.h"
#include "theme.h"
#include "translations.h"
#include "wrapped_label.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr int MOST_HOLES = 100, COLUMNS = 24, ROWS = 18; ///< As for a new perfboard (R-ELEC-003 C5, C8).

/** The words of the parts that a board shall get: names from the core. */
QStringList textsOf(const QJsonValue &list) {
    QStringList result;
    for (const auto &one : list.toArray())
        result << one.toString();
    return result;
}

WrappedLabel *note(const QString &name, QVBoxLayout &column, bool isWrong = false) {
    auto *label = new WrappedLabel;
    label->setObjectName(name);
    label->setMostLines(4);
    auto policy = label->sizePolicy();
    policy.setHorizontalPolicy(QSizePolicy::Ignored); // it takes the width of the dialog and does not make one
    label->setSizePolicy(policy);
    if (isWrong)
        colourWords(*label, wrongColour(label->palette()));
    label->showText({});
    column.addWidget(label);
    return label;
}

/** A column in a row of the form. */
std::pair<QWidget *, QVBoxLayout *> columnOf(QLatin1StringView id, const QString &spoken) {
    auto *box = new QWidget;
    nameScreenPart(*box, id, spoken);
    auto *column = new QVBoxLayout(box);
    setScaledMargins(*column, 0);
    setScaledSpacing(*column, 5);
    return {box, column};
}

QComboBox *listOf(const QString &name, const QString &spoken) {
    auto *list = new QComboBox;
    list->setObjectName(name);
    list->setAccessibleName(spoken);
    operation_panel::mayBeNarrow(*list);
    return list;
}

} // namespace

// trace: R-ELEC-017.C4, DLG-ELEC-02.E1, E7, E8, S1, S2, S3, I3, A1
PromoteDialog::PromoteDialog(Project &project, const QString &layout, const QString &type, QWidget *parent)
    : QDialog(parent), m_project(project), m_layout(layout), m_type(type), m_reader(project, u"promote_plan"_s, [this](const QJsonObject &plan) { take(plan); }) {
    nameScreenPart(*this, "DLG-ELEC-02"_L1, tr("Promote"));
    setWindowTitle(isMilled() ? tr("Promote to a milled board") : tr("Promote to a perfboard"));
    auto *content = new QWidget;
    auto *column = new QVBoxLayout(content);
    column->setContentsMargins({});
    setScaledSpacing(*column, 12);
    auto *fields = new QWidget;
    m_form = new QFormLayout(fields);
    setScaledMargins(*m_form, 0);
    m_form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    column->addWidget(fields);
    if (isMilled())
        addMilled();
    else
        addHoles();
    m_railBox = new QWidget;
    nameScreenPart(*m_railBox, "DLG-ELEC-02.E6"_L1, tr("Rail names"));
    m_rails = new QFormLayout(m_railBox);
    setScaledMargins(*m_rails, 0);
    m_form->addRow(tr("Rail names"), m_railBox);
    m_form->setRowVisible(m_railBox, false);
    m_problem = note(u"promoteProblem"_s, *column, true);
    showsWordsFrom(*m_problem, WordsFrom::core);
    m_beside = note(u"promoteBeside"_s, *column);
    m_off = note(u"promoteOff"_s, *column);
    m_unwired = note(u"promoteUnwired"_s, *column);

    m_promote = new QPushButton(tr("Promote"));
    nameScreenPart(*m_promote, "DLG-ELEC-02.E7"_L1, tr("Promote"));
    m_promote->setDefault(true);
    m_promote->setEnabled(false);
    auto *cancel = new QPushButton(tr("Cancel"));
    cancel->setObjectName(u"promoteCancel"_s);
    cancel->setAutoDefault(false);
    auto *buttons = new QHBoxLayout;
    buttons->addStretch(1);
    buttons->addWidget(cancel);
    buttons->addWidget(m_promote);
    const auto *scroll = scroll_dialog::fill(*this, content, buttons);
    const auto wantedSize = [this, content, scroll] { return scroll_dialog::wantedSize(*this, *content, *scroll, *m_promote, 520); };
    m_grow = [this, wantedSize] { fitToScreen(*this, size().expandedTo(wantedSize())); };
    connect(m_promote, &QPushButton::clicked, this, &PromoteDialog::promoteWanted);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    scroll_dialog::fit(*this, wantedSize);
    m_size->setFocus();
    read();
}

/** Two choices of which one is on, the first one from the start. */
QWidget *PromoteDialog::pair(QLatin1StringView id, const QString &spoken, QButtonGroup *&group, const QStringList &names, const QStringList &words, bool isColumn) {
    auto *box = new QWidget;
    nameScreenPart(*box, id, spoken);
    auto *row = new QBoxLayout(isColumn ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight, box);
    setScaledMargins(*row, 0);
    setScaledSpacing(*row, isColumn ? 6 : 12);
    group = new QButtonGroup(this);
    for (int i = 0; i < names.size(); ++i) {
        auto *choice = new QRadioButton(words[i]);
        choice->setObjectName(names[i]);
        choice->setChecked(i == 0);
        group->addButton(choice, i);
        row->addWidget(choice);
    }
    row->addStretch(1);
    connect(group, &QButtonGroup::idToggled, this, [this](int, bool on) {
        if (on)
            read();
    });
    return box;
}

// trace: DLG-ELEC-02.E1, E2, E3, E4, E5
void PromoteDialog::addMilled() {
    const auto [size, sizes] = columnOf("DLG-ELEC-02.E1"_L1, tr("Board size"));
    m_size = listOf(u"promoteSize"_s, tr("Board size"));
    m_size->addItem(tr("Fit to parts"));
    sizes->addWidget(m_size);
    m_tooSmall = note(u"promoteTooSmall"_s, *sizes, true);
    showsWordsFrom(*m_tooSmall, WordsFrom::core);
    m_form->addRow(tr("Board size"), size);

    m_form->addRow(tr("Copper sides"), pair("DLG-ELEC-02.E2"_L1, tr("Copper sides"), m_copper, {u"promoteSingle"_s, u"promoteDouble"_s}, {tr("Single-sided"), tr("Double-sided")}, false));

    const auto [bit, bits] = columnOf("DLG-ELEC-02.E3"_L1, tr("Machine and bit"));
    m_machine = listOf(u"promoteMachine"_s, tr("Machine"));
    m_bit = listOf(u"promoteBit"_s, tr("Bit that cuts around the traces"));
    bits->addWidget(m_machine);
    bits->addWidget(m_bit);
    m_rules = note(u"promoteRules"_s, *bits);
    m_reach = note(u"promoteReach"_s, *bits, true);
    m_form->addRow(tr("Machine and bit"), bit);
    showBits({});

    m_sideBox = pair("DLG-ELEC-02.E4"_L1, tr("Parts side"), m_side, {u"promoteBare"_s, u"promoteOnCopper"_s}, {tr("Bare side (solder on the copper side)"), tr("Copper side")}, true);
    m_form->addRow(tr("Parts side"), m_sideBox);
    m_form->addRow(tr("Priority"), pair("DLG-ELEC-02.E5"_L1, tr("Priority"), m_priority, {u"promoteJumpers"_s, u"promoteSmallest"_s}, {tr("Fewest jumpers"), tr("Smallest board")}, false));
    m_priority->button(1)->setToolTip(tr("Moves the parts as close together as they go. It counts only with “Fit to parts”."));
    connect(m_copper, &QButtonGroup::idToggled, this, [this] { m_form->setRowVisible(m_sideBox, m_copper->checkedId() == 0); }); // with copper on both there is no bare side
    connect(m_size, &QComboBox::activated, this, &PromoteDialog::read);
    connect(m_bit, &QComboBox::activated, this, &PromoteDialog::read);
    connect(m_machine, &QComboBox::activated, this, &PromoteDialog::showReach);
}

// trace: DLG-ELEC-02.E8
void PromoteDialog::addHoles() {
    const auto [size, sizes] = columnOf("DLG-ELEC-02.E8"_L1, tr("Perfboard size"));
    m_size = listOf(u"promoteHoles"_s, tr("Perfboard size"));
    m_size->addItems({tr("Fit to parts"), tr("Columns × rows")});
    const auto count = [this](const QString &name, const QString &spoken, int holes) {
        auto *made = new QSpinBox;
        made->setObjectName(name);
        made->setAccessibleName(spoken);
        made->setRange(1, MOST_HOLES);
        made->setValue(holes);
        made->setEnabled(false);
        connect(made, &QSpinBox::valueChanged, this, &PromoteDialog::read);
        return made;
    };
    m_columns = count(u"promoteColumns"_s, tr("Columns"), COLUMNS);
    m_rows = count(u"promoteRows"_s, tr("Rows"), ROWS);
    auto *row = new QHBoxLayout;
    setScaledSpacing(*row, 6);
    row->addWidget(m_size, 1);
    row->addWidget(m_columns);
    row->addWidget(new QLabel(u"×"_s));
    row->addWidget(m_rows);
    sizes->addLayout(row);
    m_tooSmall = note(u"promoteTooSmall"_s, *sizes, true);
    showsWordsFrom(*m_tooSmall, WordsFrom::core);
    m_form->addRow(tr("Perfboard size"), size);
    connect(m_size, &QComboBox::activated, this, [this](int chosen) {
        for (auto *one : {m_columns, m_rows})
            one->setEnabled(chosen == 1);
        read();
    });
}

QJsonObject PromoteDialog::wanted() const {
    QJsonObject args{{u"layout"_s, m_layout}, {u"type"_s, m_type}};
    if (isMilled()) {
        if (const auto size = m_size->currentData().toSizeF(); size.isValid()) {
            args[u"width"_s] = size.width();
            args[u"height"_s] = size.height();
        }
        const bool isDouble = m_copper->checkedId() == 1;
        args[u"copper"_s] = isDouble ? 2 : 1;
        args[u"side"_s] = !isDouble && m_side->checkedId() == 1 ? u"bottom"_s : u"top"_s;
        args[u"priority"_s] = m_priority->checkedId() == 1 ? u"size"_s : u"jumpers"_s;
        args[u"bit"_s] = m_bit->currentData().toJsonObject();
    } else if (m_size->currentIndex() == 1) {
        args[u"columns"_s] = m_columns->value();
        args[u"rows"_s] = m_rows->value();
    }
    QJsonObject rails;
    for (auto one = m_names.cbegin(); one != m_names.cend(); ++one)
        if (const auto name = one.value()->currentText().trimmed(); !name.isEmpty())
            rails[one.key()] = name;
    if (!rails.isEmpty())
        args[u"rails"_s] = rails;
    return args;
}

// What there is to choose from ---------------------------------------------------------------------------------------------------

// trace: R-ELEC-017.C5
void PromoteDialog::showBlanks(const QList<LibraryStock> &stocks) {
    if (!isMilled())
        return;
    const auto chosen = m_size->currentData();
    QList<QSizeF> sizes;
    for (const auto &stock : stocks) {
        const QSizeF size(std::max(stock.actual.width, stock.actual.length), std::min(stock.actual.width, stock.actual.length));
        if (stock.material.compare("Circuit board"_L1, Qt::CaseInsensitive) == 0 && !size.isEmpty() && !sizes.contains(size))
            sizes << size;
    }
    std::ranges::sort(sizes, {}, [](const QSizeF &size) { return size.width() * size.height(); });
    while (m_size->count() > 1)
        m_size->removeItem(1);
    for (const auto &size : std::as_const(sizes))
        m_size->addItem(tr("%1 × %2 mm").arg(QString::number(size.width()), QString::number(size.height())), size); // as they are sold
    m_size->setCurrentIndex(chosen.isValid() ? std::max(0, m_size->findData(chosen)) : 0);
    if (chosen != m_size->currentData())
        read();
}

// trace: R-ELEC-017.C4, DLG-ELEC-02.E3
void PromoteDialog::showMachines(const QList<CamMachine> &machines) {
    if (!isMilled())
        return;
    const auto chosen = m_machine->currentData().toJsonObject()[u"id"].toString();
    m_machine->clear();
    const auto isMarked = [](const CamMachine &one) { return one.read[u"circuitBoards"].toBool(); };
    int start = -1;
    for (const auto &one : machines) {
        m_machine->addItem(one.name, one.read);
        const bool isBetter = start < 0 || (isMarked(one) && !isMarked(machines[start])) || (one.isReady && !machines[start].isReady && !isMarked(machines[start]));
        if (isBetter)
            start = m_machine->count() - 1;
    }
    for (int i = 0; i < machines.size(); ++i)
        if (machines[i].id == chosen)
            start = i;
    m_machine->setCurrentIndex(start);
    m_machine->setPlaceholderText(tr("No machine is set up yet"));
    showReach();
}

// trace: R-ELEC-017.C4, DLG-ELEC-02.E3
void PromoteDialog::showBits(const QJsonArray &bits) {
    if (!isMilled())
        return;
    const auto before = m_bit->currentData().toJsonObject();
    const bool isChosen = m_bit->currentIndex() > 0;
    const auto usual = usual_bit::pointed(usual_bit::ANGLE, usual_bit::TIP);
    m_bit->clear();
    for (const auto &value : bits) {
        const auto one = value.toObject();
        if (one[u"type"].toString() != "v_bit"_L1 || !one[u"owned"].toBool() || !one[u"tipWidth"].isDouble() || !one[u"angle"].isDouble())
            continue;
        const double unit = one[u"unit"].toString() == "in"_L1 ? 25.4 : 1;
        m_bit->addItem(one[u"name"].toString(), usual_bit::pointed(one[u"angle"].toDouble(), one[u"tipWidth"].toDouble() * unit));
    }
    m_bit->addItem(tr("%1° V-bit, %2 tip").arg(QString::number(usual_bit::ANGLE), exactLength(m_project, usual_bit::TIP)), usual);
    int start = 0;
    const auto width = [this](int i) {
        const auto bit = m_bit->itemData(i).toJsonObject();
        return bit[u"tip"].toDouble() + 2 * bit[u"depth"].toDouble() * std::tan(bit[u"angle"].toDouble() * M_PI / 360);
    };
    for (int i = 1; i < m_bit->count() - 1; ++i) // what somebody has comes before the usual one, and the finest first
        if (width(i) < width(start))
            start = i;
    for (int i = 0; isChosen && i < m_bit->count(); ++i)
        if (m_bit->itemData(i).toJsonObject() == before)
            start = i;
    m_bit->setCurrentIndex(start);
    if (m_promote && before != m_bit->currentData().toJsonObject())
        read();
}

// What the board becomes ---------------------------------------------------------------------------------------------------------

void PromoteDialog::read() {
    if (!m_promote) // it is still being built
        return;
    m_reader.read(wanted());
}

// trace: R-ELEC-017.C3, C7, C8, DLG-ELEC-02.S1, S2, S3
void PromoteDialog::take(const QJsonObject &plan) {
    if (!plan.contains("problem"_L1))
        return;
    m_plan = plan;
    addRails(plan[u"rails"].toArray());
    const auto beside = textsOf(plan[u"beside"]), off = textsOf(plan[u"off"]);
    m_beside->showText(beside.isEmpty() ? QString()
                       : beside.size() == 1 ? tr("1 part is not on the breadboard: %1. It will be added beside the others.").arg(beside.first())
                                            : tr("%1 parts are not on the breadboard: %2. They will be added beside the others.").arg(beside.size()).arg(beside.join(u", "_s)));
    m_off->showText(off.isEmpty() ? QString() : tr("Not on the new board, as no board takes them: %1.").arg(off.join(u", "_s)));
    const int unwired = plan[u"unwired"].toInt();
    m_unwired->showText(unwired == 0 ? QString()
                        : unwired == 1 ? tr("1 connection is not wired yet. The board will include it.")
                                       : tr("%1 connections are not wired yet. The board will include them.").arg(unwired));
    if (const auto rules = plan[u"rules"].toObject(); m_rules && !rules.isEmpty())
        m_rules->showText(tr("Traces %1, gaps %2").arg(exactLength(m_project, rules[u"width"].toDouble()), exactLength(m_project, rules[u"clearance"].toDouble())));
    showReach();
    showRefusal(plan[u"problem"].toString());
}

void PromoteDialog::showRefusal(const QString &problem) {
    const auto words = board_words::withoutCode(problem);
    const bool isSize = problem.startsWith("board_too_small"_L1);
    m_tooSmall->showText(isSize ? words : QString());
    m_problem->showText(isSize ? QString() : words);
    m_promote->setEnabled(problem.isEmpty());
    if (isVisible())
        m_grow();
}

/** One row for each rail that nobody named; it stays once it has a name. */
// trace: R-ELEC-017.C3, DLG-ELEC-02.E6
void PromoteDialog::addRails(const QJsonArray &nameless) {
    for (const auto &value : nameless) {
        const auto rail = value[u"rail"].toString();
        if (m_names.contains(rail))
            continue;
        const auto words = board_words::railText(rail);
        auto *name = new QComboBox;
        name->setObjectName(u"promoteRail"_s + rail);
        name->setAccessibleName(tr("Net of the %1").arg(words));
        name->setToolTip(tr("On this rail: %1").arg(textsOf(value[u"pins"]).join(u", "_s)));
        name->setEditable(true);
        whenScaled(*name, [name] { name->setMinimumHeight(scaled(24)); });
        name->addItems({u"5V"_s, u"3V3"_s, u"GND"_s});
        name->setCurrentIndex(-1);
        name->lineEdit()->setPlaceholderText(tr("Name, such as 5V"));
        m_names[rail] = name;
        m_rails->addRow(words, name);
        connect(name, &QComboBox::currentTextChanged, this, &PromoteDialog::read);
    }
    m_form->setRowVisible(m_railBox, !m_names.isEmpty());
}

/** Says when the chosen machine cannot reach all of the board, whichever way it lies. */
void PromoteDialog::showReach() {
    if (!m_reach)
        return;
    const auto machine = m_machine->currentData().toJsonObject();
    const auto travel = machine[u"travel"].toObject();
    const auto size = m_plan[u"size"].toArray();
    const double x = travel[u"x"].toDouble(), y = travel[u"y"].toDouble();
    const bool isKnown = x > 0 && y > 0 && size.size() == 2;
    const double wide = size.isEmpty() ? 0 : size[0].toDouble(), high = size.isEmpty() ? 0 : size[1].toDouble();
    const bool isReached = !isKnown || (wide <= x && high <= y) || (wide <= y && high <= x);
    m_reach->showText(isReached ? QString() : tr("The board is larger than the travel of %1.").arg(m_machine->currentText()));
}
