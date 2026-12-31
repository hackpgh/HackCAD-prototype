#include "tutorial_controls.h"

#include "edges_mode.h"
#include "edges_panel.h"
#include "extrude_mode.h"
#include "extrude_panel.h"
#include "hole_mode.h"
#include "hole_panel.h"
#include "project.h"
#include "selection.h"
#include "shell_mode.h"
#include "shell_panel.h"
#include "sketch_canvas.h"
#include "sketch_mode.h"
#include "sketch_part.h"
#include "timeline.h"
#include "tool_register.h"
#include "translations.h"
#include "value_field.h"
#include "view_corner.h"
#include "viewport.h"
#include "workspace_tabs.h"

#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QRegularExpression>
#include <QToolButton>

#include <algorithm>
#include <functional>
#include <map>
#include <optional>
#include <ranges>
#include <utility>
#include <vector>

using namespace Qt::StringLiterals;

namespace {

/** Half the side of the square around a point of the view. */
constexpr double HALF_MARK = 18;

/** How much of a side the eye has to see for a click on it: the sine of about 6 degrees. */
constexpr double FACING = 0.1;

/** The first field for a size in the panel of a tool: the one that the tutorials type in. */
QLineEdit *firstField(const QWidget &panel) {
    for (const auto *field : panel.findChildren<ValueField *>())
        if (field->isVisible())
            return field->line();
    return nullptr;
}

/** The list in the panel of a tool that has this entry. */
QComboBox *listWith(const QWidget &panel, const QString &entry) {
    for (auto *list : panel.findChildren<QComboBox *>())
        if (list->findData(entry) >= 0)
            return list;
    return nullptr;
}

/** What an action says, in the member's language. */
QString wordsOf(const QJsonObject &action) { return coreWords(action["text"_L1].toString()); }

} // namespace

TutorialControls::TutorialControls(const ModeHost &host, QWidget &exports) : m_host(host) {
    const auto press = [this](const QString &name, std::function<TutorialPlace()> find) { m_controls[name] = {std::move(find), {}}; };
    // The toolbar and the bar of a sketch
    for (const auto *id : {"sketch", "extrude", "edges", "shell", "hole"})
        press(QLatin1String(id), [this, id = QString(QLatin1String(id))] { return tool(m_host.tools.action(id)); });
    press(u"rectangle"_s, [this] { return tool(m_host.owner.findChild<QAction *>(u"sketch-rectangle"_s)); });
    press(u"finish-sketch"_s, [this] { return named(u"SCR-SKETCH-01.E2"_s); });
    press(u"plane-top"_s, [this] { return named(u"planeTop"_s); });
    press(u"sketch-value"_s, [this] { return named(u"sketchValue"_s); });
    // The fields of the tools
    const auto panel = [this](auto mode, auto find) {
        return [this, mode, find] {
            const auto *found = mode();
            return found && found->isOn() ? placeOf(find(*found)) : TutorialPlace();
        };
    };
    const auto extrude = [this] { return m_host.modes.find<ExtrudeMode>(); };
    const auto edges = [this] { return m_host.modes.find<EdgesMode>(); };
    const auto shell = [this] { return m_host.modes.find<ShellMode>(); };
    press(u"extrude-distance"_s, panel(extrude, [](const auto &mode) -> QWidget * { return mode.panel().distance().line(); }));
    press(u"extrude-operation"_s, panel(extrude, [](const auto &mode) -> QWidget * { return listWith(mode.panel(), u"join"_s); }));
    m_controls[u"extrude-operation"_s].isAnswered = [extrude](const QJsonObject &action) {
        const auto *mode = extrude();
        return mode && mode->panel().operation() == action["choose"_L1].toString();
    };
    press(u"edges-size"_s, panel(edges, [](const auto &mode) -> QWidget * { return firstField(mode.panel()); }));
    press(u"shell-wall"_s, panel(shell, [](const auto &mode) -> QWidget * { return firstField(mode.panel()); }));
    for (const auto *id : {"extrude", "edges", "shell", "hole"})
        press(QLatin1String(id) + "-ok"_L1, [this, name = QLatin1String(id) + "Ok"_L1] { return named(name); });
    // The tabs, the drawing and the ways out
    press(u"model-tab"_s, [this] { return tab(WorkspaceSwitch::Model); });
    press(u"drawing-tab"_s, [this] { return tab(WorkspaceSwitch::Drawing); });
    m_controls[u"model-tab"_s].isAnswered = [this](const auto &) { return m_host.workspaces.workspace() == WorkspaceSwitch::Model; };
    m_controls[u"drawing-tab"_s].isAnswered = [this](const auto &) { return m_host.workspaces.workspace() == WorkspaceSwitch::Drawing; };
    press(u"new-sheet"_s, [this] { return named(u"newSheet"_s); });
    press(u"create-sheet"_s, [this] { return named(u"DLG-DRAW-01.E6"_s); });
    press(u"drawing-export"_s, [this] { return tool(m_host.owner.findChild<QAction *>(u"drawing-export"_s)); });
    press(u"export-pdf"_s, [this] { return named(u"DLG-EXPORT-03.E4"_s); });
    press(u"plan-set"_s, [this] { return tool(m_host.owner.findChild<QAction *>(u"drawing-plan-set"_s)); });
    press(u"plan-export"_s, [this] { return named(u"DLG-WOOD-03.E5"_s); });
    press(u"export"_s, [this, &exports] { return sketch().sketch() || !m_host.tools.active().isEmpty() ? TutorialPlace() : placeOf(&exports); });
    press(u"export-files"_s, [this] { return named(u"exportFiles"_s); });
    // What needs the action itself: see place()
    press(u"step"_s, {});
    press(u"view"_s, {});
    m_controls[u"view"_s].isAnswered = [this](const QJsonObject &action) {
        const auto tool = action["using"_L1].toString();
        if (tool.isEmpty())
            return hasFace();
        if (tool == "sketch"_L1)
            return !sketch().isPicking();
        if (tool == "rectangle"_L1)
            return sketch().drawing().isDrawing();
        return hasPicks(tool, action["click"_L1].toArray().size());
    };
}

QStringList TutorialControls::names() const {
    QStringList names;
    for (const auto &name : m_controls | std::views::keys)
        names << name;
    return names;
}

SketchMode &TutorialControls::sketch() const { return m_host.modes.find<SketchPart>()->mode(); }

bool TutorialControls::hasFace() const {
    return std::ranges::any_of(m_host.selection.items(), [](const auto &item) { return item.kind == render::Kind::face; });
}

bool TutorialControls::hasPicks(const QString &tool, qsizetype count) const {
    if (tool == "extrude"_L1) {
        const auto *mode = m_host.modes.find<ExtrudeMode>();
        return mode && (!mode->edited().isEmpty() || !mode->regions().isEmpty() || hasFace());
    }
    if (tool == "edges"_L1)
        return m_host.modes.find<EdgesMode>()->panel().edgeCount() > 0;
    if (tool == "shell"_L1)
        return !m_host.modes.find<ShellMode>()->panel().faces().isEmpty();
    return m_host.modes.find<HoleMode>()->panel().positions().size() >= count;
}

TutorialPlace TutorialControls::placeOf(QWidget *widget) const {
    if (!widget || !widget->isVisible() || !widget->isEnabled())
        return {};
    return {widget, QRectF(widget->rect())};
}

TutorialPlace TutorialControls::named(const QString &name) const {
    // Under the window, which the dialogs are children of too; a field of a closed dialog is not visible.
    for (auto *widget : static_cast<QWidget &>(m_host.owner).window()->findChildren<QWidget *>(name))
        if (auto found = placeOf(widget))
            return found;
    return {};
}

TutorialPlace TutorialControls::tool(QAction *action) const {
    if (!action || !action->isEnabled())
        return {};
    for (auto *button : static_cast<QWidget &>(m_host.owner).findChildren<QToolButton *>())
        if (button->defaultAction() == action && button->isVisible())
            return placeOf(button);
    return {};
}

TutorialPlace TutorialControls::tab(int workspace) const {
    auto *tabs = m_host.workspaces.tabs();
    if (!tabs->isVisible() || !tabs->isTabVisible(workspace))
        return {};
    return {tabs, QRectF(tabs->tabRect(workspace))};
}

std::optional<QPointF> TutorialControls::pointOf(const QJsonArray &point) const {
    const auto &view = m_host.viewport;
    const auto at = [&](int i) { return point.at(i).toDouble(); };
    render::Vec3 in;
    if (point.size() == 2) {
        if (!sketch().sketch())
            return {};
        in = sketch().sketch()->place.at({at(0), at(1)});
    } else {
        auto box = view.scene().bounds();
        if (!box) { // no body yet: the last sketch, which has a place in space too
            const auto steps = m_host.timeline.visibleSteps();
            for (const auto &step : steps | std::views::reverse) {
                const auto drawn = readSketch(m_host.project, step);
                if (!drawn)
                    continue;
                for (const auto &region : drawn->regions)
                    for (const auto &corner : region.outlines.empty() ? std::vector<render::Vec2>() : region.outlines.front()) {
                        const auto here = drawn->place.at(corner);
                        if (!box)
                            box = {here, here};
                        box->low = {std::min(box->low.x, here.x), std::min(box->low.y, here.y), std::min(box->low.z, here.z)};
                        box->high = {std::max(box->high.x, here.x), std::max(box->high.y, here.y), std::max(box->high.z, here.z)};
                    }
                if (box)
                    break;
            }
        }
        if (!box)
            return {};
        const auto between = [](double low, double high, double share) { return low + (high - low) * share; };
        in = {between(box->low.x, box->high.x, at(0)), between(box->low.y, box->high.y, at(1)), between(box->low.z, box->high.z, at(2))};
    }
    const auto seen = view.camera().project(in, {double(view.width()), double(view.height())});
    if (view.camera().perspective && seen.depth <= 0)
        return {};
    const QPointF place(seen.at.x, seen.at.y);
    return QRectF(view.rect()).contains(place) ? std::optional(place) : std::nullopt;
}

TutorialPlace TutorialControls::inView(const QJsonObject &action) const {
    if (!m_host.viewport.isVisible())
        return {};
    const auto clicks = action["click"_L1].toArray();
    // Of several points the next one that is not clicked yet, as for holes.
    const auto *holes = m_host.modes.find<HoleMode>();
    const auto done = action["using"_L1] == "hole"_L1 && holes ? holes->panel().positions().size() : 0;
    if (const auto at = pointOf(clicks.at(std::clamp<qsizetype>(done, 0, std::max<qsizetype>(clicks.size() - 1, 0))).toArray()))
        return {&m_host.viewport, QRectF(at->x() - HALF_MARK, at->y() - HALF_MARK, 2 * HALF_MARK, 2 * HALF_MARK), true};
    return {&m_host.viewport, QRectF(m_host.viewport.rect())};
}

TutorialPlace TutorialControls::place(const QJsonObject &action) const {
    const auto control = action["control"_L1].toString();
    if (control == "view"_L1)
        return inView(action);
    if (control == "step"_L1)
        return placeOf(m_host.timeline.button(action["of"_L1].toString()));
    const auto known = m_controls.find(control);
    return known != m_controls.end() && known->second.find ? known->second.find() : TutorialPlace();
}

bool TutorialControls::isActive(const QString &tool) const {
    if (tool.isEmpty())
        return true;
    if (tool == "sketch"_L1)
        return sketch().isPicking();
    if (tool == "rectangle"_L1)
        return sketch().sketch() && sketch().tool() == tool;
    if (const std::map<QString, QString> dialogs{{u"export"_s, u"DLG-EXPORT-01"_s},
                                                 {u"plan-set"_s, u"DLG-WOOD-03"_s},
                                                 {u"new-sheet"_s, u"DLG-DRAW-01"_s},
                                                 {u"drawing-export"_s, u"DLG-EXPORT-03"_s}};
        dialogs.contains(tool))
        return bool(named(dialogs.at(tool)));
    return m_host.tools.active() == tool;
}

bool TutorialControls::isThere(const QJsonObject &action) const {
    const auto tool = action["using"_L1].toString();
    const auto control = action["control"_L1].toString();
    if (!isActive(tool))
        return false;
    // What is done in the model itself needs hands that hold nothing.
    if (tool.isEmpty() && (control == "view"_L1 || control == "step"_L1) &&
        (m_host.workspaces.workspace() != WorkspaceSwitch::Model || sketch().sketch() || !m_host.tools.active().isEmpty()))
        return false;
    return bool(place(action));
}

bool TutorialControls::isAnswered(const QJsonObject &action) const {
    if (action.contains("keys"_L1))
        return false;
    const auto known = m_controls.find(action["control"_L1].toString());
    return known == m_controls.end() || !known->second.isAnswered || known->second.isAnswered(action);
}

TutorialAction TutorialControls::next(const QJsonArray &actions) const {
    // A click on a step rolls the bar there, and what is made then goes in the middle of the part.
    if (m_host.timeline.isRolledBack() && m_host.tools.active().isEmpty() && !sketch().sketch() && !QApplication::activeModalWidget() &&
        actions.first().toObject()["control"_L1] != "step"_L1)
        if (const auto end = named(u"rollToEnd"_s))
            return {tr("Press the arrow to the end in the timeline. Then all steps are in the part again."), end, {}};
    const auto toolOf = [&](qsizetype i) { return actions[i].toObject()["using"_L1].toString(); };
    qsizetype last = actions.size() - 1;
    while (last >= 0 && !isThere(actions[last].toObject()))
        --last;
    if (last < 0)
        return wayBack(actions.first().toObject());
    // The last actions that can be done now belong together when the same tool has them.
    auto first = last;
    while (first > 0 && toolOf(first - 1) == toolOf(last))
        --first;
    auto shown = last;
    for (auto i = first; i <= last; ++i) {
        const auto action = actions[i].toObject();
        if (isThere(action) && !isAnswered(action)) {
            shown = i;
            break;
        }
    }
    // A size with nothing to give it to: the tool was started before the click that belongs to it.
    if (const auto tool = toolOf(shown); actions[shown].toObject().contains("keys"_L1) && (tool == "extrude"_L1 || tool == "edges"_L1 || tool == "shell"_L1) &&
                                         !hasPicks(tool, 1))
        for (auto i = shown; i-- > 0;)
            if (const auto action = actions[i].toObject(); action["control"_L1] == "view"_L1)
                return asked(action);
    return asked(actions[shown].toObject());
}

bool TutorialControls::isTurnedAway(const QJsonObject &action) const {
    const auto point = action["click"_L1].toArray().first().toArray();
    if (action["control"_L1] != "view"_L1 || point.size() != 3 || !m_host.viewport.scene().bounds())
        return false;
    // The sides of the model's box that the point lies on: one that faces the eye is enough.
    const auto back = m_host.viewport.camera().back();
    bool isOnSide = false;
    for (const auto &[share, towards] : {std::pair{point[0].toDouble(), back.x}, std::pair{point[1].toDouble(), back.y}, std::pair{point[2].toDouble(), back.z}}) {
        if (share > 0 && share < 1)
            continue;
        isOnSide = true;
        if ((share <= 0 ? -towards : towards) > FACING)
            return false;
    }
    return isOnSide;
}

TutorialAction TutorialControls::asked(const QJsonObject &action) const {
    if (isTurnedAway(action))
        return {tr("The place to click is on a side that you do not see. Click the corner of the small cube between Front, Right and Top, "
                   "or choose Isometric in the View menu."),
                {&m_host.viewport, QRectF(m_host.viewport.corner().geometry())},
                {}};
    auto at = place(action);
    if (action["control"_L1] == "view"_L1 && at && !at.isPoint)
        return {tr("%1 It lies outside of what you see: choose Zoom to fit in the View menu.").arg(wordsOf(action)), at, action};
    return {wordsOf(action), at, action};
}

/** The first action of the step cannot be done: what is in the way, and how to end it. */
TutorialAction TutorialControls::wayBack(const QJsonObject &first) const {
    if (QApplication::activeModalWidget())
        return {tr("Close the window that is open."), {}, {}};
    if (sketch().sketch())
        return {tr("Press Finish sketch."), named(u"SCR-SKETCH-01.E2"_s), {}};
    if (sketch().isPicking() || !m_host.tools.active().isEmpty())
        return {tr("Press Esc to close the tool that is open."), {}, {}};
    if (m_host.workspaces.workspace() != WorkspaceSwitch::Model)
        return {tr("Open the Model tab."), tab(WorkspaceSwitch::Model), {}};
    if (isToolAway(first)) {
        const auto &view = m_host.viewport;
        return {tr("Click beside the part, or press Esc there. Then nothing is selected, and the toolbar has all its tools again."),
                {&m_host.viewport, QRectF(HALF_MARK, view.height() - 3 * HALF_MARK, 2 * HALF_MARK, 2 * HALF_MARK)},
                {}};
    }
    auto &owner = static_cast<QWidget &>(m_host.owner);
    if (auto *action = m_host.tools.action(first["control"_L1].toString())) {
        for (auto *more : owner.findChildren<QToolButton *>(u"moreTools"_s))
            if (more->isVisible() && more->menu() && more->menu()->actions().contains(action))
                return {tr("%1 It is under More at the end of the toolbar.").arg(wordsOf(first)), placeOf(more), {}};
        // The tools of a set are in the row while its button is chosen.
        const auto id = first["control"_L1].toString();
        for (auto *set : owner.findChildren<QPushButton *>(QRegularExpression(u"^set-"_s))) {
            const auto name = set->objectName().mid(4);
            if (set->isVisible() && !set->isChecked() && m_host.tools.usableTools(name == "model"_L1 ? QString() : name).contains(id))
                return {tr("Choose %1 in the toolbar first.").arg(set->text()), placeOf(set), {}};
        }
    }
    return {wordsOf(first), {}, {}};
}

bool TutorialControls::isToolAway(const QJsonObject &action) const {
    const auto id = action["control"_L1].toString();
    return m_host.tools.action(id) && !m_host.selection.items().empty() && !m_host.tools.whyNot(id).isEmpty();
}

void TutorialControls::freeHands(const QJsonArray &actions) const {
    if (m_host.tools.active().isEmpty() && isToolAway(actions.first().toObject()))
        m_host.selection.clear();
}

void TutorialControls::reveal(const QJsonArray &actions) const {
    const auto first = actions.first().toObject()["control"_L1].toString();
    if (first != "drawing-tab"_L1 && m_host.workspaces.workspace() != WorkspaceSwitch::Model)
        m_host.showModel();
}

void TutorialControls::endTools() const {
    if (sketch().isPicking() || !m_host.tools.active().isEmpty())
        m_host.tools.endActive();
    if (sketch().sketch())
        sketch().finish();
}
