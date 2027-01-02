#include "motion_hints.h"

#include "assembly_mode.h"
#include "assembly_work.h"
#include "guided_help.h"
#include "help_topic.h"
#include "motion_picture.h"
#include "project.h"
#include "selection.h"
#include "settings.h"
#include "tool_register.h"
#include "viewport.h"
#include "workspace_tabs.h"

#include <QBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>
#include <optional>

using namespace Qt::StringLiterals;

MotionHints::MotionHints(const ModeHost &host)
    : QObject(&host.owner), m_host(host), m_picture(new MotionPicture([&view = host.viewport] { return view.wantsNoMotion(); })) {
    m_picture->hide();
    host.hintRow.insertWidget(0, m_picture);
    connect(&host.project, &Project::executed, this, [this](const QByteArray &command, bool isDone) {
        if (!isDone)
            return;
        const auto type = QJsonDocument::fromJson(command).object()["type"_L1].toString();
        const bool isKit = (type == "insert_part"_L1 || type == "insert_instance"_L1) && command.contains(KIT);
        m_made = isKit ? QString(SPACER) : type == "add_idler_end"_L1 ? QString(BELT) : QString();
        announce();
    });
    const auto forget = [this] {
        m_made.clear();
        announce();
    };
    connect(&host.project, &Project::undone, this, forget);
    connect(&host.project, &Project::opened, this, forget);
    connect(&host.workspaces, &WorkspaceSwitch::shown, this, forget);
    connect(&host.project, &Project::changed, this, &MotionHints::read);
    connect(&host.tools, &ToolRegister::activeChanged, this, [this, forget] {
        if (!m_host.tools.active().isEmpty())
            forget();
    });
    read();
    join(host.modes);
}

MotionHints::~MotionHints() { delete m_picture; }

/** Looks up which features are such parts, after each change of the project. */
void MotionHints::read() {
    m_kits.clear();
    m_kitParts.clear();
    m_idlers.clear();
    for (const auto &part : m_host.project.parts())
        for (const auto &feature : part.features)
            if (feature.type == "idler_end"_L1)
                m_idlers << feature.id;
    if (const auto view = m_host.project.query(u"inserted_parts"_s))
        for (const auto &value : QJsonDocument::fromJson(*view).object()["parts"_L1].toArray())
            if (const auto one = value.toObject(); one["part"_L1].toString() == QLatin1StringView(KIT)) {
                m_kits << one["feature"_L1].toString();
                const auto in = one["in"_L1].toString();
                const auto &parts = m_host.project.parts();
                const auto part = std::ranges::find(parts, in, &Project::Part::id);
                if (part != parts.end() && part->features.size() == 1)
                    m_kitParts << in;
            }
}

/** Whether a face is one that an idler end made or cut through: its slot and the two faces with its ends, not the rim of the plate. */
bool MotionHints::isOfSlot(const render::Item &face) const {
    if (m_idlers.isEmpty() || face.kind != render::Kind::face)
        return false;
    const QJsonObject args{{u"body"_s, QString::fromStdString(face.body)}, {u"face"_s, double(face.number)}};
    const auto view = m_host.project.query(u"face_steps"_s, QJsonDocument(args).toJson()).value_or(QByteArray());
    return std::ranges::any_of(QJsonDocument::fromJson(view).object()["steps"_L1].toArray(), [&](const QJsonValue &step) {
        return m_idlers.contains(step["id"_L1].toString()) && step["faces"_L1].toArray().contains(double(face.number));
    });
}

/** What the hint is about: what is selected, or what was just made while nothing is; empty for neither. */
QString MotionHints::subject() const {
    if (m_host.workspaces.workspace() == WorkspaceSwitch::Assembly) {
        const auto *assembly = m_host.modes.find<AssemblyMode>();
        if (!assembly || !assembly->isOpen() || assembly->work().chosen().isEmpty())
            return m_made;
        const auto *one = assembly->work().list().instance(assembly->work().chosen().last());
        return one && m_kitParts.contains(one->source) ? QString(SPACER) : QString();
    }
    const auto &items = m_host.selection.items();
    if (items.empty())
        return m_made;
    const auto isIn = [&](const QSet<QString> &features) {
        return std::ranges::all_of(items, [&](const auto &item) { return features.contains(QString::fromStdString(item.body)); });
    };
    if (isIn(m_kits))
        return SPACER;
    const bool isSlot = isIn(m_idlers) || std::ranges::all_of(items, [this](const auto &item) { return isOfSlot(item); });
    return isSlot ? QString(BELT) : QString();
}

/** Whether there is something to say, and nobody has more to say than usual. */
bool MotionHints::isOffered() const {
    const auto workspace = m_host.workspaces.workspace();
    if (subject().isEmpty() || !m_host.settings.isGuided() || !m_host.tools.active().isEmpty())
        return false;
    if (workspace == WorkspaceSwitch::Assembly) {
        const auto *assembly = m_host.modes.find<AssemblyMode>();
        return assembly && !assembly->hintIsNeeded();
    }
    return workspace == WorkspaceSwitch::Model;
}

// trace: R-APP-023.C1, R-APP-023.C2, R-TYPE-014.C2
std::optional<QString> MotionHints::hint() const {
    if (!isOffered())
        return {};
    const auto about = subject();
    const auto form = hintFormAfter(m_host.settings.learnedUses(about) - (about == m_made ? 1 : 0)); // without the one it is about
    if (form == HintForm::None)
        return {};
    const bool isFull = form == HintForm::Full;
    if (about == SPACER)
        return isFull ? tr("Turn the eccentric spacer until its wheel just touches the rail, then tighten its bolt")
                      : tr("Turn the spacer until the wheel touches the rail");
    return isFull ? tr("Belt tension: slide the idler along its slot, then tighten its bolts") : tr("Check the belt tension");
}

QWidget *MotionHints::besideHint() const { return subject() == SPACER ? m_picture : nullptr; }

QStringList MotionHints::choices() const { return subject() == BELT && hint() ? QStringList{tr("Twang test")} : QStringList(); }

void MotionHints::choose(int) { showTwangTest(*m_host.viewport.window()); }

QList<SearchEntry> MotionHints::searchEntries() const {
    SearchEntry topic;
    topic.kind = SearchEntry::Help;
    topic.id = u"help:twang_test"_s;
    topic.name = tr("Twang test");
    topic.line = tr("Hear whether a belt is tight enough");
    topic.otherNames = {tr("belt tension"), tr("pluck"), tr("idler"), tr("loose belt")};
    return {topic};
}

bool MotionHints::useEntry(const QString &entry) {
    if (entry != "help:twang_test"_L1)
        return false;
    showTwangTest(*m_host.viewport.window());
    return true;
}
