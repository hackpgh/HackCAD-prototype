/**
 * @file
 * The pictures of the steps of a part, R-HIST-011: the shape after each step, drawn off-screen from one camera, with what the step
 * changed in orange.
 */
#pragma once

#include "body_meshes.h"
#include "latest_job.h"
#include "project.h"
#include "renderer.h"
#include "scene.h"
#include "sketch_canvas.h"

#include <QByteArray>
#include <QCache>
#include <QHash>
#include <QList>
#include <QObject>
#include <QPixmap>
#include <QString>
#include <QStringList>
#include <QTimer>

#include <map>
#include <memory>
#include <optional>
#include <vector>

/** A step of a part as the view `step_shapes` gives it, with the meshes of its shapes. */
struct StepShape {
    /** A body of the part after the step. */
    struct Body {
        QString id;
        QByteArray shape;   ///< The key of its shape.
        QList<int> changed; ///< The faces that the step changed, from 1.
        QStringList makers; ///< The step that made each face, by face number from 1; an empty one where it is not known.
        std::shared_ptr<const render::Body> mesh;
    };
    QString id, name, type;
    QString state; ///< `built`, `check`, `failed`, `not_built` or `suppressed`.
    QString reason, waitsFor;
    QByteArray key; ///< Different whenever the picture would be.
    QList<Body> bodies;

    bool isBuilt() const { return state == u"built" || state == u"check"; }
};

/** The steps of a part with their shapes. */
struct StepShapes {
    QString part;
    QList<StepShape> steps;
};

/** Reads the view `step_shapes`; the meshes are not in it. */
StepShapes readStepShapes(const QByteArray &view);

/**
 * Reads the shapes of the steps of one part beside the window, and draws their pictures one at a time when nothing else is going on:
 * after a rebuild, while pictures are wanted, those in sight first (R-HIST-011 C4, C5). A picture is drawn again only when its step,
 * the camera or the theme are different. A sketch shows its drawing in its plane over what the step before it shows (C9).
 */
class StepPictures : public QObject {
    Q_OBJECT
public:
    /** The size of a picture in the timeline, in units of the desktop (C1). */
    static constexpr int WIDTH = 160, HEIGHT = 110;

    /** Pictures of a project, which must live longer. */
    explicit StepPictures(Project &project, QObject *parent = nullptr);
    ~StepPictures() override;

    /** Reads the steps of this part, now and after each change. */
    void showPart(const QString &part);
    /** Draws pictures, or stops drawing them; what was read stays. */
    void setShown(bool shown);
    bool isShown() const { return m_shown; }
    /** The steps that are in sight, which are drawn first. */
    void setFirst(const QStringList &steps);

    /** What was read last. */
    const StepShapes &shapes() const { return m_shapes; }
    /** A step of it; null when there is none. */
    const StepShape *step(const QString &id) const;
    /** Whether a read runs, or one is due. */
    bool isReading() const { return m_job.isRunning() || m_due; }

    /** The picture of a step for the timeline. */
    struct Picture {
        QPixmap image;        ///< Null when there is none yet, or when the step is not built.
        bool pending = false; ///< The step is different and its new picture is not drawn yet; the image is the last one.
    };
    Picture picture(const QString &step) const;
    /** Draws the picture of a step at once in any size, in units of the desktop, for the hover card; null when it cannot be drawn. */
    QPixmap draw(const QString &step, const QSize &size, qreal ratio);
    /** How many pictures were drawn for the timeline since the start; for tests (V1). */
    int drawn() const { return m_drawn; }
    /** The order in which the last ones were drawn, by step; for tests. */
    const QStringList &drawOrder() const { return m_order; }

    /** The bodies after a step, to show it in a view. */
    render::Scene sceneOf(const QString &step) const;
    /** The faces that a step changed. */
    std::vector<render::Item> changedOf(const QString &step) const;
    /** The step that made a face after another step; empty when it is not known. */
    QString makerOf(const QString &step, const render::Item &face) const;
    /** The corners of the box around the finished part; none before anything is read. */
    std::vector<render::Vec3> corners() const;
    /** The camera of every picture of the part: from front, right and above, fitted to the finished part (C2, UXR-MODEL-003 C3). */
    render::Camera camera(const render::Size &size) const;

signals:
    /** The picture of a step is drawn, or is pending now. */
    void pictureChanged(const QString &step);
    /** shapes() is different. */
    void shapesChanged();

private:
    struct Input {
        QString part;
        std::shared_ptr<hc_apart> apart;
        KnownMeshes known; ///< Meshes there are already, by shape.
    };
    void read();
    void readSoon();
    void take(StepShapes shapes);
    /** Whether pictures are wanted, no rebuild runs, and no newer shapes are being read. */
    bool mayDraw() const;
    void drawNext();
    void drawSoon();
    QByteArray cacheKey(const StepShape &step, const QSize &pixels) const;
    std::optional<QImage> render(const StepShape &step, const QSize &pixels, qreal ratio);
    QSize pixels() const;
    /** Whether a step has a picture: a built step with a body, or a sketch that can be read. */
    bool drawable(const StepShape &step) const;
    void readSketches();

    /** A sketch step as its picture shows it (C9). */
    struct Sketched {
        SketchDrawing drawing;
        QByteArray hash; ///< Of what is drawn, for the key of the picture.
    };

    Project &m_project;
    QString m_part;
    bool m_shown = false, m_due = false;
    StepShapes m_shapes;
    QStringList m_first;
    QCache<QByteArray, QPixmap> m_cache{600};
    QHash<QString, Sketched> m_sketches; ///< By step.
    QHash<QString, QPixmap> m_last; ///< The last picture of each step, kept while a new one is pending.
    int m_drawn = 0;
    QStringList m_order;
    render::Renderer m_renderer;
    std::optional<bool> m_canDraw;
    QTimer m_tick, m_reader;
    LatestJob<Input, StepShapes> m_job; // last, so that it is destroyed first
};
