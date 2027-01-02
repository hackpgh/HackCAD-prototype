/**
 * @file
 * The library parts as the shell shows them (R-LIB-001, R-LIB-002): read by the core, searched, and their details.
 */
#pragma once

#include "hackcad/hc_api.h"

#include <QColor>
#include <QHash>
#include <QImage>
#include <QJsonObject>
#include <QList>
#include <QPointF>
#include <QSize>
#include <QString>
#include <QStringList>

#include <memory>
#include <optional>

namespace render {
class Body;
}

/** One reading of the library: the built-in parts, those of the space folder and the member's own. Nothing in its parts changes. */
class LibraryParts {
public:
    /** The shelf of the router bases (R-LIB-016 C1), which the project type or a tool set has to show. */
    static constexpr auto ROUTER_SHELF = QLatin1StringView("router_bases");
    /** The shelf of finished boards and displays (R-LIB-017, R-ELEC-038). */
    static constexpr auto BOARD_SHELF = QLatin1StringView("boards");

    /** One part, as hc_library_text() has it. */
    struct Part {
        QString id, name, version, shelf, origin, source, standard, shownSize;
        QString owner; ///< Who published it (R-LIB-009 C5); empty for a part that nobody did.
        QString mode; ///< How it is inserted unless people choose: `reference`, `part`, `footprint` or `mount` (R-LIB-004 C4).
        QString process; ///< How it is made: `cut` for a part that is cut to length; empty when it is bought or left to the project.
        QStringList tags, sizes;
        bool sourceStated = false, bought = false;
        bool machine = false; ///< A machine reference: a Reference only (R-LIB-012 C1).
        bool mount = false;   ///< Brings a mount, so it can be inserted as Part + mount (R-ASM-007).
        std::optional<double> foot; ///< Its mount lifts it, as standoffs do: the height in its frame that stands on the face, in mm (R-ELEC-023 C3).
        bool isModule = false;      ///< A finished circuit board, which differs between makers (R-LIB-017 C4).
        QString boardVersion;       ///< Of a module: which one was measured; empty when nobody says.
        QJsonObject spring;         ///< Of a part with a spring (R-MOT-015): what the view `lift_checks` takes as one of its `choices`.
        QString screw;            ///< Of a router base (R-LIB-016 C1): its screw, as `#8-32`; empty when nobody says.
        double hole = 0;          ///< The diameter of its screw holes, in mm; 0 for none.
        double opening = 0;       ///< The diameter of its centre opening, in mm; 0 for none.
        QList<QPointF> holes;     ///< The middles of its screw holes about the bit, in mm.
    };
    /** A file that was not read, and why. */
    struct Problem {
        QString file, reason;
    };
    /** One setting of a size. */
    struct Setting {
        QString name, text;
        bool isLocked = false; ///< The part keeps it as it is (R-LIB-004 C5).
    };

    /** What the library is read from (R-LIB-007): the folders, the local copy of the space library, and the member's name. */
    struct Reading {
        QString space, member, cache, who;
        bool trySpace = true;   ///< False: the local copy only, for a first look while the folder is read.
        int patienceMs = 5000;  ///< How long the space folder may take (C4).
        bool operator==(const Reading &) const = default;
    };
    /** A row of what a new version changes (DLG-LIB-04 E3). */
    struct Change {
        QString what, old, now;
    };
    /** A part sent to the space library (R-LIB-008). */
    struct Request {
        QString id, name, owner, sent;
        QString state;  ///< `waiting` or `returned`.
        QString reason; ///< Why it was returned.
        QString fault;  ///< Why it cannot be read or does not build; empty when it builds.
        QList<Change> changes;
    };
    /** A suggestion to a part of the member's (R-LIB-010 C3). */
    struct Suggestion {
        QString part, number, author, date, text;
        bool copy = false; ///< It comes with a changed copy, which Take over opens.
    };
    /** The space library as this reading found it. */
    struct Space {
        QString state = QStringLiteral("none"); ///< `none`, `reached`, `offline` or `waiting`.
        bool admin = false, askForApproval = false;
        bool mayPublish = false; ///< The member may write a request or a part there (R-LIB-009 C7).
        QList<Request> requests;
        QList<Suggestion> suggestions; ///< The open ones to the member's parts.
        QHash<QString, QStringList> earlier; ///< For the admin: the kept versions of a part, oldest first.
    };

    /** Reads the library; the folders may be empty or missing. On any thread. */
    LibraryParts(const QString &spaceFolder, const QString &memberFolder);
    /** Reads the library with the state of the space library; the space folder takes at most `patienceMs`. On any thread. */
    explicit LibraryParts(const Reading &reading);

    const Space &space() const { return m_space; }
    /** The parts of the requests, for their pictures and settings (DLG-LIB-04 E2). */
    std::shared_ptr<const LibraryParts> requestParts() const;

    const QList<Part> &parts() const { return m_parts; }
    const QList<Problem> &problems() const { return m_problems; }
    /** The part with an ID, or null. */
    const Part *part(const QString &id) const;

    /**
     * The IDs of the parts that a search finds on all shelves, those of the shelves shown first (R-LIB-002 C2, C3); every part
     * for an empty text. On the window's thread.
     */
    QStringList search(const QString &text, const QStringList &shownShelves) const;
    /** The settings of a size, the open ones first, then the locked ones; empty when the core cannot give them. On the window's thread. */
    QList<Setting> settings(const QString &id, const QString &size) const;
    /** The file of a part, as a project keeps it when the part is inserted; empty when the core cannot give it. On the window's thread. */
    QString file(const QString &id) const;
    /**
     * A picture of a part in one size: flat-shaded, seen from the front, the right and above, on a clear ground; a null image when the
     * part does not build. Reads nothing that changes, so that a worker may call it while the window searches.
     */
    QImage picture(const QString &id, const QString &size, QSize pixels, const QColor &colour) const;
    /** A part in one size as the 3D view draws it, in its own coordinates; null when it does not build. As picture(), on any thread. */
    std::shared_ptr<const render::Body> body(const QString &id, const QString &size) const;

private:
    explicit LibraryParts(hc_library *library);
    QJsonObject detailsOf(const QString &id, const QString &size) const;

    struct Free {
        void operator()(hc_library *library) const { hc_free_library(library); }
    };

    std::unique_ptr<hc_library, Free> m_library;
    QList<Part> m_parts;
    QList<Problem> m_problems;
    Space m_space;
};
