/**
 * @file
 * Project ▸ From part: the named features of a part, taken into the open sketch by name.
 */
#pragma once

#include "named_features_card.h"
#include "sketch_canvas.h"
#include "sketch_tool.h"
#include "viewport.h"

#include <QJsonObject>
#include <QObject>
#include <QPointF>
#include <QString>

#include <memory>
#include <optional>

class Project;

/**
 * The tool Project ▸ From part, R-SKT-037 and DLG-SKETCH-04: a click on a part lists its named features in a card beside it, a tick
 * projects all edges of one as one step and unticking takes them out again (C3, C5). While the pointer is on a row, the feature is
 * outlined over everything else (C4). Done or Esc ends it.
 */
class SketchFromPart : public QObject, public SketchTool {
    Q_OBJECT
public:
    /** The tool's ID, as the sketch bar gives it. */
    static constexpr QLatin1StringView TOOL{"project_from_part"};

    /** Works in a view. The project must live longer. */
    SketchFromPart(Project &project, Viewport &viewport, QObject *parent);

    bool has(const QString &tool) const override { return tool == TOOL; }
    QString active() const override { return m_on ? QString(TOOL) : QString(); }
    void use(const QString &, const SketchSelected &) override;
    void switchOff() override { end(); }
    bool escape() override;
    /** Enter closes the list as Done does. */
    bool enter() override { return escape(); }
    bool hasBegun() const override { return false; }
    QString hint() const override;
    void setSketch(const std::optional<SketchState> &sketch) override;

    /** Lists the features of a part as a click on it would, beside a point of the view; false, with the reason said, when it cannot. */
    bool list(const QString &part, const QPoint &at);
    /** The card, while it is open or not. */
    NamedFeaturesCard &card() { return m_card; }
    /** The feature that is outlined now; empty for none. */
    const QString &outlined() const { return m_outlined; }
    /** How many edges of the model the outline has. */
    qsizetype outlinedEdges() const { return m_edges; }

    void draw(render::View &view, const ViewColours &colours) override;
    void hover(const std::optional<QPointF> &at) override;
    bool press(const QMouseEvent &event, bool twice) override;
    bool release(const QMouseEvent &event) override;

signals:
    /** It was switched on or off, or has another hint. */
    void changed();
    void said(const QString &note);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    std::optional<render::Item> itemAt(const QPointF &at) const;
    bool show(const QJsonObject &args, const std::optional<QPoint> &at);
    void tick(const QString &feature, bool on);
    void outline(const QString &feature);
    void end();

    Project &m_project;
    Viewport &m_viewport;
    std::optional<SketchState> m_sketch;
    bool m_on = false;
    std::optional<QPointF> m_pressed;
    std::optional<render::Item> m_lit; ///< What the pointer is on before the list is open.
    QString m_outlined;                ///< The feature of the row under the pointer,
    qsizetype m_edges = 0;             ///< so many of its edges,
    std::shared_ptr<const render::Body> m_outline; ///< and where they are.
    std::optional<render::Vec3> m_anchor; ///< The point of the part that the card was opened at, which it stays beside.
    NamedFeaturesCard m_card; ///< In the view, which has not gone yet when this does.
};
