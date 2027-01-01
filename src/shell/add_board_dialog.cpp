#include "add_board_dialog.h"

#include "board_words.h"
#include "cards.h"
#include "interface_scale.h"
#include "proto_types.h"
#include "screen_part.h"
#include "scroll_dialog.h"
#include "steady_scroll_area.h"
#include "translations.h"
#include "wrapped_label.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

// trace: DLG-ELEC-01.E1, E2, E7, S1, I1, I2, I5, A1, R-ELEC-020.C1
AddBoardDialog::AddBoardDialog(const QString &why, QWidget *parent) : QDialog(parent) {
    nameScreenPart(*this, "DLG-ELEC-01"_L1, tr("Add board"));
    setWindowTitle(tr("Add board"));
    auto *cards = m_cards = new QWidget;
    nameScreenPart(*cards, "DLG-ELEC-01.E1"_L1, tr("How to make the board"));
    auto *draw = m_draw = new TypeCard(TypeCard::Large, u"board-draw"_s, tr("Draw a board here"), tr("Mill it in the space"), cards);
    auto *kicad = m_kicad = new TypeCard(TypeCard::Large, u"board-kicad"_s, tr("Link a KiCad file"), tr("Made by a fab house"), cards);
    auto *proto = m_proto = new TypeCard(TypeCard::Large, u"board-proto"_s, tr("Proto board"), tr("Plan and test on a breadboard or perfboard"), cards);
    auto *reference = m_reference = new TypeCard(TypeCard::Large, u"board-reference"_s, tr("Reference board"), tr("Type the size of a board you have"), cards);
    auto *controller = m_controller = new TypeCard(TypeCard::Large, u"board-controller"_s, tr("Game controller"), tr("Buttons, stick and Pi, already connected"), cards);
    draw->setObjectName(u"boardDraw"_s);
    kicad->setObjectName(u"boardKicad"_s);
    proto->setObjectName(u"boardProto"_s);
    reference->setObjectName(u"boardReference"_s);
    controller->setObjectName(u"boardController"_s);
    auto *grid = new QGridLayout(cards);
    setScaledMargins(*grid, 0);
    setScaledSpacing(*grid, 10);
    grid->addWidget(draw, 0, 0);
    grid->addWidget(kicad, 0, 1);
    grid->addWidget(proto, 1, 0);
    grid->addWidget(reference, 1, 1);
    grid->addWidget(controller, 2, 0);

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
    m_file = makeFileRow();
    m_file->hide();
    column->addWidget(m_file);
    const auto *scroll = scroll_dialog::fill(*this, content, buttons);

    const auto wanted = [this, content, scroll] { return scroll_dialog::wantedSize(*this, *content, *scroll, *m_continue, 0); };
    for (auto *card : {draw, kicad, proto, reference, controller})
        connect(card, &TypeCard::toggled, this, &AddBoardDialog::showChoice);
    m_grow = [this, wanted] { fitToScreen(*this, size().expandedTo(wanted())); };
    connect(kicad, &TypeCard::toggled, this, m_grow);
    connect(kicad, &TypeCard::doubleClicked, this, &AddBoardDialog::fileWanted);
    connect(proto, &TypeCard::toggled, this, m_grow); // the types need more room, and the fields of some more than the others
    connect(m_types, &ProtoTypes::changed, this, &AddBoardDialog::showChoice);
    connect(m_types, &ProtoTypes::changed, this, m_grow);
    for (auto *card : {draw, reference, controller})
        connect(card, &TypeCard::doubleClicked, this, &QDialog::accept);
    connect(m_continue, &QPushButton::clicked, this, [this] {
        if (m_kicad->isChecked())
            emit fileWanted();
        else
            accept();
    });
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    scroll_dialog::fit(*this, wanted);
}

void AddBoardDialog::showChoice() {
    const bool isProto = m_proto->isChecked();
    m_types->setVisible(isProto);
    const bool isLink = m_kicad->isChecked();
    m_file->setVisible(isLink);
    const bool isReady = isProto || !boardTemplate().isEmpty();
    m_continue->setText(isReady ? tr("Add board") : tr("Continue"));
    nameScreenPart(*m_continue, isProto ? "DLG-ELEC-01.E7"_L1 : "DLG-ELEC-01.E2"_L1, m_continue->text());
    m_continue->setEnabled(isProto ? !m_types->layout().isEmpty() : m_draw->isChecked() || isLink || isReferenceWanted() || isReady);
    const auto next = isProto ? tr("You place the parts next.")
                      : isReady ? tr("Its parts and traces are on it. You can change them all.")
                      : isLink ? tr("You pick the file next.")
                      : isReferenceWanted() ? tr("You type what you measured next.") : tr("You draw the outline next.");
    const auto missing = isProto ? tr("Pick the type and the size.") : tr("Pick how you want to make the board.");
    m_hint->setText(m_continue->isEnabled() ? next : missing);
}

QString AddBoardDialog::boardTemplate() const { return m_controller->isChecked() ? u"game-controller"_s : QString(); }

bool AddBoardDialog::isReferenceWanted() const { return m_reference->isChecked(); }

QJsonObject AddBoardDialog::protoBoard() const { return m_proto->isChecked() ? m_types->layout() : QJsonObject(); }

// Linking a file --------------------------------------------------------------------------------------------------------------------

// trace: DLG-ELEC-01.E3, S3, S4
QWidget *AddBoardDialog::makeFileRow() {
    auto *box = new QWidget;
    nameScreenPart(*box, "DLG-ELEC-01.E3"_L1, tr("KiCad file"));
    m_fileWords = new WrappedLabel;
    m_fileWords->setObjectName(u"linkWords"_s);
    m_fileReason = new WrappedLabel;
    m_fileReason->setObjectName(u"linkReason"_s);
    showsWordsFrom(*m_fileReason, WordsFrom::core);
    m_fileAdvice = new WrappedLabel;
    m_fileAdvice->setObjectName(u"linkAdvice"_s);
    m_browse = new QPushButton;
    m_browse->setObjectName(u"linkBrowse"_s);
    m_browse->setAutoDefault(false);
    connect(m_browse, &QPushButton::clicked, this, &AddBoardDialog::fileWanted);
    auto *texts = new QVBoxLayout;
    setScaledSpacing(*texts, 4);
    for (auto *text : {m_fileWords, m_fileReason, m_fileAdvice}) {
        auto policy = text->sizePolicy();
        policy.setHorizontalPolicy(QSizePolicy::Ignored); // it asks for the width it has, which would keep the dialog as wide as it once was
        text->setSizePolicy(policy);
        texts->addWidget(text);
    }
    auto *row = new QHBoxLayout(box);
    setScaledMargins(*row, 0);
    setScaledSpacing(*row, 10);
    row->addLayout(texts, 1);
    row->addWidget(m_browse, 0, Qt::AlignTop);
    tellFile(tr("Pick a .kicad_pcb, .step or .stp file"), {}, {});
    m_browse->setText(tr("Browse…"));
    return box;
}

void AddBoardDialog::tellFile(const QString &words, const QString &reason, const QString &advice) {
    m_fileWords->showText(words);
    m_fileReason->showText(reason);
    m_fileAdvice->showText(advice);
}

void AddBoardDialog::chooseKicad() { m_kicad->click(); }

void AddBoardDialog::showReading(const QString &file) {
    tellFile(tr("Reading %1…").arg(file), {}, {});
    for (auto *part : {m_cards, static_cast<QWidget *>(m_browse), static_cast<QWidget *>(m_continue)})
        part->setEnabled(false);
}

void AddBoardDialog::showRefusal(const QString &problem) {
    m_cards->setEnabled(true);
    m_browse->setEnabled(true);
    m_browse->setText(tr("Choose another file"));
    const auto reason = board_words::withoutCode(problem);
    if (problem.startsWith("kicad_version_not_supported"_L1))
        tellFile({}, reason, tr("In KiCad, choose File ▸ Export ▸ STEP and link that file."));
    else
        tellFile(tr("HackCAD couldn't read a board in this file."), reason, {});
    showChoice();
    m_grow();
    m_browse->setAccessibleDescription(reason);
    m_browse->setFocus();
}
