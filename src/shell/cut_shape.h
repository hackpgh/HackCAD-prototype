/**
 * @file
 * The rows of the panel of a cut that say what it cuts of the model and where its bit goes (SCR-CAM-02 E2, E7, E8, R-CAM-009 to R-CAM-011).
 */
#pragma once

#include "cam_job.h"
#include "widget_forwards.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QString>

#include <optional>
#include <vector>

class LengthField;
class Project;
namespace render {
struct Item;
}

/** The named faces of what is selected, as an operation of this type on this body takes them; empty with the reason in `why` when it cannot. */
QJsonArray geometryOf(const Project &project, const std::vector<render::Item> &selected, const QString &body, const QString &type, QString &why);

/**
 * What an operation cuts, on which side of it the bit runs, how far its rows are apart, in how many layers, how far a drill goes below the
 * blank and the tabs that hold the part, all as the model gives them until somebody types something else; and what the toolpath says. It
 * belongs to a CutPanel, whose form it adds rows to.
 */
class CutShape : public QObject {
    Q_OBJECT
public:
    CutShape(Project &project, QObject &panel);

    /** Adds the rows of the shape: before what the cut asks of its bit. */
    void addShape(QFormLayout &form);
    /** Adds the rows of the way that the bit takes: after the depth. */
    void addWay(QFormLayout &form);
    /** Adds what the toolpath says. */
    void addPath(QFormLayout &form);

    /** Shows an operation that is there, or the empty rows of a new one. */
    void start(const CamOperation *operation);
    void setGeometry(const QJsonArray &geometry);
    /** Says why what was selected cannot be cut. */
    void refuse(const QString &why);
    /** What the operation cuts; empty for a type that has no toolpath yet. */
    QJsonArray geometry() const;
    /** Only what was chosen since the panel opened: the shape that a cut has already stays as it is, also when it is gone. */
    QJsonArray newGeometry() const;
    /** Whether the member still has to choose what is cut; facing takes the whole top without it. */
    bool isShapeMissing() const;
    /** What somebody typed of side, stepover, layers, the way below the blank and tabs, and the difference of a drill that was accepted. */
    QJsonObject settings() const;
    /** Forgets the side that was typed, so that it comes from the model. */
    void resetSide() { m_side.reset(); }
    /** Whether somebody chose another side than the one that the model gives. */
    bool isSideTyped(const QJsonObject &measured) const { return m_side && *m_side != measured[QLatin1StringView("side")].toString(); }

    void showType(const QString &type);
    /** Shows what the core measured of the shape. */
    void showMeasured(const QJsonObject &measured);
    /** Shows how far the drill is from the width of its hole, `difference` of the view `bit_choice`, with a box to take it all the same. */
    void showDifference(const QJsonObject &difference);
    /** Whether the drill is one of the wrong size that nobody accepted. */
    bool isRefused() const;
    /** Another bit has to be accepted anew. */
    void forgetDifference() { m_accepted.reset(); }
    /** Shows what is known of the toolpath of the operation; of none for a new one. */
    void showPath(const CamOperation *operation);

signals:
    /** Somebody changed something. */
    void edited();
    /** What is selected in the view is to be cut. */
    void selectionWanted();
    /** A bit is wanted that gets into the narrowest place and the tightest corner, by how wide it may be; 0 for no such place. */
    void smallerWanted(double narrowest, double corner);

private:
    void typeTabs();
    void showTabs(const QJsonObject &tabs);
    void showShape();

    Project &m_project;
    QFormLayout *m_form = nullptr;
    QString m_type;
    QJsonArray m_geometry;
    bool m_isNew = false; ///< Whether the shape was chosen since the panel opened.
    std::optional<QString> m_side;
    std::optional<double> m_stepover, m_belowTyped, m_accepted;
    std::optional<int> m_layersTyped;
    double m_difference = 0; ///< In mm, of the drill that is chosen; 0 for one that suits.
    QJsonObject m_tabs; ///< As somebody typed them; empty until then.
    double m_narrowest = 0, m_corner = 0;

    QLabel *m_shape, *m_path, *m_reach, *m_wrongDrill;
    QWidget *m_tabRow = nullptr;
    QPushButton *m_use, *m_smaller;
    QComboBox *m_sides;
    QSpinBox *m_rows, *m_layers, *m_count;
    QCheckBox *m_hasTabs, *m_isAccepted;
    LengthField *m_below, *m_width, *m_height;
};
