#include "lumber_order_page.h"

#include "cards.h"
#include "cut_tables.h"
#include "form_rows.h"
#include "interface_scale.h"
#include "sheet_pdf.h"
#include "theme.h"
#include "translations.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QRegularExpression>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

LumberOrderPage::LumberOrderPage(QWidget *parent)
    : QWidget(parent), m_waste(new QComboBox), m_table(CutTables::make(u"SCR-WOOD-08.E4"_s, tr("Lumber order"), {tr("Stock"), tr("To buy"), tr("Parts")})),
      m_none(quietLabel(tr("Nothing to buy yet · Give the parts a stock"))), m_tooLarge(new QLabel) {
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_waste->setObjectName(u"waste"_s);
    m_waste->setAccessibleName(tr("Waste"));
    m_waste->setEditable(true);
    m_waste->setInsertPolicy(QComboBox::NoInsert);
    m_waste->setCompleter(nullptr);
    m_waste->addItem(tr("FAS · 20 %"), 20);
    m_waste->addItem(tr("#1 common · 30 %"), 30);
    m_waste->setToolTip(tr("What is added to rough lumber for knots, splits and saw cuts. FAS is the best grade of hardwood, with long clear boards; "
                           "#1 common has more knots, so more of it is lost. Or type a number of your own"));
    m_none->setObjectName(u"nothingToBuy"_s);
    m_none->setAlignment(Qt::AlignCenter);
    m_tooLarge->setObjectName(u"tooLargeToBuy"_s);
    m_tooLarge->setTextFormat(Qt::PlainText);
    m_tooLarge->setWordWrap(true);
    colourWords(*m_tooLarge, wrongColour(palette()));
    showsWordsFrom(*m_tooLarge, WordsFrom::data);
    auto *line = newFormRow();
    auto *word = new QLabel(tr("Waste"));
    word->setBuddy(m_waste);
    line->addWidget(word);
    line->addWidget(m_waste);
    line->addWidget(quietLabel(tr("for rough lumber"), true));
    line->addStretch();
    auto *rows = new QVBoxLayout(this);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 4);
    rows->addLayout(line);
    rows->addWidget(m_tooLarge);
    rows->addWidget(m_table, 1);
    rows->addWidget(m_none, 1);
    connect(m_waste, &QComboBox::activated, this, [this](int index) { emit wasteWanted(m_waste->itemData(index).toDouble()); });
    connect(m_waste->lineEdit(), &QLineEdit::editingFinished, this, &LumberOrderPage::readTyped);
    showOrder({});
}

// trace: R-WOOD-017.C4, C5, C6
QString LumberOrderPage::toBuy(const QJsonObject &stock) {
    const auto buy = stock["buy"_L1].toString();
    const int count = stock["count"_L1].toInt();
    const auto size = stock["size"_L1].toString();
    if (buy == "feet"_L1)
        return count == 1 ? tr("1 board foot") : tr("%n board feet", nullptr, count);
    if (buy == "sheets"_L1)
        return (count == 1 ? tr("1 sheet, %1") : tr("%n sheets, %1", nullptr, count)).arg(size);
    if (buy == "lengths"_L1)
        return (count == 1 ? tr("1 length, %1") : tr("%n lengths, %1", nullptr, count)).arg(size);
    QStringList pieces;
    for (const auto &blank : stock["blanks"_L1].toArray()) {
        const int same = blank["count"_L1].toInt();
        pieces << (same == 1 ? tr("1 piece, %1 × %2") : tr("%n pieces, %1 × %2", nullptr, same))
                      .arg(blank["width"_L1]["text"_L1].toString(), blank["length"_L1]["text"_L1].toString());
    }
    return pieces.join(u" · "_s);
}

void LumberOrderPage::showOrder(const QJsonObject &order) {
    m_table->setRowCount(0);
    QStringList tooLarge;
    for (const auto &value : order["stocks"_L1].toArray()) {
        const auto stock = value.toObject();
        const auto name = stock["stock"_L1]["name"_L1].toString();
        // The first digits that the rounding took away (C4).
        const auto tip = stock["buy"_L1] != "feet"_L1 ? QString()
                                                      : tr("Exactly %1 board feet: %2 in the parts, and the waste")
                                                            .arg(QString::number(stock["exact"_L1].toDouble(), 'f', 2), QString::number(stock["net"_L1].toDouble(), 'f', 2));
        CutTables::addRow(*m_table, {name, toBuy(stock), QString::number(stock["parts"_L1].toInt())}, tip);
        for (const auto &part : stock["tooLarge"_L1].toArray())
            tooLarge << tr("%1 does not fit %2").arg(part.toString(), name);
    }
    m_tooLarge->setText(tooLarge.join(u'\n'));
    m_tooLarge->setVisible(!tooLarge.isEmpty());
    m_table->setVisible(m_table->rowCount() > 0);
    m_none->setVisible(m_table->rowCount() == 0);
}

// trace: R-WOOD-017.C3, C7
void LumberOrderPage::showWaste(const QJsonObject &settings) {
    if (settings.isEmpty())
        return;
    const auto grade = settings["grade"_L1].toString();
    m_shown = grade == "fas"_L1 ? m_waste->itemText(0) : grade == "common"_L1 ? m_waste->itemText(1) : tr("%1 %").arg(settings["waste"_L1].toDouble());
    if (m_waste->lineEdit()->hasFocus() && m_waste->lineEdit()->isModified())
        return; // somebody is typing
    showShown();
}

/** The box reads its own text after this and would take one that is put back now for a choice, so the text changes later. */
void LumberOrderPage::readTyped() {
    const auto typed = m_waste->currentText().trimmed();
    if (typed == m_shown || typed == m_typed || m_waste->findText(typed) >= 0)
        return;
    m_typed = typed;
    m_waste->lineEdit()->setModified(false);
    static const QRegularExpression number(u"(?<![-\\d.,])(\\d+(?:[.,]\\d+)?)\\s*%?$"_s);
    if (const auto found = number.match(typed); found.hasMatch()) {
        emit wasteWanted(found.captured(1).replace(u',', u'.').toDouble()); // and showWaste() comes with the answer
        return;
    }
    emit refused(tr("Type the waste as a number from 0 to 100"));
    QTimer::singleShot(0, this, &LumberOrderPage::showShown);
}

void LumberOrderPage::showShown() {
    m_typed.clear();
    const QSignalBlocker quiet(m_waste);
    m_waste->setEditText(m_shown);
}

QList<PaperPage> LumberOrderPage::pages(const QString &project, const QString &notCounted, bool onLetter) const {
    QStringList below{tr("Waste for rough lumber: %1").arg(m_shown)};
    if (m_tooLarge->isVisibleTo(this))
        below << m_tooLarge->text().split(u'\n');
    if (!notCounted.isEmpty())
        below << notCounted;
    return CutTables::pages(*m_table, tr("%1 · lumber order").arg(project), {0.45, 0.43, 0.12}, below, onLetter);
}
