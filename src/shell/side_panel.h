/**
 * @file
 * The parts of the window around the viewport.
 */
#pragma once

#include "settings.h"

#include <QList>
#include <QString>
#include <QWidget>

class QToolButton;
class QVBoxLayout;

/**
 * The viewport between two side panels. In a wide window the panels are beside it, and dragging their edges changes their width,
 * which is remembered. In a narrow one only a rail with icons is there, and a click on an icon opens the panel over the
 * viewport until it is clicked again or Esc is pressed.
 */
class PanelArea : public QWidget {
    Q_OBJECT
public:
    /** The sides. */
    enum Side { Left, Right };

    /** An area whose panels are remembered in the settings, which must live longer. */
    explicit PanelArea(Settings &settings, QWidget *parent = nullptr);

    /** Where what stands in the middle belongs. Put it in before the window is shown. */
    QWidget *centre() const { return m_centre; }
    /** Adds something below the others on a side: with a heading, and with a button on the rail. */
    void addPart(Side side, const QString &name, const QString &icon, QWidget *part, int stretch);

    /** Shows rails instead of the panels. */
    void setNarrow(bool narrow);
    /** Whether there are rails. */
    bool isNarrow() const { return m_narrow; }
    /** The panel of a side. */
    QWidget *panel(Side side) const { return m_sides[side].panel; }
    /** Opens the panel of a side over the viewport, or closes it; only with rails. */
    void openPanel(Side side, bool open);
    /** Whether a panel covers the viewport. */
    bool isPanelOpen() const { return m_narrow && (m_sides[Left].open || m_sides[Right].open); }
    /** Whether the panel of a side covers the viewport. */
    bool isPanelOpen(Side side) const { return m_narrow && m_sides[side].open; }
    /** Closes the panels that cover the viewport. */
    void closePanels();
    /** Moves the focus into a panel, or to its rail when it is closed. */
    void focusSide(Side side);

signals:
    /** isPanelOpen() may be different. */
    void panelsChanged();
    /** The window became narrow (true) or wide; the panels over the view are closed then. */
    void narrowChanged(bool narrow);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    struct SidePart {
        QWidget *panel = nullptr, *rail = nullptr, *edge = nullptr;
        QVBoxLayout *inside = nullptr, *icons = nullptr;
        int width = 0;
        bool open = false;
    };

    void arrange();
    void drag(Side side, int x);

    Settings &m_settings;
    QWidget *m_centre;
    SidePart m_sides[2];
    bool m_narrow = false;
};
