#include "status_bar.h"

#include "interface_scale.h"
#include "screen_part.h"
#include "translations.h"

#include <QAccessible>
#include <QActionGroup>
#include <QFrame>
#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QMenu>
#include <QStyleOptionToolButton>
#include <QToolButton>
#include <QUuid>

#include <array>
#include <cstddef>
#include <utility>

namespace {

/** A button whose text ends with the arrow of its menu. Fusion would draw the arrow over the text. */
class UnitsButton : public QToolButton {
public:
    QSize sizeHint() const override {
        return QToolButton::sizeHint() + QSize(fontMetrics().horizontalAdvance(ARROW), 0);
    }

protected:
    void initStyleOption(QStyleOptionToolButton *option) const override {
        QToolButton::initStyleOption(option);
        option->features &= ~QStyleOptionToolButton::HasMenu;
        option->text += ARROW;
    }

private:
    static inline const QString ARROW = QStringLiteral(" ▾");
};

/** Says a text to screen readers without interrupting them. */
void announce(QWidget *from, const QString &text) {
    QAccessibleAnnouncementEvent event(from, text); // polite unless told otherwise
    QAccessible::updateAccessibility(&event);
}

/// Tells a layout and every layout inside it that their sizes are to be asked again.
void invalidateAll(QLayout &layout) {
    layout.invalidate();
    for (int i = 0; i < layout.count(); ++i)
        if (auto *inner = layout.itemAt(i)->layout())
            invalidateAll(*inner);
}

} // namespace

StatusBar::StatusBar(Project &project, const Selection *selection, QWidget *parent)
    : QStatusBar(parent), m_project(project), m_save(new QWidget), m_warning(new QLabel(QStringLiteral("!"))),
      m_state(new QLabel), m_copy(new QLabel), m_units(new UnitsButton),
      m_selected(new ShortLabel(ShortLabel::Asks)), m_message(new ClickLabel(ShortLabel::Takes)), m_selection(selection) {
    nameScreenPart(*this, QLatin1StringView("SCR-SHELL-02.E12"), tr("Status bar"));
    nameScreenPart(*m_save, QLatin1StringView("SCR-SHELL-04.E1"), tr("Save state"));
    m_save->setAutoFillBackground(true);
    m_warning->setObjectName(QStringLiteral("saveWarning"));
    m_state->setObjectName(QStringLiteral("saveState"));
    m_copy->setObjectName(QStringLiteral("saveCopy"));
    auto bold = m_warning->font();
    bold.setBold(true);
    m_warning->setFont(bold);

    auto *layout = new QHBoxLayout(m_save);
    setScaledMargins(*layout, 6, 2, 6, 2);
    setScaledSpacing(*layout, 4);
    for (auto *label : {m_warning, m_state, m_copy})
        layout->addWidget(label);
    addWidget(m_save);
    connect(&project, &Project::saveStateChanged, this, &StatusBar::showSaveState);
    showSaveState();
    addUnits();

    m_selectedLine = addLine();
    nameScreenPart(*m_selected, QLatin1StringView("SCR-SHELL-04.E3"), tr("Selection"));
    addWidget(m_selected);
    m_messageLine = addLine();
    nameScreenPart(*m_message, QLatin1StringView("SCR-SHELL-04.E4"), tr("Message"));
    showsWordsFrom(*m_message, WordsFrom::core);
    addWidget(m_message, 1);
    connect(m_message, &ClickLabel::used, this, &StatusBar::messageUsed);
    if (selection)
        connect(selection, &Selection::changed, this, &StatusBar::showSelection);
    connect(&project, &Project::changed, this, &StatusBar::showSelection); // another size, or other units
    showSelection();
    m_messageLine->hide();
    connect(&project, &Project::rebuilt, this, &StatusBar::showRebuilt);
    connect(&project, &Project::opened, this, [this] {
        m_rebuilt.stop();
        showMessage();
    });
    m_rebuilt.setObjectName(QStringLiteral("rebuiltTimer"));
    m_rebuilt.setSingleShot(true);
    m_rebuilt.setInterval(5000);
    connect(&m_rebuilt, &QTimer::timeout, this, &StatusBar::showMessage);
}

/** Adds a line between two areas. */
QFrame *StatusBar::addLine() {
    auto *line = new QFrame;
    line->setFrameShape(QFrame::VLine);
    line->setFrameShadow(QFrame::Sunken);
    addWidget(line);
    return line;
}

// QStatusBar keeps its parts in a layout inside its own, and Qt tells only the outer one that a part changed its size; the inner
// one gave the least width for the letters before until the next round of events, which was the window's least width once the
// top row could be narrower (#189, as #172 for the bars).
void StatusBar::changeEvent(QEvent *event) {
    if (event->type() == QEvent::FontChange && layout())
        invalidateAll(*layout());
    QStatusBar::changeEvent(event);
}

void StatusBar::setMessage(const QString &message, const QString &use) {
    m_workspaceMessage = message;
    m_use = use;
    showMessage();
}

/** Says for five seconds how long the shapes took. */
void StatusBar::showRebuilt(qint64 milliseconds) {
    m_rebuiltText = milliseconds < 50 ? tr("Rebuilt in under 0.1 s")
                                      : tr("Rebuilt in %1 s").arg(QLocale::c().toString(double(milliseconds) / 1000, 'f', 1));
    m_rebuilt.start();
    showMessage();
}

/** Shows the message of the workspace, and after it the time of the last rebuild: that is the one that gives way where there is no room. */
void StatusBar::showMessage() {
    const auto time = m_rebuilt.isActive() ? m_rebuiltText : QString();
    const auto text = time.isEmpty() || m_workspaceMessage.isEmpty() ? m_workspaceMessage + time : tr("%1 · %2").arg(m_workspaceMessage, time);
    m_message->setUse(m_use);
    if (text == m_message->text())
        return;
    m_message->showText(text); // stays there when it is empty: it takes the room that is left
    m_messageLine->setVisible(!text.isEmpty());
    m_message->setAccessibleDescription(text);
    const auto news = m_workspaceMessage.isEmpty() ? time : m_workspaceMessage;
    if (!news.isEmpty() && news != m_announced) // the time after a message is not worth to say it again
        announce(m_message, news);
    m_announced = news;
}

/** Counts what is selected, with its size where every item has one; solid bodies only, not the sketches. */
void StatusBar::showSelection() {
    QString text;
    if (m_selection && !m_selection->items().empty()) {
        using render::Kind;
        const auto &items = m_selection->items();
        std::array<int, 4> counts{};
        double area = 0, length = 0;
        bool measured = true;
        for (const auto &item : items) {
            const auto body = QString::fromStdString(item.body);
            if (item.kind == Kind::face) {
                ++counts[0];
                const auto face = m_project.measureFace(body, item.number);
                area += face ? face->area : 0;
                measured = measured && face;
            } else if (item.kind == Kind::edge) {
                ++counts[1];
                const auto edge = m_project.measureEdge(body, item.number);
                length += edge.value_or(0);
                measured = measured && edge;
            } else if (item.kind == Kind::vertex) {
                ++counts[2];
            } else if (m_project.bodies().contains(body)) {
                ++counts[3]; // a selected sketch is an item of kind body too, but no solid (#252)
            }
        }
        const std::array names{counts[0] == 1 ? tr("1 face") : tr("%1 faces").arg(counts[0]),
                               counts[1] == 1 ? tr("1 edge") : tr("%1 edges").arg(counts[1]),
                               counts[2] == 1 ? tr("1 corner") : tr("%1 corners").arg(counts[2]),
                               counts[3] == 1 ? tr("1 body") : tr("%1 bodies").arg(counts[3])};
        QStringList said;
        for (std::size_t i = 0; i < names.size(); ++i)
            if (counts[i])
                said << names[i];
        text = said.join(QStringLiteral(", "));
        if (measured && said.size() == 1 && counts[0])
            text += QStringLiteral(" · ") + m_project.showArea(area);
        else if (measured && said.size() == 1 && counts[1])
            text += QStringLiteral(" · ") + m_project.show(length).text + QLatin1Char(' ')
                    + (m_project.units().id == QLatin1String("mm") ? tr("mm") : tr("in"));
    }
    m_selected->showText(text);
    m_selected->setVisible(!text.isEmpty());
    m_selectedLine->setVisible(!text.isEmpty());
    m_selected->setAccessibleDescription(text);
}

/** Adds the button with the units and its menu. */
void StatusBar::addUnits() {
    addLine();
    nameScreenPart(*m_units, QLatin1StringView("SCR-SHELL-04.E2"), tr("Units"));
    m_units->setAutoRaise(true);
    m_units->setFocusPolicy(Qt::TabFocus);
    m_units->setToolButtonStyle(Qt::ToolButtonTextOnly);
    m_units->setPopupMode(QToolButton::InstantPopup);
    auto *menu = new QMenu(m_units);
    auto *group = new QActionGroup(menu);
    for (const auto &[id, text] : {std::pair{"mm", tr("Millimetres")}, {"in_fractions", tr("Inches (fractions)")},
                                   {"in_decimals", tr("Inches (decimals)")}}) {
        auto *action = group->addAction(menu->addAction(text));
        action->setCheckable(true);
        action->setData(QString::fromLatin1(id));
        action->setObjectName(QStringLiteral("units-") + QString::fromLatin1(id));
    }
    connect(group, &QActionGroup::triggered, this, [this](const QAction *action) {
        const auto units = action->data().toString();
        if (units != m_project.units().id)
            m_project.execute(QStringLiteral(R"({"schema":1,"id":"%1","type":"set_units","args":{"units":"%2"}})")
                                  .arg(QUuid::createUuid().toString(QUuid::WithoutBraces), units)
                                  .toUtf8());
        showUnits();
    });
    m_units->setMenu(menu);
    addWidget(m_units);
    connect(&m_project, &Project::unitsChanged, this, &StatusBar::showUnits);
    showUnits();
}

void StatusBar::setGridStep(const QString &step) {
    if (step == m_gridStep)
        return;
    m_gridStep = step;
    showUnits();
}

/** Writes the units, and the step of the grid while it is drawn, and marks the units in the menu. */
void StatusBar::showUnits() {
    const auto &units = m_project.units();
    const auto text = (units.id == QLatin1String("mm") ? tr("mm · %1") : tr("in · %1")).arg(units.precision);
    m_units->setText(m_gridStep.isEmpty() ? text : tr("%1 · grid %2").arg(text, m_gridStep));
    m_units->setAccessibleDescription(m_units->text());
    for (auto *action : m_units->menu()->actions())
        action->setChecked(action->data().toString() == units.id);
}

/** Writes the state, and says it to screen readers without interrupting them. */
void StatusBar::showSaveState() {
    const auto &state = m_project.saveState();
    const bool warn = !state.problem.isEmpty() && !state.saving;
    m_state->setText(warn           ? tr("Can't autosave: %1").arg(state.problem)
                     : state.saving ? tr("Saving…")
                     : state.unsaved ? tr("Unsaved changes")
                                     : tr("Saved"));
    const bool copied = !warn && !state.saving && state.copied.isValid();
    m_copy->setText(copied ? tr("· recovery copy %1").arg(state.copied.toString(QStringLiteral("HH:mm"))) : QString());
    m_copy->setVisible(copied);
    m_warning->setVisible(warn);

    QPalette colours; // the window's, or black on amber in both themes
    if (warn) {
        colours.setColor(QPalette::Window, QColor(0xffc107));
        colours.setColor(QPalette::WindowText, Qt::black);
    }
    m_save->setPalette(colours);
    if (state.saving)
        m_state->repaint(); // the window draws nothing while the core writes the file

    const auto text = (m_state->text() + QLatin1Char(' ') + m_copy->text()).trimmed();
    if (text == m_said)
        return;
    const bool first = m_said.isEmpty();
    m_said = text;
    m_save->setAccessibleDescription(text);
    if (!first)
        announce(m_save, text);
}
