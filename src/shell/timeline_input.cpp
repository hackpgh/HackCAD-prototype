/**
 * @file
 * What the pointer and the keys do on the steps and the rollback bar of the timeline (timeline.h): dragging with its insertion mark,
 * clicks, hovering, the menu, and the keys of a step.
 */
#include "timeline.h"

#include "interface_scale.h"
#include "theme.h"
#include "timeline_step.h"

#include <QApplication>
#include <QEvent>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QKeyEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QTimer>

#include <memory>
#include <utility>

using namespace Qt::StringLiterals;

/** Where a dragged step or the bar would land, under the pointer: the insertion mark, red where the core refuses (I5). */
void Timeline::land(const QPoint &global) {
    const auto x = m_steps->mapFromGlobal(global).x();
    int landing = 0;
    for (const auto &id : m_order)
        if (const auto *button = m_buttons.value(id); button && button->geometry().center().x() < x)
            ++landing;
    const auto from = m_order.indexOf(m_dragged);
    const auto *part = shownPart();
    if (!part)
        return;
    m_refused = false;
    if (m_dragged == u"bar") {
        m_landingHint = landing == part->marker ? tr("The bar stays after %1").arg(landing ? part->steps[landing - 1].name : tr("the start"))
                                                : tr("Release to build up to %1").arg(landing ? part->steps[landing - 1].name : tr("the start"));
    } else if (landing == from || landing == from + 1) {
        m_landingHint = tr("%1 stays where it is").arg(part->steps[from].name);
    } else {
        QJsonArray ids;
        for (const auto &id : chosenWith(m_dragged))
            ids << id;
        QJsonObject args{{u"features"_s, ids}};
        if (landing < m_order.size())
            args.insert(u"before"_s, m_order[landing]);
        QString why;
        const auto answer = m_project.query(QStringLiteral("history_move"), QJsonDocument(args).toJson(QJsonDocument::Compact), &why);
        const auto said = answer ? QJsonDocument::fromJson(*answer).object() : QJsonObject{};
        m_refused = !said.value(u"allowed").toBool();
        m_landingHint = m_refused ? tr("It cannot go here: %1").arg(answer ? said.value(u"reason").toString() : why)
                                  : tr("Release to move %1 here").arg(part->steps[from].name);
    }
    m_landing = landing;
    // The mark: 3 px between the two buttons, in the colour of the selection, red where it is refused.
    const auto *after = landing < m_order.size() ? m_buttons.value(m_order[landing]) : nullptr;
    const auto *before = landing > 0 ? m_buttons.value(m_order[landing - 1]) : nullptr;
    const auto left = after ? after->geometry().left() - m_row->spacing() / 2 : before ? before->geometry().right() + m_row->spacing() / 2 : 0;
    auto colours = m_insert->palette();
    colours.setColor(QPalette::Window, m_refused ? wrongColour(palette()) : palette().color(QPalette::Highlight));
    m_insert->setPalette(colours);
    m_insert->setProperty("refused", m_refused);
    m_insert->setGeometry(left - scaled(1), scaled(2), scaled(3), m_steps->height() - scaled(4));
    m_insert->show();
    m_insert->raise();
    emit hintChanged();
}

/** Lets go of what was dragged: the bar rolls back, a step moves where the core allows it, and nothing happens elsewhere. */
void Timeline::drop() {
    const auto landing = m_landing;
    const auto dragged = m_dragged;
    const bool refused = m_refused;
    stopDragging();
    const auto *part = shownPart();
    if (!part || landing < 0)
        return;
    if (dragged == u"bar") {
        const auto after = landing > 0 ? m_order[landing - 1] : QString(); // the step that the bar now stands after
        const auto at = landing == 0 ? u"start"_s : landing == m_order.size() ? u"end"_s : after;
        if (landing != part->marker && run(QStringLiteral("roll_back"), {{u"part"_s, m_part}, {u"at"_s, at}}) && landing > 0)
            emit stepsChosen(m_part, {after}, true);
        return;
    }
    const auto from = m_order.indexOf(dragged);
    if (refused || from < 0 || landing == from || landing == from + 1)
        return;
    QJsonArray ids;
    for (const auto &id : chosenWith(dragged))
        ids << id;
    QJsonObject args{{u"features"_s, ids}};
    if (landing < m_order.size())
        args.insert(u"before"_s, m_order[landing]);
    run(QStringLiteral("move_steps"), args);
}

void Timeline::stopDragging() {
    const bool was = isDragging();
    m_dragged.clear();
    m_landing = -1;
    m_refused = false;
    m_insert->hide();
    if (was)
        emit hintChanged();
}

/** The keys of a step (A1): Left and Right go to the next step and choose it, Ctrl/Cmd with them moves it, Enter opens it, Space switches it off or on. */
bool Timeline::key(TimelineStep &button, const QKeyEvent &event) {
    const auto id = button.objectName().mid(int(qstrlen("step-")));
    const auto at = m_order.indexOf(id);
    const bool isMove = event.modifiers().testFlag(Qt::ControlModifier);
    switch (event.key()) {
    case Qt::Key_Return:
    case Qt::Key_Enter: edit(id); return true;
    case Qt::Key_Space: suppress(id); return true;
    case Qt::Key_Left:
    case Qt::Key_Right: {
        const auto to = at + (event.key() == Qt::Key_Left ? -1 : 1);
        if (to < 0 || to >= m_order.size())
            return true;
        if (isMove) {
            QJsonObject args{{u"features"_s, QJsonArray{id}}};
            const auto before = event.key() == Qt::Key_Left ? to : to + 1;
            if (before < m_order.size())
                args.insert(u"before"_s, m_order[before]);
            run(QStringLiteral("move_steps"), args);
            if (auto *again = m_buttons.value(id))
                again->setFocus();
        } else {
            const QString chosen = m_order[to];
            choose(chosen); // which rolls back and brings it into view (R-VIEW-017 C1); the buttons may be new then
            if (auto *again = m_buttons.value(chosen)) {
                again->show(); // the layout would show a new one only later, and a hidden button takes no focus
                again->setFocus();
            }
        }
        return true;
    }
    default: return false;
    }
}

bool Timeline::eventFilter(QObject *object, QEvent *event) {
    if (m_window.watches(object)) {
        if (event->type() == QEvent::Resize)
            fitRoom();
        return false;
    }
    auto *button = dynamic_cast<TimelineStep *>(object);
    if (!button && object != m_bar)
        return QWidget::eventFilter(object, event);
    const auto id = button ? button->objectName().mid(int(qstrlen("step-"))) : u"bar"_s;
    switch (event->type()) {
    case QEvent::MouseButtonPress:
        if (static_cast<QMouseEvent *>(event)->button() == Qt::LeftButton) {
            m_dragged = id;
            m_landing = -1;
            m_pressedAt = static_cast<QMouseEvent *>(event)->globalPosition().toPoint();
        }
        return object == m_bar;
    case QEvent::MouseMove: {
        const auto at = static_cast<QMouseEvent *>(event)->globalPosition().toPoint();
        if (m_dragged != id || (m_landing < 0 && (at - m_pressedAt).manhattanLength() < QApplication::startDragDistance()))
            return false;
        land(at);
        return true;
    }
    case QEvent::MouseButtonRelease:
        if (m_dragged == id && m_landing >= 0) {
            if (button)
                button->setDown(false);
            QTimer::singleShot(0, this, &Timeline::drop); // the button that was dragged may go with the change
            return true;
        }
        m_dragged.clear();
        return false;
    case QEvent::MouseButtonDblClick:
        if (!button)
            return false;
        takeBackRoll(id); // which may make the buttons new
        edit(id);
        return true;
    case QEvent::Enter:
        showHover(id == u"bar" ? QString() : id);
        m_hovered = button ? id : QString();
        emit stepHovered(m_hovered);
        return false;
    case QEvent::Leave:
        showHover({});
        if (std::exchange(m_hovered, {}) == id)
            emit stepHovered({});
        return false;
    case QEvent::KeyPress: return button && key(*button, *static_cast<QKeyEvent *>(event));
    case QEvent::ContextMenu: {
        if (!button)
            return false;
        std::unique_ptr<QMenu> shown(menu(id));
        shown->exec(static_cast<QContextMenuEvent *>(event)->globalPos());
        return true;
    }
    default: return false;
    }
}
