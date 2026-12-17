#include "split_view.h"

#include "interface_scale.h"
#include "screen_part.h"
#include "step_pictures.h"
#include "theme.h"
#include "timeline.h"
#include "viewport.h"
#include "workspace_mode.h"

#include <QBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QToolButton>
#include <QWidget>

#include <utility>
#include <vector>

namespace {

render::Colour colour(const QColor &c) { return {c.redF(), c.greenF(), c.blueF(), c.alphaF()}; }

} // namespace

SplitView::SplitView(const ModeHost &host, StepPictures &pictures, QObject *parent)
    : QObject(parent), m_project(host.project), m_pictures(pictures), m_main(host.viewport), m_timeline(host.timeline), m_middle(host.aboveView) {
    connect(&m_pictures, &StepPictures::shapesChanged, this, [this] {
        if (!isOpen())
            return;
        if (m_pictures.shapes().part == m_timeline.part() && !m_pictures.step(m_step) && !m_pictures.isReading())
            close(); // the step is gone
        else
            showStep();
    });
    connect(&m_main, &Viewport::cameraChanged, this, [this] {
        if (isOpen() && m_left)
            follow(m_main, *m_left);
    });
}

SplitView::~SplitView() {
    if (isOpen())
        m_timeline.setClickHandler({});
}

Viewport *SplitView::left() const { return m_left; }

QWidget *SplitView::header() const { return m_header; }

void SplitView::build() {
    auto *centre = m_main.parentWidget();
    m_header = new QWidget(centre);
    nameScreenPart(*m_header, QLatin1StringView("SCR-MODEL-03"), tr("Split view"));
    auto *row = new QHBoxLayout(m_header);
    setScaledMargins(*row, 4);
    m_leftLabel = new QLabel(m_header);
    m_leftLabel->setObjectName(QStringLiteral("splitLeftLabel"));
    m_notBuilt = new QLabel(m_header);
    m_notBuilt->setObjectName(QStringLiteral("splitNotBuilt"));
    m_notBuilt->hide();
    m_link = new QToolButton(m_header);
    nameScreenPart(*m_link, QLatin1StringView("SCR-MODEL-03.E3"), tr("Cameras linked"));
    m_link->setCheckable(true);
    m_link->setChecked(true);
    m_link->setAutoRaise(true);
    m_link->setToolTip(tr("Click to move the two views separately"));
    connect(m_link, &QToolButton::clicked, this, [this](bool on) { setLinked(on); });
    m_rightLabel = new QLabel(m_header);
    m_rightLabel->setObjectName(QStringLiteral("SCR-MODEL-03.E2")); // the label of the right pane, which is the view itself
    m_close = new QToolButton(m_header);
    nameScreenPart(*m_close, QLatin1StringView("SCR-MODEL-03.E4"), tr("Close split"));
    m_close->setText(tr("Close split (V)"));
    m_close->setAutoRaise(true);
    connect(m_close, &QToolButton::clicked, this, &SplitView::close);
    row->addWidget(m_leftLabel);
    row->addWidget(m_notBuilt);
    row->addStretch(1);
    row->addWidget(m_link);
    row->addStretch(1);
    row->addWidget(m_rightLabel);
    row->addWidget(m_close);
    m_header->hide();

    // In the same widget as the 3D view, whose window cannot move to another one; created at its place, as that one was.
    m_left = new Viewport(m_project, m_ownSelection, centre, Viewport::Without::ProjectBodies);
    nameScreenPart(*m_left, QLatin1StringView("SCR-MODEL-03.E1"), QString());
    m_left->hide();
    m_left->addLayer(m_changes, ViewLayer::Rank::Repair);
    connect(m_left, &Viewport::cameraChanged, this, [this] {
        if (isOpen())
            follow(*m_left, m_main);
    });
}

void SplitView::open(const QString &step) {
    if (step.isEmpty())
        return;
    const bool opening = !isOpen();
    m_step = step;
    if (opening) {
        if (!m_left)
            build();
        const int at = m_middle.indexOf(&m_main);
        m_mainName = m_main.accessibleName();
        m_row = new QHBoxLayout;
        m_row->setSpacing(scaled(2));
        m_middle.removeWidget(&m_main);
        m_middle.insertLayout(at, m_row, 1);
        m_middle.insertWidget(at, m_header);
        m_row->addWidget(m_left, 1);
        m_row->addWidget(&m_main, 1);
        m_header->show();
        m_left->show();
        m_left->setCamera(m_main.camera()); // S1
        m_timeline.setClickHandler([this](const QString &other) {
            open(other); // C7: the history is not rolled back
            return true;
        });
    }
    showStep();
    if (opening)
        emit openChanged();
}

void SplitView::close() {
    if (!isOpen())
        return;
    m_step.clear();
    m_timeline.setClickHandler({});
    const int at = m_middle.indexOf(m_row);
    m_row->removeWidget(m_left);
    m_row->removeWidget(&m_main);
    m_middle.removeItem(m_row);
    delete std::exchange(m_row, nullptr);
    m_middle.removeWidget(m_header);
    m_header->hide();
    m_left->hide();
    m_middle.insertWidget(at - 1, &m_main, 1); // where the header was
    m_main.setAccessibleName(m_mainName);
    m_main.setFocus();
    emit openChanged();
}

void SplitView::setLinked(bool linked) {
    m_linked = linked;
    if (m_link) {
        m_link->setChecked(linked);
        m_link->setText(linked ? tr("Cameras linked") : tr("Cameras separate"));
        m_link->setAccessibleName(m_link->text());
    }
    if (linked && isOpen())
        follow(m_main, *m_left);
}

QString SplitView::shownStep() const {
    // S2: a step that is not built shows the last one that was built before it.
    QString shown;
    for (const auto &one : m_pictures.shapes().steps) {
        if (one.isBuilt() && !one.bodies.isEmpty())
            shown = one.id;
        if (one.id == m_step)
            break;
    }
    return shown;
}

void SplitView::showStep() {
    const auto shown = shownStep();
    m_left->setBodies(m_pictures.sceneOf(shown));
    const auto *one = m_pictures.step(m_step);
    const bool built = one && one->isBuilt();
    m_notBuilt->setText(one && !built ? tr("%1 could not be built").arg(one->name) : QString());
    m_notBuilt->setVisible(one && !built);
    showLabels();
    m_left->update();
}

void SplitView::showLabels() {
    const auto place = m_timeline.placeOf(m_step);
    m_leftLabel->setText(place);
    m_left->setAccessibleName(place);
    const auto right = m_timeline.isRolledBack() ? tr("Part as rolled back") : tr("Finished part");
    m_rightLabel->setText(right);
    m_main.setAccessibleName(right);
    setLinked(m_linked);
}

void SplitView::follow(Viewport &from, Viewport &to) {
    if (!m_linked || m_following)
        return;
    m_following = true;
    to.setCamera(from.camera());
    m_following = false;
}

void SplitView::Changes::draw(render::View &view, const ViewColours &colours) {
    // Orange is what the step changed and nothing else (UXR-MODEL-003 C1); the left view selects nothing.
    view.style.selected_face = colour(colours.changedFace);
    view.style.selected_edge = colour(colours.changed);
    const auto *one = m_split.m_pictures.step(m_split.m_step);
    view.selected = one && one->isBuilt() ? m_split.m_pictures.changedOf(m_split.m_step) : std::vector<render::Item>{};
}

bool SplitView::Changes::click(const QPointF &) {
    // C8: a face opens the step that made it; nothing else is done here.
    const auto &face = m_split.m_left->hovered();
    if (!face || face->kind != render::Kind::face)
        return true;
    const auto maker = m_split.m_pictures.makerOf(m_split.shownStep(), *face);
    if (maker.isEmpty())
        return true;
    auto &timeline = m_split.m_timeline;
    m_split.close();
    timeline.edit(maker);
    return true;
}
