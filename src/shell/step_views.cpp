#include "step_views.h"

#include "floating_card.h"
#include "model_tree.h"
#include "interface_scale.h"
#include "screen_part.h"
#include "settings.h"
#include "status_block.h"
#include "timeline.h"
#include "viewport.h"

#include <QAction>
#include <QEvent>
#include <QFont>
#include <QKeySequence>
#include <QLabel>
#include <QPainter>
#include <QPixmap>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>

StepViews::StepViews(const ModeHost &host)
    : m_settings(host.settings), m_timeline(host.timeline), m_viewport(host.viewport), m_pictures(host.project),
      m_split(host, m_pictures), m_framing(host.project, host.viewport, m_pictures, host.settings, host.selection),
      m_result(host, m_pictures), m_splitAction(new QAction(tr("Split view"), this)),
      m_block(host.modes.find<StatusBlock>()) {
    setParent(&host.owner);
    m_result.setParent(this); // found by tests
    m_splitAction->setObjectName(QStringLiteral("viewSplit"));
    m_splitAction->setShortcut(QKeySequence(Qt::Key_V));
    m_splitAction->setToolTip(tr("The part after the step under the pointer beside the finished part"));
    connect(m_splitAction, &QAction::triggered, this, &StepViews::toggleSplit);

    m_wait.setSingleShot(true);
    m_wait.setInterval(WAIT);
    connect(&m_wait, &QTimer::timeout, this, &StepViews::showPreview);
    m_leave.setSingleShot(true);
    m_leave.setInterval(150); // time to reach the preview from the step
    connect(&m_leave, &QTimer::timeout, this, [this] {
        if (m_timeline.hoveredStep().isEmpty() && !m_onCard)
            hidePreview();
    });

    connect(&m_timeline, &Timeline::partShown, &m_pictures, &StepPictures::showPart);
    connect(&m_timeline, &Timeline::stepHovered, this, &StepViews::hovered);
    connect(&m_timeline, &Timeline::stepsChosen, &m_framing, &StepFraming::bring);
    connect(&host.tree, &ModelTree::stepsChosen, &m_framing, [this](const QString &part, const QStringList &steps) { m_framing.bring(part, steps, false); });
    connect(&m_timeline, &Timeline::picturesWanted, &m_settings, &Settings::setShowsPictures);
    connect(&m_settings, &Settings::picturesChanged, this, &StepViews::followSetting);
    connect(&m_split, &SplitView::openChanged, this, [this] {
        hidePreview();
        announce();
    });
    if (m_block)
        connect(m_block, &StatusBlock::moved, this, &StepViews::placePreview);
    m_pictures.showPart(m_timeline.part());
    followSetting();
    join(host.modes);
}

StepViews::~StepViews() { m_timeline.setPictures(nullptr); }

void StepViews::followSetting() {
    const bool shown = m_settings.showsPictures();
    m_pictures.setShown(shown);
    m_timeline.setPictures(shown ? &m_pictures : nullptr);
}

QWidget *StepViews::preview() const { return m_card; }

QList<ModeMenuItem> StepViews::menuItems() const { return {{QStringLiteral("viewMenu"), m_splitAction}}; }

void StepViews::workspaceLeft() {
    hidePreview();
    m_split.close();
}

void StepViews::toggleSplit() {
    if (m_split.isOpen()) {
        m_split.close();
        return;
    }
    auto step = m_timeline.hoveredStep();
    if (step.isEmpty())
        step = m_previewed;
    if (step.isEmpty())
        step = m_timeline.chosenStep();
    m_split.open(step);
}

void StepViews::hovered(const QString &step) {
    if (step.isEmpty()) {
        m_wait.stop();
        m_waiting.clear();
        m_leave.start();
        return;
    }
    m_leave.stop();
    if (step == m_previewed)
        return;
    m_waiting = step;
    m_wait.start(); // C1: after half a second on the step
}

void StepViews::buildPreview() {
    m_card = new FloatingCard(m_viewport, m_viewport.drawsIntoWindow());
    nameScreenPart(*m_card, QLatin1StringView("SCR-MODEL-02.E6"), tr("Step preview"));
    auto *column = new QVBoxLayout(m_card);
    setScaledMargins(*column, 6);
    column->setSpacing(scaled(2));
    m_picture = new QLabel(m_card);
    m_picture->setObjectName(QStringLiteral("previewPicture"));
    m_picture->setFixedSize(scaled(WIDTH), scaled(HEIGHT));
    m_picture->setAlignment(Qt::AlignCenter);
    m_place = new QLabel(m_card);
    m_place->setObjectName(QStringLiteral("previewPlace"));
    auto bold = m_place->font();
    bold.setBold(true);
    m_place->setFont(bold);
    m_value = new QLabel(m_card);
    m_value->setObjectName(QStringLiteral("previewValue"));
    m_splitButton = new QToolButton(m_card);
    m_splitButton->setObjectName(QStringLiteral("previewSplit"));
    m_splitButton->setText(tr("Split view (V)"));
    m_splitButton->setAccessibleName(tr("Split view"));
    connect(m_splitButton, &QToolButton::clicked, this, [this] { m_split.open(m_previewed); });
    auto *caption = new QLabel(tr("Click the step to roll back to it"), m_card);
    caption->setObjectName(QStringLiteral("previewCaption"));
    caption->setForegroundRole(QPalette::PlaceholderText);
    for (auto *label : {m_place, m_value, caption})
        label->setMaximumWidth(scaled(WIDTH));
    column->addWidget(m_picture);
    column->addWidget(m_place);
    column->addWidget(m_value);
    column->addWidget(m_splitButton, 0, Qt::AlignLeft);
    column->addWidget(caption);
    m_card->installEventFilter(this);
    m_card->hide();
}

void StepViews::showPreview() {
    if (m_waiting.isEmpty() || m_timeline.isDragging())
        return;
    if (!m_card)
        buildPreview();
    m_previewed = m_waiting;
    const qreal ratio = m_viewport.devicePixelRatioF() * interfaceScale();
    const auto picture = m_pictures.draw(m_previewed, {WIDTH, HEIGHT}, ratio);
    const auto *one = m_pictures.step(m_previewed);
    if (picture.isNull()) {
        m_picture->setPixmap({});
        m_picture->setText(one && !one->isBuilt() ? tr("Not built") : tr("No picture yet"));
    } else {
        m_picture->setText({});
        m_picture->setPixmap(picture);
    }
    m_place->setText(m_timeline.placeOf(m_previewed));
    const auto value = m_timeline.valueOf(m_previewed);
    m_value->setText(value);
    m_value->setVisible(!value.isEmpty());
    m_card->adjustSize();
    placePreview();
    m_card->show();
    m_card->raise();
}

void StepViews::hidePreview() {
    m_wait.stop();
    m_waiting.clear();
    m_previewed.clear();
    m_onCard = false;
    if (m_card)
        m_card->hide();
}

/** In the lower right corner of the view (E6), over the status block when there is one (UXR-SHELL-007). */
void StepViews::placePreview() {
    if (!m_card)
        return;
    const int margin = scaled(12);
    const int bottom = m_block ? m_block->top() : m_viewport.height() - margin;
    m_card->move(m_viewport.width() - m_card->width() - margin, std::max(0, bottom - m_card->height()));
}

bool StepViews::eventFilter(QObject *watched, QEvent *event) {
    if (watched == m_card) {
        if (event->type() == QEvent::Enter) {
            m_onCard = true;
            m_leave.stop();
        } else if (event->type() == QEvent::Leave) {
            m_onCard = false;
            m_leave.start();
        }
    }
    return QObject::eventFilter(watched, event);
}
