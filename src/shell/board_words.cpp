#include "board_words.h"

#include "length_field.h"
#include "translations.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonValue>
#include <QRegularExpression>

using namespace Qt::StringLiterals;

namespace board_words {
namespace {

struct Words {
    Q_DECLARE_TR_FUNCTIONS(BoardWords)
};

QString netOf(const QJsonObject &board, const QString &item, QStringView list) {
    const auto entries = board[list].toArray();
    for (const auto &one : entries)
        if (one["id"_L1].toString() == item)
            return one["shown"_L1].toString();
    return {};
}

/** An item of a finding: "the trace of GND", "a mounting hole", "R1.1". */
QString itemText(const QJsonObject &board, const QString &item) {
    if (item.startsWith("trace-"_L1) || item == "preview"_L1) {
        const auto net = netOf(board, item, u"traces");
        return net.isEmpty() ? Words::tr("this trace") : Words::tr("the trace of %1").arg(net);
    }
    if (item.startsWith("via-"_L1)) {
        const auto net = netOf(board, item, u"vias");
        return net.isEmpty() ? Words::tr("a via") : Words::tr("a via of %1").arg(net);
    }
    if (item.startsWith("drill-"_L1))
        return Words::tr("a mounting hole");
    if (item.startsWith("keepout-"_L1))
        return Words::tr("the keep-out area");
    return item;
}

QString capital(QString text) {
    if (!text.isEmpty())
        text[0] = text[0].toUpper();
    return text;
}

/** Holes of the board that lie in one line: "Column 19, rows f–j". */
QString runText(const QJsonObject &run) {
    const auto kind = run[u"kind"].toString(), row = run[u"row"].toString(), last = run[u"last_row"].toString(row);
    const int column = run[u"column"].toInt(), lastColumn = run[u"last_column"].toInt(column);
    if (kind == "rail"_L1)
        return capital(railText(run[u"rail"].toString()));
    if (const auto board = run[u"board"]; board.isDouble()) { // one of several breadboards
        auto there = run;
        there.remove(u"board"_s);
        for (const auto *name : {"row", "last_row"})
            if (const auto key = QLatin1StringView(name); there.contains(key))
                there[key] = there[key].toString().section(u':', -1);
        return Words::tr("%1 of board %2", "holes, and which of several breadboards they are on").arg(runText(there)).arg(board.toInt());
    }
    if (kind == "column"_L1)
        return row == last ? Words::tr("Column %1, row %2").arg(column).arg(row) : Words::tr("Column %1, rows %2–%3", "holes of a breadboard").arg(column).arg(row, last);
    if (kind == "strip"_L1 && column != lastColumn)
        return Words::tr("Strip %1, columns %2–%3").arg(row).arg(column).arg(lastColumn);
    return Words::tr("Hole %1", "one hole of a perfboard").arg(row + QString::number(column));
}

/** The first few, and how many more there are. */
QString someOf(QStringList all) {
    constexpr qsizetype MOST = 8;
    if (const auto more = all.size() - MOST; more > 0) {
        all.resize(MOST);
        return Words::tr("%1 and %2 more").arg(all.join(u", "_s)).arg(more);
    }
    return all.join(u", "_s);
}

} // namespace

QString typeText(const QString &type) {
    if (type == "milled"_L1)
        return Words::tr("Milled board");
    if (type == "perfboard"_L1)
        return Words::tr("Perfboard");
    if (type == "stripboard"_L1)
        return Words::tr("Stripboard");
    if (type == "buspattern"_L1)
        return Words::tr("Bus-pattern board");
    return Words::tr("Breadboard");
}

QString railText(const QString &rail) {
    if (const auto colon = rail.indexOf(u':'); colon > 0)
        return Words::tr("%1 of board %2", "a power rail, and which of several breadboards it is on").arg(railText(rail.mid(colon + 1)), rail.left(colon));
    const auto sign = rail.endsWith(u'+') ? u"+"_s : u"−"_s;
    return rail.startsWith("bottom"_L1) ? Words::tr("bottom %1 rail").arg(sign) : Words::tr("top %1 rail").arg(sign);
}

QString endOf(const QJsonObject &end) { return end[end.contains(u"pin") ? u"pin" : u"rail"].toString(); }

QJsonObject endsOf(const QJsonObject &connection) { return {{u"from"_s, endOf(connection[u"from"].toObject())}, {u"to"_s, endOf(connection[u"to"].toObject())}}; }

QString connectionText(const QJsonObject &connection) {
    const auto name = [](const QJsonObject &end) { return end.contains(u"pin") ? end[u"pin"].toString().section(u'.', 0, 0) : railText(end[u"rail"].toString()); };
    return Words::tr("%1: %2 to %3", "a connection: its net and its two parts").arg(connection[u"shown"].toString(), name(connection[u"from"].toObject()), name(connection[u"to"].toObject()));
}

// trace: SCR-ELEC-01.S8
QString newConnectionText(const QJsonObject &connection) {
    const auto name = [](const QJsonObject &end) { return end.contains(u"pin") ? end[u"pin"].toString() : railText(end[u"rail"].toString()); };
    return Words::tr("The circuit now joins %1 and %2, which it did not before.").arg(name(connection[u"from"].toObject()), name(connection[u"to"].toObject()));
}

// trace: SCR-ELEC-01.S4, UXR-ELEC-003.C1
QString extraText(const QJsonObject &extra) {
    const auto kind = extra[u"kind"].toString(), one = extra[u"one"].toString(), other = extra[u"other"].toString(), hole = extra[u"hole"].toString();
    if (kind == "wire"_L1)
        return Words::tr("The wire at %1 joins %2 and %3, which the circuit keeps apart.").arg(hole, one, other);
    if (kind == "bridge"_L1)
        return Words::tr("The solder at %1 joins %2 and %3, which the circuit keeps apart.").arg(hole, one, other);
    return Words::tr("The holes joined to %1 connect %2 and %3, which the circuit keeps apart.").arg(hole, one, other);
}

QString tenthsText(int tenths) { return QString::number(tenths / 10.0, 'f', 1); }

QString wireText(const QJsonObject &wire) {
    const bool isFlat = wire[u"style"].toString() == "flat"_L1;
    auto text = Words::tr("Wire %1 to %2 · %3").arg(wire[u"from"].toString(), wire[u"to"].toString(), isFlat ? Words::tr("flat jumper") : Words::tr("flexible"));
    if (const auto length = wire[u"length"]; length.isDouble())
        text += Words::tr(" · %1 in", "the length of a wire in inches").arg(length.toDouble(), 0, 'f', 1);
    if (const auto net = wire[u"shown"].toString(); !net.isEmpty())
        text += u" · "_s + net;
    return wire[u"side"].toString() == "bottom"_L1 ? text + Words::tr(" · on the underside") : text;
}

// trace: R-ELEC-005.C4
QString joinedText(const QJsonObject &joined) {
    QStringList places, on, nets;
    const auto runs = joined[u"runs"].toArray(), legs = joined[u"legs"].toArray(), wires = joined[u"wires"].toArray(), names = joined[u"nets"].toArray();
    for (const auto &run : runs)
        places << runText(run.toObject());
    for (const auto &leg : legs) {
        const auto name = leg["name"_L1].toString();
        on << (name.isEmpty() ? Words::tr("%1 leg", "a leg of the part %1").arg(leg["part"_L1].toString()) : Words::tr("%1 leg %2").arg(leg["part"_L1].toString(), name));
    }
    if (!wires.isEmpty())
        on << (wires.size() == 1 ? Words::tr("1 wire") : Words::tr("%1 wires").arg(wires.size()));
    for (const auto &net : names)
        nets << net["shown"_L1].toString();
    const auto text = Words::tr("%1: %2", "holes, and what is in them").arg(someOf(places), on.isEmpty() ? Words::tr("free") : someOf(on));
    return nets.isEmpty() ? text : Words::tr("%1 · %2").arg(text, nets.join(u", "_s));
}

// trace: R-ELEC-004.C8
QString legsText(const QJsonObject &preview) {
    const auto all = preview[u"legs"].toArray().size();
    const int good = preview[u"good"].toInt();
    if (good == all && all == 2)
        return Words::tr("Both legs land in free holes");
    return good == all ? Words::tr("All %1 legs land in free holes").arg(all) : Words::tr("%1 of %2 legs land in free holes").arg(good).arg(all);
}

QString withoutCode(const QString &reason) {
    static const QRegularExpression code(u"^[a-z]+(_[a-z]+)+: "_s);
    auto text = reason;
    return coreWords(text.remove(code));
}

QString findingText(const Project &project, const QJsonObject &board, const QJsonObject &finding) {
    const auto kind = finding[u"kind"].toString();
    const auto items = finding[u"items"].toArray();
    const auto one = capital(itemText(board, items.first().toString())), other = itemText(board, items.size() > 1 ? items[1].toString() : QString());
    const auto measured = exactLength(project, finding[u"measured"].toDouble()), required = exactLength(project, finding[u"required"].toDouble());
    if (kind == "clearance"_L1) {
        const auto nets = finding[u"nets"].toArray();
        const auto first = nets.first().toString(), second = nets.size() > 1 ? nets[1].toString() : QString();
        if (!first.isEmpty() && !second.isEmpty() && first != second)
            return Words::tr("%1 and %2 are %3 apart; they need %4.").arg(first, second, measured, required);
        return Words::tr("%1 and %2 are %3 apart; they need %4.").arg(one, other, measured, required);
    }
    if (kind == "trace_width"_L1)
        return Words::tr("%1 is %2 wide; the smallest is %3.").arg(one, measured, required);
    if (kind == "hole_to_edge"_L1)
        return Words::tr("The hole of %1 is %2 from the edge of the board; it needs %3.").arg(itemText(board, items.first().toString()), measured, required);
    if (kind == "hole_to_hole"_L1)
        return Words::tr("The holes of %1 and %2 are %3 apart; they need %4.").arg(itemText(board, items.first().toString()), other, measured, required);
    if (kind == "beyond_outline"_L1)
        return Words::tr("%1 is over the edge of the board.").arg(one);
    if (kind == "parts_overlap"_L1)
        return Words::tr("%1 and %2 are on top of each other.").arg(one, other);
    if (kind == "keep_out"_L1)
        return Words::tr("%1 is in the keep-out area.").arg(one);
    if (kind == "hole_in_copper"_L1)
        return Words::tr("The hole of %1 goes through %2.").arg(itemText(board, items.first().toString()), other);
    if (kind == "no_copper"_L1)
        return Words::tr("The pads of %1 are on the top, and this board has copper on the bottom only.").arg(one);
    return Words::tr("%1 needs a look.").arg(one);
}

QString namesText(QStringList names) {
    if (names.size() < 2)
        return names.join(QString());
    const auto last = names.takeLast();
    return Words::tr("%1 and %2", "names of nets or parts").arg(names.join(u", "_s), last);
}

QString airwireText(const QJsonObject &wire) { return Words::tr("%1: %2 is not joined to %3 yet.").arg(wire[u"shown"].toString(), wire[u"from"].toString(), wire[u"to"].toString()); }

// trace: R-ELEC-009.C6, C7
QString rulesText(const Project &project, const QJsonObject &rules) {
    const auto bit = rules[u"bit"].toObject();
    if (bit.isEmpty())
        return Words::tr("Not checked against a bit");
    const auto depth = exactLength(project, bit[u"depth"].toDouble());
    if (bit[u"kind"].toString() == "v"_L1)
        return Words::tr("From the %1° V-bit at %2").arg(QString::number(bit[u"angle"].toDouble()), depth);
    return Words::tr("From the %1 end mill at %2").arg(exactLength(project, bit[u"diameter"].toDouble()), depth);
}

QString resultText(qsizetype errors, qsizetype unrouted) {
    return Words::tr("%1 · %2").arg(errors == 1 ? Words::tr("1 error") : Words::tr("%1 errors").arg(errors), Words::tr("%1 unrouted").arg(unrouted));
}

} // namespace board_words
