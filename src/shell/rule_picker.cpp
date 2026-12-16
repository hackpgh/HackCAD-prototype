#include "rule_picker.h"

#include "interface_scale.h"
#include "screen_part.h"
#include "sketch_glyphs.h"
#include "sketch_rule_kinds.h"
#include "theme.h"

#include <QEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QScreen>
#include <QStyleOptionButton>
#include <QStylePainter>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

namespace {

constexpr int AROUND = 8, GLYPH = 18; ///< Of a row, at 100 %.

/** A row: the sign of the rule, its name and its key, and under them what it does. */
class RuleButton : public QPushButton {
public:
    explicit RuleButton(const RuleKind &kind) : QPushButton(kind.name), m_kind(kind), m_key(kind.key.toString(QKeySequence::NativeText)) {
        setObjectName(QLatin1String("rule-") + kind.id);
        setAccessibleName(QStringList{kind.name, m_key, kind.does}.join(QStringLiteral(", ")).replace(QStringLiteral(", , "), QStringLiteral(", ")));
        setAutoDefault(true); // Enter picks it
        setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
        whenScaled(*this, [this] { updateGeometry(); });
    }

    QSize sizeHint() const override {
        const QFontMetrics small(smallFont(font()));
        const int first = fontMetrics().horizontalAdvance(m_kind.name) + scaled(3 * AROUND) + fontMetrics().horizontalAdvance(m_key);
        return {left() + std::max(first, small.horizontalAdvance(m_kind.does)) + scaled(AROUND) + 2,
                fontMetrics().height() + small.height() + scaled(10)};
    }
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent *) override {
        QStylePainter painter(this);
        QStyleOptionButton option;
        initStyleOption(&option);
        option.text.clear();
        painter.drawControl(QStyle::CE_PushButton, option);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen(palette().color(QPalette::ButtonText), 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.save();
        painter.translate(scaled(AROUND), (height() - scaled(GLYPH)) / 2.0);
        painter.scale(scaled(1.0), scaled(1.0));
        drawRule(painter, m_kind.id);
        painter.restore();
        const auto room = rect().adjusted(left(), scaled(5), -scaled(AROUND), -scaled(5));
        painter.setPen(palette().color(QPalette::ButtonText));
        painter.drawText(room, Qt::AlignLeft | Qt::AlignTop, m_kind.name);
        painter.drawText(room, Qt::AlignRight | Qt::AlignTop, m_key);
        painter.setFont(smallFont(font()));
        painter.drawText(room, Qt::AlignLeft | Qt::AlignBottom, m_kind.does);
    }

private:
    static int left() { return scaled(2 * AROUND + GLYPH); }

    RuleKind m_kind;
    QString m_key;
};

} // namespace

RulePicker::RulePicker(const QStringList &rules, bool holdsAlready, QWidget *parent) : QFrame(parent, Qt::Popup), m_rules(rules) {
    nameScreenPart(*this, QLatin1StringView("DLG-SKETCH-02"), tr("Rules that fit"));
    setAttribute(Qt::WA_DeleteOnClose);
    setFrameShape(QFrame::StyledPanel);
    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 10);
    setScaledSpacing(*layout, 4);
    if (rules.isEmpty() || rules == QStringList{QStringLiteral("construction")}) { // DLG-SKETCH-02.S2; that one is no rule and fits always
        const auto title = holdsAlready ? tr("These items keep to every rule that fits") : tr("Nothing fits these items");
        auto *none = new QLabel(title + QLatin1Char('\n') + tr("Select two lines, or a point and a line"));
        none->setObjectName(QStringLiteral("nothingFits"));
        layout->addWidget(none);
        setAccessibleDescription(none->text());
        setFocusPolicy(Qt::StrongFocus); // which takes Esc
    }
    if (!rules.isEmpty()) {
        auto *list = new QWidget;
        nameScreenPart(*list, QLatin1StringView("DLG-SKETCH-02.E1"), tr("%n rule(s) fit", nullptr, int(rules.size())));
        auto *rows = new QVBoxLayout(list);
        rows->setContentsMargins(0, 0, 0, 0);
        setScaledSpacing(*rows, 4);
        for (const auto &rule : rules) {
            auto *button = new RuleButton(ruleKind(rule));
            button->installEventFilter(this);
            connect(button, &QPushButton::clicked, this, [this, rule] {
                close();
                emit chosen(rule); // it is deleted only later
            });
            m_buttons << button;
            rows->addWidget(button);
        }
        layout->addWidget(list);
        if (accessibleDescription().isEmpty())
            setAccessibleDescription(list->accessibleName());
    }
    setScaledMinimumWidth(*this, 270);
    fitWhenScaled(*this, [this] { return naturalSize(*this); });
}

void RulePicker::openAt(const QPoint &point) {
    adjustSize();
    const auto room = parentWidget()->screen()->availableGeometry();
    QPoint at = point + QPoint(scaled(14), scaled(14));
    if (at.x() + width() > room.right()) // on the other side rather than over the point
        at.setX(point.x() - scaled(14) - width());
    at.setX(std::max(at.x(), room.left()));
    at.setY(std::max(room.top(), std::min(at.y(), room.bottom() - height())));
    move(at);
    show();
    if (m_buttons.isEmpty())
        setFocus(Qt::PopupFocusReason);
    else
        m_buttons.first()->setFocus(Qt::PopupFocusReason);
}

bool RulePicker::eventFilter(QObject *object, QEvent *event) {
    const auto i = std::find(m_buttons.cbegin(), m_buttons.cend(), object) - m_buttons.cbegin();
    if (i >= m_buttons.size())
        return QFrame::eventFilter(object, event);
    if (event->type() == QEvent::KeyPress) { // a Mac leaves buttons out when the arrow keys look for the next control
        const auto &press = *static_cast<QKeyEvent *>(event);
        const int key = press.key();
        const int by = key == Qt::Key_Down || key == Qt::Key_Right ? 1 : key == Qt::Key_Up || key == Qt::Key_Left ? -1 : 0;
        if (by != 0) {
            m_buttons[(i + by + m_buttons.size()) % m_buttons.size()]->setFocus(Qt::TabFocusReason);
            return true;
        }
        const auto typed = press.text().trimmed();
        if (!typed.isEmpty() && typed.front().isLetter()) { // the next one that begins with it
            for (qsizetype step = 1; step <= m_buttons.size(); ++step)
                if (auto *button = m_buttons[(i + step) % m_buttons.size()]; button->text().startsWith(typed, Qt::CaseInsensitive)) {
                    button->setFocus(Qt::TabFocusReason);
                    break;
                }
            return true;
        }
    }
    if (event->type() == QEvent::Enter) // so that Enter picks what is seen
        m_buttons[i]->setFocus(Qt::MouseFocusReason);
    if (event->type() == QEvent::FocusIn)
        emit previewed(m_rules[i]);
    return QFrame::eventFilter(object, event);
}

void RulePicker::hideEvent(QHideEvent *event) {
    QFrame::hideEvent(event);
    emit closed();
}
