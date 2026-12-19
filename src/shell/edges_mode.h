/**
 * @file
 * Fillet and Chamfer: picking edges into groups in the 3D view, their badges, the ghost, the panel, and the step it adds (SCR-MODEL-06).
 */
#pragma once

#include "edges_panel.h"
#include "model_operation_mode.h"

#include <QList>
#include <QPointF>
#include <QRectF>
#include <QString>

#include <cstdint>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace render {
struct Image;
}

/**
 * The tools "edges" (Fillet, F) and "chamfer" (C), one mode (I1). While it is on, a click on an edge of a body puts it, and with Tangent
 * chain all edges that go on from it smoothly, into the active group; a click on a picked edge takes it out (I2). Each picked edge is
 * drawn in the colour of its group with a badge of its letter (E9, A1); dragging a badge onto another one moves the edge to that group.
 * The ghost shows the rounds or bevels as they would be made, red with the reason when they cannot be (S2, S3). Enter or OK adds one
 * add_fillet or add_chamfer step and selects it; Esc or Cancel leaves the project as it was. Switching between Fillet and Chamfer,
 * in the panel or by F and C, keeps the edges and groups (I3).
 */
class EdgesMode : public ModelOperationMode {
    Q_OBJECT
public:
    /** Joins the list of the host, and makes both tools work. */
    explicit EdgesMode(const ModeHost &host);
    ~EdgesMode() override;

    EdgesPanel &panel() const { return *m_panel; }
    /** The body whose edges are picked; empty while none is. */
    const QString &body() const { return m_body; }
    /** Where the badge of a picked edge was drawn last, in pixels of the view; nothing when it was not. */
    std::optional<QRectF> badgeOf(std::uint32_t edge) const;

    // The pointer over the view: a click picks or drops an edge, a badge is dragged onto another.
    bool click(const QPointF &at) override;
    bool press(const QMouseEvent &event, bool twice) override;
    bool move(const QMouseEvent &event) override;
    bool release(const QMouseEvent &event) override;
    void draw(render::View &view, const ViewColours &colours) override;
    bool hintIsNeeded() const override;
    std::optional<QString> hint() const override;

private:
    // The picks
    void begin() override;
    void pick(const QString &body, std::uint32_t edge);
    void takeInside();
    void readSketches() override {}
    void show() override;
    void forget() override;
    bool load(const QJsonObject &step) override;
    // The step
    bool readFields() override;
    std::optional<Command> command(QString *why) const override;
    QString saying(const QString &name) const override;
    void refuse(const QString &reason) override;
    std::optional<QList<PickedEdge>> asked(const QString &view, const QJsonObject &args);
    std::uint32_t badgeAt(const QPointF &at, std::uint32_t besides = 0) const;
    std::shared_ptr<const render::Image> badge(QChar letter, double ratio);

    EdgesPanel *m_panel;
    QString m_body, m_part;
    bool m_keep = false;          ///< Between the end of one of the two tools and the start of the other, at once: the picks stay.
    std::uint32_t m_dragged = 0;  ///< The edge whose badge is being dragged.
    QPointF m_pressed, m_dragAt;
    std::vector<std::pair<std::uint32_t, QRectF>> m_badges; ///< Where each badge was drawn.
    std::vector<std::pair<std::pair<QChar, double>, std::shared_ptr<const render::Image>>> m_pictures;
};
