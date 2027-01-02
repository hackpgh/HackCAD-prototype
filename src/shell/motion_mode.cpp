#include "motion_mode.h"

#include "assembly_scene.h"
#include "assembly_work.h"
#include "motion_panel.h"
#include "motion_player.h"
#include "motion_studies.h"
#include "project.h"
#include "theme.h"

#include <QBoxLayout>
#include <QJsonArray>
#include <QKeyEvent>
#include <QMouseEvent>

#include <algorithm>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

MotionMode::MotionMode(const ModeHost &host, AssemblyWork &work, const MateKeeping &keeping, QObject *parent)
    : QObject(parent), m_work(work), m_view(host.viewport), m_studies(new MotionStudies(host.project, keeping, this)),
      m_player(new MotionPlayer([&view = host.viewport] { return view.wantsNoMotion(); }, this)), m_panel(new MotionPanel(host.project, *m_player)),
      m_card(new MotionCard(*m_player)), m_openProperties(host.openProperties) {
    host.properties.insertWidget(host.properties.count() - 1, m_panel, 1);
    m_panel->hide();
    host.aboveView.insertWidget(host.aboveView.indexOf(&host.viewport) + 1, m_card);
    setShown(false);
    m_view.addLayer(*this, Rank::Mates);
    m_view.keep(*this);
    host.onNarrowChanged([this] { m_opened = m_isOpen && m_openProperties(true); });

    connect(m_studies, &MotionStudies::listChanged, this, &MotionMode::showResult);
    connect(m_studies, &MotionStudies::resultChanged, this, &MotionMode::showResult);
    connect(m_studies, &MotionStudies::checked, this, &MotionMode::setStop);
    // With reduced motion nothing begins to move by itself (UXR-MOTION-002 C1).
    connect(m_studies, &MotionStudies::moved, this, [this](bool plays) {
        if (m_isOpen && plays && shownRun() && !m_player->wantsNoMotion())
            m_player->play();
    });
    connect(m_player, &MotionPlayer::moved, this, [this] {
        if (!m_isGoing)
            m_found.reset();
        showMoment();
    });
    connect(m_player, &MotionPlayer::stopped, this, &MotionMode::showContact);
    connect(m_player, &MotionPlayer::stateChanged, this, [this] { announce(); });

    connect(m_card, &MotionCard::runWanted, m_studies, [this] { m_studies->run(true); });
    connect(m_card, &MotionCard::curvesWanted, m_studies, [this](const QList<MotionWay> &ways) {
        QJsonArray plots;
        for (const auto &way : ways)
            plots << way.json();
        m_studies->edit({{u"plots"_s, plots}});
    });
    connect(m_panel, &MotionPanel::testWanted, m_studies, [this](const QJsonObject &asked) {
        if (m_studies->take(asked))
            m_studies->run(true);
    });
    connect(m_panel, &MotionPanel::studyWanted, m_studies, &MotionStudies::choose);
    connect(m_panel, &MotionPanel::removeWanted, m_studies, &MotionStudies::remove);
    connect(m_panel, &MotionPanel::runWanted, m_studies, [this] { m_studies->run(true); });
    connect(m_panel, &MotionPanel::stopWanted, m_studies, &MotionStudies::cancel);
    connect(m_panel, &MotionPanel::allWanted, m_studies, &MotionStudies::checkAll);
    connect(m_panel, &MotionPanel::changeWanted, this, &MotionMode::change);
    connect(m_panel, &MotionPanel::foundWanted, this, &MotionMode::showFound);
    connect(m_panel, &MotionPanel::overlapWanted, this, [this](const FitPlace &place) { showFound({.place = place, .words = {}, .time = 0, .stand = {}, .again = {}}, true); });
    connect(m_panel, &MotionPanel::coloursChanged, this, &MotionMode::showResult, Qt::QueuedConnection);
    connect(m_panel, &MotionPanel::jointWanted, this, &MotionMode::jointWanted);
    join(host.modes);
}

MotionMode::~MotionMode() = default;

void MotionMode::open() {
    if (m_isOpen || !m_work.isShown())
        return;
    m_isOpen = true;
    m_before = m_view.place();
    m_panel->show();
    m_opened = m_openProperties(true);
    setShown(true);
    showResult();
    m_view.setFocus();
    announce();
    emit openChanged();
}

void MotionMode::close() {
    if (!m_isOpen)
        return;
    m_isOpen = false;
    m_player->pause();
    m_studies->cancel();
    setShown(false);
    m_found.reset();
    m_player->seek(0);
    showMoment();
    m_panel->hide();
    if (m_card)
        m_card->hide();
    if (m_before)
        m_view.goTo(*std::exchange(m_before, std::nullopt));
    if (std::exchange(m_opened, false))
        m_openProperties(false);
    m_view.update();
    announce();
    emit openChanged();
}

/** The run that the view can show: one of the model as it is now. */
const MotionRun *MotionMode::shownRun() const {
    const auto *result = m_studies->result();
    return m_isOpen && result && result->run && result->run->hasMoved() && !result->isOutOfDate ? &*result->run : nullptr;
}

void MotionMode::showResult() {
    if (!m_isOpen)
        return;
    const auto *result = m_studies->result();
    const auto *run = result && result->run ? &*result->run : nullptr;
    const auto key = run ? m_studies->chosen()->id + run->key : QString();
    if (key != std::exchange(m_playedKey, key)) {
        m_player->setLength(run ? run->length() : 0);
        setStop();
    }
    if (!shownRun()) {
        m_player->pause();
        m_found.reset();
    }
    m_panel->showStudies(*m_studies);
    if (m_card)
        m_card->showStudies(*m_studies);
    showMoment();
    announce();
}

// trace: R-MOT-009.C3, SCR-MOTION-01.S3
void MotionMode::setStop() {
    const auto *result = m_studies->result();
    if (!result || result->check != MotionResult::Check::done || result->collisions.contacts.isEmpty())
        return;
    m_player->setStop(std::ranges::min_element(result->collisions.contacts, {}, &MotionCollisions::Found::time)->time);
}

/** Draws the parts where the study has them at this moment. The project itself is not changed. */
// trace: R-MOT-008.C3
void MotionMode::showMoment() {
    QHash<QString, render::Placement> stand;
    const auto *run = shownRun();
    if (run && m_found && !m_found->stand.isEmpty())
        stand = m_found->stand;
    else if (run && (m_player->seconds() > 0 || m_player->isPlaying() || m_studies->chosen()->kind == "custom"_L1))
        stand = run->standAt(run->placeOf(m_player->seconds()));
    m_marks.show(run && m_found && m_found->isContact ? QList{m_found->place} : QList<FitPlace>());
    const bool wants = !stand.isEmpty(), did = std::exchange(m_standsElse, wants);
    if (wants || did)
        m_work.showElsewhere(stand);
    m_view.update();
}

/** The player stopped at the first contact: both parts are marked there. */
void MotionMode::showContact() {
    const auto *result = m_studies->result();
    if (!shownRun() || result->collisions.contacts.isEmpty())
        return;
    const auto first = std::ranges::min_element(result->collisions.contacts, {}, &MotionCollisions::Found::time);
    m_found = Shown{.place = first->place, .stand = first->stand, .isContact = true};
    showMoment();
    announce();
}

// trace: SCR-MOTION-01.I2
void MotionMode::showFound(const MotionCollisions::Found &found, bool isContact) {
    m_player->pause();
    m_found = Shown{.place = found.place, .stand = found.stand, .isContact = isContact};
    m_isGoing = true;
    m_player->seek(found.time);
    m_isGoing = false;
    if (isContact)
        zoomTo(m_view, found.place.bounds());
}

/** What is checked or moved is different: a study that was run is run again, without playing it. */
void MotionMode::change(const QJsonObject &change) {
    const bool wasRun = m_studies->result() || m_studies->isRunning();
    if (m_studies->edit(change) && wasRun)
        m_studies->run(false);
}

std::optional<QString> MotionMode::hint() const {
    if (!m_isOpen)
        return {};
    if (m_studies->isRunning())
        return tr("Working out the motion… · Esc stops it");
    if (shownRun())
        return tr("Drag the scrubber to move the model to any moment · Space plays and pauses · Esc closes");
    return tr("Choose a quick test, or drag a part to see what moves with it · Esc closes");
}

std::optional<QString> MotionMode::name() const { return m_isOpen ? std::optional(QString()) : std::nullopt; }
std::optional<QString> MotionMode::properties() const { return m_isOpen ? std::optional(QString()) : std::nullopt; }

void MotionMode::escape() {
    if (m_studies->isRunning())
        m_studies->cancel();
    else
        close();
}

void MotionMode::draw(render::View &view, const ViewColours &colours) {
    if (!m_found || !shownRun())
        return;
    const auto tint = m_found->isContact ? wrongColour(m_view.palette()) : checkColour(m_view.palette());
    for (const auto &[id, body] : m_work.scene().bodies())
        if (const auto name = QString::fromStdString(id); name == m_found->place.first || name == m_found->place.second)
            view.colours[id] = {tint.redF(), tint.greenF(), tint.blueF(), 1};
    m_marks.draw(view, colours, m_view);
}

/** A press on a chosen part would drag it from where it only seems to be. At the start of a study it stands there, and can be dragged. */
// trace: R-MOT-008.C10
bool MotionMode::press(const QMouseEvent &event, bool twice) {
    if (!m_isOpen || !m_standsElse || twice || event.button() != Qt::LeftButton)
        return false;
    const auto hit = m_view.pickAt(event.position());
    return hit && m_work.chosen().contains(AssemblyList::unitIn(assembly_scene::pathOf(hit->item.body), m_work.open()));
}

bool MotionMode::key(QKeyEvent &event) {
    if (!shownRun() || (event.modifiers() & ~Qt::KeypadModifier) != Qt::NoModifier)
        return false;
    const bool isMoving = m_standsElse || m_work.chosen().isEmpty() || event.key() == Qt::Key_Space; // or else the arrows move the chosen part
    if (!isMoving || (event.type() == QEvent::KeyPress && !m_player->use(event.key())))
        return false;
    event.accept();
    return true;
}
