#include "value_field.h"

#include "interface_scale.h"
#include "name_list.h"
#include "new_parameter_dialog.h"
#include "popups.h"
#include "theme.h"
#include "uses_popup.h"
#include "value_dialog.h"
#include "translations.h"

#include <QAccessible>
#include <QFocusEvent>
#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QContextMenuEvent>
#include <QLineEdit>
#include <QMenu>
#include <QMetaMethod>
#include <QPainter>
#include <QPointer>
#include <QStringList>
#include <QTextCharFormat>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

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
    /** The same border for a value that can be read but does not work, whatever is typed. */
    void setUnfit(bool unfit) {
        m_unfit = unfit;
        update();
    }
    qsizetype markedAt() const { return m_wrong ? m_at : -1; }

protected:
    void paintEvent(QPaintEvent *event) override {
        QLineEdit::paintEvent(event);
        if (!m_wrong && !m_unfit)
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

    bool m_wrong = false, m_unfit = false;
    qsizetype m_at = -1;
};

ValueField::ValueField(Project &project, const QString &kind, QWidget *parent)
    : QWidget(parent), m_project(project), m_kind(kind), m_line(new Line), m_below(new QLabel), m_reason(new QLabel) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 6);
    layout->addWidget(m_line);
    layout->addWidget(m_below);
    layout->addWidget(m_reason);
    layout->addStretch(1); // what a row gives beyond the two stays below them
    setFocusProxy(m_line);
    // Only now: setFocusProxy() of a widget that has popups already cuts the line off from what Tab goes to next.
    m_names = new NameList(*m_line, [this] {
        auto names = namesFor(m_project, m_owner);
        names.removeIf([this](const NameShown &one) { return one.value.id == m_owner; }); // it cannot be made from itself
        return names;
    }, this);
    m_hover = new UsesPopup(project, *this);
    // Not Fixed: a layout holds a Fixed widget to its size hint, and the result below, wrapped in a narrow row, would be cut off.
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    m_line->setObjectName(QLatin1StringView("SCR-PARAM-02.E1"));
    m_line->installEventFilter(this);
    m_below->setTextFormat(Qt::PlainText);
    m_below->setWordWrap(true);
    m_below->setObjectName(QLatin1StringView("SCR-PARAM-02.E3"));
    m_below->hide();
    m_reason->setTextFormat(Qt::PlainText);
    m_reason->setWordWrap(true);
    m_reason->setObjectName(QLatin1StringView("recommendedBecause"));
    m_reason->hide();

    connect(m_names, &NameList::inserted, this, [this] {
        typed();
        m_names->hide();
    });
    connect(m_hover, &UsesPopup::wanted, this, &ValueField::showHover);
    connect(m_line, &QLineEdit::textEdited, this, &ValueField::typed);
    connect(&project, &Project::unitsChanged, this, &ValueField::follow);
    connect(&project, &Project::changed, this, &ValueField::follow);
}

QLineEdit *ValueField::line() const { return m_line; }

FormulaResult ValueField::read(const QString &text, const QList<NewParameter> &create) const {
    return readFormula(m_project, text, m_kind, m_owner, create);
}

void ValueField::setFormula(const QString &formula) {
    m_formula = m_former = formula;
    m_create.clear();
    m_line->setReadOnly(false);
    restore();
}

void ValueField::recommend(const QString &formula, const QString &reason) {
    setFormula(formula);
    m_reason->setText(reason);
    m_reason->setAccessibleName(reason);
    m_reason->setHidden(reason.isEmpty());
}

void ValueField::setOwner(const QString &id, const QString &field) {
    m_owner = id;
    m_field = field;
    follow();
}

void ValueField::setLabel(const QString &label) {
    m_label = label;
    m_line->setAccessibleName(label);
}

void ValueField::showMeasured(const QString &size) {
    setFormula({});
    m_line->setReadOnly(true);
    m_line->setObjectName(QLatin1StringView("SCR-PARAM-02.E1"));
    m_line->setText(QLatin1Char('(') + size + QLatin1Char(')'));
    QPalette grey;
    grey.setColor(QPalette::Text, grey.color(QPalette::PlaceholderText));
    m_line->setPalette(grey);
    m_line->setToolTip(tr("This only shows the size. It follows the drawing"));
    m_line->setAccessibleDescription(m_line->toolTip());
}

/** Shows what the project has now. What somebody is typing stays. */
void ValueField::follow() {
    if (m_line->isReadOnly())
        return;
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
    m_line->setToolTip({});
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

void ValueField::showUnfit(bool unfit) { m_line->setUnfit(unfit); }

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
    const auto names = namesIn(formula, namesFor(m_project, m_owner));
    m_line->setText(atRest(formula, result));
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
    showsWordsFrom(*m_below, WordsFrom::core);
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
    m_create.clear();
    m_edited = true;
    FormulaResult result;
    result.reason = reason;
    showProblem(result, true);
}

/** Shows the formula instead of the value. */
void ValueField::startEditing() {
    m_hover->stop();
    if (m_editing || m_line->isReadOnly())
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
    const bool good = accept(false);
    m_editing = false;
    if (good)
        restore();
}

/**
 * Takes what was typed; false when it has no value. A text that nobody changed is never read, because it is in use. Only Enter asks
 * for the value of a new name: who leaves a mistyped one must not find a parameter of that name later.
 */
bool ValueField::accept(bool entered) {
    m_names->hide();
    if (!m_edited)
        return true;
    const auto text = m_line->text().trimmed();
    if (text == m_formula.trimmed()) {
        restore();
        return true;
    }
    if (text.isEmpty() && m_mayBeEmpty)
        return clear();
    auto result = read(text);
    if (result.reason.isEmpty())
        return use(text, {});
    if (entered && m_asks && !result.unknown.isEmpty())
        return ask(text, result);
    result = read(m_line->text()); // where the reason is in the text as it stands there
    if (m_asks)
        result.reason = whyNotYet(result);
    showProblem(result, true);
    return false;
}

/** Asks for the values of the new names in a text, and uses it with them. */
bool ValueField::ask(const QString &text, const FormulaResult &result) {
    FormulaResult why;
    const auto names = kindsOfUnknown(m_project, text, m_kind, m_owner, why);
    if (names.isEmpty()) { // no value of theirs would help
        showProblem(why.reason.isEmpty() ? result : why, true);
        return false;
    }
    showProblem(result, false); // what is wrong while the question is there, and after Esc
    const QPointer<ValueField> here(this);
    const auto given = askForNames(m_project, {names, text, m_kind, m_owner, names.size() == 1 ? m_former : QString()}, *m_line);
    if (!here)
        return false;
    m_line->setFocus();
    return given && use(text, *given);
}

/** Puts a formula to use; false when the project does not take it. */
bool ValueField::use(const QString &text, const QList<NewParameter> &create) {
    m_edited = false;
    m_former = m_formula;
    m_formula = text;
    m_create = create;
    m_reason->hide(); // the value is somebody's own now
    showProblem(read(text, create), false);
    const QPointer<ValueField> here(this);
    emit formulaChanged(text); // whoever gets it may call refuse()
    return here && m_problem.isEmpty();
}

/** Takes the value away. */
bool ValueField::clear() {
    m_former = std::exchange(m_formula, {});
    m_create.clear();
    m_reason->hide();
    restore();
    const QPointer<ValueField> here(this);
    emit formulaChanged({}); // whoever gets it may call refuse()
    return here && m_problem.isEmpty();
}

bool ValueField::enter(bool asks) { return accept(asks); }

/** Works out what is in the line. A problem is only shown when somebody already wanted to use the text. */
QString ValueField::liveFormula() const {
    if (!m_edited)
        return m_formula;
    const auto text = m_line->text().trimmed();
    const auto result = read(text);
    return text.isEmpty() || !result.reason.isEmpty() || !result.unknown.isEmpty() ? m_formula : text;
}

void ValueField::typed() {
    m_edited = true;
    const auto result = read(m_line->text());
    if (!m_problem.isEmpty())
        showProblem(result, false);
    else
        showResult(result);
    if (m_editing)
        m_names->offer();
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
    m_hover->fill(others.join(QLatin1Char('\n')), otherUses(m_project, formula, m_owner, m_field));
    m_hover->showAt(onScreen(*m_line));
}

/** The name in the formula when that is all there is in it, and it stands for a parameter; otherwise empty. */
QString ValueField::onlyName() const {
    const auto formula = bare(m_formula);
    const auto names = namesIn(formula, namesFor(m_project, m_owner));
    return names.size() == 1 && names.first() == formula ? formula : QString();
}

/** What can be done with the value: the menu of any text field, and more. */
void ValueField::showMenu(const QPoint &at) {
    QPointer<QMenu> menu = m_line->createStandardContextMenu();
    menu->setObjectName(QStringLiteral("valueMenu"));
    menu->setToolTipsVisible(true);
    if (m_asks) {
        menu->addSeparator();
        const auto name = onlyName();
        auto *make = menu->addAction(tr("Make parameter…"), this, &ValueField::makeParameter);
        make->setObjectName(QStringLiteral("makeParameter"));
        const auto why = m_line->isReadOnly()                    ? tr("This size only measures")
                         : !name.isEmpty()                       ? tr("It is the parameter %1 already").arg(name)
                         : m_line->text().trimmed().isEmpty()    ? tr("Type a value first")
                         : m_edited || !m_problem.isEmpty()      ? tr("Press Enter first, so that the value is in use")
                                                                 : QString();
        make->setEnabled(why.isEmpty());
        make->setToolTip(why);
        auto *change = menu->addAction(name.isEmpty() ? tr("Change the parameter…") : tr("Change %1…").arg(QString(name).replace(QLatin1Char('&'), QStringLiteral("&&"))));
        change->setObjectName(QStringLiteral("changeParameter"));
        change->setEnabled(!name.isEmpty());
        change->setToolTip(name.isEmpty() ? tr("The value is not from one parameter") : tr("For all places where it is used"));
        connect(change, &QAction::triggered, this, [this, name] { changeParameter(m_project, name, m_owner, *m_line); });
        auto *uses = menu->addMenu(tr("Show uses"));
        uses->setObjectName(QStringLiteral("showUses"));
        const auto all = otherUses(m_project, bare(m_formula), m_owner, m_field);
        fillWithUses(*uses, m_project, all);
    }
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->popup(at);
}

/** Makes a parameter of the value and uses it here, as one undo step. */
void ValueField::makeParameter() {
    const auto formula = bare(m_formula);
    const auto result = read(m_formula);
    const QPointer<ValueField> here(this);
    const auto made = askForName(m_project, {m_label, formula, atRest(formula, result), result.kind}, *m_line);
    if (!here || !made)
        return;
    use(made->name, made->isThere ? QList<NewParameter>() : QList<NewParameter>{{made->name, formula, result.kind}});
    if (!m_editing && m_problem.isEmpty())
        restore();
}

void ValueField::hideEvent(QHideEvent *event) {
    m_names->hide();
    m_hover->stop();
    QWidget::hideEvent(event);
}

/** Deals with a key; false when the line shall. */
bool ValueField::pressed(int key) {
    if (m_names->pressed(key))
        return true;
    switch (key) {
    case Qt::Key_Return:
    case Qt::Key_Enter: {
        static const auto signal = QMetaMethod::fromSignal(&ValueField::entered);
        const bool heard = isSignalConnected(signal);
        if (!m_edited && !heard)
            return false; // a dialog may take it for its button
        if (accept(true))
            emit entered();
        return true;
    }
    case Qt::Key_Escape:
        if (!m_edited)
            return false;
        restore();
        return true;
    default:
        return false;
    }
}

bool ValueField::eventFilter(QObject *object, QEvent *event) {
    if (object != m_line)
        return QWidget::eventFilter(object, event);
    switch (event->type()) {
    case QEvent::FocusIn:
        m_gotFocus = !m_editing && static_cast<QFocusEvent *>(event)->reason() == Qt::MouseFocusReason;
        startEditing();
        break;
    case QEvent::FocusOut:
        // The text's own menu and another window only borrow the keys.
        if (static_cast<QFocusEvent *>(event)->reason() == Qt::PopupFocusReason ||
            static_cast<QFocusEvent *>(event)->reason() == Qt::ActiveWindowFocusReason) {
            m_names->hide();
            m_hover->stop();
        } else {
            stopEditing();
        }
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
    case QEvent::ContextMenu:
        showMenu(static_cast<QContextMenuEvent *>(event)->globalPos());
        return true;
    case QEvent::Enter:
        if (!m_editing)
            m_hover->begin();
        break;
    case QEvent::ToolTip:
        if (m_line->isReadOnly())
            break;
        showHover();
        return true;
    case QEvent::Leave:
        m_hover->leave();
        break;
    case QEvent::MouseButtonPress:
        m_hover->stop();
        m_fromRest = std::exchange(m_gotFocus, false);
        break;
    case QEvent::MouseButtonDblClick: // on "wall = 2 mm" it is for wall; in the text it chooses a word as ever
        if (const auto name = onlyName(); m_fromRest && !m_edited && m_asks && !name.isEmpty()) {
            QMetaObject::invokeMethod(this, [this, name] { changeParameter(m_project, name, m_owner, *m_line); }, Qt::QueuedConnection);
            return true;
        }
        break;
    default:
        break;
    }
    return QWidget::eventFilter(object, event);
}
