#include "stock_cut_mode.h"

#include "drawing.h"
#include "extrude_arrow.h"
#include "interface_scale.h"
#include "library_rail.h"
#include "parameters.h"
#include "preview_ghost.h"
#include "project.h"
#include "render_image.h"
#include "saw_library.h"
#include "scene.h"
#include "screen_part.h"
#include "settings.h"
#include "sketch_values.h"
#include "step_edit.h"
#include "stock_cut_panel.h"
#include "stock_mode.h"
#include "theme.h"
#include "tool_register.h"
#include "viewport.h"

#include <QApplication>
#include <QBoxLayout>
#include <QEvent>
#include <QJsonArray>
#include <QKeyEvent>
#include <QMouseEvent>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

using namespace Qt::StringLiterals;

namespace {

constexpr double CLOSE_BY = 8;               ///< Pixels at 100 % within which a corner of the rectangle goes to the edge of the sheet.
constexpr int GRAIN_LINES = 7;           ///< Drawn across the rectangle.
constexpr QRgb SAW = 0xe8590c, WOOD = 0x8a6a3f; ///< The saw cut, and the lines of the grain.

render::Colour colourOf(const QColor &colour, float alpha = 1) { return {colour.redF(), colour.greenF(), colour.blueF(), alpha}; }

} // namespace

StockCutMode::StockCutMode(const ModeHost &host)
    : ModelOperationMode(host), m_panel(new StockCutPanel(host.project, host.properties.parentWidget())),
      m_sizes(new SketchValues(host.project, host.viewport, host.viewport.drawsIntoWindow())), m_saw(new SawLibrary(host.settings, this)),
      m_board(*host.modes.find<StockMode>()), m_library(host.library) {
    setUp(u"cut_from_stock"_s, *m_panel, host);
    opens(u"stock_cut"_s, u"cut_from_stock"_s); // R-HIST-013
    m_sizes->nameFor("SCR-WOOD-02.E1"_L1, tr("Sizes of the part"), u"stockCut"_s);
    m_sizes->setTeaching(false); // the hint row says it
    m_sizes->keepOff(*m_panel);
    m_sizes->hide();
    connect(m_sizes, &SketchValues::changed, this, &StockCutMode::changed);
    connect(m_sizes, &SketchValues::accepted, this, [this] { commit(); });
    connect(m_panel, &ToolPanel::accepted, this, [this] { commit(); });
    connect(m_panel, &ToolPanel::cancelled, this, [this] { m_tools.endActive(); });
    connect(m_panel, &ToolPanel::edited, this, [this] { announce(); });
    connect(m_panel, &StockCutPanel::grainPicked, this, [this](const QString &grain) {
        m_picked = grain;
        m_kept = {};
        changed();
    });
    connect(m_saw, &SawLibrary::changed, this, [this] {
        if (!isOn() || !edited().isEmpty()) // a part that is there keeps the saw it was cut with
            return;
        m_cutWith = m_saw->saw();
        m_panel->showSaw(m_cutWith);
        m_viewport.update();
    });
    connect(&host.settings, &Settings::spaceFolderChanged, m_saw, &SawLibrary::readAgain);
    connect(&m_project, &Project::changed, this, [this] {
        if (isOn())
            readStock();
    });
    connect(&m_project, &Project::unitsChanged, this, [this] {
        if (isOn())
            show();
    });
    connect(&m_viewport, &Viewport::cameraChanged, this, &StockCutMode::keepBeside);
    m_viewport.installEventFilter(this);
    m_saw->readAgain();
    join(host.modes);
}

StockCutMode::~StockCutMode() { delete m_sizes; }

const ProjectStock *StockCutMode::stock() const { return m_stocks.find(m_stock); }

double StockCutMode::sheetTop() const { return stock() ? stock()->actual.thickness : 0; }

bool StockCutMode::givesWidth() const { return stock() && stock()->form != "sheet"_L1 && stock()->form != "plate"_L1 && stock()->actual.width > 0; }

/** The side that the grain runs along: the one chosen, else that of the stock (R-WOOD-004 C3); empty without a grain. */
QString StockCutMode::grain() const { return !m_picked.isEmpty() ? m_picked : stock() && stock()->grain ? u"length"_s : QString(); }

QString StockCutMode::text(double millimetres) const {
    return m_project.show(millimetres).text + (usesMillimetres(m_project) ? u" mm"_s : u" in"_s);
}

/** "Part 1", or the first number that no part has. */
QString StockCutMode::nextName() const {
    const auto parts = m_project.parts();
    for (int number = 1;; ++number)
        if (const auto name = tr("Part %1").arg(number); std::ranges::none_of(parts, [&](const auto &part) { return part.name == name; }))
            return name;
}

void StockCutMode::begin() {
    m_saw->readAgain();
    m_panel->reset();
    m_panel->setName(nextName());
    m_cutWith = m_saw->saw();
    m_panel->showSaw(m_cutWith);
    m_panel->nameParts(true);
    m_panel->show();
    m_stock.clear();
    readStock();
    if (!stock()) // C7
        m_library.openShelf(u"sheet_goods"_s);
    show();
}

void StockCutMode::forget() {
    m_panel->nameParts(false);
    m_isDragging = false;
    m_from.reset();
    m_beside = {};
    m_drawn = {};
    m_picked.clear();
    m_kept = {};
    m_stock.clear();
    m_sizes->forget();
    m_sizes->offer({});
    m_board.layForCut({});
}

/** Reads the stocks of the project again, and takes up another one that was chosen meanwhile. */
void StockCutMode::readStock() {
    m_stocks = readStocks(m_project);
    if (edited().isEmpty())
        takeStock(m_stocks.next.isEmpty() ? m_stocks.project : m_stocks.next);
}

void StockCutMode::takeStock(const QString &id) {
    if (id != m_stock) {
        m_stock = id;
        m_from.reset(); // it was drawn on another sheet
        m_drawn = {};
        m_panel->refuse({});
    }
    m_board.layForCut(m_stock);
    offerSizes();
    m_panel->showStock(stock());
    const auto size = m_board.laidSize();
    if (!size || edited().size())
        return changed();
    const render::Size view{double(m_viewport.width()), double(m_viewport.height())};
    std::vector<render::Vec3> corners;
    for (const double x : {0.0, size->x})
        for (const double y : {0.0, size->y})
            for (const double z : {0.0, size->z})
                corners.push_back({x, y, z});
    auto camera = m_viewport.camera();
    const bool isSeen = std::ranges::any_of(corners, [&](const auto &corner) {
        const auto seen = camera.project(corner, view);
        return (!camera.perspective || seen.depth > 0) && seen.at.x >= 0 && seen.at.y >= 0 && seen.at.x <= view.width && seen.at.y <= view.height;
    });
    if (!isSeen) {
        camera.fit(corners, view);
        m_viewport.setCamera(camera);
    }
    changed();
}

/** A board has its width (C2); without a stock there is nothing to type. */
void StockCutMode::offerSizes() {
    QList<SketchShape::Size> sizes;
    if (stock())
        sizes << SketchShape::Size{.name = tr("Length")};
    if (stock() && !givesWidth())
        sizes << SketchShape::Size{.name = tr("Width")};
    m_sizes->offer(sizes);
}

bool StockCutMode::load(const QJsonObject &step) {
    const auto settings = step["settings"_L1].toObject(), formulas = step["formulas"_L1].toObject();
    m_stocks = readStocks(m_project);
    const auto part = step["part"_L1].toString();
    const auto found = std::ranges::find_if(m_stocks.all, [&](const auto &one) { return one.parts.contains(part); });
    if (found == m_stocks.all.end())
        return false;
    m_panel->showNaming(false); // the part has its name
    m_picked = settings["grain"_L1].toString();
    takeStock(found->id);
    m_sizes->fill(0, settingText(m_project, settings, formulas, u"length"_s));
    if (!givesWidth())
        m_sizes->fill(1, settingText(m_project, settings, formulas, u"width"_s));
    if (const auto saw = settings["saw"_L1]; saw.isObject())
        m_cutWith = Saw::from(saw.toObject());
    m_panel->showSaw(m_cutWith);
    const double angle = settings["angle"_L1].toDouble();
    const auto at = settings["at"_L1].toArray();
    if (angle != (grain() == "width"_L1 ? 90 : 0))
        m_kept = {{u"angle"_s, angle}, {u"at"_s, at.isEmpty() ? QJsonArray{0, 0} : at}};
    if (at.size() == 2)
        m_from = render::Vec2{at[0].toDouble() - (angle == 90 ? typed(1).value_or(0) : 0), at[1].toDouble()};
    m_side = {1, 1};
    show();
    return true;
}

/** What was typed into a field, in mm; nothing when that is nothing, or no size. */
std::optional<double> StockCutMode::typed(int field) const {
    const auto value = m_sizes->size(field);
    if (value.isDouble())
        return value.toDouble();
    if (!value.isString())
        return {};
    const auto result = readFormula(m_project, value.toString(), u"length"_s);
    return result.reason.isEmpty() ? m_project.readLength(result.exact.isEmpty() ? result.shown : result.exact) : std::nullopt;
}

std::optional<CutOutline> StockCutMode::outline() const {
    if (!isOn() || !stock() || !m_kept.isEmpty())
        return {};
    CutOutline cut{.low = {},
                   .length = typed(0).value_or(m_drawn.x),
                   .width = givesWidth() ? stock()->actual.width : typed(1).value_or(m_drawn.y),
                   .isTurned = grain() == "width"_L1};
    if (!(cut.length > 0 && cut.width > 0))
        return {};
    const auto &sheet = stock()->actual;
    const auto fits = [&] { return !(cut.extent().x > sheet.length + 1e-6) && !(cut.extent().y > sheet.width + 1e-6); };
    if (grain().isEmpty() && !m_isDragging && sheet.length > 0 && sheet.width > 0 && !fits()) { // no grain: either way will do
        cut.isTurned = true;
        cut.isTurned = fits();
    }
    const auto extent = cut.extent();
    // It stays on the sheet as long as that is large enough.
    const auto lowOf = [](double from, double side, double extent_, double limit) {
        const double low = side < 0 ? from - extent_ : from;
        return !(limit > 0) ? low : extent_ > limit ? 0 : std::clamp(low, 0.0, limit - extent_);
    };
    const auto from = m_from.value_or(render::Vec2{});
    cut.low = {lowOf(from.x, m_side.x, extent.x, sheet.length), givesWidth() && !cut.isTurned ? 0 : lowOf(from.y, m_side.y, extent.y, sheet.width)};
    return cut;
}

std::optional<GrainArrow> StockCutMode::grainArrow() const {
    const auto cut = outline();
    if (!cut || grain().isEmpty())
        return {};
    const auto middle = render::Vec2{(cut->low.x + cut->high().x) / 2, (cut->low.y + cut->high().y) / 2};
    return GrainArrow{{middle.x, middle.y, sheetTop()}, {1, 0, 0}, {0, 1, 0}, cut->extent().x};
}

bool StockCutMode::isRefused() const {
    const auto cut = outline();
    if (!cut)
        return false;
    const auto &sheet = stock()->actual;
    return ghost().isFailed() || (sheet.length > 0 && cut->extent().x > sheet.length + 1e-6) || (sheet.width > 0 && cut->extent().y > sheet.width + 1e-6);
}

/** Something about the rectangle is different. */
void StockCutMode::changed() {
    if (!isOn())
        return;
    if (m_from || m_sizes->isTyped())
        m_sizes->measure({m_drawn.x > 0 ? m_drawn.x : NAN, m_drawn.y > 0 ? m_drawn.y : NAN});
    else
        m_sizes->measure({});
    const auto cut = outline();
    const auto length = cut ? text(cut->length) : QString(), width = cut ? text(cut->width) : QString();
    m_panel->showSides(length, width);
    m_panel->showGrain(grain());
    m_panel->showStep(!stock() ? 1 : cut ? 3 : 2);
    if (!cut || !isRefused())
        m_panel->refuse({});
    follow();
    show();
}

void StockCutMode::show() {
    if (isOn())
        present(stock() != nullptr, [] {});
}

/** The view got another size, and with it the rectangle another place in it. */
bool StockCutMode::eventFilter(QObject *watched, QEvent *event) {
    if (event->type() == QEvent::Resize && watched == &m_viewport)
        keepBeside();
    return ModelOperationMode::eventFilter(watched, event);
}

/** Puts the sizes beside the rectangle; while somebody types they stay where they are. */
void StockCutMode::follow() {
    if (!m_sizes->isEntered())
        m_beside = outline().value_or(CutOutline{});
    keepBeside();
}

/** Keeps the sizes to the right of the rectangle wherever the camera shows it. */
void StockCutMode::keepBeside() {
    if (!isOn() || !m_sizes)
        return;
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    const auto low = m_beside.low, high = m_beside.high();
    QPointF right(-1e9, 0);
    for (const auto &corner : {low, high, render::Vec2{low.x, high.y}, render::Vec2{high.x, low.y}})
        if (const auto seen = m_viewport.camera().project({corner.x, corner.y, sheetTop()}, size); seen.at.x > right.x())
            right = {seen.at.x, seen.at.y};
    m_sizes->moveBeside({std::clamp(right.x(), 0.0, size.width), std::clamp(right.y(), 0.0, size.height)});
}

std::optional<StockCutMode::Place> StockCutMode::placeAt(const QPointF &at) const {
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    const auto met = render::meet(m_viewport.camera().ray({at.x(), at.y()}, size), render::Plane{.origin = {0, 0, sheetTop()}});
    if (!met)
        return {};
    const auto &sheet = stock()->actual;
    const double pixel = m_viewport.camera().pixel(*met, size), close = scaled(CLOSE_BY) * pixel;
    const double step = ExtrudeArrow::step(pixel, !usesMillimetres(m_project));
    Place place{{met->x, met->y}, true};
    for (const auto &[along, limit] : {std::pair{&place.at.x, sheet.length}, {&place.at.y, sheet.width}}) {
        if (limit > 0)
            place.isOnStock = place.isOnStock && *along >= -close && *along <= limit + close;
        if (std::abs(*along) <= close)
            *along = 0;
        else if (limit > 0 && std::abs(*along - limit) <= close)
            *along = limit;
        else
            *along = std::round(*along / step) * step;
        if (limit > 0)
            *along = std::clamp(*along, 0.0, limit);
    }
    return place;
}

/** The rectangle from where the drag began to here. */
void StockCutMode::drawTo(const render::Vec2 &at) {
    const render::Vec2 extent{std::abs(at.x - m_from->x), std::abs(at.y - m_from->y)};
    m_side = {at.x < m_from->x ? -1.0 : 1.0, at.y < m_from->y ? -1.0 : 1.0};
    m_drawn = grain() == "width"_L1 ? render::Vec2{extent.y, extent.x} : extent;
    changed();
}

bool StockCutMode::press(const QMouseEvent &event, bool) {
    if (!isOn() || !stock() || event.button() != Qt::LeftButton || event.modifiers() || !mayAdd())
        return false;
    const auto place = placeAt(event.position());
    if (!place || !place->isOnStock)
        return false;
    m_isDragging = true;
    m_hasMoved = false;
    m_pressed = event.position();
    return true;
}

bool StockCutMode::move(const QMouseEvent &event) {
    if (!m_isDragging)
        return false;
    if (!m_hasMoved && (event.position() - m_pressed).manhattanLength() < QApplication::startDragDistance())
        return true;
    if (!m_hasMoved) { // a new rectangle: what was typed for the last one goes
        m_hasMoved = true;
        m_kept = {};
        m_from = placeAt(m_pressed)->at;
        m_viewport.setFocus();
        m_sizes->forget();
    }
    if (const auto place = placeAt(event.position()))
        drawTo(place->at);
    return true;
}

bool StockCutMode::release(const QMouseEvent &event) {
    if (event.button() != Qt::LeftButton || !m_isDragging)
        return false;
    m_isDragging = false;
    if (m_hasMoved) {
        changed();
        m_sizes->enter(); // I2: then type the two sizes
    }
    return true;
}

/** The view selects nothing meanwhile. */
bool StockCutMode::click(const QPointF &) { return isOn(); }

bool StockCutMode::key(QKeyEvent &event) {
    if (!isOn())
        return false;
    if ((event.key() != Qt::Key_Return && event.key() != Qt::Key_Enter) || event.modifiers() & ~Qt::KeypadModifier)
        return m_sizes->take(event, false);
    if (event.type() == QEvent::ShortcutOverride)
        event.accept();
    else if (event.type() == QEvent::KeyPress && !event.isAutoRepeat())
        commit();
    return true;
}

bool StockCutMode::readFields() { return m_sizes->askForNames(); }

std::optional<ModelOperationMode::Command> StockCutMode::command(QString *why) const {
    if (lacks(!stock() ? tr("Pick a stock first") : m_sizes->problem(), why))
        return {};
    // A length that was typed goes as typed, so that a formula stays one.
    const auto sizeOf = [&](int field, double drawn) { return m_sizes->size(field).isNull() && drawn > 0 ? QJsonValue(drawn) : m_sizes->size(field); };
    const auto length = sizeOf(0, m_drawn.x), width = givesWidth() ? QJsonValue() : sizeOf(1, m_drawn.y);
    if (lacks(length.isNull() || (width.isNull() && !givesWidth()) ? tr("Drag a rectangle on the sheet, or type its sizes") : QString(), why))
        return {};
    QJsonObject args{{u"length"_s, length}};
    if (!width.isNull())
        args.insert(u"width"_s, width);
    if (!grain().isEmpty())
        args.insert(u"grain"_s, grain());
    if (!m_kept.isEmpty()) {
        args.insert(u"at"_s, m_kept["at"_L1]);
        args.insert(u"angle"_s, m_kept["angle"_L1]);
    } else if (const auto cut = outline()) {
        args.insert(u"at"_s, QJsonArray{cut->isTurned ? cut->high().x : cut->low.x, cut->low.y});
        args.insert(u"angle"_s, cut->isTurned ? 90 : 0);
    }
    if (const auto create = m_sizes->created(); !create.isEmpty())
        args.insert(u"create"_s, create);
    if (edited().isEmpty()) {
        args.insert(u"saw"_s, m_cutWith.copy());
        if (!m_panel->name().isEmpty())
            args.insert(u"name"_s, m_panel->name());
    }
    return Command{.type = u"add_stock_cut"_s, .args = args};
}

void StockCutMode::refuse(const QString &reason) { m_panel->refuse(reason); }

QString StockCutMode::saying(const QString &) const { return tr("%1 cut from %2").arg(m_panel->name(), stock() ? stock()->name : QString()); }

std::optional<QString> StockCutMode::hint() const {
    if (!isOn())
        return {};
    if (!stock())
        return tr("Pick a stock first"); // S1
    return givesWidth() ? tr("Drag along the board, then type the length · Enter cuts the part")
                        : tr("Drag a rectangle on the sheet, then type the two sizes · Tab moves between them");
}

bool StockCutMode::hintIsNeeded() const { return isOn() && !stock(); }

void StockCutMode::draw(render::View &view, const ViewColours &colours) {
    if (!isOn())
        return;
    drawGhost(view, colours);
    const auto cut = outline();
    if (!cut)
        return;
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    drawSides(view, colours, *cut, size);
    if (const auto arrow = grainArrow())
        m_mark.draw(view, colours, size, m_viewport.devicePixelRatio(), *arrow);
}

/** The rectangle with the lines of its grain, what the saw takes along its sides, and how long they are. */
void StockCutMode::drawSides(render::View &view, const ViewColours &colours, const CutOutline &cut, const render::Size &size) {
    const render::Plane top{.origin = {0, 0, sheetTop()}};
    const auto low = cut.low, high = cut.high();
    const double pixel = view.camera.pixel(top.at({(low.x + high.x) / 2, (low.y + high.y) / 2}), size);
    const auto add = [&](render::Drawing &lines, const render::Colour &colour, double width) {
        if (auto body = lines.body())
            view.layers.push_back({.body = std::move(body), .fill = {}, .line = colour, .width = width, .over = true});
    };
    if (!grain().isEmpty()) {
        render::Drawing lines(top);
        const auto extent = cut.extent();
        for (int i = 1; i <= GRAIN_LINES; ++i) { // of different lengths, as in wood
            const double y = low.y + extent.y * i / (GRAIN_LINES + 1), in = extent.x * (0.04 + 0.05 * (i * 3 % 4));
            lines.line({{low.x + in, y}, {high.x - extent.x * (0.04 + 0.05 * (i * 5 % 3)), y}});
        }
        add(lines, colourOf(QColor(WOOD), 0.7F), 1);
    }
    const auto &sheet = stock()->actual;
    const double kerf = m_cutWith.kerf, off = kerf / 2;
    render::Drawing saw(top);
    // A side on the edge of the sheet is there already, and a board is as wide as the part.
    if (low.x > 1e-6)
        saw.line({{low.x - off, low.y}, {low.x - off, high.y}});
    if (!(sheet.length > 0) || high.x < sheet.length - 1e-6)
        saw.line({{high.x + off, low.y}, {high.x + off, high.y}});
    if (low.y > 1e-6)
        saw.line({{low.x, low.y - off}, {high.x, low.y - off}});
    if (!(sheet.width > 0) || high.y < sheet.width - 1e-6)
        saw.line({{low.x, high.y + off}, {high.x, high.y + off}});
    const bool isRefused_ = isRefused();
    if (!isRefused_)
        add(saw, colourOf(QColor(SAW)), std::max(3.0, kerf / pixel));
    render::Drawing around(top);
    const std::vector<render::Vec2> corners{low, {high.x, low.y}, high, {low.x, high.y}, low};
    if (isRefused_)
        around.line(corners);
    else
        around.dashed(corners, scaled(6.0) * pixel);
    add(around, colourOf(isRefused_ ? colours.ghostFailed : colours.accent), isRefused_ ? 3 : 2);

    const double ratio = m_viewport.devicePixelRatio();
    const auto length = text(cut.extent().x), width = text(cut.extent().y);
    if (const auto said = length + u'/' + width + u'/' + QString::number(ratio); said != m_labels) {
        m_labels = said;
        m_lengthLabel = renderImage(valuePicture(length, false, ratio));
        m_widthLabel = renderImage(valuePicture(width, false, ratio));
    }
    for (const auto &[label, at] : {std::pair{m_lengthLabel, render::Vec2{(low.x + high.x) / 2, high.y}}, {m_widthLabel, render::Vec2{high.x, (low.y + high.y) / 2}}}) {
        const auto seen = view.camera.project(top.at(at), size), centre = view.camera.project(top.at((low + high) * 0.5), size);
        if (view.camera.perspective && (seen.depth <= 0 || centre.depth <= 0))
            continue;
        // On its side, or farther out where the rectangle is too small on the screen for its texts.
        const render::Vec2 out{seen.at.x - centre.at.x, seen.at.y - centre.at.y};
        const double reach = std::max(std::hypot(out.x, out.y), 1e-6);
        std::array<render::Vec2, 5> places;
        for (std::size_t i = 0; i < places.size(); ++i) {
            const double away = double(i) * label->height;
            places[i] = {seen.at.x * ratio + out.x / reach * away, seen.at.y * ratio + out.y / reach * away};
        }
        addLabel(view, label, places);
    }
}
