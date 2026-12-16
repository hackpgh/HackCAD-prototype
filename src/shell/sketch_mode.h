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
#include "sketch_offer.h"
#include "sketch_rules.h"
#include "tool_register.h"
#include "viewport.h"
#include "view_layer.h"

#include <QObject>
#include <QPointer>

#include <memory>
#include <optional>

/**
 * The sketch mode of the Model workspace, SCR-SKETCH-01: the tool Sketch, which attaches a new sketch to a face or a plane
 * (FL-SKETCH-01), and the sketch that is open in the 3D view, with its drawing tools.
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
    bool isPicking() const { return m_picking != Picking::nothing; }
    /** What the hint bar says now; empty when neither of both is going on. */
    QString hint() const;
    /** Whether the hint is for everybody, as it says how to go on or what is wrong. */
    bool hintIsNeeded() const { return isPicking() || !m_note.text().isEmpty() || m_rules->question() || isCrossing() || !lostHint().isEmpty(); }
    /** The drawing tool that is on; empty for none. */
    QString tool() const;
    /** The tools, and what is selected in the sketch. These and the marks are there as long as the view is. */
    const SketchTools &drawing() const { return m_helpers->drawing; }
    const SketchEdits &edits() const { return m_helpers->edits; }
    const SketchPicks &picks() const { return m_helpers->picks; }
    /** The rules of the open sketch, their marks in the view, and the ways to more of them. */
    SketchRules &rules() const { return *m_rules; }
    const SketchProject &projecting() const { return m_helpers->projecting; }
    SketchMarks &marks() const { return m_helpers->marks; }
    SketchConstrain &constrain() const { return m_helpers->constrain; }
    /** Where the open sketch lies, for people, such as "On a face of Extrude 1". */
    QString whereItLies() const;
    /** The part that gets the next sketch; nothing happens for an unknown one. */
    void setPart(const QString &part) { m_part = part; }

    /** Adds the open sketch, and what the next one can lie on. */
    void draw(render::View &view, const ViewColours &colours) override;
    /** Lights what the next sketch can lie on, or the region under the pointer. */
    void hover(const std::optional<QPointF> &at) override;
    /** Takes a click that says where a sketch lies. */
    bool click(const QPointF &at) override;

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

private:
    enum class Picking { nothing, create, attach };
    /** Something in the view that a sketch can lie on. */
    struct Target {
        std::optional<render::Hit> face;
        QString plane; ///< One of the origin planes, when it is no face.
        bool operator==(const Target &other) const;
    };

    void begin();
    void end();
    void read();
    void look();
    void pick(const Target &target);
    void take(const render::Hit &face);
    void create(const QJsonObject &attachment, const QJsonObject &onto, const std::optional<render::Vec3> &at = {});
    void attach(const QJsonObject &attachment);
    void offer(const QString &fit, const QList<SketchOffer> &offers, const render::Vec3 &point);
    void closeOffer();
    void enter();
    void share();
    void shareKeys();
    void showStates();
    void removeUnused(const QString &sketch);
    bool isCrossing() const;
    QString lostHint() const;
    QString linkHint() const;
    void say(const QString &note);
    std::optional<Target> targetAt(const QPointF &at) const;
    std::optional<render::Vec3> pointOf(const render::Item &face) const;
    QString partForNew() const;

    Project &m_project;
    Selection &m_selection;
    ToolRegister &m_tools;
    SketchCanvas m_canvas;
    std::optional<SketchState> m_sketch;
    std::optional<Viewport::Place> m_before; ///< Where the view was when the sketch was opened.
    std::optional<render::Vec3> m_clicked; ///< The point that the plane of the open sketch was put through, so that it is in sight.
    Picking m_picking = Picking::nothing;
    std::optional<Target> m_target; ///< What the pointer is on while picking.
    std::shared_ptr<const render::Body> m_lit; ///< The origin plane that the pointer is on.
    SketchNote m_note{this};
    SketchRules *m_rules;
    QPointer<SketchHelpers> m_helpers; ///< The only way to the view. Null once that is gone, and then no sketch is open.
    QString m_part;
    QString m_last; ///< The tool that was on last, for Space.
    /** The sketch that was made last, and what undo said then. */
    struct Made {
        QString sketch, command, name;
    } m_made;
    QPointer<SketchOfferPopup> m_offer;
};
