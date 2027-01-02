#include "proto_fields.h"

#include "board_words.h"
#include "operation_panel_parts.h"
#include "screen_part.h"
#include "translations.h"

#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr qsizetype MOST_HOLES = 8; ///< More are not listed one by one.

QPushButton *button(const QString &name, const QString &words) {
    auto *made = new QPushButton(words);
    made->setObjectName(name);
    made->setAutoDefault(false);
    return made;
}

QLineEdit *field(const QString &name, const QString &spoken) {
    auto *made = new QLineEdit;
    made->setObjectName(name);
    made->setAccessibleName(spoken);
    return made;
}

} // namespace

ProtoFields::ProtoFields(QWidget *parent) : QWidget(parent), m_partBox(makePart()), m_railsBox(makeRails()), m_missingBox(makeMissing()) {
    auto *layout = operation_panel::panelLayout(*this);
    layout->addWidget(m_partBox);
    layout->addWidget(m_railsBox);
    layout->addWidget(m_missingBox);
    auto *remove = button({}, tr("Delete this board"));
    nameScreenPart(*remove, "SCR-ELEC-01.E18"_L1, remove->text());
    remove->setToolTip(tr("Deletes this layout. The parts and their connections stay in the circuit"));
    layout->addWidget(remove);
    connect(remove, &QPushButton::clicked, this, [this] { emit commandWanted(u"delete_layout"_s, {}); });
}

// trace: SCR-ELEC-01.E6, R-ELEC-004.C8
QWidget *ProtoFields::makePart() {
    auto *box = new QWidget;
    nameScreenPart(*box, "SCR-ELEC-01.E6"_L1, tr("Placement"));
    auto *layout = operation_panel::panelLayout(*box);
    m_name = operation_panel::headingOf({});
    m_name->setObjectName(u"protoName"_s);
    showsWordsFrom(*m_name, WordsFrom::data); // as the library calls the part
    m_legs = new QLabel;
    m_legs->setObjectName(u"protoLegs"_s);
    m_legs->setWordWrap(true);
    m_fields = new QWidget;
    m_form = operation_panel::formOf(*m_fields);
    m_value = field(u"protoValue"_s, tr("Value"));
    m_value->setPlaceholderText(tr("such as 220 Ω"));
    m_value->setMaxLength(32);
    m_span = new QLabel;
    m_span->setObjectName(u"protoSpan"_s);
    m_hole = field(u"protoHole"_s, tr("Hole of the first leg"));
    m_toHole = field(u"protoToHole"_s, tr("Hole of the second leg"));
    m_holes = new QLabel;
    m_holes->setObjectName(u"protoHoles"_s);
    m_holes->setWordWrap(true);
    m_form->addRow(tr("Value"), m_value);
    m_form->addRow(tr("Span"), m_span);
    m_form->addRow(tr("First leg in"), m_hole);
    m_form->addRow(tr("Second leg in"), m_toHole);
    m_form->addRow(tr("Holes"), m_holes);
    m_buttons = new QWidget;
    auto *row = new QHBoxLayout(m_buttons);
    row->setContentsMargins({});
    auto *turn = button(u"protoTurn"_s, tr("Turn 90°"));
    auto *off = button(u"protoOff"_s, tr("Take off the board"));
    row->addWidget(turn);
    row->addWidget(off);
    for (auto *one : std::initializer_list<QWidget *>{m_name, m_legs, m_fields, m_buttons})
        layout->addWidget(one);
    connect(m_value, &QLineEdit::editingFinished, this, [this] {
        const auto value = m_value->text().trimmed();
        if (!m_part.isEmpty() && value != m_part.value(u"value").toString())
            emit commandWanted(u"set_part_value"_s, {{u"part"_s, m_part.value(u"part")}, {u"value"_s, value}});
    });
    for (auto *one : {m_hole, m_toHole})
        connect(one, &QLineEdit::editingFinished, this, &ProtoFields::place);
    connect(turn, &QPushButton::clicked, this, [this] {
        const double to = std::fmod(m_part.value(u"rotation").toDouble() + 90, 360);
        emit commandWanted(u"place_in_holes"_s, {{u"part"_s, m_part.value(u"part")}, {u"rotation"_s, to}});
    });
    connect(off, &QPushButton::clicked, this, [this] { emit commandWanted(u"take_off_board"_s, {{u"part"_s, m_part.value(u"part")}}); });
    return box;
}

/** Puts the legs into the holes that were typed. */
void ProtoFields::place() {
    const auto legs = m_part.value(u"legs").toArray();
    if (legs.isEmpty())
        return;
    const auto hole = m_hole->text().trimmed().toLower(), toHole = m_toHole->text().trimmed().toLower();
    const bool isStretched = m_part.value(u"span").isDouble();
    if (hole == legs.first()["hole"_L1].toString() && (!isStretched || toHole == legs.last()["hole"_L1].toString()))
        return;
    QJsonObject args{{u"part"_s, m_part.value(u"part")}, {u"hole"_s, hole}, {u"rotation"_s, m_part.value(u"rotation")}};
    if (isStretched)
        args[u"to_hole"_s] = toHole;
    emit commandWanted(u"place_in_holes"_s, args);
}

// trace: R-ELEC-003.C7, SCR-ELEC-01.E17, S6
QWidget *ProtoFields::makeRails() {
    auto *box = new QWidget;
    nameScreenPart(*box, "SCR-ELEC-01.E17"_L1, tr("Power rails"));
    auto *layout = operation_panel::panelLayout(*box);
    layout->addWidget(operation_panel::headingOf(tr("Power rails")));
    auto *fields = new QWidget;
    m_rails = operation_panel::formOf(*fields);
    layout->addWidget(fields);
    return box;
}

QWidget *ProtoFields::makeMissing() {
    auto *box = new QWidget;
    box->setObjectName(u"protoMissingBox"_s);
    auto *layout = operation_panel::panelLayout(*box);
    auto *heading = operation_panel::headingOf(tr("Not shown here"));
    layout->addWidget(heading);
    m_missing = operation_panel::rowList(u"SCR-ELEC-01.E20"_s, tr("Parts that cannot be shown on a breadboard, and why"));
    showsWordsFrom(*m_missing, WordsFrom::core);
    heading->setBuddy(m_missing);
    layout->addWidget(m_missing);
    box->hide();
    return box;
}

// trace: R-ELEC-045.C4
void ProtoFields::showMissing(const QJsonArray &leftOut) {
    const auto parts = m_board.value(u"parts").toArray();
    m_missing->clear();
    for (const auto &one : leftOut)
        if (std::ranges::none_of(parts, [&one](const auto &part) { return part["part"_L1].toString() == one["part"_L1].toString(); }))
            m_missing->addItem(one["text"_L1].toString());
    m_missingBox->setVisible(m_missing->count() > 0);
    operation_panel::fitRows(*m_missing);
}

void ProtoFields::showBoard(const QJsonObject &board, const QString &selected) {
    m_board = board;
    m_part = {};
    const auto parts = board[u"parts"].toArray();
    for (const auto &one : parts)
        if (one[u"part"].toString() == selected)
            m_part = one.toObject();
    showPart();
    showRails();
}

void ProtoFields::showPart() {
    m_partBox->setVisible(!m_part.isEmpty());
    if (m_part.isEmpty())
        return;
    m_fields->show();
    m_buttons->show();
    const auto part = m_part.value(u"part").toString();
    const auto legs = m_part.value(u"legs").toArray();
    const bool isStretched = m_part.value(u"span").isDouble();
    m_name->setText(u"%1 %2"_s.arg(part, m_part.value(u"name").toString()).trimmed());
    m_legs->setText(board_words::legsText({{u"legs"_s, legs}, {u"good"_s, legs.size()}}));
    m_value->setText(m_part.value(u"value").toString());
    if (isStretched) {
        const auto span = m_part.value(u"span").toDouble();
        m_span->setText(span == 1 ? tr("%1 · 1 hole").arg(part) : tr("%1 · %2 holes").arg(part).arg(span, 0, 'g', 3));
        m_toHole->setText(legs.last()["hole"_L1].toString());
    }
    m_hole->setText(legs.isEmpty() ? QString() : legs.first()["hole"_L1].toString());
    QStringList holes;
    for (const auto &leg : legs)
        holes << leg["hole"_L1].toString();
    if (holes.size() > MOST_HOLES)
        holes = {tr("%1 to %2, %3 holes").arg(holes.first(), holes.last()).arg(holes.size())};
    m_holes->setText(holes.join(u", "_s));
    m_form->setRowVisible(m_span, isStretched);
    m_form->setRowVisible(m_toHole, isStretched);
    m_form->setRowVisible(m_holes, !isStretched);
}

void ProtoFields::showHeld(const QJsonObject &preview) {
    const auto legs = preview[u"legs"].toArray();
    if (legs.isEmpty()) {
        showPart();
        return;
    }
    const auto drawing = preview[u"drawing"].toObject();
    m_name->setText(u"%1 %2"_s.arg(preview[u"part"].toString(), drawing[u"name"].toString()).trimmed());
    m_legs->setText(board_words::legsText(preview));
    m_fields->hide();
    m_buttons->hide();
    m_partBox->show();
}

void ProtoFields::showRails() {
    const auto rails = m_board.value(u"rails").toArray(), nets = m_board.value(u"nets").toArray();
    m_railsBox->setVisible(!rails.isEmpty());
    for (int row = 0; row < m_rails->rowCount(); ++row) // another board may have fewer breadboards side by side
        m_rails->setRowVisible(row, row < rails.size());
    for (const auto &one : rails) {
        const auto rail = one["rail"_L1].toString(), name = u"rail"_s + rail;
        auto *list = m_railsBox->findChild<QComboBox *>(name);
        if (!list) {
            list = new QComboBox;
            list->setObjectName(name);
            const auto words = board_words::railText(rail);
            list->setAccessibleName(tr("Net of the %1").arg(words));
            operation_panel::mayBeNarrow(*list);
            m_rails->addRow(words, list);
            connect(list, &QComboBox::activated, this,
                    [this, rail, list] { emit commandWanted(u"set_rail_net"_s, {{u"rail"_s, rail}, {u"net"_s, list->currentData().toString()}}); });
        }
        list->clear();
        list->addItem(tr("no net"), QString());
        for (const auto &net : nets)
            list->addItem(net["shown"_L1].toString(), net["id"_L1].toString());
        list->setCurrentIndex(std::max(0, list->findData(one["net"_L1].toString())));
    }
}
