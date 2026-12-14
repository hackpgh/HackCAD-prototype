#include "settings.h"

#include <QDebug>
#include <QDir>
#include <QFileInfo>

#include <algorithm>
#include <filesystem>
#include <system_error>
#include <utility>

namespace {

constexpr QLatin1StringView NAVIGATION("navigation"), SPACE_FOLDER("spaceFolder"), FUSION("fusion");
constexpr QLatin1StringView RECENT("recent/paths"), RECENT_TIMES("recent/times"), PLACE("window/place"), MAXIMIZED("window/maximized"),
    PANELS("panels");
constexpr int RECENT_COUNT = 10;

/** Whether two absolute paths are spellings of one file: where letter case makes no difference, the file system says so. */
bool sameFile(const QString &a, const QString &b) {
    std::error_code error;
    return a == b
           || (a.compare(b, Qt::CaseInsensitive) == 0
               && std::filesystem::equivalent(QFileInfo(a).filesystemFilePath(), QFileInfo(b).filesystemFilePath(), error));
}

} // namespace

Settings::Settings(const QString &file, QObject *parent) : QObject(parent) {
    if (file.isEmpty())
        return;
    m_file = std::make_unique<QSettings>(file, QSettings::IniFormat);
    if (m_file->value(NAVIGATION).toString() == FUSION)
        m_navigation = Navigation::Fusion;
    m_spaceFolder = m_file->value(SPACE_FOLDER).toString();
    const auto paths = m_file->value(RECENT).toStringList(), times = m_file->value(RECENT_TIMES).toStringList();
    for (qsizetype i = 0; i < std::min(paths.size(), times.size()); ++i)
        m_recent << Recent{paths[i], QDateTime::fromString(times[i], Qt::ISODate)};
    m_place = m_file->value(PLACE).toRect();
    m_maximized = m_file->value(MAXIMIZED).toBool();
    m_file->beginGroup(PANELS);
    for (const auto &panel : m_file->childKeys())
        m_panels[panel] = m_file->value(panel);
    m_file->endGroup();
}

void Settings::setNavigation(Navigation navigation) {
    if (navigation == m_navigation)
        return;
    m_navigation = navigation;
    write(NAVIGATION, QString(navigation == Navigation::Fusion ? FUSION : QLatin1StringView("sketchup")));
    emit navigationChanged();
}

void Settings::setSpaceFolder(const QString &folder) {
    if (folder == m_spaceFolder)
        return;
    m_spaceFolder = folder;
    write(SPACE_FOLDER, folder);
    emit spaceFolderChanged();
}

void Settings::addRecent(const QString &path, const QDateTime &when) {
    const auto absolute = QDir::cleanPath(QFileInfo(path).absoluteFilePath());
    m_recent.removeIf([&](const Recent &recent) { return sameFile(recent.path, absolute); });
    m_recent.prepend({absolute, when});
    if (m_recent.size() > RECENT_COUNT)
        m_recent.resize(RECENT_COUNT);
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

void Settings::setPanelSize(const QString &panel, int size) {
    if (m_panels.value(panel) == size)
        return;
    m_panels[panel] = size;
    write(PANELS + QLatin1Char('/') + panel, size);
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
