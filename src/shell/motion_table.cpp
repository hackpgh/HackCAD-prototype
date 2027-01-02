#include "motion_table.h"

#include "interface_scale.h"
#include "operation_panel_parts.h"
#include "project.h"
#include "translations.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QMenu>
#include <QPushButton>
#include <QTableWidget>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr double TURN = 90, MOVE = 10; ///< Degrees and mm that a new study moves a joint without limits.
constexpr int ROWS = 5;                ///< So many rows are seen before the table scrolls.

/** A number without zeros at its end. */
QString numberText(double value) {
    auto text = QString::number(value, 'f', 3);
    while (text.endsWith(u'0'))
        text.chop(1);
    if (text.endsWith(u'.'))
        text.chop(1);
    return text == "-0"_L1 ? u"0"_s : text;
}

bool isTurn(const MotionChoice &way) { return way.unit.text == u"°"; }

} // namespace

MotionTable::MotionTable(Project &project, QWidget *parent)
    : QWidget(parent), m_project(project), m_table(new QTableWidget), m_addTime(new QPushButton(tr("Add a time"))), m_addJoint(new QToolButton), m_joints(new QMenu(this)) {
    auto *column = new QVBoxLayout(this);
    column->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*column, 4);
    m_table->setObjectName(u"motionTable"_s);
    m_table->setAccessibleName(tr("Values of the joints over time"));
    m_table->setToolTip(tr("What each joint stands at, at each time. Between two times it moves evenly. An empty time takes the row away."));
    m_table->verticalHeader()->hide();
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents); // a cut name would not say which joint
    m_table->setTabKeyNavigation(false); // Tab leaves it, and the arrows move in it
    showsWordsFrom(*m_table->horizontalHeader(), WordsFrom::data);
    column->addWidget(m_table);
    auto *row = new QHBoxLayout;
    m_addTime->setObjectName(u"motionAddTime"_s);
    m_addTime->setToolTip(tr("Adds a row one second later, with the values of the last one"));
    m_addJoint->setObjectName(u"motionAddJoint"_s);
    operation_panel::opensMenu(*m_addJoint, tr("Add a joint"), *m_joints);
    m_addJoint->setToolTip(tr("Lets the study move another joint too"));
    row->addWidget(m_addTime);
    row->addWidget(m_addJoint);
    row->addStretch(1);
    column->addLayout(row);
    connect(m_table, &QTableWidget::cellChanged, this, [this](int row, int column) {
        if (m_isFilling)
            return;
        // Read once the editor of the cell is done, but what was typed now: a result that arrives in between fills the table again.
        QMetaObject::invokeMethod(this, [this, row, column, typed = m_table->item(row, column)->text()] { read(row, column, typed); }, Qt::QueuedConnection);
    });
    connect(m_addTime, &QPushButton::clicked, this, &MotionTable::addTime);
    whenScaled(*this, [this] { m_table->setFixedHeight(m_table->horizontalHeader()->sizeHint().height() + ROWS * m_table->verticalHeader()->defaultSectionSize()); });
}

QJsonArray MotionTable::start(const MotionChoice &way) {
    const auto key = [](double time, double value) { return QJsonObject{{u"time"_s, time}, {u"value"_s, value}}; };
    const double end = way.highest && *way.highest > way.value ? *way.highest : way.lowest && *way.lowest < way.value ? *way.lowest : way.value + (isTurn(way) ? TURN : MOVE);
    auto row = way.way.json();
    row.insert(u"keys"_s, QJsonArray{key(0, way.value), key(1, end)});
    return {row};
}

void MotionTable::showStudy(const MotionStudy &study, const QList<MotionChoice> &ways) {
    m_times.clear();
    m_columns.clear();
    for (const auto &row : study.rows)
        for (const auto &key : row["keys"_L1].toArray())
            if (const double time = key["time"_L1].toDouble(); !m_times.contains(time))
                m_times << time;
    std::ranges::sort(m_times);
    QList<MotionWay> used;
    for (const auto &row : study.rows) {
        const auto way = MotionWay::of(row);
        used << way;
        const auto known = std::ranges::find(ways, way, &MotionChoice::way);
        Column column{.way = known == ways.end() ? MotionChoice{.way = way, .name = tr("A joint that is gone"), .value = 0, .lowest = {}, .highest = {}, .unit = {}} : *known, .values = {}};
        column.values.resize(m_times.size());
        for (const auto &key : row["keys"_L1].toArray())
            column.values[m_times.indexOf(key["time"_L1].toDouble())] = key["value"_L1].toDouble();
        m_columns << column;
    }
    m_joints->clear();
    for (const auto &way : ways)
        if (!used.contains(way.way))
            m_joints->addAction(QString(way.name).replace(u'&', u"&&"_s), this, [this, way] { addJoint(way); });
    m_addJoint->setEnabled(!m_joints->isEmpty());
    fill();
}

void MotionTable::fill() {
    m_isFilling = true;
    m_table->setColumnCount(int(m_columns.size()) + 1);
    m_table->setRowCount(int(m_times.size()));
    QStringList names{tr("Time (s)")};
    for (const auto &column : std::as_const(m_columns))
        names << u"%1 (%2)"_s.arg(column.way.name, column.way.unit.text.trimmed());
    m_table->setHorizontalHeaderLabels(names);
    const auto put = [this](int row, int column, const QString &text) {
        auto *item = m_table->item(row, column);
        if (!item)
            m_table->setItem(row, column, item = new QTableWidgetItem);
        if (item->text() != text)
            item->setText(text);
        item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    };
    for (int row = 0; row < m_times.size(); ++row) {
        put(row, 0, numberText(m_times[row]));
        for (int column = 0; column < m_columns.size(); ++column) {
            const auto &value = m_columns[column].values[row];
            put(row, column + 1, value ? numberText(*value / m_columns[column].way.unit.per) : QString());
        }
    }
    for (int column = 0; column < names.size(); ++column)
        m_table->horizontalHeaderItem(column)->setToolTip(names[column]);
    m_isFilling = false;
}

// trace: SCR-MOTION-01.E7
void MotionTable::read(int row, int column, const QString &typed) {
    if (row >= m_times.size() || column > m_columns.size())
        return;
    const auto text = typed.trimmed();
    const auto was = column == 0 ? std::optional(m_times[row]) : m_columns[column - 1].values[row];
    const double per = column == 0 ? 1 : m_columns[column - 1].way.unit.per;
    if (text == (was ? numberText(*was / per) : QString()))
        return; // filled in, and not typed
    std::optional<double> value;
    if (column == 0 || isTurn(m_columns[column - 1].way)) {
        auto plain = text;
        plain.remove(u'°').replace(u',', u'.').replace(u'−', u'-');
        bool isNumber = false;
        const double number = plain.trimmed().toDouble(&isNumber);
        if (isNumber)
            value = number;
    } else if (!text.isEmpty()) {
        value = m_project.readLength(text);
    }
    if (!value && !text.isEmpty()) {
        fill();
        emit refused(tr("\"%1\" is not a number.").arg(text));
        return;
    }
    if (column > 0) {
        m_columns[column - 1].values[row] = value;
    } else if (value) {
        m_times[row] = *value;
    } else {
        m_times.removeAt(row);
        for (auto &one : m_columns)
            one.values.removeAt(row);
    }
    send();
}

void MotionTable::addTime() {
    m_times << (m_times.isEmpty() ? 0 : m_times.last() + 1);
    for (auto &column : m_columns) {
        const auto last = std::find_if(column.values.crbegin(), column.values.crend(), [](const auto &value) { return value.has_value(); });
        column.values << (last == column.values.crend() ? std::optional(column.way.value) : *last);
    }
    send();
}

void MotionTable::addJoint(const MotionChoice &way) {
    Column column{.way = way, .values = {}};
    for (qsizetype i = 0; i < m_times.size(); ++i)
        column.values << way.value;
    m_columns << column;
    send();
}

/** Asks for what the table has now; a joint without any value goes. */
void MotionTable::send() {
    QJsonArray rows;
    for (const auto &column : std::as_const(m_columns)) {
        QList<std::pair<double, double>> keys;
        for (qsizetype i = 0; i < m_times.size(); ++i)
            if (const auto &value = column.values[i])
                keys << std::pair(m_times[i], *value);
        std::ranges::stable_sort(keys, {}, &std::pair<double, double>::first);
        QJsonArray written;
        for (const auto &[time, value] : std::as_const(keys))
            written << QJsonObject{{u"time"_s, time}, {u"value"_s, value}};
        if (written.isEmpty())
            continue;
        auto row = column.way.way.json();
        row.insert(u"keys"_s, written);
        rows << row;
    }
    emit rowsWanted(rows);
}
