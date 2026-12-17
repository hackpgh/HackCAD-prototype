/**
 * @file
 * The tool that projects edges of the model on the open sketch, and the ways to repair a link that was lost.
 */
#pragma once

#include "sketch_canvas.h"
#include "sketch_tool.h"
#include "viewport.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QPointF>
#include <QString>
#include <QStringList>

#include <memory>
#include <optional>

class Project;

/** A shape that follows an edge of the model, or did until that went (R-SKT-027). */
struct SketchLink {
    QString entity;
    bool isLost = false;
};
/** The links of some shapes of a sketch, in its order; of all of them for no IDs. */
QList<SketchLink> linksOf(const SketchState &sketch, const QStringList &entities = {});

/**
 * The tool Project, R-SKT-026: a click on an edge of the model projects it, one on a face all edges of it, and what the pointer is on
 * shows what would come. It stays on until Esc. Picking a new source for a projected edge is the same for one edge, and ends with it.
 */
class SketchProject : public QObject, public SketchTool {
    Q_OBJECT
public:
    /** Works in a view. The project must live longer. */
    SketchProject(Project &project, Viewport &viewport, QObject *parent);

    bool has(const QString &tool) const override { return tool == QLatin1String("project"); }
    void setSketch(const std::optional<SketchState> &sketch) override;
    /** Switches the tool on, or off when it is on. */
    void use(bool wanted);
    void use(const QString &, const SketchSelected &) override { use(true); }
    void switchOff() override { use(false); }
    /** Asks for the edge that a projected shape follows from now on; `name` is how people know the shape. */
    void pickSource(const QString &entity, const QString &name);
    /** Makes projected shapes ordinary ones that are locked in place, as one step (R-SKT-027 C5). */
    void breakLinks(const QStringList &entities);
    /** `project`, or `relink` while it asks for a new source; empty when it is off. */
    QString active() const override { return !m_on ? QString() : m_entity.isEmpty() ? QStringLiteral("project") : QStringLiteral("relink"); }
    /** Nothing is begun: a click projects at once. */
    bool hasBegun() const override { return false; }
    /** Switches it off. False when it was. */
    bool escape() override;
    /** The same as Esc. */
    bool enter() override { return escape(); }
    QString hint() const override;

    void draw(render::View &view, const ViewColours &colours) override;
    void hover(const std::optional<QPointF> &at) override;
    bool press(const QMouseEvent &event, bool twice) override;
    bool release(const QMouseEvent &event) override;

signals:
    /** It was switched on or off. */
    void changed();
    void said(const QString &note);

private:
    std::optional<render::Item> itemAt(const QPointF &at) const;
    void look(const std::optional<render::Item> &item);
    void take();
    void end();

    Project &m_project;
    Viewport &m_viewport;
    std::optional<SketchState> m_sketch;
    bool m_on = false;
    QString m_entity, m_name;  ///< What gets a new source.
    std::optional<QPointF> m_pressed;
    std::optional<render::Item> m_lit; ///< The edge or the face that the pointer is on,
    QJsonArray m_edges;        ///< its edges as the core names them,
    QString m_problem;         ///< why they can't be taken,
    std::shared_ptr<const render::Body> m_ghost; ///< and where they would be.
};
