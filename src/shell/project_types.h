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

class QJsonObject;
class SpaceApproval;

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

    /** Something of the catalogue: a tool, a shelf, a template or a tool set. */
    struct Named {
        QString id, name;
        bool operator==(const Named &) const = default;
    };

    /** A project type, as the screens need it. */
    struct Type {
        QString id, name, summary, units;
        QList<Named> tools, shelves, templates; ///< `tools` are its own, without the common ones.
        QStringList toolSets; ///< Those that it includes.
        QStringList addable;  ///< Those that can be added to it.
        QString basedOn;      ///< The built-in type that is used where this one is missing; the type itself for a built-in one.
    };

    /** Tools and shelves that a project can have in addition to those of its type. */
    struct ToolSet {
        QString id, name, summary;
        QList<Named> tools, shelves;
    };

    /** The types with the space folder of the settings, which must live longer. Follows a change of the folder. */
    explicit ProjectTypes(const Settings &settings, QObject *parent = nullptr);
    /** Waits for a folder that is still being read, which takes two seconds at most. */
    ~ProjectTypes() override;

    /** The types for the functions of the core. Valid until changed(). */
    const hc_profiles *profiles() const { return m_profiles.get(); }
    /** The tools of every type, which come before its own (R-TYPE-017); Type::tools has none of them. */
    const QList<Named> &common() const { return m_common; }
    /** The types in the order of the start screen: the four built-in ones first. */
    const QList<Type> &types() const { return m_types; }
    /** A type by its ID; null when there is none. */
    const Type *type(const QString &id) const;
    /** What a type is called; the ID when there is none. */
    QString nameOf(const QString &id) const;
    /** The tool sets in the order in which they are offered. */
    const QList<ToolSet> &toolSets() const { return m_toolSets; }
    /** A tool set by its ID; null when there is none. */
    const ToolSet *toolSet(const QString &id) const;
    /** Whether the space folder is still being read, so that changed() follows. */
    bool isReading() const { return m_read != m_reading; }

    /** The space folder when it could not be read, and the types are the built-in ones; otherwise empty. */
    const QString &unreachable() const { return m_unreachable; }
    /** The files of the space folder that were ignored. */
    const QList<Faulty> &faulty() const { return m_faulty; }
    /** Whether the library in the space folder asks for approval. It is here because it outlives the dialog that switches it. */
    SpaceApproval &approval() const { return *m_approval; }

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
    void readTypes(const QJsonObject &json);

    const Settings &m_settings;
    SpaceApproval *m_approval;
    Profiles m_profiles;
    QString m_unreachable;
    QList<Faulty> m_faulty;
    QSet<QString> m_logged;
    QList<Named> m_common;
    QList<Type> m_types;
    QList<ToolSet> m_toolSets;
    int m_reading = 0, m_read = 0;
};
