/**
 * @file
 * What the buttons "Pan" and "Orbit" of the 3D view do.
 */
#pragma once

#include <QCursor>
#include <QObject>

class QAbstractButton;

/** What a drag with the left button does in the 3D view. */
enum class ViewMode {
    Select, ///< Clicks and boxes select, as usual.
    Pan,
    Orbit,
};

/**
 * What the buttons SCR-SHELL-06.E9 and E10 do, for a computer without a middle mouse button (R-VIEW-013). At most one is on; a click on
 * the one that is on turns it off.
 */
class ViewModes : public QObject {
    Q_OBJECT
public:
    /** Takes the two buttons, which must live as long. */
    ViewModes(QAbstractButton &pan, QAbstractButton &orbit, QObject *parent);

    /** The mode of the button that is on. */
    ViewMode mode() const { return m_mode; }
    /** Turns a button on and the other one off, or both off. */
    void set(ViewMode mode);
    /** Whether a button is on. */
    bool isOn() const { return m_mode != ViewMode::Select; }

    /** The button "Pan". */
    QAbstractButton &pan() const { return *m_pan; }
    /** The button "Orbit". */
    QAbstractButton &orbit() const { return *m_orbit; }

    /** The turning arrows that the pointer is while the view orbits. */
    static QCursor orbitCursor();

signals:
    /** mode() is different. */
    void changed();

private:
    ViewMode m_mode = ViewMode::Select;
    QAbstractButton *m_pan, *m_orbit;
};
