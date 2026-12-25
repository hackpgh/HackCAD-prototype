#include "status_block.h"

#include "floating_card.h"
#include "interface_scale.h"
#include "screen_part.h"
#include "settings.h"
#include "sketch_mode.h"
#include "steady_scroll_area.h"
#include "theme.h"
#include "tool_register.h"
#include "viewport.h"

#include <QAbstractButton>
#include <QAction>
#include <QCursor>
#include <QEvent>
#include <QKeySequence>
#include <QPainter>
#include <QPen>
#include <QRegion>
#include <QStringList>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

namespace {

// At 100 %, as in the mockup.
constexpr int MARGIN = 12, GAP = 8, WIDE = 440, HIGHEST = 180, PILL = 28;

/** The pill: violet letters in a dashed violet line, on the colour of the view. */
class Pill : public QAbstractButton {
public:
    Pill(QWidget &view, bool needsWindow) : QAbstractButton(&view), m_isWindow(needsWindow) {
        if (needsWindow) { // as FloatingCard
            setAttribute(Qt::WA_DontCreateNativeAncestors);
            setAttribute(Qt::WA_NativeWindow);
        }
        setFocusPolicy(Qt::TabFocus); // a click leaves the keys with the view
        setCursor(Qt::ArrowCursor);
    }

    QSize sizeHint() const override {
        const auto letters = fontMetrics().size(Qt::TextSingleLine, text());
        return {letters.width() + scaled(24), std::max(scaled(PILL), letters.height() + scaled(8))};
    }

protected:
    void resizeEvent(QResizeEvent *event) override {
        QAbstractButton::resizeEvent(event);
        if (!m_isWindow) // the view shines through the corners
            return;
        const int round = height();
        setMask(QRegion(0, 0, round, round, QRegion::Ellipse) + QRegion(width() - round, 0, round, round, QRegion::Ellipse) +
                QRegion(round / 2, 0, width() - round, round));
    }

    void paintEvent(QPaintEvent *) override {
        const auto colours = viewColours(palette());
        QPainter painter(this);
        if (m_isWindow)
            painter.fillRect(rect(), colours.background);
        painter.setRenderHint(QPainter::Antialiasing);
        const double wide = scaled(1.6);
        QPen line(colours.overlay, wide);
        if (!hasFocus() && !underMouse()) // a whole line where the keys or the pointer are
            line.setDashPattern({5 / 1.6, 3 / 1.6});
        painter.setPen(line);
        painter.setBrush(colours.background);
        const auto around = QRectF(rect()).adjusted(wide, wide, -wide, -wide);
        painter.drawRoundedRect(around, around.height() / 2, around.height() / 2);
        if (hasFocus()) {
            painter.setBrush(Qt::NoBrush);
            const auto inner = around.adjusted(wide * 1.5, wide * 1.5, -wide * 1.5, -wide * 1.5);
            painter.drawRoundedRect(inner, inner.height() / 2, inner.height() / 2);
        }
        painter.drawText(rect(), Qt::AlignCenter | Qt::TextSingleLine, text());
    }

private:
    bool m_isWindow;
};

} // namespace

StatusBlock::StatusBlock(const ModeHost &host, const SketchMode &sketch)
    : QObject(&host.owner), m_settings(host.settings), m_view(host.viewport), m_sketch(sketch), m_action(new QAction(tr("View status"), this)),
      m_pill(new Pill(host.viewport, host.viewport.drawsIntoWindow())), m_panel(new FloatingCard(host.viewport, host.viewport.drawsIntoWindow())),
      m_area(new SteadyScrollArea), m_list(new QWidget), m_sections(nullptr) {
    m_action->setObjectName(QStringLiteral("viewStatus"));
    m_action->setCheckable(true);
    m_action->setEnabled(false);
    m_action->setShortcut(QKeySequence(Qt::Key_B));
    m_action->setToolTip(tr("What in the view is not part of the model, such as the references of the open sketch"));
    connect(m_action, &QAction::triggered, this, &StatusBlock::toggle);

    nameScreenPart(*m_pill, QLatin1StringView("SCR-SHELL-08.E1"), tr("View status"));
    m_pill->hide();
    connect(m_pill, &QAbstractButton::clicked, this, &StatusBlock::toggle);

    m_panel->setObjectName(QStringLiteral("statusPanel"));
    m_panel->setAccessibleName(tr("View status"));
    m_panel->hide();
    auto *around = new QVBoxLayout(m_panel);
    setScaledMargins(*around, 8);
    around->addWidget(m_area);
    m_sections = new QVBoxLayout(m_list);
    m_sections->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*m_sections, 7);
    m_area->setWidget(m_list);
    m_list->setAutoFillBackground(false); // on the colour of the card
    m_list->installEventFilter(this);
    m_area->viewport()->setAutoFillBackground(false);
    m_area->setFocusPolicy(Qt::NoFocus);

    m_leave.setSingleShot(true);
    m_leave.setInterval(LEAVE);
    connect(&m_leave, &QTimer::timeout, this, &StatusBlock::collapse);
    connect(&host.tools, &ToolRegister::activeChanged, this, &StatusBlock::collapse);
    connect(&m_sketch, &SketchMode::changed, this, &StatusBlock::followTool);
    for (QWidget *each : {static_cast<QWidget *>(&m_view), static_cast<QWidget *>(m_pill), static_cast<QWidget *>(m_panel)})
        each->installEventFilter(this);
    whenScaled(*this, [this] { place(); });
    join(host.modes);
}

StatusBlock::~StatusBlock() {
    for (const auto &source : m_sources) // a section may be its own owner, and goes with the panel
        disconnect(source.owner, nullptr, this, nullptr);
    delete m_panel;
    delete m_pill;
}

QAbstractButton &StatusBlock::pill() const { return *m_pill; }

QWidget &StatusBlock::panel() const { return *m_panel; }

QList<ModeMenuItem> StatusBlock::menuItems() const { return {{QStringLiteral("viewMenu"), m_action}}; }

void StatusBlock::add(QObject &owner, Source source) {
    if (source.section)
        m_sections->addWidget(source.section);
    m_sources.push_back({&owner, std::move(source.counts), source.section});
    connect(&owner, &QObject::destroyed, this, [this](const QObject *gone) { forget(gone); });
    refresh();
}

void StatusBlock::forget(const QObject *owner) {
    for (const auto &source : m_sources)
        if (source.owner == owner && source.section) {
            source.section->hide();
            source.section->deleteLater();
        }
    std::erase_if(m_sources, [owner](const Entry &source) { return source.owner == owner; });
    refresh();
}

void StatusBlock::refresh() {
    QStringList texts, spoken;
    bool hasList = false;
    for (const auto &source : m_sources) {
        const auto before = texts.size();
        for (const auto &one : source.counts())
            if (one.count > 0) {
                texts << one.text;
                spoken << one.spoken;
            }
        const bool counts = texts.size() > before;
        if (source.section)
            source.section->setVisible(counts);
        hasList = hasList || (counts && source.section);
    }
    if (m_hasList && !hasList) { // the next list is another one
        m_isExpanded = false;
        m_isEntered = false;
    }
    m_hasList = hasList;
    m_spoken = spoken.join(QStringLiteral(", "));
    m_pill->setText(texts.join(QStringLiteral(" · ")));
    show();
    announce(); // the controls of the list may be others, which the order of Tab needs
}

/** Puts what there is on the screen: the pill, the list over it, and the item of the menu. */
void StatusBlock::show() {
    const bool isOpen = m_isExpanded && m_hasList;
    m_leave.stop();
    m_action->setEnabled(m_hasList);
    m_action->setChecked(isOpen);
    m_pill->setAccessibleName(isOpen ? tr("View status: %1, expanded").arg(m_spoken) : tr("View status: %1, collapsed").arg(m_spoken));
    m_pill->setToolTip(!m_hasList ? QString() : isOpen ? tr("Close the list (B)") : tr("Show the list (B)"));
    place();
    m_pill->setVisible(!m_pill->text().isEmpty());
    m_panel->setVisible(isOpen);
    if (isOpen) {
        place(); // the rows have their height only once they show
        m_panel->raise();
    }
    m_pill->raise();
    emit moved();
}

/** The pill in the lower right corner, and the list over it, which stays clear of the middle of the view (UXR-SHELL-007). */
void StatusBlock::place() {
    if (!m_pill || !m_panel)
        return;
    const int margin = scaled(MARGIN), gap = scaled(GAP);
    m_pill->resize(m_pill->sizeHint());
    m_pill->move(m_view.width() - m_pill->width() - margin, m_view.height() - m_pill->height() - margin);
    if (m_hasList) {
        const int wide = std::min(scaled(WIDE), m_view.width() - 2 * margin), frame = 2 * (scaled(8) + m_panel->frameWidth());
        m_sections->activate();
        const int bottom = m_pill->y() - gap, room = std::min(scaled(HIGHEST), bottom - m_view.height() / 2 - gap);
        const QSize size(wide, std::max(scaled(PILL) + frame, std::min(m_area->contentHeight(wide - frame) + frame, room)));
        if (!m_panel->isHidden() && size.height() < m_panel->height()) {
            m_hasShrunk = true;
            m_shrunkAt = QCursor::pos();
        }
        m_panel->setGeometry(m_view.width() - wide - margin, bottom - size.height(), wide, size.height());
    }
    emit moved();
}

int StatusBlock::top() const {
    if (m_pill->isHidden())
        return m_view.height() - scaled(MARGIN);
    return (m_panel->isHidden() ? m_pill->y() : m_panel->y()) - scaled(GAP);
}

void StatusBlock::toggle() {
    m_isExpanded = m_hasList && !m_isExpanded;
    if (m_hasList)
        m_settings.setOpensStatusBlock(m_isExpanded);
    show();
}

void StatusBlock::collapse() {
    if (!m_isExpanded || m_pill->isHidden()) // what a project opens with waits for the first thing to report
        return;
    m_isExpanded = false;
    m_isEntered = false;
    show();
}

void StatusBlock::projectStarted() {
    m_isExpanded = m_settings.opensStatusBlock();
    show();
}

void StatusBlock::followTool() {
    if (const auto tool = m_sketch.tool(); tool != std::exchange(m_tool, tool))
        collapse();
}

bool StatusBlock::eventFilter(QObject *watched, QEvent *event) {
    const auto type = event->type();
    if (watched == &m_view) {
        if (type == QEvent::Resize) {
            place();
        } else if (type == QEvent::MouseMove && m_isEntered) { // off the block without a word, as when the list became shorter
            m_isEntered = false;
            m_leave.start();
        }
    } else if (watched == m_list) {
        if (type == QEvent::LayoutRequest) // other rows, or rows of another height
            place();
    } else if (type == QEvent::Enter) {
        m_isEntered = true;
        m_leave.stop();
    } else if (type == QEvent::Leave && !(std::exchange(m_hasShrunk, false) && QCursor::pos() == m_shrunkAt)) {
        m_isEntered = false;
        m_leave.start();
    }
    return QObject::eventFilter(watched, event);
}
