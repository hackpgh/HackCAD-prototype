/**
 * @file
 * Who works in the 3D view, and in which order.
 */
#pragma once

#include <QPointF>
#include <Qt>

#include <functional>
#include <optional>
#include <vector>

class QEvent;
class QKeyEvent;
class QMouseEvent;
struct ViewColours;

namespace render {
struct Rectangle;
struct View;
}

class ViewLayers;

/**
 * Something that works in the 3D view on top of the camera, such as a tool: it adds to the picture and may take the pointer and the
 * keys. Viewport::addLayer() puts it into the view; it is taken off when it is deleted, and either may be deleted first. A layer that
 * keeps a reference to the view must not outlive it: see Viewport::keep().
 *
 * What a layer does not take goes to the next one below, and at last to the view itself, which selects and moves the camera. Every
 * function does nothing here, so a layer has only those that it needs.
 */
class ViewLayer {
public:
    /**
     * The order, the lowest first. The higher one is asked first about a press, a key and a click, and draws on top. Of two with the
     * same rank the one that was added later is the higher one.
     */
    enum class Rank {
        ImportedBodies,  ///< The colours of the bodies that came from files; it draws nothing itself (ImportedBodies).
        PrintColours,    ///< The bodies and faces in the colours of their filaments on the Print tab (PrintColours).
        Ground,          ///< The grid on the ground plane, under everything else (GroundGrid).
        BottomView,      ///< What is said and hinted at while the model is seen from below (BottomView).
        BedCheck,        ///< The red outline of the bodies that do not fit on the printer's bed (BedLine).
        TravelEnvelope,  ///< Where the machines of the library move (TravelEnvelope).
        Wires,           ///< The wires between parts that no board joins, and picking the pins of a new one (LooseWires).
        LaidStock,       ///< The board or sheet that lies at the origin (StockMode).
        Blank,           ///< The blank of a machining job and its zero on the CAM tab (BlankLayer).
        Toolpaths,       ///< Where the bit goes in the cuts of a machining job (ToolpathLayer).
        Simulation,      ///< The blank of a machining job while it is cut, with the bit (SimulationLayer).
        SketchInPlace,   ///< The selected sketches where they lie, while none is open (SketchInPlace).
        SketchPlacement, ///< The question what a sketch lies on, lit under the shapes (SketchPlacement).
        FinalResult,     ///< The outline of the part as it was when the open sketch was opened, under the sketch (FinalResult).
        Sketch,          ///< The open sketch itself (SketchMode).
        SketchPicks,     ///< Selecting and dragging shapes.
        SketchMarks,     ///< The marks of the rules, which lie over the shapes.
        SketchTools,     ///< Drawing shapes.
        SketchEdits,     ///< Changing shapes: T works on top of every other tool.
        Assembly,        ///< Choosing and moving instances while Assembly is shown, and those whose source is missing (AssemblyPicks).
        Mates,           ///< Picking the two parts of a joint, and the way that it lets one move (MateMode).
        MachinedFaces,   ///< The marks of the machined faces, and the tool that sets them (MachinedMode).
        ModelTool,       ///< A tool of the Model tab: what it picks over the model and what it draws there (ExtrudeMode).
        LibraryPlacing,  ///< A library part that is dragged into the model, and what it cuts away (LibraryPlacing).
        Variants,        ///< The names under the variants shown side by side (VariantsShow).
        OpenEdges,       ///< Where a body that cannot be exported is open (ExportMode).
        Repair,          ///< What a step that needs somebody has lost, and picking another one (RepairMode).
        Measure,         ///< Reading sizes and distances, over everything else, also in an open sketch (MeasureMode).
        Tolerance,       ///< The labels of the sizes that have a tolerance, while its tool is on (ToleranceMode).
        Section,         ///< The plane of the section view and its arrow (SectionMode).
        Tutorial,        ///< The ring around what a tutorial points at (TutorialPointer).
    };

    ViewLayer() = default;
    ViewLayer(const ViewLayer &) = delete;
    ViewLayer &operator=(const ViewLayer &) = delete;
    virtual ~ViewLayer();

    /** Whether the layer draws and gets hover() and click(). Presses and keys reach it also while it is not shown. */
    bool isShown() const { return m_shown; }
    void setShown(bool shown) { m_shown = shown; }

    /** Adds to the picture, over what the lower layers added, or changes it. */
    virtual void draw(render::View &, const ViewColours &) {}
    /** The pointer is at a place, with no button down, or on nothing. Every layer hears it. */
    virtual void hover(const std::optional<QPointF> &) {}
    /**
     * A button goes down, also for the second click of a double-click (`twice`). True takes it: until that button is up, the moves and
     * the release are for this layer and no other, and the other buttons are for the view.
     */
    virtual bool press(const QMouseEvent &, [[maybe_unused]] bool twice) { return false; }
    /**
     * The pointer moves: during a press that the layer took, or with no such press at all. True keeps it from the view, which would
     * move the camera or call hover().
     */
    virtual bool move(const QMouseEvent &) { return false; }
    /** The button of a press that the layer took is up. False lets the view hear it too. */
    virtual bool release(const QMouseEvent &) { return false; }
    /** A click that no layer took as a press, as with Alt, before it selects something in the model. True takes it. */
    virtual bool click(const QPointF &) { return false; }
    /**
     * Whether the layer shows something of the selection that a click or a box on no part of the model leaves selected, as a selected
     * sketch (R-SKT-047 C8): the view then clears the selection only on another pick, Esc or the lists.
     */
    virtual bool keepsSelection() const { return false; }
    /**
     * Whether nothing of the model lights up or can be selected in the view, as in an open sketch (R-SKT-057 C1): a click there is as
     * one on an empty place, and a box selects no body.
     */
    virtual bool coversModel() const { return false; }
    /**
     * A box was drawn, before it selects bodies; `crosses` when it was drawn to the left and so also takes what it only crosses. True
     * takes it.
     */
    virtual bool box(const render::Rectangle &, [[maybe_unused]] bool crosses) { return false; }
    /** A key goes down or up, or asks whether it is a shortcut (QEvent::ShortcutOverride, which has to be accepted). True takes it. */
    virtual bool key(QKeyEvent &) { return false; }
    /** The keys go elsewhere from now on, so nobody will hear that one goes up. Every layer hears it. */
    virtual void keysLost() {}

private:
    friend class ViewLayers;
    ViewLayers *m_layers = nullptr; ///< Where it is listed.
    bool m_shown = true;
};

/** What a layer that takes a press and follows it declares of ViewLayer: it draws, hears the pointer, and takes press, moves and release. */
#define VIEW_LAYER_DRAG_OVERRIDES                                                                                                             \
    void draw(render::View &view, const ViewColours &colours) override;                                                                       \
    void hover(const std::optional<QPointF> &at) override;                                                                                    \
    bool press(const QMouseEvent &event, bool twice) override;                                                                                \
    bool move(const QMouseEvent &event) override;                                                                                             \
    bool release(const QMouseEvent &event) override;

/** What a layer that takes presses and keys declares of ViewLayer: it draws, hears the pointer, and takes press, release and keys. */
#define VIEW_LAYER_KEY_OVERRIDES                                                                                                              \
    void draw(render::View &view, const ViewColours &colours) override;                                                                       \
    void hover(const std::optional<QPointF> &at) override;                                                                                    \
    bool press(const QMouseEvent &event, bool twice) override;                                                                                \
    bool release(const QMouseEvent &event) override;                                                                                          \
    bool key(QKeyEvent &event) override;

/** The layers of one view. A layer may be added or deleted at any time, also by what another one does just then. */
class ViewLayers {
public:
    ViewLayers() = default;
    ViewLayers(const ViewLayers &) = delete;
    ViewLayers &operator=(const ViewLayers &) = delete;
    ~ViewLayers();

    void add(ViewLayer &layer, ViewLayer::Rank rank);
    void remove(ViewLayer &layer);

    /** Gives the layers an event of the view before the view gets it; true when one of them took it. */
    bool take(QEvent &event);
    bool click(const QPointF &at);
    /** Whether a shown layer keeps the selection from a click or a box on nothing (ViewLayer::keepsSelection()). */
    bool keepsSelection() const;
    /** Whether a shown layer keeps the pointer from the model (ViewLayer::coversModel()). */
    bool coversModel() const;
    bool box(const render::Rectangle &area, bool crosses);
    void hover(const std::optional<QPointF> &at);
    void draw(render::View &view, const ViewColours &colours);

private:
    struct Entry {
        ViewLayer *layer;
        ViewLayer::Rank rank;
    };
    /** A press that a layer took. */
    struct Press {
        ViewLayer *layer; ///< Null when it is gone; the rest of the press is for the view then, and for no other layer.
        Qt::MouseButton button;
    };

    bool press(const QMouseEvent &event, bool twice);
    bool move(const QMouseEvent &event);
    bool release(const QMouseEvent &event);
    bool isListed(const ViewLayer *layer) const;
    /** Calls a function for each layer from the top, until one says true. */
    bool anyOf(const std::function<bool(ViewLayer &layer)> &takes) const;

    std::vector<Entry> m_entries; ///< The lowest first.
    std::optional<Press> m_press;
};
