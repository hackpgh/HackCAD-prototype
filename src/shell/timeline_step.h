/**
 * @file
 * A step in the history timeline: its name and mark, and with pictures on, the shape after it (SCR-MODEL-02 E2, S3, S4, S7).
 */
#pragma once

#include "rebuild_state.h"

#include <QPixmap>
#include <QSize>
#include <QString>
#include <QTimer>

#include <utility>

/**
 * A StepButton that also shows the blue dot of a free sketch (E5) and the link of a step that needs the hovered one (E8). With pictures
 * on, the picture of the step stands above its name: a step that failed has a cross and a warning triangle over the last shape that
 * was built, one that is not built a grey dashed field, and a picture that is out of date turns a small wheel until the new one comes.
 */
class TimelineStep : public StepButton {
public:
    /** The size of a picture in the timeline, in units of the desktop: 80 % of one that is drawn. */
    static constexpr QSize PICTURE{128, 88};

    TimelineStep(const QString &name, const QString &description);

    void setFree(bool free);
    void setLinked(bool linked);
    bool isLinked() const { return m_linked; }
    /** Marks the step whose panel is open while it is not the last one: an amber frame (SCR-MODEL-02 S6). */
    void setEdited(bool edited);
    bool isEdited() const { return m_edited; }
    /** Shows a chain at the lower right corner for a linked sketch, red while it does not follow its source (SCR-SKETCH-07 E1, S2). */
    void setInstance(bool instance, bool broken);
    /** Where the chain is; empty for a step that is no linked sketch. */
    QRect chainRect() const;
    /** Whether the last click was on the chain, asked once for each click. */
    bool takeChainClick() { return std::exchange(m_chainClicked, false); }
    /** Shows pictures, or only names. */
    void setShowsPicture(bool shows);
    bool showsPicture() const { return m_showsPicture; }
    /** The picture to show; a null one leaves an empty field. While `pending`, a newer one is being drawn. */
    void setPicture(const QPixmap &picture, bool pending);
    bool isPending() const { return m_pending; }
    bool hasPicture() const { return !m_picture.isNull(); }
    /** Where the picture is. */
    QRect pictureRect() const;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    void paintPicture(QPainter &painter);
    void paintSigns(QPainter &painter);

    bool m_free = false, m_linked = false, m_edited = false, m_showsPicture = false, m_pending = false;
    bool m_instance = false, m_broken = false, m_chainClicked = false;
    QPixmap m_picture;
    QTimer m_wheel; ///< Turns the wheel of a pending picture.
    int m_turn = 0;
};
