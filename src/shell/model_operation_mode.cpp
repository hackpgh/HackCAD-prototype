#include "model_operation_mode.h"

#include "condition_row.h"
#include "drawing.h"
#include "preview_ghost.h"
#include "project.h"
#include "rebuild_state.h"
#include "region_pick.h"
#include "selection.h"
#include "sketch_command.h"
#include "step_edit.h"
#include "theme.h"
#include "tool_register.h"
#include "viewport.h"

#include <QAbstractSpinBox>
#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QApplication>
#include <QBoxLayout>
#include <QComboBox>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSet>
#include <QTextEdit>
#include <QTimer>
#include <QWidget>

#include <algorithm>
#include <functional>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

/** The IDs of the features of a project, in their order. */
QStringList featureIds(const Project &project) {
    QStringList ids;
    for (const auto &part : project.parts())
        for (const auto &feature : part.features)
            ids << feature.id;
    return ids;
}

/** The condition of a step, from the view `history`; none for Always. */
std::optional<ConditionChoice> conditionOf(const Project &project, const QString &step) {
    const auto view = QJsonDocument::fromJson(project.query(u"history"_s).value_or(QByteArray())).object();
    for (const auto &part : view[QLatin1StringView("parts")].toArray())
        for (const auto &one : part.toObject()[QLatin1StringView("steps")].toArray())
            if (const auto read = one.toObject(); read[QLatin1StringView("id")].toString() == step && read.contains(u"condition"_s)) {
                const auto condition = read[QLatin1StringView("condition")].toObject();
                return ConditionChoice{.parameter = condition[QLatin1StringView("parameter")].toString(),
                                       .value = condition[QLatin1StringView("value")].toBool()};
            }
    return std::nullopt;
}

/** The arguments of set_condition for a feature: Always without a parameter. */
QJsonObject conditionArgs(const QString &feature, const std::optional<ConditionChoice> &condition) {
    QJsonObject args{{u"feature"_s, feature}};
    if (condition) {
        args[u"parameter"_s] = condition->parameter;
        args[u"value"_s] = condition->value;
    }
    return args;
}

} // namespace

ModelOperationMode::ModelOperationMode(const ModeHost &host)
    : m_project(host.project), m_selection(host.selection), m_tools(host.tools), m_viewport(host.viewport),
      m_preview(new PreviewGhost(host.project, this)), m_openProperties(host.openProperties),
      m_hub(host.modes.find<StepEdit>()), m_slow(new QTimer(this)) {
    setParent(&host.owner);
    m_slow->setSingleShot(true);
    m_slow->setInterval(300); // as the line of the rebuild (SCR-MODEL-01 S2)
    connect(m_slow, &QTimer::timeout, this, [this] { m_building->show(); });
    connect(m_preview, &PreviewGhost::changed, this, [this] {
        if (m_on && m_preview->blocks() && m_waiting.isEmpty())
            refuse(m_preview->reason()); // the red ghost says why in one line (C6)
        else if (m_on && m_preview->isCurrent() && !m_preview->isFailed())
            refuse({});
        m_viewport.update();
    });
}

ModelOperationMode::~ModelOperationMode() = default;

void ModelOperationMode::setUp(const QString &tool, QWidget &panel, const ModeHost &host) {
    m_panel = &panel;
    host.properties.insertWidget(host.properties.count() - 1, &panel, 1);
    panel.hide();
    // The Condition row is the last row of every panel, before OK and Cancel (R-PRM-013 C1).
    m_condition = new ConditionRow(m_project, &panel);
    m_building = new QLabel(tr("Building the step…"), &panel);
    m_building->setObjectName(QStringLiteral("stepBuilding"));
    m_building->hide();
    if (auto *layout = qobject_cast<QBoxLayout *>(panel.layout()))
        for (QWidget *row : {static_cast<QWidget *>(m_building), static_cast<QWidget *>(m_condition)})
            layout->insertWidget(std::max(0, int(layout->count()) - 1), row);
    connect(m_condition, &ConditionRow::changed, this, &ModelOperationMode::conditionChanged);
    m_tools.build(tool, [this] { start(); }, [this] { end(); }, this);
    m_viewport.addLayer(*this, Rank::ModelTool);
    m_viewport.keep(*this);
    // The panels over the view close when the window becomes narrow or wide: the fields come back over the view if they are in use.
    host.onNarrowChanged([this] {
        m_opened = false;
        show();
    });
    connect(&m_project, &Project::bodiesChanged, this, &ModelOperationMode::rebuilt);
    connect(&m_project, &Project::featuresChanged, this, [this] {
        if (m_on)
            readSketches();
    });
}

void ModelOperationMode::alsoBuild(const QString &tool) {
    m_tools.build(tool, [this] { start(); }, [this] { end(); }, this);
}

QString ModelOperationMode::partOf(const QString &body) const {
    for (const auto &part : m_project.parts())
        for (const auto &feature : part.features)
            if (feature.id == body)
                return part.id;
    return {};
}

void ModelOperationMode::start() {
    m_on = true;
    m_waiting.clear();
    m_conditionGroup = newId();
    m_conditionSent = m_conditionKept = false;
    m_loadedCondition.reset();
    m_condition->showCondition(std::nullopt, {});
    begin();
}

void ModelOperationMode::end() {
    m_on = false;
    stopWaiting();
    delete std::exchange(m_question, nullptr);
    if (!m_edited.isEmpty() && std::exchange(m_conditionSent, false) && !m_conditionKept)
        m_project.undo(); // Cancel: the condition that was tried goes back
    if (!std::exchange(m_edited, {}).isEmpty() && m_hub)
        m_hub->closed();
    if (m_opened)
        m_openProperties(false);
    m_opened = false;
    m_panel->hide();
    m_preview->clear();
    forget();
    m_viewport.update();
    announce();
}

std::optional<QJsonObject> ModelOperationMode::faceName(const render::Item &face, QString *why, bool flat) const {
    const auto answer = nameOfFace(m_project, face, why);
    if (answer.isEmpty())
        return {};
    if (flat && !answer[QLatin1String("flat")].toBool()) {
        *why = tr("This face is not flat. Click a flat one");
        return {};
    }
    return answer[QLatin1String("face")].toObject();
}

std::optional<ModelOperationMode::Under> ModelOperationMode::faceUnder(const render::Item &face, const render::Vec3 &at) {
    QString why;
    const auto name = faceName(face, &why, false);
    refuse(why);
    if (!name)
        return {};
    return Under{*name, flatNormal(m_viewport.scene(), face) ? std::nullopt : std::optional(at)};
}

bool ModelOperationMode::openOver(bool picked) {
    // In a narrow window the fields are behind the rail: they come over the view once something is picked.
    if (!picked || !m_openProperties(true))
        return picked && keysAreFree();
    m_opened = true;
    return true;
}

/** Whether no field has the keyboard, neither one of the panel nor one elsewhere that somebody types in. */
bool ModelOperationMode::keysAreFree() const {
    const auto *focus = QApplication::focusWidget();
    if (!focus)
        return true;
    return !m_panel->isAncestorOf(focus) && focus->window() == m_panel->window() && !qobject_cast<const QLineEdit *>(focus) &&
           !qobject_cast<const QAbstractSpinBox *>(focus) && !qobject_cast<const QComboBox *>(focus) && !qobject_cast<const QTextEdit *>(focus);
}

bool ModelOperationMode::clickBody(const QPointF &at) {
    if (!isOn())
        return false;
    if (const auto hit = faceAt(m_viewport, at))
        useBody(QString::fromStdString(hit->item.body));
    show();
    return true;
}

void ModelOperationMode::commit() {
    if (!m_edited.isEmpty()) {
        change();
        return;
    }
    if (!mayAdd() || !readFields())
        return;
    const auto step = wanted();
    if (!step)
        return;
    if (m_preview->blocks()) { // Enter does nothing while the ghost is red (C6)
        refuse(m_preview->reason());
        return;
    }
    const auto before = featureIds(m_project);
    const auto &condition = m_condition->chosen();
    const auto group = condition ? newId() : QString(); // the step and its condition are one step of undo
    if (!run(step->type, step->args, group))
        return;
    QStringList added; // more than one for a tool that repeats its step, as Joinery does; in the order of the history
    for (const auto &id : featureIds(m_project))
        if (!before.contains(id))
            added << id;
    for (const auto &id : std::as_const(added)) {
        if (condition && !run(u"set_condition"_s, conditionArgs(id, condition), group)) {
            const auto reason = m_project.problem();
            m_project.undo();
            refuse(reason);
            return;
        }
    }
    waitFor(added.value(0));
}

/** The command the panel shows, or none with the reason in the panel. */
std::optional<ModelOperationMode::Command> ModelOperationMode::wanted() {
    QString why;
    auto step = command(&why);
    if (!step)
        refuse(why);
    return step;
}

/** Runs a command on the project; the project's reason goes into the panel when it refuses. */
bool ModelOperationMode::run(const QString &type, const QJsonObject &args, const QString &group) {
    if (!m_project.execute(commandText(type, args, group))) {
        refuse(m_project.problem());
        return false;
    }
    refuse({});
    return true;
}

/** Waits for the rebuild to tell whether the step could be built. */
void ModelOperationMode::waitFor(const QString &step) {
    m_waiting = step;
    m_slow->start();
    if (!m_project.rebuild().isRunning)
        rebuilt();
}

/** The step is built, or the tool ends: nothing more to say about it. */
void ModelOperationMode::stopWaiting() {
    m_slow->stop();
    m_building->hide();
}

void ModelOperationMode::preview() {
    if (!m_on || !m_waiting.isEmpty() || !m_edited.isEmpty()) // a step opened again shows in the model itself
        return;
    const auto step = command(nullptr);
    if (step)
        m_condition->setPart(step->args[QLatin1StringView("part")].toString());
    if (step && !m_condition->isMet()) { // it would be off: the model stays as it is (R-PRM-013 C3)
        m_preview->clear();
        m_viewport.update();
    } else if (step)
        m_preview->request(step->type, step->args);
    else if (m_preview->body() || m_preview->isFailed())
        m_preview->clear();
}

std::optional<bool> ModelOperationMode::hasOwnPick(const QString &what) const {
    return what == "picked"_L1 ? std::optional(!hintIsNeeded()) : std::nullopt;
}

void ModelOperationMode::setConditionPart(const QString &part) { m_condition->setPart(part); }

bool ModelOperationMode::conditionIsMet() const { return m_condition->isMet(); }

void ModelOperationMode::drawGhost(render::View &view, const ViewColours &colours) const {
    if (m_on && m_waiting.isEmpty())
        m_preview->draw(view, colours);
}

/** Adds the ghost and finds the body it is drawn on. */
const render::Body *ModelOperationMode::drawGhostOn(render::View &view, const ViewColours &colours, const QString &body) const {
    if (!m_on)
        return nullptr;
    drawGhost(view, colours);
    return m_viewport.scene().find(body.toStdString());
}

bool ModelOperationMode::drawOnFace(render::View &view, const ViewColours &colours, const std::optional<render::Item> &face) const {
    if (!m_on)
        return false;
    view.selected.clear();
    if (face)
        view.selected.push_back(*face);
    drawGhost(view, colours);
    return true;
}

bool ModelOperationMode::lacks(const QString &missing, QString *why) {
    if (missing.isEmpty())
        return false;
    if (why)
        *why = missing;
    return true;
}

/** Adds the outlines of a tool: the picks in the accent colour, and the place where the ghost failed in red. */
void ModelOperationMode::drawOutlines(render::View &view, const ViewColours &colours, render::Drawing &picked, render::Drawing &failed,
                                      double failedWidth) const {
    const auto colour = [](const QColor &c) { return render::Colour{c.redF(), c.greenF(), c.blueF(), 1}; };
    if (auto lines = picked.body())
        view.layers.push_back({.body = std::move(lines), .fill = {}, .line = colour(colours.accent), .width = 3, .over = true});
    if (auto lines = failed.body())
        view.layers.push_back({.body = std::move(lines), .fill = {}, .line = colour(colours.ghostFailed), .width = failedWidth, .over = true});
}

/** Opens the properties over a narrow window when something is picked, renews the ghost, announces and paints. */
void ModelOperationMode::present(bool picked, const std::function<void()> &enter) {
    if (openOver(picked))
        enter();
    preview();
    announce();
    m_viewport.update();
}

/** After a rebuild: the step that was added is taken back when it could not be built, and kept otherwise. */
void ModelOperationMode::rebuilt() {
    if (m_waiting.isEmpty() || m_project.rebuild().isRunning)
        return;
    const auto step = std::exchange(m_waiting, {});
    stopWaiting();
    const auto state = readRebuildState(m_project.query(QStringLiteral("rebuild")).value_or(QByteArray()));
    const auto found = std::ranges::find(state.toFix, step, &StepToFix::id);
    if (found != state.toFix.end() && found->failed) {
        const auto reason = (found->reason + u' ' + found->advice).trimmed();
        if (!m_edited.isEmpty()) {
            notChanged(step, reason.isEmpty() ? tr("This step cannot be built.") : reason);
            return;
        }
        m_project.undo();
        notBuilt(reason.isEmpty() ? tr("This step cannot be built.") : reason);
        return;
    }
    finish(step);
}

/** The step could be built: says so, ends the tool and selects the step. */
void ModelOperationMode::finish(const QString &step) {
    QString name = step;
    for (const auto &part : m_project.parts())
        for (const auto &feature : part.features)
            if (feature.id == step)
                name = feature.name;
    if (m_edited.isEmpty())
        added(step);
    m_conditionKept = true;
    m_said = m_edited.isEmpty() ? saying(name) : tr("%1 changed").arg(name);
    QAccessibleAnnouncementEvent event(&m_viewport, m_said);
    QAccessible::updateAccessibility(&event);
    m_tools.endActive();
    m_selection.set({render::Item{.body = step.toStdString(), .kind = render::Kind::body, .number = 0}});
}

void ModelOperationMode::opens(const QString &type, const QString &tool) {
    if (m_hub)
        m_hub->offer(type, [this, type, tool](const QString &step) { return editStep(step, type, tool); });
}

bool ModelOperationMode::editStep(const QString &step, const QString &type, const QString &tool) {
    const auto text = m_project.query(QStringLiteral("step_settings"), QJsonDocument(QJsonObject{{u"feature"_s, step}}).toJson());
    const auto read = QJsonDocument::fromJson(text.value_or(QByteArray())).object();
    if (read[QLatin1String("type")].toString() != type)
        return false;
    if (!m_tools.active().isEmpty())
        m_tools.endActive();
    m_selection.clear();
    m_edited = step;
    m_editType = type;
    m_tools.start(tool);
    if (!m_on || !load(read)) {
        if (m_on)
            m_tools.endActive();
        m_edited.clear();
        return false;
    }
    m_loadedCondition = conditionOf(m_project, step);
    m_condition->showCondition(m_loadedCondition, partOf(step));
    const auto shown = command(nullptr);
    m_loaded = shown ? shown->args : QJsonObject();
    m_loaded.remove(u"part"_s);
    refuse({});
    if (m_hub)
        m_hub->opened(step, [this] { commit(); });
    return true;
}

/** OK or Back to latest on a step opened again: it gets what the panel shows, as one change (R-HIST-013 C3, C6); nothing changed ends it. */
void ModelOperationMode::change() {
    if (!m_on || !m_waiting.isEmpty() || m_question || !readFields())
        return;
    const auto step = wanted();
    if (!step)
        return;
    if (step->type != u"add_"_s + m_editType) {
        refuse(tr("A step opened again stays what it is"));
        return;
    }
    auto settings = step->args;
    settings.remove(u"part"_s);
    if (settings == m_loaded) { // the condition alone, or nothing, changed
        m_conditionKept = true;
        m_tools.endActive();
        return;
    }
    const QJsonObject args{{u"feature"_s, m_edited}, {u"type"_s, m_editType}, {u"settings"_s, settings}};
    if (run(QStringLiteral("replace_step"), args, m_conditionGroup))
        waitFor(m_edited);
}

/**
 * The step opened again cannot be built with the change: Keep leaves it red and shows the last model that was built, Discard takes the
 * change back, and Cancel too but leaves the panel open with the reason (R-HIST-013 C4).
 */
void ModelOperationMode::notChanged(const QString &step, const QString &reason) {
    QString name = step;
    for (const auto &part : m_project.parts())
        for (const auto &feature : part.features)
            if (feature.id == step)
                name = feature.name;
    m_question = new QMessageBox(QMessageBox::Question, tr("Keep the changes?"), tr("Keep the changes to %1?").arg(name),
                                 QMessageBox::NoButton, m_panel->window());
    m_question->setObjectName(QStringLiteral("keepChanges"));
    m_question->setInformativeText(reason);
    auto *keep = m_question->addButton(tr("Keep"), QMessageBox::AcceptRole);
    keep->setObjectName(QStringLiteral("keep"));
    auto *discard = m_question->addButton(tr("Discard"), QMessageBox::DestructiveRole);
    discard->setObjectName(QStringLiteral("discard"));
    auto *cancel = m_question->addButton(QMessageBox::Cancel);
    cancel->setObjectName(QStringLiteral("cancel"));
    m_question->setDefaultButton(cancel);
    m_question->setEscapeButton(cancel);
    connect(m_question, &QMessageBox::finished, this, [this, keep, discard, reason] {
        const auto *chosen = m_question->clickedButton();
        m_question->deleteLater();
        m_question = nullptr;
        if (chosen == keep) {
            m_conditionKept = true;
            m_tools.endActive(); // the step stays red, and the last model that was built shows
        } else if (chosen == discard) {
            m_project.undo(); // the settings and the condition, which are one step of undo
            m_conditionSent = false;
            m_tools.endActive();
        } else {
            m_project.undo();
            m_conditionSent = false;
            if (conditionDiffers()) // the panel still shows the condition that was picked, and so does the model
                conditionChanged();
            notBuilt(reason);
        }
    });
    m_question->open();
}

/** Another condition was picked: a step opened again gets it at once, which shows in the model; a new one shows its ghost or none. */
void ModelOperationMode::conditionChanged() {
    if (!m_on)
        return;
    if (m_edited.isEmpty()) {
        preview();
        return;
    }
    if (!m_waiting.isEmpty() || m_question)
        return;
    if (!m_conditionSent && !conditionDiffers())
        return;
    if (run(u"set_condition"_s, conditionArgs(m_edited, m_condition->chosen()), m_conditionGroup))
        m_conditionSent = true;
}

bool ModelOperationMode::conditionDiffers() const { return m_condition->chosen() != m_loadedCondition; }

std::optional<QString> ModelOperationMode::properties() const {
    if (!m_on)
        return {};
    return QString();
}

void ModelOperationMode::projectStarted() {
    if (m_on)
        m_tools.endActive();
}

void ModelOperationMode::workspaceLeft() {
    if (m_on)
        m_tools.endActive();
}
