/**
 * @file
 * The printer profiles as the window shows them (R-PRT-001, R-PRT-002).
 */
#pragma once

#include "hackcad/hc_api.h"

#include <QCoreApplication>
#include <QDate>
#include <QJsonObject>
#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>

#include <memory>

class Settings;

/**
 * The printers that hc_load_printers() reads: the built-in ones, those of the space folder and the member's own, which are kept in
 * `printers` of the profile folder, or of the app's folder on this computer while there is none. They are read when asked for: a
 * folder answers within two seconds or counts as away.
 */
class PrinterProfiles {
    Q_DECLARE_TR_FUNCTIONS(PrinterProfiles)

public:
    /** One gap of a printer. */
    struct Gap {
        QString name;   ///< As formulas read it after `printer.`, such as `slip`.
        double value = 0;
        QString origin; ///< `default`, `edited` or `Test fit`.
        QDate date;     ///< Of an edit or a test; invalid for a default.
    };

    /** A printer, as the picker lists it. */
    struct Printer {
        QString id, name;
        QString owner; ///< `builtIn`, `space` or `member`.
        double x = 0, y = 0, z = 0, nozzle = 0;
        int slotCount = 0; ///< Filaments it can print at once.
        QString slicer;    ///< `bambustudio` or `prusaslicer`, that the profile names; empty when it names none.
        QList<Gap> gaps;                ///< press, slip, run, hinge, clear.
        QMap<QString, QString> sources; ///< By field of the file: where its numbers come from.
        QJsonObject source;             ///< What set_printer takes.

        /** A gap by its name; null when there is none. */
        const Gap *gap(const QString &gapName) const;
    };

    /** Reads the printers of the space folder and the member's folder of the settings. */
    explicit PrinterProfiles(const Settings &settings);

    const QList<Printer> &printers() const { return m_printers; }
    /** A printer by its ID; null when there is none. */
    const Printer *find(const QString &id) const;
    /** The files that were ignored, each with its reason. */
    const QStringList &problems() const { return m_problems; }
    /** The folder the member's own printers are kept in, under `printers`. */
    const QString &memberFolder() const { return m_member; }

    /**
     * Saves changed gaps of a printer as the member's own profile and reads the printers again; empty when that worked, otherwise
     * why not, such as "Enter a gap between 0 and 2 mm".
     */
    QString save(const QString &id, const QMap<QString, double> &gaps, const QDate &today);

    /** "250 × 210 × 220 mm". */
    static QString volumeText(const Printer &printer);
    /** "1 slot", "4 slots". */
    static QString slotsText(int count);
    /** A size in mm as people write it, to a hundredth: "0.2", "44". */
    static QString number(double millimetres);

private:
    struct Free {
        void operator()(hc_printers *printers) const { hc_free_printers(printers); }
    };

    void load();

    QString m_space, m_member;
    std::unique_ptr<hc_printers, Free> m_loaded;
    QList<Printer> m_printers;
    QStringList m_problems;
};
