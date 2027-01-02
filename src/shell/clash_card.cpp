#include "clash_card.h"

#include "cards.h"
#include "empty_menu.h"
#include "interface_scale.h"
#include "screen_part.h"
#include "sketch_glyphs.h"
#include "theme.h"
#include "translations.h"
#include "wrapped_label.h"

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
#include <QVBoxLayout>

#include <algorithm>

namespace {

constexpr int WIDTH = 350; ///< Of the card, as in the mockup.
constexpr int LINES = 12;  ///< Of a plain sentence at most.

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

ClashCard::ClashCard(QWidget &view, bool needsWindow)
    : FloatingCard(view, needsWindow, Edge::Line), m_title(new QLabel(tr("These rules disagree"))), m_why(new QLabel), m_plain(new WrappedLabel), m_new(new SentenceButton),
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
    layout->addWidget(m_plain);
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
    connect(m_why, &QLabel::linkHovered, this, &ClashCard::pointedAt);
    connect(m_new, &QPushButton::clicked, this, [this] { emit wayKept(0); });
    connect(m_old, &QPushButton::clicked, this, &ClashCard::oldKept);
    connect(m_measure, &QPushButton::clicked, this, &ClashCard::measureWanted);
    connect(m_menu, &QMenu::hovered, this, [this](const QAction *action) { emit previewed(action->data().toInt()); });
    connect(m_menu, &QMenu::triggered, this, [this](const QAction *action) { emit wayKept(action->data().toInt()); });
    connect(m_menu, &QMenu::aboutToHide, this, [this] { emit previewed(-1); });
    hide();
}

void ClashCard::ask(const ClashQuestion &question) {
    m_question = question;
    m_new->setVisible(!question.ways.isEmpty());
    m_new->setText(question.ways.isEmpty() ? QString() : question.ways.first().text);
    m_old->setText(question.old);
    m_measure->setText(question.measure);
    m_measure->setVisible(!question.measure.isEmpty());
    showWays();
    write();
}

void ClashCard::askWays(const ClashQuestion &question) {
    m_question = question;
    showWays();
}

void ClashCard::showWays() {
    m_others->setVisible(m_question.ways.size() > 1);
    emptyMenu(*m_menu);
    for (qsizetype i = 1; i < m_question.ways.size(); ++i)
        m_menu->addAction(capital(m_question.ways[i].removes).replace(u'&', QStringLiteral("&&")))->setData(int(i));
    const auto looking = m_question.looking ? tr("Looking for other ways…") : tr("No other rule can go instead");
    m_looking->setText(looking);
    nameScreenPart(*m_looking, QLatin1StringView("DLG-SKETCH-03.E7"), looking);
    m_looking->setVisible(m_question.looking || m_question.ways.size() == 1);
}

/** Writes the sentence, with each rule that it names as something to point at. */
void ClashCard::write() {
    QString text, spoken;
    for (const auto &piece : m_question.said) {
        spoken += piece.text;
        const auto safe = piece.text.toHtmlEscaped();
        text += piece.rules.isEmpty() ? safe
                                      : QStringLiteral("<a href=\"%1\" style=\"color:%2\">%3</a>")
                                            .arg(piece.rules.first().toHtmlEscaped(), wrongColour(palette()).name(), safe);
    }
    const bool isPlain = std::ranges::all_of(m_question.said, [](const auto &piece) { return piece.rules.isEmpty(); });
    m_why->setText(isPlain ? QString() : text);
    m_why->setHidden(isPlain);
    m_plain->showText(isPlain ? spoken : QString());
    auto *shown = isPlain ? m_plain : m_why;
    (isPlain ? m_why : m_plain)->setObjectName({});
    nameScreenPart(*shown, QLatin1StringView("DLG-SKETCH-03.E2"), spoken);
    showsWordsFrom(*shown, WordsFrom::core);
}

QSize ClashCard::sizeIn(const QSize &room) {
    const int most = std::max(1, room.width() - scaled(16));
    int width = std::min(scaled(WIDTH), most);
    const auto height = [&] {
        for (auto *one : findChildren<QLayout *>()) // the line of the title too, which nobody tells of another font
            one->invalidate();
        return layout()->totalHeightForWidth(width);
    };
    m_plain->setMostLines(LINES);
    for (int lines = LINES; lines > 1 && !m_plain->isHidden() && height() > room.height();) // before it covers more of the view
        m_plain->setMostLines(--lines);
    while (width < most && height() > room.height()) // wider, when the texts are long and the view is low
        width = std::min(most, width + scaled(50));
    return {width, std::min(height(), room.height())};
}

void ClashCard::enter() {
    m_old->setFocus(Qt::OtherFocusReason);
    QAccessibleAnnouncementEvent event(this, tr("%1. %2").arg(m_title->text(), (m_plain->isHidden() ? m_why : m_plain)->accessibleName()));
    QAccessible::updateAccessibility(&event);
}

/** The shown ones, in the order in which they are read. */
QList<QAbstractButton *> ClashCard::buttons() const {
    QList<QAbstractButton *> shown;
    for (auto *button : {static_cast<QPushButton *>(m_new), m_others, static_cast<QPushButton *>(m_old), static_cast<QPushButton *>(m_measure)})
        if (!button->isHidden())
            shown << button;
    return shown;
}

QColor ClashCard::lineColour() const { return wrongColour(palette()); }

/** Previews the first way while the pointer or the focus is on it; the arrow keys are the card's. */
bool ClashCard::eventFilter(QObject *watched, QEvent *event) {
    const bool isReached = event->type() == QEvent::FocusIn && static_cast<QFocusEvent *>(event)->reason() != Qt::OtherFocusReason;
    if (event->type() == QEvent::Enter || isReached)
        emit previewed(watched == m_new ? 0 : -1);
    if (event->type() == QEvent::Leave)
        emit previewed(-1);
    return FloatingCard::eventFilter(watched, event);
}

void ClashCard::changeEvent(QEvent *event) {
    FloatingCard::changeEvent(event);
    if (event->type() == QEvent::PaletteChange)
        write();
}
