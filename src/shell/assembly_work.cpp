#include "assembly_work.h"

#include "project.h"
#include "selection.h"
#include "sketch_command.h"
#include "sketch_links.h"
#include "viewport.h"

#include <QJsonArray>
#include <QJsonDocument>

#include <algorithm>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <utility>
#include <vector>

namespace {

using Qt::StringLiterals::operator""_s;
using Qt::StringLiterals::operator""_L1;

/** Between what is there and what is placed beside it, in millimetres. */
constexpr double GAP = 20;

QJsonArray idsOf(const QStringList &paths) {
    QJsonArray ids;
    for (const auto &path : paths)
        ids.append(AssemblyList::lastOf(path));
    return ids;
}

bool isIn(const QString &path, const QString &group) { return group.isEmpty() || path == group || path.startsWith(group + u'/'); }

} // namespace

AssemblyWork::AssemblyWork(Project &project, Selection &selection, Viewport &view, QObject *parent)
    : QObject(parent), m_project(project), m_selection(selection), m_view(view),
      m_pull(project, u"mate_preview"_s,
             [this](const QJsonObject &answer) {
                 if (answer["holds"_L1].toBool())
                     showElsewhere(placedIn(answer));
                 ask();
             }),
      m_levels(
          [](const Bodies &bodies, const JobToken &token) {
              for (const auto &body : bodies) {
                  if (token.isCancelled())
                      return false;
                  body->levels();
              }
              return true;
          },
          [this](const Bodies &) { return m_isShown; },
          [this](const Bodies &bodies, bool) {
              m_look.ready.insert(bodies.begin(), bodies.end());
              show();
          },
          QThread::LowPriority) {
    connect(&project, &Project::opened, this, [this] {
        m_open.clear();
        m_chosen.clear();
        m_unfolded.clear();
        read();
    });
    connect(&project, &Project::changed, this, &AssemblyWork::read);
    connect(&project, &Project::bodiesChanged, this, [this] {
        if (m_isShown)
            show();
    });
    connect(&selection, &Selection::changed, this, &AssemblyWork::follow);
    read();
}

AssemblyWork::~AssemblyWork() = default;

void AssemblyWork::setShown(bool shown) {
    if (std::exchange(m_isShown, shown) == shown)
        return;
    stopPreview();
    m_selection.clear(); // what is selected in Model is no part of the assembly, and the other way round
    if (shown) {
        read();
    } else {
        m_levels.cancel();
        m_chosen.clear();
        m_view.setOwnScene(std::nullopt);
        emit choiceChanged();
    }
    emit stateChanged();
}

QStringList AssemblyWork::missing() const {
    QStringList paths;
    for (const auto &place : m_list.places)
        if (place.missing && !place.hidden)
            paths << place.path;
    return paths;
}

QStringList AssemblyWork::known(const QStringList &paths) const {
    QStringList found;
    for (const auto &path : paths) {
        QString group;
        const auto way = path.split(u'/', Qt::SkipEmptyParts);
        const bool stands = !way.isEmpty() && std::ranges::all_of(way, [&](const QString &id) {
            const auto *one = m_list.instance(id);
            const bool fits = one && one->parent == group;
            group = fits && one->isGroup() ? one->source : QString();
            return fits;
        });
        if (stands)
            found << path;
    }
    return found;
}

void AssemblyWork::readPlacements() {
    m_level = m_list.groupAt(m_open);
    const auto args = m_level.isEmpty() ? QJsonObject{} : QJsonObject{{"into"_L1, m_level}};
    const bool isRead = m_isShown && !m_list.instances.isEmpty() && !m_project.isClosed();
    m_placements = PlacementList::read(isRead ? m_project.query(u"placements"_s, QJsonDocument(args).toJson(QJsonDocument::Compact)).value_or(QByteArray()) : QByteArray());
}

void AssemblyWork::read() {
    const auto answer = m_project.isClosed() ? std::nullopt : m_project.query(u"assembly"_s);
    m_list = AssemblyList::read(answer.value_or(QByteArray()));
    m_mates = MateList::read(m_isShown && answer ? m_project.query(u"mates"_s).value_or(QByteArray()) : QByteArray());
    m_links = LinkList::read(m_isShown && answer ? m_project.query(u"links"_s).value_or(QByteArray()) : QByteArray());
    while (!m_open.isEmpty() && (known({m_open}).isEmpty() || m_list.groupAt(m_open).isEmpty()))
        m_open = AssemblyList::parentOf(m_open);
    readPlacements();
    const auto still = known(m_chosen);
    const bool otherChoice = still != m_chosen;
    m_chosen = still;
    emit listChanged();
    emit stateChanged(); // a source may be missing now
    if (otherChoice)
        emit choiceChanged();
    if (m_isShown)
        show();
}

/** The folded sub-assemblies that nobody works on, while somebody works on something (R-ASM-003 C4, C5). */
QSet<QString> AssemblyWork::idle() const {
    QSet<QString> found;
    if (m_isExact || (m_open.isEmpty() && m_chosen.isEmpty()))
        return found;
    const std::function<void(const QString &)> visit = [&](const QString &path) {
        for (const auto *one : m_list.in(m_list.groupAt(path))) {
            if (!one->isGroup())
                continue;
            const auto here = AssemblyList::join(path, one->id);
            if (std::ranges::any_of(m_chosen, [&](const QString &chosen) { return isIn(here, chosen); }) || here == m_open)
                continue;
            const bool holdsWork = isIn(m_open, here) || std::ranges::any_of(m_chosen, [&](const QString &chosen) { return isIn(chosen, here); });
            if (holdsWork || m_unfolded.contains(here))
                visit(here);
            else
                found << here;
        }
    };
    visit({});
    return found;
}

void AssemblyWork::show() {
    const auto &bodies = m_view.bodies();
    std::erase_if(m_look.ready, [&](const auto &body) {
        return std::ranges::none_of(bodies.bodies(), [&](const auto &one) { return one.second.body == body; });
    });
    const bool isElsewhere = m_list.groupAt(m_open) != m_level;
    if (isElsewhere)
        readPlacements();
    const auto simplified = idle();
    const bool isOther = simplified != m_simplified || isElsewhere;
    m_simplified = m_look.simplified = simplified;
    draw();
    showChoice();
    prepare();
    if (isOther)
        emit stateChanged();
}

/** Has the lighter meshes made that are not there yet. */
void AssemblyWork::prepare() {
    if (m_simplified.isEmpty())
        return;
    std::set<std::shared_ptr<const render::Body>> wanted;
    for (const auto &source : m_list.sources)
        for (const auto &id : source.bodies)
            if (const auto found = m_view.bodies().bodies().find(id.toStdString()); found != m_view.bodies().bodies().end())
                if (!m_look.ready.contains(found->second.body))
                    wanted.insert(found->second.body);
    Bodies bodies(wanted.begin(), wanted.end());
    if (!bodies.empty() && !(m_levels.isRunning() && *m_levels.input() == bodies))
        m_levels.start(std::move(bodies));
}

/** Selects the bodies of the chosen ones, as the view lights them up. */
void AssemblyWork::showChoice() {
    std::vector<render::Item> items;
    if (!m_chosen.isEmpty())
        for (const auto &one : m_scene.bodies()) {
            const auto path = assembly_scene::pathOf(one.first);
            if (std::ranges::any_of(m_chosen, [&](const QString &chosen) { return isIn(path, chosen); }))
                items.push_back({one.first, render::Kind::body, 0});
        }
    m_isTelling = true;
    m_selection.set(std::move(items));
    m_isTelling = false;
}

/** The selection was cleared or set elsewhere, as by Esc: what is chosen follows. */
void AssemblyWork::follow() {
    if (!m_isShown || m_isTelling)
        return;
    QStringList paths;
    for (const auto &item : m_selection.items()) {
        const auto unit = item.body.find(':') == std::string::npos ? QString() : AssemblyList::unitIn(assembly_scene::pathOf(item.body), m_open);
        if (!unit.isEmpty() && !paths.contains(unit))
            paths << unit;
    }
    choose(paths);
}

void AssemblyWork::choose(const QStringList &paths) {
    auto now = known(paths);
    if (!now.isEmpty()) {
        const auto parent = AssemblyList::parentOf(now.last());
        now.removeIf([&](const QString &path) { return AssemblyList::parentOf(path) != parent; });
        if (!isIn(now.last(), m_open) || now.last() == m_open)
            m_open = {}; // it is not in the open one, which is closed then
    }
    if (now == m_chosen)
        return m_isShown ? showChoice() : void();
    m_chosen = now;
    if (m_isShown)
        show();
    emit choiceChanged();
}

void AssemblyWork::toggle(const QString &path) {
    auto paths = m_chosen;
    if (!paths.removeOne(path)) {
        if (!paths.isEmpty() && AssemblyList::parentOf(paths.first()) != AssemblyList::parentOf(path))
            paths.clear();
        paths << path;
    }
    choose(paths);
}

void AssemblyWork::openGroup(const QString &path) {
    if (path == m_open || (!path.isEmpty() && m_list.groupAt(path).isEmpty()))
        return;
    m_open = path;
    m_chosen.clear();
    if (m_isShown)
        show();
    emit choiceChanged();
}

void AssemblyWork::openParent(const QString &group) {
    if (m_list.groupAt(m_open) == group)
        return;
    for (const auto &place : m_list.places) {
        auto path = AssemblyList::parentOf(place.path);
        while (!path.isEmpty() && m_list.groupAt(path) != group)
            path = AssemblyList::parentOf(path);
        if (m_list.groupAt(path) == group)
            return openGroup(path);
    }
}

QString AssemblyWork::pairOf(const MateList::Mate &mate) const {
    const auto partOf = [this](const MateList::End &end) {
        const auto *part = m_list.instance(end.pick["place"_L1].toString()); // the one picked, also inside a sub-assembly
        return part ? part->name : end.instance;
    };
    const auto moving = partOf(mate.moving), still = partOf(mate.still);
    return tr("%1 on %2", "the part that moves and the one it moves on").arg(moving, still);
}

void AssemblyWork::closeGroup() {
    if (m_open.isEmpty())
        return;
    const auto was = m_open;
    m_open = AssemblyList::parentOf(was);
    m_chosen = {was};
    if (m_isShown)
        show();
    emit choiceChanged();
}

void AssemblyWork::setPositioning(bool isPositioning) {
    if (std::exchange(m_isPositioning, isPositioning) != isPositioning)
        emit stateChanged();
}

void AssemblyWork::setExact(bool isExact) {
    if (std::exchange(m_isExact, isExact) != isExact && m_isShown)
        show();
}

void AssemblyWork::setUnfolded(const QSet<QString> &paths) {
    if (std::exchange(m_unfolded, paths) != paths && m_isShown)
        show();
}

bool AssemblyWork::run(const QString &type, const QJsonObject &args, const QString &group) {
    const bool done = m_project.execute(commandText(type, args, group.isEmpty() ? newId() : group));
    emit said(done ? QString() : m_project.problem());
    return done;
}

/** Runs a command that places something, and chooses what it placed. */
bool AssemblyWork::chooseNew(const QString &type, const QJsonObject &args, const QString &group) {
    const auto where = m_open;
    QSet<QString> before;
    for (const auto &one : std::as_const(m_list.instances))
        before << one.id;
    if (!run(type, args, group))
        return false;
    for (const auto *one : m_list.in(m_list.groupAt(where)))
        if (!before.contains(one->id)) {
            choose({AssemblyList::join(where, one->id)});
            break;
        }
    return true;
}

bool AssemblyWork::insert(QJsonObject source) {
    const auto place = m_list.placementOf(m_open);
    render::Vec3 to;
    if (const auto there = assembly_scene::boundsOf(m_scene, m_open.isEmpty() ? QStringList{} : QStringList{m_open})) {
        to.x = there->high.x + GAP;
        std::optional<double> left;
        if (const auto *part = m_list.source(source.value("part"_L1).toString()))
            for (const auto &id : part->bodies)
                if (const auto found = m_view.bodies().bodies().find(id.toStdString()); found != m_view.bodies().bodies().end())
                    left = std::min(left.value_or(found->second->bounds.low.x), found->second->bounds.low.x);
        to.x -= left.value_or(0);
    } else {
        to = place.shift;
    }
    return insert(std::move(source), {.turn = render::Placement().turn, .shift = to}); // it stands as its source does, however the open one is turned
}

bool AssemblyWork::placeAll(const QString &part) {
    QStringList wanted;
    if (m_list.instances.isEmpty())
        for (const auto &one : m_list.sources)
            if (one.part != part)
                wanted << one.part;
    if (!part.isEmpty())
        wanted << part;
    const auto group = newId();
    return std::ranges::all_of(wanted, [&](const auto &one) { return run(u"insert_instance"_s, {{u"part"_s, one}}, group); });
}

bool AssemblyWork::insert(QJsonObject source, const render::Placement &place, const QString &group) {
    source.insert("at"_L1, numbersOf(m_list.placementOf(m_open).undone().then_inside(place)));
    if (!m_open.isEmpty())
        source.insert("into"_L1, m_list.groupAt(m_open));
    return chooseNew(u"insert_instance"_s, source, group);
}

/** The arguments of `move_instances` for the chosen ones, in the axes of what they are in. */
QJsonObject AssemblyWork::motion(const render::Vec3 &way, const std::optional<render::Vec3> &grip) const {
    const auto in = m_list.placementOf(place());
    render::Placement by;
    by.shift = in.unturned(way);
    QJsonObject args{{"instances"_L1, idsOf(m_chosen)}, {"by"_L1, numbersOf(by)}};
    if (grip) {
        const auto point = in.back(*grip);
        args.insert("grip"_L1, QJsonArray{point.x, point.y, point.z});
    }
    return args;
}

void AssemblyWork::stopPreview() {
    m_wanted.reset();
    m_pull.cancel();
    m_look.by = {};
    m_look.dragged.clear();
    m_look.moved.clear();
}

bool AssemblyWork::moveBy(const render::Vec3 &way, const std::optional<render::Vec3> &grip, const QString &group) {
    if (m_chosen.isEmpty())
        return false;
    stopPreview();
    const bool done = run(u"move_instances"_s, motion(way, grip), group);
    if (!done && m_isShown)
        show();
    return done;
}

void AssemblyWork::draw() {
    m_scene = assembly_scene::build(m_list, m_view.bodies(), m_look);
    if (!m_look.dragged.isEmpty() || !m_look.moved.isEmpty())
        m_view.sceneMoves();
    m_view.setOwnScene(m_scene);
    emit drawn();
}

void AssemblyWork::preview(const render::Vec3 &way, const std::optional<render::Vec3> &grip) {
    if (way == render::Vec3{}) {
        stopPreview();
        return draw();
    }
    if (const auto here = m_list.groupAt(place()); m_mates.isIn(here) || m_placements.isIn(here)) {
        m_wanted = QJsonObject{{"type"_L1, u"move_instances"_s}, {"args"_L1, motion(way, grip)}};
        return ask();
    }
    m_look.by = way;
    m_look.dragged = QSet<QString>(m_chosen.begin(), m_chosen.end());
    draw();
}

/** Works out the newest drag as soon as the one before is done, so that a quick pointer never leaves the part behind. */
void AssemblyWork::ask() {
    if (m_wanted && !m_pull.isRunning())
        m_pull.read(*std::exchange(m_wanted, std::nullopt));
}

void AssemblyWork::showElsewhere(const QHash<QString, render::Placement> &moved) {
    m_look.moved = moved;
    if (m_isShown)
        draw();
}

QHash<QString, render::Placement> AssemblyWork::placedIn(const QJsonObject &answer) {
    QHash<QString, render::Placement> moved;
    for (const auto &one : answer["placed"_L1].toArray())
        moved.insert(one["instance"_L1].toString(), placementIn(one["at"_L1]));
    return moved;
}

const MateList::Mate *AssemblyWork::leading() const {
    if (m_chosen.size() != 1)
        return nullptr;
    for (const auto &one : m_mates.fixedTo(AssemblyList::lastOf(m_chosen.first())))
        for (const auto *mate : m_mates.of(one))
            if (mate->type != "fastened"_L1)
                return mate;
    return nullptr;
}

bool AssemblyWork::hide(bool isHidden) {
    const auto step = newId();
    return std::ranges::all_of(QStringList(m_chosen), [&](const QString &path) {
        return run(u"set_instance"_s, {{"instance"_L1, AssemblyList::lastOf(path)}, {"hidden"_L1, isHidden}}, step);
    });
}

/** The joints that go when these instances are deleted: their own, and those in sub-assemblies that nothing places any more. */
QStringList AssemblyWork::matesWith(const QStringList &instances) const {
    QSet<QString> placed;
    QStringList open{QString()};
    while (!open.isEmpty())
        for (const auto *one : m_list.in(open.takeLast()))
            if (one->isGroup() && !instances.contains(one->id) && !placed.contains(one->source)) {
                placed << one->source;
                open << one->source;
            }
    const auto isGone = [&](const MateList::End &end) {
        return std::ranges::any_of(end.pick[u"place"].toString().split(u'/'), [&](const QString &id) { return instances.contains(id); });
    };
    QStringList found;
    for (const auto &mate : m_mates.mates)
        if (isGone(mate.still) || isGone(mate.moving) || (!mate.parent.isEmpty() && !placed.contains(mate.parent)))
            found << mate.id;
    return found;
}

bool AssemblyWork::mayRemoveMates(const QStringList &mates) const {
    QStringList sketches, names;
    for (const auto &mate : mates) {
        const auto args = QJsonDocument(QJsonObject{{"mate"_L1, mate}}).toJson(QJsonDocument::Compact);
        const auto its = QJsonDocument::fromJson(m_project.query(u"interface"_s, args).value_or(QByteArray())).object();
        if (const auto sketch = its[u"sketch"].toString(); !sketch.isEmpty() && !linkedBy(m_project, sketch).parts.isEmpty()) {
            sketches << sketch;
            names << its[u"name"].toString();
        }
    }
    return mayGoWith(m_view.window(), m_project, names.join(u", "_s), sketches);
}

bool AssemblyWork::remove() {
    const auto chosen = m_chosen;
    QStringList ids;
    for (const auto &path : chosen)
        ids << AssemblyList::lastOf(path);
    return !chosen.isEmpty() && mayRemoveMates(matesWith(ids)) && run(u"delete_instances"_s, {{"instances"_L1, idsOf(chosen)}});
}

bool AssemblyWork::group() {
    const auto isTaken = [this](const QString &name) {
        return std::ranges::any_of(m_list.groups, [&](const auto &one) { return one.name == name; });
    };
    auto name = tr("Sub-assembly");
    for (int number = 2; isTaken(name); ++number)
        name = tr("Sub-assembly %1").arg(number);
    QJsonObject args{{"name"_L1, name}};
    const auto where = place();
    if (!where.isEmpty())
        args.insert("into"_L1, m_list.groupAt(where));
    if (!m_chosen.isEmpty())
        args.insert("instances"_L1, idsOf(m_chosen));
    if (where != m_open)
        m_open = where;
    return chooseNew(u"create_assembly"_s, args);
}

bool AssemblyWork::choseGroup() const { return m_chosen.size() == 1 && !m_list.groupAt(m_chosen.first()).isEmpty(); }

bool AssemblyWork::dissolve() { return choseGroup() && run(u"dissolve_assembly"_s, {{"instance"_L1, AssemblyList::lastOf(m_chosen.first())}}); }
