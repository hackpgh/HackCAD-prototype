/**
 * @file
 * The tool Pin map in the properties (SCR-ELEC-07).
 */
#pragma once

#include "widget_forwards.h"

#include <QJsonObject>
#include <QString>
#include <QWidget>

class PresetRow;
class Project;
class WrappedLabel;

/** The controller, the presets, the pin that is chosen in the table, a part to connect, and the header. It changes nothing itself. */
class PinMapPanel : public QWidget {
    Q_OBJECT
public:
    explicit PinMapPanel(Project &project);

    PresetRow &presets() const { return *m_presets; }
    /** Shows the view `pin_map`. */
    void showMap(const QJsonObject &map);
    /** Shows a pin of the controller, as its row in the map; an empty one for none. */
    void showPin(const QJsonObject &row);
    /** The pin of a part that is to be connected; empty when none is chosen. */
    QString part() const;
    /** Gives the list of what the pin is wired to the keys. */
    void editPin();
    /** Says why something was refused; empty takes it away. */
    void tellProblem(const QString &problem);
    /** The name of the file that the header gets. */
    void showFile(const QString &file);

signals:
    void controllerChosen(const QString &controller);
    /** The pin that is shown goes to this pin of a part, or to nothing when it is empty. */
    void wiredTo(const QString &part);
    void named(const QString &name);
    /** part() is another one. */
    void partChosen();
    /** part() goes to this pin, or to a free one, or to a new converter, when it is empty. */
    void connectWanted(const QString &pin);
    void exportWanted();

private:
    void showTargets();

    PresetRow *m_presets;
    QJsonObject m_map;
    QComboBox *m_controllers, *m_wired, *m_part, *m_target;
    QLabel *m_controllerName, *m_toRoute, *m_file;
    WrappedLabel *m_none, *m_pinName, *m_pinNote, *m_problem, *m_adcText;
    QWidget *m_work, *m_pin, *m_adc;
    QLineEdit *m_name;
    QPushButton *m_connect, *m_export;
};
