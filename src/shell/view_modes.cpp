#include "view_modes.h"

#include "view_pictures.h"

#include <QAbstractButton>
#include <QPainter>
#include <QPixmap>

#include <utility>

ViewModes::ViewModes(QAbstractButton &pan, QAbstractButton &orbit, QObject *parent) : QObject(parent), m_pan(&pan), m_orbit(&orbit) {
    for (const auto &[button, mode] : {std::pair(m_pan, ViewMode::Pan), std::pair(m_orbit, ViewMode::Orbit)}) {
        button->setCheckable(true);
        connect(button, &QAbstractButton::clicked, this, [this, mode = mode](bool on) { set(on ? mode : ViewMode::Select); });
    }
}

void ViewModes::set(ViewMode mode) {
    const bool isNew = std::exchange(m_mode, mode) != mode;
    m_pan->setChecked(mode == ViewMode::Pan);
    m_orbit->setChecked(mode == ViewMode::Orbit);
    if (isNew)
        emit changed();
}

QCursor ViewModes::orbitCursor() {
    static const QPixmap arrows = [] {
        QPixmap picture(48, 48); // for a screen with twice the pixels
        picture.setDevicePixelRatio(2);
        picture.fill(Qt::transparent);
        QPainter painter(&picture);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.translate(2, 2);
        drawTurning(painter, Qt::white, 4.2); // seen on a dark model too
        drawTurning(painter, Qt::black, 1.8);
        return picture;
    }();
    return QCursor(arrows, 12, 12);
}
