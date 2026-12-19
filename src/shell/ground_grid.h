/**
 * @file
 * The grid on the ground plane of the 3D view (R-VIEW-016, SCR-SHELL-06.E12 and E13).
 */
#pragma once

#include "drawing.h"
#include "view_layer.h"
#include "workspace_mode.h"

#include <QObject>
#include <QPointer>
#include <QString>

#include <array>

class Project;
class QAction;
class Settings;
class SketchPart;
class Viewport;

/**
 * Draws a grid on the Top plane (z = 0) behind the bodies while no sketch is open: 1 px lines in the theme's grid colour, those through
 * the origin in the axis red (X) and green (Y) at half strength (C1, C2). Its step is the smallest of the project's units that keeps the
 * lines 20 px apart where the middle of the view meets the plane (C3); it covers a square of 1.5 times the view's diagonal about that
 * point and fades out over its outer quarter, in bands (C4), and it fades out as the view comes within 10 degrees of the plane (C5).
 *
 * View ▸ Show grid turns it off and on; the choice is the member's (C7, C8). The step of the grid last drawn is told to the status bar
 * through announce() (C6), after the picture, as widgets are not touched while the view paints.
 */
class GroundGrid : public QObject, public ViewLayer, public WorkspaceMode {
    Q_OBJECT
public:
    static constexpr double APART = 20;          ///< Pixels between lines at least, in units of the desktop.
    static constexpr double FULL = 10, NONE = 3; ///< Degrees between the view and the plane above which it is whole, and below which none.

    /** Adds itself to the view, below every other layer, and joins the list of the host. */
    explicit GroundGrid(const ModeHost &host);

    void draw(render::View &view, const ViewColours &colours) override;
    QList<ModeMenuItem> menuItems() const override;

    /** The step of the grid in the last picture, as the status bar shows it, such as "1/4 in"; empty while none was drawn. */
    const QString &step() const { return m_said; }
    /** The menu item View ▸ Show grid. */
    QAction &showAction() const { return *m_show; }
    /** How strong the grid is when a camera looks at it: 1, less within FULL degrees of the plane, and 0 within NONE (C5). */
    static double strength(const render::Camera &camera);

private:
    /** The parts of the grid from the inside out, each fainter than the one before. */
    static constexpr std::array<double, 4> BANDS{0.75, 5.0 / 6, 11.0 / 12, 1}; ///< Where each ends, as a part of the half side.
    static constexpr std::array<float, 4> FADE{1, 5.0F / 6, 0.5F, 1.0F / 6};    ///< How strong each is.

    void build(const render::GridSpan &span);
    void tell(const QString &step);

    Project &m_project;
    Settings &m_settings;
    Viewport &m_view;
    QPointer<SketchPart> m_sketch;
    QAction *m_show;

    render::GridSpan m_span;
    std::array<render::GridBand, BANDS.size()> m_bands;
    render::GridBand m_axesOutside; ///< The lines through the origin in the outer quarter, which fade there as one.
    QString m_units, m_stepText;    ///< The units that m_stepText is in, and the step of m_span in them.
    QString m_said, m_drawn;        ///< The step that the status bar was told, and the one in the last picture.
};
