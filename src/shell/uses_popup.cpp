#include "uses_popup.h"

#include "cards.h"
#include "click_label.h"
#include "interface_scale.h"
#include "popups.h"
#include "project.h"
#include "translations.h"

#include <QLabel>
#include <QMenu>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

namespace {

constexpr int REST = 500;  ///< How long the pointer rests before the popup comes, in ms.
constexpr int AWAY = 250;  ///< How long it may take from the value to the popup.
constexpr int MOST = 10;   ///< How many places one name shows.

} // namespace

QList<UsesOf> otherUses(const Project &project, const QString &formula, const QString &owner, const QString &field) {
    const auto known = namesFor(project, owner);
    const auto names = namesIn(formula, known);
    QList<UsesOf> all;
    for (const auto &[name, parameter] : known) {
        if (!names.contains(name))
            continue;
        UsesOf of{name, {}};
        for (const auto &use : parameter.uses)
            if (use.id != owner || (!field.isEmpty() && use.field != field))
                of.uses.append(use);
        all.append(of);
    }
    return all;
}

void fillWithUses(QMenu &menu, Project &project, const QList<UsesOf> &all) {
    for (const auto &[name, uses] : all)
        for (const auto &use : uses) {
            auto text = all.size() > 1 ? name + QStringLiteral(": ") + placeOf(use) : placeOf(use);
            auto *action = menu.addAction(text.replace(QLatin1Char('&'), QStringLiteral("&&")));
            QObject::connect(action, &QAction::triggered, &project, [&project, use] { project.showPlace(use.id, use.field); });
        }
    if (menu.isEmpty())
        menu.addAction(UsesPopup::tr("Nothing else uses it"))->setEnabled(false);
}

UsesPopup::UsesPopup(Project &project, QWidget &parent)
    : QFrame(&parent), m_project(project), m_lines(new QLabel), m_layout(new QVBoxLayout(this)) {
    standOver(*this);
    setObjectName(QStringLiteral("usesPopup"));
    setFrameShape(QFrame::StyledPanel);
    setAutoFillBackground(true);
    setScaledMargins(*m_layout, 10, 8, 10, 8);
    setScaledSpacing(*m_layout, 6);
    m_lines->setObjectName(QLatin1StringView("SCR-PARAM-02.E5"));
    m_lines->setTextFormat(Qt::PlainText);
    m_layout->addWidget(m_lines);
    m_rest.setSingleShot(true);
    m_rest.setInterval(REST);
    m_away.setSingleShot(true);
    m_away.setInterval(AWAY);
    connect(&m_rest, &QTimer::timeout, this, &UsesPopup::wanted);
    connect(&m_away, &QTimer::timeout, this, &QWidget::hide);
}

void UsesPopup::fill(const QString &lines, const QList<UsesOf> &all, bool others) {
    m_empty = lines.isEmpty() && all.isEmpty();
    m_lines->setText(lines);
    m_lines->setVisible(!lines.isEmpty());
    if (m_uses) {
        m_uses->hide();
        m_layout->removeWidget(m_uses);
        m_uses->deleteLater();
    }
    m_uses = new QWidget;
    auto *list = new QVBoxLayout(m_uses);
    list->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*list, 4);
    for (const auto &[name, uses] : all) {
        const auto none = others ? tr("%1 has no other use") : tr("Nothing uses %1 yet");
        const auto some = others ? tr("%1 is also used in") : tr("%1 is used in");
        auto *heading = quietLabel((uses.isEmpty() ? none : some).arg(name));
        heading->setObjectName(QStringLiteral("usesOf"));
        list->addWidget(heading);
        for (const auto &use : uses.first(std::min<qsizetype>(uses.size(), MOST))) {
            auto *place = new ClickLabel(ShortLabel::Takes);
            place->setObjectName(QStringLiteral("use"));
            showsWordsFrom(*place, WordsFrom::data);
            place->showText(placeOf(use));
            place->setUse(tr("Show it"));
            connect(place, &ClickLabel::used, this, [this, use] {
                stop();
                m_project.showPlace(use.id, use.field);
            });
            list->addWidget(place);
        }
        if (uses.size() > MOST)
            list->addWidget(quietLabel(tr("and %1 more").arg(uses.size() - MOST)));
    }
    m_layout->addWidget(m_uses); // first, or it is shown as a window of its own
    m_uses->setVisible(!all.isEmpty());
}

void UsesPopup::showAt(const QRect &place) {
    m_rest.stop();
    m_away.stop();
    if (m_empty)
        return hide();
    int widest = m_lines->isHidden() ? 0 : m_lines->sizeHint().width();
    for (const auto *label : m_uses->findChildren<QLabel *>())
        widest = std::max(widest, label->fontMetrics().horizontalAdvance(label->text()));
    const auto margins = m_layout->contentsMargins();
    setFixedWidth(std::clamp(widest + margins.left() + margins.right() + 2 * frameWidth() + scaled(4), scaled(150), scaled(360)));
    m_layout->activate();
    adjustSize();
    showBelow(*this, place);
}

void UsesPopup::begin() {
    m_away.stop();
    if (!isVisible())
        m_rest.start();
}

void UsesPopup::leave() {
    m_rest.stop();
    if (isVisible())
        m_away.start();
}

void UsesPopup::stop() {
    m_rest.stop();
    m_away.stop();
    hide();
}

void UsesPopup::enterEvent(QEnterEvent *event) {
    m_away.stop();
    QFrame::enterEvent(event);
}

void UsesPopup::leaveEvent(QEvent *event) {
    m_away.start();
    QFrame::leaveEvent(event);
}
