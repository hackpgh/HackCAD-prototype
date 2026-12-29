#include "proto_types.h"

#include "cards.h"
#include "interface_scale.h"
#include "screen_part.h"
#include "theme.h"

#include <QButtonGroup>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include <array>

using namespace Qt::StringLiterals;

namespace {

constexpr int MOST = 100, COLUMNS = 24, ROWS = 18; ///< R-ELEC-003 C5, C8.

bool isRight(int holes) { return holes >= 1 && holes <= MOST; }

/** A number of holes, outlined in red while no board can have it. */
class HoleCount : public QSpinBox {
public:
    HoleCount(const QString &name, const QString &spoken, int holes) {
        setObjectName(name);
        setAccessibleName(spoken);
        setRange(0, 999); // a number out of the range is shown and explained, not changed
        setValue(holes);
    }

protected:
    void paintEvent(QPaintEvent *event) override {
        QSpinBox::paintEvent(event);
        if (isRight(value()))
            return;
        QPainter painter(this);
        painter.setPen(QPen(wrongColour(palette()), scaled(2.0)));
        painter.drawRect(QRectF(rect()).adjusted(1, 1, -1, -1));
    }
};

} // namespace

// trace: DLG-ELEC-01.E4, E5, S2, R-ELEC-003.C8
ProtoTypes::ProtoTypes(QWidget *parent) : QWidget(parent), m_sizes(makeSizes()), m_problem(new QLabel) {
    nameScreenPart(*this, "DLG-ELEC-01.E4"_L1, tr("Type of proto board"));
    m_problem->setObjectName(u"protoProblem"_s);
    colourWords(*m_problem, wrongColour(palette()));

    m_holes = new QWidget;
    nameScreenPart(*m_holes, "DLG-ELEC-01.E5"_L1, tr("Size in holes"));
    auto *row = new QHBoxLayout(m_holes);
    setScaledMargins(*row, 0, 0, 0, 3); // the line in a number box is a little lower than the box
    m_columns = new HoleCount(u"protoColumns"_s, tr("Columns"), COLUMNS);
    m_rows = new HoleCount(u"protoRows"_s, tr("Rows"), ROWS);
    row->addWidget(new QLabel(tr("Columns")));
    row->addWidget(m_columns);
    m_rowsBox = new QWidget;
    auto *rows = new QHBoxLayout(m_rowsBox);
    setScaledMargins(*rows, 0);
    rows->addWidget(new QLabel(tr("Rows")));
    rows->addWidget(m_rows);
    row->addWidget(m_rowsBox);
    row->addWidget(m_problem);
    row->addStretch(1);

    auto *all = new QVBoxLayout(this);
    setScaledMargins(*all, 0);
    all->addWidget(makeCards());
    all->addWidget(m_sizes);
    all->addWidget(m_holes);
    for (auto *count : {m_columns, m_rows})
        connect(count, &QSpinBox::valueChanged, this, [this] { show(m_type); });
    show({});
}

QWidget *ProtoTypes::makeCards() {
    struct Type {
        QString type, name, line;
    };
    const std::array types{Type{.type = u"breadboard"_s, .name = tr("Breadboard"), .line = tr("5-hole rows, power rails")},
                           Type{.type = u"perfboard"_s, .name = tr("Perfboard"), .line = tr("Every pad is separate")},
                           Type{.type = u"stripboard"_s, .name = tr("Stripboard"), .line = tr("Copper strips")},
                           Type{.type = u"buspattern"_s, .name = tr("Bus-pattern board"), .line = tr("Rows and rails, soldered")}};
    auto *cards = new QWidget;
    auto *row = new QHBoxLayout(cards);
    setScaledMargins(*row, 0);
    setScaledSpacing(*row, 8);
    for (const auto &one : types) {
        auto *card = new TypeCard(TypeCard::Small, u"proto-"_s + one.type, one.name, one.line, cards);
        card->setObjectName(u"proto-"_s + one.type);
        auto *column = new QVBoxLayout;
        setScaledSpacing(*column, 2);
        column->addWidget(card);
        column->addWidget(quietLabel(one.line));
        row->addLayout(column);
        connect(card, &TypeCard::toggled, this, [this, one](bool on) {
            if (on)
                show(one.type);
        });
        if (!m_breadboard)
            m_breadboard = card;
    }
    row->addStretch(1);
    return cards;
}

/** Full, half and mini breadboard. They show from the start, so that one click on a size chooses the breadboard too. */
QWidget *ProtoTypes::makeSizes() {
    auto *sizes = new QWidget;
    auto *row = new QHBoxLayout(sizes);
    setScaledMargins(*row, 0);
    auto *group = new QButtonGroup(sizes);
    const std::array<QStringList, 3> all{{{u"full"_s, tr("Full"), tr("Full breadboard, 63 columns, 830 holes")},
                                          {u"half"_s, tr("Half"), tr("Half breadboard, 30 columns, 400 holes")},
                                          {u"mini"_s, tr("Mini"), tr("Mini breadboard, 17 columns, 170 holes, no power rails")}}};
    for (const auto &one : all) {
        auto *button = new QPushButton(one[1]);
        button->setObjectName(u"proto-"_s + one[0]);
        button->setAccessibleName(one[2]);
        button->setToolTip(one[2]);
        button->setCheckable(true);
        button->setAutoDefault(false);
        group->addButton(button);
        row->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, size = one[0]] {
            m_size = size;
            m_breadboard->setChecked(true);
            show(u"breadboard"_s);
        });
    }
    row->addStretch(1);
    return sizes;
}

void ProtoTypes::show(const QString &type) {
    m_type = type;
    if (type == "breadboard"_L1)
        m_sizes->findChild<QPushButton *>(u"proto-"_s + m_size)->setChecked(true);
    m_sizes->setVisible(type.isEmpty() || type == "breadboard"_L1);
    m_holes->setVisible(!type.isEmpty() && type != "breadboard"_L1);
    m_rowsBox->setVisible(type != "buspattern"_L1); // its rows are those of a breadboard
    const bool isWrong = !type.isEmpty() && layout().isEmpty();
    m_problem->setText(tr("Use 1 to %1 holes.").arg(MOST));
    m_problem->setVisible(isWrong);
    m_columns->update();
    m_rows->update();
    emit changed();
}

QJsonObject ProtoTypes::layout() const {
    if (m_type.isEmpty())
        return {};
    if (m_type == "breadboard"_L1)
        return {{u"type"_s, u"breadboard-"_s + m_size}};
    const bool hasRows = m_type != "buspattern"_L1;
    if (!isRight(m_columns->value()) || (hasRows && !isRight(m_rows->value())))
        return {};
    QJsonObject args{{u"type"_s, m_type}, {u"columns"_s, m_columns->value()}};
    if (hasRows)
        args[u"rows"_s] = m_rows->value();
    return args;
}
