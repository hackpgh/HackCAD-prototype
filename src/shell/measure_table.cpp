#include "measure_table.h"

#include "interface_scale.h"
#include "project.h"
#include "step_edit.h"
#include "stock_facts.h"
#include "theme.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QPushButton>
#include <QScopedValueRollback>
#include <QScrollBar>
#include <QTableWidget>
#include <QVBoxLayout>

#include <cmath>
#include <optional>

using namespace Qt::StringLiterals;

namespace {

constexpr int MOST_ROWS_SHOWN = 6, MOST_FITTING = 3; // more columns than that keep their widths, and the table scrolls sideways
constexpr double INCH = 25.4;

/** As typed, with the point or the comma of the member. */
std::optional<double> numberIn(QString text) {
    text = text.trimmed().replace(u',', u'.');
    bool isNumber = false;
    const double value = text.toDouble(&isNumber);
    return isNumber && std::isfinite(value) ? std::optional(value) : std::nullopt;
}

} // namespace

MeasureTable::MeasureTable(const Project &project, const QString &name, const QString &label, const QString &addText, const QString &removeText, const QList<Column> &columns)
    : m_project(project), m_columns(columns), m_table(new QTableWidget(0, int(columns.size()))), m_add(new QPushButton(addText)), m_remove(new QPushButton(removeText)) {
    m_table->setObjectName(name);
    m_table->setAccessibleName(label);
    m_table->verticalHeader()->hide();
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setTabKeyNavigation(false); // Tab goes on to the next field; the arrow keys go through the cells
    const bool isWide = columns.size() > MOST_FITTING;
    m_table->horizontalHeader()->setSectionResizeMode(isWide ? QHeaderView::ResizeToContents : QHeaderView::Stretch);
    m_table->horizontalHeader()->setHighlightSections(false);
    m_table->setHorizontalScrollBarPolicy(isWide ? Qt::ScrollBarAlwaysOn : Qt::ScrollBarAlwaysOff);
    m_add->setObjectName(name + u"Add"_s);
    m_remove->setObjectName(name + u"Remove"_s);
    m_remove->setEnabled(false);
    for (auto *button : {m_add, m_remove})
        button->setAutoDefault(false);
    auto *column = new QVBoxLayout(this);
    column->setContentsMargins({});
    setScaledSpacing(*column, 6);
    column->addWidget(m_table);
    auto *row = new QHBoxLayout;
    row->addWidget(m_add);
    row->addWidget(m_remove);
    row->addStretch(1);
    column->addLayout(row);
    connect(m_add, &QPushButton::clicked, this, [this] { add(m_newRow); });
    connect(m_remove, &QPushButton::clicked, this, [this] {
        m_table->removeRow(m_table->currentRow());
        fitHeight();
        emit edited();
    });
    connect(m_table, &QTableWidget::currentCellChanged, this, [this](int at) { m_remove->setEnabled(at >= 0); });
    connect(m_table, &QTableWidget::cellChanged, this, [this] {
        if (!m_loads)
            emit edited();
    });
    whenScaled(*this, [this] { fitHeight(); });
}

void MeasureTable::load(const QJsonArray &rows) {
    const QScopedValueRollback loads(m_loads, true);
    m_table->setRowCount(0);
    for (int i = 0; i < m_columns.size(); ++i) {
        const auto &column = m_columns[i];
        auto *head = new QTableWidgetItem(column.isLength ? tr("%1, %2", "a size, and its unit").arg(column.title, usesMillimetres(m_project) ? tr("mm") : tr("in")) : column.title);
        head->setToolTip(column.tip);
        m_table->setHorizontalHeaderItem(i, head);
    }
    for (const auto &row : rows)
        append(row.toObject());
    m_remove->setEnabled(m_table->currentRow() >= 0);
    fitHeight();
}

void MeasureTable::append(const QJsonObject &row) {
    const QScopedValueRollback loads(m_loads, true);
    const int at = m_table->rowCount();
    m_table->insertRow(at);
    const double unit = usesMillimetres(m_project) ? 1 : INCH;
    for (int i = 0; i < m_columns.size(); ++i) {
        const auto &column = m_columns[i];
        const auto value = row[column.key];
        if (!column.words.isEmpty()) {
            auto *box = new QComboBox;
            for (const auto &[key, words] : column.words)
                box->addItem(words, key);
            box->setCurrentIndex(qMax(0, box->findData(value.toString())));
            box->setAccessibleName(column.title);
            connect(box, &QComboBox::currentIndexChanged, this, &MeasureTable::edited);
            m_table->setCellWidget(at, i, box);
            continue;
        }
        auto *cell = new QTableWidgetItem(!column.isLength ? value.toString() : value.isDouble() ? QString::number(value.toDouble() / unit, 'g', 8) : QString());
        cell->setToolTip(column.tip);
        m_table->setItem(at, i, cell);
    }
}

void MeasureTable::add(const QJsonObject &row) {
    append(row);
    fitHeight();
    m_table->setCurrentCell(m_table->rowCount() - 1, 0);
    m_table->setFocus();
    emit edited();
}

std::optional<QJsonArray> MeasureTable::rows() const {
    QJsonArray rows;
    bool isRead = true;
    const double unit = usesMillimetres(m_project) ? 1 : INCH;
    for (int at = 0; at < m_table->rowCount(); ++at) {
        QJsonObject row;
        for (int i = 0; i < m_columns.size(); ++i) {
            const auto &column = m_columns[i];
            if (const auto *box = qobject_cast<const QComboBox *>(m_table->cellWidget(at, i))) {
                row.insert(column.key, box->currentData().toString());
                continue;
            }
            const auto text = m_table->item(at, i)->text();
            if (!column.isLength) {
                row.insert(column.key, text.trimmed());
                continue;
            }
            const auto value = numberIn(text);
            if (value && (column.mayBeZero || *value > 0))
                row.insert(column.key, *value * unit);
            else if (!column.mayBeEmpty || !text.trimmed().isEmpty())
                isRead = false;
        }
        rows.append(row);
    }
    return isRead ? std::optional(rows) : std::nullopt;
}

/** As high as its rows, up to a few, after which it scrolls. */
void MeasureTable::fitHeight() {
    const int rows = qBound(1, m_table->rowCount(), MOST_ROWS_SHOWN);
    m_table->setVisible(m_table->rowCount() > 0);
    m_table->setFixedHeight(m_table->horizontalHeader()->sizeHint().height() + rows * m_table->verticalHeader()->defaultSectionSize() + 2 * m_table->frameWidth() +
                            (m_columns.size() > MOST_FITTING ? m_table->horizontalScrollBar()->sizeHint().height() : 0));
}
