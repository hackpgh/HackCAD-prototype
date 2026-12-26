/**
 * @file
 * Other sketches in the open one: added to it, or shown as a reference that is lined up with (R-SKT-040, R-SKT-041).
 */
#pragma once

#include "library_details.h"
#include "overlay_card.h"
#include "sketch_canvas.h"
#include "sketch_tool.h"
#include "viewport.h"

#include <QJsonArray>
#include <QPoint>
#include <QPointF>
#include <QString>
#include <QStringList>

#include <memory>
#include <optional>

class Project;
class QMenu;
class SketchPicks;

/**
 * The ways to use another sketch in the open one. A card of the Sketches tab that is dropped on the view opens the question of
 * DLG-SKETCH-05 there; the choices of the tab do the same without it. While the pointer is on a choice, the view shows what it would do.
 * A reference is moved with the pointer, turned, mirrored, hidden, removed and copied from the menu of its lines and from the panel.
 * A library part that is dropped opens the same question about its shape, which then goes on the pointer (ShapePlacing).
 * As a family of sketch tools it is on while the question is open or a reference is moved, so that nothing else in the sketch changes.
 */
class SketchOverlays : public SketchToolObject {
    Q_OBJECT
public:
    /** The IDs of its two states, which no button of the sketch bar has. */
    static constexpr QLatin1StringView QUESTION{"use_sketch"}, MOVE{"move_reference"};

    /** Works in a view and on what is selected there. All must live longer. */
    SketchOverlays(Project &project, SketchPicks &picks, Viewport &viewport, QObject *parent);

    bool has(const QString &tool) const override { return tool == QUESTION || tool == MOVE; }
    QString active() const override;
    void use(const QString &, const SketchSelected &) override {} // only from the panel, a drop or a menu
    void switchOff() override { end(); }
    bool escape() override;
    bool enter() override;
    bool hasBegun() const override { return false; }
    QString hint() const override;
    void setSketch(const std::optional<SketchState> &sketch) override;

    /** Opens the question about a sketch at a point of the view; false, with the reason said, when there is none to ask. */
    bool ask(const QString &sketch, const QPoint &at);
    /** Opens the question about the shape of a library part at a point of the view; `part` is its file, size and settings (R-LIB-019 C2). */
    void askPart(const LibraryInsertion &insertion, const QJsonObject &part, const QString &name, const ShapeChoice &choice, const QPointF &at);
    /** Does one of the two with a sketch, as one step of undo. */
    bool take(const QString &sketch, OverlayUse use);
    /** Shows in the view what a choice would do with a sketch, until forget(). */
    void preview(const QString &sketch, OverlayUse use);
    void forget();
    /** The question, while it is open or not. */
    OverlayCard &card() { return m_card; }

    /** What the view shows of a choice that is not made yet. */
    struct Preview {
        OverlayUse use;
        QJsonArray entities;
        render::Vec2 by{}; ///< How far they are from where they were given.
    };
    const std::optional<Preview> &previewed() const { return m_preview; }

    /** Adds what can be done with a reference to a menu; `lines` are the shapes of it that are selected, if only some are. */
    void addTo(QMenu &menu, const QString &overlay, const QStringList &lines, const std::optional<QPointF> &at);
    /** Adds the same for the reference that is selected in the view, if one is. */
    void addSelected(QMenu &menu, const QPointF &at);
    /** Lets the pointer carry a reference, held at the point of it that is nearest to a point of the view. */
    void carry(const QString &overlay, const std::optional<QPointF> &at);
    /** Hides a reference or shows it again; its rules stay in force. */
    void setHidden(const QString &overlay, bool hidden);
    /** Makes the lines of a reference lines of the sketch, and removes the reference. */
    void copy(const QString &overlay);
    /** Removes a reference. */
    void remove(const QString &overlay);

    void draw(render::View &view, const ViewColours &colours) override;
    void hover(const std::optional<QPointF> &at) override;
    bool press(const QMouseEvent &event, bool twice) override;
    bool release(const QMouseEvent &event) override;
    bool key(QKeyEvent &event) override;

signals:
    /** A library part was dropped on the open sketch, whose shape can be asked about. */
    void partDropped(const LibraryInsertion &insertion, const QPointF &at);
    /** Another side or the inner edges were chosen in the question about a part. */
    void shapeChoiceMade(const QString &part, const ShapeChoice &choice);
    /** The shape of a part is to go into the sketch, from the point of the drop on. */
    void shapeWanted(const PartShape &shape, OverlayUse use, const QPointF &at);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    std::optional<QJsonObject> read(const QString &sketch);
    bool execute(const QString &command, const QString &overlay, QJsonObject args = {});
    void turn(const QString &overlay);
    void mirror(const QString &overlay);
    bool place();
    void holdAgain();
    bool isAsking() const { return !m_asked.isEmpty() || m_part; }
    void previewPart(OverlayUse use);
    void opened();
    void end();

    /** A reference that the pointer carries. */
    struct Carried {
        QString overlay;
        QString entity;        ///< The shape that it is held at,
        std::size_t spot = 0;  ///< and which of its points.
        render::Vec2 from, to; ///< Where that point is in the sketch, and where the pointer has it.
    };

    Project &m_project;
    SketchPicks &m_picks;
    Viewport &m_viewport;
    std::optional<SketchState> m_sketch;
    QString m_asked; ///< The sketch of the question; empty while it is closed.
    /** The library part of the question. */
    struct AskedPart {
        QString id, size;
        QPointF at; ///< Where it was dropped, in the view.
    };
    std::optional<AskedPart> m_part;
    std::optional<Preview> m_preview;
    std::optional<Carried> m_carried;
    bool m_isPressed = false;
    OverlayCard m_card; ///< In the view, which has not gone yet when this does.
};
