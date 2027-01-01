/**
 * @file
 * The chip "Linked · KiCad" beside the name of a board that comes from KiCad (SCR-ELEC-04 E1).
 */
#pragma once

#include <QLabel>
#include <QString>

/** A short violet text in a frame. It only tells: its tooltip says more, which a screen reader hears as its description. */
class LinkChip : public QLabel {
    Q_OBJECT
public:
    explicit LinkChip(QWidget *parent = nullptr);

    /** What the pointer shows, as plain text in several lines. */
    void showTip(const QString &tip);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent *event) override;
};
