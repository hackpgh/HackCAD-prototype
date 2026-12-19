#include "plane_buttons.h"

#include "interface_scale.h"
#include "screen_part.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QKeyEvent>

#include <utility>

namespace {

const char *const PLANE = "plane"; ///< The property that holds a button's plane.

} // namespace

PlaneButtons::PlaneButtons(QWidget *parent) : QWidget(parent) {
    nameScreenPart(*this, QLatin1StringView("SCR-SKETCH-01.E15"), tr("Sketch on a plane"));
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 2);
    const auto add = [&](const char *plane, const char *name, const QString &text, const QString &tip) {
        auto *button = new QPushButton(text);
        button->setObjectName(QLatin1StringView(name));
        button->setProperty(PLANE, QLatin1StringView(plane));
        button->setToolTip(tip);
        button->setFocusPolicy(Qt::TabFocus);
        button->setAutoDefault(false);
        button->installEventFilter(this);
        connect(button, &QPushButton::clicked, this, [this, button] { emit chosen(button->property(PLANE).toString()); });
        layout->addWidget(button);
        m_buttons << button;
    };
    add("top", "planeTop", tr("Top (XY)"), tr("Sketch on the Top plane (XY)"));
    add("front", "planeFront", tr("Front (XZ)"), tr("Sketch on the Front plane (XZ)"));
    add("right", "planeRight", tr("Right (YZ)"), tr("Sketch on the Right plane (YZ)"));
}

QPushButton *PlaneButtons::button(const QString &plane) const {
    for (auto *one : m_buttons)
        if (one->property(PLANE).toString() == plane)
            return one;
    return nullptr;
}

bool PlaneButtons::eventFilter(QObject *watched, QEvent *event) {
    auto *button = qobject_cast<QPushButton *>(watched);
    if (!button || !m_buttons.contains(button))
        return QWidget::eventFilter(watched, event);
    switch (event->type()) {
    case QEvent::Enter:
        m_hovered = button;
        light();
        break;
    case QEvent::Leave:
        if (m_hovered == button)
            m_hovered = nullptr;
        light();
        break;
    case QEvent::FocusIn:
    case QEvent::FocusOut:
    case QEvent::Hide:
        if (event->type() == QEvent::Hide && m_hovered == button)
            m_hovered = nullptr;
        light();
        break;
    case QEvent::ShortcutOverride: // Enter is the button's, not a shortcut's of the window
    case QEvent::KeyPress: {
        const auto key = static_cast<QKeyEvent *>(event)->key();
        if (key != Qt::Key_Return && key != Qt::Key_Enter)
            break;
        event->accept();
        if (event->type() == QEvent::KeyPress)
            button->click();
        return true;
    }
    default:
        break;
    }
    return QWidget::eventFilter(watched, event);
}

void PlaneButtons::light() {
    QString plane;
    if (m_hovered)
        plane = m_hovered->property(PLANE).toString();
    else
        for (const auto *one : std::as_const(m_buttons))
            if (one->hasFocus())
                plane = one->property(PLANE).toString();
    emit lit(plane);
}
