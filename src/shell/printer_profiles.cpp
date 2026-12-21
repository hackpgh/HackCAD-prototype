#include "printer_profiles.h"

#include "settings.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QLocale>
#include <QStandardPaths>

#include <algorithm>
#include <cmath>

namespace {

/** The member's folder: the profile folder, or the app's on this computer while there is none. */
QString memberFolderOf(const Settings &settings) {
    const auto &folder = settings.profile().folder();
    return !folder.isEmpty() ? folder : QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
}

} // namespace

const PrinterProfiles::Gap *PrinterProfiles::Printer::gap(const QString &gapName) const {
    const auto found = std::ranges::find(gaps, gapName, &Gap::name);
    return found == gaps.end() ? nullptr : &*found;
}

PrinterProfiles::PrinterProfiles(const Settings &settings) : m_space(settings.spaceFolder()), m_member(memberFolderOf(settings)) { load(); }

void PrinterProfiles::load() {
    m_loaded.reset(hc_load_printers(m_space.toUtf8().constData(), m_member.toUtf8().constData()));
    m_printers.clear();
    m_problems.clear();
    const auto json = QJsonDocument::fromJson(hc_printers_text(m_loaded.get())).object();
    for (const auto &value : json[QLatin1String("printers")].toArray()) {
        const auto one = value.toObject();
        const auto volume = one[QLatin1String("buildVolume")].toObject();
        Printer printer{.id = one[QLatin1String("id")].toString(),
                        .name = one[QLatin1String("name")].toString(),
                        .owner = one[QLatin1String("owner")].toString(),
                        .x = volume[QLatin1String("x")].toDouble(),
                        .y = volume[QLatin1String("y")].toDouble(),
                        .z = volume[QLatin1String("z")].toDouble(),
                        .nozzle = one[QLatin1String("nozzle")].toDouble(),
                        .slotCount = one[QLatin1String("slots")].toInt(),
                        .gaps = {},
                        .sources = {},
                        .source = one[QLatin1String("source")].toObject()};
        const auto gaps = one[QLatin1String("clearances")].toObject();
        for (const auto *name : {"press", "slip", "run", "hinge", "clear"}) {
            const auto gap = gaps[QLatin1String(name)].toObject();
            printer.gaps << Gap{.name = QLatin1String(name),
                                .value = gap[QLatin1String("value")].toDouble(),
                                .origin = gap[QLatin1String("origin")].toString(),
                                .date = QDate::fromString(gap[QLatin1String("date")].toString(), Qt::ISODate)};
        }
        const auto sources = one[QLatin1String("sources")].toObject();
        for (auto source = sources.begin(); source != sources.end(); ++source)
            printer.sources.insert(source.key(), source.value().toString());
        m_printers << printer;
    }
    for (const auto &value : json[QLatin1String("problems")].toArray()) {
        const auto problem = value.toObject();
        m_problems << tr("%1: %2").arg(problem[QLatin1String("file")].toString(), problem[QLatin1String("reason")].toString());
    }
}

const PrinterProfiles::Printer *PrinterProfiles::find(const QString &id) const {
    const auto found = std::ranges::find(m_printers, id, &Printer::id);
    return found == m_printers.end() ? nullptr : &*found;
}

QString PrinterProfiles::save(const QString &id, const QMap<QString, double> &gaps, const QDate &today) {
    QJsonObject values;
    for (auto gap = gaps.begin(); gap != gaps.end(); ++gap)
        values.insert(gap.key(), gap.value());
    const QJsonObject change{{QStringLiteral("printer"), id},
                             {QStringLiteral("clearances"), values},
                             {QStringLiteral("date"), today.toString(Qt::ISODate)}};
    const auto text = QJsonDocument(change).toJson(QJsonDocument::Compact);
    if (hc_save_printer(m_loaded.get(), m_member.toUtf8().constData(), text.constData()) != HC_OK)
        return QString::fromUtf8(hc_last_error());
    load();
    return {};
}

QString PrinterProfiles::volumeText(const Printer &printer) {
    return tr("%1 × %2 × %3 mm").arg(number(printer.x), number(printer.y), number(printer.z));
}

QString PrinterProfiles::slotsText(int count) { return count == 1 ? tr("1 slot") : tr("%1 slots").arg(count); }

QString PrinterProfiles::number(double millimetres) {
    return QLocale::c().toString(std::round(millimetres * 100) / 100, 'g', QLocale::FloatingPointShortest);
}
