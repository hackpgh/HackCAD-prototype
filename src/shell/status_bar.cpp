#include "status_bar.h"

#include "screen_part.h"

#include <QAccessible>
#include <QActionGroup>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QStyleOptionToolButton>
#include <QToolButton>
#include <QUuid>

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

} // namespace

StatusBar::StatusBar(Project &project, QWidget *parent)
    : QStatusBar(parent), m_project(project), m_save(new QWidget), m_warning(new QLabel(QStringLiteral("!"))),
      m_state(new QLabel), m_copy(new QLabel), m_units(new UnitsButton) {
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
    layout->setContentsMargins(6, 2, 6, 2);
    layout->setSpacing(4);
    for (auto *label : {m_warning, m_state, m_copy})
        layout->addWidget(label);
    addWidget(m_save);
    connect(&project, &Project::saveStateChanged, this, &StatusBar::showSaveState);
    showSaveState();
    addUnits();
}

/** Adds the button with the units and its menu. */
void StatusBar::addUnits() {
    auto *line = new QFrame;
    line->setFrameShape(QFrame::VLine);
    line->setFrameShadow(QFrame::Sunken);
    addWidget(line);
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

/** Writes the units and marks them in the menu. */
void StatusBar::showUnits() {
    const auto &units = m_project.units();
    m_units->setText((units.id == QLatin1String("mm") ? tr("mm · %1") : tr("in · %1")).arg(units.precision));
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
    if (!first) {
        QAccessibleAnnouncementEvent event(m_save, text); // polite unless told otherwise
        QAccessible::updateAccessibility(&event);
    }
}
