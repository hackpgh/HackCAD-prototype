#include "add_board_dialog.h"

#include "cards.h"
#include "interface_scale.h"
#include "screen_part.h"
#include "scroll_dialog.h"
#include "steady_scroll_area.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

// trace: DLG-ELEC-01.E1, E2, S1, I1, I2, I5, A1
AddBoardDialog::AddBoardDialog(const QString &why, QWidget *parent) : QDialog(parent) {
    nameScreenPart(*this, "DLG-ELEC-01"_L1, tr("Add board"));
    setWindowTitle(tr("Add board"));
    auto *cards = new QWidget;
    nameScreenPart(*cards, "DLG-ELEC-01.E1"_L1, tr("How to make the board"));
    auto *draw = new TypeCard(TypeCard::Large, u"board-draw"_s, tr("Draw a board here"), tr("Mill it in the space"), cards);
    auto *kicad = new TypeCard(TypeCard::Large, u"board-kicad"_s, tr("Link a KiCad file"), tr("Made by a fab house"), cards);
    auto *proto = new TypeCard(TypeCard::Large, u"board-proto"_s, tr("Proto board"), tr("Plan and test on a breadboard or perfboard"), cards);
    auto *reference = new TypeCard(TypeCard::Large, u"board-reference"_s, tr("Reference board"), tr("Type the size of a board you have"), cards);
    draw->setObjectName(u"boardDraw"_s);
    kicad->setObjectName(u"boardKicad"_s);
    proto->setObjectName(u"boardProto"_s);
    reference->setObjectName(u"boardReference"_s);
    kicad->setToolTip(tr("Boards from KiCad are not built yet"));
    proto->setToolTip(tr("Proto boards are not built yet"));
    reference->setToolTip(tr("Reference boards are not built yet"));
    auto *grid = new QGridLayout(cards);
    setScaledMargins(*grid, 0);
    setScaledSpacing(*grid, 10);
    grid->addWidget(draw, 0, 0);
    grid->addWidget(kicad, 0, 1);
    grid->addWidget(proto, 1, 0);
    grid->addWidget(reference, 1, 1);
    for (auto *card : {kicad, proto, reference})
        card->setEnabled(false);

    m_hint = quietLabel(tr("Pick how you want to make the board."));
    m_hint->setObjectName(u"boardHint"_s);
    m_continue = new QPushButton(tr("Continue"));
    nameScreenPart(*m_continue, "DLG-ELEC-01.E2"_L1, tr("Continue"));
    m_continue->setDefault(true);
    m_continue->setEnabled(false);
    auto *cancel = new QPushButton(tr("Cancel"));
    cancel->setObjectName(u"boardCancel"_s);
    cancel->setAutoDefault(false);
    auto *buttons = new QHBoxLayout;
    buttons->addWidget(m_hint, 1);
    buttons->addWidget(cancel);
    buttons->addWidget(m_continue);

    auto *content = new QWidget;
    auto *column = new QVBoxLayout(content);
    column->setContentsMargins({});
    setScaledSpacing(*column, 12);
    if (!why.isEmpty()) {
        auto *reason = new QLabel(why);
        reason->setObjectName(u"boardWhy"_s);
        reason->setWordWrap(true);
        column->addWidget(reason);
    }
    column->addWidget(cards);
    const auto *scroll = scroll_dialog::fill(*this, content, buttons);

    connect(draw, &TypeCard::toggled, this, [this](bool on) {
        m_continue->setEnabled(on);
        m_hint->setText(on ? tr("You draw the outline next.") : tr("Pick how you want to make the board."));
    });
    connect(draw, &TypeCard::doubleClicked, this, &QDialog::accept);
    connect(m_continue, &QPushButton::clicked, this, &QDialog::accept);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    scroll_dialog::fit(*this, [this, content, scroll] { return scroll_dialog::wantedSize(*this, *content, *scroll, *m_continue, 0); });
}
