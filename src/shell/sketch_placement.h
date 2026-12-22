/**
 * @file
 * Choosing where a sketch lies: a face of the model or an origin plane.
 */
#pragma once

#include "sketch_offer.h"
#include "view_layer.h"
#include "viewport.h"

#include <QJsonObject>
#include <QObject>
#include <QPointer>
#include <QPointF>
#include <QString>

#include <memory>
#include <optional>

class Project;
class Selection;
class SketchCanvas;
class SketchNote;
class ToolRegister;

/**
 * Asks the core what a sketch can lie on at a clicked point of a face, seen by a camera: the answer of the view `sketch_face`, with its
 * `fit` and its `offers`; without offers when the face cannot take one, and then `why` says why.
 */
QJsonObject askAboutFace(const Project &project, const render::Camera &camera, const render::Hit &face, QString &why);

/**
 * The question what a sketch lies on, FL-SKETCH-01: the tool Sketch, which makes a new sketch on a face or a plane (R-SKT-005,
 * R-SKT-007), and another face for the open sketch, SCR-SKETCH-01.S7. While it asks, it lights what the pointer is on, takes the
 * click and offers a plane through a face that does not fit (DLG-SKETCH-01). SketchMode asks it and is told by placed() and attached().
 *
 * It refers to the view, so it must not outlive it: SketchMode makes it a child of its SketchHelpers. It lies below the open sketch
 * (ViewLayer::Rank::SketchPlacement), so that what it lights is drawn under the shapes.
 */
class SketchPlacement : public QObject, public ViewLayer {
    Q_OBJECT
public:
    /** Something in the view that a sketch can lie on. Other tools that ask for a face use it too. */
    struct Target {
        std::optional<render::Hit> face;
        QString plane; ///< One of the origin planes, when it is no face.
        bool operator==(const Target &other) const;
    };

    /** The others must live longer; the canvas shows the offered plane, the note says what is wrong. */
    SketchPlacement(Project &project, Selection &selection, ToolRegister &tools, SketchCanvas &canvas, SketchNote &note, Viewport &viewport,
                    QObject *parent);
    ~SketchPlacement() override;

    /** Whether the next click in the view says where a sketch lies. */
    bool isPicking() const { return m_picking != Picking::nothing; }
    /** Whether it asks for another face for the open sketch, rather than for a new one. */
    bool isAttaching() const { return m_picking == Picking::attach; }
    /** What the hint bar says while it asks; empty when it does not. */
    QString hint() const;
    /** Where a sketch with this attachment lies, for people, such as "On a face of Extrude 1". */
    QString describe(const QJsonObject &attachment) const;
    /** The part that gets the next sketch; nothing happens for an unknown one. */
    void setPart(const QString &part) { m_part = part; }
    /** What is under a place: a face of the model, or else the nearest origin plane. */
    std::optional<Target> targetAt(const QPointF &at) const;

    /** The origin plane that is lit, by the pointer or a button; empty when none is. */
    QString litPlane() const;
    /** Lights an origin plane while a new sketch waits, as if the pointer were on it; an empty id lights none (R-SKT-051 C3). */
    void lightPlane(const QString &plane);
    /** Makes the new sketch on an origin plane, as a click on it does (R-SKT-051 C4). */
    void choosePlane(const QString &plane);

    /** The tool Sketch starts: on the selected face, or else it drops the selection and asks for one. */
    void begin();
    /** The tool Sketch ends without a sketch. */
    void end();
    /** Asks for another face for a sketch that is open. */
    void pickFace(const QString &sketch);
    /** Asks for nothing any more, and closes the offer. */
    void stop();
    /** Takes a sketch away in which nothing was drawn. When making it was the last step, the project is as if nothing had happened. */
    void removeUnused(const QString &sketch);

    /** Lights what the next sketch can lie on. */
    void draw(render::View &view, const ViewColours &colours) override;
    /** Finds what the pointer is on. */
    void hover(const std::optional<QPointF> &at) override;
    /** Takes a click that says where a sketch lies. */
    bool click(const QPointF &at) override;

signals:
    /** It began or ended asking. */
    void changed();
    /** A sketch was made, to be opened; `at` is the clicked point that the plane went through. */
    void placed(const QString &sketch, const std::optional<render::Vec3> &at);
    /** The open sketch lies elsewhere now. */
    void attached();

private:
    enum class Picking { nothing, create, attach };

    void pick(const Target &target);
    void light(const std::optional<Target> &target);
    double planeHalf() const;
    void take(const render::Hit &face);
    void create(const QJsonObject &attachment, const QJsonObject &onto, const std::optional<render::Vec3> &at = {});
    void attach(const QJsonObject &attachment);
    void offer(const QString &fit, const QList<SketchOffer> &offers, const render::Vec3 &point);
    void closeOffer();
    std::optional<render::Vec3> pointOf(const render::Item &face) const;
    QString partForNew() const;

    Project &m_project;
    Selection &m_selection;
    ToolRegister &m_tools;
    SketchCanvas &m_canvas;
    SketchNote &m_note;
    Viewport &m_view;
    Picking m_picking = Picking::nothing;
    QString m_sketch; ///< The open sketch that gets another face.
    std::optional<Target> m_target; ///< What the pointer is on while picking.
    std::shared_ptr<const render::Body> m_lit; ///< The origin plane that the pointer is on.
    QString m_part;
    /** The sketch that was made last, and what undo said then. */
    struct Made {
        QString sketch, command, name;
    } m_made;
    QPointer<SketchOfferPopup> m_offer;
};
