#include "cards.h"

#include "pictures.h"
#include "short_label.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QVBoxLayout>

namespace {

/** Draws the ground of a card, its border, which only a chosen card has in colour, and within it the dots of the focus. */
void drawCard(QWidget &card, bool chosen, bool framed) {
    QPainter painter(&card);
    painter.setRenderHint(QPainter::Antialiasing);
    const auto palette = card.palette();
    const bool pointed = card.isEnabled() && card.underMouse();
    const double line = chosen ? 3 : framed ? 1 : 0;
    painter.setPen(line == 0 ? QPen(Qt::NoPen) : QPen(chosen ? palette.highlight() : palette.mid(), line));
    painter.setBrush(palette.color(pointed ? QPalette::AlternateBase : QPalette::Base));
    painter.drawRoundedRect(QRectF(card.rect()).adjusted(line / 2, line / 2, -line / 2, -line / 2), 4, 4);
    if (card.hasFocus()) {
        painter.setPen(QPen(palette.text(), 2, Qt::DotLine));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(QRectF(card.rect()).adjusted(4.5, 4.5, -4.5, -4.5), 2, 2);
    }
}

/** Makes the text of a label grey. */
void makeQuiet(QLabel &label, bool small) {
    label.setForegroundRole(QPalette::PlaceholderText);
    if (!small)
        return;
    auto font = label.font();
    font.setPointSizeF(font.pointSizeF() - 1.5);
    label.setFont(font);
}

/** Makes the text of a label bold. */
void makeBold(QLabel &label, int larger) {
    auto font = label.font();
    font.setBold(true);
    font.setPointSizeF(font.pointSizeF() + larger);
    label.setFont(font);
}

} // namespace

QColor separatorColour(const QPalette &palette) {
    const auto text = palette.color(QPalette::Active, QPalette::WindowText), below = palette.color(QPalette::Active, QPalette::Window);
    const auto mixed = [](float letters, float paper) { return 0.25F * letters + 0.75F * paper; };
    return QColor::fromRgbF(mixed(text.redF(), below.redF()), mixed(text.greenF(), below.greenF()), mixed(text.blueF(), below.blueF()));
}

QLabel *quietLabel(const QString &text, bool small) {
    auto *label = new QLabel(text);
    label->setTextFormat(Qt::PlainText);
    makeQuiet(*label, small);
    return label;
}

QLabel *boldLabel(const QString &text, int larger) {
    auto *label = new QLabel(text);
    label->setTextFormat(Qt::PlainText);
    makeBold(*label, larger);
    return label;
}

QString pictureOfType(const QString &basedOn) {
    return basedOn == QLatin1String("woodworking")   ? QStringLiteral("type-wood")
           : basedOn == QLatin1String("electronics") ? QStringLiteral("type-elec")
           : basedOn == QLatin1String("machining")   ? QStringLiteral("type-metal")
                                                     : QStringLiteral("type-print");
}

TypeCard::TypeCard(Size size, const QString &picture, const QString &name, const QString &line, QWidget *parent)
    : QRadioButton(parent), m_line(line), m_selected(boldLabel(size == Large ? tr("✓ Selected") : QStringLiteral("✓"))) {
    const bool large = size == Large;
    setAccessibleName(name);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    setMaximumWidth(large ? 334 : 176);
    setAttribute(Qt::WA_Hover);
    auto *layout = new QVBoxLayout(this);
    const int around = large ? 10 : 8;
    layout->setContentsMargins(around, around, around, around);
    layout->setSpacing(4);
    layout->addWidget(new Picture(picture, large ? QSize(312, 122) : QSize(158, 62)));
    auto *head = new QHBoxLayout;
    layout->addLayout(head);
    setToolTip(line); // the mouse does not see what is on the card
    if (large) {
        head->addWidget(boldLabel(name, 1), 1);
        auto *text = new ShortLabel(ShortLabel::Takes); // rather shortened than keeping the window from getting narrow
        makeQuiet(*text, false);
        text->showText(line);
        layout->addWidget(text);
    } else {
        auto *title = new ShortLabel(ShortLabel::Takes); // a space may give its types long names
        makeBold(*title, 0);
        title->showText(name);
        head->addWidget(title, 1);
        setToolTip(tr("%1: %2").arg(name, line));
    }
    head->addWidget(m_selected);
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
    auto *title = new ShortLabel(ShortLabel::Takes), *place = new ShortLabel(ShortLabel::Takes, Qt::ElideMiddle);
    makeBold(*title, 0);
    title->showText(name);
    makeQuiet(*place, true);
    place->showText(folder);
    texts->addWidget(title);
    texts->addWidget(place);
    layout->addLayout(texts, 1);
    layout->addWidget(quietLabel(opened));
    row->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    row->setFixedHeight(layout->sizeHint().height());
    for (auto *child : row->findChildren<QWidget *>())
        child->setAttribute(Qt::WA_TransparentForMouseEvents);
    return row;
}
