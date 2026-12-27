#include "joint_mode.h"

#include "drawing.h"
#include "interface_scale.h"
#include "longer_parts.h"
#include "place_beside.h"
#include "project.h"
#include "region_pick.h"
#include "render_image.h"
#include "renderer.h"
#include "selection.h"
#include "stock_cuts.h"
#include "theme.h"
#include "tool_register.h"
#include "viewport.h"

#include <QBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QKeyEvent>

#include <array>
#include <cstddef>
#include <optional>
#include <tuple>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

render::Colour colour(const QColor &c, float alpha) { return {c.redF(), c.greenF(), c.blueF(), alpha}; }

} // namespace

JointMode::JointMode(const ModeHost &host, LongerParts &longer)
    : ModelOperationMode(host), m_longer(longer), m_panel(new JointPanel(host.project, host.properties.parentWidget())),
      m_reader(host.project, u"joint_preview"_s, [this](const QJsonObject &answer) { take(answer); }) {
    setUp(u"joinery"_s, *m_panel, host);
    opens(u"joint"_s, u"joinery"_s); // R-HIST-013
    connect(m_panel, &JointPanel::accepted, this, [this] {
        if (isOn() && !isCurrent()) {
            m_commits = m_panel->read();
            return;
        }
        commit();
    });
    connect(m_panel, &JointPanel::cancelled, this, [this] { m_tools.endActive(); });
    connect(m_panel, &JointPanel::edited, this, &JointMode::ask);
    connect(m_panel, &JointPanel::clearWanted, this, [this] {
        if (!edited().isEmpty())
            return;
        m_picked.clear();
        m_swapped = false;
        show();
    });
    connect(m_panel, &JointPanel::swapWanted, this, [this] {
        std::swap(m_first, m_second);
        m_swapped = true;
        ask();
    });
    connect(&m_project, &Project::bodiesChanged, this, [this] {
        if (isOn() && std::exchange(m_retry, false))
            ask();
    });
    join(host.modes);
}

JointMode::~JointMode() = default;

void JointMode::begin() {
    m_panel->reset();
    m_picked.clear();
    m_first.clear();
    m_second.clear();
    m_group.clear();
    m_answer = {};
    m_ghost = {};
    m_swapped = m_retry = m_commits = false;
    m_before = joints();
    m_panel->nameParts(true);
    m_panel->show();
    for (const auto &item : m_selection.items())
        if (const auto body = QString::fromStdString(item.body); !m_picked.contains(body) && !partOf(body).isEmpty())
            m_picked << body;
    show();
}

void JointMode::forget() {
    m_reader.cancel();
    m_panel->nameParts(false);
    m_answer = {};
    m_ghost = {};
    m_sizes.clear();
    m_labels.clear();
    m_retry = m_commits = false;
}

bool JointMode::load(const QJsonObject &step) {
    const auto settings = step["settings"_L1].toObject();
    m_panel->load(settings, step["formulas"_L1].toObject());
    m_first = settings["first"_L1].toString();
    m_second = settings["second"_L1].toString();
    m_group = settings["group"_L1].toString();
    m_picked = {m_first, m_second};
    m_swapped = true;
    show();
    return true;
}

/** A third part takes the place of the second. */
void JointMode::useBody(const QString &body) {
    if (body.isEmpty() || !edited().isEmpty() || (m_picked.contains(body) && m_picked.size() <= 2))
        return;
    if (m_picked.size() > 1)
        m_picked = {m_picked.first(), body};
    else
        m_picked << body;
    m_swapped = false;
}

bool JointMode::click(const QPointF &at) {
    if (!isOn())
        return false;
    if (const auto hit = faceAt(m_viewport, at))
        useBody(QString::fromStdString(hit->item.body));
    show();
    return true;
}

/** I4: Enter in the view does what it does in the panel, as parts that were selected first need no other touch of the panel. */
bool JointMode::key(QKeyEvent &event) {
    if (!isOn() || m_picked.size() < 2 || (event.key() != Qt::Key_Return && event.key() != Qt::Key_Enter) || event.modifiers() & ~Qt::KeypadModifier)
        return ModelOperationMode::key(event);
    if (event.type() == QEvent::ShortcutOverride)
        event.accept();
    else if (event.type() == QEvent::KeyPress && !event.isAutoRepeat())
        emit m_panel->accepted();
    return true;
}

void JointMode::show() {
    if (!isOn())
        return;
    present(m_picked.size() > 1, [this] { m_panel->enter(); });
    ask();
}

/** Asks what the joint would do; without two parts there is nothing to ask. */
void JointMode::ask() {
    if (!isOn())
        return;
    setConditionPart(partOf(m_picked.isEmpty() ? QString() : m_picked.last()));
    m_retry = false;
    if (m_picked.size() < 2) {
        m_reader.cancel();
        take({});
        return;
    }
    auto args = m_panel->arguments();
    if (m_swapped) {
        args.insert(u"first"_s, m_first);
        args.insert(u"second"_s, m_second);
    } else {
        args.insert(u"parts"_s, QJsonArray::fromStringList(m_picked));
    }
    if (!edited().isEmpty())
        args.insert(u"feature"_s, edited());
    if (!m_group.isEmpty())
        args.insert(u"group"_s, m_group);
    m_retry = !m_reader.read(args);
}

void JointMode::take(const QJsonObject &answer) {
    if (!isOn())
        return;
    m_answer = answer;
    if (!m_swapped) {
        m_first = answer["first"_L1].toString();
        m_second = answer["second"_L1].toString();
    }
    m_panel->showPreview(answer);
    const auto problem = answer["problem"_L1].toString();
    refuse(problem);
    m_panel->warn(answer["check"_L1].toString());
    m_panel->setAcceptable(problem.isEmpty() && !m_first.isEmpty() && !m_second.isEmpty());
    m_ghost = jointGhost(answer["pieces"_L1].toArray());
    m_sizes = m_ghost.added || m_ghost.removed ? m_panel->viewSizes() : QStringList();
    m_labels.clear();
    announce();
    m_viewport.update();
    if (std::exchange(m_commits, false))
        commit();
}

void JointMode::draw(render::View &view, const ViewColours &colours) {
    if (!isOn())
        return;
    const bool apart = m_picked.size() > 1 && !m_answer.isEmpty() && m_first.isEmpty(); // S3
    const bool failed = !m_answer.value("problem"_L1).toString().isEmpty();
    render::Drawing lines(render::Plane{});
    for (const auto &body : m_first.isEmpty() ? m_picked : QStringList{m_first, m_second})
        if (const auto *shape = m_viewport.scene().find(body.toStdString()))
            for (const auto &piece : shape->segments)
                lines.line_in_space({{piece.from[0], piece.from[1], piece.from[2]}, {piece.to[0], piece.to[1], piece.to[2]}});
    if (auto outline = lines.body())
        view.layers.push_back({.body = std::move(outline), .fill = {}, .line = colour(apart ? colours.ghostCheck : colours.accent, 1), .width = apart ? 3.0 : 2.0, .over = true});
    if (!conditionIsMet())
        return; // it would be off: the parts stay as they are (R-PRM-013 C3)
    const auto &tint = failed ? colours.ghostFailed : m_panel->warning().isEmpty() ? colours.ghost : colours.ghostCheck;
    for (const auto &[faces, edges, alpha] : {std::tuple{m_ghost.removed, m_ghost.removedEdges, 0.18F}, std::tuple{m_ghost.added, m_ghost.addedEdges, 0.4F}}) {
        if (faces) // inside the parts, so it is seen through them
            view.layers.push_back({.body = faces, .fill = colour(tint, alpha), .line = {}, .width = 1, .over = true, .through = true});
        if (edges)
            view.layers.push_back({.body = edges, .fill = {}, .line = colour(tint, 1), .width = 1.5, .over = true});
    }
    drawSizes(view);
}

/** The two sizes that matter most, one under the other beside the first joint. */
void JointMode::drawSizes(render::View &view) {
    if (m_sizes.isEmpty())
        return;
    const double ratio = m_viewport.devicePixelRatio();
    if (ratio != m_ratio || m_labels.empty()) {
        m_ratio = ratio;
        m_labels.clear();
        for (const auto &words : std::as_const(m_sizes))
            m_labels.push_back(renderImage(valuePicture(words, false, ratio)));
    }
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    const auto seen = view.camera.project(m_ghost.at, size);
    if ((view.camera.perspective && seen.depth <= 0) || !isInside(seen.at, size))
        return;
    const auto over = lyingOver(m_viewport, ratio);
    double y = (seen.at.y + scaled(28.0)) * ratio;
    for (const auto &label : m_labels) {
        const std::array places{render::Vec2{(seen.at.x + scaled(36.0)) * ratio + label->width / 2.0, y + label->height / 2.0}};
        addLabel(view, label, places, {size.width * ratio, size.height * ratio}, over);
        y += label->height + scaled(3.0) * ratio;
    }
}

std::optional<QString> JointMode::hint() const {
    if (!isOn())
        return {};
    if (m_picked.isEmpty())
        return tr("Pick two parts that meet"); // S1
    if (m_picked.size() < 2)
        return tr("Now click the part that meets it");
    if (m_panel->isAcceptable())
        return tr("Pick another joint or type the sizes · Enter makes the joint");
    return tr("Click a part that meets the first one");
}

bool JointMode::hintIsNeeded() const { return isOn() && m_picked.size() < 2; }

bool JointMode::readFields() { return m_panel->read(); }

std::optional<ModelOperationMode::Command> JointMode::command(QString *why) const {
    // The ghost of this tool is its own: the base asks with no `why` for one of the step.
    if (!why && edited().isEmpty())
        return std::nullopt;
    if (lacks(m_first.isEmpty() || m_second.isEmpty() || m_panel->kind().isEmpty() ? tr("Pick two parts that meet") : QString(), why))
        return std::nullopt;
    auto args = m_panel->arguments();
    args.insert(u"kind"_s, m_panel->kind());
    args.insert(u"first"_s, m_first);
    args.insert(u"second"_s, m_second);
    if (!m_group.isEmpty())
        args.insert(u"group"_s, m_group);
    return Command{.type = u"add_joint"_s, .args = args};
}

void JointMode::refuse(const QString &reason) { m_panel->refuse(reason); }

QStringList JointMode::joints() const {
    QStringList all;
    for (const auto &one : QJsonDocument::fromJson(m_project.query(u"joints"_s).value_or(QByteArray())).object()["joints"_L1].toArray())
        all << one["feature"_L1].toString();
    return all;
}

/** The joints that are there now and were not before. */
void JointMode::added(const QString & /*step*/) {
    auto now = joints();
    now.removeIf([this](const QString &one) { return m_before.contains(one); });
    m_longer.tell(now);
}

/** A1: the line of E5. */
QString JointMode::saying(const QString &name) const { return m_longer.words().isEmpty() ? tr("%1 added").arg(name) : tr("%1 added").arg(m_longer.words()); }
