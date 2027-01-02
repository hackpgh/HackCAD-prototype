#include "settings.h"

#include "interface_scale.h"
#include "report.h"

#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QStandardPaths>

#include <algorithm>
#include <filesystem>
#include <memory>
#include <optional>
#include <system_error>
#include <utility>

namespace {

constexpr QLatin1StringView NAVIGATION("navigation"), FUSION("fusion"), SKETCHUP("sketchup"), GUIDED("guided"),
    ALL_TOOLS("allTools"), PICTURES("pictures"), TOOL_USES("toolUses"), LEARNED("learnedTools"), DRY_RUNS("dryRuns"), OFFERED("picturesOffered"), TYPED("typedShapes"), SHRUNK("shrunkGroups"), CORNER("cornerWidget"), CUBE("cube"), AXES("axes"), MARKS("sketchMarks"), STYLE("dimensionStyle"),
    BODIES("sketchBodies"), GRID("groundGrid"), WIRES("looseWires"), MACHINED("machinedFaces"), STATUS_BLOCK("statusBlock"), INTO_VIEW("stepIntoView"), THEME("theme"), SCALE("interfaceScale"), UPDATES("updateCheck"),
    LANGUAGE("language"); // of the member
constexpr QLatin1StringView SPACE_FOLDER("spaceFolder"), PROFILE_FOLDER("profileFolder"), RECENT_TOOLS("recent/tools");
constexpr QLatin1StringView RECENT("recent/paths"), RECENT_TIMES("recent/times"), PLACE("window/place"), MAXIMIZED("window/maximized"),
    PANELS("panels"), EXPORTS("exports"), CUTTINGS("cuttings"), POSTED("posted"), SLICERS("slicers"), TUTORIALS("tutorials"), ART_FONT("text/font");
constexpr QLatin1StringView REPORT_REPOSITORY("reports/repository"), DEFAULT_REPOSITORY("hackpgh/HackCAD-prototype");
/** The themes by the names they have in the profile. */
constexpr std::pair<ThemeChoice, QLatin1StringView> THEMES[] = {{ThemeChoice::System, QLatin1StringView("system")},
                                                               {ThemeChoice::Light, QLatin1StringView("light")},
                                                               {ThemeChoice::Dark, QLatin1StringView("dark")},
                                                               {ThemeChoice::HighContrast, QLatin1StringView("highContrast")}};
/** What a sketch shows of its rules, likewise. */
constexpr std::pair<MarkFilter, QLatin1StringView> MARK_FILTERS[] = {{MarkFilter::All, QLatin1StringView("all")},
                                                                     {MarkFilter::Dimensions, QLatin1StringView("dimensions")},
                                                                     {MarkFilter::None, QLatin1StringView("none")}};
constexpr int RECENT_COUNT = 10, RECENT_TOOL_COUNT = 5, EXPORT_COUNT = 30;

/** Whether two absolute paths are spellings of one file: where letter case makes no difference, the file system says so. */
bool sameFile(const QString &a, const QString &b) {
    std::error_code error;
    return a == b
           || (a.compare(b, Qt::CaseInsensitive) == 0
               && std::filesystem::equivalent(QFileInfo(a).filesystemFilePath(), QFileInfo(b).filesystemFilePath(), error));
}

/** The path of a project as the list keeps it: the file's own, where a link or a detour leads to it, so that one file is listed
 * once however it was reached (R-APP-015 C3). The file was just opened or saved, so asking for it does not wait on a drive. */
QString recentPath(const QString &path) {
    const QFileInfo file(path);
    const auto canonical = file.canonicalFilePath();
    return canonical.isEmpty() ? QDir::cleanPath(file.absoluteFilePath()) : canonical;
}

/** An entry of the last exports as it is kept. */
QJsonObject exportEntry(const QString &kept) { return QJsonDocument::fromJson(kept.toUtf8()).object(); }

/** The entry of the project with this file in a list of them; empty when it has none. */
QJsonObject projectEntry(const QStringList &entries, const QString &project) {
    for (const auto &kept : entries)
        if (auto entry = exportEntry(kept); sameFile(entry[QLatin1String("project")].toString(), project))
            return entry;
    return {};
}

/** Puts the entry of a project first in a list of them, in place of the one it had; false for a project without a file. */
bool keepEntry(QStringList &entries, const QString &project, QJsonObject entry) {
    if (project.isEmpty())
        return false; // a project without a file has no name to find it by
    entries.removeIf([&](const QString &kept) { return sameFile(exportEntry(kept)[QLatin1String("project")].toString(), project); });
    entry[QLatin1String("project")] = project;
    entries.prepend(QString::fromUtf8(QJsonDocument(entry).toJson(QJsonDocument::Compact)));
    if (entries.size() > EXPORT_COUNT)
        entries.resize(EXPORT_COUNT);
    return true;
}

} // namespace

Settings::Settings(const QString &file, ProfileStore::Clock clock)
    : m_profile(file.isEmpty() ? QString() : QFileInfo(file).absolutePath(), std::move(clock)), m_reportRepository(DEFAULT_REPOSITORY) {
    connect(&m_profile, &ProfileStore::changed, this, [this](const QString &name) {
        if (name == NAVIGATION)
            emit navigationChanged();
        else if (name == GUIDED) {
            emit guidedChanged();
            if (m_profile.value(STYLE, QJsonValue::Undefined).isUndefined()) // it follows guided mode until it is chosen
                emit dimensionStyleChanged();
            if (!hasPictureChoice()) // so do the pictures
                emit picturesChanged();
        } else if (name == PICTURES)
            emit picturesChanged();
        else if (name == TOOL_USES || name == OFFERED)
            emit toolUsesChanged();
        else if (name == TYPED || name == LEARNED)
            emit hintsChanged();
        else if (name == ALL_TOOLS)
            emit allToolsChanged();
        else if (name == SHRUNK)
            emit shrunkGroupsChanged();
        else if (name == CORNER)
            emit cornerWidgetChanged();
        else if (name == MARKS)
            emit markFilterChanged();
        else if (name == STYLE)
            emit dimensionStyleChanged();
        else if (name == BODIES)
            emit bodiesInSketchChanged();
        else if (name == GRID)
            emit gridChanged();
        else if (name == WIRES)
            emit wiresChanged();
        else if (name == MACHINED)
            emit machinedFacesChanged();
        else if (name == INTO_VIEW)
            emit stepIntoViewChanged();
        else if (name == UPDATES)
            emit updateCheckChanged();
        else if (name == LANGUAGE)
            emit languageChanged();
        else if (name == THEME)
            emit themeChanged();
        else if (name == SCALE)
            emit scaleChanged();
    });
    connect(&m_profile, &ProfileStore::reachChanged, this, &Settings::profileFolderChanged);
    if (file.isEmpty())
        return;
    m_file = std::make_unique<QSettings>(file, QSettings::IniFormat);
    if (m_file->contains(NAVIGATION)) { // the first versions had it here
        m_profile.adopt(NAVIGATION, m_file->value(NAVIGATION).toString());
        m_file->remove(NAVIGATION);
    }
    m_profile.setFolder(m_file->value(PROFILE_FOLDER).toString());
    m_recentTools = m_file->value(RECENT_TOOLS).toStringList();
    m_exports = m_file->value(EXPORTS).toStringList();
    m_cuttings = m_file->value(CUTTINGS).toStringList();
    m_posted = m_file->value(POSTED).toStringList();
    m_spaceFolder = m_file->value(SPACE_FOLDER).toString();
    if (const auto repository = m_file->value(REPORT_REPOSITORY).toString(); report::isRepository(repository.toStdString()))
        m_reportRepository = repository;
    const auto paths = m_file->value(RECENT).toStringList(), times = m_file->value(RECENT_TIMES).toStringList();
    for (qsizetype i = 0; i < std::min(paths.size(), times.size()); ++i)
        m_recent << Recent{paths[i], QDateTime::fromString(times[i], Qt::ISODate)};
    m_place = m_file->value(PLACE).toRect();
    m_maximized = m_file->value(MAXIMIZED).toBool();
    m_file->beginGroup(PANELS);
    for (const auto &panel : m_file->childKeys())
        m_panels[panel] = m_file->value(panel);
    m_file->endGroup();
    m_artFont = m_file->value(ART_FONT).toString();
    m_file->beginGroup(SLICERS);
    for (const auto &slicer : m_file->childKeys())
        m_slicers[slicer] = m_file->value(slicer);
    m_file->endGroup();
    m_file->beginGroup(TUTORIALS);
    for (const auto &tutorial : m_file->childKeys())
        m_tutorials[tutorial] = m_file->value(tutorial);
    m_file->endGroup();
}

void Settings::setProfileFolder(const QString &folder) {
    if (folder == m_profile.folder())
        return;
    m_profile.setFolder(folder);
    write(PROFILE_FOLDER, folder);
    emit profileFolderChanged();
}

bool Settings::isGuided() const { return m_profile.value(GUIDED, true).toBool(); }

void Settings::setGuided(bool guided) {
    if (guided != isGuided())
        m_profile.set(GUIDED, guided);
}

bool Settings::showsAllTools() const { return m_profile.value(ALL_TOOLS, false).toBool(); }

void Settings::setShowsAllTools(bool all) {
    if (all != showsAllTools())
        m_profile.set(ALL_TOOLS, all);
}

bool Settings::showsPictures() const {
    return m_profile.value(PICTURES, isGuided()).toBool(); // follows guided mode until it is chosen
}

void Settings::setShowsPictures(bool shown) {
    m_profile.set(PICTURES, shown); // also when it is what guided mode shows, so that it no longer follows it
}

bool Settings::hasPictureChoice() const {
    return m_profile.value(PICTURES, true).toBool() == m_profile.value(PICTURES, false).toBool(); // a value of another type is none
}

int Settings::toolUses(const QString &tool) const { return m_profile.value(TOOL_USES, QJsonObject()).toObject().value(tool).toInt(); }

void Settings::addToolUse(const QString &tool) {
    auto uses = m_profile.value(TOOL_USES, QJsonObject()).toObject();
    uses[tool] = uses.value(tool).toInt() + 1;
    m_profile.set(TOOL_USES, uses);
}

// trace: R-CAM-027.C7
Settings::DryRun Settings::dryRun(const QString &machine) const {
    const auto entry = m_profile.value(DRY_RUNS, QJsonObject()).toObject().value(machine).toObject();
    return {.tried = entry[QLatin1String("tried")].toString(), .confirmed = entry[QLatin1String("confirmed")].toString()};
}

void Settings::setDryRun(const QString &machine, const DryRun &state) {
    auto all = m_profile.value(DRY_RUNS, QJsonObject()).toObject();
    all[machine] = QJsonObject{{QStringLiteral("tried"), state.tried}, {QStringLiteral("confirmed"), state.confirmed}};
    m_profile.set(DRY_RUNS, all);
}

bool Settings::picturesOffered() const { return m_profile.value(OFFERED, false).toBool(); }

void Settings::setPicturesOffered() {
    if (!picturesOffered())
        m_profile.set(OFFERED, true);
}

int Settings::typedShapes() const { return std::clamp(m_profile.value(TYPED, 0).toInt(), 0, ENOUGH_TYPED); }

void Settings::addTypedShape() {
    if (typedShapes() < ENOUGH_TYPED)
        m_profile.set(TYPED, typedShapes() + 1);
}

int Settings::learnedUses(const QString &tool) const {
    return std::max(0, m_profile.value(LEARNED, QJsonObject()).toObject().value(tool).toInt());
}

void Settings::addLearnedUse(const QString &tool, int by) {
    auto uses = m_profile.value(LEARNED, QJsonObject()).toObject();
    uses[tool] = std::max(0, learnedUses(tool) + by);
    m_profile.set(LEARNED, uses);
}

// trace: R-TYPE-014.C5
void Settings::resetHints() {
    if (!m_profile.value(LEARNED, QJsonObject()).toObject().isEmpty())
        m_profile.set(LEARNED, QJsonObject());
    if (typedShapes() != 0)
        m_profile.set(TYPED, 0);
}

QStringList Settings::shrunkGroups() const {
    QStringList groups;
    for (const auto &group : m_profile.value(SHRUNK, QJsonArray()).toArray())
        if (group.isString() && !groups.contains(group.toString()))
            groups << group.toString();
    return groups;
}

void Settings::setShrunkGroups(const QStringList &groups) {
    if (groups != shrunkGroups())
        m_profile.set(SHRUNK, QJsonArray::fromStringList(groups));
}

void Settings::addRecentTool(const QString &tool) {
    m_recentTools.removeAll(tool);
    m_recentTools.prepend(tool);
    if (m_recentTools.size() > RECENT_TOOL_COUNT)
        m_recentTools.resize(RECENT_TOOL_COUNT);
    write(RECENT_TOOLS, m_recentTools);
}

Navigation Settings::navigation() const {
    return m_profile.value(NAVIGATION, QString(SKETCHUP)).toString() == FUSION ? Navigation::Fusion : Navigation::SketchUp;
}

void Settings::setNavigation(Navigation navigation) {
    if (navigation != this->navigation())
        m_profile.set(NAVIGATION, QString(navigation == Navigation::Fusion ? FUSION : SKETCHUP));
}

CornerWidget Settings::cornerWidget() const {
    return m_profile.value(CORNER, QString(CUBE)).toString() == AXES ? CornerWidget::Axes : CornerWidget::Cube;
}

void Settings::setCornerWidget(CornerWidget widget) {
    if (widget != cornerWidget())
        m_profile.set(CORNER, QString(widget == CornerWidget::Axes ? AXES : CUBE));
}

MarkFilter Settings::markFilter() const {
    const auto chosen = m_profile.value(MARKS, QString()).toString();
    for (const auto &[filter, name] : MARK_FILTERS)
        if (chosen == name)
            return filter;
    return MarkFilter::All;
}

void Settings::setMarkFilter(MarkFilter filter) {
    if (filter == markFilter())
        return;
    for (const auto &[each, name] : MARK_FILTERS)
        if (each == filter)
            m_profile.set(MARKS, QString(name));
}

bool Settings::showsBodiesInSketch() const { return m_profile.value(BODIES, true).toBool(); }

bool Settings::showsGrid() const { return m_profile.value(GRID, true).toBool(); }

void Settings::setShowsGrid(bool shows) {
    if (shows != showsGrid())
        m_profile.set(GRID, shows);
}

bool Settings::showsWires() const { return m_profile.value(WIRES, true).toBool(); }

void Settings::setShowsWires(bool shows) {
    if (shows != showsWires())
        m_profile.set(WIRES, shows);
}

bool Settings::showsMachinedFaces() const { return m_profile.value(MACHINED, true).toBool(); }

void Settings::setShowsMachinedFaces(bool shows) {
    if (shows != showsMachinedFaces())
        m_profile.set(MACHINED, shows);
}

bool Settings::opensStatusBlock() const { return m_profile.value(STATUS_BLOCK, false).toBool(); }

void Settings::setOpensStatusBlock(bool opens) {
    if (opens != opensStatusBlock())
        m_profile.set(STATUS_BLOCK, opens);
}

bool Settings::bringsStepIntoView() const { return m_profile.value(INTO_VIEW, true).toBool(); }

void Settings::setBringsStepIntoView(bool brings) {
    if (brings != bringsStepIntoView())
        m_profile.set(INTO_VIEW, brings);
}

bool Settings::checksUpdates() const { return m_profile.value(UPDATES, false).toBool(); }

void Settings::setChecksUpdates(bool checks) {
    if (checks != checksUpdates())
        m_profile.set(UPDATES, checks);
}

QString Settings::language() const { return m_profile.value(LANGUAGE, QString()).toString(); }

void Settings::setLanguage(const QString &code) {
    if (code != language())
        m_profile.set(LANGUAGE, code);
}

void Settings::setNewerVersion(const QString &version, const QUrl &page) {
    if (version == m_newerVersion && page == m_newerPage)
        return;
    m_newerVersion = version;
    m_newerPage = page;
    emit newerVersionChanged();
}

void Settings::setShowsBodiesInSketch(bool shows) {
    if (shows != showsBodiesInSketch())
        m_profile.set(BODIES, shows);
}

DimensionStyle Settings::dimensionStyle() const {
    const auto chosen = m_profile.value(STYLE, QString()).toString();
    if (chosen == QLatin1StringView("guided"))
        return DimensionStyle::Guided;
    if (chosen == QLatin1StringView("standard"))
        return DimensionStyle::Standard;
    return isGuided() ? DimensionStyle::Guided : DimensionStyle::Standard;
}

void Settings::setDimensionStyle(DimensionStyle style) {
    if (style != dimensionStyle() || m_profile.value(STYLE, QJsonValue::Undefined).isUndefined())
        m_profile.set(STYLE, style == DimensionStyle::Guided ? QStringLiteral("guided") : QStringLiteral("standard"));
}

ThemeChoice Settings::theme() const {
    const auto chosen = m_profile.value(THEME, QString()).toString();
    for (const auto &[theme, name] : THEMES)
        if (chosen == name)
            return theme;
    return ThemeChoice::System; // also for a name of a later version
}

void Settings::setTheme(ThemeChoice theme) {
    if (theme == this->theme())
        return;
    for (const auto &[choice, name] : THEMES)
        if (choice == theme)
            m_profile.set(THEME, QString(name));
}

int Settings::scale() const { return nearestScale(m_profile.value(SCALE, SMALLEST_SCALE).toInt(SMALLEST_SCALE)); }

void Settings::setScale(int percent) {
    if (const int nearest = nearestScale(percent); nearest != scale())
        m_profile.set(SCALE, nearest);
}

void Settings::setSpaceFolder(const QString &folder) {
    if (folder == m_spaceFolder)
        return;
    m_spaceFolder = folder;
    write(SPACE_FOLDER, folder);
    emit spaceFolderChanged();
}

QString Settings::memberFolder() const {
    const auto &folder = m_profile.folder();
    return !folder.isEmpty() ? folder : QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
}

bool Settings::setReportRepository(const QString &repository) {
    const auto name = repository.trimmed();
    if (!report::isRepository(name.toStdString()))
        return false;
    if (name != m_reportRepository) {
        m_reportRepository = name;
        write(REPORT_REPOSITORY, name);
        emit reportRepositoryChanged();
    }
    return true;
}

void Settings::addRecent(const QString &path, const QDateTime &when) {
    const auto absolute = recentPath(path);
    m_recent.removeIf([&](const Recent &recent) { return sameFile(recent.path, absolute); });
    m_recent.prepend({absolute, when});
    if (m_recent.size() > RECENT_COUNT)
        m_recent.resize(RECENT_COUNT);
    keepRecent();
}

void Settings::removeRecent(const QString &path) {
    if (m_recent.removeIf([&](const Recent &recent) { return recent.path == path; }) > 0)
        keepRecent();
}

void Settings::replaceRecent(const QString &old, const QString &path) {
    const auto moved = recentPath(path);
    if (std::ranges::none_of(m_recent, [&](const Recent &recent) { return recent.path == old; }))
        return addRecent(path);
    m_recent.removeIf([&](const Recent &recent) { return recent.path != old && sameFile(recent.path, moved); });
    std::ranges::find_if(m_recent, [&](const Recent &recent) { return recent.path == old; })->path = moved;
    keepRecent();
}

QString Settings::thumbnailFolder() const {
    return m_file ? QFileInfo(m_file->fileName()).dir().filePath(QStringLiteral("thumbnails")) : QString();
}

void Settings::keepRecent() {
    QStringList paths, times;
    for (const auto &recent : std::as_const(m_recent)) {
        paths << recent.path;
        times << recent.opened.toString(Qt::ISODate);
    }
    write(RECENT, paths);
    write(RECENT_TIMES, times);
    emit recentChanged();
}

void Settings::setWindow(const QRect &place, bool maximized) {
    if (place == m_place && maximized == m_maximized)
        return;
    m_place = place;
    m_maximized = maximized;
    write(PLACE, place);
    write(MAXIMIZED, maximized);
}

std::optional<Settings::Export> Settings::lastExport(const QString &project) const {
    const auto entry = projectEntry(m_exports, project);
    if (entry.isEmpty())
        return {};
    return Export{.format = entry[QLatin1String("format")].toString(),
                  .quality = entry[QLatin1String("quality")].toString(),
                  .folder = entry[QLatin1String("folder")].toString()};
}

void Settings::setLastExport(const QString &project, const Export &used) {
    const QJsonObject entry{{QStringLiteral("format"), used.format},
                            {QStringLiteral("quality"), used.quality},
                            {QStringLiteral("folder"), used.folder}};
    if (keepEntry(m_exports, project, entry))
        write(EXPORTS, m_exports);
}

QJsonObject Settings::lastCutting(const QString &project) const { return projectEntry(m_cuttings, project); }

QString Settings::lastCuttingProfile() const {
    return m_cuttings.isEmpty() ? QString() : exportEntry(m_cuttings.first())[QLatin1String("profile")].toString();
}

QJsonObject Settings::posted(const QString &project) const { return projectEntry(m_posted, project); }

void Settings::setPosted(const QString &project, const QJsonObject &jobs) {
    if (keepEntry(m_posted, project, jobs))
        write(POSTED, m_posted);
}

void Settings::setLastCutting(const QString &project, const QJsonObject &choices) {
    if (keepEntry(m_cuttings, project, choices))
        write(CUTTINGS, m_cuttings);
}

void Settings::setPanelSize(const QString &panel, int size) {
    if (m_panels.value(panel) == size)
        return;
    m_panels[panel] = size;
    write(PANELS + QLatin1Char('/') + panel, size);
}

void Settings::setArtFont(const QString &font) {
    if (m_artFont == font)
        return;
    m_artFont = font;
    write(ART_FONT, font);
}

void Settings::setSlicerProgram(const QString &slicer, const QString &program) {
    if (m_slicers.value(slicer).toString() == program)
        return;
    m_slicers[slicer] = program;
    write(SLICERS + QLatin1Char('/') + slicer, program);
}

QJsonObject Settings::tutorial(const QString &id) const { return exportEntry(m_tutorials.value(id).toString()); }

void Settings::keepTutorial(const QString &id, const QJsonObject &progress) {
    if (tutorial(id) == progress)
        return;
    m_tutorials[id] = progress.isEmpty() ? QString() : QString::fromUtf8(QJsonDocument(progress).toJson(QJsonDocument::Compact));
    write(TUTORIALS + QLatin1Char('/') + id, m_tutorials[id]);
    emit tutorialsChanged();
}

/** Puts a value into the file at once. When that fails, the choice still holds until the app ends. */
void Settings::write(const QString &key, const QVariant &value) {
    if (!m_file)
        return;
    m_file->setValue(key, value);
    m_file->sync();
    if (m_file->status() != QSettings::NoError)
        qWarning() << "The settings can't be written to" << m_file->fileName();
}
