/**
 * @file
 * The assembly in the 3D view: choosing, dragging and nudging instances, and what is drawn over them (SCR-ASM-01 E4, S3, I4, A2).
 */
#pragma once

#include "renderer.h"
#include "scene.h"
#include "view_layer.h"

#include <QHash>
#include <QObject>
#include <QPointF>
#include <QString>

#include <memory>
#include <optional>

class AssemblyWork;
class Project;
class Viewport;

/**
 * Answers the pointer and the keys while Assembly is shown. A click chooses the instance of the open sub-assembly that it hits, Shift
 * adds one; a double-click opens a sub-assembly in place. A chosen one follows the pointer over the ground, or over a plane that faces the view when
 * the ground is seen from the side; the arrow keys move it by the display step of the project, with Shift by a hundred of them.
 * While a sub-assembly is open the rest is dimmed. A part whose source is missing is a dashed box with a triangle and its name.
 */
class AssemblyPicks : public QObject, public ViewLayer {
    Q_OBJECT
public:
    /** Everything given must live longer. */
    AssemblyPicks(Project &project, AssemblyWork &work, Viewport &view, QObject *parent = nullptr);
    ~AssemblyPicks() override;

    void draw(render::View &view, const ViewColours &colours) override;
    bool press(const QMouseEvent &event, bool twice) override;
    bool move(const QMouseEvent &event) override;
    bool release(const QMouseEvent &event) override;
    bool click(const QPointF &at) override;
    bool box(const render::Rectangle &area, bool crosses) override;
    bool key(QKeyEvent &event) override;

    /** Ends a drag without moving anything; false when there was none. */
    bool cancel();

signals:
    /** A chosen part was dragged, and the pointer let go of it here in the view. */
    void letGo(const QString &path, const QPointF &at);

private:
    /** A drag of what is chosen. */
    struct Drag {
        QPointF pressed;
        render::Vec3 from;   ///< The point under the pointer then.
        render::Vec3 normal; ///< Of the plane that it follows.
        render::Vec3 way;    ///< How far it was dragged.
        bool moves = false;  ///< Whether the pointer went far enough.
    };
    /** The picture beside a missing part. */
    struct Note {
        QString text;
        double ratio = 0;
        std::shared_ptr<const render::Image> image;
    };

    QString unitAt(const QPointF &at) const;
    render::Vec3 planeOf() const;
    std::optional<render::Vec3> wayTo(const QPointF &at) const;
    void drawMissing(render::View &view, const ViewColours &colours);
    void nudge(int key, bool isLarge);

    Project &m_project;
    AssemblyWork &m_work;
    Viewport &m_view;
    std::optional<Drag> m_drag;
    QString m_nudged; ///< The step of undo that the next nudge goes on with; empty for a new one.
    QHash<QString, Note> m_notes;
};
