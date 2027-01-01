#include "add_board_dialog.h"

#include "cards.h"
#include "interface_scale.h"
#include "proto_types.h"
#include "screen_part.h"
#include "scroll_dialog.h"
#include "steady_scroll_area.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

// trace: DLG-ELEC-01.E1, E2, E7, S1, I1, I2, I5, A1
AddBoardDialog::AddBoardDialog(const QString &why, QWidget *parent) : QDialog(parent) {
    nameScreenPart(*this, "DLG-ELEC-01"_L1, tr("Add board"));
    setWindowTitle(tr("Add board"));
    auto *cards = new QWidget;
    nameScreenPart(*cards, "DLG-ELEC-01.E1"_L1, tr("How to make the board"));
    auto *draw = m_draw = new TypeCard(TypeCard::Large, u"board-draw"_s, tr("Draw a board here"), tr("Mill it in the space"), cards);
    auto *kicad = new TypeCard(TypeCard::Large, u"board-kicad"_s, tr("Link a KiCad file"), tr("Made by a fab house"), cards);
    auto *proto = m_proto = new TypeCard(TypeCard::Large, u"board-proto"_s, tr("Proto board"), tr("Plan and test on a breadboard or perfboard"), cards);
    auto *reference = m_reference = new TypeCard(TypeCard::Large, u"board-reference"_s, tr("Reference board"), tr("Type the size of a board you have"), cards);
    auto *controller = m_controller = new TypeCard(TypeCard::Large, u"board-controller"_s, tr("Game controller"), tr("Buttons, stick and Pi, already connected"), cards);
    draw->setObjectName(u"boardDraw"_s);
    kicad->setObjectName(u"boardKicad"_s);
    proto->setObjectName(u"boardProto"_s);
    reference->setObjectName(u"boardReference"_s);
    controller->setObjectName(u"boardController"_s);
    kicad->setToolTip(tr("Boards from KiCad are not built yet"));
    auto *grid = new QGridLayout(cards);
    setScaledMargins(*grid, 0);
    setScaledSpacing(*grid, 10);
    grid->addWidget(draw, 0, 0);
    grid->addWidget(kicad, 0, 1);
    grid->addWidget(proto, 1, 0);
    grid->addWidget(reference, 1, 1);
    grid->addWidget(controller, 2, 0);
    kicad->setEnabled(false);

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
    m_types = new ProtoTypes;
    m_types->hide();
    column->addWidget(m_types);
    const auto *scroll = scroll_dialog::fill(*this, content, buttons);

    const auto wanted = [this, content, scroll] { return scroll_dialog::wantedSize(*this, *content, *scroll, *m_continue, 0); };
    for (auto *card : {draw, proto, reference, controller})
        connect(card, &TypeCard::toggled, this, &AddBoardDialog::showChoice);
    const auto grow = [this, wanted] { fitToScreen(*this, size().expandedTo(wanted())); };
    connect(proto, &TypeCard::toggled, this, grow); // the types need more room, and the fields of some more than the others
    connect(m_types, &ProtoTypes::changed, this, &AddBoardDialog::showChoice);
    connect(m_types, &ProtoTypes::changed, this, grow);
    for (auto *card : {draw, reference, controller})
        connect(card, &TypeCard::doubleClicked, this, &QDialog::accept);
    connect(m_continue, &QPushButton::clicked, this, &QDialog::accept);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    scroll_dialog::fit(*this, wanted);
}

void AddBoardDialog::showChoice() {
    const bool isProto = m_proto->isChecked();
    m_types->setVisible(isProto);
    const bool isReady = isProto || !boardTemplate().isEmpty();
    m_continue->setText(isReady ? tr("Add board") : tr("Continue"));
    nameScreenPart(*m_continue, isProto ? "DLG-ELEC-01.E7"_L1 : "DLG-ELEC-01.E2"_L1, m_continue->text());
    m_continue->setEnabled(isProto ? !m_types->layout().isEmpty() : m_draw->isChecked() || isReferenceWanted() || isReady);
    const auto next = isProto ? tr("You place the parts next.")
                      : isReady ? tr("Its parts and traces are on it. You can change them all.")
                      : isReferenceWanted() ? tr("You type what you measured next.") : tr("You draw the outline next.");
    const auto missing = isProto ? tr("Pick the type and the size.") : tr("Pick how you want to make the board.");
    m_hint->setText(m_continue->isEnabled() ? next : missing);
}

QString AddBoardDialog::boardTemplate() const { return m_controller->isChecked() ? u"game-controller"_s : QString(); }

bool AddBoardDialog::isReferenceWanted() const { return m_reference->isChecked(); }

QJsonObject AddBoardDialog::protoBoard() const { return m_proto->isChecked() ? m_types->layout() : QJsonObject(); }
