#include "sketch_values.h"

#include "interface_scale.h"
#include "name_list.h"
#include "new_parameter_dialog.h"
#include "place_beside.h"
#include "screen_part.h"

#include <QEvent>
#include <QFormLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLocale>
#include <QMouseEvent>
#include <QPointer>
#include <QRegularExpression>
#include <QSize>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <optional>
#include <utility>
#include <vector>

namespace {

/** Whether a field has the focus, or gets it when its window is active again. */
bool isFocused(const SizeField &field) { return field.window()->focusWidget() == &field; }

/** The width of a field: a size, or up to twice that for a formula. */
int widthFor(const SizeField &field) {
    const int size = field.fontMetrics().horizontalAdvance(QStringLiteral("00000.000 mm"));
    return std::clamp(field.isTyped() ? field.fontMetrics().horizontalAdvance(field.text()) : 0, size, 2 * size) + scaled(12);
}

} // namespace

SizeField::SizeField(std::function<QList<NameShown>()> names, QWidget *parent)
    : QLineEdit(parent), m_names(new NameList(*this, std::move(names), this)) {
    setObjectName(QStringLiteral("sketchValue"));
    connect(m_names, &NameList::inserted, this, [this] {
        m_typed = true;
        emit typed();
    });
}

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
    m_names->offer();
}

bool SizeField::event(QEvent *event) {
    if (event->type() == QEvent::ShortcutOverride && m_typed && static_cast<QKeyEvent *>(event)->key() == Qt::Key_Escape) {
        event->accept(); // the first Esc gives the size of the mouse back, the next one is for the shape
        return true;
    }
    if (event->type() == QEvent::KeyPress || event->type() == QEvent::KeyRelease)
        emit held(static_cast<QKeyEvent *>(event)->modifiers());
    if (event->type() == QEvent::KeyPress && m_names->pressed(static_cast<QKeyEvent *>(event)->key())) { // before Tab goes on
        event->accept();
        return true;
    }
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
    m_names->offer();
}

void SizeField::focusOutEvent(QFocusEvent *event) {
    m_names->hide();
    QLineEdit::focusOutEvent(event);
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
    connect(&project, &Project::changed, this, [this] { // a name may have come, gone or got another value
        if (!isTyped())
            return;
        read();
        setReason(m_problem);
    });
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
        auto *field = new SizeField([this] { return namesFor(m_project, m_owner); }, this);
        field->setAccessibleName(size.name);
        field->setFixedWidth(widthFor(*field));
        m_form->insertRow(m_form->rowCount() - 1, size.name, field);
        if (isVisible()) { // or they take no room until the next turn of the event loop, and no keys
            m_form->labelForField(field)->show();
            field->show();
        }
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
    m_results.clear();
    m_create.clear();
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
    const auto known = m_create.isEmpty() ? QList<NameShown>() : namesFor(m_project, m_owner);
    m_create.removeIf([&](const NewParameter &one) { // the name may be gone from the text, or somebody made it
        if (std::any_of(known.begin(), known.end(), [&](const auto &other) { return other.name == one.name; }))
            return true;
        const QRegularExpression word(QStringLiteral("(?<![\\w.])%1(?![\\w.])").arg(QRegularExpression::escape(one.name)), QRegularExpression::UseUnicodePropertiesOption);
        return std::none_of(m_fields.begin(), m_fields.end(), [&](const SizeField *field) { return field->isTyped() && field->text().contains(word); });
    });
    QStringList results;
    const auto formulas = std::count_if(m_fields.begin(), m_fields.end(), [](const SizeField *field) { return field->isTyped() && !isNumber(bare(field->text())); });
    for (int i = 0; i < m_fields.size(); ++i) {
        auto &typed = m_typed[std::size_t(i)];
        typed.value = QJsonValue(QJsonValue::Null);
        typed.unknown.clear();
        if (!m_fields[i]->isTyped())
            continue;
        if (const auto result = readSize(i); !result.isEmpty())
            results << (formulas > 1 ? m_sizes[i].name + QLatin1Char(' ') : QString()) + QStringLiteral("= ") + result;
    }
    m_results = results.join(QLatin1Char('\n'));
    place(); // a formula may need more room
}

/** Reads a field that has something typed in it; gives what a formula comes to, or sets the problem. */
QString SketchValues::readSize(int i) {
    auto &typed = m_typed[std::size_t(i)];
    const auto text = m_fields[i]->text().trimmed();
    if (m_sizes[i].isCount) {
        bool isNumber = false;
        if (const int count = bare(text).toInt(&isNumber); isNumber)
            typed.value = count;
        else if (readFormula(m_project, bare(text), QStringLiteral("number"), m_owner).reason.isEmpty())
            m_problem = tr("This number can't follow a formula yet. Type a whole number");
        else
            m_problem = tr("Type a whole number");
        return {};
    }
    if (isNumber(bare(text))) {
        if (const auto size = m_project.readLength(bare(text)))
            typed.value = *size;
        else
            m_problem = m_project.problem();
        return {};
    }
    const auto result = readFormula(m_project, text, QStringLiteral("length"), m_owner, m_create);
    if (result.reason.isEmpty()) {
        typed.value = bare(text);
        return result.shown;
    }
    typed.unknown = result.unknown;
    m_problem = whyNotYet(result);
    return {};
}

bool SketchValues::askForNames() {
    for (int i = 0; i < m_fields.size(); ++i) {
        if (m_typed[std::size_t(i)].unknown.isEmpty())
            continue;
        const QPointer<SizeField> field(m_fields[i]);
        const auto text = field->text().trimmed(), length = QStringLiteral("length");
        FormulaResult why;
        const auto names = kindsOfUnknown(m_project, text, length, m_owner, why);
        if (names.isEmpty()) { // no value of theirs would help
            m_problem = why.reason.isEmpty() ? m_problem : why.reason;
            return true;
        }
        const auto given = ::askForNames(m_project, {names, text, length, m_owner, names.size() == 1 ? field->measured() : QString()}, *field);
        if (!field || i >= m_fields.size() || m_fields[i] != field)
            return false; // the shape is gone
        field->setFocus();
        if (!given)
            return false;
        m_create.removeIf([&](const auto &old) { return std::any_of(given->begin(), given->end(), [&](const auto &one) { return one.name == old.name; }); });
        m_create << *given;
        read();
    }
    return true;
}

std::optional<int> SketchValues::count(int field) const {
    const auto value = size(field);
    return value.isDouble() ? std::optional(value.toInt()) : std::nullopt;
}

QJsonValue SketchValues::size(int field) const {
    return field < int(m_typed.size()) ? m_typed[std::size_t(field)].value : QJsonValue(QJsonValue::Null);
}

bool SketchValues::isTyped() const {
    return std::any_of(m_fields.begin(), m_fields.end(), [](const SizeField *field) { return field->isTyped(); });
}

bool SketchValues::isAllTyped() const {
    return !m_typed.empty() && std::all_of(m_typed.begin(), m_typed.end(), [](const auto &typed) { return !typed.value.isNull(); });
}

void SketchValues::setReason(const QString &reason) {
    const auto &text = reason.isEmpty() ? m_results : reason;
    if (m_reason->text() == text && m_reason->isHidden() == text.isEmpty())
        return;
    m_reason->setText(text);
    m_reason->setAccessibleName(reason.isEmpty() ? tr("What the formulas come to") : tr("Why this can't be drawn"));
    m_reason->setVisible(!text.isEmpty());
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
    // = begins a formula, wherever the keyboard has it.
    const bool isFormula = event.text() == QLatin1StringView("=") && !(event.modifiers() & (Qt::AltModifier | Qt::MetaModifier | Qt::ControlModifier));
    const bool isValue = isFormula || (plain && (isDigit || key == Qt::Key_Period || key == Qt::Key_Comma || (negative && key == Qt::Key_Minus)));
    if (!isValue && (key != Qt::Key_Tab || event.modifiers()))
        return false;
    event.accept(); // instead of the shortcuts for the standard views
    if (event.type() == QEvent::ShortcutOverride)
        return true;
    if (isValue)
        type(isDigit && !isFormula ? QString::number(key - Qt::Key_0) : event.text());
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
    for (auto *field : std::as_const(m_fields))
        field->setFixedWidth(widthFor(*field));
    if (!m_reason->isHidden()) { // as wide as the fields, with as many lines as it takes
        m_reason->setFixedWidth(std::max(m_fields.first()->width(), m_reason->fontMetrics().averageCharWidth() * 26));
        m_reason->setFixedHeight(m_reason->heightForWidth(m_reason->width()));
    }
    m_form->invalidate();
    setGeometry(placeBeside({m_pointer.toPoint(), QSize(1, 1)}, m_form->sizeHint(), parentWidget()->size(), pressedOver(*parentWidget(), *this)));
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
