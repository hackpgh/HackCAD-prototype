/**
 * @file
 * The settings that go with a member from computer to computer.
 */
#pragma once

#include <QJsonValue>
#include <QMap>
#include <QObject>
#include <QString>
#include <QTimer>

#include <functional>
#include <memory>
#include <optional>

/** A setting, and when it was changed last, in milliseconds since 1970. One that was never chosen by the member here has 0. */
struct ProfileValue {
    QJsonValue value;
    qint64 changed = 0;
    bool operator==(const ProfileValue &) const = default;
};

/** Settings by their names. Those that this version does not know are kept as they are. */
using ProfileValues = QMap<QString, ProfileValue>;

/** Of each setting the one that was changed last. */
ProfileValues newest(const ProfileValues &one, const ProfileValues &other);
/** Settings as a file has them. */
QByteArray profileText(const ProfileValues &values);
/** Reads what profileText() wrote; nothing when it is something else. `newer` tells whether a newer HackCAD wrote it. */
std::optional<ProfileValues> readProfile(const QByteArray &text, bool &newer);

/**
 * The settings of a member: in the profile folder when one is chosen, and always in a copy on this computer. The folder may
 * be slow or away, so it is read and written beside the windows, and values come from the copy until it answers. Where both
 * have a setting, the last change counts.
 */
class ProfileStore : public QObject {
    Q_OBJECT
public:
    /** Milliseconds since 1970. */
    using Clock = std::function<qint64()>;

    static constexpr int PATIENCE = 2000; ///< After so many milliseconds a folder counts as unreachable.

    /** Settings with their copies in a folder on this computer; without one they last as long as this object. */
    ProfileStore(const QString &copies, Clock clock, QObject *parent = nullptr);
    /** Waits for what is still being stored, but not for a folder that is unreachable. */
    ~ProfileStore() override;

    /** The profile folder; empty when there is none. */
    const QString &folder() const { return m_folder; }
    /** Chooses the folder of a member. The first one that is chosen also gets what was set before, if it has none of its own. */
    void setFolder(const QString &folder);
    /** Whether the folder could not be read or written the last time. It is tried again from time to time. */
    bool isUnreachable() const { return m_unreachable; }
    /** Whether the folder has everything that was set. */
    bool isStored() const { return !m_job && !m_again && !m_unreachable; }

    /** A setting, or the other value when it was never made. */
    QJsonValue value(const QString &name, const QJsonValue &otherwise) const;
    /** Makes a setting. */
    void set(const QString &name, const QJsonValue &value);
    /** Takes over a setting from before there were profiles, unless there is a newer one. */
    void adopt(const QString &name, const QJsonValue &value);

public slots:
    /** Reads and writes the folder now. */
    void synchronise();

signals:
    /** A setting is different. */
    void changed(const QString &name);
    /** isUnreachable() is different. */
    void reachChanged();

private:
    struct Job;

    void take(const ProfileValues &values);
    void finish(const std::shared_ptr<Job> &job);
    void setUnreachable(bool unreachable);
    QString copyOf(const QString &folder) const;
    ProfileValues readCopy(const QString &folder) const;
    void writeCopy() const;

    QString m_copies, m_folder;
    Clock m_clock;
    ProfileValues m_values;
    std::shared_ptr<Job> m_job; ///< What reads and writes the folder now.
    QTimer m_patience, m_retry;
    bool m_again = false, m_unreachable = false;
};
