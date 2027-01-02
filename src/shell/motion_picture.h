/**
 * @file
 * The small moving picture of an eccentric spacer beside its hint (SCR-HELP-01.S5).
 */
#pragma once

#include <QVariantAnimation>
#include <QWidget>

#include <functional>

/**
 * Shows how turning an eccentric spacer brings a wheel to its rail. It plays twice when it appears and then stays at its end, and a click
 * plays it again. Where less motion is wanted it has the first and the last picture beside each other. It is drawn, not loaded.
 */
class MotionPicture : public QWidget {
    Q_OBJECT
public:
    /** @param wantsNoMotion whether less motion is wanted, asked each time it appears */
    explicit MotionPicture(std::function<bool()> wantsNoMotion);

    /** Whether it has two still pictures now. */
    bool isStill() const { return m_isStill; }
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    void play();

    std::function<bool()> m_wantsNoMotion;
    QVariantAnimation m_turn;
    bool m_isStill = false;
};
