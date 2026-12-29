/**
 * @file
 * The panel Tolerance of a drawing sheet: what must be right about a face, within which value and measured from which datums
 * (SCR-DRAW-01 E8, R-DRW-011).
 */
#pragma once

#include "panel_status.h"
#include "tool_panel.h"

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

#include <array>

class PictureButton;
class Project;
class QComboBox;
class QFormLayout;
class QLabel;
class QPushButton;
class QWidget;
class ValueField;

/** Shows an answer of the core's view `geometric_tolerance`. It changes nothing in the project: its owner sends the commands. */
class GeometricPanel : public ToolPanel, public PanelStatus {
    Q_OBJECT
public:
    explicit GeometricPanel(Project &project, QWidget *parent = nullptr);

    /** Empties it for another face or tolerance, until show() has what is known of that. */
    void clear();
    /** Shows an answer. What was typed or chosen since clear() stays. */
    void showAnswer(const QJsonObject &answer);
    /** The project has what is shown now, and the next answer tells it. */
    void settle() { m_isEdited = m_isTyped = false; }
    /** Shows again what the project has, as Cancel does. */
    void restore();

    /** Whether something was typed or chosen that the project does not have. */
    bool isEdited() const { return m_isEdited; }
    /** Whether the chosen characteristic is measured from datums, and the frame has room for another one. */
    bool wantsDatum() const;
    /** Puts a datum in the next free place; says so when it is there already. */
    void addDatum(const QString &letter);
    /** Uses the typed value; false when it has none. */
    bool enter();
    /** `characteristic`, `datums`, and `value` when it was typed. */
    QJsonObject arguments() const;

signals:
    /** Use as datum was clicked. */
    void datumWanted();

private:
    void build();
    void makeButtons(const QJsonArray &characteristics);
    void choose(const QString &characteristic);
    void showDatums();
    void showState();
    QJsonObject rule() const;
    QStringList datums() const;
    void touched();

    Project &m_project;
    QJsonObject m_answer;
    QString m_characteristic;
    QStringList m_letters; ///< Of the datums in the frame.
    bool m_isEdited = false, m_isTyped = false;
    QLabel *m_name, *m_meaning, *m_datumNote, *m_problem;
    QPushButton *m_asDatum;
    QWidget *m_choices, *m_datumBox;
    QList<PictureButton *> m_buttons;
    ValueField *m_value;
    std::array<QComboBox *, 3> m_lists{};
    QFormLayout *m_form;
};
