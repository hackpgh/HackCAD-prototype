#include "sketch_part.h"

#include "bodies_button.h"
#include "corners_panel.h"
#include "library_insert.h"
#include "library_rail.h"
#include "mark_toggle.h"
#include "model_tree.h"
#include "overlay_panel.h"
#include "plane_buttons.h"
#include "polygon_panel.h"
#include "timeline.h"
#include "rule_list.h"
#include "settings.h"
#include "sketch_tools.h"
#include "sketch_values.h"
#include "sketch_bar.h"
#include "sketch_in_place.h"
#include "sketch_links.h"
#include "sketch_mode.h"
#include "sketch_pattern_panel.h"
#include "sketch_shelf.h"
#include "sketch_text_panel.h"
#include "tool_register.h"
#include "turning_panel.h"
#include "viewport.h"

#include <QBoxLayout>
#include <QStringList>

#include <optional>
#include <vector>

using namespace Qt::StringLiterals;

SketchPart::SketchPart(const ModeHost &host)
    : m_mode(new SketchMode(host.project, host.selection, host.tools, host.viewport)), m_library(&host.library), m_project(host.project), m_tools(host.tools), m_tree(host.tree), m_timeline(host.timeline),
      m_viewport(host.viewport), m_settings(host.settings) {
    m_mode->setParent(this);
    setParent(&host.owner);
    m_bar = new SketchBar;
    host.addBar(m_bar);
    m_lostFace = new LostFaceBanner;
    host.aboveView.insertWidget(0, m_lostFace);
    m_source = new SourceBanner;
    host.aboveView.insertWidget(0, m_source); // SCR-SKETCH-07.E3
    connect(&host.project, &Project::changed, this, &SketchPart::showSource);
    m_planes = new PlaneButtons; // after the sentence (SCR-SKETCH-01.E15)
    host.hintRow.addWidget(m_planes);
    m_hidden = new HiddenMarks; // left of the filter (R-SKT-046 C6)
    host.hintRow.addWidget(m_hidden);
    m_marks = new MarkToggle(host.settings);
    host.hintRow.addWidget(m_marks);
    m_style = new StyleToggle(host.settings);
    host.hintRow.addWidget(m_style);
    m_bodies = new BodiesButton(host.settings); // at the right end (R-SKT-048 C1)
    m_inPlace = new SketchInPlace(host.project, host.selection, host.viewport); // which goes with the view
    host.hintRow.addWidget(m_bodies);
    connect(&host.settings, &Settings::bodiesInSketchChanged, this, &SketchPart::showBodies);
    m_rules = new RuleList(m_mode->rules(), host.properties.parentWidget());
    host.properties.insertWidget(host.properties.count() - 1, m_rules, 1); // above the free space
    m_corners = new CornersPanel(m_mode->corners(), host.properties.parentWidget());
    host.properties.insertWidget(host.properties.indexOf(m_rules), m_corners); // above the rules, SCR-SKETCH-03
    m_polygon = new PolygonPanel(host.project, m_mode->rules(), host.properties.parentWidget());
    host.properties.insertWidget(host.properties.indexOf(m_corners), m_polygon); // below the Name field, SCR-SKETCH-02.E8
    m_pattern = new SketchPatternPanel(host.project, m_mode->patterns(), m_mode->rules(), host.properties.parentWidget());
    host.properties.insertWidget(host.properties.indexOf(m_polygon), m_pattern); // SCR-SKETCH-02.E10
    m_turning = new TurningPanel(host.project, m_mode->turning(), host.properties.parentWidget());
    host.properties.insertWidget(host.properties.indexOf(m_pattern), m_turning); // below the Name field, SCR-WOOD-06.E4, E5
    connect(m_turning, &TurningPanel::done, m_mode, &SketchMode::finish);
    m_text = new SketchTextPanel(host, m_mode->text(), host.properties.parentWidget());
    host.properties.insertWidget(host.properties.indexOf(m_turning), m_text, 1); // in the place of the rules, SCR-SKETCH-05
    m_overlays = new OverlayPanel(m_mode->overlays(), host.properties.parentWidget());
    host.properties.insertWidget(host.properties.indexOf(m_rules), m_overlays); // SCR-SKETCH-02.E9
    auto &overlays = m_mode->overlays();
    connect(&host.tree.shelf(), &SketchShelf::useWanted, &overlays, &SketchOverlays::take);
    connect(&host.tree.shelf(), &SketchShelf::useHovered, &overlays, &SketchOverlays::preview);
    connect(&host.tree.shelf(), &SketchShelf::useLeft, &overlays, &SketchOverlays::forget);
    joinLibrary();

    const auto open = [this, show = host.showModel](const QString &sketch) {
        show();
        m_mode->open(sketch);
    };
    connect(m_mode, &SketchMode::changed, this, &SketchPart::refresh);
    connect(&m_mode->text(), &SketchText::changed, this, &SketchPart::refresh);
    connect(&m_mode->text(), &SketchText::opened, this, &SketchPart::refresh);
    connect(m_bar, &SketchBar::finishWanted, m_mode, &SketchMode::finish);
    connect(m_bar, &SketchBar::toolWanted, m_mode, &SketchMode::useTool);
    connect(m_bar, &SketchBar::constructionWanted, m_mode, &SketchMode::switchConstruction);
    connect(m_rules, &RuleList::fittingWanted, &m_mode->constrain(), &SketchConstrain::pickAt);
    connect(m_bar, &SketchBar::ruleWanted, m_mode, &SketchMode::useRule);
    connect(&m_mode->rules(), &SketchRules::cornersWanted, this, [this](const SketchRow &row) {
        QStringList lines; // the shape is selected, so that the panel shows its corners
        for (const auto &item : row.items)
            if (!item.entity.isEmpty() && !lines.contains(item.entity))
                lines << item.entity;
        m_mode->corners().selectShape(lines);
        m_corners->askAbout(row.letter);
    });
    connect(&m_mode->constrain(), &SketchConstrain::menuOpens, m_polygon, [this](QMenu &menu, const QPointF &at) {
        if (const auto item = m_mode->picks().itemAt(at))
            m_polygon->addTo(menu, item->entity); // Turn polygon… (R-SKT-058 C8)
    });
    connect(m_polygon, &PolygonPanel::sidesWanted, m_mode, [this](const QStringList &lines) { m_mode->corners().selectShape(lines); });
    connect(m_bar, &SketchBar::menuOpens, this, [this] { m_bar->showFitting(m_mode->constrain().fits().rules); });
    const auto filter = [this, &settings = host.settings] { m_mode->marks().setFilter(settings.markFilter()); };
    connect(&host.settings, &Settings::markFilterChanged, this, filter);
    filter();
    const auto style = [this, &settings = host.settings] { m_mode->marks().setStyle(settings.dimensionStyle()); };
    connect(&host.settings, &Settings::dimensionStyleChanged, this, style);
    style();
    // The line under the fields says how to type, until the member has on three shapes; in guided mode always (R-SKT-053 C2, C3).
    const auto teach = [this, &settings = host.settings] { m_mode->values().setTeaching(settings.isGuided() || settings.typedShapes() < Settings::ENOUGH_TYPED); };
    connect(&host.settings, &Settings::guidedChanged, this, teach);
    connect(&host.settings, &Settings::hintsChanged, this, teach);
    connect(&m_mode->drawing(), &SketchTools::typedShape, &host.settings, &Settings::addTypedShape);
    teach();
    connect(&m_mode->marks(), &SketchMarks::hiddenChanged, m_hidden, [this](int count) { // after the picture, not while it is drawn
        m_hidden->showCount(m_mode->sketch() ? count : 0);
    }, Qt::QueuedConnection);
    connect(m_planes, &PlaneButtons::lit, this, [this](const QString &plane) {
        if (auto *placement = m_mode->placement())
            placement->lightPlane(plane);
    });
    connect(m_planes, &PlaneButtons::chosen, this, [this](const QString &plane) {
        if (auto *placement = m_mode->placement())
            placement->choosePlane(plane);
    });
    connect(m_lostFace, &LostFaceBanner::pickWanted, m_mode, &SketchMode::pickFace);
    connect(&host.tree, &ModelTree::openWanted, this, open);
    connect(m_inPlace, &SketchInPlace::openWanted, this, open);
    connect(&host.tree, &ModelTree::partChosen, m_mode, &SketchMode::setPart);
    connect(&host.timeline, &Timeline::openWanted, this, open);
    connect(&host.timeline, &Timeline::partChosen, m_mode, &SketchMode::setPart);
    refresh();
    join(host.modes);
}

void SketchPart::joinLibrary() {
    auto &overlays = m_mode->overlays();
    connect(m_library, &LibraryRail::shapeWanted, m_mode, [this](const PartShape &shape, OverlayUse use) {
        m_mode->useTool({}); // the tool in hand is put down
        m_mode->shapes().begin(shape, use, {});
    });
    connect(&overlays, &SketchOverlays::partDropped, m_mode, [this, &overlays](const LibraryInsertion &insertion, const QPointF &at) {
        const auto parts = m_library ? m_library->parts() : nullptr;
        const auto *part = parts ? parts->part(insertion.part) : nullptr;
        if (!part)
            return;
        auto args = LibraryInsert::arguments(*parts, insertion);
        args.remove(QStringLiteral("as")); // nothing is inserted
        m_mode->useTool({});
        const auto name = insertion.size.isEmpty() ? part->name : part->name + QLatin1Char(' ') + insertion.size;
        overlays.askPart(insertion, args, name, m_library->details().shapeChoice(insertion.part), at);
    });
    connect(&overlays, &SketchOverlays::shapeChoiceMade, m_library, [this](const QString &part, const ShapeChoice &choice) {
        m_library->details().rememberShape(part, choice);
    });
    connect(&overlays, &SketchOverlays::shapeWanted, m_mode, [this](const PartShape &shape, OverlayUse use, const QPointF &at) {
        m_mode->useTool({});
        m_mode->shapes().begin(shape, use, at);
    });
}

SketchPart::~SketchPart() {
    delete m_bar.data(); // the window may be deleting them already
    delete m_lostFace.data();
    delete m_source.data();
    delete m_planes.data();
    delete m_hidden.data();
    delete m_marks.data();
    delete m_style.data();
    delete m_bodies.data();
    delete m_rules.data();
    delete m_corners.data();
    delete m_text.data();
    delete m_turning.data();
    delete m_polygon.data();
    delete m_pattern.data();
    delete m_overlays.data();
}

SketchInPlace *SketchPart::inPlace() const { return m_inPlace; }

void SketchPart::insertPanel(QBoxLayout &properties, QWidget &panel) { properties.insertWidget(properties.indexOf(m_text), &panel); }

/** Shows the controls of the open sketch, or of none, and says so to the window. */
void SketchPart::refresh() {
    const auto &sketch = m_mode->sketch();
    m_bar->showTool(m_mode->tool(), !m_mode->picks().selected().isEmpty());
    m_viewport.setProjectionKey(!sketch); // in a sketch O is the tool Offset (SCR-SHELL-06.I4)
    if (m_inPlace)
        m_inPlace->setSketchOpen(sketch.has_value());
    if (m_library)
        m_library->setSketch(sketch ? sketch->id : QString());
    m_lostFace->setVisible(sketch && sketch->lostFace);
    showSource();
    const auto *placement = m_mode->placement();
    m_planes->setVisible(!sketch && placement && placement->isPicking() && !placement->isAttaching()); // only for a new sketch (I9)
    m_hidden->setVisible(sketch && m_hidden->count() > 0);
    m_marks->setVisible(sketch.has_value());
    m_style->setVisible(sketch.has_value());
    m_bodies->setVisible(sketch.has_value());
    showBodies();
    m_rules->setVisible(sketch.has_value() && !m_mode->text().isOpen());
    m_corners->setOpen(sketch.has_value());
    m_overlays->show(sketch ? sketch->overlays : std::vector<SketchState::Overlay>());
    QStringList shapes;
    for (const auto &item : m_mode->picks().items())
        if (!shapes.contains(item.entity))
            shapes << item.entity;
    m_rules->setSelection(shapes);
    m_polygon->select(sketch ? sketch->id : QString(), shapes, !m_mode->tool().isEmpty());
    m_pattern->select(sketch, shapes, !m_mode->tool().isEmpty());
    m_tree.showOpen(sketch ? sketch->id : QString());
    m_timeline.showOpen(sketch ? sketch->id : QString());
    announce();
}

/** Says how many parts follow the open sketch (SCR-SKETCH-07.E3). */
void SketchPart::showSource() {
    const auto &sketch = m_mode->sketch();
    if (m_source)
        m_source->showParts(sketch ? linkedBy(m_project, sketch->id).parts : QStringList());
}

/**
 * Leaves the bodies out of the view while a sketch is open and the member hid them; but not while a tool or a pick needs them:
 * Project and its new source, From part and a new face for a sketch whose face is lost (R-SKT-048 C3, C6, C8).
 */
void SketchPart::showBodies() {
    const auto tool = m_mode->tool();
    const bool needs = tool == QLatin1String("project") || tool == QLatin1String("relink") || tool == QLatin1String("project_from_part")
                       || m_mode->isPicking();
    m_viewport.setShowsBodies(!m_mode->sketch() || m_settings.showsBodiesInSketch() || needs);
}

std::optional<QString> SketchPart::hint() const {
    if (m_mode->sketch() || m_mode->isPicking())
        return m_mode->hint();
    return {};
}

bool SketchPart::hintFades() const { return m_mode->isPicking(); }

std::optional<bool> SketchPart::hasPicked(const QString &what) const {
    const auto &sketch = m_mode->sketch();
    if (!sketch && !m_mode->isPicking())
        return {};
    if (what == "plane"_L1)
        return sketch.has_value() && !m_mode->isPicking();
    if (what == "shape"_L1)
        return sketch && !sketch->regions.empty();
    return what == "size"_L1 ? std::optional(sketch && !sketch->dimensions.isEmpty()) : std::nullopt;
}

bool SketchPart::hintIsNeeded() const { return m_mode->hintIsNeeded(); }

std::optional<ModeStatus> SketchPart::status() const {
    if (!m_mode->sketch())
        return {};
    const bool isUseful = !m_mode->isPicking() && !m_mode->rules().freeEntities().isEmpty();
    return ModeStatus{m_mode->rules().sentence(), isUseful ? tr("Click to select what is free") : QString()};
}

void SketchPart::useStatus() { m_mode->selectFree(); }

std::optional<QString> SketchPart::name() const {
    if (m_mode->sketch())
        return m_mode->sketch()->name;
    return {};
}

std::optional<QString> SketchPart::properties() const {
    if (m_mode->sketch())
        return m_mode->whereItLies();
    return {};
}

QWidget *SketchPart::bar() const { return m_bar; }

bool SketchPart::isOpen() const { return m_mode->sketch().has_value(); }

// Also the tool Sketch and the other tools end here, when nothing else of the sketch has the key.
bool SketchPart::wantsEscape() const { return m_mode->sketch() || !m_tools.active().isEmpty(); }

void SketchPart::escape() { m_mode->escape(); }

QList<SearchEntry> SketchPart::searchEntries() const { return m_bar->searchEntries(m_mode->sketch().has_value()); }

bool SketchPart::useEntry(const QString &id) {
    if (!id.startsWith(QLatin1String("sketch-")) && !id.startsWith(QLatin1String("constrain-")))
        return false;
    m_bar->use(id);
    return true;
}

void SketchPart::projectStarted() { m_mode->leave(); }

void SketchPart::workspaceLeft() { m_mode->finish(); }
