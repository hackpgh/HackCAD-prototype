#include "sketch_offer.h"

#include "interface_scale.h"
#include "screen_part.h"

#include <QEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QScreen>
#include <QVBoxLayout>

#include <algorithm>

namespace {

/** The clause that a way to start belongs to. */
QString clauseOf(const SketchOffer &offer) {
    if (offer.kind == QLatin1String("tangent"))
        return QStringLiteral("DLG-SKETCH-01.E3");
    if (offer.kind == QLatin1String("projected"))
        return QStringLiteral("DLG-SKETCH-01.E4");
    if (offer.kind == QLatin1String("face"))
        return QStringLiteral("DLG-SKETCH-01.E5");
    return QStringLiteral("offer-") + offer.attachment[QLatin1String("plane")].toString();
}

QString nameOf(const SketchOffer &offer) {
    if (offer.kind == QLatin1String("tangent"))
        return SketchOfferPopup::tr("Tangent plane here");
    if (offer.kind == QLatin1String("projected"))
        return SketchOfferPopup::tr("Projected sketch");
    if (offer.kind == QLatin1String("face"))
        return SketchOfferPopup::tr("Use this face anyway");
    const auto plane = offer.attachment[QLatin1String("plane")].toString();
    return plane == QLatin1String("top")     ? SketchOfferPopup::tr("Top plane")
           : plane == QLatin1String("front") ? SketchOfferPopup::tr("Front plane")
                                             : SketchOfferPopup::tr("Right plane");
}

} // namespace

SketchOfferPopup::SketchOfferPopup(const QString &fit, const QList<SketchOffer> &offers, QWidget *parent)
    : QFrame(parent, Qt::Popup), m_offers(offers) {
    nameScreenPart(*this, QLatin1StringView("DLG-SKETCH-01"), tr("Sketch on a plane through this"));
    setAttribute(Qt::WA_DeleteOnClose);
    setFrameShape(QFrame::StyledPanel);
    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 10);
    setScaledSpacing(*layout, 6);
    auto *reason = new QLabel(fit == QLatin1String("narrow")   ? tr("This face is too narrow to sketch on")
                              : fit == QLatin1String("curved") ? tr("This face is curved")
                                                               : tr("This face points away from you"));
    nameScreenPart(*reason, QLatin1StringView("DLG-SKETCH-01.E1"), reason->text());
    auto bold = reason->font();
    bold.setBold(true);
    reason->setFont(bold);
    layout->addWidget(reason);
    auto *planes = new QWidget; // together, as one clause describes them
    nameScreenPart(*planes, QLatin1StringView("DLG-SKETCH-01.E2"), tr("Planes through the point you clicked"));
    auto *planesLayout = new QVBoxLayout(planes);
    planesLayout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*planesLayout, 6);
    for (const auto &offer : m_offers) {
        auto *button = new QPushButton(nameOf(offer));
        button->setObjectName(clauseOf(offer));
        button->setAutoDefault(true); // Enter picks it
        button->installEventFilter(this);
        connect(button, &QPushButton::clicked, this, [this, offer] {
            m_picked = true;
            close();
            emit chosen(offer); // it is deleted only later
        });
        m_buttons << button;
        if (offer.kind == QLatin1String("plane")) {
            if (planesLayout->isEmpty())
                layout->addWidget(planes);
            planesLayout->addWidget(button);
        } else {
            layout->addWidget(button);
        }
    }
    setScaledMinimumWidth(*this, 270);
    makeRoomToHit(*this);
    fitWhenScaled(*this, [this] { return naturalSize(*this); });
}

void SketchOfferPopup::openAt(const QPoint &point) {
    adjustSize();
    const auto *screen = parentWidget()->screen();
    const auto room = screen->availableGeometry();
    QPoint at = point + QPoint(scaled(14), scaled(14));
    if (at.x() + width() > room.right()) // on the other side rather than over the point
        at.setX(point.x() - scaled(14) - width());
    at.setX(std::max(at.x(), room.left()));
    at.setY(std::max(room.top(), std::min(at.y(), room.bottom() - height())));
    move(at);
    show();
    if (!m_buttons.isEmpty())
        m_buttons.first()->setFocus(Qt::OtherFocusReason);
}

bool SketchOfferPopup::eventFilter(QObject *object, QEvent *event) {
    if (event->type() == QEvent::KeyPress) { // a Mac leaves buttons out when the arrow keys look for the next control
        const int key = static_cast<QKeyEvent *>(event)->key();
        const int by = key == Qt::Key_Down || key == Qt::Key_Right ? 1 : key == Qt::Key_Up || key == Qt::Key_Left ? -1 : 0;
        const auto i = m_buttons.indexOf(object);
        if (by != 0 && i >= 0) {
            m_buttons[(i + by + m_buttons.size()) % m_buttons.size()]->setFocus(Qt::TabFocusReason);
            return true;
        }
    }
    if (event->type() == QEvent::Enter || event->type() == QEvent::FocusIn) {
        const auto i = m_buttons.indexOf(object);
        if (i >= 0)
            emit previewed(m_offers[i]);
    }
    return QFrame::eventFilter(object, event);
}

void SketchOfferPopup::hideEvent(QHideEvent *event) {
    QFrame::hideEvent(event);
    if (!m_picked)
        emit cancelled();
}
