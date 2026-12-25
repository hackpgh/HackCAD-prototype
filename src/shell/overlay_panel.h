/**
 * @file
 * The References section of the right panel: the other sketches that the open one shows (R-SKT-041).
 */
#pragma once

#include "sketch_canvas.h"

#include <QWidget>

#include <vector>

class QVBoxLayout;
class SketchOverlays;

/**
 * SCR-SKETCH-02.E9, above the Constraints list: a row for every reference of the open sketch with its name, or a note when the sketch
 * that it shows is gone, a button that hides it or shows it, and a menu with the rest. It is the only way to a hidden reference, which
 * the view does not show. Without references the section is hidden.
 */
class OverlayPanel : public QWidget {
    Q_OBJECT
public:
    /** What the rows do goes through the overlays of the sketch mode, which must live longer than this. */
    explicit OverlayPanel(SketchOverlays &overlays, QWidget *parent = nullptr);

    /** Shows the references of a sketch; none when no sketch is open. */
    void show(const std::vector<SketchState::Overlay> &overlays);

private:
    void addRow(const SketchState::Overlay &overlay);

    SketchOverlays &m_overlays;
    QVBoxLayout *m_rows;
    std::vector<SketchState::Overlay> m_shown;
};
