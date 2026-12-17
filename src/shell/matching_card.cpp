#include "matching_card.h"

#include "interface_scale.h"
#include "theme.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QPalette>
#include <QPushButton>
#include <QVBoxLayout>

#include <algorithm>

namespace {

constexpr int GAP = 16; ///< From the pointer to the card, so that it does not hide what was clicked.

} // namespace

MatchingCard::MatchingCard(QWidget &view, bool needsWindow)
    : FloatingCard(view, needsWindow, Edge::Line), m_question(new QLabel), m_yes(new QPushButton(tr("Yes"))), m_no(new QPushButton(tr("No"))) {
    setObjectName(QStringLiteral("matchingCard")); // SCR-MODEL-05 S5: the screens test names E clauses only
    setAccessibleName(tr("Matching regions"));
    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 10, 8, 10, 8);
    setScaledSpacing(*layout, 6);
    layout->addWidget(m_question);
    auto *row = new QHBoxLayout;
    setScaledSpacing(*row, 6);
    row->addStretch(1);
    row->addWidget(m_no);
    row->addWidget(m_yes);
    layout->addLayout(row);
    m_yes->setObjectName(QStringLiteral("matchingYes"));
    m_no->setObjectName(QStringLiteral("matchingNo"));
    for (auto *button : {m_no, m_yes}) {
        button->setAutoDefault(true);
        button->installEventFilter(this);
    }
    connect(m_yes, &QPushButton::clicked, this, [this] {
        const auto regions = m_regions;
        close();
        emit accepted(regions);
    });
    connect(m_no, &QPushButton::clicked, this, &MatchingCard::close);
    hide();
}

void MatchingCard::ask(const QStringList &regions, const QPoint &at) {
    m_regions = regions;
    m_question->setText(regions.size() == 1 ? tr("Select the matching one too?") : tr("Select all %1 matching regions?").arg(regions.size()));
    m_question->setAccessibleName(m_question->text());
    adjustSize();
    const auto *view = parentWidget();
    const int edge = scaled(8);
    QPoint place = at + QPoint(scaled(GAP), scaled(GAP));
    place.setX(std::clamp(place.x(), edge, std::max(edge, view->width() - width() - edge)));
    place.setY(std::clamp(place.y(), edge, std::max(edge, view->height() - height() - edge)));
    move(place);
    show();
    raise();
    QAccessibleAnnouncementEvent event(this, m_question->text());
    QAccessible::updateAccessibility(&event);
}

void MatchingCard::close() {
    m_regions.clear();
    hide();
}

QList<QAbstractButton *> MatchingCard::buttons() const { return {m_no, m_yes}; }

QColor MatchingCard::lineColour() const { return viewColours(palette()).accent; }
