#include "module_check_words.h"

#include "stock_facts.h"

#include <QLocale>

using namespace Qt::StringLiterals;

namespace {

QString capital(QString text) {
    if (!text.isEmpty())
        text[0] = text[0].toUpper();
    return text;
}

} // namespace

QString ModuleCheckWords::listed(const QJsonArray &names) {
    QStringList all;
    for (const auto &name : names)
        all << tr("the %1").arg(name.toString());
    if (all.size() < 2)
        return all.join(QString());
    const auto last = all.takeLast();
    return tr("%1 and %2").arg(all.join(tr(", ")), last);
}

ModuleCheckWords::ModuleCheckWords(const Project &project, const QJsonArray &rows) : m_project(project) {
    const auto keep = [](QStringList &list, const QString &one) {
        if (!one.isEmpty() && !list.contains(one))
            list << one;
    };
    for (const auto &row : rows) {
        const auto kind = row["kind"_L1].toString(), feature = row["feature"_L1].toString(), state = row["state"_L1].toString();
        if (kind == "unchecked"_L1)
            keep(m_free, feature);
        else if (kind == "stop"_L1)
            keep(m_stops, state == "missing"_L1 || state == "unsupplied"_L1 ? QString() : row["designator"_L1].toString());
        else if (kind == "battery"_L1)
            keep(m_batteries, feature);
        m_hasCables = m_hasCables || kind == "cable"_L1;
    }
}

bool ModuleCheckWords::isUnchecked(const QJsonObject &row) const {
    const auto kind = row["kind"_L1].toString(), state = row["state"_L1].toString();
    if (kind == "stop"_L1)
        return state == "nothing"_L1 || state == "missing"_L1 || state == "unsupplied"_L1;
    if (kind == "battery"_L1)
        return state == "room"_L1 && row["other"_L1].toString().isEmpty();
    return kind != "cable"_L1 && m_free.contains(row["feature"_L1].toString());
}

// trace: SCR-ELEC-09.A1
QString ModuleCheckWords::level(const QJsonObject &row) const {
    const auto level = row["level"_L1].toString();
    if (level == "ok"_L1)
        return isUnchecked(row) ? tr("Not checked") : tr("OK");
    return level == "error"_L1 ? tr("Error") : tr("Warning");
}

QString ModuleCheckWords::row(const QJsonObject &row) const {
    const auto kind = row["kind"_L1].toString(), name = row["name"_L1].toString();
    if (kind == "stop"_L1)
        return tr("%1: %2").arg(level(row), ofStop(row));
    if (kind == "cable"_L1)
        return tr("%1: %2").arg(level(row), ofCable(row));
    if (kind == "battery"_L1 && m_batteries.size() < 2)
        return tr("%1: %2").arg(level(row), ofBattery(row));
    return tr("%1: %2 (%3)").arg(level(row), kind == "battery"_L1 ? ofBattery(row) : ofModule(row), name);
}

QString ModuleCheckWords::length(const QJsonObject &row, QLatin1StringView key) const { return lengthWords(m_project, row[key].toDouble()); }

// trace: SCR-ELEC-09.E5
QString ModuleCheckWords::ofModule(const QJsonObject &row) const {
    const auto kind = row["kind"_L1].toString(), state = row["state"_L1].toString(), port = row["port"_L1].toString();
    if (kind == "unchecked"_L1)
        return tr("Not inside a case, so there is nothing to measure");
    if (kind == "clearance"_L1) {
        if (row["level"_L1].toString() == "error"_L1)
            return tr("Touches a part or cuts into it");
        return row["level"_L1].toString() == "ok"_L1 ? tr("%1 clear around every part").arg(length(row, "distance"_L1)) : tr("Only %1 clear to the next part").arg(length(row, "distance"_L1));
    }
    if (state == "aligned"_L1)
        return tr("%1 port lines up with the side hole").arg(port);
    if (state == "off"_L1)
        return tr("%1 port is %2 off the middle of the side hole").arg(port, length(row, "offset"_L1));
    return state == "blocked"_L1 ? tr("%1 port has a wall in front of it and no hole").arg(port) : tr("Nothing is in front of the %1 port").arg(port);
}

// trace: SCR-ELEC-09.E2, R-ELEC-035.C2, R-ELEC-035.C3, R-ELEC-035.C4, R-ELEC-035.C5
QString ModuleCheckWords::ofStop(const QJsonObject &row) const {
    const auto state = row["state"_L1].toString(), relay = row["relay"_L1].toString();
    const auto motors = row["motors"_L1].toArray();
    if (state == "missing"_L1)
        return tr("There is no E-stop in the circuit, so nothing breaks the power of %1 in an emergency.").arg(listed(motors));
    if (state == "unsupplied"_L1)
        return tr("The circuit does not say what supplies %1, so an E-stop could not be checked for it.").arg(listed(motors));
    const auto stop = m_stops.size() > 1 ? tr("The E-stop %1").arg(row["designator"_L1].toString()) : tr("The E-stop");
    if (state == "breaks"_L1) {
        const auto what = motors.size() == 1 ? tr("%1's power").arg(listed(motors)) : tr("the power of %1").arg(listed(motors));
        return relay.isEmpty() ? tr("%1 breaks %2.").arg(stop, what) : tr("%1 breaks %2 through the %3.").arg(stop, what, relay);
    }
    if (state == "only_tells"_L1)
        return tr("%1 only tells the %2. It must cut motor power itself, or through a relay.").arg(stop, row["controller"_L1].toString());
    if (state == "bypassed"_L1)
        return tr("%1 still has a way to its supply that does not go through the E-stop.").arg(capital(listed(motors)));
    if (state == "loose"_L1)
        return tr("%1 has a contact that is connected to nothing, so it stops nothing.").arg(stop);
    return tr("%1 is connected, but the circuit has no motor with a supply.").arg(stop);
}

// trace: SCR-ELEC-09.S3, R-ELEC-036.C3, R-ELEC-036.C4, R-ELEC-036.V1
QString ModuleCheckWords::ofBattery(const QJsonObject &row) const {
    const auto state = row["state"_L1].toString(), other = row["other_name"_L1].toString(), distance = length(row, "distance"_L1);
    if (state == "points"_L1)
        return tr("Battery: %1 of 3 points confirmed").arg(row["confirmed"_L1].toArray().size());
    if (state == "edge"_L1)
        return tr("Battery: a sharp edge of %1 is %2 away. An edge can cut into a cell.").arg(other, distance);
    if (state == "screw"_L1)
        return tr("Battery: %1 is %2 away. A screw can pierce a cell.").arg(other, distance);
    if (state == "unknown"_L1)
        return tr("Battery: %1 could not be searched for sharp edges. Look at it yourself.").arg(other);
    if (other.isEmpty())
        return tr("Battery: no board is in the model, so there is no distance to measure.");
    if (row["level"_L1].toString() == "error"_L1)
        return tr("Battery: it touches %1 or cuts into it.").arg(other);
    return row["level"_L1].toString() == "ok"_L1 ? tr("Battery: %1 clear to %2").arg(distance, other) : tr("Battery: only %1 clear to %2").arg(distance, other);
}

QString ModuleCheckWords::place(const QJsonObject &row) const {
    if (!row.contains("joint"_L1))
        return {};
    const double at = row["position"_L1].toDouble();
    return tr(" This is with %1 at %2.").arg(row["joint"_L1].toString(), row["turns"_L1].toBool() ? tr("%1°").arg(QLocale().toString(at, 'f', 0)) : lengthWords(m_project, at));
}

// trace: SCR-ELEC-09.E4, SCR-ELEC-09.E6, R-ELEC-037.C3, R-ELEC-037.C5
QString ModuleCheckWords::ofCable(const QJsonObject &row) const {
    const auto state = row["state"_L1].toString(), name = row["name"_L1].toString();
    if (state == "tight"_L1)
        return tr("%1 bends to %2. It needs at least %3.").arg(name, length(row, "radius"_L1), length(row, "bend"_L1)) + place(row);
    if (state == "through"_L1)
        return tr("%1 goes through %2.").arg(name, row["other_name"_L1].toString()) + place(row);
    if (state == "asks"_L1)
        return tr("The %1 moves. Say in Wiring how its cable travels.").arg(name);
    if (state == "chain"_L1)
        return tr("%1 is in a cable chain: %2 long, %3 links, bent to %4, for %5 of travel.")
            .arg(name, length(row, "length"_L1), QString::number(row["links"_L1].toInt()), length(row, "radius"_L1), length(row, "travel"_L1));
    if (state == "no_chain"_L1)
        return tr("%1 has no cable chain. %2").arg(name, row["reason"_L1].toString());
    if (state == "no_bend"_L1)
        return tr("How far %1 may be bent is not known. Its data sheet says it; type it in Wiring.").arg(name);
    if (state == "unplaced"_L1)
        return tr("%1 has an end that is not in the model, so its way was not checked.").arg(name);
    if (state == "open_ended"_L1)
        return tr("%1 slides without a limit, so %2 was not checked along the way.").arg(row["joint"_L1].toString(), name);
    return tr("%1 is not bent too far and goes through nothing.").arg(name);
}

// trace: SCR-ELEC-09.E7
QString ModuleCheckWords::notLookedAt() const {
    QStringList all{tr("a short circuit, a wrong voltage on a pin and what a wire can carry")};
    if (!m_stops.isEmpty())
        all << tr("whether the E-stop stays pressed in, what current its contacts and the relay can carry, power that a controller gets over USB, and a motor that runs straight from a controller");
    if (!m_batteries.isEmpty())
        all << tr("the state and the charging of the battery, room for it to swell, square edges, and anything sharp that is not in the model");
    if (m_hasCables)
        all << tr("the way of a cable chain through the model, two joints that move at once, and the first bit of a cable at each plug");
    return tr("Not checked: %1.").arg(all.join(tr("; ")));
}
