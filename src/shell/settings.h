/**
 * @file
 * What people choose for the app and not for one project.
 */
#pragma once

#include <QObject>
#include <QSettings>
#include <QString>

#include <memory>

/** Which mouse buttons move the camera. */
enum class Navigation {
    SketchUp, ///< The middle button orbits, and pans with Shift.
    Fusion,   ///< The other way round.
};

/** Keeps the choices of DLG-SHELL-03 in a file. Each is written when it is made, and applies at once. */
class Settings : public QObject {
    Q_OBJECT
public:
    /** Settings in a file, which need not exist yet; without a name they last as long as this object, as in tests. */
    explicit Settings(const QString &file = {}, QObject *parent = nullptr);

    /** Which mouse buttons move the camera. */
    Navigation navigation() const { return m_navigation; }
    /** Chooses which mouse buttons move the camera. */
    void setNavigation(Navigation navigation);

    /** The folder that the computers of a space share; empty when there is none. */
    const QString &spaceFolder() const { return m_spaceFolder; }
    /** Chooses the shared folder; empty for none. */
    void setSpaceFolder(const QString &folder);

signals:
    /** navigation() is different. */
    void navigationChanged();
    /** spaceFolder() is different. */
    void spaceFolderChanged();

private:
    void write(const QString &key, const QString &value);

    std::unique_ptr<QSettings> m_file;
    Navigation m_navigation = Navigation::SketchUp;
    QString m_spaceFolder;
};
