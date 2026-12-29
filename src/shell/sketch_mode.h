/**
 * @file
 * Starting, opening and leaving a sketch.
 */
#pragma once

#include "project.h"
#include "selection.h"
#include "sketch_canvas.h"
#include "sketch_helpers.h"
#include "sketch_note.h"
#include "sketch_placement.h"
#include "sketch_rules.h"
#include "tool_register.h"
#include "viewport.h"
#include "view_layer.h"

#include <QObject>
#include <QPointer>

#include <optional>

class SketchTurning;

/**
 * The sketch mode of the Model workspace, SCR-SKETCH-01: the sketch that is open in the 3D view, with its tools. Where a new sketch
 * lies, or another face for the open one (FL-SKETCH-01), is asked by its SketchPlacement.
 */
class SketchMode : public QObject, public ViewLayer {
    Q_OBJECT
public:
    /**
     * Works in a view, as its lowest layer. The others must live longer, but the view may be deleted first: the sketch is left
     * then, and nothing can be opened any more.
     */
    SketchMode(Project &project, Selection &selection, ToolRegister &tools, Viewport &viewport);
    /** Takes its helpers out of the view, while the rules that they refer to are still here. */
    ~SketchMode() override;

    /** The sketch that is open, as it is now. */
    const std::optional<SketchState> &sketch() const { return m_sketch; }
    /** Whether the next click in the view says where a sketch lies. */
    bool isPicking() const { return m_placement && m_placement->isPicking(); }
    /** What asks where a new sketch lies; null once the view is gone. */
    SketchPlacement *placement() const { return m_placement; }
    /** What the hint bar says now; empty when neither of both is going on. */
    QString hint() const;
    /** Whether the hint is for everybody, as it says how to go on or what is wrong. */
    bool hintIsNeeded() const {
        return isPicking() || !m_note.text().isEmpty() || m_rules->question() || isCrossing() || !lostHint().isEmpty() || isLarge() || !turningProblem().isEmpty();
    }
    /** The drawing tool that is on; empty for none. */
    QString tool() const;
    /** The tools, and what is selected in the sketch. These and the marks are there as long as the view is. */
    const SketchTools &drawing() const { return m_helpers->drawing; }
    const SketchEdits &edits() const { return m_helpers->edits; }
    /** The fields at the pointer that the tools share, SCR-SKETCH-01.E4. */
    SketchValues &values() const { return m_helpers->values; }
    const SketchPicks &picks() const { return m_helpers->picks; }
    /** The rules of the open sketch, their marks in the view, and the ways to more of them. */
    SketchRules &rules() const { return *m_rules; }
    const SketchProject &projecting() const { return m_helpers->projecting; }
    SketchMarks &marks() const { return m_helpers->marks; }
    SketchConstrain &constrain() const { return m_helpers->constrain; }
    /** The corners of the selected shape, SCR-SKETCH-03. */
    SketchCorners &corners() const { return m_helpers->corners; }
    /** The other sketches in this one, DLG-SKETCH-05. */
    SketchOverlays &overlays() const { return m_helpers->overlays; }
    /** The shape of a library part on its way into the sketch, R-LIB-019. */
    ShapePlacing &shapes() const { return m_helpers->shapes; }
    /** The tool Sketch pattern, and what its panel changes with it, R-SKT-014. */
    SketchPattern &patterns() const { return m_helpers->pattern; }
    /** The line of text that is being written, SCR-SKETCH-05. */
    SketchText &text() const { return m_helpers->text; }
    /** The open sketch as the profile of a turned part, SCR-WOOD-06. */
    SketchTurning &turning() const { return *m_turning; }
    /** Where the open sketch lies, for people, such as "On a face of Extrude 1". */
    QString whereItLies() const;
    /** The part that gets the next sketch; nothing happens for an unknown one. */
    void setPart(const QString &part);

    /** The view shows the model as it was before a step, by its ID, so that the face of the sketch is tinted as it is there; empty for now. */
    void showBefore(const QString &step);

    /** Adds the open sketch, over its face. */
    void draw(render::View &view, const ViewColours &colours) override;
    /** What the edges of the view say of the open sketch, as last drawn. */
    const SketchRulers &rulers() const { return m_canvas.rulers(); }
    /** The mark at the point that the sketch counts from, as the last picture has it. */
    const SketchOriginMark &originMark() const { return m_canvas.originMark(); }
    /** Only the sketch can be picked while one is open, but for its tools that take something of the model (R-SKT-057 C1, C3). */
    bool coversModel() const override { return m_sketch && !isPicking(); }
    /** Lights the region under the pointer. */
    void hover(const std::optional<QPointF> &at) override;

public slots:
    /** Opens a sketch, SCR-SKETCH-01.I1, and looks straight at it. */
    void open(const QString &sketch);
    /** Switches to a drawing tool of the open sketch, or switches it off when it is on. */
    void useTool(const QString &tool);
    /** Makes the selected shapes construction, or normal again when all of them are construction (R-SKT-008 C10). */
    void switchConstruction();
    /** Ends the tool and selects all that can still change (R-SKT-021 C6). */
    void selectFree();
    /** Gives what is selected a rule, by its ID, or says what it needs (R-SKT-019 C5). */
    void useRule(const QString &rule);
    /** Ends the open sketch and looks at the model as before. One with nothing in it goes away (R-SKT-015 C7). */
    void finish();
    /** Ends everything where it is, because another project is shown. */
    void leave();
    /** Lets the member click another face for the open sketch, SCR-SKETCH-01.S7. */
    void pickFace();
    /** One step of Esc, SCR-SKETCH-01.I2. */
    void escape();

signals:
    /** Another sketch, another state of it, another tool or selection in it, or another hint. */
    void changed();
    /** Tolerance… was chosen for a dimension of the open sketch. */
    void toleranceWanted(const QString &sketch, const QString &rule);

private:
    void read();
    void look();
    void enter();
    void share();
    void shareKeys();
    void showStates();
    bool isCrossing() const;
    /** Whether a drag waits for its end to rebuild the part, which is large (R-HIST-017 C2). */
    bool isLarge() const { return m_sketch && m_helpers && m_helpers->pace.isOnRelease(); }
    QString shapesHint() const;
    QString lostHint() const;
    QString linkHint() const;
    QString turningHint() const;
    /** What is wrong with the turning profile, once something of it is drawn. */
    QString turningProblem() const;
    void say(const QString &note);

    Project &m_project;
    Selection &m_selection;
    ToolRegister &m_tools;
    SketchCanvas m_canvas;
    std::optional<SketchState> m_sketch;
    std::optional<Viewport::Place> m_before; ///< Where the view was when the sketch was opened.
    std::optional<render::Vec3> m_clicked; ///< The point that the plane of the open sketch was put through, so that it is in sight.
    SketchNote m_note{this};
    SketchRules *m_rules;
    SketchTurning *m_turning;
    QPointer<SketchHelpers> m_helpers; ///< The only way to the view. Null once that is gone, and then no sketch is open.
    QPointer<SketchPlacement> m_placement; ///< A child of the helpers, which goes with them.
    QString m_last; ///< The tool that was on last, for Space.
};
