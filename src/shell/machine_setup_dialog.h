/**
 * @file
 * The machine setup (DLG-CAM-04): a machine is filled in step by step, proven with a test in air, and shared with the space.
 */
#pragma once

#include "machine_setup.h"
#include "post_dialog.h"

#include <QDialog>
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QString>

#include <functional>

class AirCutPage;
class QComboBox;
class QLabel;
class QLayout;
class QPushButton;
class QScrollArea;
class QStackedWidget;
class QVBoxLayout;
class SetupField;

/**
 * Asks for the values of a machine in six steps (R-CAM-029 C1). A step with a missing value cannot be left forwards, and the field says
 * what to measure (S1). An incomplete machine opens at the first missing value. To close the dialog keeps what was entered (I2).
 */
class MachineSetupDialog : public QDialog {
    Q_OBJECT
public:
    static constexpr int STEPS = 6;

    /** What the dialog is about. */
    struct Subject {
        QJsonObject machine;         ///< What to finish or to change; empty for a new machine.
        QList<QJsonObject> machines; ///< Those that a new one can be a copy of.
        QString folder;              ///< Where the test file goes unless the member says otherwise.
    };

    MachineSetupDialog(Subject subject, MachineSetup::Places places, PostDialog::Work work = PostDialog::systemWork(), QWidget *parent = nullptr);

    const MachineSetup &setup() const { return m_setup; }
    bool isBusy() const { return m_setup.isRunning(); }
    int step() const; ///< From 1.
    /** Keeps what was entered before the dialog goes. */
    void done(int result) override;

signals:
    /** The machine was kept, tested or shared: its files are other ones. */
    void kept(const QString &id);

private:
    QWidget *makeStart();
    QWidget *makeTravel();
    QWidget *makeSpindle();
    QWidget *makeBits();
    QWidget *makeAirCut();
    QWidget *makeResult();
    QLayout *makeButtons();
    SetupField *addField(QLayout &rows, int kind, const QString &field, const QString &label);
    void go(int step, bool focusField = false);
    void goNext();
    void commit();
    void begin();
    void take(const QString &action);
    void takeTest();
    void takeReport();
    void showTop();
    void bringInSight(QWidget *line);
    void takeShared();
    void showFields();
    void showStep();
    void showResult();
    void refresh();
    void saveTest();
    void showCommandHelp();
    QJsonObject stopper(int step) const;

    Subject m_subject;
    PostDialog::Work m_work;
    MachineSetup m_setup;
    bool m_isOpening = true, m_isClosing = false;
    bool m_isLost = false; ///< What was entered could not be written, and the next Close goes without it.
    QString m_replaces;        ///< `sharedAs` of what somebody else saved in the space, when the member may replace it,
    int m_replacedVersion = 0; ///< and its version.
    QHash<QString, SetupField *> m_fields;
    QString m_asked; ///< The field that the last value was for.

    QScrollArea *m_scroll = nullptr;
    std::function<QSize()> m_wanted; ///< The size at which everything is in sight, if the screen has room.
    QLabel *m_heading, *m_step;
    QStackedWidget *m_pages;
    QComboBox *m_start = nullptr;
    QLabel *m_startNote = nullptr, *m_jog = nullptr, *m_commands = nullptr;
    QPushButton *m_commandHelp = nullptr;
    AirCutPage *m_airCut = nullptr;
    QLabel *m_result = nullptr, *m_missing = nullptr, *m_history = nullptr, *m_shareNote = nullptr, *m_problem = nullptr;
    QPushButton *m_back = nullptr, *m_next = nullptr, *m_share = nullptr, *m_close = nullptr;
};
