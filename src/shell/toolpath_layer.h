/**
 * @file
 * Where the bit goes, in the 3D view of the CAM tab (R-CAM-009 C10, R-CAM-010 C7, SCR-CAM-01 E7).
 */
#pragma once

#include "cam_paths.h"
#include "view_layer.h"

#include <QHash>
#include <QList>
#include <QObject>
#include <QSet>
#include <QString>

#include <memory>

class Viewport;
class WorkspaceSwitch;

/**
 * Draws the paths of the operations of one setup: a solid line where the bit cuts and a dotted one where it goes above the blank. With an
 * operation selected the others are faded, and crosses mark the places where its bit does not get to. Only on the CAM tab.
 */
class ToolpathLayer : public QObject, public ViewLayer {
    Q_OBJECT
public:
    /** Adds itself to the view. */
    ToolpathLayer(Viewport &viewport, WorkspaceSwitch &workspaces, QObject *parent);

    /** Takes the paths of a job, or none. */
    void setPaths(const QList<OperationPath> &paths);
    /** Shows the paths of these operations, all of them alike when none is selected. */
    void show(const QSet<QString> &operations, const QString &selected);

    /** How an operation is drawn. */
    struct Drawn {
        std::shared_ptr<const render::Body> cuts, above, marks; ///< Null when it has none.
        float strength = 0; ///< 1 is full strength; 0 when it is not drawn.
    };
    Drawn drawn(const QString &operation) const;

    void draw(render::View &view, const ViewColours &colours) override;

private:
    Viewport &m_viewport;
    WorkspaceSwitch &m_workspaces;
    QHash<QString, Drawn> m_bodies; ///< By operation; without the strength.
    QSet<QString> m_shown;
    QString m_selected;
};
