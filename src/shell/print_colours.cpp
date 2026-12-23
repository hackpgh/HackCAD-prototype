#include "print_colours.h"

#include "filament_panel.h"
#include "interface_scale.h"
#include "print_prep.h"
#include "project.h"
#include "selection.h"
#include "sketch_command.h"
#include "viewport.h"
#include "workspace_tabs.h"

#include <QBoxLayout>
#include <QColor>
#include <QContextMenuEvent>
#include <QDropEvent>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QListWidget>
#include <QMimeData>

#include <cstdint>
#include <optional>

namespace {

render::Colour colourOf(const QString &name) {
    const QColor colour(name);
    return render::Colour{colour.redF(), colour.greenF(), colour.blueF(), 1.0};
}

} // namespace

PrintColours::PrintColours(const ModeHost &host)
    : m_project(host.project), m_selection(host.selection), m_viewport(host.viewport), m_workspaces(host.workspaces),
      m_panel(new FilamentPanel) {
    setParent(&host.owner);
    m_panel->hide();
    host.properties.insertWidget(host.properties.count() - 1, m_panel); // above the free space
    connect(m_panel, &FilamentPanel::filamentChosen, this, &PrintColours::chooseFilament);
    connect(m_panel, &FilamentPanel::slotChosen, this, [this](const QString &body, int slot) {
        putOnSlot(render::Item{.body = body.toStdString(), .kind = render::Kind::body, .number = 0}, slot);
    });
    connect(m_panel, &FilamentPanel::bodyMarked, this, [this](const QString &body) {
        if (!body.isEmpty())
            m_selection.set({render::Item{.body = body.toStdString(), .kind = render::Kind::body, .number = 0}});
    });
    connect(&m_selection, &Selection::changed, this, [this] {
        if (m_panel && !m_selection.items().empty())
            m_panel->markBody(QString::fromStdString(m_selection.items().front().body));
    });
    m_later.setSingleShot(true);
    connect(&m_later, &QTimer::timeout, this, &PrintColours::refresh);
    const auto later = [this] { m_later.start(); };
    connect(&m_project, &Project::opened, this, later);
    connect(&m_project, &Project::changed, this, later);
    connect(&m_project, &Project::bodiesChanged, this, later);
    connect(&m_project, &Project::rebuildMoved, this, later);
    connect(&m_workspaces, &WorkspaceSwitch::shown, this, [this] {
        refresh();
        announce();
    });
    m_viewport.installEventFilter(this); // after ImportMode's, so that a filament is seen before it refuses every drag but files
    m_viewport.addLayer(*this, Rank::PrintColours);
    setShown(false);
    join(host.modes);
}

bool PrintColours::isWorking() const {
    return m_workspaces.workspace() == WorkspaceSwitch::Print && hasPrintTab(m_project);
}

void PrintColours::projectStarted() { refresh(); }

/** Asks the core for the slots, unless a rebuild runs: its end asks again. */
void PrintColours::refresh() {
    if (isWorking() && !m_project.rebuild().isRunning) {
        const auto view = m_project.query(QStringLiteral("slot_map"));
        const auto bed = m_project.query(QStringLiteral("bed_check"));
        m_panel->showMap(view ? QJsonDocument::fromJson(*view).object() : QJsonObject(),
                         bed ? QJsonDocument::fromJson(*bed).object() : QJsonObject());
    }
    show();
}

void PrintColours::show() {
    const bool working = isWorking();
    m_panel->setVisible(working);
    if (!working)
        m_target.reset();
    setShown(working);
    m_viewport.update();
}

std::optional<QString> PrintColours::hint() const {
    if (!isWorking())
        return {};
    return tr("Drag a filament onto a body, Shift for a face · Right-click for slots · 1 to 9 in the list");
}

void PrintColours::draw(render::View &view, const ViewColours &) {
    if (!m_panel)
        return;
    for (const auto &value : m_panel->map()[QLatin1String("bodies")].toArray()) {
        const auto body = value.toObject();
        const auto id = body[QLatin1String("id")].toString().toStdString();
        view.colours[id] = colourOf(body[QLatin1String("colour")].toString());
        for (const auto &faces : body[QLatin1String("faces")].toArray()) {
            const auto face = faces.toObject();
            const auto colour = colourOf(face[QLatin1String("colour")].toString());
            for (const auto &number : face[QLatin1String("numbers")].toArray())
                view.face_colours.push_back({.body = id, .face = std::uint32_t(number.toInt()), .colour = colour});
        }
    }
    if (m_target)
        view.hovered = m_target;
}

std::optional<render::Item> PrintColours::targetAt(const QPoint &at, bool face) const {
    const auto hit = m_viewport.scene().pick(m_viewport.camera(), {double(m_viewport.width()), double(m_viewport.height())},
                                             {double(at.x()), double(at.y())}, scaled(render::Scene::REACH));
    if (!hit)
        return {};
    bool listed = false; // a reference body is not printed
    for (const auto &value : m_panel->map()[QLatin1String("bodies")].toArray())
        listed = listed || value.toObject()[QLatin1String("id")].toString().toStdString() == hit->item.body;
    if (!listed)
        return {};
    if (face)
        return hit->item.kind == render::Kind::face ? std::optional(hit->item) : std::nullopt;
    return render::Item{.body = hit->item.body, .kind = render::Kind::body, .number = 0};
}

void PrintColours::putOnSlot(const render::Item &target, int slot) {
    QJsonObject args{{QStringLiteral("body"), QString::fromStdString(target.body)}, {QStringLiteral("slot"), slot}};
    if (target.kind == render::Kind::face)
        args.insert(QStringLiteral("face"), int(target.number));
    m_project.execute(commandText(QStringLiteral("set_slot"), args, {}));
}

void PrintColours::chooseFilament(int slot, const QString &material, const QString &colour) {
    m_project.execute(commandText(
        QStringLiteral("set_filament"),
        QJsonObject{{QStringLiteral("slot"), slot}, {QStringLiteral("material"), material}, {QStringLiteral("colour"), colour}}, {}));
}

bool PrintColours::eventFilter(QObject *watched, QEvent *event) {
    if (watched != &m_viewport || !isWorking())
        return QObject::eventFilter(watched, event);
    switch (event->type()) {
    case QEvent::DragEnter:
    case QEvent::DragMove: {
        auto &drag = static_cast<QDragMoveEvent &>(*event);
        if (!drag.mimeData() || !FilamentPanel::slotIn(*drag.mimeData()))
            break;
        const bool face = drag.modifiers() & Qt::ShiftModifier;
        auto target = targetAt(drag.position().toPoint(), face);
        if (target || event->type() == QEvent::DragEnter) { // a drag that enters on nothing still hears the moves, to a body further on
            drag.setDropAction(Qt::CopyAction);
            drag.accept();
        } else {
            drag.ignore();
        }
        if (target != m_target) {
            m_target = target;
            m_viewport.update();
        }
        return true;
    }
    case QEvent::DragLeave:
        if (m_target) {
            m_target.reset();
            m_viewport.update();
        }
        break;
    case QEvent::Drop: {
        auto &drop = static_cast<QDropEvent &>(*event);
        const auto slot = drop.mimeData() ? FilamentPanel::slotIn(*drop.mimeData()) : std::nullopt;
        if (!slot)
            break;
        m_target.reset();
        if (const auto target = targetAt(drop.position().toPoint(), drop.modifiers() & Qt::ShiftModifier)) {
            drop.setDropAction(Qt::CopyAction);
            drop.accept();
            putOnSlot(*target, *slot);
        } else {
            drop.ignore();
        }
        m_viewport.update();
        return true;
    }
    case QEvent::ContextMenu: {
        const auto at = static_cast<QContextMenuEvent *>(event)->pos();
        const auto target = targetAt(at, false);
        if (!target || !m_panel)
            break;
        m_selection.set({*target});
        m_panel->popupSlotMenu(QString::fromStdString(target->body), m_viewport.mapToGlobal(at), &m_viewport);
        return true;
    }
    default:
        break;
    }
    return QObject::eventFilter(watched, event);
}
