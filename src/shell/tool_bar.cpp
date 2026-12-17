#include "tool_bar.h"

#include "interface_scale.h"
#include "screen_part.h"
#include "tool_button.h"

#include <QAction>
#include <QButtonGroup>
#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPainter>
#include <QPushButton>

#include <algorithm>
#include <utility>

namespace {

constexpr int GAP = 4, SECTION_GAP = 11; ///< After each button, and added between sections, where a line is.
constexpr int AROUND = 4; ///< Above and below the buttons of the toolbar.

/** The height of a button with text in this font: room for the letters, and never too small to hit. */
int rowHeight(const QFontMetrics &letters) { return std::max(scaled(26), letters.height() + scaled(10)); }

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

ToolStrip::ToolStrip(QWidget *parent) : QWidget(parent), m_more(new ToolButton(this)), m_menu(new QMenu(this)) {
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_more->setObjectName(QStringLiteral("moreTools"));
    m_more->setText(tr("More ▾"));
    m_more->setAccessibleName(tr("More tools"));
    m_more->setPopupMode(QToolButton::InstantPopup);
    m_menu->setToolTipsVisible(true);
    m_more->setMenu(m_menu);
    whenScaled(*this, [this] {
        updateGeometry();
        arrange();
    });
}

void ToolStrip::setTools(const QList<Section> &sections, QAction *active, const QList<QAction *> &marked) {
    // Only other tools need other buttons: a header that was just used stays, with the focus.
    const bool same = std::equal(sections.begin(), sections.end(), m_sections.begin(), m_sections.end(),
                                 [](const Section &a, const Section &b) { return a.title == b.title && a.actions == b.actions; });
    m_active = active;
    m_sections = sections;
    if (!same)
        makeButtons();
    for (qsizetype i = 0; i < m_headers.size(); ++i)
        if (m_headers[i])
            m_headers[i]->setShrunk(m_sections[i].shrunk);
    for (const auto &tool : std::as_const(m_tools))
        tool.button->setMarked(marked.contains(tool.action));
    updateGeometry();
    arrange();
}

/** Makes the buttons for the sections, in the order in which Tab and F6 go through them. */
void ToolStrip::makeButtons() {
    for (auto *header : std::exchange(m_headers, {})) {
        if (!header)
            continue;
        header->hide();
        header->setParent(nullptr);
        header->deleteLater(); // a click on it may be what led here
    }
    m_tools.clear();
    QList<QWidget *> order;
    for (qsizetype i = 0; i < m_sections.size(); ++i) {
        const auto &section = m_sections[i];
        GroupHeader *header = nullptr;
        if (!section.title.isEmpty() && !section.actions.isEmpty()) {
            header = new GroupHeader(section.title, section.actions.size(), this);
            if (order.isEmpty())
                header->setObjectName(QStringLiteral("SCR-SHELL-05.E7")); // one stands for all
            connect(header, &GroupHeader::toggled, this, [this, title = section.title](bool alone) { emit toggled(title, alone); });
            order << header;
        }
        m_headers << header;
        for (auto *action : section.actions) {
            if (m_tools.size() == m_buttons.size())
                m_buttons << new ToolButton(this);
            m_tools << Tool{action, m_buttons[m_tools.size()], i};
            order << m_tools.last().button;
        }
    }
    for (qsizetype i = 0; i < m_buttons.size(); ++i) {
        for (auto *old : m_buttons[i]->actions())
            m_buttons[i]->removeAction(old);
        if (i < m_tools.size()) {
            m_buttons[i]->setMenu(nullptr);
            m_buttons[i]->setDefaultAction(m_tools[i].action);
            const auto *action = m_tools[i].action;
            m_buttons[i]->setPopupMode(!action->menu()                       ? QToolButton::DelayedPopup
                                       : action->property(CLICK_TOO).toBool() ? QToolButton::MenuButtonPopup
                                                                              : QToolButton::InstantPopup);
        }
        else
            m_buttons[i]->hide();
    }
    order << m_more;
    for (qsizetype i = 0; i < order.size(); ++i) {
        order[i]->raise(); // F6 takes the first child
        if (i > 0)
            setTabOrder(order[i - 1], order[i]);
    }
}

/** Gives the disabled tools in the menus the same readable grey as on the toolbar. */
void ToolStrip::colourMenus() {
    QPalette colours; // the app's
    for (const auto role : {QPalette::Text, QPalette::ButtonText, QPalette::WindowText})
        colours.setColor(QPalette::Disabled, role, colours.color(QPalette::Active, QPalette::PlaceholderText));
    m_menu->setPalette(colours);
    for (auto *menu : std::as_const(m_menus))
        menu->setPalette(colours);
}

/** The width of the active tool and of the first `fit` tools of the open sections, with a gap after each. */
int ToolStrip::widthOfTools(qsizetype fit) const {
    int sum = 0;
    for (const auto &tool : m_tools) {
        const bool fits = isOpen(tool) && fit-- > 0;
        if (fits || tool.action == m_active)
            sum += tool.button->sizeHint().width() + scaled(GAP);
    }
    return sum;
}

/** The width of the headers, with the gaps after them and between the sections, when none is wider than the limit of its kind. */
int ToolStrip::widthOfHeaders(int open, int shrunk) const {
    int sum = 0;
    for (const auto *header : m_headers)
        if (header)
            sum += std::min(header->isShrunk() ? shrunk : open, header->fullWidth()) + scaled(GAP) + (sum > 0 ? scaled(SECTION_GAP) : 0);
    return sum;
}

QSize ToolStrip::sizeHint() const { return {widthOfHeaders(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX) + widthOfTools(m_tools.size()), rowHeight(fontMetrics())}; }

QSize ToolStrip::minimumSizeHint() const {
    int smallest = 0;
    for (const auto *header : m_headers)
        smallest = std::max(smallest, header ? header->smallestWidth() : 0);
    return {widthOfHeaders(smallest, smallest) + widthOfTools(0) + m_more->sizeHint().width(), rowHeight(fontMetrics())};
}

void ToolStrip::resizeEvent(QResizeEvent *) { arrange(); }

void ToolStrip::changeEvent(QEvent *event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange) {
        updateGeometry();
        arrange();
    } else if (event->type() == QEvent::PaletteChange) {
        colourMenus();
    }
}

/** Draws the lines between the sections. */
void ToolStrip::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    for (const int x : std::as_const(m_lines))
        painter.fillRect(x, scaled(4), scaled(1), height() - 2 * scaled(4), palette().mid());
}

/** Puts the headers, the active tool and as many others as fit beside each other, and the rest into the menu. */
void ToolStrip::arrange() {
    const int headers = widthOfHeaders(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX), more = m_more->sizeHint().width();
    int readable = 0;
    for (const auto *header : std::as_const(m_headers))
        readable = std::max(readable, header ? header->readableWidth() : 0);
    // The names of shrunk groups get shorter, though not beyond recognition, before a tool of an open group has to go.
    const int least = widthOfHeaders(QWIDGETSIZE_MAX, readable);
    qsizetype fit = std::count_if(m_tools.begin(), m_tools.end(), [this](const Tool &tool) { return isOpen(tool); });
    if (least + widthOfTools(fit) - scaled(GAP) > width()) {
        while (fit > 0 && least + widthOfTools(fit) + more > width())
            --fit;
    }
    fillMenu(fit);
    const bool hasMore = !m_menu->isEmpty();
    m_more->setVisible(hasMore);

    // They get no shorter than they have to. In a very narrow row this goes for all headers, and below the smallest width
    // of the row also for the active tool.
    const int end = hasMore ? width() - more - scaled(GAP) : width();
    const int room = end + scaled(GAP) - widthOfTools(fit);
    const bool onlyShrunk = least <= room;
    int limit = headers;
    if (headers > room) {
        limit = 0;
        for (int tooWide = headers; tooWide - limit > 1;) {
            const int middle = (limit + tooWide) / 2;
            (widthOfHeaders(onlyShrunk ? headers : middle, middle) > room ? tooWide : limit) = middle;
        }
    }

    int x = 0;
    m_lines.clear();
    auto tool = m_tools.cbegin();
    for (qsizetype i = 0; i < m_sections.size(); ++i) {
        if (auto *header = m_headers[i]) {
            if (x > 0) {
                m_lines << x + (scaled(SECTION_GAP) - scaled(GAP)) / 2;
                x += scaled(SECTION_GAP);
            }
            const int wide = std::min(onlyShrunk && !header->isShrunk() ? headers : limit, header->fullWidth());
            header->fitInto(wide);
            header->setGeometry(x, 0, wide, height());
            header->show();
            x += wide + scaled(GAP);
        }
        for (; tool != m_tools.cend() && tool->section == i; ++tool) {
            const bool fits = isOpen(*tool) && fit-- > 0;
            const bool shown = fits || tool->action == m_active;
            if (shown) {
                const int wide = std::min(tool->button->sizeHint().width(), std::max(0, end - x));
                tool->button->setGeometry(x, 0, wide, height());
                x += wide + scaled(GAP);
            }
            tool->button->setVisible(shown);
        }
    }
    m_more->setGeometry(x, 0, more, height());
    update();
}

/** Puts the tools of open sections after the first `fit` into the menu, without the active one. */
void ToolStrip::fillMenu(qsizetype fit) {
    m_menu->clear();
    for (auto *menu : std::exchange(m_menus, {}))
        menu->deleteLater(); // a click in it may be what led here
    qsizetype section = -1;
    auto *menu = m_menu;
    for (const auto &tool : std::as_const(m_tools)) {
        if (!isOpen(tool) || fit-- > 0 || tool.action == m_active)
            continue;
        if (const auto &title = m_sections[tool.section].title; std::exchange(section, tool.section) != tool.section && !title.isEmpty()) {
            menu = m_menu->addMenu(QString(title).replace(QLatin1Char('&'), QLatin1String("&&")));
            menu->setToolTipsVisible(true);
            m_menus << menu;
        }
        menu->addAction(tool.action);
    }
    colourMenus();
}

int toolBarHeight(const QFontMetrics &letters) { return rowHeight(letters) + 2 * scaled(AROUND); }

ToolBar::ToolBar(Project &project, const ProjectTypes &types, ToolRegister &tools, QWidget *parent)
    : QWidget(parent), m_project(project), m_types(types), m_tools(tools), m_switcher(new QWidget), m_group(new QButtonGroup(this)),
      m_strip(new ToolStrip), m_none(new QLabel) {
    nameScreenPart(*this, QLatin1StringView("SCR-SHELL-02.E4"), tr("Context toolbar"));
    nameScreenPart(*m_switcher, QLatin1StringView("SCR-SHELL-05.E1"), tr("Tool sets"));
    nameScreenPart(*m_strip, QLatin1StringView("SCR-SHELL-05.E2"), tr("Tools"));
    m_none->setObjectName(QStringLiteral("noTools"));
    m_none->setForegroundRole(QPalette::PlaceholderText);
    auto *layout = new QHBoxLayout(this);
    setScaledMargins(*layout, 6, AROUND, 6, AROUND);
    setScaledSpacing(*layout, 8);
    m_segments = new QHBoxLayout(m_switcher);
    m_segments->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*m_segments, 2);
    layout->addWidget(m_switcher);
    layout->addWidget(m_strip, 1);
    layout->addWidget(m_none, 1);
    whenScaled(*this, [this] { useFont(); });
    connect(&tools, &ToolRegister::changed, this, [this] { // also for another project, type or selection
        showSets();
        showTools();
    });
    connect(&project, &Project::opened, this, [this] { choose({}); });
    connect(m_strip, &ToolStrip::toggled, this, &ToolBar::toggle);
    showSets();
    showTools();
}

void ToolBar::changeEvent(QEvent *event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::FontChange)
        useFont();
}

/** Gives the tools the size of the app's text, as macOS has a font of 10 pt for tool buttons, and the bar the height for it. */
void ToolBar::useFont() {
    auto font = m_strip->font();
    font.setPointSizeF(this->font().pointSizeF());
    m_strip->setFont(font);
    setFixedHeight(toolBarHeight(fontMetrics()));
}

void ToolBar::setWorkspace(const QString &name, bool hasTools) {
    m_hasTools = hasTools;
    m_none->setText(tr("%1 · no tools here yet").arg(name));
    showSets();
    showTools();
}

void ToolBar::setAll(bool all) {
    m_all = all;
    showSets();
    showTools();
}

void ToolBar::setShrunk(const QStringList &groups) {
    m_shrunk = groups;
    showTools();
}

/** Asks for a group to be open or shrunk, or to be the only open one; when it is that already, for all to be open. */
void ToolBar::toggle(const QString &group, bool alone) {
    auto wanted = m_shrunk;
    if (!alone) {
        if (wanted.removeAll(group) == 0)
            wanted << group;
        emit shrunkWanted(wanted);
        return;
    }
    QStringList others;
    for (const auto &[name, tools] : m_tools.groups())
        if (name != group && !tools.isEmpty())
            others << name;
    const bool isAlone = !wanted.contains(group)
                         && std::all_of(others.begin(), others.end(), [&](const QString &name) { return m_shrunk.contains(name); });
    wanted.removeIf([&](const QString &name) { return name == group || others.contains(name); });
    emit shrunkWanted(isAlone ? wanted : wanted + others);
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
    m_switcher->setVisible(m_hasTools && !m_all && !sets.isEmpty());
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
    QList<ToolStrip::Section> sections;
    QList<QAction *> marked;
    const auto add = [&](const QString &title, const QStringList &ids) {
        QList<QAction *> actions;
        for (const auto &id : ids) {
            actions << m_tools.action(id);
            if (m_all && id != m_tools.active() && !(m_tools.whyNot(id).isEmpty() && m_tools.needs(id).isEmpty()))
                marked << actions.last();
        }
        sections << ToolStrip::Section{title, actions, !title.isEmpty() && m_shrunk.contains(title)};
    };
    if (m_all) {
        for (const auto &[craft, ids] : m_tools.groups())
            add(craft, ids);
    } else {
        add({}, m_tools.usableTools(m_set));
    }
    m_strip->setTools(sections, m_tools.action(m_tools.active()), marked);
}
