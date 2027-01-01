#include "mate_offers.h"

#include "assembly_work.h"
#include "mate_keeping.h"
#include "project.h"
#include "region_pick.h"
#include "render_image.h"
#include "renderer.h"
#include "sketch_command.h"
#include "viewport.h"

#include <QHash>
#include <QKeyEvent>

#include <cmath>
#include <numbers>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

/** So near to the pointer a part is looked for, and a hole on it, in pixels (R-ASM-006 C1). */
constexpr double REACH = 20;
/** The directions that are tried around the pointer when nothing is under it. */
constexpr int AROUND = 8;

/** The face under the pointer, else the nearest one within reach. */
std::optional<render::Hit> hitNear(const Viewport &view, const QPointF &at) {
    if (auto hit = faceAt(view, at))
        return hit;
    for (const double away : {REACH / 2, REACH})
        for (int i = 0; i < AROUND; ++i) {
            const double angle = 2 * std::numbers::pi * i / AROUND;
            if (auto hit = faceAt(view, at + QPointF(std::cos(angle), std::sin(angle)) * away))
                return hit;
        }
    return {};
}

} // namespace

MateOffers::MateOffers(const ModeHost &host, AssemblyWork &work, MateKeeping &keeping, QObject *parent)
    : QObject(parent), m_project(host.project), m_work(work), m_keeping(keeping), m_view(host.viewport),
      m_reader(host.project, u"mate_offers"_s, [this](const QJsonObject &answer) { take(answer); }) {
    connect(&work, &AssemblyWork::listChanged, this, &MateOffers::follow);
    connect(&work, &AssemblyWork::choiceChanged, this, [this] {
        if (!m_isWorking)
            leave();
    });
    connect(&host.project, &Project::rebuilt, this, [this] {
        if (m_isLooking && !m_reader.isRunning())
            look();
    });
    m_view.addLayer(*this, Rank::Mates);
    join(host.modes);
}

MateOffers::~MateOffers() = default;

bool MateOffers::drop(const QJsonObject &libraryPart, const print_meshes::Placement &place, const QPointF &at) {
    leave();
    m_work.setExact(true); // the faces of a simplified part are others
    const auto hit = hitNear(m_view, at); // before the part itself stands there
    m_isWorking = true;
    m_keeping.setPaused(true);
    m_group = newId();
    const bool done = m_work.insert({{"library"_L1, libraryPart}}, render::Placement::of(place), m_group);
    m_isWorking = false;
    if (!done) {
        end();
        return false;
    }
    m_instance = AssemblyList::lastOf(m_work.chosen().value(0));
    const auto body = hit ? QString::fromStdString(hit->item.body) : QString();
    const auto colon = body.indexOf(u':');
    auto host = body.left(colon);
    const auto &open = m_work.open();
    if (colon < 0 || (!open.isEmpty() && !host.startsWith(open + u'/'))) {
        end(); // nothing of this sub-assembly is there
        return true;
    }
    if (!open.isEmpty())
        host.remove(0, open.size() + 1);
    const render::Size size{double(m_view.width()), double(m_view.height())};
    const auto point = m_work.list().placementOf(open).back(hit->point);
    m_asked = {{"instance"_L1, m_instance}, {"place"_L1, host}, {"body"_L1, body.mid(colon + 1)}, {"face"_L1, double(hit->item.number)},
               {"at"_L1, QJsonArray{point.x, point.y, point.z}}, {"reach"_L1, REACH * m_view.camera().pixel(hit->point, size)}};
    m_isLooking = true;
    look();
    announce();
    return true;
}

/** Not while the new part is built or its rebuild waits; rebuilt() comes after that. */
void MateOffers::look() {
    if (!m_project.rebuild().isRunning && !m_project.rebuildWaits())
        m_reader.read(m_asked);
}

void MateOffers::take(const QJsonObject &answer) {
    if (!m_isLooking)
        return;
    m_isLooking = false;
    m_offers = answer["offers"_L1].toArray();
    if (m_offers.isEmpty())
        return end(); // it may still be fixed where it touches
    m_current = 0;
    show();
}

void MateOffers::show() {
    const auto at = render::Placement::of(print_meshes::placementOf(m_offers[m_current]["accept"_L1]["at"_L1]).value_or(print_meshes::Placement{1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}));
    m_work.showElsewhere({{m_instance, at}});
    m_view.update();
    announce();
}

/** The project changed: by undo the part may be gone, and after other work the offers fit no longer. */
void MateOffers::follow() {
    if (!m_isWorking && wantsEscape())
        end();
}

void MateOffers::next() {
    if (m_offers.isEmpty())
        return;
    m_current = (m_current + 1) % count();
    show();
}

bool MateOffers::accept() {
    if (m_offers.isEmpty())
        return false;
    m_isWorking = true;
    const bool done = m_work.run(u"accept_offer"_s, m_offers[m_current]["accept"_L1].toObject());
    m_isWorking = false;
    if (done)
        end();
    return done;
}

void MateOffers::leave() {
    if (!wantsEscape())
        return;
    const auto instance = m_instance;
    const auto group = m_group;
    m_isWorking = true;
    if (!m_project.redoStep()) // of the step that dropped it, so that one undo takes both back
        m_work.run(u"set_instance"_s, {{"instance"_L1, instance}, {"loose"_L1, true}}, group);
    m_isWorking = false;
    end();
}

void MateOffers::end() {
    m_reader.cancel();
    m_isLooking = false;
    if (!m_offers.isEmpty())
        m_work.showElsewhere({});
    m_offers = {};
    m_current = 0;
    m_label.reset();
    m_labelText.clear();
    const auto instance = std::exchange(m_instance, {});
    m_group.clear();
    m_work.setExact(false);
    m_keeping.setPaused(false);
    m_view.update();
    announce();
    if (!instance.isEmpty())
        emit ended(instance);
}

QString MateOffers::words() const { return m_offers[m_current]["words"_L1].toString(); }

std::optional<QString> MateOffers::hint() const {
    if (m_isLooking)
        return tr("Looking for what fits here…");
    if (m_offers.isEmpty())
        return {};
    const auto keys = count() == 1 ? tr("Enter to accept") : tr("Enter to accept · Tab for next (%1 of %2)").arg(m_current + 1).arg(count());
    return tr("%1 · %2 · Esc leaves it where it was dropped", "how a part fits, then the keys").arg(words(), keys);
}

void MateOffers::draw(render::View &view, const ViewColours & /*colours*/) {
    if (m_offers.isEmpty())
        return;
    const double ratio = m_view.devicePixelRatio();
    const auto text = count() == 1 ? words() : tr("%1 (%2 of %3)", "how a part fits, and which one of the ways it is").arg(words()).arg(m_current + 1).arg(count());
    if (!m_label || m_labelText != text || m_labelRatio != ratio) {
        m_labelText = text;
        m_labelRatio = ratio;
        m_label = renderImage(valuePicture(text, false, ratio));
    }
    const auto place = m_work.open().isEmpty() ? m_instance : AssemblyList::join(m_work.open(), m_instance);
    const auto at = m_work.list().placementOf(AssemblyList::parentOf(place))
                        .point(render::Placement::of(print_meshes::placementOf(m_offers[m_current]["accept"_L1]["at"_L1]).value_or(print_meshes::Placement{})).shift);
    const auto seen = m_view.camera().project(at, {double(m_view.width()), double(m_view.height())}).at;
    view.labels.push_back({{seen.x * ratio - m_label->width / 2.0, seen.y * ratio + 24 * ratio}, m_label});
}

bool MateOffers::key(QKeyEvent &event) {
    const bool isEnter = event.key() == Qt::Key_Return || event.key() == Qt::Key_Enter;
    if (m_offers.isEmpty() || (!isEnter && event.key() != Qt::Key_Tab) || event.modifiers() & ~Qt::KeypadModifier)
        return false;
    if (event.type() == QEvent::ShortcutOverride) {
        event.accept();
    } else if (event.type() == QEvent::KeyPress) {
        if (!isEnter)
            next();
        else if (!event.isAutoRepeat())
            accept();
    } else {
        return false;
    }
    return true;
}
