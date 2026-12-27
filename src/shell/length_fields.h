/**
 * @file
 * The fields for the lengths that a panel of a model tool always needs, such as the three sizes of a cabinet.
 */
#pragma once

#include <QJsonObject>
#include <QList>
#include <QString>

class Project;
class QFormLayout;
class ToolPanel;
class ValueField;

/** Several fields for lengths, each under the name that its command has for it. They belong to the panel. */
class LengthFields {
public:
    LengthFields(ToolPanel &panel, Project &project) : m_panel(panel), m_project(project) {}

    /**
     * Adds a row. What is typed tells the panel that it was edited, and Enter accepts it.
     * @param key the name of the setting in the command
     * @param spoken what people call the value in a sentence, such as "cabinet width"
     */
    ValueField *add(QFormLayout &form, const QString &key, const QString &label, const QString &spoken, const QString &tip);
    /** The field of a setting; null for one that is not there. */
    ValueField *field(const QString &key) const;
    /** Fills a field with a length of its own for projects in inches and in millimetres, to start from. */
    void start(const QString &key, const QString &inches, const QString &millimetres) const;
    /** Fills the fields with the settings of a step that is opened again. */
    void load(const QJsonObject &settings, const QJsonObject &formulas) const;
    /** Uses what was typed; false, with the focus on the field, when one has no value. */
    bool enter() const;
    /** Puts the focus in the first field, with its text selected. */
    void enterFirst() const;
    /** Whether every field has something in it. */
    bool isComplete() const;
    /** The settings with the formulas as they are being typed, and the parameters to make for them under `create`. */
    QJsonObject arguments() const;
    /** Gives the field of this setting a red border, and takes it from the others; an empty key marks none. */
    void showUnfit(const QString &key) const;

private:
    struct Row {
        QString key;
        ValueField *field;
    };
    ToolPanel &m_panel;
    Project &m_project;
    QList<Row> m_rows;
};
