/**
 * @file
 * What to sketch on when the clicked face is not good for it.
 */
#pragma once

#include "drawing.h"

#include <QFrame>
#include <QJsonObject>
#include <QList>
#include <QPoint>
#include <QString>

class QPushButton;

/** One way to start a sketch, as the view `sketch_face` of the core gives it. */
struct SketchOffer {
    QString kind; ///< `face`, `plane`, `tangent` or `projected`.
    QJsonObject attachment, onto;
    render::Plane place;
};

/**
 * The pop-over "Sketch on a plane through this", DLG-SKETCH-01. It is beside the clicked point; a click elsewhere or Esc closes
 * it, and then nothing is made. It deletes itself.
 */
class SketchOfferPopup : public QFrame {
    Q_OBJECT
public:
    /**
     * Offers these, the first one with the focus.
     * @param fit what is wrong with the face, as the core calls it: `narrow`, `turned away` or `curved`
     */
    SketchOfferPopup(const QString &fit, const QList<SketchOffer> &offers, QWidget *parent);

    /** Opens beside a point of the screen, and inside it. */
    void openAt(const QPoint &point);

signals:
    /** The pointer or the focus is on this one. */
    void previewed(const SketchOffer &offer);
    /** It is the one; the pop-over is closed. */
    void chosen(const SketchOffer &offer);
    /** It was closed without a choice. */
    void cancelled();

protected:
    bool eventFilter(QObject *object, QEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    QList<SketchOffer> m_offers;
    QList<QPushButton *> m_buttons;
    bool m_picked = false;
};
