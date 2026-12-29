/**
 * @file
 * What a sketch mode keeps in the 3D view.
 */
#pragma once

#include "shape_placing.h"
#include "sketch_arrows.h"
#include "sketch_clash.h"
#include "sketch_constrain.h"
#include "sketch_corners.h"
#include "sketch_dimension.h"
#include "sketch_edits.h"
#include "sketch_face_tint.h"
#include "sketch_from_part.h"
#include "sketch_marks.h"
#include "sketch_origin.h"
#include "sketch_overlays.h"
#include "sketch_pace.h"
#include "sketch_pattern.h"
#include "sketch_picks.h"
#include "sketch_project.h"
#include "sketch_sizes.h"
#include "sketch_text.h"
#include "sketch_tool.h"
#include "sketch_tools.h"
#include "sketch_values.h"
#include "value_in_place.h"
#include "viewport.h"

#include <QAction>
#include <QObject>
#include <QString>

#include <vector>

class Project;
class SketchRules;

/**
 * All that works in the view for a SketchMode, as one piece: it goes with the mode or with the view (Viewport::keep()), whichever is
 * deleted first.
 *
 * **The rule: whatever refers to the view, or to something in it, is a member here, below everything that it refers to itself.** C++
 * deletes members from the last to the first, so nothing here can outlive what it uses, and nobody has to ask whether it is still there.
 */
class SketchHelpers : public QObject {
    Q_OBJECT
public:
    /** The project and the rules must live longer; the view deletes this when it goes first. */
    SketchHelpers(Project &project, SketchRules &rules, Viewport &view, QObject *parent);

    Viewport &view;
    SketchFaceTint face; ///< Under the sketch, where that lies on a face.
    SketchValues values; ///< The fields at the pointer, for the tools that draw and for those that change.
    ValueInPlace field;  ///< The field on the label of a size.
    SketchTools drawing;
    SketchPace pace; ///< When a drag is rebuilt (R-HIST-016 C3, R-HIST-017).
    SketchPicks picks;
    SketchMarks marks;
    SketchCorners corners; ///< The badges of the corners of the selected shape, and what the Corners panel changes.
    SketchClash clash; ///< The card about a rule that fights others.
    SketchArrows arrows;
    SketchConstrain constrain;
    SketchOrigin origin; ///< The ways to the point that the sketch counts from.
    SketchSizes sizes; ///< The menu of a size, and where else its value is used.
    SketchDimension measuring;
    SketchEdits edits;
    SketchProject projecting; ///< Edges of the model, and the links to them.
    SketchFromPart fromPart;  ///< Project ▸ From part: named features of a part.
    SketchOverlays overlays;  ///< Other sketches in this one: added to it, or shown as a reference.
    ShapePlacing shapes;      ///< The shape of a library part on the pointer.
    SketchPattern pattern;    ///< Repeats shapes, and writes the count beside each pattern.
    SketchText text;          ///< A line of text that is being written or changed.
    QAction enter; ///< Enter in the view.

    /**
     * The families of tools in the order in which SketchMode asks them: edits, drawing, measuring, projecting, fromPart, overlays, shapes, pattern, text. The first that has a
     * tool on names the tool and the hint; Esc and Enter go to each in turn until one takes them (SCR-SKETCH-01.I2), so the order
     * decides what they do. Edits come first, as Trim with T held is on top of the others.
     */
    const std::vector<SketchTool *> &tools() const { return m_tools; }
    /** The family that has a tool by its ID; null for none. */
    SketchTool *familyOf(const QString &tool) const;
    /** The first family in the order that has a tool on; null for none. */
    SketchTool *familyOn() const;
    /**
     * Adds a family at the end of the order, with its signals `changed()` and `said(const QString &)`. It must live as long as this:
     * a member, or a child of this.
     */
    template <class Family> void add(Family &family) {
        m_tools.push_back(&family);
        connect(&family, &Family::changed, this, &SketchHelpers::toolChanged);
        connect(&family, &Family::said, this, &SketchHelpers::toolSaid);
    }

signals:
    /** A family switched a tool on or off, or has another hint. */
    void toolChanged();
    /** Something that the hint bar should say for a while, from a family. */
    void toolSaid(const QString &note);

private:
    std::vector<SketchTool *> m_tools;
};
