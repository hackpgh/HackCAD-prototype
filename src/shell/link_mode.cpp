#include "link_mode.h"

#include "assembly_work.h"
#include "drive_box.h"
#include "project.h"
#include "sketch_command.h"

#include <QBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>

#include <algorithm>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

/** Degrees per second of one turn per minute. */
constexpr double PER_RPM = 6;

} // namespace

LinkMode::LinkMode(const ModeHost &host, AssemblyWork &work, QObject *parent)
    : QObject(parent), m_project(host.project), m_work(work), m_panel(new LinkPanel(host.project, host.properties.parentWidget())),
      m_motion(new JointDrive(host.project, work, this)), m_openProperties(host.openProperties) {
    host.properties.insertWidget(host.properties.count() - 1, m_panel, 1); // above the free space, which it takes
    m_panel->hide();
    connect(m_panel, &LinkPanel::accepted, this, &LinkMode::accept);
    connect(m_panel, &LinkPanel::cancelled, this, &LinkMode::close);
    connect(m_panel, &LinkPanel::given, this, &LinkMode::take);
    connect(m_panel, &LinkPanel::jointWanted, this, &LinkMode::drive);
    connect(m_panel, &LinkPanel::removeWanted, this, [this] { m_work.run(u"delete_links"_s, {{"links"_L1, QJsonArray{m_link}}}); });
    const auto &box = m_panel->drive();
    connect(&box, &DriveBox::dragged, this, [this](double value) {
        if (const auto *mate = m_work.mates().mate(m_mate))
            m_motion->show(m_mate, LinkList::drivenWay(*mate)->value, value);
    });
    connect(&box, &DriveBox::released, m_motion, &JointDrive::keep);
    connect(&box, &DriveBox::valueGiven, this, &LinkMode::moveTo);
    connect(&box, &DriveBox::motorWanted, this, [this](bool isWanted) {
        const auto *motor = m_work.links().motorOn(m_mate);
        if (isWanted)
            change(u"add_drive"_s, {{"mate"_L1, m_mate}});
        else if (motor)
            change(u"delete_drives"_s, {{"drives"_L1, QJsonArray{motor->id}}});
    });
    connect(&box, &DriveBox::speedGiven, this, [this](double speed) { setSpeed({{"speed"_L1, speed}}); });
    connect(&box, &DriveBox::speedFollows, this, [this] { setSpeed({{"follow"_L1, true}}); });
    connect(&box, &DriveBox::runWanted, this, [this](bool runs) {
        const auto *mate = m_work.mates().mate(m_mate);
        const auto *motor = m_work.links().motorOn(m_mate);
        if (runs && mate && motor)
            m_motion->run(m_mate, LinkList::drivenWay(*mate)->value, motor->speed * (motor->turns ? PER_RPM : 1));
        else
            m_motion->keep();
        m_panel->drive().showRunning(m_motion->isRunning());
    });
    connect(m_motion, &JointDrive::moved, this, [this](double value, const QString &why) {
        m_why = why;
        m_panel->drive().showValue(value, why);
    });
    connect(m_motion, &JointDrive::runningChanged, this, [this] {
        m_panel->drive().showRunning(m_motion->isRunning());
        announce();
    });
    connect(&work, &AssemblyWork::listChanged, this, &LinkMode::follow);
    connect(&host.project, &Project::noticed, this, [this](const QStringList &notices) {
        if (const auto *mate = isInUse() ? m_work.mates().mate(m_mate) : nullptr)
            m_panel->drive().showValue(LinkList::drivenWay(*mate)->value, notices.join(u' ')); // where it stopped, and why
    });
    connect(&work, &AssemblyWork::choiceChanged, this, [this] {
        if (isInUse() && m_panel->property("place").toString() != m_work.open())
            close(); // the joints of another sub-assembly
    });
    host.onNarrowChanged([this] { m_opened = isInUse() && m_openProperties(true); });
    join(host.modes);
}

LinkMode::~LinkMode() = default;

/** The joints of the open sub-assembly by the names of their parts; those that a motor can drive, or all. */
QList<LinkPanel::Joint> LinkMode::joints(bool isDriven) const {
    QList<LinkPanel::Joint> found;
    const auto parent = m_work.list().groupAt(m_work.open());
    for (const auto &mate : m_work.mates().mates)
        if (mate.parent == parent && (!isDriven || LinkList::drivenWay(mate)))
            found << LinkPanel::Joint{.id = mate.id, .name = m_work.pairOf(mate), .type = mate.type};
    return found;
}

void LinkMode::begin(Shows shows) {
    close();
    m_shows = shows;
    m_panel->setProperty("place", m_work.open());
}

void LinkMode::open(const QString &kind) {
    if (!m_work.isShown())
        return;
    const auto *leading = m_work.leading();
    const QString chosen = leading ? leading->id : QString();
    begin(Shows::newLink);
    auto all = joints(false);
    std::ranges::stable_partition(all, [&](const auto &joint) { return joint.id == chosen; }); // that of the chosen part first
    QString driver, driven;
    for (const auto &joint : std::as_const(all))
        if (driver.isEmpty() && LinkList::canDrive(kind, joint.type))
            driver = joint.id;
    // One that no link drives yet; a slide for a belt, if there is one, as that is what most belts move.
    for (const bool isSlide : {true, false})
        for (const auto &joint : std::as_const(all))
            if (driven.isEmpty() && joint.id != driver && (joint.type == "slider"_L1) == isSlide && LinkList::canBeDriven(kind, joint.type) &&
                std::ranges::none_of(m_work.links().links, [&](const auto &link) { return link.driven == joint.id; }))
                driven = joint.id;
    m_new = {{"kind"_L1, kind}, {"drivers"_L1, driver.isEmpty() ? QJsonArray() : QJsonArray{driver}}, {"driven"_L1, driven}};
    m_tried = {};
    m_tried.kind = kind;
    m_tried.drivers = driver.isEmpty() ? QStringList() : QStringList{driver};
    m_tried.driven = driven;
    show();
}

void LinkMode::edit(const QString &link) {
    const auto *found = m_work.isShown() ? m_work.links().link(link) : nullptr;
    if (!found)
        return;
    const auto id = found->id; // also of a list that is read anew
    m_work.openParent(QString(found->parent));
    begin(Shows::link);
    m_link = id;
    show();
}

void LinkMode::drive(const QString &mate) {
    if (!m_work.isShown())
        return;
    const auto *leading = m_work.leading();
    auto wanted = mate;
    if (wanted.isEmpty() && leading && LinkList::drivenWay(*leading))
        wanted = leading->id;
    const auto all = joints(true);
    if (wanted.isEmpty())
        wanted = all.isEmpty() ? QString() : all.first().id;
    if (std::ranges::none_of(all, [&](const auto &joint) { return joint.id == wanted; }))
        return;
    begin(Shows::motor);
    m_mate = wanted;
    show();
}

/** Opens the panel with what is set. */
void LinkMode::show() {
    follow();
    m_panel->nameParts(true);
    m_panel->show();
    m_opened = m_openProperties(true);
    m_panel->enter();
    announce();
    emit openChanged();
}

void LinkMode::close() {
    if (!isInUse())
        return;
    m_shows = Shows::nothing;
    m_motion->cancel();
    m_link.clear();
    m_mate.clear();
    m_new = {};
    m_why.clear();
    m_panel->hide();
    m_panel->nameParts(false);
    if (std::exchange(m_opened, false))
        m_openProperties(false);
    announce();
    emit openChanged();
}

/** Shows what the project has now. */
void LinkMode::follow() {
    if (!isInUse())
        return;
    if (m_motion->isActive())
        m_motion->cancel(); // the project changed under it
    m_panel->refuse({});
    if (m_shows == Shows::link) {
        const auto *link = m_work.links().link(m_link);
        if (!link)
            return close();
        m_panel->load(*link, joints(false), false);
        m_mate.clear();
        for (const auto &driver : link->drivers)
            if (m_mate.isEmpty() && m_work.mates().mate(driver))
                m_mate = driver;
    } else if (m_shows == Shows::motor) {
        if (!m_work.mates().mate(m_mate))
            return close();
        m_panel->loadMotor(m_mate, joints(true));
    } else {
        tryIt();
    }
    showDrive();
}

/** Works out the new link as it would be. */
void LinkMode::tryIt() {
    QString why;
    if (m_tried.drivers.isEmpty() || m_tried.driven.isEmpty()) {
        why = m_tried.drivers.isEmpty() ? tr("First make a joint that turns, with Joint and the type Revolute.") : tr("Choose the joint that is to be driven. It needs a joint of its own.");
    } else {
        const QJsonObject wanted{{"type"_L1, "add_link"_L1}, {"args"_L1, m_new}};
        const auto answer = QJsonDocument::fromJson(m_project.query(u"link_preview"_s, QJsonDocument(wanted).toJson(QJsonDocument::Compact), &why).value_or(QByteArray())).object();
        if (answer["holds"_L1].toBool()) {
            m_tried = LinkList::read(answer["link"_L1].toObject());
        } else {
            m_tried.ratio.clear();
            m_tried.firmware.clear();
            if (why.isEmpty())
                why = answer["reason"_L1].toString();
        }
    }
    m_panel->load(m_tried, joints(false), true);
    m_panel->refuse(why);
    m_panel->setAcceptable(why.isEmpty());
}

void LinkMode::showDrive() {
    const auto *mate = m_shows == Shows::newLink ? nullptr : m_work.mates().mate(m_mate);
    const auto *way = mate ? LinkList::drivenWay(*mate) : nullptr;
    m_panel->showDrive(way);
    if (!way)
        return;
    m_panel->drive().load(*way, m_work.links().motorOn(m_mate));
    m_panel->drive().showValue(way->value, std::exchange(m_why, {})); // of the movement that just ended
}

/** What somebody changed in the panel. */
void LinkMode::take(const QJsonObject &changes) {
    if (m_shows == Shows::link) {
        auto args = changes;
        args.insert("link"_L1, m_link);
        return change(u"edit_link"_s, args);
    }
    if (m_shows != Shows::newLink)
        return;
    auto sizes = m_new["sizes"_L1].toObject();
    for (auto change = changes.begin(); change != changes.end(); ++change) {
        if (change.key() == "sizes"_L1) {
            const auto given = change->toObject();
            for (auto size = given.begin(); size != given.end(); ++size)
                sizes.insert(size.key(), size.value());
        } else if (change.key() == "follow"_L1) {
            for (const auto &name : change->toArray())
                sizes.remove(name.toString());
        } else {
            m_new.insert(change.key(), change.value());
        }
    }
    if (sizes.isEmpty())
        m_new.remove("sizes"_L1);
    else
        m_new.insert("sizes"_L1, sizes);
    if (changes.contains("drivers"_L1)) {
        m_tried.drivers.clear();
        for (const auto &driver : changes["drivers"_L1].toArray())
            m_tried.drivers << driver.toString();
    }
    if (changes.contains("driven"_L1))
        m_tried.driven = changes["driven"_L1].toString();
    if (changes.contains("reverse"_L1))
        m_tried.isReverse = changes["reverse"_L1].toBool();
    tryIt();
}

bool LinkMode::accept() {
    if (m_shows != Shows::newLink || !m_panel->isAcceptable())
        return false;
    const auto before = m_work.links().links;
    // While it is added the panel must not try it again, as it would contradict itself.
    m_shows = Shows::nothing;
    const bool isMade = m_work.run(u"add_link"_s, m_new);
    m_shows = Shows::newLink;
    if (!isMade) {
        m_panel->refuse(m_project.problem());
        return false;
    }
    for (const auto &link : m_work.links().links)
        if (std::ranges::none_of(before, [&](const auto &one) { return one.id == link.id; }))
            m_link = link.id;
    m_shows = Shows::link;
    m_new = {};
    follow();
    announce();
    return true;
}

/** Runs a command of the panel; when the core refuses, the panel shows what is there again, and why. */
void LinkMode::change(const QString &type, const QJsonObject &args, const QString &group) {
    if (m_work.run(type, args, group))
        return;
    const auto why = m_project.problem();
    follow();
    m_panel->refuse(why);
}

void LinkMode::setSpeed(const QJsonObject &args) {
    const auto *motor = m_work.links().motorOn(m_mate);
    if (!motor)
        return;
    auto all = args;
    all.insert("drive"_L1, motor->id);
    change(u"edit_drive"_s, all);
}

void LinkMode::moveTo(double value, const QString &group) {
    change(u"drive_joint"_s, {{"mate"_L1, m_mate}, {"value"_L1, value}}, group);
}

void LinkMode::escape() {
    if (m_motion->isRunning())
        m_motion->keep();
    else
        close();
}

std::optional<QString> LinkMode::hint() const {
    if (m_shows == Shows::nothing)
        return {};
    if (m_motion->isRunning())
        return tr("The motor runs · Esc or Stop ends it where it stands");
    if (m_shows == Shows::newLink)
        return tr("Choose the joint that drives and the one that follows it · OK links them");
    return tr("Drag the Turn handle round to move the parts, or type a value · Esc closes the panel");
}

std::optional<QString> LinkMode::name() const {
    switch (m_shows) {
    case Shows::nothing:
        return {};
    case Shows::motor:
        return tr("Motor");
    case Shows::newLink:
        return LinkList::nameOf(m_tried.kind);
    case Shows::link:
        break;
    }
    const auto *link = m_work.links().link(m_link);
    return link ? link->name : QString();
}

std::optional<QString> LinkMode::properties() const { return isInUse() ? std::optional(QString()) : std::nullopt; }
