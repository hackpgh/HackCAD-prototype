/**
 * @file
 * The cabinets of a project and their drawers, as the view `cabinets` gives them (R-WOOD-008, R-WOOD-009).
 */
#pragma once

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

#include <optional>

class Project;

/** One panel of a cabinet, or one part of its drawers. */
struct CabinetPart {
    QString role; ///< `top`, `bottom`, `left`, `right`, `back`, or one of a drawer.
    QString name, feature, body;
    QString joint; ///< The step of the joint that holds it; empty for none.
    QString stock, size, problem;
    double offset = 0;
};

/** The drawers of a cabinet. */
struct CabinetDrawers {
    QString feature, name, problem;
    QList<CabinetPart> parts;
    QStringList slides; ///< The bodies of the slides.
};

/** A cabinet. */
struct Cabinet {
    QString feature, name, problem;
    QList<CabinetPart> panels; ///< In the order of the list: top, bottom, left side, right side, back.
    std::optional<CabinetDrawers> drawers;

    /** The panel or the part of a drawer with this step; null for none. */
    const CabinetPart *part(const QString &step) const;
    /** Whether a body is one of its panels, or belongs to its drawers. */
    bool has(const QString &body) const;
};

QList<Cabinet> readCabinets(const Project &project);
