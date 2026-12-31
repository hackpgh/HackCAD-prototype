#include "position_rows.h"

#include "flow_layout.h"
#include "interface_scale.h"
#include "theme.h"
#include "translations.h"
#include "wrapped_label.h"

#include <QEvent>
#include <QPushButton>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

/** Words of the core over all lines that they need. */
WrappedLabel *wordsOf(const QString &text) {
    auto *label = new WrappedLabel;
    label->keepAllLines();
    showsWordsFrom(*label, WordsFrom::core);
    label->showText(text);
    return label;
}

} // namespace

PositionRows::PositionRows(QWidget *parent) : QWidget(parent), m_layout(new QVBoxLayout(this)) {
    m_layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*m_layout, 8);
}

void PositionRows::show(const QList<const PlacementList::Placing *> &placings) {
    QList<Row> rows;
    for (const auto *one : placings)
        rows << Row{.id = one->id, .words = one->words, .problem = one->problem, .isOff = one->isOff,
                    .isLost = std::ranges::any_of(one->ends, &PlacementList::End::isLost)};
    if (rows == m_shown)
        return;
    const auto *focused = focusWidget();
    const auto before = focused && focused->hasFocus() ? focused->objectName() : QString();
    m_shown = std::move(rows);
    while (auto *item = m_layout->takeAt(0)) {
        if (auto *old = item->widget()) {
            old->hide();
            old->setObjectName({});
            for (auto *button : old->findChildren<QPushButton *>())
                button->setObjectName({}); // it goes later, and is not found any more
            old->deleteLater();
        }
        delete item;
    }
    for (const auto &row : std::as_const(m_shown))
        m_layout->addWidget(rowFor(row));
    if (auto *again = before.isEmpty() ? nullptr : findChild<QPushButton *>(before))
        again->setFocus();
}

QWidget *PositionRows::rowFor(const Row &row) {
    auto *shown = new QWidget;
    shown->setObjectName(u"position-"_s + row.id);
    auto *lines = new QVBoxLayout(shown);
    lines->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*lines, 2);
    auto *words = wordsOf(row.isOff ? tr("%1 · off", "a rule that is turned off").arg(row.words) : row.words);
    words->setEnabled(!row.isOff);
    lines->addWidget(words);
    if (!row.problem.isEmpty()) {
        auto *problem = wordsOf(row.problem);
        problem->setObjectName(u"positionProblem-"_s + row.id);
        for (auto *label : {words, problem}) {
            auto colours = label->palette();
            colours.setColor(QPalette::WindowText, wrongColour(palette()));
            label->setPalette(colours);
        }
        lines->addWidget(problem);
    }
    auto *buttons = new QWidget;
    auto *flow = new FlowLayout(buttons);
    const auto add = [&](const QString &name, const QString &text, const QString &tip, const auto &chosen) {
        auto *button = new QPushButton(text);
        button->setObjectName(name + row.id);
        button->setToolTip(tip);
        button->setAccessibleName(tr("%1: %2", "a button, and the rule that it is for").arg(text, row.words));
        button->setAutoDefault(false);
        connect(button, &QPushButton::clicked, this, chosen);
        flow->addWidget(button);
    };
    const auto id = row.id;
    if (row.isLost)
        add(u"positionAgain-"_s, tr("Pick again"), tr("The next click in the view picks what it holds to now"), [this, id] { emit pickAgainWanted(id); });
    add(u"positionEdit-"_s, tr("Edit"), tr("Changes its value or what it holds to"), [this, id] { emit editWanted(id); });
    if (row.isOff)
        add(u"positionOff-"_s, tr("Turn on"), tr("Lets it hold again"), [this, id] { emit offWanted(id, false); });
    else
        add(u"positionOff-"_s, tr("Turn off"), tr("Keeps it in the list, but it holds nothing"), [this, id] { emit offWanted(id, true); });
    add(u"positionDelete-"_s, tr("Delete"), tr("Takes it away; the parts stay where they are"), [this, id] { emit deleteWanted(id); });
    lines->addWidget(buttons);
    return shown;
}

void PositionRows::changeEvent(QEvent *event) {
    QWidget::changeEvent(event);
    if (event->type() != QEvent::PaletteChange)
        return;
    for (const auto &row : std::as_const(m_shown))
        if (!row.problem.isEmpty())
            for (auto *label : findChild<QWidget *>(u"position-"_s + row.id)->findChildren<WrappedLabel *>()) {
                auto colours = label->palette();
                colours.setColor(QPalette::WindowText, wrongColour(palette()));
                label->setPalette(colours);
            }
}
