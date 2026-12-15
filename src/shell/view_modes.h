/**
 * @file
 * The buttons "Pan" and "Orbit" of the 3D view.
 */
#pragma once

#include <QCursor>
#include <QObject>

class QPushButton;
class QWidget;

/** What a drag with the left button does in the 3D view. */
enum class ViewMode {
    Select, ///< Clicks and boxes select, as usual.
    Pan,
    Orbit,
};

/**
 * The buttons SCR-SHELL-06.E9 and E10, for a computer without a middle mouse button (R-VIEW-013). At most one is on; a click on
 * the one that is on turns it off.
 */
class ViewModes : public QObject {
    Q_OBJECT
public:
    /** Makes the buttons in a view, which says where they stand. */
    explicit ViewModes(QWidget &view);

    /** The mode of the button that is on. */
    ViewMode mode() const { return m_mode; }
    /** Turns a button on and the other one off, or both off. */
    void set(ViewMode mode);
    /** Whether a button is on. */
    bool isOn() const { return m_mode != ViewMode::Select; }

    /** The button "Pan". */
    QPushButton &pan() const { return *m_pan; }
    /** The button "Orbit". */
    QPushButton &orbit() const { return *m_orbit; }

    /** The turning arrows that the pointer is while the view orbits. */
    static QCursor orbitCursor();

signals:
    /** mode() is different. */
    void changed();

private:
    QPushButton *makeButton(QWidget &view, ViewMode mode);

    ViewMode m_mode = ViewMode::Select;
    QPushButton *m_pan, *m_orbit;
};
