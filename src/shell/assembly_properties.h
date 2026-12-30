/**
 * @file
 * The properties of a placed part or sub-assembly: its name, source, position, turn and mode.
 */
#pragma once

#include "placement.h"

#include <QString>
#include <QWidget>

#include <array>

class AssemblyWork;
class LengthField;
class NameField;
class Project;
class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;

/** Turns about X, then Y, then Z, in degrees, that together are the turn of a placement. */
std::array<double, 3> anglesOf(const render::Placement &at);
/** The placement at the same place with these turns. */
render::Placement turnedBy(const render::Placement &at, const std::array<double, 3> &angles);

/** The fields in the properties panel while one instance is chosen. They change it at once, each as one step of undo. */
class AssemblyProperties : public QWidget {
    Q_OBJECT
public:
    /** Fields for what is chosen in an assembly; both must live longer. */
    AssemblyProperties(Project &project, AssemblyWork &work, QWidget *parent = nullptr);

    /** Shows the only one that is chosen, or hides the fields. */
    void refresh();
    /** Hides them while another panel has their place. */
    void setCovered(bool isCovered);

private:
    bool set(const QString &key, const QJsonValue &value);
    void place(const render::Placement &at);
    void showMissing(const QString &why);

    Project &m_project;
    AssemblyWork &m_work;
    NameField *m_name;
    QLabel *m_source, *m_why;
    std::array<LengthField *, 3> m_position;
    std::array<QDoubleSpinBox *, 3> m_turn;
    QComboBox *m_mode, *m_other;
    QCheckBox *m_shown, *m_still;
    QString m_path;
    std::array<double, 3> m_angles{}; ///< As typed, while the turn is still theirs.
    render::Placement m_at;
    bool m_isShowing = false, m_isCovered = false;
};
