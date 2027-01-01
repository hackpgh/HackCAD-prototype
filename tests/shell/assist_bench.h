// A board in the window whose open connections are chosen with a click, as route assist and jumpers need it.
#pragma once

#include "board_bench.h"

#include <QPushButton>

#include <algorithm>

namespace assist_bench {

using namespace Qt::StringLiterals;

struct AssistBench : board_bench::Bench {
    QPushButton &assist() const { return *in<QPushButton>(u"routeAssist"_s); }
    QPushButton &tidy() const { return *in<QPushButton>(u"boardTidy"_s); }
    QString fix(int number) const {
        const auto *button = mode().page().findChild<QAbstractButton *>(u"boardFix%1"_s.arg(number));
        return button && button->isVisible() ? button->text() : QString();
    }
    QJsonArray list(const QString &name) const { return paper().board()[name].toArray(); }
    /** The connections without a trace whose ends are both on the board. */
    int open(const QString &net = {}) const {
        const auto wires = list(u"airwires"_s);
        return static_cast<int>(std::ranges::count_if(wires, [&net](const auto &wire) { return net.isEmpty() || wire[u"shown"].toString() == net; }));
    }
    bool openBoard() const { return Bench::open(); }
    /** Clicks the line of an open connection of this net, where no part is over it. */
    bool choose(const QString &net) const {
        const auto wires = list(u"airwires"_s);
        for (const auto &wire : wires) {
            if (wire[u"shown"].toString() != net)
                continue;
            const QPointF from(wire[u"start"][0].toDouble(), wire[u"start"][1].toDouble()), to(wire[u"end"][0].toDouble(), wire[u"end"][1].toDouble());
            for (int part = 1; part < 40; ++part) {
                const auto at = from + (to - from) * part / 40;
                clickAt(at.x(), at.y());
                if (in<QLabel>(u"traceNet"_s)->isVisible() && in<QLabel>(u"traceNet"_s)->text() == u"Net · "_s + net)
                    return true;
            }
        }
        return false;
    }
    /** Two pins of SDA on one copper layer, and between them a locked trace of GND from edge to edge. */
    bool walled() const {
        const QJsonArray pins{QJsonObject{{u"number"_s, u"1"_s}}, QJsonObject{{u"number"_s, u"2"_s}}};
        bool made = make(u"add_layout"_s, {{u"type"_s, u"milled"_s}, {u"width"_s, 60}, {u"height"_s, 13.2}, {u"copper"_s, 1}});
        for (int i = 0; i < 3; ++i)
            made = made && make(u"add_electronic_part"_s, {{u"library"_s, u"resistor"_s}, {u"prefix"_s, u"R"_s}, {u"value"_s, u"220 Ω"_s}, {u"pins"_s, pins}});
        const auto net = [this](const QString &name, const QStringList &of) {
            return make(u"add_net"_s, {{u"name"_s, name}, {u"role"_s, u"signal"_s}, {u"pins"_s, QJsonArray::fromStringList(of)}});
        };
        return made && net(u"SDA"_s, {u"R1.2"_s, u"R2.1"_s}) && net(u"GND"_s, {u"R3.1"_s, u"R3.2"_s}) && place(u"R1"_s, -20, 0) && place(u"R2"_s, 22, 0) && change(u"place_on_board"_s, {{u"part"_s, u"R3"_s}, {u"x"_s, 0}, {u"y"_s, 0}, {u"rotation"_s, 90}}) &&
               change(u"add_trace"_s, {{u"layer"_s, u"bottom"_s}, {u"width"_s, 0.6}, {u"points"_s, QJsonArray{QJsonArray{0, -5.08}, QJsonArray{0, 5.08}}}}) &&
                change(u"lock_traces"_s, {{u"traces"_s, QJsonArray{u"trace-1"_s}}, {u"locked"_s, true}}) && openBoard();
    }
};

} // namespace assist_bench
