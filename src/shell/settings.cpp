#include "settings.h"

#include <QDebug>

namespace {

constexpr QLatin1StringView NAVIGATION("navigation"), SPACE_FOLDER("spaceFolder"), FUSION("fusion");

} // namespace

Settings::Settings(const QString &file, QObject *parent) : QObject(parent) {
    if (file.isEmpty())
        return;
    m_file = std::make_unique<QSettings>(file, QSettings::IniFormat);
    if (m_file->value(NAVIGATION).toString() == FUSION)
        m_navigation = Navigation::Fusion;
    m_spaceFolder = m_file->value(SPACE_FOLDER).toString();
}

void Settings::setNavigation(Navigation navigation) {
    if (navigation == m_navigation)
        return;
    m_navigation = navigation;
    write(NAVIGATION, navigation == Navigation::Fusion ? FUSION : QLatin1StringView("sketchup"));
    emit navigationChanged();
}

void Settings::setSpaceFolder(const QString &folder) {
    if (folder == m_spaceFolder)
        return;
    m_spaceFolder = folder;
    write(SPACE_FOLDER, folder);
    emit spaceFolderChanged();
}

/** Puts a value into the file at once. When that fails, the choice still holds until the app ends. */
void Settings::write(const QString &key, const QString &value) {
    if (!m_file)
        return;
    m_file->setValue(key, value);
    m_file->sync();
    if (m_file->status() != QSettings::NoError)
        qWarning() << "The settings can't be written to" << m_file->fileName();
}
