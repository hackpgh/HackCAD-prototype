#include "face_menu.h"

#include "enclosure_mode.h"
#include "export_mode.h"
#include "interface_scale.h"
#include "project.h"
#include "renderer.h"
#include "sketch_mode.h"
#include "sketch_part.h"
#include "step_edit.h"
#include "stock_cuts.h"
#include "tool_register.h"
#include "turned_parts.h"
#include "turning_mode.h"
#include "viewport.h"

#include <QContextMenuEvent>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMenu>

#include <algorithm>
#include <cstdint>
#include <utility>
#include <vector>

FaceMenu::FaceMenu(const ModeHost &host, StepEdit &edit)
    : QObject(&host.owner), m_project(host.project), m_tools(host.tools), m_modes(host.modes), m_viewport(host.viewport),
      m_sketch(host.modes.find<SketchPart>()->mode()), m_edit(edit) {
    m_viewport.addLayer(*this, Rank::ModelTool);
    m_viewport.installEventFilter(this);
}

FaceMenu::~FaceMenu() = default;

bool FaceMenu::eventFilter(QObject *watched, QEvent *event) {
    if (watched == &m_viewport && event->type() == QEvent::ContextMenu && showAt(static_cast<QContextMenuEvent *>(event)->pos()))
        return true;
    return QObject::eventFilter(watched, event);
}

bool FaceMenu::showAt(const QPoint &at) {
    if (!m_tools.active().isEmpty() || m_sketch.sketch()) // a tool or an open sketch has its own clicks
        return false;
    const auto hit = m_viewport.scene().pick(m_viewport.camera(), {double(m_viewport.width()), double(m_viewport.height())},
                                             {double(at.x()), double(at.y())}, scaled(render::Scene::REACH));
    return hit && hit->item.kind == render::Kind::face && showFor(hit->item, at);
}

bool FaceMenu::showFor(const render::Item &face, const QPoint &at) {
    const QJsonObject args{{QStringLiteral("body"), QString::fromStdString(face.body)}, {QStringLiteral("face"), double(face.number)}};
    const auto text = m_project.query(QStringLiteral("face_steps"), QJsonDocument(args).toJson());
    const auto steps = QJsonDocument::fromJson(text.value_or(QByteArray())).object()[QLatin1String("steps")].toArray();
    delete m_menu;
    m_menu = new QMenu(&m_viewport);
    m_menu->setObjectName(QStringLiteral("faceMenu"));
    m_menu->setAttribute(Qt::WA_DeleteOnClose);
    auto *cutting = m_menu->addAction(tr("Export for cutting…"));
    cutting->setObjectName(QStringLiteral("exportForCutting"));
    cutting->setToolTip(tr("A DXF or SVG file of this face, for a laser or a cutter"));
    connect(cutting, &QAction::triggered, this, [this, args] {
        if (auto *exporting = m_modes.find<ExportMode>())
            exporting->openCutting(QJsonDocument(args).toJson(QJsonDocument::Compact));
    });
    addTurning(face);
    addEnclosure(face);
    if (steps.isEmpty()) {
        m_menu->popup(m_viewport.mapToGlobal(at));
        return true;
    }
    m_menu->insertSeparator(cutting);
    auto *entries = new QMenu(tr("Edit"), m_menu);
    m_menu->insertMenu(m_menu->actions().first(), entries);
    entries->setObjectName(QStringLiteral("faceSteps"));
    entries->setToolTip(tr("The steps that made this face, the newest first"));
    for (const auto &value : steps) {
        const auto step = value.toObject();
        const auto id = step[QLatin1String("id")].toString();
        const auto shown = step[QLatin1String("value")].toObject();
        const auto formula = shown[QLatin1String("formula")].toString();
        const auto name = step[QLatin1String("name")].toString();
        const auto label = shown.isEmpty()   ? name
                           : formula.isEmpty() ? tr("%1 — %2").arg(name, m_project.show(shown[QLatin1String("mm")].toDouble()).text)
                                               : tr("%1 — %2").arg(name, formula);
        auto *action = entries->addAction(label);
        action->setObjectName(id);
        action->setToolTip(tr("Opens %1 again").arg(name));
        std::vector<render::Item> faces;
        for (const auto &number : step[QLatin1String("faces")].toArray())
            faces.push_back({.body = face.body, .kind = render::Kind::face, .number = std::uint32_t(number.toInt())});
        connect(action, &QAction::hovered, this, [this, faces] { light(faces); });
        connect(action, &QAction::triggered, this, [this, id] { m_edit.edit(id); });
    }
    connect(m_menu, &QMenu::aboutToHide, this, [this] { light({}); });
    m_menu->popup(m_viewport.mapToGlobal(at));
    return true;
}

/** Sketch ▸ Turning profile, on a part of a square stock that is not turned yet (SCR-WOOD-06.I1). */
void FaceMenu::addTurning(const render::Item &face) {
    const auto body = QString::fromStdString(face.body);
    const auto cuts = readStockCuts(m_project);
    const auto cut = std::ranges::find(cuts, body, &StockCut::body);
    if (cut == cuts.end() || cut->width != cut->thickness || turned_parts::bodies(m_project).contains(body))
        return;
    auto *sketches = m_menu->addMenu(tr("Sketch"));
    sketches->setObjectName(QStringLiteral("faceSketch"));
    auto *turning = sketches->addAction(tr("Turning profile"));
    turning->setObjectName(QStringLiteral("turningProfile"));
    turning->setToolTip(tr("Draw half of the outline of a turned part, such as a table leg"));
    connect(turning, &QAction::triggered, this, [this, face] {
        if (auto *mode = m_modes.find<TurningMode>())
            mode->startOn(face);
    });
}

/** Enclosure from board, on a board, a module or a mounting plate (DLG-ELEC-03.I1). */
void FaceMenu::addEnclosure(const render::Item &face) {
    const auto board = boardNear(m_project, caseBoards(m_project), QString::fromStdString(face.body));
    if (board.isEmpty())
        return;
    auto *enclosure = m_menu->addAction(tr("Enclosure from board"));
    enclosure->setObjectName(QStringLiteral("enclosureFromBoard"));
    enclosure->setToolTip(tr("Make a case to print that fits around this board"));
    connect(enclosure, &QAction::triggered, this, [this, board] {
        if (auto *mode = m_modes.find<EnclosureMode>())
            mode->startWith(board);
    });
}

void FaceMenu::light(std::vector<render::Item> faces) {
    if (std::exchange(m_lit, std::move(faces)) != m_lit)
        m_viewport.update();
}

/** The faces of the entry that is pointed at stand out as the selection does, while the menu is open (R-HIST-015 C2). */
void FaceMenu::draw(render::View &view, const ViewColours &) {
    if (!m_lit.empty())
        view.selected = m_lit;
}
