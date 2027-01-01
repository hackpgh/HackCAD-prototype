/**
 * @file
 * The list of the openings for the ports of a board, in the panels of the tools that make them (DLG-ELEC-03 E7, E8).
 */
#pragma once

#include <QJsonArray>
#include <QObject>
#include <QString>
#include <QStringList>

class Project;
class QListWidget;

/**
 * A row for each port, ticked when it gets an opening, and under a card socket a row for its finger notch. A port that ends too far from
 * a wall, or of which nobody knows the height, has a row that says so and cannot be ticked. Point at a row, or go to it with the arrow
 * keys, and the 3D view shows its opening.
 */
class PortRows : public QObject {
    Q_OBJECT
public:
    /** @param name the object name of the list */
    PortRows(Project &project, const QString &name, QObject *parent);

    /** The list, which the panel that shows it owns. */
    QListWidget &list() const { return *m_list; }
    /** Starts again with what was left out and what has a notch. */
    void load(const QStringList &off, const QStringList &notches);
    /** Shows the ports as the core gives them (`case_port` in the schema). */
    void show(const QJsonArray &ports);
    /** The ports that get no opening. */
    const QStringList &off() const { return m_off; }
    /** The ports whose opening has a notch. */
    const QStringList &notches() const { return m_notches; }
    /** The port that is pointed at, or whose row is current; empty for none. */
    QString pointed() const;

signals:
    /** A row was ticked or unticked. */
    void edited();
    /** pointed() is different. */
    void pointedChanged();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QString words(const QJsonObject &port) const;

    Project &m_project;
    QListWidget *m_list;
    QStringList m_off, m_notches;
    QString m_hovered;
    QJsonArray m_shown;
    bool m_loads = false;
};
