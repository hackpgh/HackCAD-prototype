/**
 * @file
 * The variants of the table built beside the window, with their pictures for the rows (R-PRM-015 C4, C5, C7).
 */
#pragma once

#include "latest_job.h"
#include "project.h"
#include "renderer.h"
#include "scene.h"

#include <QByteArray>
#include <QCache>
#include <QHash>
#include <QList>
#include <QObject>
#include <QPixmap>
#include <QString>
#include <QTimer>

#include <map>
#include <memory>
#include <optional>
#include <vector>

/** A variant as the view `variant_shapes` gives it, with the meshes of its bodies. */
struct VariantShape {
    /** A body of a varied part. */
    struct Body {
        QString id;
        QByteArray shape; ///< The key of its shape.
        bool failed = false; ///< A step of it failed: the shape is that of its last good step.
        std::shared_ptr<const render::Body> mesh;
    };
    QString id, name;
    bool ok = false;
    QString reason; ///< The first reason why it does not build; empty when it does.
    QList<Body> bodies;

    /** The box around its bodies; none while it has no mesh. */
    std::optional<render::Bounds> bounds() const;
};

/** Reads the view `variant_shapes`; the meshes are not in it. */
QList<VariantShape> readVariantShapes(const QByteArray &view);

/**
 * Builds every variant beside the window, once the model's own rebuild has ended, and draws a picture of each, one at a time, in
 * the view of the history pictures (R-PRM-015 C4, C5). The core keeps what it built, so a variant whose values and features are the
 * same is not built again, and a picture is drawn again only when the shapes in it are different.
 */
class VariantPictures : public QObject {
    Q_OBJECT
public:
    /** The size of a picture, in units of the desktop (C4). */
    static constexpr int WIDTH = 160, HEIGHT = 110;

    explicit VariantPictures(Project &project, QObject *parent = nullptr);
    ~VariantPictures() override;

    /** Builds and draws while wanted, as while the Variants tab is open; what was read stays. */
    void setWanted(bool wanted);
    bool isWanted() const { return m_wanted; }

    /** The variants as they were built last. */
    const QList<VariantShape> &shapes() const { return m_shapes; }
    /** One of them; null when there is none. */
    const VariantShape *shape(const QString &id) const;
    /** Whether a build runs, or one is due. */
    bool isReading() const { return m_job.isRunning() || m_due; }

    /** The picture of a variant; null while it is not drawn yet (SCR-PARAM-03 S3), or cannot be. */
    QPixmap picture(const QString &id) const;
    /** Whether a picture is still to come. */
    bool isPending(const QString &id) const;
    /** How many pictures were drawn since the start; for tests (R-PRM-015 TC-5). */
    int drawn() const { return m_drawn; }

signals:
    /** shapes() is different. */
    void shapesChanged();
    /** The picture of a variant is drawn. */
    void pictureChanged(const QString &id);

private:
    struct Input {
        std::shared_ptr<hc_apart> apart;
        std::map<QByteArray, std::shared_ptr<const render::Body>> known; ///< Meshes there are already, by shape.
    };
    void readSoon();
    void read();
    void take(QList<VariantShape> shapes);
    void drawSoon();
    void drawNext();
    QByteArray cacheKey(const VariantShape &shape) const;
    QSize pixels() const;

    Project &m_project;
    bool m_wanted = false, m_due = false;
    QList<VariantShape> m_shapes;
    QCache<QByteArray, QPixmap> m_cache{200};
    int m_drawn = 0;
    render::Renderer m_renderer;
    std::optional<bool> m_canDraw;
    QTimer m_tick, m_reader;
    LatestJob<Input, QList<VariantShape>> m_job; // last, so that it is destroyed first
};
