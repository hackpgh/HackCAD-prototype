#include "stock_mode.h"

#include "drawing.h"
#include "ghosts.h"
#include "library_rail.h"
#include "metal_shelf.h"
#include "model_tree.h"
#include "print_meshes.h"
#include "project.h"
#include "project_types.h"
#include "render_image.h"
#include "selection.h"
#include "sketch_command.h"
#include "stock_cards.h"
#include "stock_library.h"
#include "stock_list.h"
#include "stock_panel.h"
#include "stock_picture.h"
#include "theme.h"
#include "tool_register.h"
#include "view_corner.h"
#include "viewport.h"
#include "workspace_tabs.h"

#include <QBoxLayout>
#include <QDropEvent>
#include <QJsonArray>
#include <QMimeData>
#include <QToolTip>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <utility>
#include <vector>

namespace {

using namespace Qt::StringLiterals;

render::Colour colour(const QColor &c, float alpha) { return {c.redF(), c.greenF(), c.blueF(), alpha}; }

/** The corners of a box at the origin: bit 0 of their number is x, bit 1 y and bit 2 z. */
constexpr double INSET = 0.3; ///< Of the board that is drawn, in mm.

std::array<render::Vec3, 8> cornersOfBoard(const render::Vec3 &size) {
    std::array<render::Vec3, 8> points;
    for (int i = 0; i < 8; ++i)
        points[i] = {i & 1 ? size.x : 0, i & 2 ? size.y : 0, i & 4 ? size.z : 0};
    return points;
}

} // namespace

StockMode::StockMode(const ModeHost &host)
    : m_project(host.project), m_selection(host.selection), m_tools(host.tools), m_viewport(host.viewport), m_tree(host.tree),
      m_library(host.library), m_workspaces(host.workspaces), m_types(host.types), m_openProperties(host.openProperties),
      m_panel(new StockPanel(host.project, host.library.stocks(), host.properties.parentWidget())),
      m_list(new StockList(host.viewport, host.viewport.drawsIntoWindow())) {
    setParent(&host.owner);
    host.properties.insertWidget(host.properties.count() - 1, m_panel, 1); // above the free space
    m_list->keepClearOf(m_viewport.corner());
    m_viewport.setAcceptDrops(true);
    m_viewport.installEventFilter(this);
    m_viewport.addLayer(*this, Rank::LaidStock);
    m_viewport.keep(*this);

    auto &cards = m_library.stockCards();
    connect(&cards, &StockCards::shownWanted, this, [this](const QString &id) { showStock(id, false); });
    connect(&cards, &StockCards::useWanted, this, &StockMode::use);
    connect(&cards, &StockCards::projectWanted, this, &StockMode::setProjectStock);
    connect(&cards, &StockCards::placeWanted, this, [this](const QString &id) { apply(id, true); });
    connect(&cards, &StockCards::sightChanged, this, [this] { announce(); });
    auto &metals = m_library.metalShelf();
    connect(&metals, &MetalShelf::shownWanted, this, [this](const QString &id) { showStock(id, false); });
    connect(&metals, &MetalShelf::useWanted, this, &StockMode::use);
    connect(&metals, &MetalShelf::barWanted, this, &StockMode::barWanted);
    connect(&metals, &MetalShelf::ownWanted, this, [this](const QString &id, const QString &name) {
        showStock(id);
        if (m_panel)
            m_panel->startNew(name);
    });
    connect(&metals, &MetalShelf::sightChanged, this, [this] { announce(); });
    connect(m_panel, &StockPanel::useWanted, this, &StockMode::use);
    connect(m_panel, &StockPanel::projectWanted, this, &StockMode::setProjectStock);
    connect(m_panel, &StockPanel::gone, this, [this] {
        announce();
        emit shownChanged();
    });
    connect(m_list, &StockList::shownWanted, this, [this](const QString &id) { showStock(id); });
    connect(m_list, &StockList::takeAwayWanted, this, [this] { execute({}, {{u"laid"_s, true}}); });
    connect(&m_project, &Project::changed, this, &StockMode::refresh);
    connect(&m_project, &Project::opened, this, &StockMode::refresh);
    connect(&m_project, &Project::unitsChanged, this, &StockMode::refresh);
    connect(&m_workspaces, &WorkspaceSwitch::shown, this, [this] {
        showList();
        m_viewport.update();
    });
    connect(&m_tools, &ToolRegister::activeChanged, this, [this] {
        if (!m_tools.active().isEmpty())
            closePanel(); // its fields take the place
        showList();
    });
    connect(&m_tools, &ToolRegister::changed, this, &StockMode::showList); // held: a sketch was opened or finished
    const auto selected = [this] {
        if (!m_selection.items().empty() || !m_tree.chosenPart().isEmpty())
            closePanel(); // the properties are of what was selected last
        announce();
    };
    connect(&m_selection, &Selection::changed, this, selected);
    connect(&m_tree, &ModelTree::chosenChanged, this, selected);
    refresh();
    join(host.modes);
}

StockMode::~StockMode() {
    delete m_panel;
    delete m_list;
}

/** The parts that are selected, or have something selected, each once. */
QStringList StockMode::chosenParts() const {
    QStringList chosen;
    if (!m_tree.chosenPart().isEmpty())
        chosen << m_tree.chosenPart();
    for (const auto &part : m_project.parts())
        for (const auto &feature : part.features)
            for (const auto &item : m_selection.items())
                if (feature.id == QString::fromStdString(item.body) && !chosen.contains(part.id))
                    chosen << part.id;
    return chosen;
}

bool StockMode::isMetal(const QString &id) const {
    const auto *known = m_library.stocks().find(id);
    const auto *used = m_stocks.find(id);
    return known ? known->isMetal() : used && used->isMetal();
}

void StockMode::apply(const QString &id, bool lay) {
    const auto parts = isCutting() ? QStringList() : chosenParts(); // the part that is being cut is the next one
    if (isMetal(id) && (lay || parts.isEmpty())) {
        emit barWanted(id);
        return;
    }
    QJsonObject args;
    if (parts.isEmpty())
        args.insert(u"next"_s, true);
    else
        args.insert(u"parts"_s, QJsonArray::fromStringList(parts));
    const bool isEmpty = m_project.features().isEmpty();
    if (lay || isEmpty)
        args.insert(u"laid"_s, true);
    execute(id, args);
    const auto size = laidSize();
    if (!isEmpty || !size)
        return;
    auto camera = m_viewport.camera();
    camera.fit(cornersOfBoard(*size), {double(m_viewport.width()), double(m_viewport.height())});
    m_viewport.setCamera(camera);
}

void StockMode::setProjectStock(const QString &id) { execute(id, {{u"project"_s, true}}); }

/** Sends use_stock, for the stock of the library or the project's own copy; for no stock when the ID is empty. */
void StockMode::execute(const QString &id, QJsonObject args) {
    if (m_project.isClosed())
        return;
    if (!id.isEmpty()) {
        const auto *known = m_library.stocks().find(id);
        const auto *used = m_stocks.find(id);
        if (!known && !used)
            return; // it went away meanwhile
        args.insert(u"stock"_s, known ? known->wanted(id) : used->stock);
    }
    if (!m_project.execute(commandText(u"use_stock"_s, args, newId())))
        QToolTip::showText(QCursor::pos(), m_project.problem(), &m_viewport);
    else if (!id.isEmpty())
        showStock(id, false);
}

void StockMode::showStock(const QString &id, bool opens) {
    if (!m_panel || m_project.isClosed() || isCutting() || m_tools.active() == "metal_bar"_L1) // their fields are there then
        return;
    const bool another = m_panel->stock() != id;
    m_panel->showStock(id);
    if (opens && isShowing())
        m_opened = m_openProperties(true) || m_opened;
    if (!another)
        return;
    announce();
    emit shownChanged();
}

bool StockMode::isShowing() const { return m_panel && !m_panel->stock().isEmpty(); }

void StockMode::closePanel() {
    if (!isShowing())
        return;
    m_panel->showStock({});
    if (std::exchange(m_opened, false))
        m_openProperties(false);
    announce();
    emit shownChanged();
}

std::optional<QString> StockMode::hint() const {
    const bool hasMetal = m_library.metalShelf().isVisible();
    if ((!hasMetal && !m_library.stockCards().isVisible()) || m_workspaces.workspace() != WorkspaceSwitch::Model || !m_tools.active().isEmpty() ||
        !m_tools.held().isEmpty() || !m_selection.items().empty())
        return {};
    if (hasMetal)
        return tr("Double-click a size, or drag it into the view, to make a part of it");
    return tr("Double-click a card to use its stock, or drag it into the view");
}

std::optional<QString> StockMode::name() const { return isShowing() ? std::optional(QString()) : std::nullopt; }

std::optional<QString> StockMode::properties() const { return isShowing() ? std::optional(QString()) : std::nullopt; }

void StockMode::refresh() {
    m_stocks = readStocks(m_project);
    if (m_list)
        m_list->showStocks(m_stocks);
    showList();
    lay();
}

/** The list is there in a woodworking project, and in any other that uses stock, while nothing else works in the view. */
void StockMode::showList() {
    if (!m_list)
        return;
    const auto *type = m_project.isClosed() ? nullptr : m_types.type(m_project.usedType(m_types.profiles()));
    const bool isWood = type && std::any_of(type->shelves.begin(), type->shelves.end(), [](const auto &shelf) { return shelf.id == "lumber"_L1; });
    const bool isFree = m_workspaces.workspace() == WorkspaceSwitch::Model && m_tools.held().isEmpty() && m_tools.active().isEmpty();
    m_list->setVisible(!m_project.isClosed() && isFree && (isWood || !m_stocks.all.isEmpty()));
}

/** Whether a part is being cut from a stock (SCR-WOOD-02). */
bool StockMode::isCutting() const { return m_tools.active() == "cut_from_stock"_L1; }

/** The stock that lies at the origin; null for none. */
const ProjectStock *StockMode::laidStock() const { return m_stocks.find(m_cut.isEmpty() ? m_stocks.laid : m_cut); }

void StockMode::layForCut(const QString &id) {
    if (m_cut == id)
        return;
    m_cut = id;
    lay();
}

std::optional<render::Vec3> StockMode::laidSize() const {
    const auto *stock = laidStock();
    if (!stock || !(stock->actual.length > 0 && stock->actual.width > 0 && stock->actual.thickness > 0))
        return {};
    return render::Vec3{stock->actual.length, stock->actual.width, stock->actual.thickness};
}

/** Builds the board at the origin for the view. */
void StockMode::lay() {
    m_board.reset();
    m_edges.reset();
    m_lengthLabel.reset();
    m_widthLabel.reset();
    m_viewport.update();
    const auto size = laidSize();
    if (!size)
        return;
    auto points = cornersOfBoard(*size);
    for (auto &point : points) // a little inside its size, so that the faces of a part that was cut from it lie on top
        for (const auto &[along, limit] : {std::pair{&point.x, size->x}, {&point.y, size->y}, {&point.z, size->z}})
            *along = std::clamp(*along, INSET, limit - INSET);
    QJsonArray triangles;
    for (const auto &side : {std::array{0, 2, 3, 1}, {4, 5, 7, 6}, {0, 1, 5, 4}, {2, 6, 7, 3}, {0, 4, 6, 2}, {1, 3, 7, 5}}) // from outside, counter-clockwise
        for (const int corner : {side[0], side[1], side[2], side[0], side[2], side[3]})
            for (const double number : {points[corner].x, points[corner].y, points[corner].z})
                triangles.append(number);
    m_board = print_meshes::surfaceOf(triangles, {}, {});
    render::Lines edges;
    for (int from = 0; from < 8; ++from)
        for (const int step : {1, 2, 4})
            if (!(from & step))
                edges.push_back({points[from], points[from | step]});
    m_edges = render::dashes(edges, size->x, 0);
}

void StockMode::draw(render::View &view, const ViewColours &colours) {
    const auto *stock = laidStock();
    if (!stock || !m_board || m_workspaces.workspace() != WorkspaceSwitch::Model)
        return;
    view.layers.push_back({.body = m_board, .fill = colour(stockColour(stock->material), 0.92F), .line = {}, .width = 1, .over = false});
    view.layers.push_back({.body = m_edges, .fill = {}, .line = colour(colours.edge, 1), .width = 1.5, .over = false});
    const double ratio = m_viewport.devicePixelRatio();
    if (!m_lengthLabel || ratio != m_ratio) {
        m_lengthLabel = renderImage(valuePicture(stock->rough.length, false, ratio));
        m_widthLabel = renderImage(valuePicture(stock->rough.width, false, ratio));
        m_ratio = ratio;
    }
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    const auto &actual = stock->actual;
    for (const auto &[label, at] : {std::pair{m_lengthLabel, render::Vec3{actual.length / 2, 0, actual.thickness}},
                                    {m_widthLabel, render::Vec3{0, actual.width / 2, actual.thickness}}}) {
        const auto seen = view.camera.project(at, size);
        if (!view.camera.perspective || seen.depth > 0)
            view.labels.push_back({{std::round(seen.at.x * ratio - label->width / 2.0), std::round(seen.at.y * ratio - label->height / 2.0)}, label});
    }
}

/** On the Model tab, in a project, while no sketch is open. */
bool StockMode::canPlace() const {
    return !m_project.isClosed() && m_tools.held().isEmpty() && m_workspaces.workspace() == WorkspaceSwitch::Model;
}

bool StockMode::eventFilter(QObject *watched, QEvent *event) {
    const auto type = event->type();
    if (watched != &m_viewport || (type != QEvent::DragEnter && type != QEvent::DragMove && type != QEvent::Drop))
        return QObject::eventFilter(watched, event);
    auto &drop = static_cast<QDropEvent &>(*event);
    const auto id = StockCards::stockIn(*drop.mimeData());
    if (id.isEmpty())
        return QObject::eventFilter(watched, event);
    if (!canPlace()) {
        drop.ignore();
        return true;
    }
    drop.setDropAction(Qt::CopyAction);
    drop.accept();
    if (type != QEvent::Drop)
        return true;
    if (!isCutting())
        m_tools.endActive();
    m_viewport.window()->activateWindow();
    m_viewport.setFocus();
    apply(id, true); // a metal bar takes the keys for its length
    return true;
}
