#include "sketch_corners.h"

#include "drawing.h"
#include "interface_scale.h"
#include "parameters.h"
#include "sketch_command.h"
#include "sketch_geometry.h"
#include "sketch_picks.h"

#include <QApplication>
#include <QFont>
#include <QGuiApplication>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineF>
#include <QMouseEvent>
#include <QPainter>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <tuple>
#include <utility>

using Qt::StringLiterals::operator""_s;
using render::Vec2;

namespace {

constexpr double BADGE = 16; ///< Across, at 100 %: as small as a sign of a rule (SIZE in sketch_glyphs.cpp is 18).
constexpr double OUTSIDE = 13; ///< How far the middle of a badge is from its corner point, outwards.

const QColor WRONG(0xc62828);

render::Colour colour(const QColor &c) { return {c.redF(), c.greenF(), c.blueF(), c.alphaF()}; }

/** A badge: the letter in a disc of its colour, red when it does not fit, with a dark ring when it is chosen. */
std::shared_ptr<const render::Image> badge(const QString &letter, bool chosen, bool wrong, int side) {
    using Key = std::tuple<QString, bool, bool, int>;
    static std::map<Key, std::shared_ptr<const render::Image>> made;
    auto &known = made[{letter, chosen, wrong, side}];
    if (known)
        return known;
    QImage box(side, side, QImage::Format_RGBA8888_Premultiplied);
    box.fill(Qt::transparent);
    QPainter painter(&box);
    painter.scale(side / BADGE, side / BADGE);
    paintCornerBadge(painter, QRectF(0, 0, BADGE, BADGE), letter, chosen, wrong);
    painter.end();
    auto image = std::make_shared<render::Image>();
    image->width = std::uint32_t(side);
    image->height = std::uint32_t(side);
    for (int y = 0; y < side; ++y)
        image->pixels.insert(image->pixels.end(), box.constScanLine(y), box.constScanLine(y) + side * 4);
    return known = std::move(image);
}

QList<int> numbers(const QJsonValue &value) {
    QList<int> out;
    for (const auto &one : value.toArray())
        out << one.toInt();
    return out;
}

} // namespace

void paintCornerBadge(QPainter &painter, const QRectF &box, const QString &letter, bool chosen, bool wrong) {
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.translate(box.topLeft());
    painter.scale(box.width() / BADGE, box.height() / BADGE);
    painter.setPen(chosen ? QPen(QColor(0x26292d), 2) : QPen(QColor(Qt::white), 1));
    painter.setBrush(wrong ? WRONG : cornerColour(letter));
    painter.drawEllipse(QRectF(1, 1, BADGE - 2, BADGE - 2));
    auto font = QGuiApplication::font();
    font.setPixelSize(10);
    font.setBold(true);
    painter.setFont(font);
    painter.setPen(Qt::white);
    painter.drawText(QRectF(0, 0, BADGE, BADGE), Qt::AlignCenter, letter);
    painter.restore();
}

QColor cornerColour(const QString &letter) {
    static const QColor colours[] = {QColor(0x1a5fb4), QColor(0x26a269), QColor(0xc64600), QColor(0x813d9c), QColor(0x865e3c), QColor(0xa51d2d)};
    const int index = letter.isEmpty() ? 0 : letter.front().unicode() - u'A';
    return colours[std::max(0, index) % int(std::size(colours))];
}

const CornersState::Group *CornersState::group(const QString &letter) const {
    const auto found = std::find_if(groups.begin(), groups.end(), [&](const Group &one) { return one.letter == letter; });
    return found == groups.end() ? nullptr : &*found;
}

SketchCorners::SketchCorners(Project &project, SketchPicks &picks, Viewport &viewport, QObject *parent)
    : QObject(parent), m_project(project), m_picks(picks), m_viewport(viewport) {
    viewport.addLayer(*this, Rank::SketchMarks); // over the marks, as it is added after them
    connect(&picks, &SketchPicks::changed, this, &SketchCorners::read);
}

void SketchCorners::setSketch(const std::optional<SketchState> &sketch) {
    m_sketch = sketch;
    read();
}

/** Reads the corners of the first shape that is selected. */
void SketchCorners::read() {
    QString entity;
    if (m_sketch)
        for (const auto &item : m_picks.items())
            if (!item.entity.isEmpty()) {
                entity = item.entity;
                break;
            }
    CornersState state;
    if (!entity.isEmpty()) {
        QString reason;
        const auto text = m_project.query(u"sketch_corners"_s, QJsonDocument(QJsonObject{{u"feature"_s, m_sketch->id}, {u"entity"_s, entity}}).toJson(), &reason);
        const auto read = QJsonDocument::fromJson(text.value_or(QByteArray())).object();
        state.outline = read[u"state"_s].toString(u"none"_s);
        for (const auto &value : read[u"corners"_s].toArray()) {
            const auto one = value.toObject();
            state.corners.push_back({.name = one[u"name"_s].toString(), .letter = one[u"letter"_s].toString(), .value = one[u"value"_s].toDouble(),
                                     .point = readPoint(one[u"point"_s])});
        }
        for (const auto &value : read[u"groups"_s].toArray()) {
            const auto one = value.toObject();
            state.groups.push_back({.letter = one[u"letter"_s].toString(), .finish = one[u"finish"_s].toString(), .where = one[u"where"_s].toString(),
                                    .formula = one[u"formula"_s].toString(), .error = one[u"error"_s].toString(), .value = one[u"value"_s].toDouble(),
                                    .largest = one[u"largest"_s].toDouble(), .corners = numbers(one[u"corners"_s])});
        }
        for (const auto &value : read[u"presets"_s].toArray())
            state.presets << value.toString();
    }
    if (entity != m_entity || state.corners.size() != m_state.corners.size())
        m_chosen.clear();
    m_entity = entity;
    m_state = std::move(state);
    m_viewport.update();
    emit changed();
}

QString SketchCorners::preset() const {
    const auto &groups = m_state.groups;
    if (groups.isEmpty())
        return {};
    if (groups.size() == 1)
        return u"all"_s;
    if (groups.size() == m_state.corners.size())
        return u"each"_s;
    if (groups.size() != 2)
        return {};
    QStringList where{groups[0].where, groups[1].where};
    where.sort();
    if (where == QStringList{u"bottom"_s, u"top"_s})
        return u"top_bottom"_s;
    if (where == QStringList{u"left"_s, u"right"_s})
        return u"left_right"_s;
    if (where == QStringList{u"diagonal"_s, u"diagonal"_s})
        return u"diagonals"_s;
    return {};
}

QString SketchCorners::nameOf(int corner) const {
    const auto name = m_state.corners.value(corner).name;
    static const std::pair<const char *, const char *> known[] = {
        {"top left", QT_TR_NOOP("Top left")}, {"top right", QT_TR_NOOP("Top right")}, {"bottom right", QT_TR_NOOP("Bottom right")}, {"bottom left", QT_TR_NOOP("Bottom left")}};
    for (const auto &[core, words] : known)
        if (name == QLatin1String(core))
            return tr(words);
    return tr("Corner %1").arg(corner + 1);
}

QString SketchCorners::lengthText(double length) const {
    return m_project.show(length).text + (m_project.units().id == QLatin1String("mm") ? u" mm"_s : u" in"_s);
}

QString SketchCorners::shown(double length) const { return m_project.show(length).text; }

QString SketchCorners::spoken(int corner) const {
    if (corner < 0 || corner >= m_state.corners.size())
        return {};
    const auto &one = m_state.corners[corner];
    const auto *group = m_state.group(one.letter);
    const auto name = m_state.corners[corner].name.startsWith(u"corner"_s) ? nameOf(corner) : tr("%1 corner").arg(nameOf(corner));
    const auto size = !group || group->finish == QLatin1String("sharp") ? tr("sharp")
                      : group->finish == QLatin1String("chamfer")        ? tr("chamfer %1").arg(lengthText(one.value))
                                                                         : lengthText(one.value);
    return tr("%1, group %2, %3").arg(name, one.letter, size);
}

void SketchCorners::selectShape(const QStringList &lines) { m_picks.selectAll(lines); }

void SketchCorners::choose(int corner, bool also) {
    if (corner < 0 || corner >= m_state.corners.size())
        return;
    if (!also)
        m_chosen = {corner};
    else if (m_chosen.contains(corner))
        m_chosen.removeOne(corner);
    else
        m_chosen << corner;
    m_viewport.update();
    emit changed();
}

QString SketchCorners::send(QJsonObject args) {
    if (!m_sketch || m_entity.isEmpty())
        return tr("Select a closed shape first");
    args.insert(u"feature"_s, m_sketch->id);
    args.insert(u"entity"_s, m_entity);
    m_state.refused.reset();
    m_chosen.clear();
    if (m_project.execute(commandText(u"set_corners"_s, args, newId())))
        return {}; // the sketch is read again, and these with it
    const auto problem = m_project.problem();
    emit changed();
    return problem.isEmpty() ? tr("The corners cannot be changed in that way") : problem;
}

QString SketchCorners::usePreset(const QString &preset) { return send({{u"preset"_s, preset}}); }

QString SketchCorners::own(int corner) { return send({{u"own"_s, corner}}); }

QString SketchCorners::makeEqual() {
    QJsonArray join;
    for (const auto corner : std::as_const(m_chosen))
        join.append(corner);
    return send({{u"join"_s, join}});
}

QString SketchCorners::moveTo(int corner, const QString &letter) {
    if (m_state.corners.value(corner).letter == letter)
        return {};
    return send({{u"corner"_s, corner}, {u"to"_s, letter}});
}

QString SketchCorners::setFinish(const QString &letter, const QString &finish) { return send({{u"group"_s, letter}, {u"finish"_s, finish}}); }

QString SketchCorners::setSize(const QString &letter, const QString &formula, const QList<NewParameter> &create, const QString &finish) {
    QJsonObject args{{u"group"_s, letter}, {u"value"_s, bare(formula)}}; // "=r_corner" is typed, r_corner is the formula
    if (!finish.isEmpty())
        args.insert(u"finish"_s, finish);
    if (!create.isEmpty())
        args.insert(u"create"_s, createArgument(create));
    const auto problem = send(args);
    if (problem.isEmpty() || !m_sketch)
        return problem;
    // What it would have touched, for the red marks (R-SKT-036 C3); the size in force stays (C4).
    args.insert(u"feature"_s, m_sketch->id);
    args.insert(u"entity"_s, m_entity);
    QString reason;
    const auto text = m_project.query(u"sketch_corners"_s, QJsonDocument(args).toJson(), &reason);
    const auto proposed = QJsonDocument::fromJson(text.value_or(QByteArray())).object()[u"proposed"_s].toObject();
    if (!proposed.isEmpty()) {
        QStringList sides;
        for (const auto &side : proposed[u"sides"_s].toArray())
            sides << side.toString();
        m_state.refused = CornersState::Refused{.group = letter, .error = tr("Largest that fits: %1").arg(shown(proposed[u"largest"_s].toDouble())),
                                                .largest = proposed[u"largest"_s].toDouble(), .corners = numbers(proposed[u"corners"_s]), .sides = sides};
        m_viewport.update();
        emit changed();
    }
    return problem;
}

double SketchCorners::badgeSize() const { return scaled(BADGE); }

std::optional<QPointF> SketchCorners::badgeOf(int corner) const {
    if (!m_sketch || m_state.outline != QLatin1String("closed") || corner < 0 || corner >= m_state.corners.size())
        return {};
    const SketchSight sight(m_viewport.camera(), {double(m_viewport.width()), double(m_viewport.height())}, m_sketch->place);
    QPointF middle;
    for (const auto &one : m_state.corners)
        middle += sight.seen(one.point) / double(m_state.corners.size());
    const auto at = sight.seen(m_state.corners[corner].point);
    const QLineF out(middle, at);
    if (out.length() < 1e-6)
        return at;
    return at + (at - middle) / out.length() * scaled(OUTSIDE);
}

std::optional<int> SketchCorners::badgeAt(const QPointF &at) const {
    const double reach = badgeSize() / 2 + 1;
    std::optional<int> found;
    double best = reach;
    for (int i = 0; i < m_state.corners.size(); ++i)
        if (const auto place = badgeOf(i); place && QLineF(*place, at).length() <= best) {
            best = QLineF(*place, at).length();
            found = i;
        }
    return found;
}

void SketchCorners::draw(render::View &view, const ViewColours &) {
    if (!m_sketch || m_state.outline != QLatin1String("closed"))
        return;
    const auto &refused = m_state.refused;
    if (refused && !refused->sides.isEmpty()) { // the sides that have too little room, in red
        render::Drawing sides(m_sketch->place);
        for (const auto &side : refused->sides)
            sides.line(outlineOf(entityOf(m_sketch->entities, side)));
        if (auto body = sides.body())
            view.layers.push_back({.body = std::move(body), .fill = {}, .line = colour(WRONG), .width = 3, .over = true});
    }
    const double pixels = m_viewport.devicePixelRatio();
    const int side = int(std::ceil(badgeSize() * pixels));
    for (int i = 0; i < m_state.corners.size(); ++i) {
        auto place = *badgeOf(i);
        if (m_dragging && m_pressed == i && m_at)
            place = *m_at;
        const auto &letter = m_state.corners[i].letter;
        const auto *group = m_state.group(letter);
        const bool wrong = (refused && refused->corners.contains(i)) || (group && !group->error.isEmpty());
        const QPointF corner = place - QPointF(badgeSize(), badgeSize()) / 2;
        view.labels.push_back({{std::round(corner.x() * pixels), std::round(corner.y() * pixels)}, badge(letter, m_chosen.contains(i), wrong, side)});
    }
}

bool SketchCorners::press(const QMouseEvent &event, bool twice) {
    if (!m_active || !isShown() || twice || event.button() != Qt::LeftButton)
        return false;
    m_pressed = badgeAt(event.position());
    if (!m_pressed)
        return false;
    m_from = event.position();
    m_dragging = false;
    return true;
}

bool SketchCorners::move(const QMouseEvent &event) {
    if (!m_pressed || !m_from)
        return false;
    if (!m_dragging && QLineF(*m_from, event.position()).length() >= QApplication::startDragDistance())
        m_dragging = true;
    if (m_dragging) {
        m_at = event.position();
        m_viewport.update();
    }
    return true;
}

bool SketchCorners::release(const QMouseEvent &event) {
    if (!m_pressed)
        return false;
    const int corner = *std::exchange(m_pressed, std::nullopt);
    const bool dragged = std::exchange(m_dragging, false);
    m_at.reset();
    m_from.reset();
    if (dragged) { // dropped on the badge of another group: it joins that group (R-SKT-035 C5)
        std::optional<int> onto;
        double best = badgeSize() / 2 + 1;
        for (int i = 0; i < m_state.corners.size(); ++i)
            if (const auto place = badgeOf(i); i != corner && place && QLineF(*place, event.position()).length() <= best) {
                best = QLineF(*place, event.position()).length();
                onto = i;
            }
        if (onto)
            moveTo(corner, m_state.corners[*onto].letter);
        m_viewport.update();
        return true;
    }
    if (event.modifiers().testFlag(Qt::AltModifier))
        own(corner); // a group of its own at the size it has (R-SKT-035 C3)
    else
        choose(corner, event.modifiers().testFlag(Qt::ShiftModifier));
    return true;
}
