#include "pin_words.h"

#include "project.h"

#include <QColor>
#include <QCoreApplication>
#include <QHash>
#include <QStringList>

#include <cmath>

using namespace Qt::StringLiterals;

QString pin_words::abilitiesText(const QJsonArray &can) {
    const auto has = [&can](const QString &ability) { return can.contains(ability); };
    QStringList words;
    if (has(u"in"_s) && has(u"out"_s))
        words << QCoreApplication::translate("PinWords", "digital");
    else if (has(u"in"_s))
        words << QCoreApplication::translate("PinWords", "digital, input only");
    if (has(u"analog"_s))
        words << QCoreApplication::translate("PinWords", "analog");
    if (has(u"pwm"_s))
        words << QCoreApplication::translate("PinWords", "PWM");
    if (has(u"interrupt"_s))
        words << QCoreApplication::translate("PinWords", "interrupt");
    if (has(u"sda"_s) && has(u"scl"_s))
        words << QCoreApplication::translate("PinWords", "I²C");
    else if (has(u"sda"_s))
        words << QCoreApplication::translate("PinWords", "I²C data");
    else if (has(u"scl"_s))
        words << QCoreApplication::translate("PinWords", "I²C clock");
    return words.join(u", "_s);
}

QColor pin_words::wireColour(const QString &name) {
    static const QHash<QString, QColor> colours{{u"red"_s, {0xd9, 0x2b, 0x2b}},    {u"black"_s, {0x20, 0x20, 0x22}}, {u"yellow"_s, {0xf2, 0xc4, 0x1d}}, {u"green"_s, {0x2e, 0x9e, 0x48}},
                                                {u"orange"_s, {0xee, 0x82, 0x1b}}, {u"white"_s, {0xfa, 0xfa, 0xfa}}, {u"purple"_s, {0x8a, 0x45, 0xc0}}, {u"brown"_s, {0x8a, 0x55, 0x2c}},
                                                {u"pink"_s, {0xf0, 0x86, 0xb4}},   {u"turquoise"_s, {0x20, 0xb3, 0xb3}}};
    return colours.value(name, QColor(0x8c, 0x92, 0x99));
}

QString pin_words::wireName(const QString &colour) {
    static const QHash<QString, const char *> names{
        {u"red"_s, QT_TRANSLATE_NOOP("PinWords", "Red wire")},
        {u"black"_s, QT_TRANSLATE_NOOP("PinWords", "Black wire")},
        {u"yellow"_s, QT_TRANSLATE_NOOP("PinWords", "Yellow wire")},
        {u"green"_s, QT_TRANSLATE_NOOP("PinWords", "Green wire")},
        {u"orange"_s, QT_TRANSLATE_NOOP("PinWords", "Orange wire")},
        {u"white"_s, QT_TRANSLATE_NOOP("PinWords", "White wire")},
        {u"purple"_s, QT_TRANSLATE_NOOP("PinWords", "Purple wire")},
        {u"brown"_s, QT_TRANSLATE_NOOP("PinWords", "Brown wire")},
        {u"pink"_s, QT_TRANSLATE_NOOP("PinWords", "Pink wire")},
        {u"turquoise"_s, QT_TRANSLATE_NOOP("PinWords", "Turquoise wire")},
        {u"grey"_s, QT_TRANSLATE_NOOP("PinWords", "Grey wire")},
    };
    return QCoreApplication::translate("PinWords", names.value(colour, QT_TRANSLATE_NOOP("PinWords", "Wire")));
}

QString pin_words::lengthText(const Project &project, double length) {
    if (project.units().id.startsWith("in"_L1))
        return u"%1 in"_s.arg(length / 25.4, 0, 'f', 1);
    return length < 1000 ? u"%1 mm"_s.arg(length, 0, 'f', 0) : u"%1 m"_s.arg(std::round(length / 10) / 100); // to 10 mm, as the list rounds
}
