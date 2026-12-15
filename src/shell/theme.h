/**
 * @file
 * What the app looks like: Qt's Fusion style on every system, in light or dark colours.
 */
#pragma once

#include <QColor>
#include <QFont>
#include <QPalette>

#include <array>

/** The two sets of colours. */
enum class Theme { Light, Dark };

/** The colours of a theme. They follow the mockups, with a selection colour dark enough to read white text on. */
QPalette themePalette(Theme theme);

/** The size in points of the smallest text of the system: 11 on macOS, 8 elsewhere (UXR-SHELL-004). */
double smallestText();

/** The font for what is less important, such as the description of a tool: 1.5 pt smaller, but not below `smallest`. */
QFont smallFont(QFont font, double smallest = smallestText());

/** The colours of the 3D view. Blue is what is selected, light blue what the pointer is on (UXR-SHELL-002). */
struct ViewColours {
    QColor background, face, edge;
    QColor hoverFace, hoverEdge;
    QColor accentFace, accent; ///< Of what is selected: its faces, and its outline.
    QColor plane, planeEdge;   ///< The origin planes, in grey as all reference objects; the first is transparent.
    QColor cube, cubeCurrent, cubeEdge, cubeText, corner;
    /** The colours of an axis of the axis widget: of its positive end, and of its negative one. */
    struct Axis {
        QColor strong, pale;
    };
    std::array<Axis, 3> axes; ///< X red, Y green, Z blue.
    QColor axisLetter;        ///< On the positive ends.
};

/** The colours of the 3D view that go with a palette: those of the light or of the dark theme. */
ViewColours viewColours(const QPalette &palette);

/** Draws the whole app in the Fusion style with the colours of a theme. */
void useTheme(Theme theme);

/** Uses the theme the system is set to, now and whenever that changes. */
void followSystemTheme();
