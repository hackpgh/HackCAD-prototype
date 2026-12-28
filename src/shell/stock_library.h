/**
 * @file
 * The lumber, sheet goods and metal of the library, read and changed beside the window (R-WOOD-001).
 */
#pragma once

#include "latest_job.h"
#include "stock_facts.h"

#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>

class Settings;

/**
 * The stocks that HackCAD brings, changed and extended by those of the space and by the member's own. They are read beside the
 * window: first with the local copy of the space's stocks, then with the space folder, which may be slow or away.
 */
class StockLibrary : public QObject {
    Q_OBJECT
public:
    /** Reads nothing yet; the settings must live longer. */
    explicit StockLibrary(const Settings &settings, QObject *parent = nullptr);

    /** Reads the stocks again. */
    void readAgain();
    /** Whether they are still being read or changed. */
    bool isReading() const { return m_reading.isRunning() || m_changing.isRunning(); }
    /** The stocks as read last. */
    const QList<LibraryStock> &stocks() const { return m_shelf.stocks; }
    /** The stock with this ID, which may also name one of the alloys of a metal; null for none. */
    const LibraryStock *find(const QString &id) const;
    /** The files that were ignored, with the reason. */
    const QStringList &problems() const { return m_shelf.problems; }
    /** Why this member cannot change the stocks of the space; empty when they can. */
    const QString &refused() const { return m_shelf.refused; }

    /** Whose library a change goes into. */
    enum class Whose { mine, space };
    /** Whether there is a folder for that library. */
    bool has(Whose whose) const { return !folder(whose).isEmpty(); }
    /** Keeps other sizes of a stock in a library; changed() tells how it went. */
    void saveSizes(Whose whose, const StockFacts &stock, const StockSize &actual);
    /** Adds a stock with another name and these sizes, otherwise like one that is there; `inInches` groups a metal. */
    void add(Whose whose, const QString &name, const StockFacts &like, const StockSize &actual, bool inInches);
    /** Takes away what a library says about a stock, so that the sizes before count again. */
    void remove(Whose whose, const QString &id);

signals:
    /** The stocks were read. */
    void read();
    /** A change was made, or refused with the reason; the stocks are read again after it. */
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
        QList<LibraryStock> stocks;
        QStringList problems;
        QString refused;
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
