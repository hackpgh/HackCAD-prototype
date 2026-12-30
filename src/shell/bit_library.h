/**
 * @file
 * The bits of the tool library, read and changed beside the window (R-CAM-005).
 */
#pragma once

#include "library_shelf.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include <QStringList>

class Settings;

/**
 * The starter set that HackCAD brings, changed and extended by the bits of the space and by the member's own. They are read beside the
 * window: first with the local copy of the space's bits, then with the space folder, which may be slow or away. A bit stays the
 * `library_bit` of the core, which takes it back as it is.
 */
class BitLibrary : public LibraryShelf {
    Q_OBJECT
public:
    /** Reads nothing yet; the settings must live longer. */
    explicit BitLibrary(const Settings &settings, QObject *parent = nullptr);

    /** Reads the bits again. */
    void readAgain();
    /** Whether they are still being read or changed. */
    bool isReading() const { return m_jobs.isRunning(); }
    /** The bits as read last, those that somebody has first. */
    const QJsonArray &bits() const { return m_jobs.shelf().bits; }
    /** The bit with this ID; empty for none. */
    QJsonObject find(const QString &id) const;
    /** How the space folder is: `none`, `reached`, `offline` or `waiting`. */
    const QString &state() const { return m_jobs.shelf().state; }
    /** The day of the local copy that stands in for a space folder that is away; empty when there is none. */
    const QString &copied() const { return m_jobs.shelf().copied; }
    /** The files that were ignored, with the reason. */
    const QStringList &problems() const { return m_jobs.shelf().problems; }
    /** Why this member cannot change the bits of the space; empty when they can. */
    const QString &refused() const { return m_jobs.shelf().refused; }

    /** Keeps a bit in a library, a new one when its ID is empty; changed() tells how it went. */
    void save(Whose whose, const QJsonObject &bit);
    /** Takes away what a library says about a bit. */
    void remove(Whose whose, const QString &id);

private:
    /** What was read. */
    struct Shelf {
        QJsonArray bits;
        QString state, copied, refused;
        QStringList problems;
        bool isEmpty() const { return bits.isEmpty(); }
    };
    static Shelf readShelf(const Reading &reading);

    Jobs<Shelf> m_jobs; // last: their threads end before the rest goes
};

/** The widths of the flat bits in the starter set as people read them, such as `1/4 in`, the widest first. */
QStringList starterFlatWidths();
