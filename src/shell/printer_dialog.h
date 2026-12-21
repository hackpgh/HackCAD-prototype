/**
 * @file
 * The printer picker and printer profile, DLG-PRINT-01 (R-PRT-001 C6, R-PRT-002 C6 to C8).
 */
#pragma once

#include "printer_profiles.h"

#include <QDialog>
#include <QList>
#include <QSize>
#include <QString>

class Project;
class QLabel;
class QLineEdit;
class QPushButton;
class QVBoxLayout;
class Settings;
class SteadyScrollArea;
class TypeCard;

/**
 * Lists every printer profile with its bed and slots (E1) and shows the one that is selected: its numbers and where they come from
 * (E2) and its gaps (E3). "Use this printer" (E5), a double-click or Enter chooses it for the project as one step of undo; Esc or
 * Cancel leaves the project's printer as it was (I3). "Edit clearances" (E4) turns the gaps into fields, and "Save to my printers"
 * keeps them as the member's own copy of the profile (S2); a gap out of 0 to 2 mm turns red and keeps Save from working (S3).
 */
class PrinterDialog : public QDialog {
    Q_OBJECT
public:
    /** The picker for a project, with the printers of the folders of the settings; both must live longer. */
    PrinterDialog(Project &project, const Settings &settings, QWidget *parent = nullptr);

    /** The printer of the project, as the bed check reads it; empty when it has none. */
    static QString printerOf(const Project &project);

private:
    /** A row of the gaps: its word, its value as text or field, its name and where it comes from. */
    struct GapRow {
        QString name;
        QLabel *value, *origin;
        QLineEdit *field;
    };

    QSize wantedSize() const;
    void makeRoom();
    QWidget *makeDetails();
    void showCards();
    void select(const QString &id);
    void showDetails();
    void edit(bool editing);
    void check();
    void say(const QString &problem);
    void save();
    void use();

    Project &m_project;
    PrinterProfiles m_profiles;
    QString m_chosen;   ///< The printer of the project when the picker opened.
    QString m_selected; ///< The card that is selected; empty when none is.
    bool m_editing = false;
    QVBoxLayout *m_cards;
    QList<TypeCard *> m_cardList;
    QWidget *m_content, *m_details;
    SteadyScrollArea *m_scroll;
    QLabel *m_name, *m_owner, *m_volume, *m_nozzle, *m_slots, *m_sources, *m_problem, *m_copyNote;
    QList<GapRow> m_gaps;
    QPushButton *m_edit, *m_use;
};
