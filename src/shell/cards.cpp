#include "cards.h"

#include "pictures.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QVBoxLayout>

namespace {

/** Draws the ground and the border of a card, with more of it when it is chosen, pointed at or has the focus. */
void drawCard(QWidget &card, bool chosen, bool framed) {
    QPainter painter(&card);
    painter.setRenderHint(QPainter::Antialiasing);
    const auto palette = card.palette();
    const bool pointed = card.isEnabled() && card.underMouse();
    const double line = chosen ? 3 : card.hasFocus() ? 2 : framed ? 1 : 0;
    painter.setPen(line == 0 ? QPen(Qt::NoPen) : QPen(chosen || card.hasFocus() ? palette.highlight() : palette.mid(), line));
    painter.setBrush(palette.color(pointed ? QPalette::AlternateBase : QPalette::Base));
    painter.drawRoundedRect(QRectF(card.rect()).adjusted(line / 2, line / 2, -line / 2, -line / 2), 4, 4);
    if (chosen && card.hasFocus()) {
        painter.setPen(QPen(palette.text(), 1, Qt::DotLine)); // the border is the same with and without the focus
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(QRectF(card.rect()).adjusted(5.5, 5.5, -5.5, -5.5), 2, 2);
    }
}

} // namespace

QLabel *quietLabel(const QString &text, bool small) {
    auto *label = new QLabel(text);
    label->setTextFormat(Qt::PlainText);
    label->setForegroundRole(QPalette::PlaceholderText);
    if (small) {
        auto font = label->font();
        font.setPointSizeF(font.pointSizeF() - 1.5);
        label->setFont(font);
    }
    return label;
}

QLabel *boldLabel(const QString &text, int larger) {
    auto *label = new QLabel(text);
    label->setTextFormat(Qt::PlainText);
    auto font = label->font();
    font.setBold(true);
    font.setPointSizeF(font.pointSizeF() + larger);
    label->setFont(font);
    return label;
}

TypeCard::TypeCard(const QString &picture, const QString &name, const QString &line, QWidget *parent)
    : QRadioButton(parent), m_line(line), m_selected(boldLabel(tr("✓ Selected"))) {
    setAccessibleName(name);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    setMaximumWidth(334);
    setAttribute(Qt::WA_Hover);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(4);
    layout->addWidget(new Picture(picture, {312, 122}));
    auto *head = new QHBoxLayout;
    head->addWidget(boldLabel(name, 1), 1);
    head->addWidget(m_selected);
    layout->addLayout(head);
    auto *text = quietLabel(line);
    text->setMinimumWidth(1); // rather cut than keeping the window from getting narrow
    text->setToolTip(line);
    layout->addWidget(text);
    for (auto *child : findChildren<QWidget *>())
        child->setAttribute(Qt::WA_TransparentForMouseEvents);
    connect(this, &QRadioButton::toggled, this, &TypeCard::showChoice);
    showChoice();
}

/** Says in letters and to screen readers whether the card is chosen. */
void TypeCard::showChoice() {
    m_selected->setVisible(isChecked());
    setAccessibleDescription(tr("%1, %2").arg(m_line, isChecked() ? tr("selected") : tr("not selected")));
}

QSize TypeCard::sizeHint() const { return layout()->sizeHint(); }
QSize TypeCard::minimumSizeHint() const { return layout()->minimumSize(); }

void TypeCard::paintEvent(QPaintEvent *) { drawCard(*this, isChecked(), true); }

void TypeCard::mouseReleaseEvent(QMouseEvent *event) {
    const bool clicked = isDown() && event->button() == Qt::LeftButton && hitButton(event->position().toPoint());
    QRadioButton::mouseReleaseEvent(event);
    if (clicked)
        emit picked();
}

void TypeCard::mouseDoubleClickEvent(QMouseEvent *event) {
    if (event->button() != Qt::LeftButton)
        return;
    event->accept();
    setChecked(true);
    emit doubleClicked();
}

CardButton::CardButton(const QString &name, const QString &description, bool framed, QWidget *parent)
    : QPushButton(parent), m_framed(framed) {
    setAccessibleName(name);
    setAccessibleDescription(description);
    setAutoDefault(true); // so that Enter presses it
    setAttribute(Qt::WA_Hover);
}

QSize CardButton::sizeHint() const { return layout() ? layout()->sizeHint() : QPushButton::sizeHint(); }
QSize CardButton::minimumSizeHint() const { return layout() ? layout()->minimumSize() : QPushButton::minimumSizeHint(); }

void CardButton::paintEvent(QPaintEvent *) { drawCard(*this, false, m_framed); }

CardButton *pictureCard(const QString &picture, const QString &name) {
    auto *card = new CardButton(name, {}, true);
    card->setFixedWidth(120);
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(6, 6, 6, 6);
    layout->setSpacing(3);
    layout->addWidget(new Picture(picture, {106, 66}));
    layout->addWidget(boldLabel(name));
    card->setFixedHeight(layout->sizeHint().height());
    for (auto *child : card->findChildren<QWidget *>())
        child->setAttribute(Qt::WA_TransparentForMouseEvents);
    return card;
}

CardButton *recentRow(const QString &picture, const QString &name, const QString &folder, const QString &opened) {
    auto *row = new CardButton(name, CardButton::tr("%1, %2").arg(folder, opened), false);
    auto *layout = new QHBoxLayout(row);
    layout->setContentsMargins(6, 6, 6, 6);
    layout->setSpacing(10);
    auto *thumbnail = new Picture(picture, {56, 36});
    thumbnail->setFixedSize(56, 36);
    layout->addWidget(thumbnail);
    auto *texts = new QVBoxLayout;
    texts->setSpacing(1);
    for (auto *label : {boldLabel(name), quietLabel(folder, true)}) {
        label->setMinimumWidth(1);
        texts->addWidget(label);
    }
    layout->addLayout(texts, 1);
    layout->addWidget(quietLabel(opened));
    row->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    row->setFixedHeight(layout->sizeHint().height());
    for (auto *child : row->findChildren<QWidget *>())
        child->setAttribute(Qt::WA_TransparentForMouseEvents);
    return row;
}
