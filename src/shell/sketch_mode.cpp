#include "sketch_mode.h"

#include "sketch_links.h"

#include "sketch_command.h"
#include "sketch_targets.h"
#include "sketch_tool.h"
#include "sketch_turning.h"
#include "sketch_values.h"
#include "theme.h"

#include <QAction>
#include <QApplication>
#include <QJsonArray>
#include <QJsonObject>

#include <algorithm>
#include <optional>
#include <utility>
#include <vector>

SketchMode::SketchMode(Project &project, Selection &selection, ToolRegister &tools, Viewport &viewport)
    : m_project(project), m_selection(selection), m_tools(tools), m_rules(new SketchRules(project, this)), m_turning(new SketchTurning(project, this)),
      m_helpers(new SketchHelpers(project, *m_rules, viewport, this)),
      m_placement(new SketchPlacement(project, selection, tools, m_canvas, m_note, viewport, m_helpers)) {
    viewport.addLayer(*this, Rank::Sketch);
    tools.build(QStringLiteral("sketch"), [this] { m_placement->begin(); }, [this] { m_placement->end(); }, m_helpers); // which go when the view or this does
    connect(m_placement, &SketchPlacement::changed, this, &SketchMode::changed);
    connect(m_placement, &SketchPlacement::placed, this, [this](const QString &sketch, const std::optional<render::Vec3> &at) {
        m_clicked = at;
        open(sketch);
    });
    connect(m_placement, &SketchPlacement::attached, this, [this] {
        share();
        m_helpers->view.setFocus();
        emit changed();
    });
    connect(&m_helpers->enter, &QAction::triggered, this, &SketchMode::enter);
    connect(&m_note, &SketchNote::changed, this, &SketchMode::changed);
    connect(&m_helpers->pace, &SketchPace::changed, this, &SketchMode::changed);
    connect(m_helpers, &SketchHelpers::toolSaid, this, &SketchMode::say);
    connect(m_helpers, &SketchHelpers::toolChanged, this, [this] {
        m_canvas.hideText(m_helpers->text.edited());
        share();
        m_note.moveOn();
        emit changed();
    });
    connect(&m_helpers->picks, &SketchPicks::said, this, &SketchMode::say);
    connect(&m_helpers->picks, &SketchPicks::selectedAlone, &selection, [&selection] { selection.clear(); });
    connect(&m_helpers->picks, &SketchPicks::changed, this, [this] {
        if (!m_helpers->picks.items().isEmpty()) {
            m_rules->choose({});
            m_rules->keepOld();
        }
        m_note.moveOn();
        emit changed();
    });
    connect(&m_helpers->picks, &SketchPicks::textWanted, m_helpers, [this](const QString &line) { // after the click that asks for it
        useTool({});
        m_helpers->text.edit(line);
    }, Qt::QueuedConnection);
    connect(&m_helpers->picks, &SketchPicks::dropped, this, &SketchMode::read);
    connect(m_rules, &SketchRules::said, this, &SketchMode::say);
    connect(m_rules, &SketchRules::changed, m_helpers, [this] {
        showStates();
        shareKeys();
    }); // these two end with the helpers, as they need the view
    connect(m_rules, &SketchRules::marked, m_helpers, [this] {
        m_helpers->view.update();
        emit changed();
    });
    connect(&m_helpers->marks, &SketchMarks::clicked, this, [this](const QString &rule, bool also) {
        m_helpers->picks.clear(); // so that the list has all rules, and this one among them
        also ? m_rules->chooseAlso(rule) : m_rules->choose(rule);
    });
    connect(&m_helpers->constrain, &SketchConstrain::said, this, &SketchMode::say);
    connect(&m_helpers->sizes, &SketchSizes::said, this, &SketchMode::say);
    connect(&m_helpers->sizes, &SketchSizes::toleranceWanted, this, &SketchMode::toleranceWanted);
    connect(&m_helpers->origin, &SketchOrigin::said, this, &SketchMode::say);
    m_helpers->origin.setGrid([this](const render::Vec2 &point) { return m_canvas.crossingNear(point); });
    connect(&m_helpers->constrain, &SketchConstrain::constructionWanted, this, &SketchMode::switchConstruction);
    connect(&m_helpers->constrain, &SketchConstrain::breakWanted, &m_helpers->projecting, &SketchProject::breakLinks);
    connect(&m_helpers->constrain, &SketchConstrain::sourceWanted, this, [this](const QString &entity) {
        m_helpers->picks.clear();
        m_helpers->projecting.pickSource(entity, m_rules->nameOf(entity));
    });
    connect(&m_helpers->constrain, &SketchConstrain::repeatWanted, this, [this] {
        if (m_last.isEmpty())
            say(tr("Space repeats the last tool. Pick one first, or select shapes to see which rules fit"));
        else
            useTool(m_last);
    });
    connect(&project, &Project::changed, this, &SketchMode::read);
    connect(m_helpers, &QObject::destroyed, this, [this] { // the view is going; nobody is told, as a whole window may go with it
        m_sketch.reset();
    });
    connect(m_turning, &SketchTurning::changed, this, [this] {
        m_canvas.setTurningFaults(m_turning->faults());
        if (m_helpers)
            m_helpers->view.update();
        emit changed();
    });
    share();
}

SketchMode::~SketchMode() {
    if (m_helpers)
        disconnect(m_helpers, nullptr, this, nullptr);
    delete m_placement.data(); // with its offer, before the helpers
    delete m_helpers.data();
}

QString SketchMode::tool() const {
    if (!m_helpers)
        return {};
    const auto *on = m_helpers->familyOn();
    return on ? on->active() : QString();
}

QString SketchMode::hint() const {
    const auto said = shapesHint();
    if (!isLarge())
        return said;
    const auto large = tr("Large part: it rebuilds when you let go"); // R-HIST-017 C2, SCR-MODEL-04.S4
    return said.isEmpty() ? large : tr("%1 · %2").arg(large, said);
}

QString SketchMode::shapesHint() const {
    if (m_rules->question())
        return m_rules->conflict(); // until there is an answer
    if (!m_note.text().isEmpty())
        return m_note.text();
    if (isPicking())
        return m_placement->hint();
    if (!m_sketch)
        return {};
    if (isCrossing())
        return tr("This outline crosses itself here");
    if (const auto *on = m_helpers->familyOn())
        return on->hint();
    if (m_helpers->picks.hasSpline())
        return tr("Double-click a spline to add a point · Delete takes the selected points away");
    if (m_helpers->picks.hasText())
        return tr("Double-click changes the text · Drag moves it · Delete removes it");
    if (!m_rules->chosen().isEmpty())
        return tr("Delete removes this rule · The eye in the list hides its mark · Esc selects nothing");
    if (const auto link = linkHint(); !link.isEmpty())
        return link;
    if (const auto &items = m_helpers->picks.items(); !items.isEmpty())
        if (const auto *overlay = m_sketch->overlay(overlayOf(entityOf(m_sketch->entities, items.last().entity)))) {
            if (overlay->sketch.isEmpty())
                return tr("Reference to %1 · It stays as it is when the library changes · Right-click for Move, Turn, Mirror, Hide and Copy into sketch")
                    .arg(overlay->name);
            return overlay->lost ? tr("The sketch %1 that this reference shows is gone · Right-click to copy or remove it").arg(overlay->name)
                                 : tr("Reference to %1 · It follows that sketch · Right-click for Move, Turn, Mirror, Hide and Copy into sketch").arg(overlay->name);
        }
    if (const auto &items = m_helpers->picks.items(); !items.isEmpty() && entityOf(m_sketch->entities, items.last().entity).contains(QLatin1String("pattern")))
        return tr("A copy in a pattern: it follows its original · Right-click breaks its link · Properties changes the pattern");
    if (const auto freedom = sayFreedom(*m_rules, m_helpers->picks.items()); !freedom.isEmpty())
        return tr("%1 · Space shows the rules that fit").arg(freedom);
    if (!m_helpers->picks.items().isEmpty())
        return tr("Space shows the rules that fit · Shift-click selects more · Esc selects nothing");
    if (const auto conflict = m_rules->conflict(); !conflict.isEmpty())
        return conflict;
    if (const auto lost = lostHint(); !lost.isEmpty())
        return lost;
    if (m_turning->isOpen())
        return turningHint();
    return m_sketch->entities.isEmpty() ? tr("Press L and click where a line starts, or pick another tool")
                                        : tr("Click selects, a drag moves what the rules let move · Enter or Esc finishes the sketch");
}

QString SketchMode::turningProblem() const { return m_turning->isEmpty() ? QString() : m_turning->problem(); }

/** What comes next in a turning profile, after what is wrong with it (SCR-WOOD-06.I2, S1 to S3). */
QString SketchMode::turningHint() const {
    if (m_turning->isEmpty())
        return tr("Press L and draw half of the outline, on one side of the centre line · Hold Alt for a slight taper");
    const auto next = tr("D, then a point of the outline, sets a diameter and its station");
    const auto wrong = turningProblem();
    return wrong.isEmpty() ? next : tr("%1 · %2").arg(wrong, next);
}

/** Whether an outline crosses itself and nobody is in the middle of the next shape. */
bool SketchMode::isCrossing() const { return m_sketch && !m_sketch->crossings.isEmpty() && !m_helpers->drawing.isDrawing() && !m_helpers->edits.hasBegun(); }

/** Says how many projected edges lost their source, SCR-SKETCH-01.S6, while nothing else is going on; empty when none did. */
QString SketchMode::lostHint() const {
    if (!m_sketch || !tool().isEmpty() || !m_helpers->picks.items().isEmpty() || !m_rules->chosen().isEmpty())
        return {};
    const auto links = linksOf(*m_sketch);
    const auto lost = std::count_if(links.begin(), links.end(), [](const SketchLink &link) { return link.isLost; });
    if (lost == 0)
        return {};
    return lost == 1 ? tr("1 projected edge lost its source · Right-click it to pick a new one, or to break the link")
                     : tr("%1 projected edges lost their source · Right-click one to pick a new one, or to break the link").arg(lost);
}

/** Says what a projected shape is and what can be done with it, when one is all that is selected. */
QString SketchMode::linkHint() const {
    const auto &items = m_helpers->picks.items();
    const auto links = items.size() == 1 ? linksOf(*m_sketch, {items[0].entity}) : QList<SketchLink>();
    if (links.isEmpty())
        return {};
    auto name = m_rules->nameOf(links[0].entity);
    if (!name.isEmpty())
        name[0] = name[0].toUpper();
    return links[0].isLost ? tr("%1 lost its source · Right-click it to pick a new one, or to break the link").arg(name)
                           : tr("%1 follows the part · Space shows the rules that fit · Right-click breaks the link").arg(name);
}

void SketchMode::useTool(const QString &tool) {
    if (!m_sketch)
        return;
    if (m_placement && m_placement->isAttaching())
        escape();
    m_helpers->picks.cancelDrag();
    if (!m_helpers->field.finish()) // what was typed is for the size that it was typed for, unless it is none
        m_helpers->field.escape();
    m_rules->keepOld();
    if (!tool.isEmpty())
        m_last = tool;
    auto *const owner = m_helpers->familyOf(tool);
    SketchSelected selected;
    if (owner && owner->takesSelection()) {
        selected.items = m_helpers->picks.items();
        const auto whole = m_helpers->picks.selected();
        for (const auto &value : std::as_const(m_sketch->entities)) // as the sketch has them
            if (const auto id = value[QLatin1String("id")].toString(); whole.contains(id))
                selected.shapes << id;
    }
    const auto &families = m_helpers->tools();
    for (auto family = families.rbegin(); family != families.rend(); ++family) // the last first, as they were before
        if (*family != owner)
            (*family)->switchOff();
    if (!owner)
        return;
    if (owner->takesSelection())
        m_helpers->picks.clear(); // the tool has them now
    owner->use(tool, selected);
}

void SketchMode::switchConstruction() {
    if (!m_sketch)
        return;
    const auto whole = m_helpers->picks.selected();
    if (whole.isEmpty())
        return say(tr("Construction needs a line or a curve"));
    if (std::any_of(whole.begin(), whole.end(), [this](const QString &id) { return !overlayOf(entityOf(m_sketch->entities, id)).isEmpty(); }))
        return say(tr("A reference is only there to line up with. Right-click it to copy it into the sketch"));
    QJsonArray ids;
    bool all = true;
    for (const auto &value : std::as_const(m_sketch->entities))
        if (const auto id = value[QLatin1String("id")].toString(); whole.contains(id)) {
            ids << id;
            all = all && value[QLatin1String("construction")].toBool();
        }
    const QJsonObject args{{QStringLiteral("feature"), m_sketch->id}, {QStringLiteral("entities"), ids}, {QStringLiteral("construction"), !all}};
    if (!m_project.execute(commandText(QStringLiteral("set_construction"), args, newId())))
        say(m_project.problem());
}

void SketchMode::useRule(const QString &rule) {
    if (m_sketch && !isPicking())
        m_helpers->constrain.use(rule);
}

void SketchMode::selectFree() {
    if (!m_sketch || isPicking())
        return;
    const auto free = m_rules->freeEntities();
    useTool({});
    m_helpers->picks.selectAll(free);
    m_helpers->view.setFocus();
}

/** Draws the shapes as they are held now. */
void SketchMode::showStates() {
    m_canvas.setStates([this](const QString &shape) { return m_rules->stateOf(shape); });
    m_helpers->view.update();
}

/**
 * Enter in the view, SCR-SKETCH-01.I2: first for what is being drawn. Qt looks at no dialog for a shortcut of one widget, so Enter comes
 * here too when somebody types on before a dialog that has just opened has the keys; then it is not for the sketch.
 */
void SketchMode::enter() {
    if (QApplication::activeModalWidget())
        return;
    const auto &families = m_helpers->tools();
    if (isPicking() || !(m_helpers->clash.enter() || std::any_of(families.begin(), families.end(), [](SketchTool *family) { return family->enter(); })))
        finish();
}

/** Gives the tools and the picks the sketch as it is now, and the pointer to one of them. Trim with T hides the tool below it. */
void SketchMode::share() {
    const bool isOpen = m_sketch && !isPicking();
    m_helpers->picks.setShown(isOpen);
    const auto *on = m_helpers->familyOn();
    const auto *top = on && on->isOnTop() ? on : nullptr;
    for (auto *family : m_helpers->tools())
        family->setShown(isOpen && (!top || family == top));
    m_helpers->picks.setSketch(m_sketch);
    m_helpers->face.setSketch(m_sketch);
    m_helpers->marks.setShown(isOpen);
    m_helpers->marks.setSketch(m_sketch);
    m_helpers->corners.setShown(isOpen);
    m_helpers->corners.setSketch(m_sketch);
    m_helpers->arrows.setShown(isOpen);
    m_helpers->arrows.setSketch(m_sketch);
    m_helpers->constrain.setShown(isOpen);
    m_helpers->sizes.setShown(isOpen);
    m_helpers->constrain.setSketch(m_sketch);
    m_helpers->origin.setSketch(isOpen ? m_sketch : std::nullopt);
    m_helpers->clash.setSketch(m_sketch);
    shareKeys();
    m_canvas.hover(m_helpers->picks.region());
    m_helpers->edits.allowHold(!isPicking() && !m_helpers->drawing.isDrawing());
}

/** Gives the pointer and the keys to the shapes and the marks, unless a tool is on or the card has a question. */
void SketchMode::shareKeys() {
    const bool isAsked = !m_sketch || isPicking() || m_rules->question();
    const bool isFree = !isAsked && tool().isEmpty();
    const auto *on = m_helpers->familyOn();
    const bool hasSizes = isFree || (!isAsked && on && on->letsSizesChange() && !on->hasBegun()); // they can be changed in between
    m_helpers->picks.setActive(isFree);
    m_helpers->marks.setActive(hasSizes);
    m_helpers->corners.setActive(isFree);
    m_helpers->constrain.setActive(isFree);
    m_helpers->sizes.setActive(hasSizes);
}

QString SketchMode::whereItLies() const {
    if (!m_sketch)
        return {};
    if (m_sketch->lostFace)
        return tr("What it was on is gone. It lies where that was.");
    return m_placement->describe(m_sketch->attachment);
}

void SketchMode::setPart(const QString &part) {
    if (m_placement)
        m_placement->setPart(part);
}

void SketchMode::hover(const std::optional<QPointF> &) {
    if (m_sketch && !isPicking())
        m_canvas.hover(m_helpers->picks.region()); // which heard it before, as all layers above this one
}

void SketchMode::say(const QString &note) {
    m_note.say(note);
}

void SketchMode::open(const QString &sketch) {
    if (!m_helpers)
        return;
    if (const auto link = linkOf(m_project, sketch); link && !link.root.isEmpty() && link.root != sketch)
        return open(link.root); // a linked sketch is edited at its source (SCR-SKETCH-07.I1)
    auto found = readSketch(m_project, sketch);
    if (!found || (m_sketch && m_sketch->id == sketch))
        return;
    m_placement->stop();
    if (!m_before)
        m_before = m_helpers->view.place();
    m_sketch = std::move(found);
    m_last.clear();
    m_helpers->pace.reset(); // drags rebuild at pauses again (R-HIST-017 C4)
    m_rules->read(sketch);
    m_tools.hold(tr("Finish the sketch first")); // which ends the active one
    m_selection.clear();
    m_helpers->view.modes().set(ViewMode::Select);
    m_canvas.show(m_sketch);
    for (auto *family : m_helpers->tools())
        family->setSketch(m_sketch);
    share();
    m_turning->setSketch(m_sketch);
    m_helpers->enter.setEnabled(true);
    m_helpers->view.setFocus();
    look();
    emit changed();
}

/** Looks straight at the sketch. */
void SketchMode::look() {
    const render::Size size{double(m_helpers->view.width()), double(m_helpers->view.height())};
    m_helpers->view.goTo({straightOn(*m_sketch, m_helpers->view.camera(), size, m_clicked), false});
    m_helpers->view.update();
}

void SketchMode::finish() {
    if (!m_sketch)
        return;
    const auto before = std::exchange(m_before, {});
    const bool hasNothing = m_turning->isOpen() ? m_turning->isEmpty() : m_sketch->entities.isEmpty(); // a turning profile has its centre line
    const auto unused = hasNothing && m_sketch->overlays.empty() ? m_sketch->id : QString();
    const auto left = m_sketch->id;
    leave();
    if (!unused.isEmpty())
        m_placement->removeUnused(unused);
    else if (readSketch(m_project, left)) // the sketch just edited stays selected, in the lists and drawn in place (R-SKT-047 C10)
        m_selection.set({render::Item{.body = left.toStdString(), .kind = render::Kind::body, .number = 0}});
    if (before)
        m_helpers->view.goTo(*before);
}

void SketchMode::leave() {
    if (!m_helpers)
        return; // it was left when the view went
    const bool was = m_sketch || isPicking();
    m_placement->stop();
    m_before.reset();
    m_clicked.reset();
    m_sketch.reset();
    for (auto *family : m_helpers->tools())
        family->setSketch({});
    m_helpers->picks.clear();
    m_rules->read({});
    share();
    m_canvas.show({});
    m_turning->setSketch({});
    m_helpers->enter.setEnabled(false);
    m_tools.hold({});
    m_tools.endActive();
    m_helpers->view.update();
    if (was)
        emit changed();
}

void SketchMode::pickFace() {
    if (!m_sketch)
        return;
    m_rules->keepOld();
    for (auto *family : m_helpers->tools())
        family->switchOff();
    m_placement->pickFace(m_sketch->id);
    share();
    m_helpers->view.modes().set(ViewMode::Select);
    m_helpers->view.setFocus();
    m_helpers->view.update();
    emit changed();
}

void SketchMode::escape() {
    if (m_placement && m_placement->isAttaching()) {
        m_placement->stop();
        share();
        m_helpers->view.update();
        emit changed();
    } else if (!m_sketch) {
        m_tools.endActive();
    } else if (!m_helpers->picks.cancelDrag() && !m_helpers->sizes.cancelDrag() && !m_helpers->field.escape() &&
               !m_helpers->view.cancelDrag() && !m_rules->keepOld() &&
               std::none_of(m_helpers->tools().begin(), m_helpers->tools().end(), [](SketchTool *family) { return family->escape(); })) {
        if (!m_rules->chosen().isEmpty())
            return m_rules->choose({});
        if (m_helpers->picks.clear())
            return;
        if (m_selection.items().empty())
            finish();
        else
            m_selection.clear();
    }
}

/** Reads the open sketch again after a command, an undo or a redo. */
void SketchMode::read() {
    if (!m_sketch)
        return;
    auto now = readSketch(m_project, m_sketch->id);
    if (!now) // an undo took it away, or its part was deleted
        return finish();
    const bool moved = now->place != m_sketch->place;
    m_sketch = std::move(now);
    if (!m_helpers->picks.isDragging()) // which changes no rule; it is read when that is over
        m_rules->read(m_sketch->id);
    m_canvas.show(m_sketch);
    for (auto *family : m_helpers->tools())
        family->setSketch(m_sketch);
    share();
    m_turning->setSketch(m_sketch);
    if (moved)
        look();
    m_helpers->view.update();
    emit changed();
}

void SketchMode::draw(render::View &view, const ViewColours &colours) {
    if (coversModel()) {
        view.origin_planes = false; // also in a project without bodies (R-SKT-054 C4); picking another place needs them
        view.hovered.reset();       // what was lit when the sketch was opened; a tool that picks from the model lights it itself, later
        m_helpers->face.draw(view, colours);
    }
    m_canvas.draw(view, colours, m_project, m_rules->hovered() != nullptr);
}

void SketchMode::showBefore(const QString &step) {
    if (m_helpers)
        m_helpers->face.setBefore(step);
}
