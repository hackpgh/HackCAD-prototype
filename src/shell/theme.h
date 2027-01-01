/**
 * @file
 * What the app looks like: Qt's Fusion style on every system, in light, dark or high-contrast colours.
 */
#pragma once

#include <QColor>
#include <QFont>
#include <QPalette>

#include <array>

/** The sets of colours. */
enum class Theme { Light, Dark, HighContrast };

/** The colours of a theme. They follow the mockups, with a selection colour dark enough to read white text on. */
QPalette themePalette(Theme theme);

/** The size in points of the smallest text of the system: 11 on macOS, 8 elsewhere (UXR-SHELL-004), times the interface scale. */
double smallestText();

/** The colour of a text about what is wrong, readable on the window and in a field. */
QColor wrongColour(const QPalette &palette);

/** The colour of a text about what is right, such as a body that fits: green, readable on the window. */
QColor rightColour(const QPalette &palette);

/** The colour of what is to be checked: amber, readable on the window, in a field and on the model. */
QColor checkColour(const QPalette &palette);

/** The colour of what is linked from another program, such as a board from KiCad: violet, readable on the window and in a list. */
QColor linkColour(const QPalette &palette);

/** The font for what is less important, such as the description of a tool: 1.5 pt at 100 % smaller, but not below `smallest`. */
QFont smallFont(QFont font, double smallest = smallestText());

/** The colours of the 3D view. Blue is what is selected, light blue what the pointer is on (UXR-SHELL-002). */
struct ViewColours {
    QColor background, face, edge;
    QColor hoverFace, hoverEdge;
    QColor accentFace, accent; ///< Of what is selected: its faces, and its outline.
    QColor grid;               ///< The lines of the grid of a sketch.
    QColor sketchFree, sketchDefined, sketchConflict; ///< The shapes of a sketch by how they are held (R-SKT-016).
    QColor plane, planeEdge;   ///< The origin planes, in grey as all reference objects; the first is transparent.
    QColor cube, cubeCurrent, cubeEdge, cubeText, corner;
    /** The colours of an axis of the axis widget: of its positive end, and of its negative one. */
    struct Axis {
        QColor strong, pale;
    };
    std::array<Axis, 3> axes; ///< X red, Y green, Z blue.
    QColor axisLetter;        ///< On the positive ends.
    QColor changedFace, changed; ///< What a step changed, in the pictures of the history (UXR-MODEL-003): its faces, and their edges.
    QColor ghost, ghostFailed;   ///< The ghost of a step before it is added, and of one that cannot be built (R-FEAT-009 C2, C6).
    QColor ghostCheck;           ///< The ghost of a step that can be built but is worth a look, in amber (SCR-MODEL-08 S3, S4).
    QColor reference;            ///< A reference part, neutral grey and seen through (R-XCH-008 C4).
    QColor overlay;              ///< Another sketch that is shown in the open one; violet is for nothing else in the view (R-SKT-041 C1).
};

/** The colours of the 3D view that go with a palette: those of the theme it is from. */
ViewColours viewColours(const QPalette &palette);

/** Draws the whole app in the Fusion style with the colours of a theme, at the interface scale there is. */
void useTheme(Theme theme);
/** The theme that was used last; the light one before that. */
Theme currentTheme();

class Settings;
/**
 * Uses the theme and the interface scale that the member chose, now and whenever one of them changes, or that of the system while
 * the member leaves the theme to it (R-APP-026 C1, C3). The settings must live as long as the app.
 */
void followAppearance(Settings &settings);
