#include "value_in_place.h"

#include "cards.h"
#include "interface_scale.h"
#include "name_list.h"
#include "place_beside.h"
#include "project.h"
#include "screen_part.h"
#include "value_field.h"

#include <QApplication>
#include <QEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QVBoxLayout>

#include <algorithm>

ValueInPlace::ValueInPlace(Project &project, QWidget &view, bool needsWindow)
    : QFrame(&view), m_project(project), m_layout(new QVBoxLayout(this)), m_title(new QLabel), m_note(quietLabel({})) {
    nameScreenPart(*this, QLatin1StringView("SCR-SKETCH-04.E3"), tr("Size"));
    if (needsWindow) { // over a picture that the graphics card draws into the view's own window
        setAttribute(Qt::WA_DontCreateNativeAncestors);
        setAttribute(Qt::WA_NativeWindow);
    }
    setFrameShape(QFrame::StyledPanel);
    setBackgroundRole(QPalette::Base);
    setAutoFillBackground(true);
    setCursor(Qt::ArrowCursor);
    setScaledMargins(*m_layout, 8, 6, 8, 8);
    setScaledSpacing(*m_layout, 4);
    m_title->setTextFormat(Qt::PlainText);
    m_note->setObjectName(QStringLiteral("valueNote"));
    m_note->setWordWrap(true);
    m_layout->addWidget(m_title);
    m_layout->addWidget(m_note);
    hide();
    view.installEventFilter(this);
    whenScaled(*this, [this] { placeLater(); });
}

void ValueInPlace::ask(const ValueToChange &value, const QRect &place, bool isNew) {
    if (isOpen())
        close(false);
    m_value = value;
    m_place = place;
    m_isNew = isNew;
    m_isTyped = false;
    setAccessibleName(value.title);
    m_title->setText(value.title);
    m_note->setText(value.note);
    m_note->setVisible(!value.note.isEmpty());
    auto *field = new ValueField(m_project, value.kind);
    m_field = field;
    field->setObjectName(QStringLiteral("value"));
    field->setOwner(value.owner, value.field);
    field->setLabel(value.title);
    field->setFormula(value.formula);
    m_layout->insertWidget(1, field);
    connect(field->line(), &QLineEdit::textEdited, this, [this] { m_isTyped = true; });
    connect(field, &ValueField::formulaChanged, this, &ValueInPlace::apply);
    connect(field, &ValueField::entered, this, &ValueInPlace::entered);
    field->line()->installEventFilter(this); // before the field's own filter, which was there first
    field->installEventFilter(this);
    show();
    raise();
    this->place();
    field->line()->setFocus(Qt::OtherFocusReason);
    field->line()->selectAll();
}

/** Puts a formula to use. The field goes when that worked, and otherwise says why not. */
void ValueInPlace::apply(const QString &formula) {
    const QPointer<ValueField> field(m_field);
    const auto reason = m_value.apply(formula, field->create());
    if (!field || field != m_field)
        return; // what it was about is gone, or the next value is asked for
    if (reason.isEmpty())
        return close(true);
    field->refuse(reason);
    placeLater();
}

/** Enter was pressed, and there is nothing in the line that is not in use. */
void ValueInPlace::entered() {
    if (!m_field)
        return; // it was put to use just now
    if (m_isNew)
        return apply(m_isTyped ? m_field->line()->text().trimmed() : QString());
    close(false);
}

bool ValueInPlace::finish() {
    const QPointer<ValueField> field(m_field);
    if (!field)
        return true;
    if (!field->enter(false))
        return false;
    if (field && field == m_field)
        entered();
    return !isOpen();
}

bool ValueInPlace::escape() {
    if (!isOpen())
        return false;
    close(false);
    return true;
}

void ValueInPlace::close(bool used) {
    const QPointer<ValueField> field(m_field);
    m_field.clear();
    const bool hadKeys = field && window()->focusWidget() == field->line();
    field->blockSignals(true); // what is typed is not used when the line loses the keys
    field->line()->removeEventFilter(this);
    field->removeEventFilter(this);
    m_layout->removeWidget(field);
    field->hide();
    field->deleteLater(); // it may be the one that says this
    hide();
    if (hadKeys)
        parentWidget()->setFocus();
    emit closed(used);
}

void ValueInPlace::follow(const QRect &place) {
    if (!isOpen() || m_place == place)
        return;
    m_place = place;
    QMetaObject::invokeMethod(this, &ValueInPlace::place, Qt::QueuedConnection); // not while the view is drawn
}

/** The buttons over the view move after the view itself did, and the frame keeps off them. */
void ValueInPlace::placeLater() {
    place();
    QMetaObject::invokeMethod(this, &ValueInPlace::place, Qt::QueuedConnection);
}

/** Stands on the label, and beside it where something that can be pressed is in the way. */
void ValueInPlace::place() {
    if (!m_field)
        return;
    const int width = std::max(fontMetrics().averageCharWidth() * 30, scaled(150));
    setFixedWidth(std::min(width, parentWidget()->width()));
    m_layout->invalidate();
    const int height = m_layout->hasHeightForWidth() ? m_layout->totalHeightForWidth(this->width()) : m_layout->totalSizeHint().height();
    const QSize size(this->width(), height);
    const auto room = parentWidget()->size();
    QRect box(m_place.center() - QPoint(size.width() / 2, size.height() / 2), size);
    box.moveLeft(std::clamp(box.left(), 0, std::max(0, room.width() - size.width())));
    box.moveTop(std::clamp(box.top(), 0, std::max(0, room.height() - size.height())));
    const auto taken = pressedOver(*parentWidget(), *this);
    if (std::any_of(taken.begin(), taken.end(), [&](const QRect &one) { return one.intersects(box); }))
        box = placeBeside(m_place, size, room, taken);
    setFixedHeight(size.height());
    move(box.topLeft());
}

bool ValueInPlace::take(QKeyEvent &event) {
    if (!isOpen() || event.type() == QEvent::KeyRelease || (event.modifiers() & (Qt::ControlModifier | Qt::MetaModifier | Qt::AltModifier)))
        return false;
    const bool isEnter = event.key() == Qt::Key_Return || event.key() == Qt::Key_Enter || event.key() == Qt::Key_Tab;
    if (!isEnter && (event.text().isEmpty() || !event.text().front().isPrint()))
        return false;
    event.accept();
    if (event.type() == QEvent::ShortcutOverride)
        return true;
    if (isEnter) {
        finish();
        return true;
    }
    m_field->line()->setFocus(Qt::OtherFocusReason);
    m_field->line()->selectAll();
    QApplication::sendEvent(m_field->line(), &event);
    return true;
}

bool ValueInPlace::eventFilter(QObject *watched, QEvent *event) {
    if (watched == parentWidget()) {
        if (event->type() == QEvent::Resize)
            placeLater();
        return QFrame::eventFilter(watched, event);
    }
    if (!m_field)
        return QFrame::eventFilter(watched, event);
    if (watched == m_field) { // a result or a reason came or went
        if (event->type() == QEvent::LayoutRequest)
            QMetaObject::invokeMethod(this, &ValueInPlace::place, Qt::QueuedConnection);
        return QFrame::eventFilter(watched, event);
    }
    if (event->type() != QEvent::KeyPress && event->type() != QEvent::ShortcutOverride)
        return QFrame::eventFilter(watched, event);
    const int key = static_cast<QKeyEvent *>(event)->key();
    const bool offersNames = m_field->findChild<NameList *>()->isVisible();
    const bool isOurs = key == Qt::Key_Escape || key == Qt::Key_Tab || key == Qt::Key_Return || key == Qt::Key_Enter;
    if (event->type() == QEvent::ShortcutOverride) {
        if (isOurs) // before they are the window's
            event->accept();
        return isOurs;
    }
    if (offersNames || !isOurs)
        return QFrame::eventFilter(watched, event);
    if (key == Qt::Key_Escape) {
        escape();
        return true;
    }
    if (key != Qt::Key_Tab)
        return QFrame::eventFilter(watched, event);
    if (m_field->enter() && m_field) // as Enter does
        entered();
    return true;
}

void ValueInPlace::mousePressEvent(QMouseEvent *event) { event->accept(); } // a click beside the field is not for the view
void ValueInPlace::mouseReleaseEvent(QMouseEvent *event) { event->accept(); }
