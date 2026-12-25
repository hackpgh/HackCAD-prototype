#include "overlay_card.h"

#include "cards.h"
#include "interface_scale.h"
#include "screen_part.h"
#include "sketch_geometry.h"
#include "theme.h"
#include "translations.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QEvent>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonObject>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QPixmap>
#include <QPolygonF>
#include <QRect>
#include <QRectF>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>
#include <vector>

namespace {

constexpr int PICTURE_WIDTH = 140, PICTURE_HEIGHT = 78; ///< At 100 %, as the mockup has them.
constexpr int CHOICE_WIDTH = 188;
constexpr double MARGIN = 10;

/** The shapes as the choice would leave them in the sketch, as large as the picture allows. */
QPixmap pictureOf(const QJsonArray &entities, OverlayUse use, const QPalette &palette, double ratio) {
    const QSize size = scaled(QSize(PICTURE_WIDTH, PICTURE_HEIGHT));
    const auto colours = viewColours(palette);
    QPixmap picture(size * ratio);
    picture.setDevicePixelRatio(ratio);
    picture.fill(colours.background);
    std::vector<std::pair<QPolygonF, bool>> lines;
    QRectF box;
    for (const auto &value : entities) {
        const auto entity = value.toObject();
        QPolygonF line;
        for (const auto &point : outlineOf(entity))
            line << QPointF(point.x, -point.y); // up is up
        if (line.size() < 2)
            continue;
        box = box.isNull() ? line.boundingRect() : box.united(line.boundingRect());
        lines.emplace_back(line, entity[QLatin1String("construction")].toBool());
    }
    if (lines.empty())
        return picture;
    const double margin = scaled(MARGIN);
    const double scale = std::min((size.width() - 2 * margin) / std::max(box.width(), 1e-6), (size.height() - 2 * margin) / std::max(box.height(), 1e-6));
    QPainter painter(&picture);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.translate(size.width() / 2.0, size.height() / 2.0);
    painter.scale(scale, scale);
    painter.translate(-box.center());
    for (const auto &[line, isConstruction] : lines) {
        const bool isReference = use == OverlayUse::reference;
        QPen pen(isReference ? colours.overlay : colours.sketchFree, scaled(isConstruction && !isReference ? 1.0 : 2.0));
        pen.setCosmetic(true);
        if (isReference || isConstruction)
            pen.setDashPattern({4, 3});
        painter.setPen(pen);
        painter.drawPolyline(line);
    }
    return picture;
}

} // namespace

OverlayCard::OverlayCard(QWidget &view, bool needsWindow)
    : FloatingCard(view, needsWindow, Edge::Line), m_question(new QLabel(tr("How do you want to use this sketch?"))),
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
        close();
        emit chosen(use);
    });
    return {button, picture, below};
}

QAbstractButton *OverlayCard::button(OverlayUse use) const { return use == OverlayUse::add ? m_add.button : m_reference.button; }

void OverlayCard::open(const QJsonObject &sketch, const QPoint &at) {
    m_at = at;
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
    show();
    fit();
    raise();
    m_question->setFocus(Qt::OtherFocusReason);
    QAccessibleAnnouncementEvent event(this, m_question->text());
    QAccessible::updateAccessibility(&event);
}

void OverlayCard::drawPictures() {
    m_add.picture->setPixmap(pictureOf(m_added, OverlayUse::add, palette(), devicePixelRatioF()));
    m_reference.picture->setPixmap(pictureOf(m_shown, OverlayUse::reference, palette(), devicePixelRatioF()));
}

void OverlayCard::close() { hide(); }

void OverlayCard::keepClearOf(QWidget &other) {
    m_clearOf = &other;
    other.installEventFilter(this); // the corner grows with the scale, a moment after the card
}

void OverlayCard::fit() {
    adjustSize();
    const auto *view = parentWidget();
    const int edge = scaled(8);
    const int right = std::max(edge, view->width() - width() - edge), bottom = std::max(edge, view->height() - height() - edge);
    QPoint place(std::clamp(m_at.x(), edge, right), std::clamp(m_at.y(), edge, bottom));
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
    QList<QAbstractButton *> all{m_add.button};
    if (m_reference.button->isEnabled())
        all << m_reference.button;
    return all;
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
