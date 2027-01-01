/**
 * @file
 * The way from a board of the project to its milling job and back (R-ELEC-016, R-CAM-038).
 */
#pragma once

#include "apart_reader.h"
#include "workspace_mode.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QString>

#include <optional>

class BoardMillBox;
class BoardMode;
class BoardSource;
class CamMode;
class PromoteDialog;

/**
 * Stands between the page of a board and the CAM tab, which know nothing of each other. It reads in the background how the open board
 * stands to its job after every change, and sends the two commands that make the job or bring it up to the board.
 */
class MillWork : public QObject {
    Q_OBJECT
    /** Whether an answer is awaited. */
    Q_PROPERTY(bool isReading READ isReading)
public:
    MillWork(const ModeHost &host, BoardMode &boards, CamMode &cam);

    bool isReading() const { return m_reader.isRunning() || m_wish.has_value(); }

private:
    /** What somebody clicked, until all is there that it takes. */
    struct Wish {
        bool isOpenFine = false;
    };

    void joinSource(const BoardSource &source);
    void givePads();
    void equip(PromoteDialog &dialog);
    BoardMillBox &box() const;
    void read();
    void take(const QJsonObject &answer);
    void mill(bool isOpenFine);
    void carryOn();
    void send();
    void bringUp(const QString &job, const QString &layout);
    bool execute(const QString &type, QJsonObject args, const QString &machine);
    void goToBoard(const QString &layout);

    const ModeHost m_host;
    BoardMode &m_boards;
    CamMode &m_cam;
    QString m_layout, m_job; ///< The board that is shown, and the job that somebody wants to bring up to it; empty for the newest of the board.
    QJsonObject m_read;      ///< The last answer about it.
    std::optional<Wish> m_wish;
    ApartReader m_reader; ///< Last, as it delivers to what is above.
};
