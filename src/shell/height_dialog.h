/**
 * @file
 * Measures how high the copper lies before a shallow cut, with a probe or by hand (DLG-CAM-06, R-CAM-037).
 */
#pragma once

#include "widget_forwards.h"

#include <QDialog>
#include <QJsonObject>
#include <QList>
#include <QString>

#include <functional>
#include <optional>

class HeightGrid;
class WrappedLabel;

/**
 * The grid of a setup, the steps to measure it, and the heights so far. The window behind it stays usable: the heights are kept in the
 * job, so the dialog can be closed and opened again at the machine. It changes nothing itself; whoever has it sends the commands.
 */
class HeightDialog : public QDialog {
    Q_OBJECT
public:
    /** What it asks of the system. */
    struct Work {
        /** Writes the probing file where somebody wants it, and gives what there is to say about it: the place, or why it was not written. */
        std::function<QString(QWidget &over, const QString &name, const QByteArray &file)> save;
        /** Asks for the file with the results; empty is Cancel. */
        std::function<QString(QWidget &over)> open;
    };
    HeightDialog(Work work, QWidget *parent = nullptr);

    /** Begins with a setup on a machine, as its library has it. */
    void begin(const QString &setup, const QJsonObject &machine);
    const QString &setup() const { return m_setup; }
    /** Shows a view `height_map` of the core. */
    void showMap(const QJsonObject &map);
    /** Takes nothing until the next view comes: the one that is shown is being worked out again. */
    void wait();
    /** Shows why the last change was not made. */
    void refuse(const QString &reason);

signals:
    /** The height map is to be changed by this command. */
    void wanted(const QString &command, const QJsonObject &args);

private:
    QWidget *makeGrid();
    QWidget *makeHand();
    QWidget *makeProbe();
    QWidget *makeTable();
    void send(const QString &command, QJsonObject args);
    /** The change of a grid, or of whether the map counts. */
    void change(const QJsonObject &args);
    /** Sends a reading, or takes it away when the text is empty; false when the text is no number. */
    bool type(int point, const QString &text);
    /** What the heights are measured for, as the core gave it. */
    QJsonObject measured(QJsonObject args) const;
    void takeNext();
    /** Says that what is asked about the heights is right. */
    void confirm();
    void goTo(int point);
    void loadResults();
    void showTable();
    void showWords();
    bool isByHand() const;
    /** A length of the machine as it is read there. */
    QString read(double length, int decimals) const;
    /** The next point that has no height yet and for which none was sent, after this one and then from the start; 0 when there is none. */
    int unmeasuredAfter(int point) const;
    QJsonObject pointAt(int point) const;

    Work m_work;
    QString m_setup, m_refused;
    QJsonObject m_machine, m_map;
    QList<int> m_sent; ///< Points whose height is on its way: the map that is shown does not have it yet.
    int m_point = 0;
    bool m_isFilling = false, m_isWaiting = false; ///< Waiting: the grid may change, so nobody knows yet where its points are.

    HeightGrid *m_grid;
    WrappedLabel *m_count, *m_ends, *m_message, *m_why, *m_guide, *m_saved, *m_zero, *m_side;
    QSpinBox *m_columns, *m_rows;
    QComboBox *m_method, *m_units;
    QWidget *m_hand = nullptr, *m_probe = nullptr;
    QLabel *m_pointName;
    QLineEdit *m_reading;
    QPushButton *m_next, *m_confirm, *m_save, *m_load, *m_clear, *m_off;
    QTableWidget *m_table;
};
