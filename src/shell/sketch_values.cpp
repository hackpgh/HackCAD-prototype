#include "sketch_values.h"

#include "interface_scale.h"
#include "screen_part.h"
#include "view_corner.h"

#include <QEvent>
#include <QFormLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLocale>
#include <QMouseEvent>
#include <QPoint>
#include <QRect>
#include <QSize>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <optional>
#include <utility>

namespace {

/**
 * Where a frame of a size goes in a room: at a corner of the pointer, if it covers nothing there; otherwise at the edges of what is in the
 * way, as near to the pointer as it can be. Where no place is free it is the one that covers least, and never the pointer's if there is another.
 */
QRect placeBeside(const QPoint &pointer, const QSize &size, const QSize &room, const QList<QRect> &taken) {
    const int away = scaled(18);
    QList<int> across{pointer.x() + away, pointer.x() - away - size.width()}, down{pointer.y() + away, pointer.y() - away - size.height()};
    for (const auto &other : taken) {
        across << other.x() + other.width() << other.x() - size.width();
        down << other.y() + other.height() << other.y() - size.height();
    }
    const auto area = [](const QRect &covered) { return covered.isEmpty() ? 0 : covered.width() * covered.height(); };
    std::optional<std::pair<int, int>> least; // what is covered, then how far it is from where it would be without that
    QRect best;
    for (const int y : std::as_const(down))
        for (const int x : std::as_const(across)) {
            const QRect place({std::clamp(x, 0, std::max(0, room.width() - size.width())), std::clamp(y, 0, std::max(0, room.height() - size.height()))}, size);
            int covered = place.contains(pointer) ? area(QRect({}, room)) : 0;
            for (const auto &other : taken)
                covered += area(other & place);
            const int beside = std::max({place.x() - pointer.x(), pointer.x() - place.x() - place.width(), 0});
            const int above = std::max({place.y() - pointer.y(), pointer.y() - place.y() - place.height(), 0});
            const std::pair rank(covered, std::abs(std::max(beside, above) - away));
            if (!least || rank < *least) {
                least = rank;
                best = place;
            }
        }
    return best;
}

/** Whether a field has the focus, or gets it when its window is active again. */
bool isFocused(const SizeField &field) { return field.window()->focusWidget() == &field; }

} // namespace

void SizeField::measure(const QString &text) {
    m_measured = text;
    if (m_typed || this->text() == text)
        return;
    const bool all = hasSelectedText() || isFocused(*this);
    setText(text);
    if (all)
        selectAll(); // so that typing still replaces it
}

void SizeField::forget() {
    if (!m_typed)
        return;
    m_typed = false;
    measure(m_measured);
}

void SizeField::start(const QString &character) {
    setFocus();
    selectAll();
    insert(character);
    m_typed = true;
    emit typed();
}

bool SizeField::event(QEvent *event) {
    if (event->type() == QEvent::ShortcutOverride && m_typed && static_cast<QKeyEvent *>(event)->key() == Qt::Key_Escape) {
        event->accept(); // the first Esc gives the size of the mouse back, the next one is for the shape
        return true;
    }
    if (event->type() == QEvent::KeyPress || event->type() == QEvent::KeyRelease)
        emit held(static_cast<QKeyEvent *>(event)->modifiers());
    return QLineEdit::event(event);
}

void SizeField::keyPressEvent(QKeyEvent *event) {
    const auto before = text();
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)
        return emit accepted();
    if (event->key() == Qt::Key_Tab) { // with Ctrl; alone it does not come here
        focusNextPrevChild(true);
        return;
    }
    if (event->key() == Qt::Key_Escape) {
        if (!m_typed)
            return event->ignore();
        forget();
        selectAll();
        return emit typed();
    }
    const int digit = event->key() - Qt::Key_0;
    if (event->modifiers().testFlag(Qt::ControlModifier) && digit >= 0 && digit <= 9)
        insert(QString::number(digit)); // the key that means "from the centre" may still be down
    else
        QLineEdit::keyPressEvent(event);
    if (text() == before)
        return;
    m_typed = !text().trimmed().isEmpty(); // an empty field asks the mouse again
    emit typed();
}

SketchValues::SketchValues(Project &project, QWidget &view, bool needsWindow)
    : QFrame(&view), m_project(project), m_form(new QFormLayout(this)), m_reason(new QLabel) {
    nameScreenPart(*this, QLatin1StringView("SCR-SKETCH-01.E4"), tr("Sizes of the shape"));
    if (needsWindow) { // over a picture that the graphics card draws into the view's own window
        setAttribute(Qt::WA_DontCreateNativeAncestors);
        setAttribute(Qt::WA_NativeWindow);
    }
    setFrameShape(QFrame::StyledPanel);
    setBackgroundRole(QPalette::Base);
    setAutoFillBackground(true);
    setCursor(Qt::ArrowCursor);
    setScaledMargins(*m_form, 8, 6, 8, 6);
    setScaledSpacing(*m_form, 4);
    m_form->setRowWrapPolicy(QFormLayout::DontWrapRows);
    m_reason->setObjectName(QStringLiteral("sketchReason"));
    m_reason->setAccessibleName(tr("Why this can't be drawn"));
    m_reason->setWordWrap(true);
    m_form->addRow(m_reason);
    m_reason->hide();
    hide();
    view.installEventFilter(this);
    whenScaled(*this, [this] { placeLater(); });
}

/** The buttons over the view move after the view itself did, and the frame keeps off them. */
void SketchValues::placeLater() {
    place();
    QMetaObject::invokeMethod(this, &SketchValues::place, Qt::QueuedConnection);
}

bool SketchValues::eventFilter(QObject *watched, QEvent *event) {
    if (event->type() == QEvent::Resize && watched == parentWidget())
        placeLater();
    return QFrame::eventFilter(watched, event);
}

void SketchValues::offer(const QList<SketchShape::Size> &sizes) {
    const auto same = [](const SketchShape::Size &a, const SketchShape::Size &b) { return a.name == b.name; };
    if (std::equal(sizes.begin(), sizes.end(), m_sizes.begin(), m_sizes.end(), same))
        return;
    const bool entered = isEntered();
    m_sizes = sizes;
    for (auto *field : std::as_const(m_fields)) {
        disconnect(field, nullptr, this, nullptr);
        m_form->removeRow(field);
    }
    m_fields.clear();
    for (const auto &size : sizes) {
        auto *field = new SizeField(this);
        field->setAccessibleName(size.name);
        field->setFixedWidth(fontMetrics().horizontalAdvance(QStringLiteral("00000.000 mm")) + scaled(12));
        m_form->insertRow(m_form->rowCount() - 1, size.name, field);
        connect(field, &SizeField::typed, this, [this] {
            read();
            emit changed();
        });
        connect(field, &SizeField::held, this, &SketchValues::held);
        connect(field, &SizeField::accepted, this, &SketchValues::accepted);
        m_fields << field;
    }
    m_typed.assign(std::size_t(sizes.size()), {});
    m_problem.clear();
    setReason({});
    if (sizes.isEmpty()) {
        hide();
        if (entered)
            parentWidget()->setFocus();
        return;
    }
    show();
    raise();
    place();
    if (entered)
        enter();
}

void SketchValues::forget() {
    for (auto *field : std::as_const(m_fields))
        field->forget();
    read();
    setReason({});
}

void SketchValues::measure(const std::vector<double> &sizes) {
    for (int i = 0; i < m_fields.size(); ++i) {
        const auto n = std::size_t(i);
        const bool isKnown = n < sizes.size() && std::isfinite(sizes[n]);
        m_fields[i]->measure(!isKnown              ? QString()
                             : m_sizes[i].isCount ? QLocale().toString(int(sizes[n]))
                                                   : m_project.show(sizes[n]).text);
    }
}

/** Reads all fields. */
void SketchValues::read() {
    m_problem.clear();
    for (int i = 0; i < m_fields.size(); ++i) {
        auto &value = m_typed[std::size_t(i)];
        value.reset();
        if (!m_fields[i]->isTyped())
            continue;
        if (m_sizes[i].isCount) {
            bool isNumber = false;
            const int count = m_fields[i]->text().trimmed().toInt(&isNumber);
            if (isNumber)
                value = count;
            else
                m_problem = tr("Type a whole number");
        } else {
            value = m_project.readLength(m_fields[i]->text());
            if (!value)
                m_problem = m_project.problem();
        }
    }
}

std::optional<double> SketchValues::typed(int field) const {
    return field < int(m_typed.size()) ? m_typed[std::size_t(field)] : std::nullopt;
}

bool SketchValues::isTyped() const {
    return std::any_of(m_fields.begin(), m_fields.end(), [](const SizeField *field) { return field->isTyped(); });
}

bool SketchValues::isAllTyped() const {
    return !m_typed.empty() && std::all_of(m_typed.begin(), m_typed.end(), [](const auto &value) { return value.has_value(); });
}

void SketchValues::setReason(const QString &reason) {
    if (m_reason->text() == reason && m_reason->isHidden() == reason.isEmpty())
        return;
    m_reason->setText(reason);
    m_reason->setVisible(!reason.isEmpty());
    place();
}

void SketchValues::type(const QString &character) {
    for (auto *field : std::as_const(m_fields))
        if (!field->isTyped())
            return field->start(character);
    if (!m_fields.isEmpty())
        m_fields.last()->start(character);
}

bool SketchValues::take(QKeyEvent &event, bool negative) {
    if (event.type() == QEvent::KeyRelease || isHidden())
        return false;
    const int key = event.key();
    const bool isDigit = key >= Qt::Key_0 && key <= Qt::Key_9;
    const bool plain = !(event.modifiers() & (Qt::AltModifier | Qt::MetaModifier));
    const bool isValue = plain && (isDigit || key == Qt::Key_Period || key == Qt::Key_Comma || (negative && key == Qt::Key_Minus));
    if (!isValue && (key != Qt::Key_Tab || event.modifiers()))
        return false;
    event.accept(); // instead of the shortcuts for the standard views
    if (event.type() == QEvent::ShortcutOverride)
        return true;
    if (isValue)
        type(isDigit ? QString::number(key - Qt::Key_0) : event.text());
    else
        enter();
    return true;
}

void SketchValues::enter() {
    if (m_fields.isEmpty())
        return;
    m_fields.first()->setFocus(Qt::TabFocusReason);
    m_fields.first()->selectAll();
}

bool SketchValues::isEntered() const {
    return std::any_of(m_fields.begin(), m_fields.end(), [](const SizeField *field) { return isFocused(*field); });
}

void SketchValues::follow(const QPointF &pointer) {
    if (isEntered())
        return;
    m_pointer = pointer;
    place();
}

/** Gives the frame its size and puts it beside the pointer, off everything that can be pressed. */
void SketchValues::place() {
    if (m_fields.isEmpty())
        return;
    const auto room = parentWidget()->size();
    for (auto *field : std::as_const(m_fields))
        field->setFixedWidth(field->fontMetrics().horizontalAdvance(QStringLiteral("00000.000 mm")) + scaled(12));
    if (!m_reason->isHidden()) { // as wide as the fields, with as many lines as it takes
        m_reason->setFixedWidth(std::max(m_fields.first()->width(), m_reason->fontMetrics().averageCharWidth() * 26));
        m_reason->setFixedHeight(m_reason->heightForWidth(m_reason->width()));
    }
    m_form->invalidate();
    setGeometry(placeBeside(m_pointer.toPoint(), m_form->sizeHint(), room, inTheWay()));
}

/** What lies over the view and can be pressed. */
QList<QRect> SketchValues::inTheWay() const {
    QList<QRect> found;
    for (const auto *child : parentWidget()->findChildren<QWidget *>(Qt::FindDirectChildrenOnly))
        if (child != this && child->isVisible() && (!child->testAttribute(Qt::WA_TransparentForMouseEvents) || qobject_cast<const ViewCorner *>(child)))
            found << child->geometry();
    return found;
}

/** Tab goes around among the fields. */
bool SketchValues::focusNextPrevChild(bool next) {
    const auto count = m_fields.size();
    for (qsizetype i = 0; i < count; ++i)
        if (isFocused(*m_fields[i])) {
            auto *field = m_fields[(i + (next ? 1 : count - 1)) % count];
            field->setFocus(Qt::TabFocusReason);
            field->selectAll();
            return true;
        }
    return false;
}

void SketchValues::mousePressEvent(QMouseEvent *event) { event->accept(); } // a click beside a field places no point
void SketchValues::mouseReleaseEvent(QMouseEvent *event) { event->accept(); }
void SketchValues::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Escape)
        return event->ignore();
    event->accept();
}
