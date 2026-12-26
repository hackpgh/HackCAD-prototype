/**
 * @file
 * "Ask for approval" of the space library (R-LIB-008 C6, C8), as Settings shows and switches it.
 */
#pragma once

#include <QObject>
#include <QString>
#include <QTimer>

#include <memory>

class Settings;

/**
 * Whether the space library asks for approval, and whether this member may change that. Both are questions to the space folder,
 * which may be slow or away: it is read and written beside the windows, and nothing waits for it. A choice is stored also when
 * the settings are closed right after it.
 */
class SpaceApproval : public QObject {
    Q_OBJECT
public:
    /** What is known of the space folder. */
    enum class State {
        None,     ///< No folder is chosen.
        Reading,  ///< It has not answered yet.
        Offline,  ///< It cannot be reached.
        NotAdmin, ///< The member may not write to the approved folder (C2).
        Admin     ///< The member may switch it.
    };

    static constexpr int PATIENCE = 5000; ///< After so many milliseconds the folder counts as unreachable.

    /** For the space folder of the settings, which must live longer. Asks the folder nothing before reload(). */
    explicit SpaceApproval(const Settings &settings, QObject *parent = nullptr);
    /** Waits for a choice that is being stored, but not for a folder that is unreachable. */
    ~SpaceApproval() override;

    State state() const { return m_state; }
    /** Whether the space asks for approval; false until that is known. */
    bool asks() const { return m_asks; }
    /** Why the last choice was not stored; empty when it was. */
    const QString &refusal() const { return m_refusal; }

    /** Switches it, for everyone in the space. changed() follows when it is stored or refused. */
    void set(bool ask);

public slots:
    /** Reads the setting again. What is known of the same folder stays until it answers. */
    void reload();

signals:
    /** Something of the above is different. */
    void changed();
    /** A choice was stored. */
    void switched();

private:
    struct Job;

    void start(const std::shared_ptr<Job> &job);
    void finish(const std::shared_ptr<Job> &job);
    void leave();

    const Settings &m_settings;
    QString m_folder, m_refusal;
    State m_state = State::None;
    bool m_asks = false;
    std::shared_ptr<Job> m_job; ///< What reads and writes the folder now.
    QTimer m_patience;
};
