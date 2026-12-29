#include "mate_mode.h"

#include "assembly_work.h"
#include "camera_turn.h"
#include "ghosts.h"
#include "project.h"
#include "renderer.h"
#include "sketch_command.h"
#include "theme.h"
#include "viewport.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QKeyEvent>
#include <QMouseEvent>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <optional>
#include <utility>
#include <vector>

namespace {

using namespace Qt::StringLiterals;
using render::Vec3;

constexpr int SWAY = 1200; // milliseconds, there and back
/** How far a part without limits sways: in millimetres, or in degrees, a tenth of a turn. */
constexpr double FREE_WAY = 20, FREE_TURN = 36;
/** The arrow of a joint, in pixels: half its length, the radius of the one that turns, and its head. */
constexpr double REACH = 60, RADIUS = 28, HEAD = 9;
/** A dash that is longer than any arrow: the line is drawn whole. */
constexpr double WHOLE = 1e9;

render::Colour colour(const QColor &c) { return {c.redF(), c.greenF(), c.blueF(), 1}; }
render::Size sizeOf(const Viewport &view) { return {double(view.width()), double(view.height())}; }

/** A movement of a joint by itself, in the axes of the joint. */
render::Placement movement(const QString &way, double by) {
    render::Placement made;
    if (way == "travel"_L1) {
        made.shift.z = by;
    } else if (way == "x"_L1) {
        made.shift.x = by;
    } else if (way == "y"_L1) {
        made.shift.y = by;
    } else {
        const double angle = by * std::numbers::pi / 180, c = std::cos(angle), s = std::sin(angle);
        if (way == "turn"_L1)
            made.turn = {c, -s, 0, s, c, 0, 0, 0, 1};
        else if (way == "tilt_x"_L1)
            made.turn = {1, 0, 0, 0, c, -s, 0, s, c};
        else
            made.turn = {c, 0, s, 0, 1, 0, -s, 0, c};
    }
    return made;
}

/** A tenth of the range of a way to move, to the side with more room. */
double tenth(const MateList::Freedom &way) {
    const double free = way.turns ? FREE_TURN : FREE_WAY;
    if (!way.lowest && !way.highest)
        return free;
    if (!way.lowest)
        return -free;
    if (!way.highest)
        return free;
    const double up = way.highest->value - way.value, down = way.value - way.lowest->value;
    return (way.highest->value - way.lowest->value) / 10 * (up >= down ? 1 : -1);
}

} // namespace

MateMode::MateMode(const ModeHost &host, AssemblyWork &work, QObject *parent)
    : QObject(parent), m_project(host.project), m_work(work), m_view(host.viewport),
      m_panel(new MatePanel(host.project, host.properties.parentWidget())), m_openProperties(host.openProperties),
      m_wantsNoMotion(&CameraTurn::systemWantsNoMotion), m_trial(host.project, u"mate_preview"_s, [this](const QJsonObject &answer) { show(answer); }) {
    host.properties.insertWidget(host.properties.count() - 1, m_panel, 1); // above the free space, which it takes
    m_panel->hide();
    m_sway.setDuration(SWAY);
    m_sway.setStartValue(0.0);
    m_sway.setEndValue(1.0);
    connect(&m_sway, &QVariantAnimation::valueChanged, this, [this](const QVariant &part) { swayTo(part.toDouble()); });
    connect(m_panel, &MatePanel::edited, this, &MateMode::tryIt);
    connect(m_panel, &MatePanel::accepted, this, &MateMode::accept);
    connect(m_panel, &MatePanel::cancelled, this, &MateMode::close);
    connect(m_panel, &MatePanel::sameWanted, this, &MateMode::acceptForAll);
    connect(m_panel, &MatePanel::removeWanted, this, [this] {
        const auto mate = m_mate;
        close();
        if (!mate.isEmpty())
            m_work.run(u"delete_mates"_s, {{"mates"_L1, QJsonArray{mate}}});
    });
    connect(m_panel, &MatePanel::changeWanted, this, [this] { edit(QString(m_conflict)); });
    connect(&work, &AssemblyWork::listChanged, this, &MateMode::follow);
    connect(&host.project, &Project::bodiesChanged, this, &MateMode::tryIt);
    connect(&work, &AssemblyWork::choiceChanged, this, [this] {
        if (m_isOpen && m_work.chosen().size() == 1)
            takeWhole(m_work.chosen().first()); // from the tree
    });
    host.onNarrowChanged([this] { m_opened = m_isOpen && m_openProperties(true); });
    setShown(false);
    m_view.addLayer(*this, Rank::Mates);
    m_view.keep(*this);
    join(host.modes);
}

MateMode::~MateMode() = default;

QString MateMode::nameAt(const QString &path) const {
    const auto *one = m_work.list().instance(path);
    return one ? one->name : QString();
}

QString MateMode::pickedOn(const MateList::End &end) const {
    const auto name = nameAt(AssemblyList::join(m_work.open(), end.instance));
    const auto on = end.pick["on"_L1].toString();
    const auto words = on == u"face"_s ? tr("face") : on == u"edge"_s ? tr("edge") : on == u"corner"_s ? tr("corner") : QString();
    return words.isEmpty() ? name : tr("%1 · %2", "a part and what was picked on it").arg(name, words);
}

void MateMode::openForChosen() {
    const auto chosen = m_work.chosen();
    QStringList others;
    for (const auto &path : chosen.mid(1))
        others << AssemblyList::lastOf(path);
    const auto first = AssemblyList::lastOf(chosen.value(0));
    const auto own = m_work.mates().of(first);
    const auto made = std::ranges::find_if(own, [&](const auto *mate) { return mate->moving.instance == first && !mate->automatic; });
    if (!chosen.isEmpty() && AssemblyList::parentOf(chosen.first()) != m_work.open())
        m_work.openGroup(AssemblyList::parentOf(chosen.first())); // a joint is between parts of one sub-assembly
    if (!others.isEmpty() && made != own.end())
        edit((*made)->id);
    else
        open(chosen.value(0));
    QStringList names;
    for (const auto &path : chosen.mid(1))
        names << nameAt(path);
    m_others = others;
    m_panel->setOthers(names);
}

void MateMode::open(const QString &moving) { start({}, moving); }

void MateMode::edit(const QString &mate) { start(mate, {}); }

void MateMode::start(const QString &mate, const QString &moving) {
    const auto *found = mate.isEmpty() ? nullptr : m_work.mates().mate(mate);
    if (!m_work.isShown() || (!mate.isEmpty() && !found))
        return;
    close();
    m_mate = mate;
    m_isOpen = true;
    if (found && m_work.list().groupAt(m_work.open()) != found->parent) {
        // The place of its sub-assembly, or the first one of several.
        for (const auto &place : m_work.list().places) {
            auto path = AssemblyList::parentOf(place.path);
            while (!path.isEmpty() && m_work.list().groupAt(path) != found->parent)
                path = AssemblyList::parentOf(path);
            if (m_work.list().groupAt(path) == found->parent) {
                m_work.openGroup(path);
                break;
            }
        }
    }
    m_work.choose({}); // its parts are picked now, not dragged
    m_work.setExact(true);
    if (found) {
        m_loaded = {found->moving.pick, found->still.pick};
        m_panel->load(*found, pickedOn(found->moving), pickedOn(found->still));
    } else {
        m_panel->reset();
    }
    m_panel->nameParts(true);
    m_panel->show();
    m_opened = m_openProperties(true);
    setShown(true);
    if (!moving.isEmpty())
        takeWhole(moving);
    else
        tryIt();
    m_panel->enter();
    announce();
    emit openChanged();
}

void MateMode::close() {
    if (!m_isOpen)
        return;
    m_isOpen = false;
    m_trial.cancel();
    m_sway.stop();
    setShown(false);
    m_mate.clear();
    m_others.clear();
    m_loaded = {};
    m_lit = {};
    m_hovered.reset();
    m_tried.reset();
    m_placed.clear();
    m_conflict.clear();
    m_swayed.clear();
    m_panel->hide();
    m_panel->nameParts(false);
    m_work.setExact(false);
    m_work.showElsewhere({});
    if (std::exchange(m_opened, false))
        m_openProperties(false);
    m_view.update();
    announce();
    emit openChanged();
}

/** What a click in the view is on, for the end that is next. */
void MateMode::take(const QPointF &at) {
    const auto hit = m_view.scene().pick(m_view.camera(), sizeOf(m_view), {at.x(), at.y()});
    if (!hit)
        return;
    const auto path = assembly_scene::pathOf(hit->item.body);
    if (AssemblyList::unitIn(path, m_work.open()).isEmpty())
        return; // it is not in the open sub-assembly
    const auto on = hit->item.kind == render::Kind::vertex ? u"corner"_s : hit->item.kind == render::Kind::edge ? u"edge"_s : u"face"_s;
    QString why;
    const QJsonObject asked{{"body"_L1, QString::fromStdString(assembly_scene::bodyOf(hit->item.body))}, {"on"_L1, on}, {"number"_L1, int(hit->item.number)}};
    const auto answer = m_project.query(u"mate_pick"_s, QJsonDocument(asked).toJson(QJsonDocument::Compact), &why);
    const auto found = QJsonDocument::fromJson(answer.value_or(QByteArray())).object();
    if (!answer || !found.contains("name"_L1)) {
        m_panel->refuse(answer ? found["reason"_L1].toString() : why);
        return;
    }
    const auto words = found["words"_L1].toString();
    put(path, {{"on"_L1, on}, {"name"_L1, found["name"_L1]}}, tr("%1 · %2", "a part and what was picked on it").arg(nameAt(path), words),
        found["sort"_L1].toString(), hit->item);
}

/** A part from the tree or from Make it move, without a place on it. */
void MateMode::takeWhole(const QString &path) {
    m_work.choose({});
    if (!AssemblyList::unitIn(path, m_work.open()).isEmpty())
        put(path, {{"on"_L1, u"part"_s}}, nameAt(path), u"whole"_s, {});
}

void MateMode::put(const QString &path, QJsonObject pick, const QString &words, const QString &sort, const Lit &lit) {
    const auto unit = [&](const QJsonObject &one) { return one["place"_L1].toString().section(u'/', 0, 0); };
    pick.insert("place"_L1, m_work.open().isEmpty() ? path : path.mid(m_work.open().size() + 1));
    const auto &moving = m_panel->pick(MatePanel::Moving), &still = m_panel->pick(MatePanel::Still);
    auto end = m_panel->next();
    if (moving && unit(moving->pick) == unit(pick))
        end = MatePanel::Moving; // another place on the same part
    else if (still && unit(still->pick) == unit(pick))
        end = MatePanel::Still;
    m_lit[end] = lit;
    m_panel->setPick(end, MatePanel::Pick{.pick = pick, .words = words, .sort = sort});
    m_view.update();
    announce();
    if (const auto said = hint(); said && QAccessible::isActive()) {
        QAccessibleAnnouncementEvent event(&m_view, *said);
        QAccessible::updateAccessibility(&event);
    }
}

/** What the command gets: all of a new joint, of one that is there only what is different. */
QJsonObject MateMode::arguments() const {
    auto args = m_panel->arguments();
    if (m_mate.isEmpty()) {
        if (const auto into = m_work.list().groupAt(m_work.open()); !into.isEmpty())
            args.insert("into"_L1, into);
        return args;
    }
    args.insert("mate"_L1, m_mate);
    if (args["moving"_L1].toObject() == m_loaded[MatePanel::Moving])
        args.remove("moving"_L1);
    if (args["still"_L1].toObject() == m_loaded[MatePanel::Still])
        args.remove("still"_L1);
    return args;
}

void MateMode::tryIt() {
    if (!m_isOpen)
        return;
    const bool isWhole = m_panel->pick(MatePanel::Moving) && m_panel->pick(MatePanel::Still);
    m_panel->setAcceptable(isWhole);
    m_panel->refuse({});
    m_panel->setConflict({});
    m_conflict.clear();
    if (!isWhole)
        return;
    if (m_project.rebuild().isRunning || m_project.rebuildWaits())
        return m_trial.cancel(); // bodiesChanged() comes after the rebuild, and tries it then
    if (!m_trial.read({{"type"_L1, m_mate.isEmpty() ? u"add_mate"_s : u"edit_mate"_s}, {"args"_L1, arguments()}}))
        m_panel->refuse(m_project.problem());
}

void MateMode::show(const QJsonObject &answer) {
    if (!m_isOpen)
        return;
    const bool holds = answer["holds"_L1].toBool();
    m_panel->setAcceptable(holds);
    m_panel->refuse(answer["reason"_L1].toString());
    m_placed = AssemblyWork::placedIn(answer);
    m_tried = holds ? std::optional(MateList::read(answer["mate"_L1].toObject())) : std::nullopt;
    if (!holds) {
        for (const auto &id : answer["conflicts"_L1].toArray())
            if (const auto *other = m_work.mates().mate(id.toString()); other && other->id != m_mate) {
                m_conflict = other->id;
                m_panel->setConflict(MatePanel::nameOf(other->type));
                break;
            }
        m_sway.stop();
        m_swayed.clear();
    }
    m_work.showElsewhere(m_placed);
    m_view.update();
    if (holds)
        sway();
}

/** Shows once what the joint does, each time that its type or its parts are others. */
void MateMode::sway() {
    const auto args = m_panel->arguments();
    const auto shown = QString::fromUtf8(QJsonDocument(QJsonObject{{"type"_L1, args["type"_L1]}, {"moving"_L1, args["moving"_L1]}, {"still"_L1, args["still"_L1]}}).toJson(QJsonDocument::Compact));
    if (std::exchange(m_swayed, shown) == shown)
        return;
    m_sway.stop();
    if (!m_tried->freedoms.isEmpty() && !m_wantsNoMotion() && m_view.isVisible())
        m_sway.start();
}

/** The moving part, and what is fixed to it, so far through its sway. */
void MateMode::swayTo(double part) {
    if (!m_isOpen || !m_tried || m_tried->freedoms.isEmpty())
        return;
    const auto &way = m_tried->freedoms.first();
    const auto by = m_tried->axis.then_inside(movement(way.name, tenth(way) * std::sin(std::numbers::pi * part))).then_inside(m_tried->axis.undone());
    auto placed = m_placed;
    for (const auto &id : m_work.mates().fixedTo(m_tried->moving.instance, m_mate))
        if (const auto *one = m_work.list().instance(id); one && id != m_tried->still.instance)
            placed.insert(id, part < 1 ? by.then_inside(placed.value(id, one->at)) : placed.value(id, one->at));
    m_work.showElsewhere(placed);
}

/** The project changed under the panel, as by undo. */
void MateMode::follow() {
    if (!m_isOpen)
        return;
    const auto stands = [&](const QJsonObject &pick) { return m_work.list().instance(AssemblyList::join(m_work.open(), pick["place"_L1].toString())); };
    const bool isGone = !m_mate.isEmpty() && !m_work.mates().mate(m_mate);
    if (isGone || std::ranges::any_of(std::array{MatePanel::Moving, MatePanel::Still}, [&](auto end) { return m_panel->pick(end) && !stands(m_panel->pick(end)->pick); }))
        return close();
    tryIt();
}

bool MateMode::accept() { return make(newId(), false); }
bool MateMode::acceptForAll() { return make(newId(), true); }

bool MateMode::make(const QString &group, bool isForAll) {
    if (!m_isOpen || !m_panel->read() || !m_panel->pick(MatePanel::Moving) || !m_panel->pick(MatePanel::Still))
        return false;
    const auto args = arguments();
    const bool isNew = m_mate.isEmpty(), isChanged = isNew || m_panel->isChanged();
    const auto type = isNew ? u"add_mate"_s : u"edit_mate"_s;
    const auto others = m_others;
    const auto moving = AssemblyList::join(m_work.open(), args.contains("moving"_L1) || isNew ? args["moving"_L1]["place"_L1].toString() : m_loaded[MatePanel::Moving]["place"_L1].toString());
    QStringList before;
    for (const auto &one : m_work.mates().mates)
        before << one.id;
    // The list is read again within the command, which would close the panel or try the joint once more.
    m_isOpen = false;
    const bool isMade = !isChanged || m_work.run(type, args, group);
    m_isOpen = true;
    if (!isMade) {
        m_panel->refuse(m_project.problem());
        return false;
    }
    auto mate = m_mate;
    if (isNew)
        for (const auto &one : m_work.mates().mates)
            if (!before.contains(one.id))
                mate = one.id;
    close();
    if (isForAll && !others.isEmpty())
        m_work.run(u"repeat_mate"_s, {{"mate"_L1, mate}, {"instances"_L1, QJsonArray::fromStringList(others)}}, group);
    // Only the unit of the open sub-assembly can be chosen, also when the pick was deeper in it.
    m_work.choose({AssemblyList::unitIn(moving, m_work.open())});
    return true;
}

std::optional<QString> MateMode::hint() const {
    if (!m_isOpen)
        return {};
    if (!m_panel->pick(MatePanel::Moving))
        return tr("Click the part that moves, on the edge or the face that it moves along");
    if (!m_panel->pick(MatePanel::Still))
        return tr("Now click what it moves on");
    return tr("Enter adds the joint · Esc removes the preview");
}

std::optional<QString> MateMode::name() const { return m_isOpen ? std::optional(QString()) : std::nullopt; }
std::optional<QString> MateMode::properties() const { return m_isOpen ? std::optional(QString()) : std::nullopt; }

void MateMode::hover(const std::optional<QPointF> &at) {
    m_hovered.reset();
    if (!at || !isShown())
        return;
    if (const auto hit = m_view.scene().pick(m_view.camera(), sizeOf(m_view), {at->x(), at->y()}))
        if (!AssemblyList::unitIn(assembly_scene::pathOf(hit->item.body), m_work.open()).isEmpty())
            m_hovered = hit->item;
}

/** A double-click opens no sub-assembly while parts are picked. */
bool MateMode::press(const QMouseEvent &event, bool twice) { return isShown() && twice && event.button() == Qt::LeftButton; }

bool MateMode::click(const QPointF &at) {
    if (!isShown())
        return false;
    take(at);
    return true;
}

bool MateMode::key(QKeyEvent &event) {
    if (!isShown() || event.type() == QEvent::KeyRelease || (event.key() != Qt::Key_Return && event.key() != Qt::Key_Enter))
        return false;
    event.accept();
    if (event.type() == QEvent::KeyPress && !event.isAutoRepeat())
        accept();
    return true;
}

/** An arrow along the line, around the axis or over the face, as large on the screen at any zoom. */
render::Lines MateMode::axisLines(double pixel) const {
    render::Lines lines;
    const auto at = m_work.list().placementOf(m_work.open()).then_inside(m_tried->axis);
    const auto arrow = [&](const Vec3 &along, const Vec3 &beside) {
        const auto tip = along * (REACH * pixel);
        lines.push_back({at.point(tip * -1), at.point(tip)});
        for (const double side : {1.0, -1.0})
            lines.push_back({at.point(tip * side + (along * -side + beside * 0.6) * (HEAD * pixel)), at.point(tip * side),
                             at.point(tip * side + (along * -side - beside * 0.6) * (HEAD * pixel))});
    };
    const auto turn = [&](const Vec3 &x, const Vec3 &y) {
        std::vector<Vec3> arc;
        for (int step = 0; step <= 27; ++step) { // three quarters of a circle
            const double angle = step * std::numbers::pi / 18;
            arc.push_back(at.point((x * std::cos(angle) + y * std::sin(angle)) * (RADIUS * pixel)));
        }
        lines.push_back(std::move(arc));
        const auto end = y * (-RADIUS * pixel);
        for (const double side : {1.0, -1.0})
            lines.push_back({at.point(end), at.point(end + (x * -1.0 + y * (0.6 * side)) * (HEAD * pixel))});
    };
    for (const auto &way : m_tried->freedoms) {
        if (way.name == "travel"_L1)
            arrow({0, 0, 1}, {1, 0, 0});
        else if (way.name == "x"_L1)
            arrow({1, 0, 0}, {0, 1, 0});
        else if (way.name == "y"_L1)
            arrow({0, 1, 0}, {1, 0, 0});
        else if (way.name == "tilt_x"_L1)
            turn({0, 1, 0}, {0, 0, 1});
        else if (way.name == "tilt_y"_L1)
            turn({0, 0, 1}, {1, 0, 0});
        else
            turn({1, 0, 0}, {0, 1, 0});
    }
    return lines;
}

void MateMode::draw(render::View &view, const ViewColours &colours) {
    view.hovered = m_hovered;
    for (const auto &lit : m_lit)
        if (lit)
            view.selected.push_back(*lit);
    if (!m_tried || m_tried->freedoms.isEmpty())
        return;
    const auto foot = m_work.list().placementOf(m_work.open()).point(m_tried->axis.shift);
    if (auto body = render::dashes(axisLines(m_view.camera().pixel(foot, sizeOf(m_view))), WHOLE, 1))
        view.layers.push_back({.body = std::move(body), .fill = {}, .line = colour(colours.accent), .width = 2, .over = true});
}
