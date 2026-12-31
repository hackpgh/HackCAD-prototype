#include "explode_mode.h"

#include "assembly_scene.h"
#include "assembly_work.h"
#include "explode_panel.h"
#include "exploded_view.h"
#include "project.h"

#include <QBoxLayout>
#include <QJsonArray>
#include <QKeyEvent>
#include <QMouseEvent>

#include <optional>
#include <string>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

/** What a path leads to and everything around it, the nearest first. */
QStringList withParents(QString path) {
    QStringList all;
    for (; !path.isEmpty(); path = AssemblyList::parentOf(path))
        all << path;
    return all;
}

} // namespace

ExplodeMode::ExplodeMode(const ModeHost &host, AssemblyWork &work, QObject *parent)
    : QObject(parent), m_project(host.project), m_work(work), m_view(host.viewport), m_panel(new ExplodePanel),
      m_exploded(new ExplodedView(host.viewport, this,
                                  {.scene = [&work]() -> const render::Scene & { return work.scene(); },
                                   .names = [](const std::string &id) { return withParents(assembly_scene::pathOf(id)); }})),
      m_check(new InterferenceCheck(host.project, this)), m_openProperties(host.openProperties),
      m_reader(host.project, u"build_order"_s, [this](const QJsonObject &answer) { takeOrder(answer); }) {
    host.properties.insertWidget(host.properties.count() - 1, m_panel, 1);
    m_panel->hide();
    setShown(false);
    m_view.addLayer(*this, Rank::Mates);
    m_view.keep(*this);
    host.onNarrowChanged([this] { m_opened = m_isOpen && m_openProperties(true); });

    connect(&host.project, &Project::changed, this, &ExplodeMode::changed);
    connect(&host.project, &Project::bodiesChanged, this, &ExplodeMode::changed);
    connect(&host.project, &Project::rebuildMoved, this, [this] {
        if (!m_isCurrent && !m_reader.isRunning())
            readOrder();
    }, Qt::QueuedConnection);
    connect(&work, &AssemblyWork::listChanged, this, &ExplodeMode::showCheck);
    connect(&work, &AssemblyWork::choiceChanged, this, [this] {
        if (m_isOpen && m_work.open() != m_group)
            changed(); // the parts of the open sub-assembly have steps of their own (C7)
    });
    connect(&work, &AssemblyWork::drawn, m_exploded, &ExplodedView::refresh);
    connect(m_exploded, &ExplodedView::moved, this, &ExplodeMode::showMoved);
    connect(m_check, &InterferenceCheck::changed, this, &ExplodeMode::showCheck);

    const auto *controls = &m_panel->controls();
    connect(controls, &ExplodeControls::shareWanted, m_exploded, &ExplodedView::setShare);
    connect(controls, &ExplodeControls::playWanted, m_exploded, &ExplodedView::swing);
    connect(controls, &ExplodeControls::stepWanted, m_exploded, &ExplodedView::step);
    connect(controls, &ExplodeControls::rowMoved, this, &ExplodeMode::moveRow);
    connect(m_panel, &ExplodePanel::checkWanted, this, [this] { m_check->start(m_panel->positions(), m_panel->references()); });
    connect(m_panel, &ExplodePanel::stopWanted, m_check, &InterferenceCheck::stop);
    connect(m_panel, &ExplodePanel::optionsChanged, this, [this] {
        m_check->clear(); // it says nothing about these positions or bodies
    });
    connect(m_panel, &ExplodePanel::showWanted, this, &ExplodeMode::showPlace);
    join(host.modes);
}

ExplodeMode::~ExplodeMode() = default;

void ExplodeMode::open() {
    if (m_isOpen || !m_work.isShown())
        return;
    emit opening();
    m_isOpen = true;
    m_before = m_view.place();
    m_panel->showProblem({});
    m_panel->show();
    m_opened = m_openProperties(true);
    setShown(true);
    showCheck();
    changed();
    m_view.setFocus(); // for Space and the arrows
    announce();
    emit openChanged();
}

void ExplodeMode::openCheck() {
    open();
    if (m_isOpen)
        m_panel->enterCheck();
}

void ExplodeMode::close() {
    if (!m_isOpen)
        return;
    m_isOpen = m_isCurrent = false;
    m_reader.cancel();
    m_check->stop();
    setShown(false);
    m_exploded->setSteps({});
    m_exploded->together();
    standAsChecked(false);
    m_panel->hide();
    if (m_before)
        m_view.goTo(*std::exchange(m_before, std::nullopt));
    if (std::exchange(m_opened, false))
        m_openProperties(false);
    m_view.update();
    announce();
    emit openChanged();
}

/** The assembly is different: the order is read again, and what is apart is made anew when it comes. */
void ExplodeMode::changed() {
    m_isCurrent = false;
    m_reader.cancel();
    readOrder();
}

void ExplodeMode::readOrder() {
    if (!m_isOpen)
        return;
    m_group = m_work.open();
    // While the project rebuilds the core refuses, and its end asks again.
    m_reader.read({{u"of"_s, u"assembly"_s}, {u"open"_s, QJsonArray::fromStringList(withParents(m_group))}});
}

void ExplodeMode::takeOrder(const QJsonObject &answer) {
    m_isCurrent = true;
    const auto steps = buildSteps(answer);
    if (steps != m_exploded->steps() || m_panel->controls().order().count() != steps.size())
        m_panel->controls().showSteps(steps);
    m_exploded->setSteps(steps);
}

/** How many bodies a check looks at: those of the parts that are seen, or those of Model while nothing is placed. */
int ExplodeMode::bodiesToCheck() const {
    const auto &list = m_work.list();
    if (list.places.isEmpty())
        return int(m_view.bodies().bodies().size());
    int count = 0;
    for (const auto &place : list.places) {
        const auto *source = list.source(place.source);
        if (place.missing || !source) // a hidden part is checked too
            continue;
        bool isReference = source->process == u"ref"_s;
        for (const auto &path : withParents(place.path))
            if (const auto *one = list.instance(path))
                isReference = isReference || one->mode == u"reference"_s;
        if (!isReference || m_panel->references())
            count += int(source->bodies.size());
    }
    return count;
}

void ExplodeMode::showCheck() {
    if (!m_isOpen)
        return;
    m_panel->showBodies(bodiesToCheck(), !m_work.list().places.isEmpty());
    m_panel->showCheck(*m_check);
    const auto &found = m_check->found();
    const bool isTrue = found && !m_check->isOutOfDate();
    m_marks.show(isTrue ? found->overlaps : QList<FitPlace>());
    standAsChecked(isTrue && m_exploded->isTogether());
    m_view.update();
}

/** Shows the parts where the check had them, so that its marks lie on them; the assembly itself is not changed. */
void ExplodeMode::standAsChecked(bool stands) {
    const auto placed = stands && m_check->found() ? AssemblyWork::placedIn(m_check->found()->stand) : QHash<QString, render::Placement>();
    const bool wants = !placed.isEmpty(), did = std::exchange(m_standsElse, wants);
    if (wants || did)
        m_work.showElsewhere(placed);
}

void ExplodeMode::showMoved() {
    if (!m_isOpen)
        return;
    m_panel->controls().showPlace(*m_exploded);
    if (m_standsElse && !m_exploded->isTogether())
        standAsChecked(false); // they come apart from where they stand
}

void ExplodeMode::showPlace(const FitPlace &place) {
    m_exploded->together();
    standAsChecked(!m_check->isOutOfDate());
    zoomTo(m_view, place.bounds());
}

void ExplodeMode::moveRow(int from, int to) {
    QStringList bodies;
    for (const auto &step : m_exploded->steps())
        bodies << step.body;
    if (from < 0 || to < 0 || from >= bodies.size() || to >= bodies.size())
        return;
    bodies.move(from, to);
    const bool done = m_work.run(u"set_build_order"_s, {{u"of"_s, u"assembly"_s}, {u"bodies"_s, QJsonArray::fromStringList(bodies)}});
    m_panel->showProblem(done ? QString() : m_project.problem());
    if (!done)
        m_panel->controls().showSteps(m_exploded->steps()); // the row goes back
}

std::optional<QString> ExplodeMode::hint() const {
    if (!m_isOpen)
        return {};
    return tr("Space switches between assembled and exploded · left and right arrows step · Esc closes");
}

std::optional<QString> ExplodeMode::name() const { return m_isOpen ? std::optional(QString()) : std::nullopt; }
std::optional<QString> ExplodeMode::properties() const { return m_isOpen ? std::optional(QString()) : std::nullopt; }

void ExplodeMode::draw(render::View &view, const ViewColours &colours) {
    if (!m_exploded->isTogether())
        m_exploded->tintCurrent(view, colours);
    else if (m_standsElse || (m_check->found() && AssemblyWork::placedIn(m_check->found()->stand).isEmpty()))
        m_marks.draw(view, colours, m_view); // where the parts are shown as the check had them
}

/** A press on a chosen part would drag it. */
bool ExplodeMode::press(const QMouseEvent &event, bool twice) {
    if (!m_isOpen || twice || event.button() != Qt::LeftButton)
        return false;
    const auto hit = m_view.pickAt(event.position());
    return hit && m_work.chosen().contains(AssemblyList::unitIn(assembly_scene::pathOf(hit->item.body), m_work.open()));
}

bool ExplodeMode::key(QKeyEvent &event) {
    if (!m_isOpen)
        return false;
    if (m_exploded->key(event))
        return true;
    switch (event.key()) { // the other keys that move what is chosen
    case Qt::Key_Left:
    case Qt::Key_Right:
    case Qt::Key_Up:
    case Qt::Key_Down:
    case Qt::Key_PageUp:
    case Qt::Key_PageDown:
        event.accept();
        return true;
    default:
        return false;
    }
}
