#include "cards.h"

#include "interface_scale.h"
#include "pictures.h"
#include "short_label.h"
#include "theme.h"

#include <QApplication>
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
    const double line = scaled(chosen ? 3.0 : framed ? 1.0 : 0.0);
    painter.setPen(line == 0 ? QPen(Qt::NoPen) : QPen(chosen ? palette.highlight() : palette.mid(), line));
    painter.setBrush(palette.color(pointed ? QPalette::AlternateBase : QPalette::Base));
    painter.drawRoundedRect(QRectF(card.rect()).adjusted(line / 2, line / 2, -line / 2, -line / 2), scaled(4.0), scaled(4.0));
    if (card.hasFocus()) {
        painter.setPen(QPen(palette.text(), scaled(2.0), Qt::DotLine));
        painter.setBrush(Qt::NoBrush);
        const double in = scaled(4.5);
        painter.drawRoundedRect(QRectF(card.rect()).adjusted(in, in, -in, -in), scaled(2.0), scaled(2.0));
    }
}

} // namespace

/** Makes the text of a label grey. */
void makeQuiet(QLabel &label, bool smaller) {
    label.setForegroundRole(QPalette::PlaceholderText);
    if (smaller)
        whenScaled(label, [&label] { label.setFont(smallFont(QApplication::font(&label))); });
}

/** Makes the text of a label bold. */
void makeBold(QLabel &label, int larger) {
    whenScaled(label, [&label, larger] {
        auto font = QApplication::font(&label);
        font.setBold(true);
        font.setPointSizeF(font.pointSizeF() + scaled(double(larger)));
        label.setFont(font);
    });
}

QColor separatorColour(const QPalette &palette) {
    const auto text = palette.color(QPalette::Active, QPalette::WindowText), below = palette.color(QPalette::Active, QPalette::Window);
    const auto mixed = [](float letters, float paper) { return 0.25F * letters + 0.75F * paper; };
    return QColor::fromRgbF(mixed(text.redF(), below.redF()), mixed(text.greenF(), below.greenF()), mixed(text.blueF(), below.blueF()));
}

void colourWords(QLabel &label, const QColor &colour) {
    auto colours = label.palette();
    colours.setColor(QPalette::WindowText, colour);
    label.setPalette(colours);
}

QLabel *quietLabel(const QString &text, bool smaller) {
    auto *label = new QLabel(text);
    label->setTextFormat(Qt::PlainText);
    makeQuiet(*label, smaller);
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
    setScaledMaximumWidth(*this, large ? 334 : 176);
    setAttribute(Qt::WA_Hover);
    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, large ? 10 : 8);
    setScaledSpacing(*layout, 4);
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

CardButton *pictureCard(const QString &picture, const QString &name, const QStringList &lines) {
    auto *card = new CardButton(name, {}, true);
    setScaledFixedWidth(*card, 120);
    auto *layout = new QVBoxLayout(card);
    setScaledMargins(*layout, 6);
    setScaledSpacing(*layout, 3);
    layout->addWidget(new Picture(picture, {106, 66}));
    auto *title = new ShortLabel(ShortLabel::Takes);
    makeBold(*title, 0);
    title->showText(name);
    layout->addWidget(title);
    for (int number = 1; const auto &words : lines) {
        auto *line = new ShortLabel(ShortLabel::Takes); // a card is no wider for a long line
        line->setObjectName(QStringLiteral("cardLine%1").arg(number++));
        makeQuiet(*line, true);
        line->showText(words);
        layout->addWidget(line);
    }
    whenScaled(*card, [card, layout] { card->setFixedHeight(layout->sizeHint().height()); });
    for (auto *child : card->findChildren<QWidget *>())
        child->setAttribute(Qt::WA_TransparentForMouseEvents);
    return card;
}

CardButton *recentRow(const QString &picture, const QString &name, const QString &folder, const QString &opened) {
    auto *row = new CardButton(name, CardButton::tr("%1, %2").arg(folder, opened), false);
    auto *layout = new QHBoxLayout(row);
    setScaledMargins(*layout, 6);
    setScaledSpacing(*layout, 10);
    auto *thumbnail = new Picture(picture, {56, 36});
    setScaledFixedSize(*thumbnail, {56, 36});
    layout->addWidget(thumbnail);
    auto *texts = new QVBoxLayout;
    setScaledSpacing(*texts, 1);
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
    whenScaled(*row, [row, layout] { row->setFixedHeight(layout->sizeHint().height()); });
    for (auto *child : row->findChildren<QWidget *>())
        child->setAttribute(Qt::WA_TransparentForMouseEvents);
    return row;
}
