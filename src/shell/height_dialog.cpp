#include "height_dialog.h"

#include "cards.h"
#include "height_grid.h"
#include "interface_scale.h"
#include "operation_panel_parts.h"
#include "screen_part.h"
#include "scroll_dialog.h"
#include "translations.h"
#include "wrapped_label.h"

#include <QComboBox>
#include <QFile>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QScopedValueRollback>
#include <QSize>
#include <QSizePolicy>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

#include <cmath>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;
using namespace operation_panel;

namespace {

constexpr int FEWEST = 2, MOST = 20;       ///< Columns and rows, as the core takes them.
constexpr double INCH = 25.4;
constexpr qint64 LARGEST_FILE = 1'000'000; ///< In bytes: far more than the results of 400 points.
enum Column { Point, X, Y, Reading, Columns };

/** Words with all their lines, which take the width that the other parts leave. */
WrappedLabel *wholeWords() {
    auto *label = new WrappedLabel;
    label->keepAllLines();
    auto policy = label->sizePolicy();
    policy.setHorizontalPolicy(QSizePolicy::Ignored); // it asks for the width it has, which would keep the dialog as wide as it once was
    label->setSizePolicy(policy);
    return label;
}

WrappedLabel *sentence(const QString &name, WordsFrom from) {
    auto *label = wholeWords();
    label->setObjectName(name);
    label->setTextFormat(Qt::PlainText);
    showsWordsFrom(*label, from);
    label->hide();
    return label;
}

/** As typed, with the point or the comma of the member. */
std::optional<double> numberIn(QString text) {
    text = text.trimmed().replace(u',', u'.').replace(QChar(0x2212), u'-');
    bool isNumber = false;
    const double value = text.toDouble(&isNumber);
    return isNumber && std::isfinite(value) ? std::optional(value) : std::nullopt;
}

QPushButton *buttonOf(const QString &name, const QString &words) {
    auto *button = new QPushButton(words);
    button->setObjectName(name);
    button->setAutoDefault(false);
    return button;
}

QWidget *columnOf(QLatin1StringView clause, const QString &spoken, const QList<QWidget *> &parts) {
    auto *part = new QWidget;
    nameScreenPart(*part, clause, spoken);
    auto *column = new QVBoxLayout(part);
    setScaledMargins(*column, 0);
    setScaledSpacing(*column, 6);
    for (auto *one : parts)
        column->addWidget(one);
    return part;
}

} // namespace

HeightDialog::HeightDialog(Work work, QWidget *parent)
    : QDialog(parent), m_work(std::move(work)), m_grid(new HeightGrid), m_count(sentence(u"heightCount"_s, WordsFrom::data)), m_ends(sentence(u"heightEnds"_s, WordsFrom::data)),
      m_message(sentence(u"heightMessage"_s, WordsFrom::core)), m_why(sentence(u"heightWhy"_s, WordsFrom::core)), m_guide(sentence(u"heightGuide"_s, WordsFrom::data)),
      m_saved(sentence(u"heightSaved"_s, WordsFrom::data)), m_zero(sentence(u"heightZero"_s, WordsFrom::core)), m_side(sentence(u"heightSide"_s, WordsFrom::core)), m_columns(new QSpinBox), m_rows(new QSpinBox), m_method(new QComboBox), m_units(new QComboBox), m_pointName(new QLabel),
      m_reading(new QLineEdit), m_next(buttonOf(u"heightNext"_s, tr("Next point"))), m_confirm(buttonOf(u"heightConfirm"_s, {})), m_save(buttonOf(u"heightSave"_s, tr("Save probe file…"))),
      m_load(buttonOf(u"heightLoad"_s, tr("Load results…"))), m_clear(buttonOf(u"heightClear"_s, tr("Clear the heights"))), m_off(buttonOf(u"heightOff"_s, tr("Turn off height map"))),
      m_table(new QTableWidget(0, Columns)) {
    setObjectName(u"DLG-CAM-06"_s);
    setModal(false); // the model can be looked at meanwhile (A-UI-1 K2)
    auto *content = new QWidget;
    auto *sides = new QHBoxLayout(content);
    setScaledMargins(*sides, 0);
    setScaledSpacing(*sides, 16);
    auto *map = columnOf("DLG-CAM-06.E5"_L1, tr("Measured heights"), {m_grid, m_count, m_ends});
    qobject_cast<QVBoxLayout *>(map->layout())->setStretch(0, 1);
    sides->addWidget(map, 3);
    auto *right = new QVBoxLayout;
    setScaledSpacing(*right, 10);
    auto *first = wholeWords();
    first->setObjectName(u"heightBefore"_s);
    first->showText(tr("Use the bit that will cut the isolation, with the spindle off. Set X, Y and Z zero first, and do not move the board until the isolation is cut."));
    auto *before = columnOf("DLG-CAM-06.E6"_L1, tr("Before you measure"), {first, m_zero});
    auto *side = columnOf("DLG-CAM-06.E9"_L1, tr("The side to measure"), {m_side});
    // trace: DLG-CAM-06.E8, R-CAM-037.C22
    auto *doubt = new QWidget;
    nameScreenPart(*doubt, "DLG-CAM-06.E8"_L1, tr("A question about the heights"));
    auto *right_one = new QHBoxLayout(doubt);
    setScaledMargins(*right_one, 0);
    right_one->addWidget(m_confirm);
    right_one->addStretch(1);
    connect(m_confirm, &QPushButton::clicked, this, &HeightDialog::confirm);
    for (auto *part : {before, static_cast<QWidget *>(m_message), doubt, makeGrid(), side, makeHand(), makeProbe(), makeTable()})
        right->addWidget(part);
    right->addStretch(1);
    sides->addLayout(right, 2);

    auto *actions = new QWidget;
    nameScreenPart(*actions, "DLG-CAM-06.E7"_L1, tr("Height map"));
    auto *row = new QHBoxLayout(actions);
    setScaledMargins(*row, 0);
    setScaledSpacing(*row, 8);
    row->addWidget(m_off);
    row->addWidget(m_clear);
    row->addStretch(1);
    auto *close = buttonOf(u"heightClose"_s, tr("Close"));
    row->addWidget(close);
    connect(close, &QPushButton::clicked, this, &QDialog::close);
    // trace: DLG-CAM-06.I2
    connect(m_off, &QPushButton::clicked, this, [this] { change({{u"on"_s, false}}); });
    connect(m_clear, &QPushButton::clicked, this, [this] { change({{u"clear"_s, true}}); });
    connect(m_grid, &HeightGrid::chosen, this, &HeightDialog::goTo);
    auto *below = new QHBoxLayout;
    below->addWidget(actions);
    auto *scroll = scroll_dialog::fill(*this, content, below);
    m_next->setDefault(true);
    scroll_dialog::fit(*this, [this, content, scroll, close] {
        // As high with few words as with many: the map takes the rest.
        return QSize(scroll_dialog::wantedSize(*this, *content, *scroll, *close, 1040).width(), scaled(640) + close->sizeHint().height() + scaled(48));
    });
}

// trace: DLG-CAM-06.E1, DLG-CAM-06.E2, R-CAM-037.C1
QWidget *HeightDialog::makeGrid() {
    auto *part = new QWidget;
    auto *form = formOf(*part);
    for (auto *box : {m_columns, m_rows}) {
        box->setRange(FEWEST, MOST);
        box->setKeyboardTracking(false);
    }
    m_columns->setObjectName(u"heightColumns"_s);
    m_rows->setObjectName(u"heightRows"_s);
    m_columns->setAccessibleName(tr("Columns"));
    m_rows->setAccessibleName(tr("Rows"));
    auto *grid = new QWidget;
    nameScreenPart(*grid, "DLG-CAM-06.E1"_L1, tr("Grid"));
    auto *fields = new QHBoxLayout(grid);
    setScaledMargins(*fields, 0);
    setScaledSpacing(*fields, 6);
    fields->addWidget(m_columns);
    fields->addWidget(new QLabel(tr("columns,", "after a number, as in: 5 columns, 3 rows")));
    fields->addWidget(m_rows);
    fields->addWidget(new QLabel(tr("rows", "after a number, as in: 5 columns, 3 rows")));
    fields->addStretch(1);
    form->addRow(tr("Grid"), grid);
    nameScreenPart(*m_method, "DLG-CAM-06.E2"_L1, tr("Method"));
    form->addRow(tr("Method"), m_method);
    form->addRow(m_why);
    m_units->setObjectName(u"heightUnits"_s);
    m_units->setAccessibleName(tr("Readings in"));
    m_units->addItem(tr("mm"), false);
    m_units->addItem(tr("in"), true);
    form->addRow(tr("Readings in"), m_units);
    connect(m_columns, &QSpinBox::valueChanged, this, [this](int count) { change({{u"columns"_s, count}}); });
    connect(m_rows, &QSpinBox::valueChanged, this, [this](int count) { change({{u"rows"_s, count}}); });
    connect(m_method, &QComboBox::currentIndexChanged, this, &HeightDialog::showWords);
    connect(m_units, &QComboBox::currentIndexChanged, this, [this] {
        showTable();
        showWords();
    });
    return part;
}

// trace: DLG-CAM-06.E4, R-CAM-037.C3
QWidget *HeightDialog::makeHand() {
    auto *row = new QWidget;
    auto *fields = new QHBoxLayout(row);
    setScaledMargins(*fields, 0);
    setScaledSpacing(*fields, 6);
    m_reading->setObjectName(u"heightReading"_s);
    m_pointName->setBuddy(m_reading);
    fields->addWidget(m_pointName);
    fields->addWidget(m_reading, 1);
    fields->addWidget(m_next);
    connect(m_next, &QPushButton::clicked, this, &HeightDialog::takeNext);
    return m_hand = columnOf("DLG-CAM-06.E4"_L1, tr("Measure by hand"), {m_guide, row});
}

// trace: DLG-CAM-06.E3, R-CAM-037.C2, R-CAM-037.C6
QWidget *HeightDialog::makeProbe() {
    auto *steps = wholeWords();
    steps->setObjectName(u"heightSteps"_s);
    steps->showText(tr("1. Save the probe file.\n2. Connect the probe to the bit and the copper, and touch them by hand to test it.\n3. Run the file. The spindle stays off. If it stops with an error, a point was not touched: do not resume it. The bit may stand in the board then, so raise it by hand before anything else moves.\n4. Load the results: a text file with X, Y and Z in each line, in this order."));
    auto *row = new QWidget;
    auto *buttons = new QHBoxLayout(row);
    setScaledMargins(*buttons, 0);
    setScaledSpacing(*buttons, 6);
    buttons->addWidget(m_save);
    buttons->addWidget(m_load);
    buttons->addStretch(1);
    connect(m_save, &QPushButton::clicked, this, [this] {
        const auto file = m_map["file"_L1].toObject();
        if (!file.isEmpty())
            m_saved->showText(m_work.save(*this, file["name"_L1].toString(), file["text"_L1].toString().toUtf8()));
    });
    connect(m_load, &QPushButton::clicked, this, &HeightDialog::loadResults);
    return m_probe = columnOf("DLG-CAM-06.E3"_L1, tr("Measure with the probe"), {steps, row, m_saved});
}

// trace: DLG-CAM-06.A1
QWidget *HeightDialog::makeTable() {
    m_table->setObjectName("heightTable"_L1);
    m_table->setAccessibleName(tr("Heights by point"));
    m_table->verticalHeader()->hide();
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setTabKeyNavigation(false); // Tab goes on to the next field; the arrow keys go through the cells
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(Reading, QHeaderView::ResizeToContents); // its heading is the longest
    m_table->horizontalHeader()->setHighlightSections(false);
    m_table->setHorizontalHeaderLabels({tr("Point"), tr("X"), tr("Y"), tr("Z you read")});
    whenScaled(*m_table, [this] { m_table->setMinimumHeight(scaled(150)); });
    connect(m_table, &QTableWidget::cellChanged, this, [this](int row, int column) {
        if (m_isFilling || column != Reading)
            return;
        if (!type(row + 1, m_table->item(row, column)->text()))
            showTable();
    });
    return m_table;
}

void HeightDialog::begin(const QString &setup, const QJsonObject &machine) {
    const bool isOther = setup != m_setup;
    m_setup = setup;
    m_machine = machine;
    if (!isOther)
        return;
    m_map = {};
    m_point = 0;
    m_sent.clear();
    m_isWaiting = false;
    m_refused.clear();
    m_reading->clear();
    m_saved->showText({});
}

bool HeightDialog::isByHand() const { return m_method->currentData().toString() != "probe"_L1; }

QString HeightDialog::read(double length, int decimals) const {
    const bool isInches = m_units->currentData().toBool();
    return QLocale().toString(isInches ? length / INCH : length, 'f', isInches ? decimals + 1 : decimals);
}

QJsonObject HeightDialog::pointAt(int point) const { return m_map["points"_L1].toArray().at(point - 1).toObject(); }

int HeightDialog::unmeasuredAfter(int point) const {
    const int size = int(m_map["points"_L1].toArray().size());
    for (int i = 0; i < size; ++i) {
        const int next = (point + i) % size + 1;
        if (!pointAt(next).contains("height"_L1) && !m_sent.contains(next))
            return next;
    }
    return 0;
}

void HeightDialog::showMap(const QJsonObject &map) {
    const bool isFirst = m_map.isEmpty();
    const bool isSame = m_map["columns"_L1] == map["columns"_L1] && m_map["rows"_L1] == map["rows"_L1] && m_map["area"_L1] == map["area"_L1];
    m_map = map;
    m_isWaiting = false;
    m_sent.removeIf([&](int point) { return !isSame || pointAt(point).contains("height"_L1); });
    if (!isSame) { // the points are at other places, so nothing that was begun belongs to one of them
        m_reading->clear();
        m_point = 0;
    }
    setWindowTitle(tr("Height map: %1").arg(map["name"_L1].toString()));
    const QScopedValueRollback filling(m_isFilling, true);
    m_columns->setValue(map["columns"_L1].toInt());
    m_rows->setValue(map["rows"_L1].toInt());
    const bool hasProbe = map["method"_L1].toString() == "probe"_L1;
    if (isFirst || m_method->count() != (hasProbe ? 2 : 1)) {
        m_method->clear();
        if (hasProbe)
            m_method->addItem(tr("Probe"), u"probe"_s);
        m_method->addItem(tr("Touch off by hand"), u"hand"_s);
        m_method->setCurrentIndex(0);
    }
    if (isFirst)
        m_units->setCurrentIndex(map["units"_L1].toString() == "in"_L1 ? 1 : 0);
    const int size = int(map["points"_L1].toArray().size());
    if (m_point < 1 || m_point > size) // otherwise it stays where the member types
        m_point = unmeasuredAfter(0);
    m_grid->showMap(map);
    showTable();
    showWords();
}

void HeightDialog::wait() {
    m_isWaiting = true;
    showWords();
}

void HeightDialog::refuse(const QString &reason) {
    m_isWaiting = false;
    m_refused = reason;
    const QScopedValueRollback filling(m_isFilling, true); // what was typed is not what the job has
    m_columns->setValue(m_map["columns"_L1].toInt());
    m_rows->setValue(m_map["rows"_L1].toInt());
    showTable();
    showWords();
}

void HeightDialog::showTable() {
    const QScopedValueRollback filling(m_isFilling, true);
    const auto points = m_map["points"_L1].toArray();
    m_table->setRowCount(int(points.size()));
    for (int row = 0; row < points.size(); ++row) {
        const auto one = points[row].toObject();
        const auto reading = one.contains("reading"_L1) ? read(one["reading"_L1].toDouble(), 3) : QString();
        const QStringList texts{QString::number(row + 1), read(one["shown_x"_L1].toDouble(one["x"_L1].toDouble()), 2), read(one["shown_y"_L1].toDouble(one["y"_L1].toDouble()), 2), reading};
        for (int column = 0; column < Columns; ++column) {
            auto *item = m_table->item(row, column);
            if (!item)
                m_table->setItem(row, column, item = new QTableWidgetItem);
            item->setText(texts[column]);
            item->setFlags(column == Reading ? Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsEditable : Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        }
        m_table->item(row, Reading)->setData(Qt::AccessibleTextRole, reading.isEmpty() ? tr("Point %1, not measured").arg(row + 1) : tr("Point %1, %2").arg(row + 1).arg(reading));
    }
}

// trace: DLG-CAM-06.E4, DLG-CAM-06.E5, DLG-CAM-06.S1, DLG-CAM-06.S2
void HeightDialog::showWords() {
    m_grid->setInches(m_units->currentData().toBool());
    const auto points = m_map["points"_L1].toArray();
    const int count = m_map["count"_L1].toInt(), size = m_map["size"_L1].toInt();
    const bool isDone = count > 0 && count == size;
    const auto doubt = m_map["doubt"_L1].toObject();
    const int odd = doubt["point"_L1].toInt(); // 0 when the question is about all of them
    const auto unit = doubt["unit"_L1].toString(); // what the question is about when it is the unit
    const auto cutAway = m_map["cutAway"_L1].toString();
    m_count->showText(tr("%1 of %2 points").arg(count).arg(size) + (!isDone            ? u' ' + tr("– no G-code for this setup until all are measured")
                                                                    : odd > 0          ? u' ' + tr("– no G-code for this setup until point %1 is measured again or confirmed").arg(odd)
                                                                    : !doubt.isEmpty() ? u' ' + tr("– no G-code for this setup until the heights are measured again or confirmed")
                                                                                       : QString()));
    m_side->showText(m_map["side"_L1].toString());
    m_zero->showText(m_map["zero"_L1].toString());
    const auto end = [&](const QString &key) {
        const int point = m_map[key].toInt();
        const double height = point > 0 ? pointAt(point)["height"_L1].toDouble() : 0;
        return tr("point %1, %2").arg(point).arg((height > 0 ? u"+"_s : QString()) + read(height, 2) + u' ' + m_units->currentText());
    };
    m_ends->showText(count > 0 ? tr("Highest: %1").arg(end(u"highest"_s)) + u'\n' + tr("Lowest: %1").arg(end(u"lowest"_s)) : QString());

    QStringList said{m_refused, m_map["problem"_L1].toString(), doubt["text"_L1].toString(), cutAway, count == 0 ? m_map["dropped"_L1].toString() : QString()};
    for (const auto &one : points)
        if (cutAway.isEmpty() && one.toObject().contains("hindered"_L1)) {
            said << tr("Point %1 %2. Choose another number of columns or rows.", "the second is the reason, such as: lies beside the blank").arg(one["point"_L1].toInt()).arg(one["hindered"_L1].toString());
            break;
        }
    said.removeAll(QString());
    said.removeDuplicates();
    m_message->showText(said.join(u'\n'));

    const bool isHand = isByHand();
    const bool canMeasure = !m_isWaiting && !points.isEmpty() && m_map["problem"_L1].toString().isEmpty();
    m_confirm->setText(odd > 0 ? tr("Point %1 is right").arg(odd) : unit == "in"_L1 ? tr("They were read in inches") : unit == "mm"_L1 ? tr("They were read in mm") : tr("These heights are right"));
    m_confirm->setEnabled(canMeasure);
    m_confirm->parentWidget()->setVisible(!doubt.isEmpty());
    m_why->showText(isHand && m_method->count() == 1 ? m_map["byHand"_L1].toString() : isHand ? QString() : m_map["noFile"_L1].toString());
    m_hand->setVisible(isHand);
    m_probe->setVisible(!isHand);
    m_save->setEnabled(canMeasure && m_map.contains("file"_L1));
    m_load->setEnabled(canMeasure);
    m_table->setEnabled(canMeasure);
    m_clear->setEnabled(count > 0);
    m_off->setEnabled(m_map["on"_L1].toBool());
    for (auto *part : {static_cast<QWidget *>(m_reading), static_cast<QWidget *>(m_next)})
        part->setEnabled(canMeasure);
    m_pointName->setText(tr("Point %1").arg(qMax(1, m_point)));
    m_reading->setAccessibleName(tr("Z at point %1").arg(qMax(1, m_point)));
    m_grid->setPoint(isHand && canMeasure ? m_point : 0);
    const auto one = m_point > 0 && m_point <= points.size() ? pointAt(m_point) : QJsonObject();
    m_guide->showText(!canMeasure || one.isEmpty() ? QString()
                      : isDone && odd > 0          ? tr("Every point has a height, but point %1 has to be looked at. Choose it and measure it again, or confirm it.").arg(odd)
                      : isDone && !doubt.isEmpty() ? tr("Every point has a height, but there is a question about all of them. Measure again, or answer it.")
                      : isDone && !cutAway.isEmpty() ? QString()
                      : isDone                     ? tr("All points are measured. Raise the bit. Run the simulation again before you post the job.")
                                                   : tr("Move to point %1: X %2, Y %3. Lower the bit until it just touches the copper. Type the Z you read. Raise the bit before you move on.")
                                                         .arg(m_point)
                                                         .arg(read(one["shown_x"_L1].toDouble(one["x"_L1].toDouble()), 2), read(one["shown_y"_L1].toDouble(one["y"_L1].toDouble()), 2)));
}

void HeightDialog::goTo(int point) {
    if (point < 1 || point > m_map["points"_L1].toArray().size())
        return;
    m_point = point;
    m_reading->clear();
    m_table->setCurrentCell(point - 1, Reading);
    showWords();
    if (isByHand())
        m_reading->setFocus();
}

void HeightDialog::takeNext() {
    m_refused.clear();
    if (m_reading->text().trimmed().isEmpty()) { // without a number it only goes on
        if (unmeasuredAfter(m_point) == 0)
            m_sent.clear(); // a height that was sent and undone meanwhile is missing again
        if (const int next = unmeasuredAfter(m_point); next > 0)
            goTo(next);
        return;
    }
    // It goes on at once: the next height may be typed before the core has answered, and it belongs to the next point.
    const int point = m_point;
    m_sent.append(point);
    if (type(point, m_reading->text()) && m_refused.isEmpty()) {
        m_reading->clear();
        if (const int next = unmeasuredAfter(point); next > 0)
            m_point = next;
        showWords();
    } else {
        m_sent.removeAll(point);
        m_reading->selectAll(); // to be typed again
    }
    m_reading->setFocus();
}

// trace: DLG-CAM-06.E8, R-CAM-037.C22
void HeightDialog::confirm() {
    send(u"set_heights"_s, measured({{u"points"_s, QJsonArray()}, {u"confirm"_s, m_map["doubt"_L1]["question"_L1]}}));
}

void HeightDialog::send(const QString &command, QJsonObject args) {
    m_refused.clear();
    args[u"setup"_s] = m_setup;
    emit wanted(command, args);
}

void HeightDialog::change(const QJsonObject &args) {
    if (m_isFilling)
        return;
    m_isWaiting = !args.contains("on"_L1);
    m_sent.clear();
    send(u"change_height_map"_s, args);
    showWords();
}

QJsonObject HeightDialog::measured(QJsonObject args) const {
    args[u"area"_s] = m_map["area"_L1];
    args[u"place"_s] = m_map["place"_L1];
    // trace: R-CAM-037.C28
    args[u"columns"_s] = m_map["columns"_L1];
    args[u"rows"_s] = m_map["rows"_L1];
    args[u"machines"_s] = QJsonArray{m_machine};
    args[u"inches"_s] = m_units->currentData().toBool();
    return args;
}

// trace: R-CAM-037.C6, R-CAM-037.C7
bool HeightDialog::type(int point, const QString &text) {
    QJsonObject one{{u"point"_s, point}};
    if (!text.trimmed().isEmpty()) {
        const auto value = numberIn(text);
        if (!value) {
            m_refused = tr("Type the Z of point %1 as a number, such as -0.05.").arg(point);
            showWords();
            return false;
        }
        one[u"z"_s] = *value;
    }
    send(u"set_heights"_s, measured({{u"points"_s, QJsonArray{one}}}));
    return true;
}

void HeightDialog::loadResults() {
    const auto path = m_work.open(*this);
    if (path.isEmpty())
        return;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || file.size() > LARGEST_FILE)
        return refuse(tr("%1 cannot be read as a list of points.").arg(QFileInfo(path).fileName()));
    send(u"load_heights"_s, measured({{u"text"_s, QString::fromUtf8(file.readAll())}}));
}
