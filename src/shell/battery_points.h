/**
 * @file
 * The points that a member confirms for each battery (SCR-ELEC-09 E3, R-ELEC-036 C4).
 */
#pragma once

#include <QJsonArray>
#include <QString>
#include <QStringList>
#include <QWidget>

class QVBoxLayout;

/** Three check boxes for each battery. A program cannot see these things, so it asks. */
class BatteryPoints : public QWidget {
    Q_OBJECT
public:
    BatteryPoints();

    /** Shows the batteries among the rows of the view `design_check`; hidden without any. */
    void showRows(const QJsonArray &rows);

signals:
    /** A box was clicked: the points of that battery that are ticked now. */
    void confirmed(const QString &battery, const QStringList &points);

private:
    void add(const QString &battery, const QString &name, const QStringList &confirmed);

    QVBoxLayout *m_layout;
    QWidget *m_boxes = nullptr;
};
