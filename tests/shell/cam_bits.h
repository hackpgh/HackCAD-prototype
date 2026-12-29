// A space folder with bits in its drawers, for the tests of the tool library and of the panel of a cut. Nobody has these drawers: the
// sizes and speeds are those of the starter set, and the shop names and drawers are made up.
#pragma once

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QString>

namespace cam_bits {

using namespace Qt::StringLiterals;

struct Drawer {
    QString id, name, drawer;
};

/** Twelve bits of the starter set as a shop would call them. */
inline QList<Drawer> twelve() {
    return {{u"carbide3d-201"_s, u"1/4 in flat upcut"_s, u"B3"_s},     {u"whiteside-ru2100"_s, u"1/4 in flat, long"_s, u"B3"_s},
            {u"whiteside-ud2102"_s, u"1/4 in compression"_s, u"B4"_s}, {u"carbide3d-102"_s, u"1/8 in flat"_s, u"B1"_s},
            {u"whiteside-ru1600"_s, u"1/8 in flat, long"_s, u"B1"_s},  {u"carbide3d-112"_s, u"1/16 in flat"_s, u"B2"_s},
            {u"carbide3d-202"_s, u"1/4 in ball"_s, u"C1"_s},           {u"carbide3d-101"_s, u"1/8 in ball"_s, u"C1"_s},
            {u"whiteside-sc64"_s, u"Tapered ball"_s, u"C2"_s},         {u"carbide3d-302"_s, u"60° V-bit"_s, u"A1"_s},
            {u"carbide3d-301"_s, u"90° V-bit"_s, u"A2"_s},             {u"carbide3d-mcfly"_s, u"1 in surfacing"_s, u"B5"_s}};
}

/** Puts a `cam_bit` in the bits of this folder. */
inline bool write(const QString &folder, const QJsonObject &bit) {
    QFile file(folder + u"/bits/%1.json"_s.arg(bit["id"_L1].toString()));
    return QDir(folder).mkpath(u"bits"_s) && file.open(QIODevice::WriteOnly) && file.write(QJsonDocument(bit).toJson()) > 0;
}

/** Puts a bit of the starter set in a drawer of this folder. */
inline bool fill(const QString &folder, const Drawer &drawer) {
    QFile known(QStringLiteral(HACKCAD_DATA "/bits/%1.json").arg(drawer.id));
    if (!known.open(QIODevice::ReadOnly))
        return false;
    auto bit = QJsonDocument::fromJson(known.readAll()).object();
    bit["name"_L1] = drawer.name;
    bit["drawer"_L1] = drawer.drawer;
    return write(folder, bit);
}

inline bool fill(const QString &folder) {
    for (const auto &drawer : twelve())
        if (!fill(folder, drawer))
            return false;
    return true;
}

} // namespace cam_bits
