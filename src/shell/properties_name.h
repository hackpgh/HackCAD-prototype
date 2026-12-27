/**
 * @file
 * The Name field at the top of the properties panel, and the process of a body below it, for the sketch, part or step that is selected or open (R-APP-029).
 */
#pragma once

#include <QObject>
#include <QPointer>
#include <QString>

#include <QStringView>

#include <functional>
#include <utility>

class ModelTree;
class NameField;
class QBoxLayout;
class QLabel;
class QWidget;
class ProcessChip;
class Project;
class Selection;
class SketchMode;
class ToolRegister;
struct ModeHost;

/** Puts `widget` into the properties under the widget named `above`, at the end while there is none of that name. */
void insertUnder(QBoxLayout &properties, QStringView above, QWidget &widget);
/** Sets up `line` as a line about a body, hidden until it has words, and puts it under the process of the body (PropertiesName). */
void putUnderProcess(QBoxLayout &properties, QLabel &line, const QString &name, const QString &accessibleName);

/**
 * Puts a NameField at the top of the properties panel (SCR-MODEL-01.E6, SCR-SKETCH-02.E7) and shows it while one sketch, part or
 * step is selected, or a sketch is open; a name typed there renames it as one step of undo. While the step
 * made a body, the chip with its process is below the name (SCR-WOOD-09.E1). It deletes both when it is deleted.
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
    void showProcess();

    Project &m_project;
    const Selection &m_selection;
    const ToolRegister &m_tools;
    const ModelTree &m_tree;
    const SketchMode &m_sketch;
    QPointer<NameField> m_field;
    QPointer<QWidget> m_process; ///< The row with the chip.
    ProcessChip *m_chip;
    std::function<bool()> m_isOther;
    QString m_id; ///< Of what the field names; none while it is hidden.
};
