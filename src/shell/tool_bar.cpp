#include "tool_bar.h"

#include "interface_scale.h"
#include "picture_toggle.h"
#include "screen_part.h"
#include "theme.h"
#include "tool_button.h"
#include "tool_card.h"

#include <QAction>
#include <QButtonGroup>
#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPainter>
#include <QPushButton>
#include <QToolButton>

#include <algorithm>
#include <utility>

namespace {

constexpr int GAP = 4, SECTION_GAP = 11; ///< After each button, and added between sections, where a line is.
constexpr int AROUND = 4; ///< Above and below the buttons of the toolbar.

/** The height of a button with text in this font: room for the letters, and never too small to hit. */
int namesRowHeight(const QFontMetrics &letters) { return std::max(scaled(26), letters.height() + scaled(10)); }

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
    m_rest.setSingleShot(true);
    m_rest.setInterval(REST_MS);
    connect(&m_rest, &QTimer::timeout, this, [this] {
        if (!m_resting || m_cards || !m_resting->isVisible())
            return;
        if (!m_card)
            m_card = new ToolCard(this);
        m_card->showFor(*m_resting);
    });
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
            if (m_tools.size() == m_buttons.size()) {
                m_buttons << new ToolButton(this);
                m_buttons.last()->setCard(m_cards);
                m_buttons.last()->installEventFilter(this);
            }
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

int ToolStrip::rowHeight() const { return m_cards ? cardHeight(fontMetrics(), QFontMetrics(smallFont(font()))) : namesRowHeight(fontMetrics()); }

QSize ToolStrip::sizeHint() const { return {widthOfHeaders(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX) + widthOfTools(m_tools.size()), rowHeight()}; }

QSize ToolStrip::minimumSizeHint() const {
    int smallest = 0;
    for (const auto *header : m_headers)
        smallest = std::max(smallest, header ? header->smallestWidth() : 0);
    return {widthOfHeaders(smallest, smallest) + widthOfTools(0) + m_more->sizeHint().width(), rowHeight()};
}

void ToolStrip::setCards(bool cards) {
    if (std::exchange(m_cards, cards) == cards)
        return;
    hideCard();
    for (auto *button : std::as_const(m_buttons))
        button->setCard(cards);
    updateGeometry();
    arrange();
}

QList<QAction *> ToolStrip::shownActions() const {
    QList<QAction *> shown;
    for (const auto &tool : m_tools)
        if (!tool.button->isHidden())
            shown << tool.action;
    return shown;
}

void ToolStrip::hideCard() {
    m_rest.stop();
    if (m_card)
        m_card->hide();
}

/** While the tools show by their names, the card of one shows when the pointer rests on its button, I4; it takes the tooltip's place. */
bool ToolStrip::eventFilter(QObject *object, QEvent *event) {
    auto *button = qobject_cast<ToolButton *>(object);
    if (!button || !button->defaultAction())
        return QWidget::eventFilter(object, event);
    switch (event->type()) {
    case QEvent::Enter:
        hideCard();
        m_resting = button;
        if (!m_cards)
            m_rest.start();
        return false;
    case QEvent::Leave:
    case QEvent::MouseButtonPress:
    case QEvent::Hide:
        if (m_resting == button) {
            hideCard();
            m_resting = nullptr;
        }
        return false;
    case QEvent::ToolTip: return !m_cards; // the card says it all, and why the tool cannot be used
    default: return false;
    }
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
    emit arranged();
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

int toolBarHeight(const QFontMetrics &letters) { return namesRowHeight(letters) + 2 * scaled(AROUND); }

ToolBar::ToolBar(Project &project, const ProjectTypes &types, ToolRegister &tools, QWidget *parent)
    : QWidget(parent), m_project(project), m_types(types), m_tools(tools), m_switcher(new QWidget), m_group(new QButtonGroup(this)),
      m_strip(new ToolStrip), m_none(new QLabel), m_toggle(new PictureToggle) {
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
    // Small and at the end, as the timeline's: those who use it once need it no more. Where the tools need its room it is a picture.
    nameScreenPart(*m_toggle, QLatin1StringView("SCR-SHELL-05.E5"), tr("Show tool pictures"));
    m_toggle->setFocusPolicy(Qt::TabFocus);
    connect(m_toggle, &QToolButton::clicked, this, [this] { emit picturesWanted(!m_pictures); });
    layout->addWidget(m_toggle);
    connect(m_strip, &ToolStrip::arranged, this, &ToolBar::fitToggle); // other tools, other letters
    connect(m_strip, &ToolStrip::arranged, this, &ToolBar::toolsShown);
    whenScaled(*this, [this] {
        useFont();
        fitRoom(); // the low window is scaled too
    });
    connect(&tools, &ToolRegister::changed, this, [this] { // also for another project, type or selection
        showSets();
        showTools();
    });
    connect(&project, &Project::opened, this, [this] { choose({}); });
    connect(m_strip, &ToolStrip::toggled, this, &ToolBar::toggle);
    showSets();
    showTools();
    setPictures(false);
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
    m_toggle->setFont(font); // text on the toolbar is never smaller than the app's (R-TYPE-016); flat, it stays quiet
    // With cards the bar keeps their height in a workspace without tools, so that no region moves (R-TYPE-004).
    setFixedHeight(m_hasTools || m_strip->hasCards() ? m_strip->sizeHint().height() + 2 * scaled(AROUND) : toolBarHeight(fontMetrics()));
    fitToggle();
}

void ToolBar::setPictures(bool shown) {
    m_pictures = shown;
    m_toggle->say(shown ? tr("Hide tool pictures") : tr("Show tool pictures"),
                  shown ? tr("Show only the names of the tools") : tr("Show a picture and a few words for each tool"));
    fitRoom();
    fitToggle();
}

/**
 * The toggle has its words only where every tool and header of the row fits beside them; otherwise it is a picture and the room is
 * the tools'. The choice follows from the width of the bar alone, so that it never changes back and forth.
 */
void ToolBar::fitToggle() {
    if (m_toggle->isHidden())
        return;
    const auto *box = layout();
    const auto margins = box->contentsMargins();
    int needed = margins.left() + margins.right() + m_strip->sizeHint().width() + box->spacing() + m_toggle->fullWidth();
    if (!m_switcher->isHidden())
        needed += m_switcher->sizeHint().width() + box->spacing();
    m_toggle->setCompact(width() < needed);
}

void ToolBar::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    fitToggle();
}

bool ToolBar::hasCards() const { return m_strip->hasCards(); }

QStringList ToolBar::shownTools() const {
    QStringList shown;
    if (!m_hasTools)
        return shown;
    for (const auto *action : m_strip->shownActions())
        if (const auto id = action->objectName().mid(int(qstrlen("tool-"))); m_tools.isBuilt(id))
            shown << id;
    return shown;
}

/** In a low window the pictures give their room to the view, and the tools show by their names; the setting stays. */
void ToolBar::fitRoom() {
    m_roomy = window() == this || window()->height() >= scaled(LOW_WINDOW);
    m_toggle->setVisible(m_roomy && m_hasTools);
    fitToggle();
    const bool cards = m_pictures && m_roomy;
    if (cards != m_strip->hasCards()) {
        m_strip->setCards(cards);
        useFont();
        emit toolsShown();
    }
}

bool ToolBar::eventFilter(QObject *object, QEvent *event) {
    if (m_window.resized(object, event))
        fitRoom();
    return QWidget::eventFilter(object, event);
}

void ToolBar::showEvent(QShowEvent *event) {
    QWidget::showEvent(event);
    m_window.follow(this);
    fitRoom();
}

void ToolBar::setWorkspace(const QString &name, bool hasTools) {
    m_hasTools = hasTools;
    m_none->setText(tr("%1 · no tools here yet").arg(name));
    showSets();
    showTools();
    useFont();
    m_window.follow(this); // also while the bar of a tab stands in its place: that one is as high as this one
    fitRoom();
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
        else
            makeRoomFor(group, wanted);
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

/**
 * A group just opened shows its tools in the row (#255): while one of them would be under "More", the open groups before it, which
 * take its room, are shrunk too, the nearest first, so that All crafts with the common tools goes last.
 */
void ToolBar::makeRoomFor(const QString &group, QStringList &wanted) {
    QStringList before; // the groups before it, the nearest first
    for (const auto &[name, tools] : m_tools.groups()) {
        if (name == group)
            break;
        if (!tools.isEmpty())
            before.prepend(name);
    }
    const auto kept = m_shrunk;
    const auto fits = [&] {
        m_shrunk = wanted;
        showTools();
        const auto shown = m_strip->shownActions();
        for (const auto &[name, tools] : m_tools.groups())
            if (name == group)
                return std::all_of(tools.begin(), tools.end(), [&](const QString &tool) { return shown.contains(m_tools.action(tool)); });
        return true;
    };
    for (const auto &other : std::as_const(before)) {
        if (fits())
            break;
        if (!wanted.contains(other))
            wanted << other;
    }
    m_shrunk = kept; // the member's choice comes back through setShrunk()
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
