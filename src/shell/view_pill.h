/**
 * @file
 * The small round-ended button that lies over the 3D view and says something about it.
 */
#pragma once

#include <QAbstractButton>

class QColor;
class QWidget;
struct ViewColours;

/** A pill on the colour of the view, such as the counts of the status block (SCR-SHELL-08.E1) and "Section on" (SCR-SHELL-07.E6). */
class ViewPill : public QAbstractButton {
public:
    /** How one looks. */
    struct Look {
        QColor ViewColours::*line; ///< Of the line around it.
        bool isDashed = false;     ///< Until the keys or the pointer are on it.
        bool isStrong = false;     ///< Bold letters in the colour of text, instead of plain ones in that of the line.
    };

    /** @param needsWindow whether the renderer draws into the window of the view, so that the pill needs one of its own */
    ViewPill(QWidget &view, bool needsWindow, const Look &look);

    QSize sizeHint() const override;

protected:
    void resizeEvent(QResizeEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    QFont letters() const;

    bool m_isWindow;
    Look m_look;
};
