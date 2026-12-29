/**
 * @file
 * The 3D view of the main window.
 */
#pragma once

#include "camera_keys.h"
#include "camera_turn.h"
#include "cut.h"
#include "project.h"
#include "renderer.h"
#include "scene.h"
#include "selection.h"
#include "settings.h"
#include "view_corner.h"
#include "view_layer.h"
#include "view_modes.h"

#include <QElapsedTimer>
#include <QImage>
#include <QList>
#include <QPointer>
#include <QTimer>
#include <QWidget>

#include <functional>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

class QAction;
class QLabel;

/** The names of the renderer that the viewport's own files use; `using namespace` of it in an unnamed namespace of a .cpp. */
namespace viewport_names {
using render::Camera;
using render::Item;
using render::Kind;
using render::StandardView;
using render::Vec2;
using render::Vec3;
} // namespace viewport_names

/**
 * The viewport, SCR-SHELL-02.E7, with the view controls of SCR-SHELL-06. It shows the bodies of a project, moves the camera and
 * turns clicks into a selection.
 *
 * With a display, the renderer draws straight into the widget's own window. Without one, as in most tests, and on
 * Wayland, it draws a picture, which the widget then paints.
 */
class Viewport : public QWidget {
    Q_OBJECT
public:
    /** For tests: what the view does without. */
    enum class Without {
        Nothing,
        Graphics,      ///< As on a computer without a graphics device.
        ProjectBodies, ///< It shows only what setBodies() gives it, as the left side of the Split view.
    };

    /** Shows a project and its selection, which must both live longer. */
    Viewport(Project &project, Selection &selection, QWidget *parent = nullptr, Without without = Without::Nothing);
    ~Viewport() override;

    /** The actions of the View menu: the standard views with the keys 1 to 7, the projection, "Zoom to fit" and what was added. */
    const QList<QAction *> &viewActions() const { return m_actions; }
    /** Puts an action at the end of those of the View menu; before the menu is made. */
    void addViewAction(QAction *action) { m_actions << action; }
    /** Lets Zoom to fit take these points, when there are any, instead of the selection's (R-VIEW-018 C2). */
    void setFramedPoints(std::function<std::vector<render::Vec3>()> points) { m_framedPoints = std::move(points); }
    /** The points of what is selected, else of the whole model, else of the origin planes. */
    std::vector<render::Vec3> pointsToFit() const;

    /** Chooses which mouse buttons move the camera. */
    void setNavigation(Navigation navigation) { m_navigation = navigation; }
    /** Which mouse buttons move the camera. */
    Navigation navigation() const { return m_navigation; }

    /** Lets something work in the view, above what the view does itself, until either of them is deleted. */
    void addLayer(ViewLayer &layer, ViewLayer::Rank rank) { m_layers.add(layer, rank); }
    /**
     * Lets a helper go with the view. **Whatever keeps a reference to the view, or to something in it, is given here or is a member of
     * what is given here**: the view deletes it before anything of its own, unless its owner has done so already.
     */
    void keep(QObject &helper) { m_helpers << &helper; }
    /**
     * Keeps a widget over the view that only screen readers and tests meet, as the view corner: where the renderer draws into the window, Qt
     * would paint its place as an empty box over the picture (#250), so it gets a window of its own that stays unseen.
     */
    void keepUnseen(QWidget &widget) const {
        if (!drawsIntoWindow())
            return;
        widget.setAttribute(Qt::WA_DontShowOnScreen);
        widget.setAttribute(Qt::WA_DontCreateNativeAncestors);
        widget.setAttribute(Qt::WA_NativeWindow);
    }

    /** The buttons "Pan" and "Orbit". */
    ViewModes &modes() const { return *m_modes; }

    /** The view cube or the axis widget, with the button that swaps them. */
    ViewCorner &corner() const { return *m_corner; }

    /** Shows a body that is in no project, or takes it away when the mesh is null. */
    void setBody(const QString &id, const hc_mesh *mesh);
    /** Shows these bodies instead of those it has. */
    void setBodies(const render::Scene &scene);

    /** Where the model is seen from, also while the view still turns. */
    const render::Camera &camera() const { return m_camera; }
    /** Sees the model from elsewhere, at once. */
    void setCamera(const render::Camera &camera);
    /** Where a view was, to come back to it. */
    struct Place {
        render::Camera camera;
        bool untouched = true; ///< Whether it still frames the model by itself.
    };
    /** Where the view is, or is turning to. */
    Place place() const { return {m_turn.target(), m_untouched}; }
    /** Goes there at once. */
    void setPlace(const Place &place);
    /** Turns and moves there. */
    void goTo(const Place &place);
    /** Whether the view is still turning. */
    bool isMoving() const { return m_turn.isRunning(); }
    /** Whether the camera or a dragged part moved in the last SETTLE_MS, so that a large model may be drawn with lighter meshes. */
    bool isSettling() const { return m_settle.isActive(); }
    /** Something in the scene is being moved: like a move of the camera, it may be drawn with lighter meshes until it stands still. */
    void sceneMoves() { m_settle.start(); }
    /** How long after the camera stops the full meshes come back: well within R-APP-912 C3's 500 ms. */
    static constexpr int SETTLE_MS = 250;
    /** Asks this instead of the system whether less motion is wanted; for tests. */
    void setWantsNoMotion(std::function<bool()> wants) { m_turn.setWantsNoMotion(std::move(wants)); }
    /** Whether less motion is wanted: nothing in the view then moves by itself, it jumps. */
    bool wantsNoMotion() const { return m_turn.wantsNoMotion(); }
    /** What the pointer is on. */
    const std::optional<render::Item> &hovered() const { return m_hovered; }
    /** What was clicked last, with the point of it; nothing after the bodies have changed. */
    const std::optional<render::Hit> &clicked() const { return m_clicked; }
    /** Ends a box or a click that has begun; false when there was none. */
    bool cancelDrag();
    /**
     * The bodies in the view: none while they are hidden, though they go on changing (R-SKT-048 C3, C5), and those of setStandIn() while
     * it gives some, without those of setHidden().
     */
    const render::Scene &scene() const { return !m_showsBodies ? m_none : m_hidden.empty() ? unfiltered() : m_shown; }
    /** The bodies of the project, whatever the view shows instead. */
    const render::Scene &bodies() const { return m_scene; }
    /**
     * Shows these bodies instead of those of the project, which go on changing behind them, or the project's again with none, as the
     * part at a step of its history while a sketch is open (R-HIST-016 C2).
     */
    void setStandIn(std::optional<render::Scene> scene);
    /**
     * Shows a scene of its own, in which one also selects and which the view frames, as the instances of the assembly (R-ASM-001), or
     * the bodies of the project again with none. What setStandIn() gives lies over it.
     */
    void setOwnScene(std::optional<render::Scene> scene);
    /** Shows the bodies, or leaves them out so that nothing of them is drawn, hovered or picked; the camera and the selection stay. */
    void setShowsBodies(bool shows);
    /** Leaves out the bodies with these IDs, and shows every other one: for the reference parts that the member has hidden. */
    void setHidden(std::set<std::string> bodies);
    /** The bodies that setHidden() leaves out. */
    const std::set<std::string> &hidden() const { return m_hidden; }
    /**
     * Hides one side of a plane of all that is shown, with cut faces where it goes through a body, or shows everything again. Only the
     * picture and what can be picked in it change (R-VIEW-006 C5, C6).
     */
    void setCut(const std::optional<render::Cut> &cut);
    /** The plane of setCut(). */
    const std::optional<render::Cut> &cut() const { return m_cut; }
    /** Draws the bodies in another way (R-VIEW-007). The camera, the selection and the model stay as they are. */
    void setDisplay(render::Display display);
    /** How the bodies are drawn. */
    render::Display display() const { return m_display; }
    /** Draws these bodies see-through while something else is selected, in the shaded displays: they are in front of it (R-VIEW-008). */
    void setInFront(std::set<std::string> bodies);
    /** The bodies that setInFront() has drawn see-through now. */
    const std::set<std::string> &inFront() const { return m_seen.faint; }
    /**
     * What a click at a place takes. In x-ray and wireframe every click at the same place takes what is behind what the last one took,
     * and after the last the first again (R-VIEW-007 C3); otherwise as render::Scene::pick().
     */
    std::optional<render::Hit> pickAt(const QPointF &at) const;
    /** All that clicks at a place can take, in that order. */
    std::vector<render::Hit> hitsAt(const QPointF &at) const;
    /** A click took pickAt(): the next one at this place goes on behind it. */
    void goBehind(const QPointF &at);
    /** The click before is part of a double-click: pickAt() is what that one took. */
    void goBack();
    /** Tells what of setOwnScene() counts as one thing for clicks in x-ray and wireframe, by the ID of a body; empty for what cannot be taken. */
    void setUnits(std::function<QString(const std::string &body)> unitOf) { m_unitOf = std::move(unitOf); }
    /** The meshes whose points a sketch snaps to (R-XCH-008 C6). */
    void setSnapBodies(std::set<std::string> meshes) { m_snapBodies = std::move(meshes); }
    const std::set<std::string> &snapBodies() const { return m_snapBodies; }
    /** The point of such a mesh, of those that show, that is in reach of a place in the view. */
    std::optional<render::Vec3> meshPointAt(const QPointF &at) const;
    /** Whether the bodies show. */
    bool showsBodies() const { return m_showsBodies; }
    /** What draws the view. */
    render::Renderer &renderer() { return m_renderer; }
    /** The size of the view in pixels of the screen. */
    render::Size pixelSize() const;
    /** Whether the renderer draws straight into the window. */
    bool drawsIntoWindow() const { return m_window.sort != render::Window::Sort::none; }

    /** Draws the view and gives what came into the window, or into the picture. */
    QImage capture();
    /** Draws the same scene off-screen, at the size of the view. */
    QImage offScreen();
    /** The same without the plane of setCut(), shaded with edges and with nothing see-through: the project as it is, for its picture in a list. */
    QImage wholePicture();

    QPaintEngine *paintEngine() const override;
    QSize sizeHint() const override { return {904, 682}; }
    /** Whether a place is on the view cube, the axis widget or the buttons under it, which take its clicks. */
    bool isOnCorner(const QPointF &at) const;

public slots:
    /** Turns to a standard view. */
    void turnTo(render::StandardView view);
    /** Frames what is selected, or the whole model when nothing is. */
    void zoomToFit();
    /** Changes between perspective and orthographic. */
    void setPerspective(bool on);
    /** Whether O changes between them; in a sketch it is the key of a tool. */
    void setProjectionKey(bool on);

signals:
    /** A new picture is on the screen. */
    void drawn();
    /** hovered() is different. */
    void hoverChanged();
    /** camera() is different. */
    void cameraChanged();

protected:
    bool event(QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void changeEvent(QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    /** What a pressed button does. On the axis widget it is Ball until the pointer has moved far enough, then
     *  Roll; Button is for one in the row under it. */
    enum class Drag { None, Orbit, Pan, Click, Box, Ball, Roll, Button };

    void makeControls();
    void placeControls();
    void modeChanged();
    void showPointer();
    void startGraphics(bool withoutDevice);
    void showProblem();
    void takeBodies(const QStringList &changed, const QStringList &removed);
    void bodiesChanged(bool wasEmpty);
    /** What there is to show, before anything of it is hidden. */
    const render::Scene &unfiltered() const { return m_standIn ? *m_standIn : framed(); }
    /** What is selected in and framed: the bodies of the project, or the scene shown for them. */
    const render::Scene &framed() const { return m_ownScene ? *m_ownScene : m_scene; }
    void filter();
    void dress(render::Scene &scene) const;
    void dressAll();
    void lookThrough();
    bool isAtLastClick(const QPointF &at) const;
    void forgetPicks();
    render::Size viewSize() const { return {double(width()), double(height())}; }
    render::Vec3 modelCentre() const;
    render::Vec3 pivotAt(const QPointF &at) const;
    std::vector<render::Vec3> pointsToFrame() const {
        auto points = m_framedPoints ? m_framedPoints() : std::vector<render::Vec3>{};
        return points.empty() ? pointsToFit() : points;
    }
    void fitAtOnce();
    void turnTo(const render::Direction &direction);
    void cameraMoved();
    void startDrag(Drag drag);
    void zoomAt(const QPointF &at, double factor);
    void hoverAt(const std::optional<QPointF> &at);
    bool pressCorner(const QPointF &at);
    render::View view();
    void addBox(render::View &view) const;
    void announce(const QString &text);

    Project &m_project;
    Selection &m_selection;
    render::Renderer m_renderer;
    render::Window m_window;
    render::Scene m_scene;
    render::Scene m_none;       ///< What is shown of it while the bodies are hidden.
    std::optional<render::Scene> m_standIn; ///< What is shown instead of it, when anything is.
    std::optional<render::Scene> m_ownScene; ///< What setOwnScene() gave.
    std::set<std::string> m_hidden, m_snapBodies;
    render::Scene m_shown; ///< unfiltered() without m_hidden; empty while nothing is hidden.
    std::optional<render::Cut> m_cut; ///< Of all these scenes.
    bool m_showsBodies = true;
    render::Display m_display = render::Display::shaded_edges;
    std::set<std::string> m_inFront; ///< What setInFront() gave; m_seen has those of them that count now.
    render::SeenThrough m_seen;      ///< Of all these scenes.
    /** The place of the last click, how the model was seen then, and how many clicks were made there. */
    struct Clicks {
        QPointF at;
        render::Camera camera;
        std::size_t count = 0;
    };
    Clicks m_clicks;
    std::function<QString(const std::string &)> m_unitOf;

    render::Camera m_camera;
    CameraTurn m_turn{m_camera, *this};
    QTimer m_settle; // runs from each move of the camera, or of a part that is dragged, until it has stood still for SETTLE_MS
    bool m_untouched = true; // the member has not moved the camera, so it goes on framing the model
    Navigation m_navigation = Navigation::SketchUp;

    Drag m_drag = Drag::None, m_clickBecomes = Drag::Orbit; // once the pointer has moved far enough
    bool m_holdsRim = false; // of the axis widget
    QPointF m_pressed, m_last;
    render::Vec3 m_pivot;
    CameraMove m_scrollMove = CameraMove::Zoom; // of the two-finger drag that is going on, or the last one
    bool m_scrollEnded = true;
    bool m_scrollPlain = false; // no key held, and how it moves still chooses between zoom and pan (a wheel at every step)
    std::optional<render::Vec3> m_scrollPivot;
    std::optional<render::Item> m_hovered;
    std::optional<render::Hit> m_hit, m_clicked;
    ViewLayers m_layers;
    QList<QPointer<QObject>> m_helpers; ///< What goes with the view, the last one first.

    QList<QAction *> m_actions;
    std::function<std::vector<render::Vec3>()> m_framedPoints;
    QAction *m_perspective = nullptr;
    QWidget *m_message = nullptr;
    QLabel *m_reason = nullptr;
    ViewCorner *m_corner = nullptr;
    ViewModes *m_modes = nullptr;
};
