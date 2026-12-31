#include "step_edit.h"

#include "face_menu.h"
#include "interface_scale.h"
#include "project.h"
#include "screen_part.h"
#include "short_label.h"
#include "sketch_mode.h"
#include "sketch_part.h"
#include "theme.h"
#include "timeline.h"
#include "used_by.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QBoxLayout>
#include <QComboBox>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QTimer>

#include <functional>
#include <utility>

EditBanner::EditBanner(QWidget *parent) : QFrame(parent),
      m_text(new ShortLabel(ShortLabel::Takes)), m_back(new QPushButton(tr("Back to latest"))) {
    nameScreenPart(*this, QLatin1StringView("SCR-MODEL-04.E1"), tr("Editing an earlier step"));
    setBackgroundRole(QPalette::Base);
    setAutoFillBackground(true);
    m_text->setObjectName(QStringLiteral("editedStep"));
    auto bold = m_text->font();
    bold.setBold(true);
    m_text->setFont(bold);
    nameScreenPart(*m_back, QLatin1StringView("SCR-MODEL-04.E2"), tr("Back to latest"));
    m_back->setToolTip(tr("Keeps the changes to this step and goes back to the end of the history"));
    connect(m_back, &QPushButton::clicked, this, &EditBanner::backWanted);
    auto *layout = new QHBoxLayout(this);
    setScaledMargins(*layout, 10, 4, 8, 4);
    setScaledSpacing(*layout, 8);
    layout->addWidget(m_text, 1);
    layout->addWidget(m_back);
    hide();
}

void EditBanner::showStep(int number, int count, const QString &name) {
    m_text->showText(tr("Editing step %1 of %2 · %3").arg(number).arg(count).arg(name)); // "…" and a tooltip when there is no room
    setAccessibleDescription(m_text->text());
    if (!isVisible()) { // said once when it comes (A1)
        show();
        QAccessibleAnnouncementEvent event(this, tr("Editing step %1 of %2, %3").arg(number).arg(count).arg(name));
        QAccessible::updateAccessibility(&event);
    }
}

QString EditBanner::text() const { return m_text->text(); }

void EditBanner::addControl(QWidget &control) {
    auto *row = static_cast<QHBoxLayout *>(layout());
    row->insertWidget(row->indexOf(m_back), &control);
    setTabOrder(&control, m_back);
}

/** An amber frame of 2 px round the band, in the colour of the step in the timeline (SCR-MODEL-02 S6). */
void EditBanner::paintEvent(QPaintEvent *event) {
    QFrame::paintEvent(event);
    QPainter painter(this);
    const double width = scaled(2.0);
    painter.setPen(QPen(checkColour(palette()), width));
    painter.drawRect(QRectF(rect()).adjusted(width / 2, width / 2, -width / 2, -width / 2));
}

StepEdit::StepEdit(const ModeHost &host)
    : QObject(&host.owner), m_project(host.project), m_timeline(host.timeline), m_sketch(&host.modes.find<SketchPart>()->mode()),
      m_showModel(host.showModel), m_banner(new EditBanner), m_usedBy(new UsedByStrip(host.project)) {
    host.aboveView.insertWidget(0, m_banner);
    host.aboveView.insertWidget(0, m_usedBy); // under the toolbar, above the banner
    connect(m_usedBy, &UsedByStrip::stepWanted, this, &StepEdit::openBehind);
    connect(m_banner, &EditBanner::backWanted, this, [this] {
        if (!m_back)
            return;
        m_wantsLatest = true;
        m_back();
    });
    connect(m_sketch, &SketchMode::changed, this, &StepEdit::sketchChanged);
    connect(&host.timeline, &Timeline::editWanted, this, &StepEdit::edit);
    connect(&host.timeline, &Timeline::onlyWhenWanted, this, &StepEdit::onlyWhen);
    host.timeline.setPanelTypes([this](const QString &type) { return m_openers.contains(type); });
    connect(&m_project, &Project::featuresChanged, this, [this] {
        if (!m_edited.isEmpty())
            opened(m_edited, m_back); // renamed, or steps added or taken away before it
    });
    new FaceMenu(host, *this); // Edit on a face (R-HIST-015)
    join(host.modes);
}

StepEdit::~StepEdit() = default;

void StepEdit::offer(const QString &type, Opener opener) { m_openers.insert(type, std::move(opener)); }

void StepEdit::edit(const QString &step) {
    QString type;
    for (const auto &part : m_project.parts())
        for (const auto &feature : part.features)
            if (feature.id == step)
                type = feature.type;
    if (type == u"sketch") {
        m_showModel();
        m_sketch->open(step);
        return;
    }
    if (const auto opener = m_openers.constFind(type); opener != m_openers.constEnd() && (*opener)(step))
        return;
    m_project.showPlace(step, {}); // no panel opens it yet: it is selected and shown
}

void StepEdit::onlyWhen(const QString &step) {
    edit(step);
    if (m_edited != step)
        return;
    for (auto *condition : m_banner->window()->findChildren<QComboBox *>(QStringLiteral("condition")))
        if (condition->isVisible()) { // the panel that opened: its Condition row (R-PRM-013 C2, SCR-PARAM-04.E4)
            condition->setFocus(Qt::OtherFocusReason);
            return;
        }
}

void StepEdit::opened(const QString &step, std::function<void()> back) {
    m_edited = step;
    m_back = std::move(back);
    const auto parts = m_project.history();
    for (const auto &part : *parts)
        for (qsizetype i = 0; i < part.steps.size(); ++i)
            if (part.steps[i].id == step) {
                if (i + 1 < part.steps.size()) { // the last step has no banner (C5)
                    m_banner->showStep(int(i) + 1, int(part.steps.size()), part.steps[i].name);
                    m_timeline.showEdited(step);
                } else {
                    m_banner->hide();
                    m_timeline.showEdited({});
                }
                return;
            }
    closed(); // the step is gone
}

void StepEdit::closed() {
    m_edited.clear();
    m_back = nullptr;
    m_banner->hide();
    m_timeline.showEdited({});
    if (std::exchange(m_wantsLatest, false) && m_behind.isEmpty()) // Back to latest: the later steps are built again (R-HIST-013 C3)
        QTimer::singleShot(0, this, [this] {
            if (m_edited.isEmpty())
                m_timeline.rollToEnd();
        });
    if (!m_behind.isEmpty() && !m_sketch->sketch()) // back to the sketch that the panel was opened from, once the tool has ended
        QTimer::singleShot(0, this, [this] {
            if (const auto sketch = std::exchange(m_behind, {}); !sketch.isEmpty() && !m_sketch->sketch())
                m_sketch->open(sketch);
        });
}

/** A chip of the Used by strip: the sketch makes way for the panel of the step and opens again when it closes (R-HIST-014 C2). */
void StepEdit::openBehind(const QString &step) {
    const auto &open = m_sketch->sketch();
    if (!open)
        return;
    const auto sketch = open->id;
    m_sketch->finish();
    m_behind = sketch;
    edit(step);
    if (m_edited != step) { // no panel opens it: the sketch stays
        m_behind.clear();
        m_sketch->open(sketch);
    }
}

/** An earlier sketch that opens has the banner too; Back to latest finishes it. */
void StepEdit::sketchChanged() {
    const auto &sketch = m_sketch->sketch();
    if (sketch && sketch->id != m_edited)
        opened(sketch->id, [this] { m_sketch->finish(); });
    else if (!sketch && !m_lastSketch.isEmpty() && m_edited == m_lastSketch)
        closed();
    if ((sketch ? sketch->id : QString()) != m_usedBy->sketch())
        m_usedBy->showFor(sketch ? sketch->id : QString()); // the steps built on it (R-HIST-014 C1)
    m_lastSketch = sketch ? sketch->id : QString();
}

QString settingText(const Project &project, const QJsonObject &settings, const QJsonObject &formulas, const QString &key) {
    if (const auto formula = formulas[key].toObject()[QLatin1String("formula")].toString(); !formula.isEmpty())
        return formula;
    return project.show(settings[key].toDouble()).text;
}
