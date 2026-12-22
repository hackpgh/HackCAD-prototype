/**
 * @file
 * The library parts as the shell shows them (R-LIB-001, R-LIB-002): read by the core, searched, and their details.
 */
#pragma once

#include "hackcad/hc_api.h"

#include <QColor>
#include <QImage>
#include <QList>
#include <QSize>
#include <QString>
#include <QStringList>

#include <memory>

/** One reading of the library: the built-in parts, those of the space folder and the member's own. Nothing in its parts changes. */
class LibraryParts {
public:
    /** One part, as hc_library_text() has it. */
    struct Part {
        QString id, name, version, shelf, origin, source, standard, shownSize;
        QStringList tags, sizes;
        bool sourceStated = false, bought = false;
    };
    /** A file that was not read, and why. */
    struct Problem {
        QString file, reason;
    };
    /** One setting of a size. */
    struct Setting {
        QString name, text;
    };

    /** Reads the library; the folders may be empty or missing. On any thread. */
    LibraryParts(const QString &spaceFolder, const QString &memberFolder);

    const QList<Part> &parts() const { return m_parts; }
    const QList<Problem> &problems() const { return m_problems; }
    /** The part with an ID, or null. */
    const Part *part(const QString &id) const;

    /**
     * The IDs of the parts that a search finds on all shelves, those of the shelves shown first (R-LIB-002 C2, C3); every part
     * for an empty text. On the window's thread.
     */
    QStringList search(const QString &text, const QStringList &shownShelves) const;
    /** The settings of a size, as the part exposes them; empty when the core cannot give them. On the window's thread. */
    QList<Setting> settings(const QString &id, const QString &size) const;
    /**
     * A picture of a part in one size: flat-shaded, seen from the front, the right and above, on a clear ground; a null image when the
     * part does not build. Reads nothing that changes, so that a worker may call it while the window searches.
     */
    QImage picture(const QString &id, const QString &size, QSize pixels, const QColor &colour) const;

private:
    struct Free {
        void operator()(hc_library *library) const { hc_free_library(library); }
    };

    std::unique_ptr<hc_library, Free> m_library;
    QList<Part> m_parts;
    QList<Problem> m_problems;
};
