/**
 * @file
 * Using a sketch again on a face, as a copy or linked to it (R-SKT-039, R-SKT-043, SCR-SKETCH-06.E5, E6, I3).
 */
#pragma once

#include "renderer.h"
#include "sketch_canvas.h"
#include "view_layer.h"
#include "workspace_mode.h"

#include <QJsonObject>
#include <QObject>
#include <QPointF>
#include <QString>

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

class QComboBox;
class QEvent;
class QFrame;
class QKeyEvent;
class QLabel;
class Project;
class SketchLinks;
class SketchPart;
class ToolRegister;
class Viewport;

/**
 * Use here ▸ Copy of the Sketches panel: the member clicks a face, the copy follows the pointer as a ghost by its anchor and snaps to
 * the origin, the corners, the edges and the centre of the face; Rotate 90° or R turns it anticlockwise, Mirror or M mirrors it left to
 * right, the anchor can be chosen (A or the list in the bar), and a click, OK or Enter makes the copy as one step (copy_sketch). Esc
 * ends it at any time and makes nothing (C9). Use here ▸ Linked works the same and makes an instance that follows the sketch; an instance
 * can be placed again on its face later (place_copy), by the anchor that it has.
 *
 * The bar of E6 lies in the hint row while a copy is placed, not over the view (#250 found widgets over the view unreliable).
 */
class SketchCopyMode : public QObject, public WorkspaceMode, public ViewLayer {
    Q_OBJECT
public:
    explicit SketchCopyMode(const ModeHost &host);
    ~SketchCopyMode() override;

    /** A point of the source by which the copy is placed: what copy_sketch is told, its place in the source and its name. */
    struct Anchor {
        QJsonObject json;
        render::Vec2 at;
        QString name;
    };

    /** Starts to copy a sketch: the next click on a face places it there. */
    void begin(const QString &sketch);
    /** The same for an instance that follows the sketch (R-SKT-043 C1). */
    void beginLinked(const QString &sketch);
    /** Moves, turns or mirrors an instance on the face that it is on (R-SKT-043 C3). */
    void placeAgain(const QString &instance);
    /** Ends without making anything. */
    void cancel();
    /** Makes the copy where the ghost is; false when the core refused it, which the hint then says. */
    bool accept();
    /** Turns the ghost by 90° anticlockwise. */
    void rotate();
    /** Mirrors the ghost left to right, as it is seen now. */
    void mirror();
    /** Takes the next anchor of the list. */
    void nextAnchor();

    /** Whether it waits for a face or places the ghost. */
    bool isActive() const { return m_step != Step::nothing; }
    /** Whether a face was picked, so that the ghost follows the pointer. */
    bool isPlacing() const { return m_step == Step::place; }
    /** Where the anchor would go, in the coordinates of the face. */
    const render::Vec2 &position() const { return m_position; }
    int turns() const { return m_turns; }
    bool isMirrored() const { return m_mirrored; }
    const std::vector<Anchor> &anchors() const { return m_anchors; }
    std::size_t anchor() const { return m_anchor; }
    /** Where the shapes of the ghost are, each a line through points in the coordinates of the face; for tests. */
    std::vector<std::vector<render::Vec2>> ghost() const;
    /** The bar with Rotate 90°, Mirror and OK, SCR-SKETCH-06.E6. */
    QFrame &handles() const { return *m_handles; }

    std::optional<QString> hint() const override;
    bool hintIsNeeded() const override { return isActive(); }
    bool wantsEscape() const override { return isActive(); }
    void escape() override { cancel(); }
    void projectStarted() override { cancel(); }
    void workspaceLeft() override { cancel(); }

    void draw(render::View &view, const ViewColours &colours) override;
    void hover(const std::optional<QPointF> &at) override;
    bool click(const QPointF &at) override;
    bool key(QKeyEvent &event) override;

protected:
    /** The menu of an instance in the view (SCR-SKETCH-07.E2). */
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    enum class Step { nothing, face, place };

    /** Forgets the sketch, for the next one or because it is placed. */
    void leave();
    void pickFace(const QPointF &at);
    void follow(const QPointF &at);
    void changed();
    /** The part that gets a copy on a body: the part of that body, or else that of the source. */
    QString partOf(const std::string &body) const;
    void fillAnchors();
    void learnFace(const render::Item &face);

    Project &m_project;
    Viewport &m_view;
    ToolRegister &m_tools;
    SketchLinks &m_links;
    SketchPart *m_sketches; ///< Which draws the selected sketches in the view.
    Step m_step = Step::nothing;
    std::optional<SketchState> m_source;
    std::vector<Anchor> m_anchors;
    std::size_t m_anchor = 0;
    QJsonObject m_attachment;
    QString m_part;
    render::Plane m_plane;
    std::vector<render::Vec2> m_points;             ///< Of the face, to snap to: its origin, corners and centre.
    std::vector<std::vector<render::Vec2>> m_edges; ///< Of the face, to snap to.
    render::Vec2 m_position;
    int m_turns = 0;
    bool m_mirrored = false;
    bool m_linked = false; ///< Whether an instance is made instead of a copy.
    QString m_again;       ///< The instance that is placed again; empty while a new one is made.
    QString m_problem;
    QFrame *m_handles = nullptr;
    QComboBox *m_anchorList = nullptr;
    QLabel *m_anchorLabel = nullptr;
};
