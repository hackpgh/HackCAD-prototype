#include "overlay_card.h"

#include "cards.h"
#include "interface_scale.h"
#include "screen_part.h"
#include "shape_picture.h"
#include "theme.h"
#include "translations.h"

#include <QAbstractButton>
#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QEvent>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonObject>
#include <QKeyEvent>
#include <QLabel>
#include <QList>
#include <QPixmap>
#include <QRect>
#include <QSize>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>

namespace {

constexpr int PICTURE_WIDTH = 140, PICTURE_HEIGHT = 78; ///< At 100 %, as the mockup has them.
constexpr int CHOICE_WIDTH = 188;
constexpr double MARGIN = 10;

/** The shapes as the choice would leave them in the sketch. */
QPixmap pictureOf(const QJsonArray &entities, OverlayUse use, const QWidget &on) {
    return shapePicture(entities, use == OverlayUse::reference, scaled(QSize(PICTURE_WIDTH, PICTURE_HEIGHT)), scaled(MARGIN), on.palette(),
                        on.devicePixelRatioF());
}

} // namespace

OverlayCard::OverlayCard(Project &project, QWidget &view, bool needsWindow)
    : FloatingCard(view, needsWindow, Edge::Line), m_question(new QLabel(tr("How do you want to use this sketch?"))), m_seen(new SeenFrom(project)),
      m_add(choice(tr("Add to this sketch"), tr("Copy the lines here to edit"), OverlayUse::add)),
      m_reference(choice(tr("Show as reference"), tr("Line up with it, never part of this sketch"), OverlayUse::reference)) {
    setObjectName(QStringLiteral("DLG-SKETCH-05"));
    setAccessibleName(m_question->text());
    nameScreenPart(*m_add.button, QLatin1StringView("DLG-SKETCH-05.E1"), m_add.button->accessibleName());
    nameScreenPart(*m_reference.button, QLatin1StringView("DLG-SKETCH-05.E2"), m_reference.button->accessibleName());
    m_question->setObjectName(QStringLiteral("overlayQuestion"));
    makeBold(*m_question, 0);
    m_question->setWordWrap(true);
    m_question->setFocusPolicy(Qt::StrongFocus); // so that no choice has it before one is made (R-SKT-040 C2)
    m_question->installEventFilter(this);
    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 10, 8, 10, 10);
    setScaledSpacing(*layout, 8);
    layout->addWidget(m_question);
    nameScreenPart(*m_seen, QLatin1StringView("DLG-SKETCH-05.E3"), tr("Library part, seen from"));
    layout->addWidget(m_seen);
    connect(m_seen, &SeenFrom::changed, this, [this] {
        if (m_isPart)
            showShape();
    });
    connect(m_seen, &SeenFrom::chosen, this, &OverlayCard::sideChosen);
    auto *row = new QHBoxLayout;
    setScaledSpacing(*row, 8);
    row->addWidget(m_add.button);
    row->addWidget(m_reference.button);
    layout->addLayout(row);
    view.installEventFilter(this);
    whenScaled(*this, [this] {
        drawPictures();
        fit();
    });
    hide();
}

OverlayCard::Choice OverlayCard::choice(const QString &name, const QString &line, OverlayUse use) {
    auto *button = new CardButton(name, line, true);
    auto *picture = new QLabel;
    picture->setAlignment(Qt::AlignCenter);
    auto *title = new QLabel(name);
    makeBold(*title, 0);
    auto *below = new QLabel(line);
    makeQuiet(*below, true);
    auto *layout = new QVBoxLayout(button);
    setScaledMargins(*layout, 8, 8, 8, 8);
    setScaledSpacing(*layout, 4);
    for (auto *label : {picture, title, below}) {
        label->setAttribute(Qt::WA_TransparentForMouseEvents);
        label->setWordWrap(label != picture);
        layout->addWidget(label);
    }
    layout->addStretch(1);
    whenScaled(*button, [button] { button->setFixedWidth(scaled(CHOICE_WIDTH)); });
    button->setAutoDefault(false);
    button->installEventFilter(this);
    connect(button, &QPushButton::clicked, this, [this, use] {
        hide(); // the shape of a part is still asked for
        emit chosen(use);
    });
    return {button, picture, below};
}

QAbstractButton *OverlayCard::button(OverlayUse use) const { return use == OverlayUse::add ? m_add.button : m_reference.button; }

void OverlayCard::open(const QJsonObject &sketch, const QPoint &at) {
    m_isPart = false;
    m_seen->forget();
    m_seen->hide();
    m_add.button->setEnabled(true);
    const auto refused = sketch[QLatin1String("refused")].toString();
    m_added = sketch[QLatin1String("add")].toArray();
    m_shown = refused.isEmpty() ? sketch[QLatin1String("reference")].toArray() : m_added;
    drawPictures();
    const auto line = refused.isEmpty() ? tr("Line up with it, never part of this sketch") : refused;
    m_reference.line->setTextFormat(Qt::PlainText); // a reason has the sketch's name in it
    m_reference.line->setText(line);
    if (!refused.isEmpty())
        showsWordsFrom(*m_reference.line, WordsFrom::core);
    m_reference.button->setAccessibleDescription(line);
    m_reference.button->setEnabled(refused.isEmpty());
    ask(tr("How do you want to use this sketch?"), at);
}

void OverlayCard::openPart(const QString &sketch, const QJsonObject &part, const QString &name, const ShapeChoice &choice, const QPoint &at) {
    m_isPart = true;
    const auto line = tr("Line up with it, never part of this sketch");
    m_reference.line->setText(line);
    m_reference.button->setAccessibleDescription(line);
    m_seen->show();
    m_seen->ask(sketch, part, choice.side, choice.inner);
    ask(tr("How do you want to use the shape of %1?").arg(name), at);
}

/** Both choices show the shape that is chosen now, and wait while there is none. */
void OverlayCard::showShape() {
    const auto shape = m_seen->shape();
    if (shape || m_seen->sides().isEmpty()) // while the same part is read again, the pictures stay
        m_added = m_shown = shape ? shape->entities : QJsonArray();
    drawPictures();
    for (const auto use : {OverlayUse::add, OverlayUse::reference}) {
        button(use)->setEnabled(shape.has_value());
        if (shape && isVisible() && button(use)->underMouse())
            emit hovered(use); // the pointer waited there
    }
    if (!shape)
        emit left();
    if (isVisible())
        fit(); // a line about the shape came or went
}

void OverlayCard::ask(const QString &question, const QPoint &at) {
    m_at = at;
    m_question->setText(question);
    setAccessibleName(question);
    show();
    fit();
    raise();
    m_question->setFocus(Qt::OtherFocusReason);
    QAccessibleAnnouncementEvent event(this, m_question->text());
    QAccessible::updateAccessibility(&event);
}

void OverlayCard::drawPictures() {
    m_add.picture->setPixmap(pictureOf(m_added, OverlayUse::add, *this));
    m_reference.picture->setPixmap(pictureOf(m_shown, OverlayUse::reference, *this));
}

void OverlayCard::close() {
    hide();
    m_isPart = false;
    m_seen->forget();
}

void OverlayCard::keepClearOf(QWidget &other) {
    m_clearOf = &other;
    other.installEventFilter(this); // the corner grows with the scale, a moment after the card
}

void OverlayCard::fit() {
    const auto *view = parentWidget();
    const int edge = scaled(8);
    for (const bool withPictures : {true, false}) { // in a low view the names count more; hovering shows the shape in place
        m_add.picture->setVisible(withPictures);
        m_reference.picture->setVisible(withPictures);
        for (auto *one : {m_add.button, m_reference.button})
            one->layout()->activate();
        layout()->activate();
        adjustSize();
        if (height() <= view->height() - 2 * edge)
            break;
    }
    const int right = std::max(edge, view->width() - width() - edge), bottom = std::max(edge, view->height() - height() - edge);
    const int top = std::clamp(view->height() - height(), 0, edge); // closer to the edge of the view where it hardly fits
    QPoint place(std::clamp(m_at.x(), edge, right), bottom > edge ? std::clamp(m_at.y(), edge, bottom) : top);
    if (m_clearOf && m_clearOf->isVisible()) {
        const auto busy = m_clearOf->geometry().adjusted(-edge, -edge, edge, edge);
        if (QRect(place, size()).intersects(busy)) {
            if (busy.bottom() + 1 <= bottom)
                place.setY(busy.bottom() + 1);
            else if (busy.left() - width() >= edge)
                place.setX(busy.left() - width());
        }
    }
    move(place);
}

QList<QAbstractButton *> OverlayCard::buttons() const {
    auto all = m_isPart ? m_seen->buttons() : QList<QAbstractButton *>();
    for (auto *one : {m_add.button, m_reference.button})
        if (one->isEnabled())
            all << one;
    return all;
}

/** The arrows go between the two choices alone; the sides have arrows of their own. */
bool OverlayCard::arrowKey(int key) {
    QList<QAbstractButton *> choices;
    for (auto *one : {m_add.button, m_reference.button})
        if (one->isEnabled())
            choices << one;
    if (choices.isEmpty())
        return true;
    const auto now = choices.indexOf(qobject_cast<QAbstractButton *>(focusWidget()));
    const int by = key == Qt::Key_Down || key == Qt::Key_Right ? 1 : -1;
    choices[now < 0 ? 0 : (now + by + choices.size()) % choices.size()]->setFocus(Qt::TabFocusReason);
    return true;
}

QColor OverlayCard::lineColour() const { return viewColours(palette()).accent; }

bool OverlayCard::eventFilter(QObject *watched, QEvent *event) {
    const auto type = event->type();
    if (watched == parentWidget() || watched == m_clearOf) { // only watched; its keys are its own
        if ((type == QEvent::Resize || type == QEvent::Move) && isVisible())
            fit();
        return false;
    }
    for (const auto use : {OverlayUse::add, OverlayUse::reference}) {
        const auto *one = button(use);
        if (watched != one || !one->isEnabled())
            continue;
        if (type == QEvent::Enter || type == QEvent::FocusIn)
            emit hovered(use);
        else if (type == QEvent::Leave || type == QEvent::FocusOut)
            emit left();
    }
    return FloatingCard::eventFilter(watched, event);
}

void OverlayCard::keyPressEvent(QKeyEvent *event) {
    if (event->key() != Qt::Key_Escape)
        return FloatingCard::keyPressEvent(event);
    close();
    emit closed();
}

void OverlayCard::changeEvent(QEvent *event) {
    FloatingCard::changeEvent(event);
    if (event->type() == QEvent::PaletteChange)
        drawPictures();
}
