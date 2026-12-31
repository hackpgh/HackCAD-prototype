#include "assembly_tool.h"

#include "assembly_work.h"
#include "project.h"
#include "scene.h"
#include "viewport.h"

#include <QBoxLayout>
#include <QKeyEvent>

#include <cmath>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

/** A dash that is longer than any outline: the line is drawn whole. */
constexpr double WHOLE = 1e9;

} // namespace

void AssemblyToolPanel::nameParts(bool isNamed) {
    for (const auto &[part, clause] : std::as_const(m_parts))
        part->setObjectName(isNamed ? QString(clause) : QString());
}

AssemblyTool::AssemblyTool(const ModeHost &host, AssemblyWork &work, AssemblyToolPanel *panel, QObject *parent)
    : QObject(parent), m_project(host.project), m_work(work), m_view(host.viewport), m_shown(*panel), m_openProperties(host.openProperties) {
    host.properties.insertWidget(host.properties.count() - 1, panel, 1); // above the free space, which it takes
    panel->hide();
    connect(panel, &ToolPanel::edited, this, [this] { tryIt(); });
    connect(panel, &ToolPanel::accepted, this, [this] { accept(); });
    connect(panel, &ToolPanel::cancelled, this, &AssemblyTool::close);
    connect(&work, &AssemblyWork::listChanged, this, [this] {
        if (isInUse())
            follow();
    });
    connect(&host.project, &Project::bodiesChanged, this, [this] {
        if (isInUse())
            tryIt();
    });
    connect(&work, &AssemblyWork::choiceChanged, this, [this] {
        if (isInUse() && m_place != m_work.open())
            close(); // what was picked is in another sub-assembly
    });
    host.onNarrowChanged([this] { m_opened = isInUse() && m_openProperties(true); });
    setShown(false);
    m_view.addLayer(*this, Rank::Mates);
    m_view.keep(*this);
    join(host.modes);
}

void AssemblyTool::begin() {
    m_isInUse = true;
    m_place = m_work.open();
    m_work.choose({}); // what is clicked now is a place for the tool
    m_work.setExact(true);
    setShown(true);
    m_shown.nameParts(true);
    m_shown.setVisible(true);
    m_opened = m_openProperties(true);
    m_shown.enter();
    tryIt();
    announce();
    emit openChanged();
}

void AssemblyTool::close() {
    if (!isInUse())
        return;
    m_isInUse = false;
    setShown(false);
    forget();
    m_shown.hide();
    m_shown.nameParts(false);
    m_work.setExact(false);
    if (std::exchange(m_opened, false))
        m_openProperties(false);
    m_view.update();
    announce();
    emit openChanged();
}

bool AssemblyTool::canAsk() const { return !m_project.rebuild().isRunning && !m_project.rebuildWaits(); }

bool AssemblyTool::run(const QString &type, const QJsonObject &args) {
    m_isInUse = false; // the list is read again within the command, which would try it once more
    const bool isMade = m_work.run(type, args);
    m_isInUse = true;
    if (!isMade)
        m_shown.refuse(m_project.problem());
    return isMade;
}

QJsonObject AssemblyTool::inOpen(QJsonObject args) const {
    if (const auto into = m_work.list().groupAt(m_work.open()); !into.isEmpty())
        args.insert("into"_L1, into);
    return args;
}

render::Placement AssemblyTool::frame() const { return m_work.list().placementOf(m_work.open()); }

std::optional<QPointF> AssemblyTool::onLevel(const QPointF &at, const render::Placement &axes, double height) const {
    const auto ray = m_view.camera().ray({at.x(), at.y()}, {double(m_view.width()), double(m_view.height())});
    const auto from = axes.back(ray.from), way = axes.unturned(ray.direction);
    if (std::abs(way.z) < 1e-6)
        return {};
    const auto there = from + way * ((height - from.z) / way.z);
    return QPointF(there.x, there.y);
}

void AssemblyTool::drawOver(render::View &view, const render::Lines &lines, const QColor &colour) {
    if (auto body = render::dashes(lines, WHOLE, 1))
        view.layers.push_back({.body = std::move(body), .fill = {}, .line = {colour.redF(), colour.greenF(), colour.blueF(), 1}, .width = 2, .over = true});
}

bool AssemblyTool::key(QKeyEvent &event) {
    if (!isShown() || event.type() == QEvent::KeyRelease || (event.key() != Qt::Key_Return && event.key() != Qt::Key_Enter))
        return false;
    event.accept();
    if (event.type() == QEvent::KeyPress && !event.isAutoRepeat() && m_shown.isAcceptable())
        accept();
    return true;
}

std::optional<QString> AssemblyTool::properties() const { return isInUse() ? std::optional(QString()) : std::nullopt; }
