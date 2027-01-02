#include "relief_mode.h"

#include "depth_picture_file.h"
#include "drawing_drop.h"
#include "file_saving.h"
#include "preview_ghost.h"
#include "project.h"
#include "region_pick.h"
#include "relief_source.h"
#include "selection.h"
#include "tool_register.h"
#include "viewport.h"

#include <QBoxLayout>
#include <QJsonArray>
#include <QTimer>

#include <algorithm>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr int SOON = 120; ///< In ms: a slider at rest.

} // namespace

ReliefMode::ReliefMode(const ModeHost &host)
    : ModelOperationMode(host), m_panel(new ReliefPanel(host.project, host.properties.parentWidget())), m_settings(host.settings),
      m_askFile(&FileSaving::askSystemForPicture), m_soon(new QTimer(this)) {
    if (!host.tools.action(u"carved_relief"_s)) // no project type lists it: every craft can use one
        host.tools.add(u"carved_relief"_s, tr("Relief"), ToolRegister::Nothing | ToolRegister::Body | ToolRegister::FlatFace);
    setUp(u"carved_relief"_s, *m_panel, host);
    opens(u"carved_relief"_s, u"carved_relief"_s);
    m_soon->setSingleShot(true);
    m_soon->setInterval(SOON);
    connect(m_soon, &QTimer::timeout, this, [this] {
        if (isOn())
            preview();
    });
    connect(m_panel, &ReliefPanel::accepted, this, [this] { commit(); });
    connect(m_panel, &ReliefPanel::cancelled, this, [this] { m_tools.endActive(); });
    connect(m_panel, &ReliefPanel::clearWanted, this, &ReliefMode::leaveFace);
    connect(m_panel, &ReliefPanel::edited, this, [this] {
        m_soon->start();
        allow();
        announce();
        m_viewport.update();
    });
    connect(&ghost(), &PreviewGhost::changed, this, [this] {
        if (!isOn() || !ghost().isCurrent())
            return;
        m_panel->showAccuracy(ghost().marks());
        m_panel->warn(ghost().isFailed() ? QString() : ghost().check());
        m_panel->setAcceptable(command(nullptr) && !ghost().blocks());
        m_viewport.update();
    });
    auto &source = m_panel->source();
    source.setAsk([this] { return askForFile(m_project, m_settings, m_viewport, tr("Choose image"), DepthPictureFile::filter()); });
    connect(&source, &ReliefSource::saveWanted, this, &ReliefMode::savePicture);
    connect(&m_project, &Project::bodiesChanged, this, [this] {
        if (isOn())
            readBodies();
    });
    new DrawingDrop(
        m_viewport, [this] { return isOn(); }, [this](const QString &path, const QPointF &) { m_panel->source().read(path); }, this, &DepthPictureFile::filesIn);
    join(host.modes);
}

ReliefMode::~ReliefMode() = default;

void ReliefMode::begin() {
    m_face = {};
    m_shown.reset();
    m_at.reset();
    m_panel->reset();
    m_panel->nameParts(true);
    m_panel->show();
    readBodies();
    for (const auto &item : m_selection.items())
        if (item.kind == render::Kind::face && m_face.isEmpty() && flatNormal(m_viewport.scene(), item)) // on a round one the place has to be clicked
            pickFace(item, {});
    show();
}

void ReliefMode::forget() {
    m_soon->stop();
    m_panel->nameParts(false);
    m_panel->source().reset();
    m_shown.reset();
}

bool ReliefMode::load(const QJsonObject &step) {
    const auto settings = step["settings"_L1].toObject();
    readBodies();
    m_panel->load(step["id"_L1].toString(edited()), settings, step["formulas"_L1].toObject());
    m_face = settings["face"_L1].toObject();
    m_at.reset();
    if (const auto at = settings["at"_L1].toArray(); !at.isEmpty())
        m_at = readVector(at);
    show();
    return true;
}

/** The bodies that a relief can be made from; the one that is selected comes first. */
void ReliefMode::readBodies() {
    QList<std::pair<QString, QString>> bodies;
    for (const auto &part : m_project.parts())
        for (const auto &feature : part.features)
            if (feature.id != edited() && m_viewport.scene().find(feature.id.toStdString()))
                bodies.append({feature.id, part.name.isEmpty() ? feature.name : tr("%1, %2", "a part, one of its bodies").arg(part.name, feature.name)});
    auto wanted = m_panel->source().bodyBox().currentData().toString();
    for (const auto &item : m_selection.items())
        if (wanted.isEmpty() && !item.body.empty())
            wanted = QString::fromStdString(item.body);
    m_panel->source().setBodies(bodies, wanted);
}

void ReliefMode::pickFace(const render::Item &face, const render::Vec3 &at) {
    if (const auto under = faceUnder(face, at)) {
        m_face = under->name;
        m_shown = face;
        m_at = under->at;
        m_panel->setGround(m_at ? ReliefPanel::Ground::round : ReliefPanel::Ground::flat);
    }
}

void ReliefMode::leaveFace() {
    m_face = {};
    m_shown.reset();
    m_at.reset();
    m_panel->setGround(ReliefPanel::Ground::origin);
    show();
}

bool ReliefMode::click(const QPointF &at) {
    if (!isOn())
        return false;
    if (const auto face = faceAt(m_viewport, at)) {
        pickFace(face->item, face->point);
        show();
    }
    return true;
}

void ReliefMode::show() {
    if (!isOn())
        return;
    present(true, [this] { m_panel->enter(); });
    allow();
}

/** OK works once there is a relief to make, and the ghost is not red; what does not go together is said at once. */
void ReliefMode::allow() {
    const bool hasPicture = m_panel->source().hasPicture();
    refuse(hasPicture || !m_panel->source().problem().isEmpty() ? m_panel->missing() : QString());
    m_panel->setAcceptable(command(nullptr) && !ghost().blocks());
}

// trace: R-CAM-032.C7
void ReliefMode::savePicture() {
    const auto saved = FileSaving::save(*m_panel, m_project, m_settings, m_askFile, tr("depth picture"),
                                        [this] { return DepthPictureFile::pngOf(m_panel->source().picture().kept); }, u"png"_s);
    if (!saved.problem.isEmpty())
        refuse(saved.problem);
}

void ReliefMode::draw(render::View &view, const ViewColours &colours) {
    drawOnFace(view, colours, m_shown);
}

void ReliefMode::refuse(const QString &reason) { m_panel->refuse(reason); }

QString ReliefMode::saying(const QString &name) const { return tr("%1 added. HackCAD cannot mill it yet.").arg(name); }

bool ReliefMode::readFields() { return m_panel->read(); }

std::optional<ModelOperationMode::Command> ReliefMode::command(QString *why) const {
    if (lacks(m_panel->missing(), why))
        return std::nullopt;
    auto args = m_panel->arguments();
    if (!m_face.isEmpty())
        args.insert("face"_L1, m_face);
    if (m_at)
        args.insert("at"_L1, QJsonArray{m_at->x, m_at->y, m_at->z});
    return Command{.type = u"add_carved_relief"_s, .args = args};
}

std::optional<QString> ReliefMode::hint() const {
    if (!isOn())
        return {};
    if (const auto missing = m_panel->missing(); !missing.isEmpty())
        return m_panel->source().hasPicture() || m_panel->source().isReading() ? missing : tr("Choose a grayscale picture, drop one here, or use a model");
    return tr("Click a face to put it there · Enter adds the relief · Esc cancels");
}

bool ReliefMode::hintIsNeeded() const { return isOn() && !command(nullptr); }

/** What stands in the way is a message, which stays in full (R-TYPE-014 C4). */
bool ReliefMode::hintFades() const {
    const auto &source = m_panel->source();
    return isOn() && ((!source.hasPicture() && !source.isReading()) || m_panel->missing().isEmpty());
}

std::optional<bool> ReliefMode::hasOwnPick(const QString &what) const {
    return what == "picture"_L1 ? std::optional(m_panel->source().hasPicture()) : std::nullopt;
}
