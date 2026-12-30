/**
 * @file
 * What the libraries that are read and changed beside the window share: whose they are, their folders, their jobs and signals.
 */
#pragma once

#include "latest_job.h"

#include <hackcad/hc_api.h>

#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <QString>

#include <utility>

class Settings;

/**
 * A library that HackCAD brings, changed and extended by that of the space and by the member's own. It is read beside the window:
 * first with the local copy of what the space has, then with the space folder, which may be slow or away.
 */
class LibraryShelf : public QObject {
    Q_OBJECT
public:
    /** Whose library a change goes into. */
    enum class Whose { mine, space };
    /** Whether there is a folder for that library. */
    bool has(Whose whose) const { return !folder(whose).isEmpty(); }

signals:
    /** The library was read. */
    void read();
    /** A change was made, or refused with the reason; the library is read again after it. */
    void changed(const QString &refusal);

protected:
    /** What to read. */
    struct Reading {
        QString space, member, cache;
        bool trySpace = false;
        bool operator==(const Reading &) const = default;
    };

    /**
     * The jobs that read and change one library, and what was read last. A library holds it as its last member, so that the threads
     * of the jobs end before the rest goes. `Shelf` is what is read; its isEmpty() says whether it holds nothing.
     */
    template <typename Shelf> class Jobs {
    public:
        /** Reads on the thread of a job. */
        using Read = Shelf (*)(const Reading &);
        /** Changes a library through the core, on the thread of a job. */
        using Change = hc_status (*)(const char *);

        /** Reads nothing yet; `cacheFile` is the place of the local copy below the member's folder. */
        Jobs(LibraryShelf &library, QString cacheFile, Read readShelf, Change changeLibrary)
            : m_library(library), m_cacheFile(std::move(cacheFile)),
              m_reading([readShelf](const Reading &reading, const JobToken &) { return readShelf(reading); },
                        [this](const Reading &reading) { return reading == this->reading(reading.trySpace); },
                        [this](const Reading &reading, Shelf found) {
                            m_shelf = std::move(found);
                            if (!reading.trySpace && !reading.space.isEmpty())
                                m_reading.start(this->reading(true)); // the folder of the space may be slow (R-LIB-007 C4)
                            emit m_library.read();
                        }),
              m_changing(
                  [changeLibrary](const QJsonObject &change, const JobToken &) {
                      const auto text = QJsonDocument(change).toJson(QJsonDocument::Compact);
                      return changeLibrary(text.constData()) == HC_OK ? QString() : QString::fromUtf8(hc_last_error()); // of this thread
                  },
                  [](const QJsonObject &) { return true; }, // a refusal is said even when another change follows
                  [this](const QJsonObject &, const QString &refusal) {
                      readAgain();
                      emit m_library.changed(refusal);
                  }) {}

        const Shelf &shelf() const { return m_shelf; }
        bool isRunning() const { return m_reading.isRunning() || m_changing.isRunning(); }
        void readAgain() { m_reading.start(reading(!m_shelf.isEmpty())); }
        /** Starts a change of one of the two libraries that can be changed. */
        void start(Whose whose, QJsonObject change) {
            change.insert(QStringLiteral("to"), whose == Whose::space ? QStringLiteral("space") : QStringLiteral("mine"));
            change.insert(QStringLiteral("folder"), m_library.folder(whose));
            m_changing.start(std::move(change));
        }

    private:
        Reading reading(bool trySpace) const { return m_library.reading(trySpace, m_cacheFile); }

        LibraryShelf &m_library;
        const QString m_cacheFile;
        Shelf m_shelf;
        LatestJob<Reading, Shelf> m_reading; // last: their threads end before the rest goes
        LatestJob<QJsonObject, QString> m_changing;
    };

    /** The settings must live longer. */
    LibraryShelf(const Settings &settings, QObject *parent) : QObject(parent), m_settings(settings) {}

private:
    Reading reading(bool trySpace, const QString &cacheFile) const;
    QString folder(Whose whose) const;

    const Settings &m_settings;
};
