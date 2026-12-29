/**
 * @file
 * The bits of the tool library, read and changed beside the window (R-CAM-005).
 */
#pragma once

#include "latest_job.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QStringList>

class Settings;

/**
 * The starter set that HackCAD brings, changed and extended by the bits of the space and by the member's own. They are read beside the
 * window: first with the local copy of the space's bits, then with the space folder, which may be slow or away. A bit stays the
 * `library_bit` of the core, which takes it back as it is.
 */
class BitLibrary : public QObject {
    Q_OBJECT
public:
    /** Reads nothing yet; the settings must live longer. */
    explicit BitLibrary(const Settings &settings, QObject *parent = nullptr);

    /** Reads the bits again. */
    void readAgain();
    /** Whether they are still being read or changed. */
    bool isReading() const { return m_reading.isRunning() || m_changing.isRunning(); }
    /** The bits as read last, those that somebody has first. */
    const QJsonArray &bits() const { return m_shelf.bits; }
    /** The bit with this ID; empty for none. */
    QJsonObject find(const QString &id) const;
    /** How the space folder is: `none`, `reached`, `offline` or `waiting`. */
    const QString &state() const { return m_shelf.state; }
    /** The day of the local copy that stands in for a space folder that is away; empty when there is none. */
    const QString &copied() const { return m_shelf.copied; }
    /** The files that were ignored, with the reason. */
    const QStringList &problems() const { return m_shelf.problems; }
    /** Why this member cannot change the bits of the space; empty when they can. */
    const QString &refused() const { return m_shelf.refused; }

    /** Whose library a change goes into. */
    enum class Whose { mine, space };
    /** Whether there is a folder for that library. */
    bool has(Whose whose) const { return !folder(whose).isEmpty(); }
    /** Keeps a bit in a library, a new one when its ID is empty; changed() tells how it went. */
    void save(Whose whose, const QJsonObject &bit);
    /** Takes away what a library says about a bit. */
    void remove(Whose whose, const QString &id);

signals:
    /** The bits were read. */
    void read();
    /** A change was made, or refused with the reason; the bits are read again after it. */
    void changed(const QString &refusal);

private:
    /** What to read. */
    struct Reading {
        QString space, member, cache;
        bool trySpace = false;
        bool operator==(const Reading &) const = default;
    };
    /** What was read. */
    struct Shelf {
        QJsonArray bits;
        QString state, copied, refused;
        QStringList problems;
    };
    static Shelf readShelf(const Reading &reading);
    Reading reading(bool trySpace) const;
    QString folder(Whose whose) const;
    void start(Whose whose, QJsonObject change);

    const Settings &m_settings;
    Shelf m_shelf;
    LatestJob<Reading, Shelf> m_reading; // last: their threads end before the rest goes
    LatestJob<QJsonObject, QString> m_changing;
};

/** The widths of the flat bits in the starter set as people read them, such as `1/4 in`, the widest first. */
QStringList starterFlatWidths();
