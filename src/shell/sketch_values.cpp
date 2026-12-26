#include "sketch_values.h"

#include "interface_scale.h"
#include "name_list.h"
#include "new_parameter_dialog.h"
#include "place_beside.h"
#include "screen_part.h"
#include "theme.h"

#include <QEvent>
#include <QFormLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLocale>
#include <QPainter>
#include <QPaintEvent>
#include <QPalette>
#include <QPointer>
#include <QRegularExpression>
#include <QSize>
#include <QToolButton>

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
    setFrame(false); // its own frame, which shows on the card as well as the field does (R-SKT-053 C1)
    setTextMargins(scaled(3), scaled(1), scaled(3), scaled(1));
    connect(m_names, &NameList::inserted, this, [this] {
        m_typed = true;
        emit typed();
    });
}

void SizeField::measure(const QString &text) {
    m_measured = text;
    if (m_typed)
        return;
    if (this->text() != text)
        setText(text);
    if (selectedText() != text)
        selectAll(); // shows that typing replaces it (R-SKT-053 C1)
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

void SizeField::fill(const QString &text) {
    setText(text);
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
    if (m_stepped && (event->key() == Qt::Key_Up || event->key() == Qt::Key_Down) && !event->modifiers().testAnyFlags(~Qt::KeyboardModifiers(Qt::KeypadModifier)))
        return emit stepped(event->key() == Qt::Key_Up ? 1 : -1);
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

/** A frame of 1 px: in the colour of the focus while it has it. */
void SizeField::paintEvent(QPaintEvent *event) {
    QLineEdit::paintEvent(event);
    QPainter painter(this);
    painter.setPen(palette().color(hasFocus() ? QPalette::Highlight : QPalette::Mid));
    painter.drawRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5));
}

SketchValues::SketchValues(Project &project, QWidget &view, bool needsWindow)
    : FloatingCard(view, needsWindow), m_project(project), m_form(new QFormLayout(this)), m_reason(new QLabel), m_how(new QLabel) {
    nameScreenPart(*this, QLatin1StringView("SCR-SKETCH-01.E4"), tr("Sizes of the shape"));
    setScaledMargins(*m_form, 8, 6, 8, 6);
    setScaledSpacing(*m_form, 4);
    m_form->setRowWrapPolicy(QFormLayout::DontWrapRows);
    m_reason->setObjectName(QStringLiteral("sketchReason"));
    m_reason->setAccessibleName(tr("Why this can't be drawn"));
    m_reason->setWordWrap(true);
    m_form->addRow(m_reason);
    m_reason->hide();
    nameScreenPart(*m_how, QLatin1StringView("SCR-SKETCH-01.E16"), tr("How to type sizes"));
    m_how->setText(tr("Type a value · Tab for the next · Enter to place"));
    m_how->setForegroundRole(QPalette::PlaceholderText);
    m_form->addRow(m_how);
    m_how->hide();
    whenScaled(*m_how, [how = m_how] { how->setFont(smallFont(how->parentWidget()->font())); });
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

void SketchValues::nameFor(QLatin1StringView clause, const QString &title, const QString &tool) {
    nameScreenPart(*this, clause, title);
    m_reason->setObjectName(tool + QStringLiteral("Reason"));
    m_how->setObjectName(tool + QStringLiteral("How"));
}

void SketchValues::keepOff(QWidget &inside) {
    auto *panel = &inside;
    while (panel->parentWidget() && !panel->parentWidget()->isAncestorOf(parentWidget()))
        panel = panel->parentWidget();
    if (!panel->parentWidget())
        return; // not in the window of the view
    m_panel = panel;
    panel->installEventFilter(this);
    placeLater();
}

/** The buttons over the view move after the view itself did, and the frame keeps off them. */
void SketchValues::placeLater() {
    place();
    QMetaObject::invokeMethod(this, &SketchValues::place, Qt::QueuedConnection);
}

bool SketchValues::eventFilter(QObject *watched, QEvent *event) {
    if (event->type() == QEvent::Resize && watched == parentWidget())
        placeLater();
    if (watched == m_panel && (event->type() == QEvent::Show || event->type() == QEvent::Hide || event->type() == QEvent::Move || event->type() == QEvent::Resize))
        placeLater();
    return QFrame::eventFilter(watched, event);
}

void SketchValues::offer(const QList<SketchShape::Size> &sizes) {
    const auto same = [](const SketchShape::Size &a, const SketchShape::Size &b) { return a.name == b.name; };
    if (std::equal(sizes.begin(), sizes.end(), m_sizes.begin(), m_sizes.end(), same))
        return;
    const bool entered = isEntered();
    m_sizes = sizes;
    for (auto *field : std::as_const(m_fields))
        disconnect(field, nullptr, this, nullptr);
    for (auto *row : std::as_const(m_rows))
        m_form->removeRow(row);
    m_fields.clear();
    m_rows.clear();
    for (const auto &size : sizes) {
        auto *field = new SizeField([this] { return namesFor(m_project, m_owner); }, this);
        field->setAccessibleName(size.name);
        field->setFixedWidth(widthFor(*field));
        m_fields << field;
        auto *row = size.isCount ? withSteps(int(m_fields.size()) - 1) : field;
        auto *label = new QLabel(size.name, this);
        label->setBuddy(field);
        m_form->insertRow(m_form->rowCount() - 2, label, row); // above the reason and the line that says how
        m_rows << row;
        if (isVisible()) { // or they take no room until the next turn of the event loop, and no keys
            label->show();
            row->show();
            field->show();
        }
        connect(field, &SizeField::typed, this, [this] {
            read();
            emit changed();
        });
        connect(field, &SizeField::held, this, &SketchValues::held);
        connect(field, &SizeField::accepted, this, &SketchValues::accepted);
    }
    m_typed.assign(std::size_t(sizes.size()), {});
    m_problem.clear();
    m_results.clear();
    m_create.clear();
    setReason({});
    m_how->setVisible(m_teaching && !sizes.isEmpty());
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

void SketchValues::forget(int field) {
    if (field < 0 || field >= m_fields.size())
        return;
    m_fields[field]->forget();
    read();
    setReason(m_problem);
}

void SketchValues::fill(int field, const QString &text) {
    if (field >= 0 && field < m_fields.size())
        m_fields[field]->fill(text);
}

void SketchValues::setTeaching(bool teaching) {
    m_teaching = teaching;
    if (m_how->isHidden() == (teaching && !m_fields.isEmpty())) {
        m_how->setVisible(teaching && !m_fields.isEmpty());
        place();
    }
}

/** The field of a count in a row with − and + after it, which make it one less or one more (R-SKT-053 C4). */
QWidget *SketchValues::withSteps(int field) {
    auto *row = new QWidget(this);
    auto *layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 2);
    layout->addWidget(m_fields[field]);
    const auto button = [&](const QString &text, const char *name, const QString &spoken, const QKeySequence &key, int by) {
        auto *made = new QToolButton(row);
        made->setText(text);
        made->setObjectName(QLatin1StringView(name));
        made->setAccessibleName(spoken);
        made->setToolTip(tr("%1 (%2)").arg(spoken, key.toString(QKeySequence::NativeText)));
        made->setFocusPolicy(Qt::NoFocus); // the keys stay where they are: Up and Down do the same
        made->setCursor(Qt::ArrowCursor);
        connect(made, &QToolButton::clicked, this, [this, field, by] { stepCount(field, by); });
        layout->addWidget(made);
    };
    button(QStringLiteral("\u2212"), "countLess", tr("One less"), QKeySequence(Qt::Key_Down), -1);
    button(QStringLiteral("+"), "countMore", tr("One more"), QKeySequence(Qt::Key_Up), 1);
    m_fields[field]->setStepped(true);
    connect(m_fields[field], &SizeField::stepped, this, [this, field](int by) { stepCount(field, by); });
    return row;
}

/** Makes a count one more or one less than what was typed, or else what it shows, within its limits; what was typed is gone then. */
void SketchValues::stepCount(int field, int by) {
    if (field < 0 || field >= m_fields.size() || !m_sizes[field].isCount)
        return;
    const auto &size = m_sizes[field];
    bool isShown = false;
    const int shown = QLocale().toInt(m_fields[field]->measured(), &isShown);
    const int now = count(field).value_or(isShown ? shown : size.least);
    const int next = size.most > size.least ? std::clamp(now + by, size.least, size.most) : now + by;
    forget(field);
    emit stepped(field, next);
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
    const auto counted = std::find_if(m_sizes.begin(), m_sizes.end(), [](const SketchShape::Size &size) { return size.isCount; });
    const bool isStep = (key == Qt::Key_Up || key == Qt::Key_Down) && counted != m_sizes.end() && !event.modifiers().testAnyFlags(~Qt::KeyboardModifiers(Qt::KeypadModifier));
    if (isStep) { // R-SKT-053 C4
        event.accept();
        if (event.type() != QEvent::ShortcutOverride)
            stepCount(int(counted - m_sizes.begin()), key == Qt::Key_Up ? 1 : -1);
        return true;
    }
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
    if (!isEntered())
        moveBeside(pointer);
}

void SketchValues::moveBeside(const QPointF &point) {
    m_pointer = point;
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
    // the size of the form with the frame of the card around it, so that the line of E16 has the room it needs
    auto taken = pressedOver(*parentWidget(), *this);
    if (m_panel && m_panel->isVisible())
        if (const auto over = QRect(parentWidget()->mapFromGlobal(m_panel->mapToGlobal(QPoint())), m_panel->size()) & parentWidget()->rect(); !over.isEmpty())
            taken << over;
    setGeometry(placeBeside({m_pointer.toPoint(), QSize(1, 1)}, m_form->totalSizeHint(), parentWidget()->size(), taken));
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

void SketchValues::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Escape)
        return event->ignore();
    event->accept();
}
