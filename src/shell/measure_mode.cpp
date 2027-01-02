#include "measure_mode.h"

#include "drawing.h"
#include "interface_scale.h"
#include "project.h"
#include "render_image.h"
#include "theme.h"
#include "tool_register.h"
#include "viewport.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QApplication>
#include <QBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QKeyEvent>
#include <QLineF>
#include <QMouseEvent>

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

render::Colour colour(const QColor &c) { return {c.redF(), c.greenF(), c.blueF(), 1}; }

QJsonArray numbers(const render::Vec3 &vector) { return {vector.x, vector.y, vector.z}; }

render::Vec3 vector(const QJsonValue &value) {
    const auto array = value.toArray();
    return {array.at(0).toDouble(), array.at(1).toDouble(), array.at(2).toDouble()};
}

QString kindWord(render::Kind kind) {
    return kind == render::Kind::vertex ? MeasureMode::tr("corner") : kind == render::Kind::edge ? MeasureMode::tr("edge") : MeasureMode::tr("face");
}

/** A value in whole words, such as "Distance, 45.83 millimetres" (A1). */
QString spoken(const MeasureValue &value) {
    auto text = value.text;
    text.replace(QStringLiteral(" mm²"), MeasureMode::tr(" square millimetres"))
        .replace(QStringLiteral(" in²"), MeasureMode::tr(" square inches"))
        .replace(QStringLiteral(" mm"), MeasureMode::tr(" millimetres"))
        .replace(QStringLiteral(" in"), MeasureMode::tr(" inches"))
        .replace(QChar(0xB0), MeasureMode::tr(" degrees"));
    return value.name + QStringLiteral(", ") + text;
}

} // namespace

MeasureMode::MeasureMode(const ModeHost &host) : m_host(host), m_viewport(host.viewport), m_panel(new MeasurePanel) {
    setParent(&host.owner);
    host.properties.insertWidget(host.properties.count() - 1, m_panel, 1);
    m_panel->hide();
    host.tools.keepFree(QStringLiteral("measure")); // also in an open sketch (C1)
    host.tools.worksAnywhere(QStringLiteral("measure"));
    host.tools.build(QStringLiteral("measure"), [this] { start(); }, [this] { end(); }, this);
    m_viewport.addLayer(*this, Rank::Measure);
    m_viewport.keep(*this);
    // The panels over the view close when the window becomes narrow or wide: the panel comes back over the view if something is picked.
    host.onNarrowChanged([this] {
        m_opened = m_on && std::ranges::any_of(m_picks, [](const auto &pick) { return pick.has_value(); }) && m_host.openProperties(true);
    });
    connect(m_panel, &MeasurePanel::pickCleared, this, &MeasureMode::drop);
    connect(m_panel, &MeasurePanel::cleared, this, &MeasureMode::clear);
    connect(m_panel, &MeasurePanel::done, this, &MeasureMode::endTool);
    // The sizes follow the model, and the units (C4, C7).
    connect(&host.project, &Project::bodiesChanged, this, &MeasureMode::measure);
    connect(&host.project, &Project::changed, this, &MeasureMode::measure);
    join(host.modes);
}

void MeasureMode::start() {
    m_on = true;
    m_picks = {};
    m_problem.clear();
    m_panel->show();
    measure();
    announce();
}

void MeasureMode::end() {
    m_on = false;
    m_picks = {};
    m_problem.clear();
    m_lit.reset();
    m_pressed.reset();
    m_line.reset();
    m_panel->hide();
    if (std::exchange(m_opened, false))
        m_host.openProperties(false);
    m_viewport.update();
    announce();
}

void MeasureMode::endTool() {
    if (m_on)
        m_host.tools.endActive();
}

void MeasureMode::clear() {
    m_picks = {};
    m_problem.clear();
    measure();
}

void MeasureMode::drop(int pick) {
    if (pick < 0 || pick >= int(m_picks.size()))
        return;
    m_picks[pick].reset();
    measure();
}

/** A click: a third one starts anew (I3), one on what is picked takes it away (I4), any other fills the first empty place (E1). */
void MeasureMode::take(const render::Hit &hit) {
    m_problem.clear();
    const auto same = std::ranges::find_if(m_picks, [&](const auto &pick) { return pick && pick->item == hit.item; });
    if (same != m_picks.end()) {
        same->reset();
    } else {
        if (m_picks[0] && m_picks[1])
            m_picks = {};
        auto &free = m_picks[0] ? m_picks[1] : m_picks[0];
        free = Pick{.item = hit.item, .at = hit.point, .name = {}};
        if (!m_opened)
            m_opened = m_host.openProperties(true); // in a narrow window the panel comes over the view
    }
    measure();
}

/** Asks the core for the sizes of the picks, and shows them. A pick whose geometry went is cleared, and the panel says so (C7). */
void MeasureMode::measure() {
    if (!m_on)
        return;
    QJsonArray picks;
    for (const auto &pick : m_picks) {
        if (!pick)
            continue;
        QJsonObject one{{QStringLiteral("body"), QString::fromStdString(pick->item.body)}, {QStringLiteral("at"), numbers(pick->at)}};
        if (pick->item.kind == render::Kind::vertex) {
            one.insert(QStringLiteral("kind"), QStringLiteral("corner")); // the view numbers corners its own way: the core finds it where it is
        } else {
            one.insert(QStringLiteral("kind"), pick->item.kind == render::Kind::edge ? QStringLiteral("edge") : QStringLiteral("face"));
            one.insert(QStringLiteral("number"), double(pick->item.number));
        }
        if (pick->name.isObject())
            one.insert(QStringLiteral("name"), pick->name);
        picks.append(one);
    }
    if (picks.isEmpty())
        return show({});
    if (m_host.project.rebuild().isRunning)
        return; // the sizes come when it ends
    QString reason;
    const auto text = m_host.project.query(QStringLiteral("measure"), QJsonDocument(QJsonObject{{QStringLiteral("picks"), picks}}).toJson(), &reason);
    if (!text) {
        m_problem = reason;
        return show({});
    }
    const auto answer = QJsonDocument::fromJson(*text).object();
    if (const auto gone = answer[QLatin1String("gone")].toObject(); !gone.isEmpty()) {
        int number = gone[QLatin1String("pick")].toInt();
        for (auto &pick : m_picks)
            if (pick && --number == 0)
                pick.reset();
        m_problem = answer[QLatin1String("problem")].toString();
        return measure();
    }
    show(answer);
}

/** Shows what the core said: the size of one pick, or what lies between two. */
void MeasureMode::show(const QJsonObject &answer) {
    MeasureShown shown;
    shown.problem = answer.contains(QLatin1String("problem")) ? answer[QLatin1String("problem")].toString() : m_problem;
    const auto sizes = answer[QLatin1String("picks")].toArray();
    int next = 0;
    for (auto &pick : m_picks) {
        if (!pick)
            continue;
        const auto size = sizes.at(next++).toObject();
        if (size[QLatin1String("name")].isObject())
            pick->name = size[QLatin1String("name")];
        if (pick->item.kind != render::Kind::vertex && size.contains(QLatin1String("number")))
            pick->item.number = size[QLatin1String("number")].toInt(); // edges and faces are numbered alike in the view and the core
    }
    for (const auto &pick : m_picks)
        shown.picks << (pick ? pickText(*pick) : QString());
    while (!shown.picks.isEmpty() && shown.picks.last().isEmpty())
        shown.picks.removeLast();
    m_line.reset();
    const auto value = [&](const QJsonObject &from, const char *key) { return from[QLatin1String(key)].toDouble(); };
    if (const auto between = answer[QLatin1String("between")].toObject(); !between.isEmpty()) {
        const auto distance = MeasureValue{tr("Distance"), length(value(between, "distance"))};
        if (between.contains(QLatin1String("angle"))) {
            shown.main = MeasureValue{tr("Angle"), angle(value(between, "angle"))};
            shown.more << MeasureValue{tr("Other side"), angle(value(between, "other"))} << distance;
        } else {
            shown.main = distance;
            if (between.contains(QLatin1String("centres")))
                shown.more << MeasureValue{tr("Centre to centre"), length(value(between, "centres"))};
            const auto along = vector(between[QLatin1String("along")]);
            shown.more << MeasureValue{tr("Along X"), length(std::abs(along.x))} << MeasureValue{tr("Along Y"), length(std::abs(along.y))}
                       << MeasureValue{tr("Along Z"), length(std::abs(along.z))};
        }
        const auto contact = between[QLatin1String("contact")].toString();
        if (contact == QLatin1String("touching"))
            shown.contact = tr("Touching");
        else if (contact == QLatin1String("overlapping"))
            shown.contact = tr("Overlapping");
        else
            m_line = std::pair(vector(between[QLatin1String("from")]), vector(between[QLatin1String("to")]));
        m_lineLabel = shown.main->text;
    } else if (sizes.size() == 1) {
        const auto size = sizes.at(0).toObject();
        const auto kind = size[QLatin1String("kind")].toString();
        const bool round = size.contains(QLatin1String("diameter")) &&
                           (kind == QLatin1String("face") || size[QLatin1String("form")].toString() == QLatin1String("circle"));
        if (kind == QLatin1String("corner")) {
            const auto at = vector(size[QLatin1String("at")]);
            shown.main = MeasureValue{tr("Position"), QStringLiteral("%1, %2, %3").arg(m_host.project.show(at.x).text, m_host.project.show(at.y).text, length(at.z))};
        } else if (round) {
            shown.main = MeasureValue{tr("Diameter"), length(value(size, "diameter"))};
            shown.more << MeasureValue{tr("Radius"), length(value(size, "radius"))};
            if (kind == QLatin1String("edge"))
                shown.more << MeasureValue{tr("Length"), length(value(size, "length"))};
            else if (size.contains(QLatin1String("area")))
                shown.more << MeasureValue{tr("Area"), m_host.project.showArea(value(size, "area"))};
        } else if (kind == QLatin1String("edge")) {
            shown.main = MeasureValue{tr("Length"), length(value(size, "length"))};
        } else if (size.contains(QLatin1String("area"))) {
            shown.main = MeasureValue{tr("Area"), m_host.project.showArea(value(size, "area"))};
        }
    }
    const int count = int(std::ranges::count_if(m_picks, [](const auto &pick) { return pick.has_value(); }));
    shown.prompt = count == 0 ? tr("Click a point, edge or face") : count == 1 ? tr("Click a second thing to measure between them") : QString();
    const bool isNew = shown.main != m_panel->shown().main || shown.more != m_panel->shown().more;
    m_panel->show(shown);
    m_viewport.update();
    if (isNew && shown.main) {
        QStringList words{spoken(*shown.main)};
        for (const auto &more : shown.more)
            words << spoken(more);
        say(words.join(QStringLiteral(". ")));
    } else if (!shown.problem.isEmpty() && shown.problem != m_said) {
        say(shown.problem);
    }
    announce();
}

void MeasureMode::say(const QString &words) {
    m_said = words;
    QAccessibleAnnouncementEvent event(&m_viewport, words);
    QAccessible::updateAccessibility(&event);
}

/** "Edge of Base": what it is, and the step whose body it is on. */
QString MeasureMode::pickText(const Pick &pick) const {
    const auto body = QString::fromStdString(pick.item.body);
    QString of = body;
    for (const auto &part : m_host.project.parts())
        for (const auto &feature : part.features)
            if (feature.id == body)
                of = feature.name;
    auto kind = kindWord(pick.item.kind);
    kind[0] = kind[0].toUpper();
    return tr("%1 of %2").arg(kind, of);
}

QString MeasureMode::length(double millimetres) const {
    return m_host.project.show(millimetres).text + (m_host.project.units().id == QLatin1String("mm") ? QStringLiteral(" mm") : QStringLiteral(" in"));
}

/** With as many decimals as the lengths have (C4). */
QString MeasureMode::angle(double degrees) const {
    const auto &precision = m_host.project.units().precision;
    const auto point = precision.indexOf(u'.');
    return QString::number(degrees, 'f', point < 0 ? 0 : int(precision.size() - point - 1)) + QChar(0xB0);
}

std::optional<QString> MeasureMode::hint() const {
    if (!m_on)
        return {};
    const bool any = std::ranges::any_of(m_picks, [](const auto &pick) { return pick.has_value(); });
    return any ? tr("Click a point, edge or face to measure · Esc clears") : tr("Click a point, edge or face to measure · Esc closes Measure");
}

std::optional<bool> MeasureMode::hasPicked(const QString &what) const {
    if (!m_on || (what != "first"_L1 && what != "second"_L1))
        return {};
    const auto count = std::ranges::count_if(m_picks, [](const auto &pick) { return pick.has_value(); });
    return count > (what == "first"_L1 ? 0 : 1);
}

std::optional<QString> MeasureMode::properties() const {
    if (!m_on)
        return {};
    return QString();
}

/** The first Esc clears the picks, the next one closes the tool (I5). */
void MeasureMode::escape() {
    if (std::ranges::any_of(m_picks, [](const auto &pick) { return pick.has_value(); }) || !m_problem.isEmpty())
        clear();
    else
        endTool();
}

QList<ModeMenuItem> MeasureMode::menuItems() const {
    if (auto *action = m_host.tools.action(QStringLiteral("measure")))
        return {{QStringLiteral("viewMenu"), action}};
    return {};
}

std::optional<render::Hit> MeasureMode::hitAt(const QPointF &at) const {
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    auto hit = m_viewport.scene().pick(m_viewport.camera(), size, {at.x(), at.y()}, scaled(render::Scene::REACH));
    if (hit && hit->item.kind == render::Kind::body)
        return {};
    return hit;
}

void MeasureMode::hover(const std::optional<QPointF> &at) {
    if (!m_on)
        return;
    const auto hit = at ? hitAt(*at) : std::nullopt;
    const auto lit = hit ? std::optional(hit->item) : std::nullopt;
    if (std::exchange(m_lit, lit) != lit)
        m_viewport.update();
}

bool MeasureMode::press(const QMouseEvent &event, bool) {
    if (!m_on || event.button() != Qt::LeftButton || event.modifiers().testFlag(Qt::AltModifier) || m_viewport.modes().isOn() ||
        m_viewport.isOnCorner(event.position()))
        return false;
    m_pressed = event.position();
    return true;
}

bool MeasureMode::release(const QMouseEvent &event) {
    const auto pressed = std::exchange(m_pressed, {});
    if (!m_on || !pressed || QLineF(*pressed, event.position()).length() >= QApplication::startDragDistance())
        return true;
    if (const auto hit = hitAt(event.position()))
        take(*hit);
    return true;
}

void MeasureMode::draw(render::View &view, const ViewColours &colours) {
    if (!m_on)
        return;
    view.hovered.reset();
    if (m_lit && m_viewport.scene().has(*m_lit))
        view.hovered = m_lit;
    view.selected.clear();
    for (const auto &pick : m_picks)
        if (pick && m_viewport.scene().has(pick->item))
            view.selected.push_back(pick->item);
    if (!m_line)
        return;
    // A grey line in front of the model, as a reference dimension (C6, E5), with the value on a label at its middle.
    render::Drawing lines(render::Plane{});
    lines.line_in_space({m_line->first, m_line->second});
    view.layers.push_back({.body = lines.body(), .fill = {}, .line = colour(colours.planeEdge), .width = 1.5, .over = true});
    const double ratio = m_viewport.devicePixelRatio();
    if (std::pair(m_lineLabel, ratio) != m_labelFor || !m_label) {
        m_labelFor = {m_lineLabel, ratio};
        m_label = renderImage(valuePicture(m_lineLabel, false, ratio));
    }
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    const auto middle = view.camera.project((m_line->first + m_line->second) * 0.5, size);
    if (view.camera.perspective && middle.depth <= 0)
        return;
    const double gap = scaled(4.0);
    view.labels.push_back({{std::round((middle.at.x + gap) * ratio), std::round((middle.at.y + gap) * ratio)}, m_label});
}

/** Esc is Measure's while it is on, before an open sketch's tool sees it, so that what is half drawn stays (I5, C10). */
bool MeasureMode::key(QKeyEvent &event) {
    if (!m_on || event.key() != Qt::Key_Escape || event.modifiers())
        return false;
    event.accept();
    if (event.type() == QEvent::KeyPress)
        escape();
    return true;
}
