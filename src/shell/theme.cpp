#include "theme.h"

#include "interface_scale.h"
#include "interface_style.h"
#include "settings.h"

#include <QApplication>
#include <QStyleHints>

#include <algorithm>

QPalette themePalette(Theme theme) {
    struct Colours {
        QPalette::ColorRole role;
        QRgb light, dark, strong;
    };
    static constexpr Colours ALWAYS[] = {
        {QPalette::Window, 0xefefef, 0x323232, 0x000000},
        {QPalette::WindowText, 0x000000, 0xf0f0f0, 0xffffff},
        {QPalette::Base, 0xffffff, 0x242424, 0x000000},
        {QPalette::Text, 0x000000, 0xf0f0f0, 0xffffff},
        {QPalette::AlternateBase, 0xf7f7f7, 0x2b2b2b, 0x1c1c1c},
        {QPalette::PlaceholderText, 0x6b6b6b, 0x9c9c9c, 0xd6d6d6},
        {QPalette::Button, 0xefefef, 0x323232, 0x000000},
        {QPalette::ButtonText, 0x000000, 0xf0f0f0, 0xffffff},
        {QPalette::Highlight, 0x2a7cb0, 0x2a7cb0, 0xffe14d},
        {QPalette::HighlightedText, 0xffffff, 0xffffff, 0x000000},
        {QPalette::Accent, 0x2a7cb0, 0x2a7cb0, 0xffe14d},
        {QPalette::BrightText, 0xffffff, 0xffffff, 0xffffff},
        {QPalette::Link, 0x0000ff, 0x4ea6dc, 0x7fd4ff},
        {QPalette::LinkVisited, 0x7a2a9c, 0xc39ae0, 0xe0b3ff},
        {QPalette::ToolTipBase, 0xffffdc, 0xffffdc, 0x000000},
        {QPalette::ToolTipText, 0x000000, 0x000000, 0xffffff},
        {QPalette::Light, 0xffffff, 0x4b4b4b, 0xffffff},
        {QPalette::Midlight, 0xf7f7f7, 0x3e3e3e, 0xd6d6d6},
        {QPalette::Mid, 0xb8b8b8, 0x262626, 0xb0b0b0},
        {QPalette::Dark, 0xa0a0a0, 0x212121, 0xb0b0b0},
        {QPalette::Shadow, 0x767676, 0x141414, 0xffffff},
    };
    static constexpr Colours DISABLED[] = {
        {QPalette::WindowText, 0xa0a0a0, 0x828282, 0xa6a6a6},
        {QPalette::Text, 0xa0a0a0, 0x828282, 0xa6a6a6},
        {QPalette::ButtonText, 0xa0a0a0, 0x828282, 0xa6a6a6},
        {QPalette::Highlight, 0xb8b8b8, 0x4b4b4b, 0x4b4b4b},
    };
    const auto pick = [theme](const Colours &colours) {
        return QColor(theme == Theme::Light ? colours.light : theme == Theme::Dark ? colours.dark : colours.strong);
    };
    QPalette palette;
    for (const auto &colours : ALWAYS)
        palette.setColor(colours.role, pick(colours));
    for (const auto &colours : DISABLED)
        palette.setColor(QPalette::Disabled, colours.role, pick(colours));
    return palette;
}

double smallestText() {
#ifdef Q_OS_MACOS
    // Not where Qt draws without the system's own fonts, as in the tests: its text is 9 pt there, as on the other systems.
    if (QGuiApplication::platformName() == QLatin1String("cocoa"))
        return scaled(11.0);
#endif
    return scaled(8.0);
}

QColor wrongColour(const QPalette &palette) {
    return palette.window().color().lightness() < 128 ? QColor(0xff9a92) : QColor(0xb3261e);
}

QColor rightColour(const QPalette &palette) {
    return palette.window().color().lightness() < 128 ? QColor(0x8ce99a) : QColor(0x2b7a3b);
}

QColor checkColour(const QPalette &palette) {
    return palette.window().color().lightness() < 128 ? QColor(0xffb74d) : QColor(0x9a5b00);
}

QFont smallFont(QFont font, double smallest) {
    font.setPointSizeF(std::max(font.pointSizeF() - scaled(1.5), smallest));
    return font;
}

/** Of 255: a reference part is drawn at 40 % (R-XCH-008 C4). */
constexpr int REFERENCE_ALPHA = 102;

ViewColours viewColours(const QPalette &palette) {
    if (palette.window().color() == Qt::black) // high contrast, where every line is light and every ground nearly black
        return {.background = QColor(Qt::black), .face = QColor(0x3a3a3a), .edge = QColor(0xffffff),
                .hoverFace = QColor(0x1f5a7a), .hoverEdge = QColor(0x7fd4ff), .accentFace = QColor(0x5c4d00), .accent = QColor(0xffe14d),
                .grid = QColor(0x4a4a4a), .sketchFree = QColor(0x6fc3ff), .sketchDefined = QColor(0xffffff), .sketchConflict = QColor(0xff8080),
                .plane = QColor(255, 255, 255, 24), .planeEdge = QColor(0xc8c8c8), .cube = QColor(0x2a2a2a), .cubeCurrent = QColor(0x1f5a7a),
                .cubeEdge = QColor(0xffffff), .cubeText = QColor(0xffffff), .corner = QColor(Qt::black),
                .axes = {{{QColor(0xff8f8f), QColor(0x8f3f45)}, {QColor(0x7cf08f), QColor(0x33804a)}, {QColor(0x8fd0ff), QColor(0x3a70a8)}}},
                .axisLetter = QColor(Qt::black), .changedFace = QColor(0xb85c00), .changed = QColor(0xffb347),
                .ghost = QColor(0x7fd4ff), .ghostFailed = QColor(0xff8080), .ghostCheck = QColor(0xffb74d),
                .reference = QColor(215, 215, 215, REFERENCE_ALPHA), .overlay = QColor(0xd9a6ff)};
    if (palette.window().color().lightness() < 128)
        return {.background = QColor(0x26292d), .face = QColor(0x5a626b), .edge = QColor(0xe4e8ec),
                .hoverFace = QColor(0x55788f), .hoverEdge = QColor(0x9ad4f7), .accentFace = QColor(0x2c5f9e), .accent = QColor(0x6fb4ff),
                .grid = QColor(0x3a3f45), .sketchFree = QColor(0x5aa9ff), .sketchDefined = QColor(0xffffff), .sketchConflict = QColor(0xff8a80),
                .plane = QColor(200, 208, 216, 28), .planeEdge = QColor(0xa9b1ba), .cube = QColor(0x59616a), .cubeCurrent = QColor(0x2f4a66),
                .cubeEdge = QColor(0xa9b1ba), .cubeText = QColor(0xf5f5f5), .corner = QColor(0x26292d),
                .axes = {{{QColor(0xff8787), QColor(0x7a3b3f)}, {QColor(0x69db7c), QColor(0x2f6a3c)}, {QColor(0x74c0fc), QColor(0x2f5f8a)}}},
                .axisLetter = QColor(0x1a1a1a), .changedFace = QColor(0xc8752e), .changed = QColor(0xffa94d),
                .ghost = QColor(0x4dabf7), .ghostFailed = QColor(0xff6b6b), .ghostCheck = QColor(0xffa94d),
                .reference = QColor(176, 176, 176, REFERENCE_ALPHA), .overlay = QColor(0xc792ea)};
    return {.background = QColor(0xf7f8fa), .face = QColor(0xd3d8dd), .edge = QColor(0x3b4046),
            .hoverFace = QColor(0xc4e4fa), .hoverEdge = QColor(0x2b86c5), .accentFace = QColor(0x86b6ee), .accent = QColor(0x1758ad),
            .grid = QColor(0xe1e5ea), .sketchFree = QColor(0x1a6fe0), .sketchDefined = QColor(0x111111), .sketchConflict = QColor(0xc62828),
            .plane = QColor(90, 98, 107, 28), .planeEdge = QColor(0x7b828a), .cube = QColor(0xe3e6ea), .cubeCurrent = QColor(0xdcebfb),
            .cubeEdge = QColor(0x7b828a), .cubeText = QColor(0x222222), .corner = QColor(0xffffff),
            .axes = {{{QColor(0xd62f2f), QColor(0xf4a3a3)}, {QColor(0x28813a), QColor(0xa8dbb4)}, {QColor(0x1971c2), QColor(0xa5c8ec)}}},
            .axisLetter = QColor(0xffffff), .changedFace = QColor(0xf6b27a), .changed = QColor(0xe8730c),
            .ghost = QColor(0x1c7ed6), .ghostFailed = QColor(0xd32f2f), .ghostCheck = QColor(0xe8890c),
            .reference = QColor(110, 110, 110, REFERENCE_ALPHA), .overlay = QColor(0x8e44c9)};
}

namespace {

Theme &themeNow() {
    static Theme theme = Theme::Light;
    return theme;
}

Theme systemTheme() {
    return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark ? Theme::Dark : Theme::Light;
}

} // namespace

Theme currentTheme() { return themeNow(); }

void useTheme(Theme theme) {
    themeNow() = theme;
    if (interfaceScale() == 1 && theme != Theme::HighContrast)
        QApplication::setStyle(QStringLiteral("fusion"));
    else
        QApplication::setStyle(new InterfaceStyle(theme == Theme::HighContrast)); // the app owns it
    QApplication::setPalette(themePalette(theme)); // also replaces the colours macOS gives to single sorts of controls
    applyInterfaceFonts();                         // a change of the system's colours also gives macOS's fonts back
}

void followAppearance(Settings &settings) {
    const auto showTheme = [&settings] {
        const auto choice = settings.theme();
        auto *hints = QGuiApplication::styleHints();
        // So that what the system draws, such as the title bar, goes with it.
        if (choice == ThemeChoice::System)
            hints->unsetColorScheme();
        else
            hints->setColorScheme(choice == ThemeChoice::Light ? Qt::ColorScheme::Light : Qt::ColorScheme::Dark);
        useTheme(choice == ThemeChoice::System  ? systemTheme()
                 : choice == ThemeChoice::Light ? Theme::Light
                 : choice == ThemeChoice::Dark  ? Theme::Dark
                                                : Theme::HighContrast);
    };
    setInterfaceScale(settings.scale());
    showTheme();
    // Queued: a choice comes from a control that is still being clicked, and Qt gives the app the system's colours first.
    QObject::connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, &settings, showTheme, Qt::QueuedConnection);
    QObject::connect(&settings, &Settings::themeChanged, &settings, showTheme, Qt::QueuedConnection);
    QObject::connect(&settings, &Settings::scaleChanged, &settings, [&settings] { setInterfaceScale(settings.scale()); }, Qt::QueuedConnection);
}
