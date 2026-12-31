/**
 * @file
 * What holds the blank in a setup, and whether that holds enough of it (DLG-CAM-01 E6, E7, R-CAM-022).
 */
#pragma once

#include "cam_job.h"
#include "widget_forwards.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QWidget>

#include <optional>

class LengthField;
class Project;

/**
 * Clamps on the spoilboard, a vise with soft jaws or tape. Clamps are a list with the place and the size of the chosen one below it, and a
 * vise has the size of its jaws and the face that sits in them, which whoever has this field takes from the view. It speaks the argument
 * `workholding` of a job, and shows what the core says of it with a box to confirm a warning.
 */
class WorkholdingField : public QWidget {
    Q_OBJECT
public:
    explicit WorkholdingField(Project &project, QWidget *parent = nullptr);

    /** What was chosen, as a command takes it. */
    QJsonObject holding() const;
    /** Shows another one; empty when nobody chose any. Does not emit changed(). */
    void setHolding(const QJsonObject &holding);
    /** The blank as it lies in the setup, in mm: a new clamp is put on its edge. */
    void setBlank(double alongX, double alongY, double thickness);

    /** Whether the next face that is clicked in the view is the one in the jaws. */
    bool isPicking() const;
    /** Takes a face by its name. */
    void setFace(const QJsonObject &face);
    /** Says why what was clicked cannot sit in the jaws. */
    void refuse(const QString &why);

    /** The row with what the core says of the grip, which stands apart in the panel. */
    QWidget &check() const { return *m_check; }
    void showGrip(const std::optional<CamGrip> &grip);

signals:
    /** Somebody chose something else, or confirmed the grip. */
    void changed();
    /** isPicking() is different. */
    void pickingChanged();

private:
    enum Kind { Clamps, Vise, Tape };
    void addClamps(QVBoxLayout &column);
    void addVise(QVBoxLayout &column);
    void showParts();
    void showClamps(qsizetype chosen);
    void showClamp();
    void readClamp();
    void addClamp();
    void change();

    QButtonGroup *m_kinds;
    QWidget *m_clampPart, *m_visePart, *m_clampFields, *m_check;
    QListWidget *m_list;
    QToolButton *m_remove, *m_pick;
    LengthField *m_x, *m_y, *m_width, *m_depth, *m_height, *m_jawWidth, *m_jawHeight;
    QLabel *m_face, *m_text;
    QCheckBox *m_isChecked;

    QJsonObject m_faceName, m_rest; ///< The face in the jaws, and what this field does not show.
    QJsonArray m_clamps;
    QString m_confirmed, m_key; ///< The grip that was checked, and the one that is shown.
    double m_alongX = 0, m_alongY = 0, m_thickness = 0;
    bool m_isShowing = false; ///< The field shows something itself; nobody typed.
};
