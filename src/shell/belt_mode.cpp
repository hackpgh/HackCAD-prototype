#include "belt_mode.h"

#include "assembly_scene.h"
#include "assembly_work.h"
#include "library_rail.h"
#include "picked_place.h"
#include "project.h"
#include "theme.h"
#include "viewport.h"

#include <QAccessible>
#include <QBoxLayout>
#include <QJsonArray>
#include <QMouseEvent>

#include <algorithm>
#include <optional>
#include <string>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

/** The part of the library that holds the ends of an open belt. */
constexpr auto CLAMP = "gt2-belt-clamp"_L1, LOOP = "gt2-belt-loop"_L1;
constexpr float RED = 0.5F; ///< How much of what is behind the red shows.

/** The lengths of the closed loops in the library, in mm; the names of its sizes say them. */
QJsonArray stockOf(const LibraryParts *parts) {
    QJsonArray all;
    const auto *loop = parts ? parts->part(LOOP) : nullptr;
    for (const auto &size : loop ? loop->sizes : QStringList())
        if (const double length = size.section(u' ', 0, 0).toDouble(); length > 0)
            all.append(length);
    return all;
}

} // namespace

BeltMode::BeltMode(const ModeHost &host, AssemblyWork &work, QObject *parent)
    : AssemblyTool(host, work, new BeltPanel(host.project, host.properties.parentWidget()), parent), m_panel(&static_cast<BeltPanel &>(shownPanel())),
      m_library(host.library), m_trial(host.project, u"belt_plan"_s, [this](const QJsonObject &plan) { show(plan); }) {
    connect(&m_library, &LibraryRail::read, this, [this] {
        if (isInUse())
            tryIt(); // now with its clamp
    });
}

BeltMode::~BeltMode() = default;

void BeltMode::open() {
    if (!m_work.isShown())
        return;
    close();
    m_panel->begin();
    begin();
}

void BeltMode::edit(const QString &link) {
    const auto *found = m_work.isShown() ? m_work.links().link(link) : nullptr;
    if (!found || !found->belt)
        return;
    const auto its = *found; // also of a list that is read anew
    m_work.openParent(its.parent);
    close();
    m_link = its.id;
    const auto nameOf = [&](const QString &instance) {
        const auto *one = m_work.list().instance(AssemblyList::join(m_work.open(), instance));
        return one ? one->name : QString();
    };
    QStringList others;
    for (const auto &wheel : its.belt->wheels.mid(1))
        others << nameOf(wheel);
    auto pulled = its.belt->clamp; // the clamp of the library, or the part itself
    for (const auto *mate : m_work.mates().of(pulled))
        if (mate->type == "fastened"_L1 && mate->moving.instance == pulled)
            pulled = mate->still.instance;
    m_panel->change(*its.belt, {nameOf(its.belt->wheels.value(0)), m_panel->locale().createSeparatedList(others), nameOf(pulled)});
    begin();
}

void BeltMode::forget() {
    m_trial.cancel();
    m_link.clear();
    m_hovered.reset();
    m_plan = {};
}

QString BeltMode::type() const { return m_link.isEmpty() ? u"add_belt_drive"_s : u"edit_belt_drive"_s; }

QJsonObject BeltMode::arguments() const {
    auto args = m_panel->arguments();
    if (args.value("closed"_L1).toBool() && !args.contains("loop"_L1))
        if (const auto stock = stockOf(m_library.parts().get()); !stock.isEmpty())
            args.insert("stock"_L1, stock); // C3
    if (!m_link.isEmpty()) {
        args.insert("link"_L1, m_link);
        return args;
    }
    if (const auto parts = m_library.parts(); parts && args.contains("clamp"_L1) && parts->part(CLAMP))
        args.insert("clamp_part"_L1, QJsonObject{{"file"_L1, parts->file(CLAMP)}});
    return inOpen(args);
}

void BeltMode::tryIt() {
    if (!canAsk() || !m_panel->isPlaced()) {
        m_trial.cancel();
        m_plan = {};
        m_panel->show({});
        return;
    }
    if (!m_trial.read({{"type"_L1, type()}, {"args"_L1, arguments()}})) {
        m_panel->refuse(m_project.problem());
        m_panel->setAcceptable(false);
    }
}

void BeltMode::show(const QJsonObject &plan) {
    if (!isInUse())
        return;
    const auto before = m_panel->sentence();
    m_plan = plan;
    if (!m_library.parts()) {
        auto remarks = plan["remarks"_L1].toArray();
        remarks.append(tr("The library is still being read: its belt clamp and its closed loops are not there yet."));
        m_plan.insert("remarks"_L1, remarks);
    }
    m_panel->show(m_plan);
    if (const auto words = m_panel->sentence(); words != before && !words.isEmpty()) {
        QAccessibleAnnouncementEvent event(m_panel, words); // A1
        QAccessible::updateAccessibility(&event);
    }
    m_view.update();
    announce();
}

void BeltMode::follow() {
    if (!m_link.isEmpty()) {
        const auto *link = m_work.links().link(m_link);
        if (!link || !link->belt)
            return close();
    } else {
        for (const auto pick : {BeltPanel::Pulley, BeltPanel::Idler, BeltPanel::Clamp})
            if (const auto &id = m_panel->picked(pick).id; !id.isEmpty() && !m_work.list().instance(AssemblyList::join(m_work.open(), id)))
                return close();
    }
    tryIt();
}

bool BeltMode::accept() {
    if (!isInUse() || !m_panel->isPlaced())
        return false;
    const auto before = m_work.links().links;
    if (!run(type(), arguments()))
        return false;
    auto link = m_link;
    if (link.isEmpty())
        for (const auto &one : m_work.links().links)
            if (std::ranges::none_of(before, [&](const auto &old) { return old.id == one.id; }))
                link = one.id;
    close();
    emit made(link);
    return true;
}

void BeltMode::draw(render::View &view, const ViewColours &colours) {
    view.hovered = m_hovered;
    const auto axes = frame();
    render::Lines way(1);
    for (const auto &one : m_plan["path"_L1].toArray()) {
        const auto at = one.toArray();
        way[0].push_back(axes.point({at.at(0).toDouble(), at.at(1).toDouble(), at.at(2).toDouble()}));
    }
    if (way[0].size() > 1)
        drawOver(view, way, colours.accent);
    const auto red = wrongColour(m_panel->palette());
    for (const auto &one : m_plan["blocked"_L1].toArray()) { // S3
        const auto path = one["path"_L1].toString();
        for (const auto &[id, placed] : m_work.scene().bodies())
            if (const auto its = assembly_scene::pathOf(id); its == path || its.startsWith(path + u'/'))
                view.layers.push_back({.body = render::in_place(placed), .fill = {red.redF(), red.greenF(), red.blueF(), RED}, .line = {}, .width = 1, .over = false});
    }
}

void BeltMode::hover(const std::optional<QPointF> &at) {
    m_hovered.reset();
    if (at && isShown() && m_link.isEmpty())
        m_hovered = PickedPlace::under(m_view, m_work, *at);
}

bool BeltMode::click(const QPointF &at) {
    if (!isShown())
        return false;
    const auto under = m_link.isEmpty() ? PickedPlace::under(m_view, m_work, at) : std::nullopt;
    if (!under)
        return true;
    const auto path = AssemblyList::unitIn(assembly_scene::pathOf(under->body), m_work.open());
    if (const auto *one = m_work.list().instance(path)) {
        m_panel->take({.id = one->id, .name = one->name});
        announce();
    }
    return true;
}

bool BeltMode::press(const QMouseEvent &event, bool twice) {
    return isShown() && event.button() == Qt::LeftButton && twice; // a double-click opens no sub-assembly while parts are picked
}

std::optional<QString> BeltMode::hint() const {
    if (!isInUse())
        return {};
    return tr("%1 · Esc closes the panel", "what to do next").arg(m_panel->hint());
}

std::optional<QString> BeltMode::name() const { return isInUse() ? std::optional(tr("Belt drive")) : std::nullopt; }
