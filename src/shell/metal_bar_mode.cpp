#include "metal_bar_mode.h"

#include "library_rail.h"
#include "metal_shelf.h"
#include "metal_bar_panel.h"
#include "preview_ghost.h"
#include "project.h"
#include "render_image.h"
#include "sketch_command.h"
#include "stock_cuts.h"
#include "stock_library.h"
#include "tool_register.h"
#include "value_field.h"
#include "viewport.h"

#include <QBoxLayout>
#include <QJsonObject>

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

/** The corners of the box around a shape. */
render::Bounds boxAround(const render::Body &body) {
    render::Bounds box{.low = {1e300, 1e300, 1e300}, .high = {-1e300, -1e300, -1e300}};
    for (const auto &vertex : body.vertices) {
        const render::Vec3 at{vertex.position[0], vertex.position[1], vertex.position[2]};
        box.low = {std::min(box.low.x, at.x), std::min(box.low.y, at.y), std::min(box.low.z, at.z)};
        box.high = {std::max(box.high.x, at.x), std::max(box.high.y, at.y), std::max(box.high.z, at.z)};
    }
    return box;
}

} // namespace

MetalBarMode::MetalBarMode(const ModeHost &host)
    : ModelOperationMode(host), m_panel(new MetalBarPanel(host.project, host.properties.parentWidget())), m_library(host.library) {
    setUp(u"metal_bar"_s, *m_panel, host);
    opens(u"stock_bar"_s, u"metal_bar"_s);
    connect(m_panel, &MetalBarPanel::accepted, this, [this] { commit(); });
    connect(m_panel, &MetalBarPanel::cancelled, this, [this] { m_tools.endActive(); });
    connect(m_panel, &MetalBarPanel::edited, this, [this] {
        refuse(m_panel->missing()); // at once, and gone again with the next number (SCR-MACH-01.S2)
        preview(); // which may answer at once, with a reason of its own
        announce();
        m_viewport.update();
    });
    connect(&ghost(), &PreviewGhost::changed, this, [this] {
        if (!isOn() || !ghost().isCurrent())
            return;
        const auto missing = m_panel->missing();
        refuse(!missing.isEmpty() ? missing : ghost().isFailed() ? ghost().reason() : QString());
        bringIntoView();
        m_viewport.update();
    });
    connect(&m_library.metalShelf(), &MetalShelf::shownWanted, this, [this](const QString &id) { // the new part follows the choice
        if (!isOn() || !edited().isEmpty() || !take(id))
            return;
        preview();
        announce();
        m_viewport.update();
    });
    join(host.modes);
}

MetalBarMode::~MetalBarMode() = default;

void MetalBarMode::startWith(const QString &stock) {
    m_tools.endActive();
    m_wanted = stock;
    m_tools.start(u"metal_bar"_s);
}

/** Takes a stock of the library, in the alloy that its ID names, or one that the project uses; false for wood and for none. */
bool MetalBarMode::take(const QString &id) {
    const auto stocks = readStocks(m_project);
    if (const auto *used = stocks.find(id); used && used->isMetal()) {
        m_stock = *used;
    } else if (const auto *known = m_library.stocks().find(id); known && known->isMetal()) {
        m_stock = *known;
        m_stock->id = id;
        m_stock->stock = known->wanted(id);
        for (const auto &alloy : known->alloys)
            if (alloy.id == id) {
                m_stock->name = alloy.name;
                m_stock->material = alloy.material;
            }
    } else {
        return false;
    }
    m_panel->showStock(stock());
    return true;
}

void MetalBarMode::begin() {
    m_stock.reset();
    m_at = {};
    m_panel->reset();
    m_panel->nameParts(true);
    m_panel->show();
    const auto stocks = readStocks(m_project);
    for (const auto &id : {std::exchange(m_wanted, {}), stocks.next, stocks.project})
        if (!id.isEmpty() && take(id))
            break;
    if (!m_stock)
        m_library.openShelf(u"metal_stock"_s);
    show();
    if (m_stock)
        m_panel->enter(); // from the shelf as well, whose list has the keys: the length is ready to type (SCR-MACH-01.I1)
}

bool MetalBarMode::load(const QJsonObject &step) {
    const auto settings = step["settings"_L1].toObject();
    const auto part = step["part"_L1].toString();
    const auto stocks = readStocks(m_project);
    const auto found = std::ranges::find_if(stocks.all, [&](const auto &one) { return one.parts.contains(part); });
    if (found == stocks.all.end() || !take(found->id))
        return false;
    m_at = settings["at"_L1];
    m_panel->load(settings, step["formulas"_L1].toObject());
    show();
    return true;
}

void MetalBarMode::forget() {
    m_panel->nameParts(false);
    m_stock.reset();
}

void MetalBarMode::show() {
    if (isOn())
        present(m_stock.has_value(), [this] { m_panel->enter(); });
}

std::optional<QString> MetalBarMode::hint() const {
    if (!isOn())
        return {};
    return m_stock ? tr("Type the length, then press Enter") : tr("Double-click a size in the library to begin");
}

bool MetalBarMode::hintIsNeeded() const { return isOn() && !m_stock; }

bool MetalBarMode::click(const QPointF &) { return isOn(); }

bool MetalBarMode::readFields() { return !m_panel->missing().isEmpty() || m_panel->read(); }

std::optional<ModelOperationMode::Command> MetalBarMode::command(QString *why) const {
    if (lacks(m_stock ? m_panel->missing() : tr("Pick a metal stock first"), why))
        return {};
    auto args = m_panel->sizes();
    if (edited().isEmpty())
        args.insert(u"stock"_s, m_stock->stock);
    else if (!m_at.isUndefined() && !m_at.isNull())
        args.insert(u"at"_s, m_at);
    return Command{.type = u"add_stock_bar"_s, .args = args};
}

void MetalBarMode::refuse(const QString &reason) {
    const auto said = MetalBarPanel::inWords(reason);
    m_panel->refuse(said);
    m_panel->showUnfit(said);
}

QString MetalBarMode::saying(const QString &name) const { return tr("%1 added: %2").arg(name, m_stock ? m_stock->name : QString()); }

/** In an empty model there is nothing else to look at: the camera shows all of the first part when some of it would be out of view. */
void MetalBarMode::bringIntoView() {
    const auto &body = ghost().body();
    if (!body || body->vertices.empty() || !m_project.features().isEmpty())
        return;
    const auto corners = cornersOf(boxAround(*body));
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    auto camera = m_viewport.camera();
    const bool isSeen = std::ranges::all_of(corners, [&](const auto &corner) {
        const auto seen = camera.project(corner, size);
        return (!camera.perspective || seen.depth > 0) && seen.at.x >= 0 && seen.at.y >= 0 && seen.at.x <= size.width && seen.at.y <= size.height;
    });
    if (isSeen)
        return;
    camera.fit(corners, size);
    m_viewport.setCamera(camera);
}

/** The ghost with its length, width and thickness, as the sketch of SCR-MACH-01 has them. */
void MetalBarMode::draw(render::View &view, const ViewColours &colours) {
    if (!isOn())
        return;
    drawGhost(view, colours);
    const auto &body = ghost().body();
    if (!m_stock || !body || body->vertices.empty() || ghost().isFailed())
        return;
    const auto [low, high] = boxAround(*body);
    const double ratio = m_viewport.devicePixelRatio();
    const bool isRound = m_stock->form.startsWith("round"_L1);
    // The sizes of the stock are exact; those of the mesh of a round one are not.
    const auto across = lengthWords(m_project, m_stock->hasWidth() ? m_stock->actual.width : high.y - low.y);
    const std::array words{lengthWords(m_project, high.x - low.x), isRound ? u"\u2300 "_s + across : across,
                           m_stock->form == "bar"_L1 || m_stock->form == "plate"_L1 ? lengthWords(m_project, m_stock->actual.thickness) : QString()};
    if (const auto said = words[0] + u'/' + words[1] + u'/' + words[2] + u'/' + QString::number(ratio); said != m_labels) {
        m_labels = said;
        for (std::size_t i = 0; i < words.size(); ++i)
            m_pictures[i] = words[i].isEmpty() ? nullptr : renderImage(valuePicture(words[i], false, ratio));
    }
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())}, pixels{size.width * ratio, size.height * ratio};
    const std::array<render::Vec3, 3> places{render::Vec3{(low.x + high.x) / 2, low.y, low.z}, {high.x, (low.y + high.y) / 2, high.z}, {high.x, high.y, (low.z + high.z) / 2}};
    const auto middle = view.camera.project((low + high) * 0.5, size);
    for (std::size_t i = 0; i < places.size(); ++i) {
        const auto seen = view.camera.project(places[i], size);
        if (!m_pictures[i] || (view.camera.perspective && (seen.depth <= 0 || middle.depth <= 0)))
            continue;
        addLabelBeside(view, m_pictures[i], seen.at * ratio, middle.at * ratio, 0.8, pixels);
    }
}
