#include "tool_button.h"

#include "interface_scale.h"

#include <QAccessible>
#include <QAccessibleWidget>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QStyleOptionToolButton>

#include <algorithm>
#include <utility>

namespace {

/** Tells screen readers whether the group of a header is open, which a button of Qt has no state for. */
class AccessibleHeader : public QAccessibleWidget {
public:
    explicit AccessibleHeader(GroupHeader *header) : QAccessibleWidget(header, QAccessible::Button), m_header(header) {}

    QAccessible::State state() const override {
        auto state = QAccessibleWidget::state();
        state.expandable = true;
        state.expanded = !m_header->isShrunk();
        state.collapsed = m_header->isShrunk();
        return state;
    }
    QStringList actionNames() const override { return QStringList{pressAction()} + QAccessibleWidget::actionNames(); }
    void doAction(const QString &name) override {
        if (name == pressAction())
            m_header->click();
        else
            QAccessibleWidget::doAction(name);
    }

private:
    GroupHeader *m_header;
};

QAccessibleInterface *accessibleHeader(const QString &, QObject *object) {
    auto *header = qobject_cast<GroupHeader *>(object);
    return header ? new AccessibleHeader(header) : nullptr;
}

/** A text for a button, where a single & would underline the next letter. */
QString plain(QString text) { return text.replace(QLatin1Char('&'), QLatin1String("&&")); }

} // namespace

ToolButton::ToolButton(QWidget *parent) : QToolButton(parent) {
    setAutoRaise(true);
    setToolButtonStyle(Qt::ToolButtonTextOnly);
    setFocusPolicy(Qt::TabFocus); // a click leaves the focus where the member works
}

void ToolButton::setMarked(bool marked) {
    if (std::exchange(m_marked, marked) != marked)
        update();
}

void ToolButton::initStyleOption(QStyleOptionToolButton *option) const {
    QToolButton::initStyleOption(option);
    option->features &= ~QStyleOptionToolButton::ToolButtonFeatures(QStyleOptionToolButton::HasMenu); // "More ▾" has its own arrow
    if (isEnabled() && !m_marked)
        return;
    option->palette.setColor(QPalette::ButtonText, option->palette.color(QPalette::Active, QPalette::PlaceholderText));
    option->state &= ~QStyle::State_MouseOver;
    if (!isDown() && !isChecked())
        option->state &= ~QStyle::State_Raised;
}

GroupHeader::GroupHeader(const QString &group, qsizetype tools, QWidget *parent) : ToolButton(parent), m_group(group), m_tools(tools) {
    static const bool known = [] {
        QAccessible::installFactory(accessibleHeader);
        return true;
    }();
    Q_UNUSED(known)
    setText(plain(fullText()));
    describe();
    connect(this, &QToolButton::clicked, this, [this] { emit toggled(std::exchange(m_alone, false)); });
}

void GroupHeader::setShrunk(bool shrunk) {
    if (std::exchange(m_shrunk, shrunk) == shrunk)
        return;
    setText(plain(fullText()));
    describe();
    QAccessible::State changed;
    changed.expanded = changed.collapsed = true;
    QAccessibleStateChangeEvent event(this, changed);
    QAccessible::updateAccessibility(&event);
}

/** Sets the name for screen readers, and the tooltip. */
void GroupHeader::describe() {
    const auto tools = m_tools == 1 ? tr("1 tool") : tr("%1 tools").arg(m_tools);
    setAccessibleName((m_shrunk ? tr("%1 tools, shrunk, %2") : tr("%1 tools, open, %2")).arg(m_group, tools));
#ifdef Q_OS_MACOS
    const auto key = tr("Option");
#else
    const auto key = tr("Alt");
#endif
    setToolTip((m_shrunk ? tr("%1, %2 · Click to show them, %3+click to show only these")
                         : tr("%1, %2 · Click to shrink them to this button, %3+click to shrink the other groups"))
                   .arg(m_group, tools, key));
}

QString GroupHeader::fullText() const { return m_shrunk ? tr("▸ %1 · %2").arg(m_group, QString::number(m_tools)) : tr("▾ %1").arg(m_group); }

int GroupHeader::widthWith(const QString &text) const {
    const auto wide = [this](const QString &shown) { return fontMetrics().size(Qt::TextShowMnemonic, shown).width(); };
    return sizeHint().width() - wide(this->text()) + wide(plain(text));
}

int GroupHeader::fullWidth() const { return widthWith(fullText()); }

int GroupHeader::readableWidth() const { return std::min(fullWidth(), widthWith(QStringLiteral("▸ Woodwo… · 4"))); }

int GroupHeader::smallestWidth() const {
    return std::min(fullWidth(), widthWith(interfaceScale() > 1 ? QStringLiteral("M…") : QStringLiteral("▾ M…"))); // less, so that the window fits the screen
}

void GroupHeader::fitInto(int width) {
    const auto full = fullText();
    auto fitting = full;
    const auto letters = fontMetrics();
    // Both the width of the text and that of the letters are rounded, so the first try can be a pixel too wide.
    for (int less = widthWith(full) - width; less > 0 && widthWith(fitting) > width && fitting != QStringLiteral("…"); ++less) {
        // First the name gets shorter, so that the number stays; when hardly a letter would be left, the number goes too.
        const auto name = letters.elidedText(m_group, Qt::ElideRight, letters.horizontalAdvance(m_group) - less);
        fitting = name.size() > 3 ? QString(full).replace(m_group, name)
                                  : letters.elidedText(full, Qt::ElideRight, std::max(0, letters.horizontalAdvance(full) - less));
        if (fitting.isEmpty())
            fitting = QStringLiteral("…");
    }
    if (plain(fitting) != text())
        setText(plain(fitting));
}

void GroupHeader::mouseReleaseEvent(QMouseEvent *event) {
    m_alone = event->modifiers().testFlag(Qt::AltModifier);
    ToolButton::mouseReleaseEvent(event);
    m_alone = false; // also when the pointer had left the button
}

void GroupHeader::keyPressEvent(QKeyEvent *event) {
    if (event->key() != Qt::Key_Return && event->key() != Qt::Key_Enter)
        return ToolButton::keyPressEvent(event);
    if (event->isAutoRepeat())
        return;
    m_alone = event->modifiers().testFlag(Qt::AltModifier); // the same for those who do not use a mouse
    click();
}
