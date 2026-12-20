/**
 * @file
 * The section of the Shell tool: the body cut through its middle, seen from the front, with the size of each layer (SCR-MODEL-07 E5).
 */
#pragma once

#include "section.h"

#include <QSize>
#include <QString>
#include <QStringList>
#include <QWidget>

#include <cstdint>
#include <vector>

class Project;

/**
 * A small drawing in the panel of the shell as it would be made, cut through the middle of the body from the front (R-FEAT-013 C4). The
 * cut is drawn in the colour of the text, and each layer of the left wall at mid height is labelled with its name and its size, from
 * outside in: Wall, or Wall, Gap and Liner. The 3D view is not changed, so that nothing has to be put back when the tool ends (I2).
 */
class SectionView : public QWidget {
    Q_OBJECT
public:
    SectionView(Project &project, QWidget *parent = nullptr);

    /**
     * Cuts the shell through its middle and names its layers from outside in. The shell is the body before it without the faces it
     * opens, and the faces it makes (the preview ghost holds only those); null for both empties the drawing.
     */
    void cut(const render::Body *before, const std::vector<std::uint32_t> &opened, const render::Body *made, const QStringList &names);
    /** Whether there is nothing to draw. */
    bool isEmpty() const { return m_section.pieces.empty(); }
    /** What the layers are labelled, as "Wall 2 mm", from outside in. */
    const QStringList &callouts() const { return m_callouts; }

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    Project &m_project;
    render::Section m_section;
    std::vector<double> m_left; ///< Where the left wall crosses the middle height, from outside in.
    QStringList m_callouts;
};
