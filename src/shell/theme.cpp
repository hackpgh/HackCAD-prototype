#include "theme.h"

#include <QApplication>
#include <QStyleHints>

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
