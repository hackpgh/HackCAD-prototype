#include "theme.h"

#include <QApplication>
#include <QStyleHints>

#include <algorithm>

QPalette themePalette(Theme theme) {
    struct Colours {
        QPalette::ColorRole role;
        QRgb light, dark;
    };
    static constexpr Colours ALWAYS[] = {
        {QPalette::Window, 0xefefef, 0x323232},        {QPalette::WindowText, 0x000000, 0xf0f0f0},
        {QPalette::Base, 0xffffff, 0x242424},          {QPalette::Text, 0x000000, 0xf0f0f0},
        {QPalette::AlternateBase, 0xf7f7f7, 0x2b2b2b}, {QPalette::PlaceholderText, 0x6b6b6b, 0x9c9c9c},
        {QPalette::Button, 0xefefef, 0x323232},        {QPalette::ButtonText, 0x000000, 0xf0f0f0},
        {QPalette::Highlight, 0x2a7cb0, 0x2a7cb0},     {QPalette::HighlightedText, 0xffffff, 0xffffff},
        {QPalette::Accent, 0x2a7cb0, 0x2a7cb0},        {QPalette::BrightText, 0xffffff, 0xffffff},
        {QPalette::Link, 0x0000ff, 0x4ea6dc},          {QPalette::LinkVisited, 0x7a2a9c, 0xc39ae0},
        {QPalette::ToolTipBase, 0xffffdc, 0xffffdc},   {QPalette::ToolTipText, 0x000000, 0x000000},
        {QPalette::Light, 0xffffff, 0x4b4b4b},         {QPalette::Midlight, 0xf7f7f7, 0x3e3e3e},
        {QPalette::Mid, 0xb8b8b8, 0x262626},           {QPalette::Dark, 0xa0a0a0, 0x212121},
        {QPalette::Shadow, 0x767676, 0x141414},
    };
    static constexpr Colours DISABLED[] = {
        {QPalette::WindowText, 0xa0a0a0, 0x828282}, {QPalette::Text, 0xa0a0a0, 0x828282},
        {QPalette::ButtonText, 0xa0a0a0, 0x828282}, {QPalette::Highlight, 0xb8b8b8, 0x4b4b4b},
    };
    const auto pick = [theme](const Colours &colours) { return QColor(theme == Theme::Dark ? colours.dark : colours.light); };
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
        return 11;
#endif
    return 8;
}

QFont smallFont(QFont font, double smallest) {
    font.setPointSizeF(std::max(font.pointSizeF() - 1.5, smallest));
    return font;
}

ViewColours viewColours(const QPalette &palette) {
    if (palette.window().color().lightness() < 128)
        return {.background = QColor(0x26292d), .face = QColor(0x5a626b), .edge = QColor(0xe4e8ec),
                .hoverFace = QColor(0x55788f), .hoverEdge = QColor(0x9ad4f7), .accentFace = QColor(0x2c5f9e), .accent = QColor(0x6fb4ff),
                .plane = QColor(200, 208, 216, 28), .planeEdge = QColor(0xa9b1ba), .cube = QColor(0x59616a), .cubeCurrent = QColor(0x2f4a66),
                .cubeEdge = QColor(0xa9b1ba), .cubeText = QColor(0xf5f5f5), .corner = QColor(0x26292d),
                .axes = {{{QColor(0xff8787), QColor(0x7a3b3f)}, {QColor(0x69db7c), QColor(0x2f6a3c)}, {QColor(0x74c0fc), QColor(0x2f5f8a)}}},
                .axisLetter = QColor(0x1a1a1a)};
    return {.background = QColor(0xf7f8fa), .face = QColor(0xd3d8dd), .edge = QColor(0x3b4046),
            .hoverFace = QColor(0xc4e4fa), .hoverEdge = QColor(0x2b86c5), .accentFace = QColor(0x86b6ee), .accent = QColor(0x1758ad),
            .plane = QColor(90, 98, 107, 28), .planeEdge = QColor(0x7b828a), .cube = QColor(0xe3e6ea), .cubeCurrent = QColor(0xdcebfb),
            .cubeEdge = QColor(0x7b828a), .cubeText = QColor(0x222222), .corner = QColor(0xffffff),
            .axes = {{{QColor(0xd62f2f), QColor(0xf4a3a3)}, {QColor(0x28813a), QColor(0xa8dbb4)}, {QColor(0x1971c2), QColor(0xa5c8ec)}}},
            .axisLetter = QColor(0xffffff)};
}

void useTheme(Theme theme) {
    QApplication::setStyle(QStringLiteral("fusion"));
    QApplication::setPalette(themePalette(theme)); // also replaces the colours macOS gives to single sorts of controls
}

void followSystemTheme() {
    const auto follow = [] {
        useTheme(QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark ? Theme::Dark : Theme::Light);
    };
    follow();
    // Queued: Qt first gives the app the system's own colours, and these have to come after them.
    QObject::connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, qApp, follow, Qt::QueuedConnection);
}
