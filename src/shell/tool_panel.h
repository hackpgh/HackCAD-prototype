/**
 * @file
 * What the panels of the model tools say to whoever has them: Extrude, Hole, Pattern, and Revolve, Sweep and Loft.
 */
#pragma once

#include <QWidget>

class QComboBox;
class QDoubleSpinBox;
class QFormLayout;
class QLabel;
class QPushButton;
class QSpinBox;

/**
 * A panel of a model tool in the properties panel. It changes nothing in the project; whoever has it listens to these and sends
 * the command.
 */
class ToolPanel : public QWidget {
    Q_OBJECT
public:
    using QWidget::QWidget;

signals:
    /** The cross of what is picked was clicked: the profile, the positions or the items. */
    void clearWanted();
    /** OK, or Enter in a field (SCR-MODEL-05 I4). */
    void accepted();
    /** The Cancel button. */
    void cancelled();
    /** Somebody typed or chose something, or what is picked changed. */
    void edited();
};
