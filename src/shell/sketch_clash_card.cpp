#include "sketch_clash_card.h"

#include "cards.h"
#include "interface_scale.h"
#include "screen_part.h"
#include "sketch_glyphs.h"
#include "theme.h"
#include "translations.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QAction>
#include <QEvent>
#include <QFocusEvent>
#include <QHBoxLayout>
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

/** What the sentence keeps free on the right: the arrow of a menu, as the style draws it. */
int SentenceButton::arrowRoom() const { return menu() ? style()->pixelMetric(QStyle::PM_MenuButtonIndicator, nullptr, this) : 0; }

int SentenceButton::heightForWidth(int width) const {
    const QRect room(0, 0, std::max(1, width - scaled(20) - arrowRoom()), 10000);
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
    style()->drawItemText(&painter, rect().adjusted(aside, 0, -aside - arrowRoom(), 0), Qt::AlignCenter | Qt::TextWordWrap, palette(), isEnabled(), text(),
                          QPalette::ButtonText);
}

SketchClashCard::SketchClashCard(SketchRules &rules, QWidget &view, bool needsWindow)
    : FloatingCard(view, needsWindow, Edge::Line), m_rules(rules), m_title(new QLabel(tr("These rules disagree"))), m_why(new QLabel), m_new(new SentenceButton),
      m_old(new SentenceButton), m_measure(new SentenceButton), m_others(new SentenceButton),
      m_menu(new QMenu(m_others)) {
    m_looking = quietLabel({}, true);
    m_looking->setWordWrap(true);
    nameScreenPart(*this, QLatin1StringView("DLG-SKETCH-03"), m_title->text());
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
    showsWordsFrom(*m_new, WordsFrom::core);
    showsWordsFrom(*m_old, WordsFrom::core);
    showsWordsFrom(*m_measure, WordsFrom::core);
    m_others->setObjectName(QStringLiteral("DLG-SKETCH-03.E6"));
    m_others->setText(tr("Remove another rule instead")); // in two lines when the letters are wide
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
    showsWordsFrom(*m_why, WordsFrom::core);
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

/** The shown ones, in the order in which they are read. */
QList<QAbstractButton *> SketchClashCard::buttons() const {
    QList<QAbstractButton *> shown;
    for (auto *button : {static_cast<QPushButton *>(m_new), m_others, static_cast<QPushButton *>(m_old), static_cast<QPushButton *>(m_measure)})
        if (!button->isHidden())
            shown << button;
    return shown;
}

QColor SketchClashCard::lineColour() const { return wrongColour(palette()); }

/** Previews the first way while the pointer or the focus is on it; the arrow keys are the card's. */
bool SketchClashCard::eventFilter(QObject *watched, QEvent *event) {
    const bool isReached = event->type() == QEvent::FocusIn && static_cast<QFocusEvent *>(event)->reason() != Qt::OtherFocusReason;
    if (event->type() == QEvent::Enter || isReached)
        emit previewed(watched == m_new ? 0 : -1);
    if (event->type() == QEvent::Leave)
        emit previewed(-1);
    return FloatingCard::eventFilter(watched, event);
}

void SketchClashCard::changeEvent(QEvent *event) {
    FloatingCard::changeEvent(event);
    if (event->type() == QEvent::PaletteChange)
        write();
}
