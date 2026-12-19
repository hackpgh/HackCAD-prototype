/**
 * @file
 * Brings a chosen step into view: the 3D view glides until what the step drew or changed is in its middle (R-VIEW-017, SCR-SHELL-06 S8).
 */
#pragma once

#include "camera.h"

#include <QObject>
#include <QString>
#include <QStringList>

#include <optional>
#include <vector>

class Project;
class StepPictures;
class Viewport;

/**
 * Where the camera goes so that points come to the middle of a view of this size (C4 to C6): nowhere when the rectangle that holds
 * them on the screen has its centre within 15 % of the width and height of the middle and lies inside the view less 7.5 % of its
 * smaller side; otherwise the same camera, as far from the points or farther, with that rectangle's centre in the middle and,
 * when it did not fit, just inside that margin. Its direction, tilt and projection stay.
 */
std::optional<render::Camera> framedCamera(const render::Camera &camera, const render::Size &size, const std::vector<render::Vec3> &points);

/**
 * Brings the area of the steps that became the chosen ones into the 3D view (C1): after the rebuild of a rollback, in the same
 * round as the shape arrives and so before its first picture (C8), and at once when nothing is rebuilt. The first choice also ends
 * the framing of the whole model that a new project starts with (R-VIEW-002 C9).
 */
class StepFraming : public QObject {
    Q_OBJECT
public:
    /** Moves the camera of this view, with the shapes of the steps as these pictures read them; all must live longer. */
    StepFraming(Project &project, Viewport &view, const StepPictures &pictures, QObject *parent = nullptr);

    /**
     * Brings these steps of a part into view, or the part's bodies for none; when `afterRebuild`, once the rebuild that a rollback
     * started has ended.
     */
    void bring(const QString &part, const QStringList &steps, bool afterRebuild);

    /** The area of interest of these steps of a part, or of the part for none (C2, C3); empty when there is nothing to show. */
    std::vector<render::Vec3> areaOf(const QString &part, const QStringList &steps) const;

private:
    void bringNow();
    std::vector<render::Vec3> stepArea(const QString &step) const;
    std::vector<render::Vec3> partArea(const QString &part) const;

    Project &m_project;
    Viewport &m_view;
    const StepPictures &m_pictures;
    QString m_part;         ///< The part of the steps to bring.
    QStringList m_steps;    ///< Those steps; none for the part.
    bool m_pending = false; ///< Whether they are still to be brought.
    bool m_waits = false;   ///< Whether they wait for the end of a rebuild.
};
