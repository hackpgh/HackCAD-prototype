/**
 * @file
 * What every family of tools of an open sketch offers to SketchMode.
 */
#pragma once

#include "sketch_canvas.h"
#include "sketch_rules.h"
#include "view_layer.h"

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

#include <optional>

/** What was selected in the sketch when a tool that begins with it was switched on (SketchTool::takesSelection()). */
struct SketchSelected {
    QList<SketchItem> items; ///< As SketchPicks has them: shapes and points of shapes.
    QStringList shapes;      ///< The whole shapes among them, in the order of the sketch.
};

/**
 * A family of tools of an open sketch, such as the tools that draw (SketchTools) or Dimension (SketchDimension). SketchMode knows the
 * families only through this: it asks them in the order of SketchHelpers::tools() which tool is on, what the hint bar says, and what
 * Esc and Enter do (SCR-SKETCH-01.I2), switches on the one that has a tool and the others off, and gives them the sketch.
 *
 * A new family implements this, has the signals `changed()` and `said(const QString &)`, and is added to the list in SketchHelpers;
 * SketchMode does not change. A family is a layer of the view, which SketchMode shows while a sketch is open.
 */
class SketchTool : public ViewLayer {
public:
    /** Whether a tool, by the ID that the sketch bar gives it, is one of this family. */
    virtual bool has(const QString &tool) const = 0;
    /** The tool of this family that is on; empty for none. */
    virtual QString active() const = 0;
    /** Switches to one of its tools, or off when that is on already; `selected` is empty unless takesSelection(). */
    virtual void use(const QString &tool, const SketchSelected &selected) = 0;
    /** Switches off whatever tool of it is on; nothing happens when none is. */
    virtual void switchOff() = 0;
    /** One step of Esc. False when no tool of it is on, and Esc goes on to the next family. */
    virtual bool escape() = 0;
    /** Enter in the view. False when it was not for this family, and Enter goes on to the next one. */
    virtual bool enter() = 0;
    /** Whether something is begun that the next click goes on with. */
    virtual bool hasBegun() const = 0;
    /** What the hint bar says while a tool of it is on. */
    virtual QString hint() const = 0;
    /** Works in a sketch as it is now, or in none. */
    virtual void setSketch(const std::optional<SketchState> &sketch) = 0;

    /** Whether its tools begin with what is selected, which the sketch then lets go of. */
    virtual bool takesSelection() const { return false; }
    /** Whether a tool of it that is on hides the tools of the other families, as Trim does while T is held. */
    virtual bool isOnTop() const { return false; }
    /** Whether the sizes in the sketch can still be changed while a tool of it is on and nothing is begun. */
    virtual bool letsSizesChange() const { return false; }
};

/**
 * A family of tools that is a QObject: it carries the two signals that SketchMode connects to, so a family that derives from it
 * cannot leave them out.
 */
class SketchToolObject : public QObject, public SketchTool {
    Q_OBJECT
public:
    explicit SketchToolObject(QObject *parent = nullptr) : QObject(parent) {}

signals:
    /** A tool was switched on or off, or has another hint, or something was clicked for it. */
    void changed();
    /** Something that the hint bar should say for a while. */
    void said(const QString &note);
};

/**
 * What a family that has no buttons on the sketch bar, and is on as a state, declares of SketchTool beside has() and active(): use()
 * does nothing, switchOff() is its private end(), and nothing is ever begun.
 */
#define SKETCH_STATE_TOOL_OVERRIDES                                                                                                           \
    void use(const QString &, const SketchSelected &) override {}                                                                             \
    void switchOff() override { end(); }                                                                                                      \
    bool escape() override;                                                                                                                   \
    bool enter() override;                                                                                                                    \
    bool hasBegun() const override { return false; }                                                                                          \
    QString hint() const override;                                                                                                            \
    void setSketch(const std::optional<SketchState> &sketch) override;
