#include "sketch_clash_card.h"

#include "cards.h"
#include "interface_scale.h"
#include "screen_part.h"
#include "sketch_glyphs.h"
#include "theme.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QAction>
#include <QEvent>
#include <QFocusEvent>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMenu>
#include <QPainter>
#include <QPen>
#include <QStyle>
#include <QStyleOptionButton>
#include <QStylePainter>
#include <QVBoxLayout>

#include <algorithm>

namespace {

constexpr int WIDTH = 350; ///< Of the card, as in the mockup.

QString capital(const QString &text) { return text.left(1).toUpper() + text.mid(1); }

/** The warning triangle before the title. */
class Triangle : public QWidget {
public:
    Triangle() { setScaledFixedSize(*this, {18, 18}); }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.scale(width() / 18.0, height() / 18.0);
        painter.setPen(QPen(wrongColour(palette()), 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        drawRule(painter, QStringLiteral("warning"));
    }
};

} // namespace

SentenceButton::SentenceButton() {
    setAutoDefault(true); // Enter presses it
    auto policy = QSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
    policy.setHeightForWidth(true);
    setSizePolicy(policy);
}

int SentenceButton::heightForWidth(int width) const {
    const QRect room(0, 0, std::max(1, width - scaled(20)), 10000);
    return std::max(fontMetrics().boundingRect(room, Qt::AlignCenter | Qt::TextWordWrap, text()).height() + scaled(10), scaled(26));
}

QSize SentenceButton::sizeHint() const { return {scaled(100), heightForWidth(std::max(width(), scaled(100)))}; }
QSize SentenceButton::minimumSizeHint() const { return {scaled(100), scaled(26)}; }

/** The layout keeps the heights that it asked for, and a button does not tell it of another font. */
void SentenceButton::changeEvent(QEvent *event) {
    QPushButton::changeEvent(event);
    if (event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange)
        updateGeometry();
}

void SentenceButton::paintEvent(QPaintEvent *) {
    QStylePainter painter(this);
    QStyleOptionButton option;
    initStyleOption(&option);
    option.text.clear();
    painter.drawControl(QStyle::CE_PushButton, option);
    const int aside = scaled(10);
    style()->drawItemText(&painter, rect().adjusted(aside, 0, -aside, 0), Qt::AlignCenter | Qt::TextWordWrap, palette(), isEnabled(), text(),
                          QPalette::ButtonText);
}

SketchClashCard::SketchClashCard(SketchRules &rules, QWidget &view, bool needsWindow)
    : QFrame(&view), m_rules(rules), m_title(new QLabel(tr("These rules disagree"))), m_why(new QLabel), m_new(new SentenceButton),
      m_old(new SentenceButton), m_measure(new SentenceButton), m_others(new QPushButton(tr("Remove another rule instead"))),
      m_menu(new QMenu(m_others)) {
    m_looking = quietLabel({}, true);
    m_looking->setWordWrap(true);
    nameScreenPart(*this, QLatin1StringView("DLG-SKETCH-03"), m_title->text());
    if (needsWindow) {
        setAttribute(Qt::WA_DontCreateNativeAncestors);
        setAttribute(Qt::WA_NativeWindow);
    }
    setBackgroundRole(QPalette::Base);
    setAutoFillBackground(true);
    setCursor(Qt::ArrowCursor);
    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 12, 10, 12, 12);
    setScaledSpacing(*layout, 8);
    auto *top = new QHBoxLayout;
    setScaledSpacing(*top, 6);
    top->addWidget(new Triangle);
    top->addWidget(m_title, 1);
    layout->addLayout(top);
    nameScreenPart(*m_title, QLatin1StringView("DLG-SKETCH-03.E1"), m_title->text());
    whenScaled(*this, [this] {
        auto bold = font();
        bold.setBold(true);
        m_title->setFont(bold);
    });
    m_why->setWordWrap(true);
    m_why->setTextFormat(Qt::RichText);
    m_why->setTextInteractionFlags(Qt::LinksAccessibleByMouse);
    layout->addWidget(m_why);
    m_new->setObjectName(QStringLiteral("DLG-SKETCH-03.E3"));
    m_old->setObjectName(QStringLiteral("DLG-SKETCH-03.E4"));
    m_measure->setObjectName(QStringLiteral("DLG-SKETCH-03.E5"));
    m_others->setObjectName(QStringLiteral("DLG-SKETCH-03.E6"));
    m_others->setAutoDefault(true);
    m_others->setMenu(m_menu);
    m_menu->setObjectName(QStringLiteral("otherWaysMenu"));
    for (auto *button : {static_cast<QPushButton *>(m_new), m_others, static_cast<QPushButton *>(m_old), static_cast<QPushButton *>(m_measure)}) {
        button->installEventFilter(this);
        layout->addWidget(button);
        if (button == m_new)
            layout->addWidget(m_looking); // where the other ways come
    }
    makeRoomToHit(*this);
    connect(m_why, &QLabel::linkHovered, this, [this](const QString &rule) {
        const auto *row = m_rules.row(rule);
        m_rules.light(row ? row->id() : QString());
    });
    connect(m_new, &QPushButton::clicked, this, [this] { m_rules.keepNew(0); });
    connect(m_old, &QPushButton::clicked, this, [this] { m_rules.keepOld(); });
    connect(m_measure, &QPushButton::clicked, this, [this] { m_rules.makeReference(); });
    connect(m_menu, &QMenu::hovered, this, [this](const QAction *action) { emit previewed(action->data().toInt()); });
    connect(m_menu, &QMenu::triggered, this, [this](const QAction *action) { m_rules.keepNew(action->data().toInt()); });
    connect(m_menu, &QMenu::aboutToHide, this, [this] { emit previewed(-1); });
    hide();
}

void SketchClashCard::read() {
    const auto &question = m_rules.question();
    if (!question)
        return;
    m_new->setText(question->ways.first().text);
    m_old->setText(question->old);
    m_measure->setText(question->measure);
    m_measure->setVisible(!question->measure.isEmpty());
    readWays();
    write();
}

void SketchClashCard::readWays() {
    const auto &question = m_rules.question();
    if (!question)
        return;
    m_others->setVisible(question->ways.size() > 1);
    m_menu->clear();
    for (qsizetype i = 1; i < question->ways.size(); ++i)
        m_menu->addAction(capital(question->ways[i].removes).replace(u'&', QStringLiteral("&&")))->setData(int(i));
    const auto looking = question->looking ? tr("Looking for other ways…") : tr("No other rule can go instead");
    m_looking->setText(looking);
    nameScreenPart(*m_looking, QLatin1StringView("DLG-SKETCH-03.E7"), looking);
    m_looking->setVisible(question->looking || question->ways.size() == 1);
}

/** Writes the sentence, with each rule that it names as something to point at. */
void SketchClashCard::write() {
    const auto &question = m_rules.question();
    if (!question)
        return;
    QString text, spoken;
    for (const auto &piece : question->said) {
        spoken += piece.text;
        const auto safe = piece.text.toHtmlEscaped();
        text += piece.rules.isEmpty() ? safe
                                      : QStringLiteral("<a href=\"%1\" style=\"color:%2\">%3</a>")
                                            .arg(piece.rules.first().toHtmlEscaped(), wrongColour(palette()).name(), safe);
    }
    m_why->setText(text);
    nameScreenPart(*m_why, QLatin1StringView("DLG-SKETCH-03.E2"), spoken);
}

QSize SketchClashCard::sizeIn(const QSize &room) {
    const int most = std::max(1, room.width() - scaled(16));
    int width = std::min(scaled(WIDTH), most);
    for (auto *one : findChildren<QLayout *>()) // the line of the title too, which nobody tells of another font
        one->invalidate();
    while (width < most && layout()->totalHeightForWidth(width) > room.height()) // wider, when the texts are long and the view is low
        width = std::min(most, width + scaled(50));
    return {width, std::min(layout()->totalHeightForWidth(width), room.height())};
}

void SketchClashCard::enter() {
    m_old->setFocus(Qt::OtherFocusReason);
    QAccessibleAnnouncementEvent event(this, tr("%1. %2").arg(m_title->text(), m_why->accessibleName()));
    QAccessible::updateAccessibility(&event);
}

bool SketchClashCard::isEntered() const {
    const auto *focus = window()->focusWidget();
    return focus && isAncestorOf(focus);
}

QList<QPushButton *> SketchClashCard::buttons() const {
    QList<QPushButton *> shown;
    for (auto *button : {static_cast<QPushButton *>(m_new), m_others, static_cast<QPushButton *>(m_old), static_cast<QPushButton *>(m_measure)})
        if (!button->isHidden())
            shown << button;
    return shown;
}

/** Moves the focus; a Mac leaves buttons out when Tab and the arrow keys look for the next control. */
void SketchClashCard::step(int by) {
    const auto all = buttons();
    const auto i = std::find_if(all.begin(), all.end(), [this](const QPushButton *button) { return window()->focusWidget() == button; }) - all.begin();
    all[i == all.size() ? 0 : (i + by + all.size()) % all.size()]->setFocus(Qt::TabFocusReason);
}

bool SketchClashCard::focusNextPrevChild(bool next) {
    step(next ? 1 : -1);
    return true;
}

bool SketchClashCard::eventFilter(QObject *watched, QEvent *event) {
    if (event->type() == QEvent::KeyPress) {
        const int key = static_cast<QKeyEvent *>(event)->key();
        const int by = key == Qt::Key_Down || key == Qt::Key_Right ? 1 : key == Qt::Key_Up || key == Qt::Key_Left ? -1 : 0;
        if (by != 0) {
            step(by);
            return true;
        }
    }
    const bool isReached = event->type() == QEvent::FocusIn && static_cast<QFocusEvent *>(event)->reason() != Qt::OtherFocusReason;
    if (event->type() == QEvent::Enter || isReached)
        emit previewed(watched == m_new ? 0 : -1);
    if (event->type() == QEvent::Leave)
        emit previewed(-1);
    return QFrame::eventFilter(watched, event);
}

void SketchClashCard::changeEvent(QEvent *event) {
    QFrame::changeEvent(event);
    if (event->type() == QEvent::PaletteChange)
        write();
}

void SketchClashCard::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    const int wide = scaled(2);
    painter.setPen(QPen(wrongColour(palette()), wide, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin));
    painter.drawRect(QRectF(rect()).adjusted(wide / 2.0, wide / 2.0, -wide / 2.0, -wide / 2.0));
}
