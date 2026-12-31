/**
 * @file
 * The ring and the arrow at the control that a tutorial means, and the hand that shows what to do there (SCR-HELP-04.E2, E3).
 */
#pragma once

#include "tutorial_controls.h"
#include "view_layer.h"

#include <QList>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QVariantAnimation>
#include <QWidget>

#include <memory>

class QPainter;
class Viewport;
namespace render {
struct Image;
}

/** One thing that the hand shows: it comes to a place and clicks; `keys` are what one types then. */
struct TutorialGesture {
    TutorialPlace place;
    QString keys;
};

/**
 * Marks one control with a ring and an arrow, so that it is not told by colour alone: with a layer inside the 3D view, else with a
 * widget over its window that lets every click through. It changes nothing in the window.
 */
class TutorialPointer : public QObject, public ViewLayer {
    Q_OBJECT
public:
    /** For a view and the panel of the tutorial, which the arrow keeps off; both must live longer. */
    TutorialPointer(Viewport &viewport, const QWidget &panel);
    ~TutorialPointer() override;

    /** Marks this place, or nothing. Called again and again, as a control may move: what is the same is not painted again. */
    void pointAt(const TutorialPlace &place);
    /** What is marked now. */
    const TutorialPlace &place() const { return m_place; }
    /** Where the arrow lies on the screen when it has come to its place; empty while nothing is marked. */
    QRect arrow() const;
    /** Shows the gestures one after the other, and then the ring again. Nothing is clicked and nothing changes. */
    void show(const QList<TutorialGesture> &gestures);
    /** Whether the hand is moving. */
    bool isShowing() const { return !m_gestures.isEmpty(); }
    /** Ends what show() began. */
    void stop();

    void draw(render::View &view, const ViewColours &colours) override;

signals:
    /** The hand has shown everything, or was stopped. */
    void shown();
    /** The marked control, or something it lies in, has moved: pointAt() is due. */
    void moved();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    class Overlay;
    /** The ring, the arrow and the words, and how they lie around the marked area. */
    struct Mark {
        QRectF area;       ///< In the window, or in the view.
        QPointF away;      ///< The direction from the area to the arrow, of length 1.
        double slide = 0;  ///< How far the hand still is from the area; 0 for there.
        bool isHand = false;
        QString keys;
        bool operator==(const Mark &) const = default;
    };
    static QRectF boundsOf(const Mark &mark);
    static void paint(QPainter &painter, const Mark &mark, const QPalette &palette);
    /** The square that the arrow fills beside an area, on the side `away`. */
    static QRectF arrowAt(const QRectF &area, const QPointF &away);
    static QPointF awayFrom(const QRectF &area, const QRectF &room, const QList<QRectF> &closed);
    void look();
    void next();
    void watch();

    Viewport &m_viewport;
    const QWidget &m_panel;
    QPointer<Overlay> m_overlay;
    TutorialPlace m_place;
    std::optional<Mark> m_inView; ///< What the layer draws.
    QRect m_arrow;                ///< On the screen.
    std::shared_ptr<const render::Image> m_image;
    QList<TutorialGesture> m_gestures; ///< Still to show, the first one now.
    QVariantAnimation m_slide;
    QTimer m_rest;
    QList<QPointer<QWidget>> m_watched; ///< The marked control and all that it lies in.
    QTimer m_moved;                     ///< Until the layout that moves them has ended.
};
