#include "see_through.h"

#include "assembly_mode.h"
#include "assembly_scene.h"
#include "assembly_work.h"
#include "cards.h"
#include "interface_scale.h"
#include "project.h"
#include "screen_part.h"
#include "selection.h"
#include "status_block.h"
#include "translations.h"
#include "viewport.h"
#include "workspace_tabs.h"

#include <QLabel>
#include <QVBoxLayout>

#include <algorithm>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace {

/** The most parts that the list names. */
constexpr int NAMES = 12;

/** Whether two searches would look at the same. What was found before is no reason for another. */
bool isSame(const render::Behind &a, const render::Behind &b) {
    return a.camera == b.camera && a.size == b.size && a.scale == b.scale && a.selected == b.selected;
}

} // namespace

SeeThrough::SeeThrough(const ModeHost &host, StatusBlock &block)
    : m_project(host.project), m_selection(host.selection), m_view(host.viewport), m_modes(host.modes), m_workspaces(host.workspaces), m_block(block),
      m_sentence(new QLabel), m_names(new QLabel),
      m_job(&SeeThrough::find, [this](const Wanted &) { return wanted().has_value(); },
            [this](const Wanted &wanted, const std::set<std::string> &found) { take(wanted, found); }) {
    nameScreenPart(*this, QLatin1StringView("SCR-SHELL-08.E5"), tr("See-through"));
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 4);
    m_sentence->setObjectName(QStringLiteral("seeThroughSentence"));
    m_sentence->setWordWrap(true);
    m_names->setObjectName(QStringLiteral("seeThroughNames"));
    m_names->setWordWrap(true);
    m_names->setTextFormat(Qt::PlainText);
    makeQuiet(*m_names, true);
    showsWordsFrom(*m_names, WordsFrom::data);
    for (QWidget *each : {boldLabel(tr("See-through")), m_sentence, m_names})
        layout->addWidget(each);
    // After the view, which paints, and never while it does
    connect(&m_view, &Viewport::drawn, this, &SeeThrough::look, Qt::QueuedConnection);
    connect(&m_selection, &Selection::changed, this, &SeeThrough::look);
    connect(&m_workspaces, &WorkspaceSwitch::shown, this, &SeeThrough::look);
    block.add(*this, {[this] {
        return QList<StatusBlock::Count>{{count(), tr("%1 see-through").arg(count()), tr("Parts in front are see-through: %1").arg(count())}};
    }, this});
}

/** What the view shows, when anything in it may be see-through. */
std::optional<render::Behind> SeeThrough::wanted() const {
    const auto workspace = m_workspaces.workspace();
    const auto display = m_view.display();
    if ((workspace != WorkspaceSwitch::Model && workspace != WorkspaceSwitch::Assembly) ||
        (display != render::Display::shaded && display != render::Display::shaded_edges))
        return std::nullopt;
    render::Behind behind{.camera = m_view.camera(), .size = m_view.pixelSize(), .scale = m_view.devicePixelRatio() * interfaceScale(),
                          .selected = {}, .before = m_view.inFront()};
    for (const auto &item : m_selection.items())
        if (m_view.scene().find(item.body))
            behind.selected.insert(item.body);
    return behind.selected.empty() ? std::nullopt : std::optional(std::move(behind));
}

/** Looks for the parts in front of the selection, when the view shows something else than the last time; one search after the other. */
void SeeThrough::look() {
    auto behind = wanted();
    if (!behind) {
        m_job.cancel();
        m_last.reset();
        return tell({});
    }
    const auto &scene = m_view.scene();
    const bool isOther = m_last && m_last->behind.selected != behind->selected; // its result is of no use, nor is what was found for it
    if (m_job.isRunning() && !isOther)
        return; // take() comes back here
    if (m_last && isSame(m_last->behind, *behind) && m_last->scene.bodies() == scene.bodies() && m_last->scene.cut() == scene.cut())
        return;
    if (isOther)
        behind->before.clear();
    static_cast<void>(scene.slice()); // here, as the copy is read on another thread
    m_last = {.scene = scene, .behind = std::move(*behind)};
    m_job.start(*m_last);
}

/** On the thread of the job. */
std::set<std::string> SeeThrough::find(const Wanted &wanted, const JobToken &token) {
    return render::find_in_front(wanted.scene, wanted.behind, &token.flag());
}

/** Takes what was found, and looks again when the view has moved on meanwhile. */
void SeeThrough::take(const Wanted &wanted, const std::set<std::string> &found) {
    std::set<QString> paths, selected;
    for (const auto &id : wanted.behind.selected)
        selected.insert(assembly_scene::pathOf(id));
    for (const auto &id : found)
        if (const auto path = assembly_scene::pathOf(id); !selected.contains(path))
            paths.insert(path);
    std::vector<std::string> bodies; // an instance as a whole
    if (!paths.empty())
        for (const auto &one : wanted.scene.bodies())
            if (paths.contains(assembly_scene::pathOf(one.first)))
                bodies.push_back(one.first);
    tell(bodies);
    look();
}

/** Lets the view draw these see-through, and says so. */
void SeeThrough::tell(const std::vector<std::string> &bodies) {
    m_view.setInFront({bodies.begin(), bodies.end()});
    QStringList parts, names;
    for (const auto &body : bodies)
        if (const auto path = assembly_scene::pathOf(body); !parts.contains(path)) {
            parts << path;
            if (names.size() < NAMES)
                names << nameOf(body);
        }
    if (parts == m_parts)
        return;
    m_parts = std::move(parts);
    if (!m_parts.isEmpty()) {
        m_sentence->setText(tr("Parts in front are see-through: %1").arg(count()));
        if (const auto more = count() - names.size(); more > 0)
            names << tr("%1 more").arg(more);
        m_names->setText(names.join(QStringLiteral(", ")));
    }
    m_block.refresh();
}

/** What the member calls a body: the name of its instance, or of its part with that of its step when the part has several bodies. */
QString SeeThrough::nameOf(const std::string &body) const {
    if (m_workspaces.workspace() == WorkspaceSwitch::Assembly) {
        const auto *assembly = m_modes.find<AssemblyMode>();
        const auto *one = assembly ? assembly->work().list().instance(assembly_scene::pathOf(body)) : nullptr;
        return one ? one->name : QString();
    }
    const auto id = QString::fromStdString(body);
    for (const auto &part : m_project.parts()) {
        const auto step = std::ranges::find_if(part.features, [&](const Project::Feature &feature) { return feature.id == id; });
        if (step == part.features.end())
            continue;
        const auto bodies = std::ranges::count_if(part.features, [&](const Project::Feature &feature) {
            return m_view.scene().find(feature.id.toStdString()) != nullptr;
        });
        return bodies > 1 && !step->name.isEmpty() ? tr("%1, %2", "a part, one of its bodies").arg(part.name, step->name) : part.name;
    }
    return id;
}
