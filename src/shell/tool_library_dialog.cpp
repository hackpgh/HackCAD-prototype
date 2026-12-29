#include "tool_library_dialog.h"

#include "bit_editor.h"
#include "bit_icon.h"
#include "bit_words.h"
#include "cards.h"
#include "interface_scale.h"
#include "screen_part.h"
#include "scroll_dialog.h"
#include "sentence_button.h"
#include "steady_scroll_area.h"
#include "theme.h"
#include "translations.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QComboBox>
#include <QDate>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QLabel>
#include <QLocale>
#include <QMap>
#include <QPushButton>
#include <QScopedValueRollback>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <initializer_list>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr int ID = Qt::UserRole, ORDER = Qt::UserRole + 1;
constexpr int WIDTH = 980, HEIGHT = 690; ///< At 100 %.
constexpr int LEAST_ROWS = 2;             ///< Of bits in each table, however small the window is.

/** A cell that is sorted by its number when it has one, as 1/8 in comes before 1/4 in. */
class BitCell : public QTableWidgetItem {
public:
    explicit BitCell(const QString &text, const QVariant &order = {}) : QTableWidgetItem(text) { setData(ORDER, order); }
    bool operator<(const QTableWidgetItem &other) const override {
        const auto mine = data(ORDER), theirs = other.data(ORDER);
        return mine.isValid() && theirs.isValid() ? mine.toDouble() < theirs.toDouble() : QTableWidgetItem::operator<(other);
    }
};

QString drawerOf(const QJsonObject &bit) {
    if (!bit["owned"_L1].toBool())
        return ToolLibraryDialog::tr("Not in the space");
    if (const auto drawer = bit["drawer"_L1].toString(); !drawer.isEmpty())
        return drawer;
    return bit["owner"_L1].toString() == "member"_L1 ? ToolLibraryDialog::tr("My library") : ToolLibraryDialog::tr("No drawer given");
}

/** "Flat, upcut". */
QString typeOf(const QJsonObject &bit) {
    const auto wordOf = [](const QList<BitWord> &words, const QString &id) {
        const auto found = std::ranges::find(words, id, &BitWord::id);
        return found == words.end() ? id : found->name;
    };
    const auto type = wordOf(bitTypes(), bit["type"_L1].toString());
    const auto flute = bit["flute"_L1].toString();
    return flute.isEmpty() ? type : ToolLibraryDialog::tr("%1, %2", "the type of a bit and which way its chips go").arg(type, wordOf(bitFlutes(), flute).toLower());
}

QLabel *wrapped(const QString &name) {
    auto *label = new QLabel;
    label->setObjectName(name);
    label->setWordWrap(true);
    return label;
}

QPushButton *buttonOf(const QString &text, const QString &name) {
    auto *button = new QPushButton(text);
    button->setObjectName(name);
    button->setAutoDefault(false);
    return button;
}

} // namespace

ToolLibraryDialog::ToolLibraryDialog(BitLibrary &bits, QWidget *parent) : QDialog(parent), m_bits(bits) {
    nameScreenPart(*this, "SCR-CAM-06"_L1, tr("Tool library"));
    setWindowTitle(tr("Tool library"));
    m_scroll = new SteadyScrollArea;
    m_scroll->setWidget(makeEditor());
    m_scroll->setFocusPolicy(Qt::NoFocus);
    auto *columns = new QHBoxLayout;
    setScaledSpacing(*columns, 20);
    columns->addWidget(makeLists(), 5);
    columns->addWidget(m_scroll, 3);
    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 16);
    setScaledSpacing(*layout, 14);
    layout->addLayout(columns, 1);
    layout->addLayout(makeFooter());
    connect(m_use, &QPushButton::clicked, this, [this] {
        const auto bit = m_shown;
        accept();
        emit used(bit);
    });
    connect(&m_bits, &BitLibrary::read, this, &ToolLibraryDialog::showLibrary);
    connect(&m_bits, &BitLibrary::changed, this, [this](const QString &refusal) {
        m_isChanging = false; // the library is read once more after this
        if (!refusal.isEmpty())
            m_savedName.clear();
        say(refusal);
        showButtons();
    });
    showTools({}, {});
    showLibrary();
    scroll_dialog::fit(*this, [] { return scaled(QSize(WIDTH, HEIGHT)); });
    m_bits.readAgain();
}

QTableWidget *ToolLibraryDialog::makeTable(QLatin1StringView clause, const QString &name) {
    auto *table = new QTableWidget(0, 5);
    nameScreenPart(*table, clause, name);
    showsWordsFrom(*table, WordsFrom::data);
    table->setHorizontalHeaderLabels({tr("Shop name"), tr("Drawer"), tr("Type"), tr("Diameter"), tr("Flutes")});
    auto *head = table->horizontalHeader();
    head->setSectionResizeMode(QHeaderView::ResizeToContents);
    head->setStretchLastSection(true);
    head->setHighlightSections(false);
    head->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    table->verticalHeader()->hide();
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setTabKeyNavigation(false);
    table->setShowGrid(false);
    table->setWordWrap(false);
    table->setSortingEnabled(true);
    table->sortByColumn(-1, Qt::AscendingOrder); // as the library orders them, until somebody clicks a heading
    whenScaled(*table, [table] {
        table->setIconSize(scaled(QSize(20, 20)));
        table->setMinimumHeight(table->horizontalHeader()->sizeHint().height() + LEAST_ROWS * table->verticalHeader()->defaultSectionSize() + 2 * table->frameWidth());
    });
    connect(table, &QTableWidget::itemSelectionChanged, this, [this, table] { showChosen(table); });
    return table;
}

QWidget *ToolLibraryDialog::makeLists() {
    auto *lists = new QWidget;
    auto *column = new QVBoxLayout(lists);
    column->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*column, 8);

    m_type = new QComboBox;
    m_type->setObjectName(u"bitsOfType"_s);
    m_type->setAccessibleName(tr("Show this type"));
    m_type->addItem(tr("All types"), QString());
    for (const auto &type : bitTypes())
        m_type->addItem(type.name, type.id);
    m_size = new QComboBox;
    m_size->setObjectName(u"bitsOfSize"_s);
    m_size->setAccessibleName(tr("Show this size"));
    showsWordsFrom(*m_size, WordsFrom::data);
    for (auto *filter : {m_type, m_size})
        connect(filter, &QComboBox::activated, this, &ToolLibraryDialog::showTables);
    auto *top = new QHBoxLayout;
    top->addWidget(boldLabel(tr("Space bits")));
    top->addStretch();
    top->addWidget(m_type);
    top->addWidget(m_size);
    column->addLayout(top);
    m_state = wrapped(u"bitsState"_s);
    showsWordsFrom(*m_state, WordsFrom::data); // the files that were ignored, and why
    column->addWidget(m_state);
    m_owned = makeTable("SCR-CAM-06.E1"_L1, tr("Space bits"));
    column->addWidget(m_owned, 1);
    column->addWidget(boldLabel(tr("All bits")));
    auto *about = quietLabel(tr("The starter set of HackCAD, from the data of the makers. It does not say what your space has: open a drawer, compare the bit, then add it."), true);
    about->setObjectName(u"bitsAbout"_s);
    about->setWordWrap(true);
    column->addWidget(about);
    m_rest = makeTable("SCR-CAM-06.E2"_L1, tr("All bits"));
    column->addWidget(m_rest, 1);
    return lists;
}

/** What always stays in view: the tools of the job, what is wrong, and the buttons. */
QLayout *ToolLibraryDialog::makeFooter() {
    m_job = new QWidget;
    nameScreenPart(*m_job, "SCR-CAM-06.E4"_L1, tr("Tools of this job"));
    auto *row = new QHBoxLayout(m_job);
    row->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*row, 8);
    auto *words = new QVBoxLayout;
    m_tools = wrapped(u"jobTools"_s);
    showsWordsFrom(*m_tools, WordsFrom::data);
    m_gap = wrapped(u"jobToolsGap"_s);
    showsWordsFrom(*m_gap, WordsFrom::core);
    words->addWidget(m_tools);
    words->addWidget(m_gap);
    row->addLayout(words, 1);
    auto *renumber = buttonOf(tr("Renumber tools"), u"renumberTools"_s);
    row->addWidget(renumber, 0, Qt::AlignTop);
    connect(renumber, &QPushButton::clicked, this, &ToolLibraryDialog::renumberWanted);

    m_problem = wrapped(u"bitProblem"_s);
    showsWordsFrom(*m_problem, WordsFrom::core);
    m_problem->hide();

    m_keep = new QComboBox;
    m_keep->setObjectName(u"keepBitIn"_s);
    m_keep->setAccessibleName(tr("Keep in"));
    connect(m_keep, &QComboBox::activated, this, &ToolLibraryDialog::showButtons);
    auto *adding = buttonOf(tr("Add bit"), u"addBit"_s);
    adding->setToolTip(tr("Starts a bit that is in no list"));
    m_remove = buttonOf(tr("Remove"), u"removeBit"_s);
    m_save = buttonOf(tr("Save"), u"saveBit"_s);
    auto *closing = buttonOf(tr("Close"), u"closeTools"_s);
    m_use = buttonOf(tr("Use this bit"), u"useBit"_s);
    m_use->hide();
    auto *buttons = new QHBoxLayout;
    buttons->addWidget(adding);
    buttons->addWidget(m_remove);
    buttons->addStretch();
    buttons->addWidget(new QLabel(tr("Keep in")));
    for (auto *part : std::initializer_list<QWidget *>{m_keep, m_save, closing, m_use})
        buttons->addWidget(part);
    connect(closing, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_save, &QPushButton::clicked, this, &ToolLibraryDialog::save);
    connect(m_remove, &QPushButton::clicked, this, [this] {
        m_isChanging = true;
        m_bits.remove(m_shown.value("owner"_L1).toString() == "space"_L1 ? BitLibrary::Whose::space : BitLibrary::Whose::mine, m_shown.value("id"_L1).toString());
        showButtons();
    });
    connect(adding, &QPushButton::clicked, this, [this] { addBit({{u"type"_s, u"flat"_s}, {u"unit"_s, u"in"_s}, {u"flutes"_s, 2}}); });

    auto *footer = new QVBoxLayout;
    setScaledSpacing(*footer, 8);
    footer->addWidget(m_job);
    footer->addWidget(m_problem);
    footer->addLayout(buttons);
    return footer;
}

QWidget *ToolLibraryDialog::makeEditor() {
    auto *side = new QWidget;
    nameScreenPart(*side, "SCR-CAM-06.E3"_L1, tr("Chosen bit"));
    auto *column = new QVBoxLayout(side);
    column->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*column, 8);
    m_heading = boldLabel({});
    m_heading->setObjectName(u"bitHeading"_s);
    m_heading->setWordWrap(true);
    showsWordsFrom(*m_heading, WordsFrom::data);
    column->addWidget(m_heading);
    m_editor = new BitEditor;
    column->addWidget(m_editor);
    m_origin = wrapped(u"bitOrigin"_s);
    showsWordsFrom(*m_origin, WordsFrom::data);
    makeQuiet(*m_origin, true);
    m_origin->setTextInteractionFlags(Qt::TextSelectableByMouse);
    column->addWidget(m_origin);
    auto *careful = quietLabel(tr("Nobody has cut with these numbers here yet. Compare the bit in your hand with the sizes above."), true);
    careful->setObjectName(u"bitCareful"_s);
    careful->setWordWrap(true);
    column->addWidget(careful);
    column->addStretch();
    return side;
}

void ToolLibraryDialog::offerUse() {
    m_isUsing = true;
    m_use->show();
    m_use->setDefault(true);
    showButtons();
}

// trace: SCR-CAM-06.E4, R-CAM-008.C7
void ToolLibraryDialog::showTools(const QList<CamTool> &tools, const QString &gap) {
    QStringList words;
    for (const auto &tool : tools)
        words << tr("T%1 %2").arg(tool.number).arg(tool.name);
    m_tools->setText(words.join(u" · "_s));
    m_gap->setText(gap);
    m_gap->setVisible(!gap.isEmpty());
    colourWords(*m_gap, checkColour(palette()));
    m_job->findChild<QPushButton *>(u"renumberTools"_s)->setEnabled(!gap.isEmpty());
    m_job->setVisible(!tools.isEmpty());
}

void ToolLibraryDialog::addBit(const QJsonObject &bit) {
    for (auto *table : {m_owned, m_rest}) {
        const QSignalBlocker quiet(table);
        table->clearSelection();
        table->setCurrentCell(-1, -1);
    }
    showBit(bit);
    if (auto *name = m_editor->findChild<QWidget *>(u"bitName"_s))
        name->setFocus(Qt::OtherFocusReason);
}

bool ToolLibraryDialog::choose(const QString &id) {
    for (auto *table : {m_owned, m_rest})
        for (int row = 0; row < table->rowCount(); ++row)
            if (table->item(row, 0)->data(ID).toString() == id) {
                table->selectRow(row);
                table->scrollToItem(table->item(row, 0));
                return true;
            }
    return false;
}

// trace: R-CAM-005.C6, SCR-CAM-06.S1
void ToolLibraryDialog::showLibrary() {
    QStringList lines;
    if (m_bits.state() == "none"_L1)
        lines << tr("Connect the space library to see what is in the drawers: Settings, Files, Space folder.");
    else if (m_bits.state() == "offline"_L1) {
        const auto day = QDate::fromString(m_bits.copied().left(10), Qt::ISODate);
        lines << (day.isValid() ? tr("The space folder cannot be reached. This is the copy of %1.").arg(QLocale().toString(day, QLocale::LongFormat))
                                : tr("The space folder cannot be reached, and there is no copy of its bits yet."));
    } else if (m_bits.state() == "waiting"_L1)
        lines << tr("Looking in the space folder…");
    lines << m_bits.problems();
    m_state->setText(lines.join(u'\n'));
    m_state->setVisible(!lines.isEmpty());

    const auto kept = m_keep->currentData();
    m_keep->clear();
    if (m_bits.has(BitLibrary::Whose::mine))
        m_keep->addItem(tr("My library"), int(BitLibrary::Whose::mine));
    if (m_bits.has(BitLibrary::Whose::space) && m_bits.refused().isEmpty())
        m_keep->addItem(tr("Space library"), int(BitLibrary::Whose::space));
    m_keep->setCurrentIndex(std::max(0, m_keep->findData(kept)));
    m_keep->setToolTip(m_bits.refused());

    showSizes();
    showTables();
    if (const auto name = m_isChanging ? QString() : std::exchange(m_savedName, {}); !name.isEmpty()) {
        const auto all = m_bits.bits();
        const auto saved = std::ranges::find_if(all, [&](const auto &bit) { return bit["owner"_L1].toString() != "builtIn"_L1 && bit["name"_L1].toString() == name; });
        if (saved != all.end()) {
            showBit(saved->toObject());
            choose(m_shown.value("id"_L1).toString());
        }
    }
    const auto id = m_shown.value("id"_L1).toString();
    if (const auto now = m_bits.find(id); !id.isEmpty() && now["owner"_L1] != m_shown.value("owner"_L1))
        showBit(now); // it was taken out of a library; else what is being typed stays
    if (m_shown.isEmpty() && !m_bits.bits().isEmpty())
        choose(m_bits.bits().first()["id"_L1].toString());
    showButtons();
}

/** The sizes that there are, the smallest first. */
void ToolLibraryDialog::showSizes() {
    const auto before = m_size->currentData().toString();
    QMap<double, QString> sizes;
    for (const auto &bit : m_bits.bits())
        sizes.insert(bit["width"_L1].toDouble(), bit["size"_L1].toString());
    m_size->clear();
    m_size->addItem(tr("All sizes"), QString());
    for (const auto &size : std::as_const(sizes))
        m_size->addItem(size, size);
    m_size->setCurrentIndex(std::max(0, m_size->findData(before)));
}

// trace: R-CAM-005.C7, SCR-CAM-06.E1, SCR-CAM-06.E2
void ToolLibraryDialog::showTables() {
    const auto shown = m_shown.value("id"_L1).toString();
    const auto type = m_type->currentData().toString(), size = m_size->currentData().toString();
    for (auto *table : {m_owned, m_rest}) {
        const QSignalBlocker quiet(table);
        table->setSortingEnabled(false); // else a row moves while it is filled
        table->setRowCount(0);
    }
    for (const auto &one : m_bits.bits()) {
        const auto bit = one.toObject();
        if ((!type.isEmpty() && bit["type"_L1].toString() != type) || (!size.isEmpty() && bit["size"_L1].toString() != size))
            continue;
        auto *table = bit["owned"_L1].toBool() ? m_owned : m_rest;
        const QSignalBlocker quiet(table);
        const int row = table->rowCount();
        table->insertRow(row);
        auto *name = new BitCell(bit["name"_L1].toString());
        name->setIcon(bitIcon(bit["type"_L1].toString(), palette()));
        name->setData(ID, bit["id"_L1]);
        const int flutes = bit["flutes"_L1].toInt();
        const std::initializer_list<QTableWidgetItem *> cells{name, new BitCell(drawerOf(bit)), new BitCell(typeOf(bit)),
                                                              new BitCell(bit["size"_L1].toString(), bit["width"_L1].toDouble()), new BitCell(QString::number(flutes), flutes)};
        int column = 0;
        for (auto *cell : cells)
            table->setItem(row, column++, cell);
        if (bit["id"_L1].toString() == shown)
            table->selectRow(row);
    }
    for (auto *table : {m_owned, m_rest})
        table->setSortingEnabled(true);
}

void ToolLibraryDialog::showChosen(const QTableWidget *table) {
    const auto chosen = table->selectedItems();
    if (chosen.isEmpty())
        return;
    auto *other = table == m_owned ? m_rest : m_owned;
    {
        const QSignalBlocker quiet(other);
        other->clearSelection();
    }
    const auto id = table->item(chosen.front()->row(), 0)->data(ID).toString();
    if (id != m_shown.value("id"_L1).toString())
        showBit(m_bits.find(id));
}

void ToolLibraryDialog::showBit(const QJsonObject &bit) {
    m_shown = bit;
    const auto name = bit["name"_L1].toString();
    m_heading->setText(name.isEmpty() ? tr("New bit") : name);
    m_editor->showBit(bit);
    QStringList origin;
    for (const auto &[key, words] : {std::pair{"size"_L1, tr("Sizes from %1, checked %2.")}, std::pair{"numbers"_L1, tr("Speeds from %1, checked %2.")}})
        if (const auto from = bit["sources"_L1][key].toObject(); !from.isEmpty())
            origin << words.arg(from["source"_L1].toString(), from["date"_L1].toString());
    m_origin->setText(origin.join(u'\n'));
    m_origin->setVisible(!origin.isEmpty());
    say({});
    showButtons();
}

void ToolLibraryDialog::showButtons() {
    const auto owner = m_shown.value("owner"_L1).toString();
    const bool isOwned = m_shown.value("owned"_L1).toBool(), isFree = !m_isChanging;
    m_save->setText(owner == "member"_L1 || owner == "space"_L1 ? tr("Save") : tr("Add to library"));
    m_save->setEnabled(m_keep->count() > 0 && isFree);
    const bool isTheirs = owner == "space"_L1;
    m_remove->setEnabled((owner == "member"_L1 || (isTheirs && m_bits.refused().isEmpty())) && isFree);
    m_remove->setToolTip(isTheirs ? m_bits.refused() : QString());
    m_use->setEnabled(m_isUsing && isOwned);
    m_use->setToolTip(isOwned ? QString() : tr("Add the bit to a library first, so that others know that it is there."));
}

// trace: R-CAM-005.C2, SCR-CAM-06.S2
void ToolLibraryDialog::save() {
    const auto bit = m_editor->bit();
    if (!bit) {
        say(m_editor->problem());
        return;
    }
    say({});
    m_savedName = (*bit)["name"_L1].toString();
    m_isChanging = true;
    m_bits.save(BitLibrary::Whose(m_keep->currentData().toInt()), *bit);
    showButtons();
}

void ToolLibraryDialog::say(const QString &problem) {
    if (problem == m_problem->text())
        return;
    colourWords(*m_problem, wrongColour(palette()));
    m_problem->setText(problem);
    m_problem->setVisible(!problem.isEmpty());
    if (problem.isEmpty())
        return;
    QAccessibleAnnouncementEvent event(this, problem);
    QAccessible::updateAccessibility(&event);
}
