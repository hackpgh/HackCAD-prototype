#include "mark_toggle.h"

#include "choice_button.h"
#include "interface_scale.h"
#include "screen_part.h"

#include <QButtonGroup>
#include <QEvent>
#include <QHBoxLayout>
#include <QPainter>

#include <algorithm>

MarkToggle::MarkToggle(Settings &settings, QWidget *parent) : QWidget(parent) {
    nameScreenPart(*this, QLatin1StringView("SCR-SKETCH-01.E6"), tr("Marks in the sketch"));
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 2);
    auto *group = new QButtonGroup(this); // one of them is on
    const auto add = [&](MarkFilter filter, const char *name, const QString &text, const QString &shorter, const QString &tip) {
        auto *button = new ChoiceButton(text);
        button->setObjectName(QLatin1StringView(name));
        button->setFocusPolicy(Qt::TabFocus); // a click leaves the keys with the view
        button->setShortText(shorter, tip);
        group->addButton(button, int(filter));
        layout->addWidget(button);
        m_buttons << button;
    };
    add(MarkFilter::All, "showAllMarks", tr("Show all"), tr("All"), tr("Shows the marks of all rules, and the sizes"));
    add(MarkFilter::Dimensions, "showDimensions", tr("Show dimensions"), tr("Dimensions"), tr("Shows only the sizes. The other rules still hold."));
    add(MarkFilter::None, "showNoMarks", tr("Show none"), tr("None"), tr("Shows only what fights. All rules still hold."));
    const auto show = [group, &settings] { group->button(int(settings.markFilter()))->setChecked(true); };
    connect(group, &QButtonGroup::idClicked, &settings, [&settings](int id) { settings.setMarkFilter(MarkFilter(id)); });
    connect(&settings, &Settings::markFilterChanged, this, show);
    show();
}

bool MarkToggle::isCompact() const { return !m_buttons.isEmpty() && m_buttons.first()->isCompact(); }

int MarkToggle::fullWidth() const {
    const auto margins = layout()->contentsMargins();
    int width = margins.left() + margins.right() + layout()->spacing() * int(std::max<qsizetype>(0, m_buttons.size() - 1));
    for (const auto *button : m_buttons)
        width += button->fullWidth();
    return width;
}

/** Watches the row it is put in, whose width chooses its words. */
bool MarkToggle::event(QEvent *event) {
    if (event->type() == QEvent::ParentAboutToChange && parentWidget())
        parentWidget()->removeEventFilter(this);
    if (event->type() == QEvent::ParentChange && parentWidget())
        parentWidget()->installEventFilter(this);
    return QWidget::event(event);
}

bool MarkToggle::eventFilter(QObject *watched, QEvent *event) {
    if (watched == parentWidget() && (event->type() == QEvent::Resize || event->type() == QEvent::LayoutRequest))
        fitRow();
    return QWidget::eventFilter(watched, event);
}

/**
 * The buttons have their words only where the row has room for them beside every other part of it at its smallest: the count of
 * hidden marks says "14 hidden" before these words shorten (SCR-SKETCH-01.E14).
 */
void MarkToggle::fitRow() {
    const auto *row = parentWidget();
    const auto *box = row ? row->layout() : nullptr;
    if (!box)
        return;
    const auto margins = box->contentsMargins();
    int needed = margins.left() + margins.right(), parts = 0;
    for (int i = 0; i < box->count(); ++i) {
        const auto *part = box->itemAt(i)->widget();
        if (!part || part->isHidden())
            continue;
        ++parts;
        const auto smallest = part->minimumSizeHint().expandedTo(part->minimumSize()).width();
        needed += part == this ? fullWidth() : smallest > 0 ? smallest : part->sizeHint().width();
    }
    needed += box->spacing() * std::max(0, parts - 1);
    const bool compact = row->width() < needed;
    for (auto *button : m_buttons)
        button->setCompact(compact);
}

StyleToggle::StyleToggle(Settings &settings, QWidget *parent) : QWidget(parent) {
    nameScreenPart(*this, QLatin1StringView("SCR-SKETCH-04.E6"), tr("Dimensions"));
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 2);
    auto *group = new QButtonGroup(this);
    const auto add = [&](DimensionStyle style, const char *name, const QString &text, const QString &tip) {
        auto *button = new ChoiceButton(text);
        button->setObjectName(QLatin1StringView(name));
        button->setFocusPolicy(Qt::TabFocus);
        button->setToolTip(tip);
        group->addButton(button, int(style));
        layout->addWidget(button);
    };
    add(DimensionStyle::Guided, "guidedSizes", tr("Guided"), tr("Sizes show the names of parameters, and the letter of equal corners"));
    add(DimensionStyle::Standard, "standardSizes", tr("Standard"), tr("Sizes look as on a drawing; resting on one shows its parameter"));
    const auto show = [group, &settings] { group->button(int(settings.dimensionStyle()))->setChecked(true); };
    connect(group, &QButtonGroup::idClicked, &settings, [&settings](int id) { settings.setDimensionStyle(DimensionStyle(id)); });
    connect(&settings, &Settings::dimensionStyleChanged, this, show);
    show();
}

HiddenMarks::HiddenMarks(QWidget *parent) : ShortLabel(Asks, Qt::ElideRight, parent) {
    nameScreenPart(*this, QLatin1StringView("SCR-SKETCH-01.E14"), tr("Hidden marks"));
    setVisible(false);
}

void HiddenMarks::showCount(int count) {
    m_count = count;
    showText(count == 1 ? tr("1 mark hidden at this zoom") : tr("%1 marks hidden at this zoom").arg(count)); // there are no translations for %n
    setAccessibleName(text()); // read out as part of the status (SCR-SKETCH-01.A4)
    updateGeometry();
    setVisible(count > 0);
}

QString HiddenMarks::shortWords() const { return tr("%1 hidden").arg(m_count); }

QString HiddenMarks::shownWords() const {
    return fontMetrics().horizontalAdvance(text()) <= contentsRect().width() ? text() : shortWords();
}

QSize HiddenMarks::minimumSizeHint() const {
    const auto margins = contentsMargins();
    return {fontMetrics().horizontalAdvance(shortWords()) + margins.left() + margins.right(), QLabel::sizeHint().height()};
}

void HiddenMarks::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setPen(palette().color(foregroundRole()));
    painter.drawText(contentsRect(), int(alignment()) | Qt::TextSingleLine, shownWords());
}

QString HiddenMarks::tip() const {
    const auto how = tr("Zoom in to see them, or select a shape to see its marks");
    return shownWords() == text() ? how : text() + QStringLiteral(". ") + how; // the short form leaves out what the tooltip then says
}
