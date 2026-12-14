/**
 * @file
 * What people choose for the app and not for one project.
 */
#pragma once

#include <QDateTime>
#include <QList>
#include <QObject>
#include <QRect>
#include <QSettings>
#include <QString>
#include <QVariant>

#include <memory>

/** Which mouse buttons move the camera. */
enum class Navigation {
    SketchUp, ///< The middle button orbits, and pans with Shift.
    Fusion,   ///< The other way round.
};

/** Keeps the choices of DLG-SHELL-03 in a file, and what the window remembers. Each is written when it is made, and applies at once. */
class Settings : public QObject {
    Q_OBJECT
public:
    /** A project that was open before. */
    struct Recent {
        QString path;
        QDateTime opened; ///< When it was opened or saved last.
        bool operator==(const Recent &) const = default;
    };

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

    /** The last ten projects, the newest first. */
    const QList<Recent> &recent() const { return m_recent; }
    /** Puts a project first in the list. */
    void addRecent(const QString &path, const QDateTime &when = QDateTime::currentDateTime());

    /** Where the window was, without its frame; an empty one when it was never closed. */
    QRect windowPlace() const { return m_place; }
    /** Whether the window filled the screen. */
    bool isMaximized() const { return m_maximized; }
    /** Remembers the window. */
    void setWindow(const QRect &place, bool maximized);

    /** The size of a panel that the member gave it, or the other number. */
    int panelSize(const QString &panel, int otherwise) const { return m_panels.value(panel, otherwise).toInt(); }
    /** Remembers the size of a panel. */
    void setPanelSize(const QString &panel, int size);

signals:
    /** navigation() is different. */
    void navigationChanged();
    /** spaceFolder() is different. */
    void spaceFolderChanged();
    /** recent() is different. */
    void recentChanged();

private:
    void write(const QString &key, const QVariant &value);

    std::unique_ptr<QSettings> m_file;
    Navigation m_navigation = Navigation::SketchUp;
    QString m_spaceFolder;
    QList<Recent> m_recent;
    QRect m_place;
    bool m_maximized = false;
    QVariantMap m_panels;
};
