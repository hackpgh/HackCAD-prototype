#include "position_clash.h"

#include "assembly_scene.h"
#include "assembly_work.h"
#include "interface_scale.h"
#include "place_beside.h"
#include "screen_part.h"
#include "viewport.h"

#include <QEvent>

using namespace Qt::StringLiterals;

PositionClash::PositionClash(const AssemblyWork &work, Viewport &view, QObject *parent) : QObject(parent), m_work(work), m_view(view) {
    view.installEventFilter(this);
    connect(&view, &Viewport::drawn, this, &PositionClash::place, view.drawsIntoWindow() ? Qt::AutoConnection : Qt::QueuedConnection);
    whenScaled(*this, [this] {
        m_place = {};
        place();
    });
}

PositionClash::~PositionClash() { drop(); }

void PositionClash::ask(const ClashQuestion &question, const QStringList &about) {
    drop();
    m_about = about;
    m_place = {};
    m_card = new ClashCard(m_view, m_view.drawsIntoWindow());
    nameScreenPart(*m_card, "SCR-ASM-04.E5"_L1, tr("These rules disagree"));
    // the card goes with the answer
    connect(m_card, &ClashCard::wayKept, this, [this](int way) {
        drop();
        emit wayKept(way);
    });
    connect(m_card, &ClashCard::oldKept, this, [this] {
        drop();
        emit oldKept();
    });
    connect(m_card, &ClashCard::measureWanted, this, [this] {
        drop();
        emit measureWanted();
    });
    m_card->ask(question);
    place();
    m_card->show();
    m_card->raise();
    m_card->enter();
}

void PositionClash::drop() {
    if (!m_card)
        return;
    auto *card = m_card.data();
    m_card.clear();
    if (card->isEntered())
        m_view.setFocus();
    card->hide();
    card->setObjectName({});
    card->deleteLater(); // it may be the sender
}

/** Beside the parts, as they are seen now. */
void PositionClash::place() {
    if (!m_card)
        return;
    QRect room({}, m_view.size());
    const auto over = lyingOver(m_view, 1, m_card);
    for (const auto &one : over) // the panel lies over the view in a narrow window
        if (one.right() >= room.right() && one.height() >= room.height() * 9 / 10 && one.left() >= scaled(200))
            room.setRight(one.left() - 1);
    QRect about;
    if (const auto box = assembly_scene::boundsOf(m_work.scene(), m_about))
        for (int corner = 0; corner < 8; ++corner) {
            const render::Vec3 at{corner & 1 ? box->high.x : box->low.x, corner & 2 ? box->high.y : box->low.y, corner & 4 ? box->high.z : box->low.z};
            const auto seen = m_view.camera().project(at, {double(m_view.width()), double(m_view.height())});
            about |= QRect(int(seen.at.x), int(seen.at.y), 1, 1);
        }
    about &= room;
    if (about.isEmpty()) // out of sight
        about = {room.center(), QSize(1, 1)};
    m_place = placeBeside(about, m_card->sizeIn(room.size()), room.size(), over, {about}, m_place);
    if (m_place != m_card->geometry())
        m_card->setGeometry(m_place);
}

bool PositionClash::eventFilter(QObject *watched, QEvent *event) {
    if (event->type() == QEvent::Resize && m_card) {
        m_place = {};
        place();
        QMetaObject::invokeMethod(this, &PositionClash::place, Qt::QueuedConnection); // again, as the buttons over the view move after it did
    }
    return QObject::eventFilter(watched, event);
}
