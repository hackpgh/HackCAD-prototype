/**
 * @file
 * The fields of Extrude and Push-pull in the properties panel.
 */
#pragma once

#include "project.h"

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QWidget>

#include <optional>

class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QPushButton;
class QToolButton;
class ValueField;

/**
 * The panel of SCR-MODEL-05: what is picked (E1), the distance and "To face" (E2), the direction (E3), where it starts (E4), the taper
 * (E5), the operation (E6), and OK and Cancel at its bottom (E10). One panel serves both tools: on sketch regions it shows them all, on
 * faces of a body only the distance. It changes nothing in the project; whoever has it sends the command with arguments().
 */
class ExtrudePanel : public QWidget {
    Q_OBJECT
public:
    /** What is picked: regions of a sketch, or faces of a body. */
    enum class Kind { Regions, Faces };

    /** A panel for a project, which must live longer. */
    ExtrudePanel(Project &project, QWidget *parent);

    /** Starts again with the values that a new step has: 10 mm, one side, on the sketch, no taper, a new body. */
    void reset();
    /** Says what is picked, "2 regions" or "1 face"; with none it shows no fields (S1). */
    void showPicked(Kind kind, int count);
    /** The face where it ends, as the core names it; empty for none. */
    void setToFace(const QJsonObject &face);
    /** Whether "To face" is on and waits for a click on a face. */
    bool wantsFace() const;

    /** Puts what was typed in the fields to use; false, with the focus on it, when a field has no value. */
    bool read();
    /** The arguments of add_extrude (Kind::Regions) or add_push_pull (Kind::Faces), without what is picked. */
    QJsonObject arguments() const;
    /** The distance in the units of the project, as "12 mm"; while one is typed, that one (R-FEAT-009 C3). */
    QString shownDistance() const;
    /** The same in millimetres, below 0 the other way; nothing while it is no length, as "To face". */
    std::optional<double> distanceInMm() const;
    /** Puts a dragged distance in millimetres into the field, in the units of the project (R-FEAT-009 C3). */
    void setDistance(double millimetres);
    /** Whether an extrude of regions goes one side, as the arrow of the view drags it. */
    bool goesOneSide() const;
    /** The operation, as `new_body`, `join`, `cut` or `intersect`. */
    QString operation() const;
    /** Whether somebody chose the operation in the list, which dragging then leaves as it is (R-FEAT-009 C5). */
    bool operationChosen() const { return m_operationChosen; }
    /** Chooses an operation, as dragging does. */
    void setOperation(const QString &operation);
    /** Shows under the distance why the step cannot be added (S3, S6); an empty text takes it away. */
    void refuse(const QString &reason);
    /** Puts the focus in the distance, all of it chosen, so that typing replaces it (I2). */
    void enter();

    ValueField &distance() const { return *m_distance; }

signals:
    /** The cross of the profile was clicked. */
    void clearWanted();
    /** OK, or Enter in a field (I4). */
    void accepted();
    /** Cancel. */
    void cancelled();
    /** Somebody typed or chose something. */
    void edited();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void showRows();
    std::optional<QString> turnedRound(const QString &formula) const;

    Project &m_project;
    Kind m_kind = Kind::Regions;
    int m_count = 0;
    QJsonObject m_toFace;
    QLabel *m_picked, *m_problem;
    QToolButton *m_clear, *m_toFaceButton;
    ValueField *m_distance, *m_distance2, *m_offset;
    QComboBox *m_direction, *m_start, *m_operation;
    QDoubleSpinBox *m_taper;
    bool m_operationChosen = false;
    QWidget *m_fields;
    QList<QWidget *> m_regionRows; ///< What only an extrude of regions has.
    QWidget *m_secondRow, *m_offsetRow;
};
