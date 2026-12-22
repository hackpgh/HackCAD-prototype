#include "rebuild_mode.h"

#include "interface_scale.h"
#include "model_tree.h"
#include "timeline.h"
#include "project.h"
#include "screen_part.h"
#include "viewport.h"
#include "translations.h"

#include <QBoxLayout>
#include <QDebug>
#include <QEvent>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QTimer>

#include <algorithm>
#include <optional>

LastGoodBanner::LastGoodBanner(QWidget *parent) : QFrame(parent), m_sign(new QLabel), m_title(new QLabel), m_reason(new QLabel) {
    nameScreenPart(*this, QLatin1StringView("SCR-MODEL-01.E5"), tr("A step needs attention"));
    setFrameShape(QFrame::StyledPanel);
    setBackgroundRole(QPalette::Base);
    setAutoFillBackground(true);
    whenScaled(*m_sign, [this] { drawSign(); });
    m_title->setObjectName(QStringLiteral("lastGoodTitle"));
    m_title->setTextFormat(Qt::PlainText); // the names of steps are typed by people
    m_title->setWordWrap(true);
    auto bold = m_title->font();
    bold.setBold(true);
    m_title->setFont(bold);
    m_reason->setObjectName(QStringLiteral("lastGoodReason"));
    showsWordsFrom(*m_reason, WordsFrom::core);
    m_reason->setTextFormat(Qt::PlainText);
    m_reason->setWordWrap(true);
    auto *fix = new QPushButton(tr("Fix…"));
    fix->setObjectName(QStringLiteral("fixStep"));
    fix->setToolTip(tr("Shows what is wrong and what can be done about it"));
    connect(fix, &QPushButton::clicked, this, &LastGoodBanner::fixWanted);
    auto *texts = new QVBoxLayout;
    setScaledSpacing(*texts, 2);
    texts->addWidget(m_title);
    texts->addWidget(m_reason);
    auto *layout = new QHBoxLayout(this);
    setScaledMargins(*layout, 8, 4, 8, 4);
    setScaledSpacing(*layout, 8);
    layout->addWidget(m_sign);
    layout->addLayout(texts, 1);
    layout->addWidget(fix);
    hide();
}

void LastGoodBanner::drawSign() {
    m_sign->setPixmap(markIcon(StepMark::Kind::Failed).pixmap(scaled(QSize(18, 18)), m_sign->devicePixelRatioF()));
}

void LastGoodBanner::changeEvent(QEvent *event) {
    QFrame::changeEvent(event);
    if (event->type() == QEvent::PaletteChange)
        QMetaObject::invokeMethod(this, &LastGoodBanner::drawSign, Qt::QueuedConnection); // a label keeps its picture
}

void LastGoodBanner::showState(const RebuildState &state) {
    if (state.failed.isEmpty())
        return hide();
    const int more = int(state.failed.size()) - 1;
    const auto who = more == 0 ? tr("%1 needs attention").arg(state.failed.first())
                               : tr("%1 and %n more need attention", nullptr, more).arg(state.failed.first());
    m_title->setText(state.showsLastGood ? tr("Showing the last good model · %1").arg(who) : who);
    m_reason->setText(state.reason + u' ' + state.advice);
    setAccessibleDescription(m_title->text() + u". " + m_reason->text());
    show();
}

RebuildLine::RebuildLine(Project &project, QWidget &window, QWidget &below)
    : QWidget(&window), m_project(project), m_below(below), m_delay(new QTimer(this)) {
    setObjectName(QStringLiteral("rebuildLine"));
    setAttribute(Qt::WA_TransparentForMouseEvents);
    hide();
    m_delay->setObjectName(QStringLiteral("rebuildDelay"));
    m_delay->setSingleShot(true);
    m_delay->setInterval(300);
    connect(m_delay, &QTimer::timeout, this, [this] {
        place();
        raise();
        show();
    });
    connect(&project, &Project::rebuildMoved, this, &RebuildLine::follow);
    window.installEventFilter(this);
    below.installEventFilter(this);
    whenScaled(*this, [this] { place(); });
    follow();
}

/** Starts waiting with the first of the rebuilds that follow each other, and goes with the last one. */
void RebuildLine::follow() {
    const auto &rebuild = m_project.rebuild();
    if (!rebuild.isRunning) {
        m_delay->stop();
        hide();
    } else if (isHidden() && !m_delay->isActive()) {
        m_delay->start();
    }
    setAccessibleName(tr("Rebuilding: %1 of %2 steps").arg(rebuild.done).arg(rebuild.steps));
    update();
}

void RebuildLine::place() {
    const int height = scaled(3);
    setGeometry(0, m_below.mapTo(parentWidget(), QPoint()).y() - height, parentWidget()->width(), height);
}

bool RebuildLine::eventFilter(QObject *object, QEvent *event) {
    if (event->type() == QEvent::Resize || event->type() == QEvent::Move)
        place();
    return QWidget::eventFilter(object, event);
}

void RebuildLine::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.fillRect(rect(), palette().mid());
    const auto &rebuild = m_project.rebuild();
    // The step that runs counts half, so that something is seen from the start, also with a single step.
    const double part = std::min(1.0, (rebuild.done + 0.5) / std::max(1, rebuild.steps));
    const int length = int(width() * part);
    painter.fillRect(isRightToLeft() ? width() - length : 0, 0, length, height(), palette().highlight());
}

RebuildMode::RebuildMode(const ModeHost &host) : m_project(host.project), m_tree(host.tree), m_timeline(host.timeline) {
    setParent(&host.owner);
    m_banner = new LastGoodBanner;
    host.aboveView.insertWidget(0, m_banner);
    m_line = new RebuildLine(host.project, static_cast<QWidget &>(host.owner), *host.viewport.parentWidget());
    connect(&m_project, &Project::bodiesChanged, this, &RebuildMode::read); // after every rebuild, and when another project opens
    connect(&m_project, &Project::featuresChanged, this, &RebuildMode::read); // what a sketch lies on can go and come without a rebuild
    connect(m_banner, &LastGoodBanner::fixWanted, this, &RebuildMode::fixWanted);
    read();
    join(host.modes);
}

RebuildMode::~RebuildMode() {
    delete m_banner.data(); // the window may be deleting them already
    delete m_line.data();
}

/** Asks the core how the steps stand. */
void RebuildMode::read() {
    const auto state = readRebuildState(m_project.query(QStringLiteral("rebuild")).value_or(QByteArray()));
    if (state == m_state)
        return;
    if (state.unnamed > m_state.unnamed) // it is a fault of the app, and those who report one should have it in the log
        qWarning() << "Faces without a name of their own:" << state.unnamed;
    m_state = state;
    m_banner->showState(state);
    m_tree.showMarks(state.marks);
    m_timeline.showMarks(state.marks);
    emit stateChanged();
    announce();
}

std::optional<ModeStatus> RebuildMode::status() const {
    if (m_state.toCheck == 0 || !m_state.failed.isEmpty())
        return {};
    return ModeStatus{m_state.toCheck == 1 ? tr("1 step to check") : tr("%n steps to check", nullptr, m_state.toCheck), tr("Shows what changed and what can be done about it")};
}
