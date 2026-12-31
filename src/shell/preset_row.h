/**
 * @file
 * Wiring by a preset, and what was added with it (SCR-ELEC-06 E2, S2, SCR-ELEC-07 E2, E3).
 */
#pragma once

#include "apart_reader.h"
#include "widget_forwards.h"

#include <QJsonObject>
#include <QLatin1StringView>
#include <QString>
#include <QWidget>

class Project;
class WrappedLabel;

/**
 * The list of the presets. Choosing one makes all its connections in one step, or says which parts it still needs, with a way to them in
 * the library; once they are there, a click makes the connections. Below it stands what a command added beside what was asked, such as
 * an analog-to-digital converter, with Undo.
 */
class PresetRow : public QWidget {
    Q_OBJECT
public:
    /**
     * @param clause names the list for the tests
     * @param noteClause names the note
     */
    PresetRow(Project &project, QLatin1StringView clause, QLatin1StringView noteClause);
    ~PresetRow() override;

    /** Reads the presets again, for a controller or for the first one of the circuit. */
    void read(const QString &controller);
    bool isReading() const { return m_reader.isRunning(); }
    /** Forgets what was chosen and what was said. */
    void clear();
    /** Says what a command added, with Undo; empty takes it away. */
    void tellNote(const QString &text);

signals:
    /** Somebody wants to look for this part in the library. */
    void libraryWanted(const QString &part);

private:
    void take(const QJsonObject &answer);
    void showChoice();
    void use();
    void apply();
    QJsonObject chosen() const;

    Project &m_project;
    QJsonObject m_presets;
    QString m_chosen;
    bool m_waits = false; ///< The chosen preset waits for parts.
    QComboBox *m_list;
    WrappedLabel *m_words, *m_noteText;
    QPushButton *m_act;
    QFrame *m_note;
    ApartReader m_reader; ///< Last, as it delivers to what is above.
};
