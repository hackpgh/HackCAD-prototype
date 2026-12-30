#include "wire_fields.h"

#include "board_words.h"
#include "operation_panel_parts.h"
#include "screen_part.h"
#include "theme.h"
#include "translations.h"

#include <QFont>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QLabel>
#include <QListWidget>
#include <QPalette>
#include <QPushButton>
#include <QRadioButton>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

WireFields::WireFields(QWidget *parent) : QWidget(parent), m_heading(operation_panel::headingOf({})), m_words(new QLabel), m_extras(new QLabel), m_wireName(new QLabel), m_list(operation_panel::rowList({}, tr("Connections of the circuit"))),
      m_remove(new QPushButton(tr("Remove connection"))), m_wireBox(new QWidget) {
    nameScreenPart(*this, "SCR-ELEC-01.E8"_L1, tr("Wires"));
    auto *layout = operation_panel::panelLayout(*this);
    m_heading->setObjectName(u"wiresHeading"_s);
    m_words->setObjectName(u"wiresWords"_s);
    m_words->setWordWrap(true);
    m_extras->setObjectName(u"wiresExtras"_s);
    m_extras->setWordWrap(true);
    m_list->setObjectName(u"wiresList"_s);
    m_remove->setObjectName(u"wiresRemove"_s);
    m_remove->setAutoDefault(false);
    m_remove->setToolTip(tr("Takes the connection that is picked in the list out of the circuit. Its wire stays on the board"));

    auto *wire = operation_panel::panelLayout(*m_wireBox);
    m_wireName->setObjectName(u"wireName"_s);
    m_wireName->setWordWrap(true);
    auto *away = new QPushButton(tr("Delete the wire"));
    away->setObjectName(u"wireDelete"_s);
    away->setAutoDefault(false);
    wire->addWidget(m_wireName);
    wire->addWidget(away);

    layout->addWidget(m_wireBox);
    layout->addWidget(m_heading);
    layout->addWidget(m_extras);
    layout->addWidget(m_words);
    layout->addWidget(m_list);
    layout->addWidget(m_remove);
    layout->addWidget(makeStyle());
    connect(away, &QPushButton::clicked, this, [this] { emit commandWanted(u"delete_wire"_s, {{u"from"_s, m_wire.value(u"from")}, {u"to"_s, m_wire.value(u"to")}}); });
    connect(m_list, &QListWidget::itemClicked, this, &WireFields::choose);
    connect(m_list, &QListWidget::itemActivated, this, &WireFields::choose);
    connect(m_list, &QListWidget::currentRowChanged, this, [this](int row) { m_remove->setEnabled(row >= 0); });
    connect(m_remove, &QPushButton::clicked, this, &WireFields::removeCurrent);
    m_remove->setEnabled(false);
}

// trace: SCR-ELEC-01.E9, R-ELEC-006.C1
QWidget *WireFields::makeStyle() {
    auto *box = new QWidget;
    nameScreenPart(*box, "SCR-ELEC-01.E9"_L1, tr("Wire style"));
    auto *row = new QHBoxLayout(box);
    row->setContentsMargins({});
    auto *flat = new QRadioButton(tr("Flat jumper"));
    flat->setObjectName(u"wireFlat"_s);
    flat->setToolTip(tr("The next wire lies flat on the board, straight from hole to hole"));
    flat->setChecked(true);
    auto *flexible = new QRadioButton(tr("Flexible"));
    flexible->setObjectName(u"wireFlexible"_s);
    flexible->setToolTip(tr("The next wire is a flexible jumper that arches over the board"));
    row->addWidget(flat);
    row->addWidget(flexible);
    row->addStretch(1);
    connect(flexible, &QRadioButton::toggled, this, &WireFields::styleWanted);
    return box;
}

void WireFields::showBoard(const QJsonObject &board, const QJsonObject &selected) {
    m_board = board;
    showWire(selected);
    fill();
}

void WireFields::showNext(const QJsonObject &next) {
    m_next = next;
    fill();
}

/** The wire that is selected, with its length for the box of flat jumpers (R-ELEC-006 C2). */
void WireFields::showWire(const QJsonObject &wire) {
    m_wire = wire;
    m_wireBox->setVisible(!wire.isEmpty());
    if (!wire.isEmpty())
        m_wireName->setText(board_words::wireText(wire));
}

/** The rows change their words and stay the rows they are, as a click on one of them may be what calls this. */
// trace: R-ELEC-007.C6, SCR-ELEC-01.S2, S3, S4
void WireFields::fill() {
    const auto connections = m_board.value(u"connections").toArray(), extras = m_board.value(u"extras").toArray();
    const int wires = int(m_board.value(u"wires").toArray().size()), open = m_board.value(u"unmade").toInt();
    m_heading->setText(connections.isEmpty() ? tr("Wires × %1").arg(wires) : tr("Wires × %1 · %2 to go").arg(wires).arg(open));
    m_words->setVisible(open == 0);
    m_words->setText(connections.isEmpty() ? tr("No connections yet. Draw a wire, paste a pin list, or choose a pin map.") : u"✓ "_s + tr("Every connection is made."));
    auto colours = palette();
    if (!connections.isEmpty())
        colours.setColor(QPalette::WindowText, rightColour(colours));
    m_words->setPalette(colours);
    QStringList reasons;
    for (const auto &extra : extras)
        reasons << u"⚠ "_s + board_words::extraText(extra.toObject());
    m_extras->setText(reasons.join(u'\n'));
    m_extras->setVisible(!reasons.isEmpty());

    while (m_list->count() > connections.size())
        delete m_list->takeItem(m_list->count() - 1);
    for (int i = 0; i < int(connections.size()); ++i) {
        const auto connection = connections[i].toObject();
        auto *item = i < m_list->count() ? m_list->item(i) : new QListWidgetItem(m_list);
        const bool isMade = connection.value(u"made").toBool(), isNext = !isMade && connection == m_next;
        const auto words = board_words::connectionText(connection);
        item->setText((isMade ? u"✓ "_s : isNext ? u"▸ "_s : u"○ "_s) + words);
        item->setData(Qt::AccessibleTextRole, isMade ? tr("%1, made").arg(words) : isNext ? tr("%1, next").arg(words) : tr("%1, still to make").arg(words));
        QFont bold; // the weight alone, so that the size follows the list
        bold.setBold(true);
        item->setData(Qt::FontRole, isNext ? QVariant(bold) : QVariant());
        if (isNext)
            m_list->scrollToItem(item);
    }
    m_list->setVisible(!connections.isEmpty());
    m_remove->setVisible(!connections.isEmpty());
    operation_panel::fitRows(*m_list);
}

/** A connection that is still to make becomes the next one. */
void WireFields::choose(const QListWidgetItem *item) {
    const auto connections = m_board.value(u"connections").toArray();
    const int row = m_list->row(item);
    if (connections[row]["made"_L1].toBool())
        return;
    int place = 0;
    for (int i = 0; i < row; ++i)
        place += connections[i]["made"_L1].toBool() ? 0 : 1;
    emit nextWanted(place);
}

// trace: R-ELEC-006.C8, SCR-ELEC-01.I8
void WireFields::removeCurrent() {
    const auto connection = m_board.value(u"connections").toArray()[m_list->currentRow()].toObject();
    if (!connection.isEmpty())
        emit commandWanted(u"remove_connection"_s, board_words::endsOf(connection));
}
