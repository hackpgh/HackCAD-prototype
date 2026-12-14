#include "tool_bar.h"

#include "screen_part.h"

#include <QAction>
#include <QButtonGroup>
#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QToolButton>

#include <algorithm>

namespace {

constexpr int GAP = 4;

/** A button for a tool, at least 24 px high. */
QToolButton *toolButton(QWidget *parent) {
    auto *button = new QToolButton(parent);
    button->setAutoRaise(true);
    button->setToolButtonStyle(Qt::ToolButtonTextOnly);
    button->setFocusPolicy(Qt::TabFocus); // a click leaves the focus where the member works
    button->setMinimumHeight(26);
    return button;
}

/** Fills the segment that is chosen. */
void fill(QPushButton &segment) {
    QPalette colours; // the window's
    if (segment.isChecked()) {
        colours.setColor(QPalette::Button, colours.color(QPalette::Highlight));
        colours.setColor(QPalette::ButtonText, colours.color(QPalette::HighlightedText));
    }
    segment.setPalette(colours);
}

} // namespace

ToolStrip::ToolStrip(QWidget *parent) : QWidget(parent), m_more(toolButton(this)), m_menu(new QMenu(this)) {
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_more->setObjectName(QStringLiteral("moreTools"));
    m_more->setText(tr("More ▾"));
    m_more->setAccessibleName(tr("More tools"));
    m_more->setPopupMode(QToolButton::InstantPopup);
    m_more->setStyleSheet(QStringLiteral("QToolButton::menu-indicator { image: none; }"));
    m_menu->setToolTipsVisible(true);
    m_more->setMenu(m_menu);
}

void ToolStrip::setTools(const QList<QAction *> &actions, QAction *active) {
    m_active = active;
    if (actions != m_actions) {
        m_actions = actions;
        while (m_buttons.size() < actions.size()) {
            m_buttons << toolButton(this);
            setTabOrder(m_buttons.size() > 1 ? m_buttons[m_buttons.size() - 2] : m_buttons.last(), m_buttons.last());
        }
        setTabOrder(m_buttons.isEmpty() ? m_more : m_buttons.last(), m_more);
        for (qsizetype i = 0; i < m_buttons.size(); ++i) {
            for (auto *old : m_buttons[i]->actions())
                m_buttons[i]->removeAction(old);
            if (i < actions.size())
                m_buttons[i]->setDefaultAction(actions[i]);
        }
    }
    updateGeometry();
    arrange();
}

QSize ToolStrip::sizeHint() const {
    int width = 0;
    for (qsizetype i = 0; i < m_actions.size(); ++i)
        width += m_buttons[i]->sizeHint().width() + GAP;
    return {width, 26};
}

QSize ToolStrip::minimumSizeHint() const {
    const auto active = m_active ? m_actions.indexOf(m_active) : -1;
    return {m_more->sizeHint().width() + (active < 0 ? 0 : m_buttons[active]->sizeHint().width() + GAP), 26};
}

void ToolStrip::resizeEvent(QResizeEvent *) { arrange(); }

void ToolStrip::changeEvent(QEvent *event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange)
        arrange();
}

/** Puts as many buttons as fit beside each other, and the others into the menu. */
void ToolStrip::arrange() {
    const auto count = m_actions.size();
    const auto widthOf = [this](qsizetype i) { return m_buttons[i]->sizeHint().width(); };
    qsizetype fit = 0;
    for (int right = 0; fit < count; ++fit) {
        right += widthOf(fit);
        const bool last = fit == count - 1;
        if (right + (last ? 0 : GAP + m_more->sizeHint().width()) > width())
            break;
        right += GAP;
    }
    // Takes out the last ones until the active tool, wherever it is in the order, fits behind the others.
    const auto active = m_active ? m_actions.indexOf(m_active) : -1;
    const bool moved = active >= fit;
    if (moved) {
        const auto used = [&] {
            int sum = widthOf(active) + GAP + m_more->sizeHint().width();
            for (qsizetype i = 0; i < fit; ++i)
                sum += widthOf(i) + GAP;
            return sum;
        };
        while (fit > 0 && used() > width())
            --fit;
    }

    m_menu->clear();
    int x = 0;
    for (qsizetype i = 0; i < m_buttons.size(); ++i) {
        const bool shown = i < fit || (moved && i == active);
        if (shown) {
            // Only the active tool can be wider than the room it has, in a row below its smallest width: then its name gets "…".
            const int wide = moved && i == active ? std::min(widthOf(i), std::max(0, width() - x - GAP - m_more->sizeHint().width()))
                                                  : widthOf(i);
            m_buttons[i]->setGeometry(x, 0, wide, height());
            x += wide + GAP;
        } else if (i < count) {
            m_menu->addAction(m_actions[i]);
        }
        m_buttons[i]->setVisible(shown);
    }
    m_more->setGeometry(x, 0, m_more->sizeHint().width(), height());
    m_more->setVisible(!m_menu->isEmpty());
}

ToolBar::ToolBar(Project &project, const ProjectTypes &types, ToolRegister &tools, QWidget *parent)
    : QWidget(parent), m_project(project), m_types(types), m_tools(tools), m_switcher(new QWidget), m_group(new QButtonGroup(this)),
      m_strip(new ToolStrip), m_none(new QLabel) {
    nameScreenPart(*this, QLatin1StringView("SCR-SHELL-02.E4"), tr("Context toolbar"));
    nameScreenPart(*m_switcher, QLatin1StringView("SCR-SHELL-05.E1"), tr("Tool sets"));
    nameScreenPart(*m_strip, QLatin1StringView("SCR-SHELL-05.E2"), tr("Tools"));
    m_none->setObjectName(QStringLiteral("noTools"));
    m_none->setForegroundRole(QPalette::PlaceholderText);
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(6, 4, 6, 4);
    layout->setSpacing(8);
    m_segments = new QHBoxLayout(m_switcher);
    m_segments->setContentsMargins(0, 0, 0, 0);
    m_segments->setSpacing(2);
    layout->addWidget(m_switcher);
    layout->addWidget(m_strip, 1);
    layout->addWidget(m_none, 1);
    setFixedHeight(34);
    connect(&tools, &ToolRegister::changed, this, [this] { // also for another project, type or selection
        showSets();
        showTools();
    });
    connect(&project, &Project::opened, this, [this] { choose({}); });
    showSets();
    showTools();
}

void ToolBar::setWorkspace(const QString &name, bool hasTools) {
    m_hasTools = hasTools;
    m_none->setText(tr("%1 · no tools here yet").arg(name));
    showSets();
    showTools();
}

/** Shows a segment for "Model" and for each tool set that was added, or no switcher when there is none. */
void ToolBar::showSets() {
    QStringList sets;
    for (const auto &id : m_project.toolSets())
        if (m_types.toolSet(id))
            sets << id;
    if (!sets.contains(m_set))
        choose({});
    if (sets != m_shownSets) {
        m_shownSets = sets;
        for (auto *button : m_group->buttons()) {
            m_group->removeButton(button);
            button->hide();
            button->setParent(nullptr);
            button->deleteLater();
        }
        for (const auto &id : QStringList{QString()} + sets) {
            auto *segment = new QPushButton(id.isEmpty() ? tr("Model") : m_types.toolSet(id)->name);
            segment->setObjectName(QStringLiteral("set-") + (id.isEmpty() ? QStringLiteral("model") : id));
            segment->setCheckable(true);
            segment->setChecked(id == m_set);
            segment->setFocusPolicy(Qt::TabFocus);
            m_group->addButton(segment);
            m_segments->addWidget(segment);
            fill(*segment);
            connect(segment, &QPushButton::toggled, this, [this, segment, id](bool on) {
                fill(*segment);
                if (on)
                    choose(id);
            });
        }
    }
    m_switcher->setVisible(m_hasTools && !sets.isEmpty());
}

void ToolBar::choose(const QString &set) {
    if (set == m_set)
        return;
    m_set = set;
    for (auto *button : m_group->buttons())
        button->setChecked(button->objectName() == QStringLiteral("set-") + (set.isEmpty() ? QStringLiteral("model") : set));
    showTools();
    emit setChanged();
}

void ToolBar::showTools() {
    m_strip->setVisible(m_hasTools);
    m_none->setVisible(!m_hasTools);
    QList<QAction *> actions;
    for (const auto &id : m_tools.usableTools(m_set))
        actions << m_tools.action(id);
    m_strip->setTools(actions, m_tools.action(m_tools.active()));
}
