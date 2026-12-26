/**
 * @file
 * The Name field at the top of the properties panel, for the sketch, part or step that is selected or open (R-APP-029).
 */
#pragma once

#include <QObject>
#include <QPointer>
#include <QString>

#include <functional>
#include <utility>

class ModelTree;
class NameField;
class Project;
class Selection;
class SketchMode;
class ToolRegister;
struct ModeHost;

/**
 * Puts a NameField at the top of the properties panel (SCR-MODEL-01.E6, SCR-SKETCH-02.E7) and shows it while one sketch, part or
 * step is selected, or a sketch is open; a name typed there renames it as one step of undo. It deletes the field when it is deleted.
 */
class PropertiesName : public QObject {
    Q_OBJECT
public:
    /** Builds the field into the properties of the host; what the host names and the sketch mode must live longer. */
    PropertiesName(const ModeHost &host, const SketchMode &sketch);
    ~PropertiesName() override;

    /** Hides the field while `isOther` says that the properties are of something else, such as a stock; call refresh() when it changes. */
    void giveWayWhile(std::function<bool()> isOther) { m_isOther = std::move(isOther); }
    /** Shows the field for what is chosen now. */
    void refresh();

private:
    QString target() const;
    QString nameOf(const QString &id) const;

    Project &m_project;
    const Selection &m_selection;
    const ToolRegister &m_tools;
    const ModelTree &m_tree;
    const SketchMode &m_sketch;
    QPointer<NameField> m_field;
    std::function<bool()> m_isOther;
    QString m_id; ///< Of what the field names; none while it is hidden.
};
