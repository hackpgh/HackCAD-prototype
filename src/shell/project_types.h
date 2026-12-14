/**
 * @file
 * The project types that this computer offers.
 */
#pragma once

#include "hackcad/hc_api.h"
#include "settings.h"

#include <QList>
#include <QObject>
#include <QSet>
#include <QString>

#include <memory>

/**
 * The built-in project types, changed and extended by the files of the space folder. That folder is read beside the
 * windows, because a shared drive may take seconds to answer; until then the types are those from before.
 */
class ProjectTypes : public QObject {
    Q_OBJECT
public:
    /** A file that was ignored, and why. */
    struct Faulty {
        QString file, reason;
    };

    /** The types with the space folder of the settings, which must live longer. Follows a change of the folder. */
    explicit ProjectTypes(const Settings &settings, QObject *parent = nullptr);
    /** Waits for a folder that is still being read, which takes two seconds at most. */
    ~ProjectTypes() override;

    /** The types for the functions of the core. Valid until changed(). */
    const hc_profiles *profiles() const { return m_profiles.get(); }
    /** The space folder when it could not be read, and the types are the built-in ones; otherwise empty. */
    const QString &unreachable() const { return m_unreachable; }
    /** The files of the space folder that were ignored. */
    const QList<Faulty> &faulty() const { return m_faulty; }

public slots:
    /** Reads the space folder again. changed() follows. */
    void reload();

signals:
    /** The types were read. */
    void changed();

private:
    /** Gives profiles back to the core. */
    struct Free {
        void operator()(hc_profiles *profiles) const { hc_free_profiles(profiles); }
    };
    using Profiles = std::unique_ptr<hc_profiles, Free>;

    void take(const QString &folder, Profiles profiles);

    const Settings &m_settings;
    Profiles m_profiles;
    QString m_unreachable;
    QList<Faulty> m_faulty;
    QSet<QString> m_logged;
    int m_reading = 0;
};
