/**
 * @file
 * What the design check says in words (SCR-ELEC-09): one sentence for each row of the view `design_check`.
 */
#pragma once

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include <QStringList>

class Project;

/** The sentences for one answer of the view: what they call a thing depends on how many of its kind there are. */
class ModuleCheckWords {
    Q_DECLARE_TR_FUNCTIONS(ModuleCheckWords)

public:
    ModuleCheckWords(const Project &project, const QJsonArray &rows);

    /** The whole row: its level as a word and the sentence. */
    QString row(const QJsonObject &row) const;
    /** Whether nothing could be said of the thing; its level is `ok` then, but it is not right. */
    bool isUnchecked(const QJsonObject &row) const;
    /** What the check does not look at, for the kinds of things that were found; empty for none. */
    QString notLookedAt() const;

private:
    /** `the mill`, `the mill and the pan motor`, `the mill, the pan motor and the fan`. */
    static QString listed(const QJsonArray &names);
    QString level(const QJsonObject &row) const;
    QString ofModule(const QJsonObject &row) const;
    QString ofStop(const QJsonObject &row) const;
    QString ofBattery(const QJsonObject &row) const;
    QString ofCable(const QJsonObject &row) const;
    QString length(const QJsonObject &row, QLatin1StringView key) const;
    /** Where the joint is when it is so, as the end of a sentence; empty for how the parts stand. */
    QString place(const QJsonObject &row) const;

    const Project &m_project;
    QStringList m_free;      ///< The modules that are in no case.
    QStringList m_stops;     ///< The emergency stops, by their designators.
    QStringList m_batteries; ///< By their features.
    bool m_hasCables = false;
};
