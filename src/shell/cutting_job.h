/**
 * @file
 * The lines of a sketch or a flat face as a DXF or SVG file for a laser or a cutter (R-XCH-010 to R-XCH-013), through the C
 * interface: the profiles, the check of the contours, closing gaps and writing the file.
 */
#pragma once

#include "hackcad/hc_api.h"

#include <QByteArray>
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QPointF>
#include <QPolygonF>
#include <QRectF>
#include <QString>
#include <QStringList>

/** A cutting profile as the dialog offers it: built in or of the space (R-XCH-013). */
struct CutProfile {
    QString id, name;
    QString format; ///< `dxf` or `svg`, proposed.
    QString owner;  ///< `builtIn` or `space`.
    double kerf = 0;
    QJsonObject layers; ///< `cut_layers` of hc_schema.json: name, colour and width of cut, score and engrave.
};

/** The profiles there are, and the files of the space that were ignored. */
struct CutProfiles {
    QList<CutProfile> profiles;
    QStringList problems; ///< "file: reason".
    bool reached = true;  ///< False when the space's folder did not answer in time.
};

/** Reads the built-in profiles and those in `cutting` of the space's folder; an empty folder for none. */
CutProfiles loadCutProfiles(const QString &spaceFolder);

/** A contour as it is drawn and as it would be cut. */
struct CutContour {
    QString key, name;
    QString role;      ///< `outline`, `hole`, `line` or `engraving`.
    QString proposed;  ///< `cut`, `score`, `engrave` or `leave_out`.
    QString operation; ///< The same, as it is now.
    bool closed = false;
    QPolygonF points, cut; ///< In mm, y up; `cut` after the kerf.
};

/** A gap between two open ends. */
struct CutGap {
    int index = 0; ///< For closeCuttingGaps().
    double size = 0;
    QPointF from, to;
};

/** An outline that the kerf cannot cut. */
struct CutTrouble {
    QString contour, reason; ///< The name of the contour, and why.
    double width = 0;
};

/** What checkCutting() found. */
struct CutReport {
    QList<CutContour> contours;
    int closed = 0, open = 0;
    QList<CutGap> gaps;
    QList<QStringList> duplicates, crossings; ///< Names of contours that lie on each other, or cross.
    QList<CutTrouble> troubles;
    QRectF box; ///< Of all contours, in mm, y up.
    QString problem; ///< Why the check failed; empty when it did not.

    const CutContour *contour(const QString &key) const;
};

/** What the member chose: `cutting_options` of hc_schema.json. */
struct CutOptions {
    QHash<QString, QString> operations; ///< By key of contour; those not named keep the proposed one.
    double kerf = 0;
    QString format = QStringLiteral("dxf"), version = QStringLiteral("2000");
    bool polylines = false;
    QJsonObject layers;
    bool openConfirmed = false;
    QString path; ///< Of the file; empty for a check.

    QByteArray json() const;
};

/** Checks the contours as they would be cut; on the window's thread, at once for the contours of a part. */
CutReport checkCutting(hc_cutting &taken, const CutOptions &options);
/** Closes gaps with straight lines, by their index in the last report; empty when it worked, else why not. */
QString closeCuttingGaps(hc_cutting &taken, const QList<int> &gaps);
/** Writes the file; empty when it worked, else why not, such as "1 open line would be exported as it is: confirm it first." */
QString writeCutting(hc_cutting &taken, const CutOptions &options);
