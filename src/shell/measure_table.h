/**
 * @file
 * A small table for what people measure on a thing they have, such as the holes and the ports of a circuit board (DLG-ELEC-07).
 */
#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QWidget>

#include <optional>

class Project;
class QPushButton;
class QTableWidget;

/** Rows that are typed, with a button to add one and one to take the chosen one away. Lengths are in the unit of the project. */
class MeasureTable : public QWidget {
    Q_OBJECT
public:
    /** A column: a text, a length, or one of several words. */
    struct Column {
        QString key;   ///< The name of the value in a row.
        QString title;
        QString tip;
        bool isLength = true;
        bool mayBeZero = false;                  ///< Of a length.
        bool mayBeEmpty = false;                 ///< Of a length: an empty cell leaves it out of the row.
        QList<QPair<QString, QString>> words = {}; ///< The values to choose from, each with what people call it.
    };
    /** @param name the object name of the table, with which those of the buttons begin */
    MeasureTable(const Project &project, const QString &name, const QString &label, const QString &addText, const QString &removeText, const QList<Column> &columns);

    /** Shows rows with their lengths in mm. */
    void load(const QJsonArray &rows);
    /** Adds a row and puts the keyboard into its first cell. */
    void add(const QJsonObject &row);
    /** What add() adds when the button is used. */
    void setNewRow(const QJsonObject &row) { m_newRow = row; }
    /** The rows with their lengths in mm; nothing while a cell cannot be read. */
    std::optional<QJsonArray> rows() const;

    QTableWidget &table() const { return *m_table; }
    QPushButton &addButton() const { return *m_add; }
    QPushButton &removeButton() const { return *m_remove; }

signals:
    void edited();

private:
    void append(const QJsonObject &row);
    void fitHeight();

    const Project &m_project;
    QList<Column> m_columns;
    QJsonObject m_newRow;
    QTableWidget *m_table;
    QPushButton *m_add, *m_remove;
    bool m_loads = false;
};
