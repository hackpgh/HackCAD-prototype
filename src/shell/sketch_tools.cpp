#include "sketch_tools.h"

#include "interface_scale.h"
#include "screen_part.h"
#include "sketch_command.h"
#include "theme.h"
#include "view_modes.h"

#include <QApplication>
#include <QJsonDocument>
#include <QJsonValue>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLineF>
#include <QMouseEvent>
#include <QStringList>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <optional>
#include <utility>
#include <vector>

using render::Vec2;

namespace {

constexpr double SAME = 1e-6;    ///< Ends this near are in one place, in millimetres.
constexpr double DOT = 4;        ///< The circles around placed points, in pixels.

render::Colour colour(const QColor &c) { return {c.redF(), c.greenF(), c.blueF(), c.alphaF()}; }

/** The outline that lines make which follow each other, or a round shape; empty for anything else. */
std::vector<Vec2> surfaceOf(const QJsonArray &entities) {
    std::vector<Vec2> outline;
    for (const auto &value : entities) {
        const auto entity = value.toObject();
        const auto kind = entity[QLatin1String("kind")].toString();
        if (entity[QLatin1String("construction")].toBool())
            continue;
        if (kind == QLatin1String("circle") || kind == QLatin1String("ellipse"))
            return outlineOf(entity);
        if (kind != QLatin1String("line"))
            return {};
        const auto line = outlineOf(entity);
        if (!outline.empty() && length(outline.back() - line[0]) > SAME)
            return {};
        if (outline.empty())
            outline.push_back(line[0]);
        outline.push_back(line[1]);
    }
    if (outline.size() < 4 || length(outline.front() - outline.back()) > SAME)
        return {};
    return outline;
}

} // namespace

SketchTools::SketchTools(Project &project, Viewport &viewport, SketchValues &values, QObject *parent)
    : SketchToolObject(parent), m_project(project), m_viewport(viewport), m_values(values),
      m_option(new QCheckBox(tr("From the centre"), &viewport)) {
    nameScreenPart(*m_option, QLatin1StringView("SCR-SKETCH-01.E12"), tr("From the centre"));
    m_option->setToolTip(tr("The first click is the centre. %1 does the same while it is held.")
                             .arg(QKeySequence(Qt::CTRL).toString(QKeySequence::NativeText).remove(QLatin1Char('+'))));
    if (viewport.drawsIntoWindow()) { // as all controls over the view
        m_option->setAttribute(Qt::WA_DontCreateNativeAncestors);
        m_option->setAttribute(Qt::WA_NativeWindow);
    }
    m_option->setAutoFillBackground(true);
    m_option->setCursor(Qt::ArrowCursor);
    m_option->setFocusPolicy(Qt::TabFocus);
    m_option->hide();
    whenScaled(*m_option, [option = m_option] {
        option->move(scaled(64), scaled(8)); // beside the ruler at the left edge
        option->resize(option->sizeHint() + scaled(QSize(8, 4)));
    });
    connect(m_option, &QCheckBox::toggled, this, &SketchTools::refresh);
    connect(&values, &SketchValues::changed, this, [this] {
        if (!active().isEmpty()) // otherwise the fields are for somebody else
            refresh();
    });
    connect(&values, &SketchValues::held, this, &SketchTools::modifiersAre);
    connect(&values, &SketchValues::accepted, this, &SketchTools::acceptValues);
    connect(&values, &SketchValues::stepped, this, [this](int field, int count) {
        if (active() != QLatin1String("polygon") || field != 1)
            return; // the fields are for somebody else
        m_sides = count; // and for the next polygon (R-SKT-053 C5)
        refresh();
    });
    connect(&viewport.modes(), &ViewModes::changed, this, [this] { m_down.reset(); });
    viewport.addLayer(*this, Rank::SketchTools);
}

SketchTools::~SketchTools() { delete m_option; }

bool SketchTools::has(const QString &tool) const {
    static const QStringList tools{QStringLiteral("line"),    QStringLiteral("rectangle"), QStringLiteral("circle"),  QStringLiteral("arc"),
                                   QStringLiteral("slot"),    QStringLiteral("polygon"),   QStringLiteral("ellipse"), QStringLiteral("spline")};
    return tools.contains(tool);
}

void SketchTools::setSketch(const std::optional<SketchState> &sketch) {
    if (!sketch || !m_sketch || sketch->id != m_sketch->id)
        m_sides = SIDES; // the number of sides lasts while the sketch is open (R-SKT-053 C5)
    m_sketch = sketch;
    if (m_busy || active().isEmpty())
        return;
    m_marks.clear();
    if (!m_sketch)
        return use({});
    if (isDrawing() && !m_chain.empty()) { // an undo may have taken back the last lines of the chain
        for (auto &end : m_chain)
            if (const auto place = placeOf(m_sketch->entities, end.entity, end.at))
                end.place = *place;
        const auto last = std::find_if(m_chain.rbegin(), m_chain.rend(), [this](const End &end) {
            return end.entity.isEmpty() || !entityOf(m_sketch->entities, end.entity).isEmpty();
        });
        if (last == m_chain.rend())
            drop();
        else
            m_shape.points = {last->place};
    }
    refresh();
}

void SketchTools::use(const QString &tool) {
    if (tool.isEmpty() && active().isEmpty())
        return;
    const auto next = tool == active() ? QString() : tool;
    drop();
    m_marks.clear();
    m_near.reset();
    m_option->setChecked(false);
    m_shape = {};
    m_shape.tool = m_sketch ? next : QString();
    if (!active().isEmpty()) {
        m_viewport.modes().set(ViewMode::Select);
        m_viewport.setFocus();
    }
    showStage();
}

/** Forgets the shape that is not finished; lines that are drawn stay. */
void SketchTools::drop() {
    m_shape.points.clear();
    m_shape.tangent = false;
    m_chain.clear();
    m_from.reset();
    m_latched = false;
    m_swept = 0;
    m_down.reset();
    m_preview = {};
    m_values.forget();
    if (m_values.isEntered())
        m_viewport.setFocus();
}

/** Shows everything for the points that there are now. */
void SketchTools::showStage() {
    showOption();
    refresh();
    emit changed();
}

void SketchTools::showOption() {
    m_option->setVisible(m_shape.canBeCentred() && (m_shape.points.size() < 2 || active() == QLatin1String("rectangle")));
    m_option->raise();
}

bool SketchTools::escape() {
    if (active().isEmpty())
        return false;
    if (!isDrawing() && !m_down) {
        use({});
        return true;
    }
    drop();
    m_marks.clear();
    showStage();
    return true;
}

bool SketchTools::enter() {
    if (active().isEmpty())
        return false;
    if (!isDrawing() || (isGoingOn() && !m_values.isTyped()))
        return escape();
    if (active() == QLatin1String("spline"))
        return m_shape.points.size() > 1 ? commit(m_shape.points) || true : escape();
    acceptValues();
    return true;
}

bool SketchTools::isCentred() const {
    if (!m_shape.canBeCentred())
        return false;
    const bool held = m_modifiers.testFlag(Qt::ControlModifier);
    // The points of an arc mean something else then, so only the first click decides.
    return m_option->isChecked() || m_latched || (held && (active() == QLatin1String("rectangle") || !isDrawing()));
}

SketchShape SketchTools::shape() const {
    auto shape = m_shape;
    shape.centred = isCentred();
    shape.across = m_across && !shape.centred;
    return shape;
}

/** Whether a rectangle reaches from one edge of its face to the opposite one. What is typed keeps its meaning. */
void SketchTools::seeAcross() {
    if (m_values.isTyped() && isDrawing())
        return;
    const bool was = std::exchange(m_across, false);
    if (active() == QLatin1String("rectangle") && isDrawing() && m_sketch && m_pointer && m_sketch->width > 0 && m_sketch->height > 0) {
        const auto &from = m_shape.points.front(), &to = *m_pointer;
        const auto isAcross = [&](double a, double b, double size) {
            return a * b < 0 && std::abs(std::abs(a) - size / 2) <= reach(from) && std::abs(std::abs(b) - size / 2) <= reach(to);
        };
        m_across = isAcross(from.x, to.x, m_sketch->width) || isAcross(from.y, to.y, m_sketch->height);
        // From corner to corner it is the whole face, and no slot.
        if (isAcross(from.x, to.x, m_sketch->width) && isAcross(from.y, to.y, m_sketch->height))
            m_across = false;
    }
    if (m_across != was)
        emit changed(); // the hint is another one
}

SketchSight SketchTools::sight() const {
    return {m_viewport.camera(), {double(m_viewport.width()), double(m_viewport.height())}, m_sketch->place};
}

double SketchTools::reach(const Vec2 &at) const { return scaled(REACH) * sight().pixel(at); }

/** The point of a mesh that a place in the view snaps to (R-XCH-008 C6), as Alt does not ask for: where it is over the sketch. */
std::optional<Vec2> SketchTools::meshPointAt(const QPointF &at) const {
    if (m_modifiers.testFlag(Qt::AltModifier) || !m_sketch)
        return {};
    const auto point = m_viewport.meshPointAt(at);
    return point ? std::optional(m_sketch->place.from(*point)) : std::nullopt;
}

std::optional<Vec2> SketchTools::under(const QPointF &at) {
    if (const auto point = meshPointAt(at))
        return point;
    auto point = sight().under(at);
    if (!point)
        emit said(tr("The sketch is seen from the side. Turn the view to draw in it"));
    return point;
}

/** The end of the lines that are being drawn, or of any line or arc, which a press would go on from. */
std::optional<SketchTools::End> SketchTools::endNear(const QPointF &at) const {
    if (active() != QLatin1String("line") || !m_sketch)
        return {};
    const auto seen = sight();
    const double nearby = scaled(REACH);
    const auto away = [&](const Vec2 &place) { return QLineF(seen.seen(place), at).length(); };
    if (isDrawing()) {
        for (auto end = m_chain.rbegin(); end != m_chain.rend(); ++end)
            if (!end->entity.isEmpty() && length(end->place - m_shape.points.back()) <= SAME)
                return away(end->place) <= nearby ? std::optional(*end) : std::nullopt;
        return {};
    }
    std::optional<End> best;
    double nearest = nearby;
    for (const auto &value : std::as_const(m_sketch->entities))
        for (const auto &spot : spotsOf(value.toObject()))
            if (const double distant = away(spot.place); (spot.at == QLatin1String("start") || spot.at == QLatin1String("end")) && distant <= nearest) {
                nearest = distant;
                best = End{spot.entity, spot.at, spot.place};
            }
    return best;
}

bool SketchTools::press(const QMouseEvent &event, bool twice) {
    if (!isOn())
        return false;
    const auto at = event.position();
    modifiersAre(event.modifiers());
    if (event.button() != Qt::LeftButton || m_viewport.modes().isOn() || m_viewport.isOnCorner(at))
        return false;
    const auto end = endNear(at);
    if (event.modifiers().testFlag(Qt::AltModifier) && !end && !twice)
        return false; // a drag orbits or pans, and a click comes back by click()
    m_viewport.setFocus();
    m_down = at;
    m_downEnd = end;
    m_dragged = false;
    m_twice = twice;
    return true;
}

bool SketchTools::move(const QMouseEvent &event) {
    if (!isOn())
        return false;
    modifiersAre(event.modifiers());
    if (!m_down)
        return false; // the view tells hover()
    pullTo(event.position());
    return true;
}

bool SketchTools::release(const QMouseEvent &event) {
    if (!isOn())
        return false;
    modifiersAre(event.modifiers());
    if (!m_down)
        return false;
    letGo(event.position());
    return true;
}

void SketchTools::pullTo(const QPointF &at) {
    if (!m_dragged) {
        if (QLineF(*m_down, at).length() < QApplication::startDragDistance())
            return;
        m_dragged = true;
        if (m_downEnd) { // an arc that goes on from there
            m_from = m_downEnd;
            m_shape.tangent = true;
            m_shape.points = {m_from->place};
            if (m_chain.empty())
                m_chain = {*m_from};
            showStage();
        } else if (!isDrawing()) {
            clickAt(*m_down, false);
        }
    }
    hover(at);
}

void SketchTools::letGo(const QPointF &at) {
    const auto down = *std::exchange(m_down, {});
    if (m_dragged) {
        if (isDrawing())
            clickAt(at, true);
        return;
    }
    if (!m_twice)
        return clickAt(down, false);
    // The first click of the two did its work. For lines the second one is the end.
    if (active() == QLatin1String("line") && isDrawing())
        escape();
    else if (active() == QLatin1String("spline") && m_shape.points.size() > 1)
        commit(m_shape.points);
}

bool SketchTools::click(const QPointF &at) {
    if (!isOn())
        return false;
    clickAt(at, false);
    return true;
}

void SketchTools::clickAt(const QPointF &at, bool dragged) {
    const auto point = under(at);
    if (!point)
        return;
    if (dragged && QLineF(sight().seen(m_shape.points.back()), at).length() < QApplication::startDragDistance()) { // back where it began
        if (m_shape.tangent)
            return goOn({});
        return;
    }
    place(*point);
}

void SketchTools::place(const Vec2 &point) {
    m_pointer = point;
    if (!isDrawing()) {
        m_latched = m_modifiers.testFlag(Qt::ControlModifier) && m_shape.canBeCentred();
        m_shape.points = {point};
        if (active() == QLatin1String("line"))
            m_chain = {{{}, {}, point}};
        m_marks.clear();
        return showStage();
    }
    if (m_shape.isClosedBy(point, reach(point))) {
        auto points = m_shape.points;
        points.push_back(points.front());
        commit(points);
        return;
    }
    if (m_shape.points.size() + 1 < m_shape.needed()) {
        if (length(point - m_shape.points.back()) <= 2 * sight().pixel(point))
            return; // the same click again
        m_shape.points.push_back(point);
        m_swept = 0;
        return showStage();
    }
    seeAcross();
    auto points = m_shape.points;
    points.push_back(point);
    commit(points);
}

QJsonObject SketchTools::arguments(const std::vector<Vec2> &points) const {
    QJsonArray places, values;
    for (const auto &point : points)
        places << writePoint(point);
    auto shape = this->shape();
    QJsonObject args{{QStringLiteral("feature"), m_sketch->id},
                     {QStringLiteral("shape"), shape.name()},
                     {QStringLiteral("points"), places},
                     {QStringLiteral("automatic"), !m_modifiers.testFlag(Qt::AltModifier)},
                     {QStringLiteral("reach"), reach(points.back())},
                     {QStringLiteral("outline"), true}};
    shape.points = points;
    const auto sizes = shape.sizes();
    for (int i = 0; i < sizes.size(); ++i) {
        if (!sizes[i].isCount)
            values << m_values.size(i);
        else
            args.insert(QStringLiteral("sides"), m_values.count(i).value_or(m_sides));
    }
    if (const auto create = m_values.created(); !create.isEmpty())
        args.insert(QStringLiteral("create"), create);
    args.insert(QStringLiteral("values"), values);
    if (shape.across)
        args.insert(QStringLiteral("across"), true);
    if (shape.name() == QLatin1String("centred_arc"))
        args.insert(QStringLiteral("clockwise"), m_swept < 0);
    const End *from = m_from ? &*m_from : nullptr;
    if (!from && active() == QLatin1String("line"))
        for (const auto &end : m_chain)
            if (length(end.place - points.front()) <= SAME && !entityOf(m_sketch->entities, end.entity).isEmpty())
                from = &end;
    if (from)
        args.insert(QStringLiteral("from"), QJsonObject{{QStringLiteral("entity"), from->entity}, {QStringLiteral("at"), from->at}});
    return args;
}

/** Adds the shape as one step (R-SKT-008 C11). False when it cannot be, and then it says why. */
bool SketchTools::commit(const std::vector<Vec2> &points) {
    const auto refuse = [this](const QString &why) {
        if (m_values.isHidden())
            emit said(why);
        else
            m_values.setReason(why);
        return false;
    };
    if (!m_values.problem().isEmpty())
        return refuse(m_values.problem());
    const auto args = arguments(points);
    const auto text = QJsonDocument(args).toJson();
    QString reason;
    const auto made = QJsonDocument::fromJson(m_project.query(QStringLiteral("sketch_shape"), text, &reason).value_or(QByteArray())).object();
    if (!made.contains(QLatin1String("entities")))
        return refuse(reason.isEmpty() ? made[QLatin1String("problem")].toString() : reason);
    m_busy = true; // the sketch changes under the shape, which is finished only after that
    const bool done = m_project.execute(commandText(QStringLiteral("draw_shape"), args, newId()));
    m_busy = false;
    if (!done)
        return refuse(m_project.problem());
    if (active() == QLatin1String("polygon"))
        m_sides = m_values.count(1).value_or(m_sides); // the next one is likely to have as many
    const bool typed = m_values.isTyped();
    m_values.forget();
    m_marks.clear();
    for (const auto &rule : made[QLatin1String("rules")].toArray())
        m_marks.push_back({rule[QLatin1String("type")].toString(), readPoint(rule[QLatin1String("at")])});
    emit drew();
    if (typed)
        emit typedShape();
    goOn(made);
    return true;
}

/** Gets ready for the next shape, or for the next line of a chain. Without a shape the chain is as it was before the drag. */
void SketchTools::goOn(const QJsonObject &made) {
    const auto marks = m_marks;
    auto chain = m_chain;
    const bool isLine = active() == QLatin1String("line");
    if (const auto end = made[QLatin1String("end")].toObject(); !end.isEmpty() && isLine) {
        while (!chain.empty() && length(chain.back().place - m_shape.points.front()) > SAME)
            chain.pop_back(); // what an undo took back
        const auto entity = end[QLatin1String("entity")].toString(), at = end[QLatin1String("at")].toString();
        if (const auto place = placeOf(m_sketch->entities, entity, at))
            chain.push_back({entity, at, *place});
        // The first point may have been caught by something, and then it is where the first line starts.
        if (chain.size() == 2)
            if (const auto start = placeOf(m_sketch->entities, entity, at == QLatin1String("end") ? QStringLiteral("start") : QStringLiteral("end")))
                chain.front().place = *start;
    }
    const bool isClosed = !made.isEmpty() && chain.size() > 3 && length(chain.front().place - chain.back().place) <= SAME;
    drop();
    if (isLine && chain.size() > 1 && !isClosed) {
        m_shape.points = {chain.back().place};
        m_chain = std::move(chain);
    }
    m_viewport.setFocus();
    showOption();
    showValues();
    m_marks = marks;
    m_viewport.update();
    emit changed();
}

/** Enter: takes the sizes that are typed, and the pointer for all others. */
void SketchTools::acceptValues() {
    if (!isDrawing() || !m_values.askForNames() || !isDrawing())
        return;
    const auto next = m_pointer.value_or(m_shape.points.back() + Vec2{1, 1});
    const auto points = shape().finished(next, m_values.isAllTyped());
    if (points)
        commit(*points);
    else
        place(next);
}

void SketchTools::modifiersAre(Qt::KeyboardModifiers modifiers) {
    const auto before = std::exchange(m_modifiers, modifiers);
    if ((before ^ modifiers) & (Qt::AltModifier | Qt::ControlModifier) && !active().isEmpty()) {
        refresh();
        emit changed(); // the first click may mean something else now
    }
}

void SketchTools::hover(const std::optional<QPointF> &at) {
    if (active().isEmpty() || !m_sketch || !at)
        return;
    const auto corner = meshPointAt(*at);
    const auto point = corner ? corner : sight().under(*at);
    if (!point)
        return;
    if (m_pointer && m_shape.points.size() == 2) { // an arc goes around its centre the way that the pointer went
        const auto a = *m_pointer - m_shape.points[0], b = *point - m_shape.points[0];
        m_swept += std::atan2(a.x * b.y - a.y * b.x, a.x * b.x + a.y * b.y);
    }
    m_pointer = point;
    const auto end = m_dragged && m_down ? std::nullopt : endNear(*at);
    m_near = end ? std::optional(end->place) : corner;
    if (isDrawing())
        m_values.follow(*at);
    refresh();
}

/** Asks the core what the shape would be with the pointer where it is, and shows that. */
void SketchTools::refresh() {
    seeAcross();
    showValues();
    m_viewport.update();
    m_preview = {};
    if (!isDrawing() || !m_sketch || !m_pointer)
        return;
    m_marks.clear();
    const auto points = shape().finished(*m_pointer, m_values.isAllTyped());
    const bool isTyped = m_values.isTyped();
    if (!m_values.problem().isEmpty())
        return m_values.setReason(m_values.problem());
    if (!points) {
        m_values.setReason({});
        const double measured = 2 * length(*m_pointer - m_shape.points[0]);
        if (active() == QLatin1String("ellipse"))
            m_values.measure({measured});
        return;
    }
    const auto text = m_project.query(QStringLiteral("sketch_shape"), QJsonDocument(arguments(*points)).toJson());
    const auto made = QJsonDocument::fromJson(text.value_or(QByteArray())).object();
    const auto problem = made[QLatin1String("problem")].toString();
    m_values.setReason(isTyped ? problem : QString());
    if (!problem.isEmpty())
        return;
    m_preview = made[QLatin1String("entities")].toArray();
    for (const auto &rule : made[QLatin1String("rules")].toArray())
        m_marks.push_back({rule[QLatin1String("type")].toString(), readPoint(rule[QLatin1String("at")])});
    std::vector<double> sizes;
    for (const auto &size : made[QLatin1String("sizes")].toArray())
        sizes.push_back(size.toDouble());
    if (active() == QLatin1String("polygon"))
        sizes.push_back(m_values.count(1).value_or(m_sides));
    m_values.measure(sizes);
}

/** Offers the sizes that can be typed now. */
void SketchTools::showValues() {
    m_values.setOwner(m_sketch ? m_sketch->id : QString());
    m_values.offer(shape().sizes());
}

bool SketchTools::key(QKeyEvent &event) {
    if (!isOn())
        return false;
    if (event.type() != QEvent::ShortcutOverride)
        modifiersAre(event.modifiers());
    return m_values.take(event, false);
}

void SketchTools::draw(render::View &view, const ViewColours &colours) {
    if (!m_sketch)
        return;
    const auto seen = sight();
    if (!active().isEmpty() && (isDrawing() || m_near)) {
        render::Drawing drawing(m_sketch->place);
        const auto mark = [&](const Vec2 &at) {
            const double radius = scaled(DOT) * seen.pixel(at);
            drawing.arc(at, {radius, 0}, radius, 0, 2 * std::numbers::pi);
        };
        const double dash = scaled(6.0) * seen.pixel(isDrawing() ? m_shape.points[0] : *m_near);
        for (const auto &entity : std::as_const(m_preview))
            drawing.dashed(outlineOf(entity.toObject()), dash);
        for (const auto &point : m_shape.points)
            mark(point);
        if (m_near)
            mark(*m_near);
        if (isDrawing() && m_pointer && (m_preview.isEmpty() || active() == QLatin1String("circle") || active() == QLatin1String("ellipse")))
            drawing.dashed({m_shape.points.back(), *m_pointer}, dash / 2);
        auto fill = colour(colours.accent);
        fill.alpha = 0.12F;
        if (const auto surface = surfaceOf(m_preview); !surface.empty())
            drawing.fill(surface);
        if (auto body = drawing.body())
            view.layers.push_back({.body = std::move(body), .fill = fill, .line = colour(colours.accent), .width = 2, .over = true});
    }
    if (!isDrawing())
        return; // what is finished has its rules, whose marks are SketchMarks
    std::vector<SketchSign> signs;
    for (const auto &mark : m_marks)
        signs.push_back({mark.rule, seen.seen(mark.at)});
    addSigns(view, signs, m_viewport.devicePixelRatio());
}
