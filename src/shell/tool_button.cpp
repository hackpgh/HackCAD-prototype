#include "tool_button.h"

#include "interface_scale.h"
#include "pictures.h"
#include "theme.h"
#include "tool_words.h"

#include <QAccessible>
#include <QAccessibleWidget>
#include <QAction>
#include <QActionEvent>
#include <QFontMetrics>
#include <QIcon>
#include <QKeyEvent>
#include <QKeySequence>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QStyleOptionToolButton>
#include <QStylePainter>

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

constexpr int PAD = 4;  ///< Above and below what a card shows.
constexpr int SIDE = 6; ///< Left and right of it.
constexpr int SPACE = 2; ///< Between the picture and the name.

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

void ToolButton::setCard(bool card) {
    if (std::exchange(m_card, card) == card)
        return;
    updateGeometry();
    update();
}

QString ToolButton::tool() const {
    const auto *action = defaultAction();
    const auto name = action ? action->objectName() : QString();
    return name.startsWith(QLatin1String("tool-")) ? name.mid(5) : QString();
}

QString ToolButton::picture() const { return wordsOf(tool()).picture; }

QString ToolButton::brief() const { return wordsOf(tool()).brief; }

/** Tells screen readers what the tool does and the key that starts it, as the card shows them, also while it shows only the name. */
void ToolButton::tellWords() {
    if (tool().isEmpty())
        return;
    auto described = brief();
    if (const auto key = defaultAction()->shortcut(); !key.isEmpty())
        described += QStringLiteral(" · ") + key.toString(QKeySequence::NativeText);
    if (accessibleDescription() != described)
        setAccessibleDescription(described);
}

void ToolButton::actionEvent(QActionEvent *event) {
    QToolButton::actionEvent(event);
    tellWords();
}

/** The part of the button for the card, without the arrow of a menu. */
QRect ToolButton::content() const {
    QStyleOptionToolButton option;
    initStyleOption(&option);
    return style()->subControlRect(QStyle::CC_ToolButton, &option, QStyle::SC_ToolButton, this);
}

QRect ToolButton::pictureRect() const {
    const auto size = scaled(PICTURE);
    const auto box = content();
    return {QPoint(box.left() + (box.width() - size.width()) / 2, box.top() + scaled(PAD)), size};
}

int cardHeight(const QFontMetrics &name, const QFontMetrics &brief) {
    return 2 * scaled(PAD) + scaled(ToolButton::PICTURE.height()) + scaled(SPACE) + name.height() + brief.height() + brief.lineSpacing();
}

QSize ToolButton::sizeHint() const {
    if (!m_card)
        return QToolButton::sizeHint();
    const auto words = brief();
    const auto measured = font().toString() + QChar(1) + QString::number(scaled(1000)) + QChar(1) + text() + QChar(1) + words
                          + QChar(1) + QString::number(int(popupMode()));
    if (measured == m_measured) // a row of cards is arranged often, as the window or the selection changes
        return m_cardSize;
    const QFontMetrics notes(smallFont(font()));
    // As wide as the picture and the name, and wider where the description would need a third line.
    int wide = std::max(scaled(PICTURE.width() + 16), fontMetrics().size(Qt::TextShowMnemonic, text()).width());
    while (wide < scaled(200)
           && notes.boundingRect(QRect(0, 0, wide, scaled(200)), Qt::TextWordWrap, words).height() > notes.height() + notes.lineSpacing())
        wide += scaled(4);
    QStyleOptionToolButton option;
    initStyleOption(&option);
    if (popupMode() == MenuButtonPopup)
        wide += style()->pixelMetric(QStyle::PM_MenuButtonIndicator, &option, this);
    m_measured = measured;
    m_cardSize = {wide + 2 * scaled(SIDE), cardHeight(fontMetrics(), notes)};
    return m_cardSize;
}

void ToolButton::paintEvent(QPaintEvent *event) {
    if (!m_card)
        return QToolButton::paintEvent(event);
    QStylePainter painter(this);
    QStyleOptionToolButton option;
    initStyleOption(&option);
    const auto colour = option.palette.color(QPalette::ButtonText);
    option.text.clear();
    option.icon = QIcon();
    painter.drawComplexControl(QStyle::CC_ToolButton, option);

    const auto place = pictureRect();
    // A tool that cannot be used now keeps its picture as it is, with outlines that can be seen; its name in grey says it.
    drawToolPicture(painter, place, picture(), defaultAction() ? defaultAction()->iconText() : text());

    const auto box = content();
    const QRect name(box.left(), place.bottom() + 1 + scaled(SPACE), box.width(), fontMetrics().height());
    painter.setPen(colour);
    painter.drawText(name, Qt::AlignHCenter | Qt::AlignTop | Qt::TextShowMnemonic, text());
    painter.setFont(smallFont(font()));
    painter.setPen(palette().color(QPalette::Active, QPalette::PlaceholderText));
    painter.drawText(QRect(box.left() + scaled(SIDE), name.bottom() + 1, box.width() - 2 * scaled(SIDE), box.bottom() - name.bottom()),
                     Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap, brief());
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
