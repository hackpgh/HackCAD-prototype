#include "used_by.h"

#include "interface_scale.h"
#include "project.h"
#include "rebuild_state.h"
#include "screen_part.h"
#include "theme.h"
#include "timeline.h"

#include <QBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPainter>
#include <QSet>
#include <QToolButton>

#include <algorithm>

using namespace Qt::StringLiterals;

UsedByChip::UsedByChip(const QString &step, const QString &name, QWidget *parent)
    : QPushButton(name, parent), m_step(step), m_name(name) {
    setObjectName(u"usedBy-"_s + step);
    setAccessibleName(name);
    setToolTip(tr("Opens %1; the sketch stays open behind it").arg(name));
    m_wheel.setInterval(90);
    connect(&m_wheel, &QTimer::timeout, this, [this] {
        m_turn = (m_turn + 30) % 360;
        update();
    });
}

void UsedByChip::setState(State state, const QString &reason) {
    m_state = state;
    setText(state == State::Failed ? u"⚠ "_s + m_name : m_name); // the triangle, not only the colour (S2)
    auto colours = palette();
    colours.setColor(QPalette::ButtonText, state == State::Failed     ? wrongColour(QPalette())
                                           : state == State::NotBuilt ? QPalette().color(QPalette::Disabled, QPalette::ButtonText)
                                                                      : QPalette().color(QPalette::ButtonText));
    setPalette(colours);
    setToolTip(state == State::Failed     ? tr("%1 cannot be built: %2").arg(m_name, reason)
               : state == State::NotBuilt ? tr("%1 is not built, as a step before it failed").arg(m_name)
                                          : tr("Opens %1; the sketch stays open behind it").arg(m_name));
    setAccessibleDescription(state == State::Failed ? tr("Cannot be built: %1").arg(reason)
                             : state == State::NotBuilt ? tr("Not built") : QString());
}

void UsedByChip::setBusy(bool busy) {
    if (busy == m_wheel.isActive())
        return;
    if (busy)
        m_wheel.start();
    else
        m_wheel.stop();
    update();
}

void UsedByChip::paintEvent(QPaintEvent *event) {
    QPushButton::paintEvent(event);
    if (!m_wheel.isActive())
        return;
    QPainter painter(this); // a small wheel at the right end while the step is built again (S3)
    painter.setRenderHint(QPainter::Antialiasing);
    const double size = scaled(8.0);
    const QRectF wheel(width() - size - scaled(3.0), (height() - size) / 2, size, size);
    painter.setPen(QPen(palette().color(QPalette::Highlight), scaled(1.5), Qt::SolidLine, Qt::RoundCap));
    painter.drawArc(wheel, -m_turn * 16, 270 * 16);
}

UsedByStrip::UsedByStrip(Project &project, QWidget *parent)
    : QFrame(parent), m_project(project), m_chipRow(new QHBoxLayout), m_more(new QToolButton), m_reason(new QLabel) {
    nameScreenPart(*this, QLatin1StringView("SCR-MODEL-04.E4"), tr("Used by"));
    setBackgroundRole(QPalette::Base);
    setAutoFillBackground(true);
    auto *title = new QLabel(tr("Used by"));
    auto bold = title->font();
    bold.setBold(true);
    title->setFont(bold);
    m_more->setObjectName(QStringLiteral("usedByMore"));
    m_more->setPopupMode(QToolButton::InstantPopup);
    m_more->setMenu(new QMenu(m_more));
    m_more->setToolTip(tr("The other steps built on this sketch"));
    m_reason->setObjectName(QStringLiteral("usedByReason"));
    m_reason->setTextFormat(Qt::PlainText);
    m_reason->setMinimumWidth(0);
    auto colours = m_reason->palette();
    colours.setColor(QPalette::WindowText, wrongColour(QPalette()));
    m_reason->setPalette(colours);
    auto *layout = new QHBoxLayout(this);
    setScaledMargins(*layout, 8, 2, 8, 2);
    setScaledSpacing(*layout, 6);
    setScaledSpacing(*m_chipRow, 4);
    layout->addWidget(title);
    layout->addLayout(m_chipRow);
    layout->addWidget(m_more);
    layout->addWidget(m_reason, 1);
    connect(&m_project, &Project::featuresChanged, this, &UsedByStrip::read);
    connect(&m_project, &Project::rebuildMoved, this, &UsedByStrip::readState);
    hide();
}

QStringList UsedByStrip::builtOn(const QList<HistoryPart> &parts, const QString &step) {
    QStringList found;
    for (const auto &part : parts) {
        QSet<QString> on{step};
        for (const auto &one : part.steps)
            if (std::ranges::any_of(one.needs, [&](const QString &need) { return on.contains(need); })) {
                on.insert(one.id);
                found << one.id;
            }
    }
    return found;
}

void UsedByStrip::showFor(const QString &sketch) {
    m_sketch = sketch;
    read();
}

void UsedByStrip::read() {
    const auto parts = m_sketch.isEmpty() ? QList<HistoryPart>() : *m_project.history(); // no sketch: nothing to read
    const auto steps = m_sketch.isEmpty() ? QStringList() : builtOn(parts, m_sketch);
    if (steps != this->steps()) {
        qDeleteAll(m_chips);
        m_chips.clear();
        for (const auto &part : parts)
            for (const auto &step : part.steps)
                if (steps.contains(step.id)) {
                    auto *chip = new UsedByChip(step.id, step.name, this);
                    connect(chip, &QPushButton::clicked, this, [this, id = step.id] { emit stepWanted(id); });
                    m_chipRow->addWidget(chip);
                    m_chips << chip;
                }
        if (!m_chips.isEmpty())
            setTabOrder(m_chips.constLast(), m_more);
    }
    setVisible(!m_chips.isEmpty());
    readState();
    fit();
}

void UsedByStrip::readState() {
    if (m_chips.isEmpty())
        return;
    const bool running = m_project.rebuild().isRunning;
    const auto state = readRebuildState(m_project.query(QStringLiteral("rebuild")).value_or(QByteArray()));
    QString reason;
    for (auto *chip : m_chips) {
        const auto mark = state.marks.constFind(chip->step());
        const auto fix = std::ranges::find(state.toFix, chip->step(), &StepToFix::id);
        const auto said = mark == state.marks.constEnd() ? QString() : mark->text;
        const auto why = fix != state.toFix.end() && !fix->reason.isEmpty() ? fix->reason : said;
        const auto kind = mark == state.marks.constEnd()                 ? UsedByChip::State::Built
                          : mark->kind == StepMark::Kind::Failed       ? UsedByChip::State::Failed
                          : mark->kind == StepMark::Kind::NotBuilt     ? UsedByChip::State::NotBuilt
                                                                       : UsedByChip::State::Built;
        chip->setState(kind, why);
        chip->setBusy(running);
        if (kind == UsedByChip::State::Failed && reason.isEmpty())
            reason = why;
    }
    m_reason->setText(reason);
    m_reason->setToolTip(reason);
}

int UsedByStrip::shown() const {
    return int(std::ranges::count_if(m_chips, [](const UsedByChip *chip) { return !chip->isHidden(); }));
}

QStringList UsedByStrip::steps() const {
    QStringList ids;
    for (const auto *chip : m_chips)
        ids << chip->step();
    return ids;
}

void UsedByStrip::resizeEvent(QResizeEvent *event) {
    QFrame::resizeEvent(event);
    fit();
}

/** As many chips as fit in the width beside "Used by" and "+n", the rest in the menu of "+n" (C6). */
void UsedByStrip::fit() {
    const auto *layout = this->layout();
    const int spacing = m_chipRow->spacing();
    int room = contentsRect().width() - layout->contentsMargins().left() - layout->contentsMargins().right() -
               layout->itemAt(0)->sizeHint().width() - 3 * layout->spacing() - scaled(40); // the title, and a little of the reason
    int all = 0;
    for (const auto *chip : m_chips)
        all += chip->sizeHint().width() + spacing;
    m_more->setText(u"+99"_s);
    if (all > room)
        room -= m_more->sizeHint().width();
    auto *menu = m_more->menu();
    menu->clear();
    int used = 0, hidden = 0;
    for (auto *chip : m_chips) {
        used += chip->sizeHint().width() + spacing;
        const bool fits = all <= room || (!hidden && used <= room);
        chip->setVisible(fits);
        if (!fits) {
            ++hidden;
            connect(menu->addAction(chip->text()), &QAction::triggered, this, [this, id = chip->step()] { emit stepWanted(id); });
        }
    }
    m_more->setText(tr("+%1").arg(hidden));
    m_more->setAccessibleName(tr("%n more steps", nullptr, hidden));
    m_more->setVisible(hidden > 0);
}
