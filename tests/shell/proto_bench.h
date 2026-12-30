// A board with holes in the window, and the night light of R-ELEC-001 on it as the tutorial places it.
#pragma once

#include "board_bench.h"
#include "hole_sheet.h"
#include "model_tree.h"

#include <QTreeWidget>

#include <initializer_list>

namespace proto_bench {

using namespace Qt::StringLiterals;

struct ProtoBench : board_bench::Bench {
    QPointF hole(const QString &name) const {
        const auto *found = paper().sheet().named(name);
        return found ? found->at : QPointF(1e6, 1e6);
    }
    void pointAt(const QString &name) const {
        move(hole(name));
        settleLayout();
    }
    bool add(const QString &library, const QString &prefix) const {
        const QJsonArray pins{QJsonObject{{u"number"_s, u"1"_s}}, QJsonObject{{u"number"_s, u"2"_s}}};
        return make(u"add_electronic_part"_s, {{u"library"_s, library}, {u"prefix"_s, prefix}, {u"value"_s, u""_s}, {u"pins"_s, pins}});
    }
    bool put(const QString &name, const QString &from, const QString &to) const {
        return change(u"place_in_holes"_s, {{u"part"_s, name}, {u"hole"_s, from}, {u"to_hole"_s, to}});
    }
    bool half() const { return make(u"add_layout"_s, {{u"type"_s, u"breadboard-half"_s}}) && open(); }
    QStringList holesOf(const QString &name) const {
        QStringList result;
        const auto legs = Bench::part(name)[u"legs"].toArray();
        for (const auto &leg : legs)
            result << leg[u"hole"].toString();
        result.sort();
        return result;
    }
    QString text(const QString &name) const { return in<QLabel>(name)->text(); }
    bool railNet(const QString &name, const QString &net) const { return change(u"set_rail_net"_s, {{u"rail"_s, name}, {u"net"_s, net}}); }
    bool net(const QString &name, const QString &role, std::initializer_list<const char *> pins) const {
        QJsonArray list;
        for (const char *pin : pins)
            list << QString::fromLatin1(pin);
        return make(u"add_net"_s, {{u"name"_s, name}, {u"role"_s, role}, {u"pins"_s, list}});
    }

    /** The night light on a half breadboard without its wires: 9 connections to make (R-ELEC-007 TC-1). */
    bool nightLight() const {
        const auto place = [this](const QString &library, const QString &hole, const QString &toHole) {
            QJsonObject args{{u"library"_s, library}, {u"hole"_s, hole}};
            if (!toHole.isEmpty())
                args[u"to_hole"_s] = toHole;
            return change(u"place_in_holes"_s, args);
        };
        return half() && place(u"arduino-nano"_s, u"d1"_s, {}) && place(u"resistor"_s, u"b18"_s, u"b22"_s) &&
               place(u"led-red"_s, u"c22"_s, u"c25"_s) && place(u"tactile-button"_s, u"e27"_s, {}) &&
               place(u"photoresistor"_s, u"h21"_s, u"h19"_s) && place(u"resistor"_s, u"i19"_s, u"-19"_s) &&
               net(u"5V"_s, u"supply"_s, {"U1.5V", "LDR1.1"}) && net(u"D2"_s, u"signal"_s, {"U1.D2", "S1.1"}) &&
               net(u"D9"_s, u"signal"_s, {"U1.D9", "R1.1"}) && net(u"LED_A"_s, u"signal"_s, {"R1.2", "D1.1"}) &&
               net(u"A0"_s, u"signal"_s, {"U1.A0", "LDR1.2", "R2.1"}) &&
               net(u"GND"_s, u"ground"_s, {"U1.GND1", "U1.GND2", "D1.2", "S1.2", "R2.2"}) && railNet(u"+"_s, u"net-1"_s) &&
               railNet(u"-"_s, u"net-6"_s) && ready();
    }
};

inline QTreeWidgetItem *treeRow(const board_bench::Bench &bench, const QString &name) {
    const auto rows = bench.window.findChild<ModelTree *>()->findChild<QTreeWidget *>(u"parts"_s)->findItems(name, Qt::MatchExactly);
    return rows.isEmpty() ? nullptr : rows.first();
}

} // namespace proto_bench
