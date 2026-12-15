#include "value_field.h"

#include "interface_scale.h"
#include "screen_part.h"

#include <QAccessible>
#include <QFocusEvent>
#include <QFrame>
#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPainter>
#include <QRegularExpression>
#include <QScreen>
#include <QScrollBar>
#include <QStringList>
#include <QTextCharFormat>
#include <QVBoxLayout>

#include <algorithm>
#include <optional>

namespace {

constexpr int MOST_NAMES = 8; ///< How many names the list shows at once.

/** The colour of what is wrong, readable on the window and in a field. */
QColor wrongColour(const QPalette &palette) {
    return palette.window().color().lightness() < 128 ? QColor(0xff9a92) : QColor(0xb3261e);
}

/** A formula without the = that may stand before it. */
QString bare(const QString &formula) {
    const auto text = formula.trimmed();
    return text.startsWith(QLatin1Char('=')) ? text.mid(1).trimmed() : text;
}

/** Whether a formula is a number without a unit, such as 2, 3/4 or -1 1/2. */
bool isPlainNumber(const QString &formula) {
    static const QRegularExpression number(QStringLiteral("^[-+]?[\\d.,]+([ ]+\\d+)?(\\s*/\\s*\\d+)?$"));
    return number.match(formula).hasMatch();
}

/** Whether a formula is a number with or without a unit: no more than one value, and nothing to work out. */
bool isNumber(const QString &formula) {
    static const QRegularExpression unit(QStringLiteral("\\s*([\\p{L}°\"'′″]+)$"));
    auto number = formula;
    return isPlainNumber(number.remove(unit));
}

/** The parameter name that is being typed before the cursor; nothing when there is none to offer. */
std::optional<QString> wordBefore(const QString &before) {
    static const QRegularExpression last(QStringLiteral("([\\p{L}_][\\p{L}\\p{M}\\p{N}_]*)$"));
    static const QRegularExpression afterNumber(QStringLiteral("[\\d.]\\s*$")); // what follows a number is a unit
    const auto match = last.match(before);
    if (!match.hasMatch())
        return before.trimmed() == QLatin1StringView("=") ? std::optional(QString()) : std::nullopt;
    if (before.left(match.capturedStart()).contains(afterNumber))
        return {};
    return match.captured();
}

} // namespace

/** The line itself, which has a red border and a red mark under the place at fault. */
class ValueField::Line : public QLineEdit {
public:
    using QLineEdit::QLineEdit;

    /** Marks the text from here to the next blank; -1 for the whole text. */
    void setWrong(bool wrong, qsizetype at = -1) {
        m_wrong = wrong;
        m_at = at;
        mark();
        update();
    }
    qsizetype markedAt() const { return m_wrong ? m_at : -1; }

protected:
    void paintEvent(QPaintEvent *event) override {
        QLineEdit::paintEvent(event);
        if (!m_wrong)
            return;
        QPainter painter(this);
        painter.setPen(QPen(wrongColour(palette()), scaled(2)));
        painter.drawRect(rect().adjusted(scaled(1), scaled(1), -scaled(1), -scaled(1)));
    }

private:
    /** QLineEdit has no formats for parts of its text, but draws those that an input method asks for. */
    void mark() {
        QList<QInputMethodEvent::Attribute> marks;
        const auto all = text();
        if (m_wrong && m_at >= 0 && !all.isEmpty()) {
            auto from = std::min(m_at, all.size() - 1), to = from;
            while (from > 0 && all[from].isSpace())
                --from;
            while (to < all.size() && !all[to].isSpace())
                ++to;
            QTextCharFormat format;
            format.setUnderlineStyle(QTextCharFormat::WaveUnderline);
            format.setUnderlineColor(wrongColour(palette()));
            format.setForeground(wrongColour(palette()));
            marks.append({QInputMethodEvent::TextFormat, int(from) - cursorPosition(), int(std::max(to - from, qsizetype(1))), format});
        }
        QInputMethodEvent event({}, marks);
        QLineEdit::inputMethodEvent(&event);
    }

    bool m_wrong = false;
    qsizetype m_at = -1;
};

ValueField::ValueField(Project &project, const QString &kind, QWidget *parent)
    : QWidget(parent), m_project(project), m_kind(kind), m_line(new Line), m_below(new QLabel), m_names(new QListWidget(this)),
      m_hover(new QFrame(this)), m_other(new QLabel), m_uses(new QLabel) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 6);
    layout->addWidget(m_line);
    layout->addWidget(m_below);
    setFocusProxy(m_line);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    m_line->setObjectName(QLatin1StringView("SCR-PARAM-02.E1"));
    m_line->installEventFilter(this);
    m_below->setTextFormat(Qt::PlainText);
    m_below->setWordWrap(true);
    m_below->setObjectName(QLatin1StringView("SCR-PARAM-02.E3"));
    m_below->hide();

    // Both stand over the window, and never take the keys from the line.
    for (QWidget *popup : {static_cast<QWidget *>(m_names), static_cast<QWidget *>(m_hover)}) {
        popup->setWindowFlags(Qt::ToolTip | Qt::WindowDoesNotAcceptFocus);
        popup->setAttribute(Qt::WA_ShowWithoutActivating);
        popup->setFocusPolicy(Qt::NoFocus);
        popup->hide();
    }
    nameScreenPart(*m_names, QLatin1StringView("SCR-PARAM-02.E2"), tr("Parameters"));
    m_names->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_names->setTextElideMode(Qt::ElideRight);
    m_names->setUniformItemSizes(true);
    connect(m_names, &QListWidget::itemClicked, this, &ValueField::insert);

    m_hover->setFrameShape(QFrame::StyledPanel);
    m_hover->setAutoFillBackground(true);
    auto *lines = new QVBoxLayout(m_hover);
    setScaledMargins(*lines, 10, 8, 10, 8);
    setScaledSpacing(*lines, 6);
    for (auto *label : {m_other, m_uses}) {
        label->setTextFormat(Qt::PlainText);
        label->setWordWrap(true);
        lines->addWidget(label);
    }
    m_other->setObjectName(QLatin1StringView("SCR-PARAM-02.E5"));
    m_uses->setObjectName(QStringLiteral("otherUses"));

    connect(m_line, &QLineEdit::textEdited, this, &ValueField::typed);
    connect(&project, &Project::unitsChanged, this, &ValueField::follow);
    connect(&project, &Project::changed, this, &ValueField::follow);
}

QLineEdit *ValueField::line() const { return m_line; }

FormulaResult ValueField::read(const QString &text) const {
    const auto parameters = readParameters(m_project);
    const bool parameter = std::any_of(parameters.begin(), parameters.end(), [this](const auto &one) { return one.id == m_owner; });
    return readFormula(m_project, text, m_kind, parameter ? m_owner : QString());
}

void ValueField::setFormula(const QString &formula) {
    m_formula = m_former = formula;
    restore();
}

void ValueField::setOwner(const QString &id) {
    m_owner = id;
    follow();
}

/** Shows what the project has now. What somebody is typing stays. */
void ValueField::follow() {
    for (const auto &parameter : readParameters(m_project))
        if (parameter.id == m_owner) {
            m_formula = m_former = parameter.text;
            break;
        }
    if (!m_edited) {
        restore();
        return;
    }
    const auto result = read(m_line->text());
    if (!m_problem.isEmpty())
        showProblem(result, false);
    else
        showResult(result);
}

/** Puts the formula in use back into the line. */
void ValueField::restore() {
    m_edited = false;
    m_names->hide();
    m_problem.clear();
    m_line->setWrong(false);
    if (!m_editing) {
        showRest();
        return;
    }
    if (m_line->text() != m_formula)
        m_line->setText(m_formula);
    m_line->setPalette({});
    const auto result = read(m_formula);
    m_line->setAccessibleDescription(result.shown);
    showResult(result);
}

/** Shows the value as it is when nobody edits it: "wall = 2 mm" in purple, "20 + 5 = 25 mm", or "3/4 in". */
void ValueField::showRest() {
    const auto formula = bare(m_formula);
    m_below->hide();
    m_line->setPalette({});
    m_line->setAccessibleDescription({});
    m_line->setObjectName(QLatin1StringView("SCR-PARAM-02.E1"));
    if (formula.isEmpty()) {
        m_line->clear();
        return;
    }
    const auto result = read(m_formula);
    if (!result.reason.isEmpty()) { // such as a name that is gone
        m_line->setText(m_formula);
        showProblem(result, false);
        return;
    }
    const auto names = namesIn(formula, readParameters(m_project));
    if (isPlainNumber(formula))
        m_line->setText(result.shown);
    else if (isNumber(formula))
        m_line->setText(formula);
    else
        m_line->setText(formula + QStringLiteral(" = ") + result.shown);
    m_line->setCursorPosition(0); // the beginning shows when it is too long
    if (names.isEmpty())
        return;
    m_line->setObjectName(QLatin1StringView("SCR-PARAM-02.E4"));
    QPalette purple;
    purple.setColor(QPalette::Text, purple.color(QPalette::LinkVisited));
    m_line->setPalette(purple);
    m_line->setAccessibleDescription(names.size() == 1 ? tr("from parameter %1").arg(names.first())
                                                       : tr("from parameters %1").arg(names.join(QStringLiteral(", "))));
}

/** Shows the result below the line, unless it says the same as the text or there is none yet. */
void ValueField::showResult(const FormulaResult &result) {
    const bool useful = m_editing && result.reason.isEmpty() && result.shown != bare(m_line->text());
    if (useful) {
        m_below->setObjectName(QLatin1StringView("SCR-PARAM-02.E3"));
        auto bold = font();
        bold.setBold(true);
        m_below->setFont(bold);
        m_below->setPalette({});
        m_below->setText(QStringLiteral("= ") + result.shown);
        m_below->setAccessibleName(m_below->text());
    }
    m_below->setVisible(useful);
}

/** Says why a text has no value, or no longer that it has none. */
void ValueField::showProblem(const FormulaResult &result, bool say) {
    m_problem = result.reason;
    m_line->setWrong(!m_problem.isEmpty(), result.at);
    if (m_problem.isEmpty()) {
        m_line->setAccessibleDescription(result.shown);
        showResult(result);
        return;
    }
    m_below->setObjectName(QStringLiteral("valueProblem"));
    m_below->setFont(font());
    QPalette red;
    red.setColor(QPalette::WindowText, wrongColour(palette()));
    m_below->setPalette(red);
    m_below->setText(m_problem);
    m_below->setAccessibleName(m_problem);
    m_below->show();
    m_line->setAccessibleDescription(m_problem);
    if (!say)
        return;
    QAccessibleAnnouncementEvent event(m_line, m_problem);
    QAccessible::updateAccessibility(&event);
}

void ValueField::refuse(const QString &reason) {
    m_formula = m_former;
    m_edited = true;
    FormulaResult result;
    result.reason = reason;
    showProblem(result, true);
}

/** Shows the formula instead of the value. */
void ValueField::startEditing() {
    m_hover->hide();
    if (m_editing)
        return;
    m_editing = true;
    m_line->setObjectName(QLatin1StringView("SCR-PARAM-02.E1"));
    if (!m_edited)
        restore();
}

void ValueField::stopEditing() {
    m_names->hide();
    if (!m_editing)
        return;
    const bool good = accept();
    m_editing = false;
    if (good)
        restore();
}

/** Takes what was typed; false when it has no value. A text that nobody changed is never read, because it is in use. */
bool ValueField::accept() {
    m_names->hide();
    if (!m_edited)
        return true;
    const auto text = m_line->text().trimmed();
    if (text == m_formula.trimmed()) {
        restore();
        return true;
    }
    const auto result = read(text);
    if (!result.reason.isEmpty()) {
        showProblem(read(m_line->text()), true);
        return false;
    }
    m_edited = false;
    m_former = m_formula;
    m_formula = text;
    showProblem(result, false);
    emit formulaChanged(text); // whoever gets it may call refuse()
    return m_problem.isEmpty();
}

/** Works out what is in the line. A problem is only shown when somebody already wanted to use the text. */
void ValueField::typed() {
    m_edited = true;
    const auto result = read(m_line->text());
    if (!m_problem.isEmpty())
        showProblem(result, false);
    else
        showResult(result);
    offer();
}

/** Lists the parameters whose names begin with the word before the cursor. */
void ValueField::offer() {
    m_names->clear();
    const auto word = wordBefore(m_line->text().left(m_line->cursorPosition()));
    if (word) {
        for (const auto &parameter : readParameters(m_project)) {
            if (parameter.id == m_owner || !parameter.name.startsWith(*word, Qt::CaseInsensitive))
                continue;
            const auto value = parameter.result.shown;
            auto *item = new QListWidgetItem(parameter.name + QStringLiteral("   ") + value, m_names);
            item->setData(Qt::UserRole, parameter.name);
            item->setData(Qt::AccessibleTextRole, QString(parameter.name + QStringLiteral(", ") + value));
        }
    }
    if (!m_names->count() || !m_editing) {
        m_names->hide();
        return;
    }
    m_names->setCurrentRow(0);
    const int frame = 2 * m_names->frameWidth();
    const int bar = m_names->count() > MOST_NAMES ? m_names->verticalScrollBar()->sizeHint().width() : 0;
    const int widest = std::min(m_names->sizeHintForColumn(0) + frame + bar + 4, 2 * m_line->width());
    m_names->setFixedSize(std::max(m_line->width(), widest),
                          m_names->sizeHintForRow(0) * std::min(m_names->count(), MOST_NAMES) + frame);
    place(*m_names);
}

/** Puts the chosen name in the place of the word before the cursor. */
void ValueField::insert() {
    const auto *item = m_names->currentItem();
    const auto word = wordBefore(m_line->text().left(m_line->cursorPosition()));
    m_names->hide();
    if (!item || !word)
        return;
    const auto name = item->data(Qt::UserRole).toString();
    const auto from = m_line->cursorPosition() - int(word->size());
    m_line->setSelection(from, int(word->size()));
    m_line->insert(name);
    typed();
    m_names->hide();
}

/** Shows a value's other unit and where else its parameters are used. */
void ValueField::showHover() {
    const auto formula = bare(m_formula);
    if (m_editing || formula.isEmpty() || !m_problem.isEmpty())
        return;
    const auto result = read(m_formula);
    QStringList others;
    const auto add = [&](const QString &text) {
        if (!text.isEmpty() && !others.contains(text) && text != m_line->text())
            others << text;
    };
    if (isNumber(formula) && !isPlainNumber(formula)) // typed in another unit than the project has
        add((result.exact.isEmpty() ? QString() : QStringLiteral("≈ ")) + result.shown);
    add(result.exact);
    add(result.other);
    m_other->setText(others.join(QLatin1Char('\n')));
    m_other->setVisible(!others.isEmpty());

    QStringList uses;
    const auto parameters = readParameters(m_project);
    const auto names = namesIn(formula, parameters);
    for (const auto &parameter : parameters) {
        if (!names.contains(parameter.name))
            continue;
        QStringList places;
        for (const auto &use : parameter.uses)
            if (use.id != m_owner && !places.contains(use.name))
                places << use.name;
        uses << parameter.name + QStringLiteral(": ") + (places.isEmpty() ? tr("no other use") : places.join(QStringLiteral(", ")));
    }
    m_uses->setText(uses.join(QLatin1Char('\n')));
    m_uses->setVisible(!uses.isEmpty());
    if (others.isEmpty() && uses.isEmpty())
        return;
    m_hover->setFixedWidth(std::max(m_line->width(), scaled(150)));
    m_hover->adjustSize();
    place(*m_hover);
}

/** Shows a popup below the line, or above it when there is no room below. */
void ValueField::place(QWidget &popup) const {
    const auto line = QRect(m_line->mapToGlobal(QPoint()), m_line->size());
    const auto room = m_line->screen()->availableGeometry();
    const auto size = popup.size();
    int y = line.bottom() + 3;
    if (y + size.height() > room.bottom() && line.top() - 2 - size.height() >= room.top())
        y = line.top() - 2 - size.height();
    popup.move(std::clamp(line.left(), room.left(), std::max(room.left(), room.right() - size.width())), y);
    popup.show();
    popup.raise();
    // It does not move along when the window does.
    m_line->window()->removeEventFilter(const_cast<ValueField *>(this));
    m_line->window()->installEventFilter(const_cast<ValueField *>(this));
}

void ValueField::hidePopups() {
    m_names->hide();
    m_hover->hide();
}

void ValueField::hideEvent(QHideEvent *event) {
    hidePopups();
    QWidget::hideEvent(event);
}

/** Deals with a key; false when the line shall. */
bool ValueField::pressed(int key) {
    const bool offered = m_names->isVisible();
    const int row = m_names->currentRow();
    switch (key) {
    case Qt::Key_Down:
    case Qt::Key_Up:
        if (offered)
            m_names->setCurrentRow((row + (key == Qt::Key_Down ? 1 : m_names->count() - 1)) % m_names->count());
        return offered;
    case Qt::Key_Tab:
        if (offered)
            insert();
        return offered; // otherwise it moves on, and that accepts
    case Qt::Key_Return:
    case Qt::Key_Enter:
        if (offered && m_names->currentItem()) {
            const auto name = m_names->currentItem()->data(Qt::UserRole).toString();
            if (wordBefore(m_line->text().left(m_line->cursorPosition())) != name) { // a whole name needs no second Enter
                insert();
                return true;
            }
        }
        if (!m_edited)
            return false; // a dialog may take it for its button
        accept();
        return true;
    case Qt::Key_Escape:
        if (offered) {
            m_names->hide();
            return true;
        }
        if (!m_edited)
            return false;
        restore();
        return true;
    default:
        return false;
    }
}

bool ValueField::eventFilter(QObject *object, QEvent *event) {
    if (object != m_line) {
        if (event->type() == QEvent::Move || event->type() == QEvent::Resize || event->type() == QEvent::WindowDeactivate)
            hidePopups();
        return QWidget::eventFilter(object, event);
    }
    switch (event->type()) {
    case QEvent::FocusIn:
        startEditing();
        break;
    case QEvent::FocusOut:
        // The text's own menu and another window only borrow the keys.
        if (static_cast<QFocusEvent *>(event)->reason() == Qt::PopupFocusReason ||
            static_cast<QFocusEvent *>(event)->reason() == Qt::ActiveWindowFocusReason)
            hidePopups();
        else
            stopEditing();
        break;
    case QEvent::ShortcutOverride: // Esc and Enter are ours before they are the window's
    case QEvent::KeyPress: {
        const auto *key = static_cast<QKeyEvent *>(event);
        if (event->type() == QEvent::ShortcutOverride) {
            if (key->key() == Qt::Key_Escape && (m_edited || m_names->isVisible()))
                event->accept();
            break;
        }
        if (pressed(key->key()))
            return true;
        break;
    }
    case QEvent::ToolTip:
        showHover();
        return true;
    case QEvent::Leave:
    case QEvent::MouseButtonPress:
        m_hover->hide();
        break;
    default:
        break;
    }
    return QWidget::eventFilter(object, event);
}
