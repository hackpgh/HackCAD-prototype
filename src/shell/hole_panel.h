/**
 * @file
 * The fields of the Hole tool in the properties panel (SCR-MODEL-08).
 */
#pragma once

#include "library_parts.h"
#include "project.h"
#include "panel_status.h"
#include "tool_panel.h"

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QLatin1StringView>
#include <QList>
#include <QPointF>
#include <QString>
#include <QWidget>

#include <utility>

class QAbstractButton;
class QButtonGroup;
class QComboBox;
class QDoubleSpinBox;
class QFormLayout;
class QLabel;
class QPushButton;
class SentenceButton;
class ValueField;
class WrappedLabel;

/**
 * The panel of SCR-MODEL-08 with the wall charts of SCR-MACH-03: the type with a picture of its section (E1), the standard of the
 * screw, its size, searched by typing (E2, A1), how close the hole is to it, its sizes, which may be typed over (E3) and are then
 * marked as the member's own, the depth or Through (E4), what the drill does, the positions on the face (E5), the thread of a tapped
 * hole (E6), the length and direction of a slot (E7), the screw holes of a router base of the library (E8), a red line for what keeps the step from being added, an amber one for what is
 * worth a look (S3, S4), and OK and Cancel. It changes nothing in the project; whoever has it sends add_hole with arguments().
 */
class HolePanel : public ToolPanel, public PanelStatus {
    Q_OBJECT
public:
    HolePanel(Project &project, QWidget *parent);

    /** Takes the screws and inserts of the library, as the view `hole_sizes` gives them, and lists those of the type. */
    void setSizes(const QJsonArray &sizes);
    /** Whether it has the sizes of the library. */
    bool hasSizes() const { return !m_sizes.isEmpty(); }
    /** Starts again with what a new step has: a simple hole, through, no position, for an M3 screw or in inches for a #10-24. */
    void reset();

    /** Shows the settings of a step that is opened again (R-HIST-013), with the formulas of its sizes; the face is the mode's. */
    void load(const Project &project, const QJsonObject &settings, const QJsonObject &formulas);
    /** The type, as add_hole names it: "simple", "counterbore", … */
    QString kind() const;
    /** Chooses a type; the positions stay, and the screw where it exists for that type (I2). */
    void setKind(const QString &kind);
    /** The ID of the chosen size, as "M3", "insert-M3" or "custom". */
    QString size() const;
    /** Chooses a size by its ID, in whichever standard it is, with the sizes of that standard. */
    void setSize(const QString &id);

    /** What is drilled in the end, as "Tap drill 4.2 mm, 12.4 mm deep" (SCR-MACH-03 E5); empty for a hole without a screw. */
    QString result() const { return seriesOf(size()).isEmpty() ? QString() : resultWords(); }

    /** Shows what the ghost says is worth a look, with a through hole on offer when the drill comes out (SCR-MACH-03 S1). */
    void showCheck(const QString &check);

    /** Offers the screw holes of these router bases (R-LIB-016 C2); the row is there while there are some. */
    void offerPatterns(const QList<LibraryParts::Part> &bases);
    /** The list of the router bases (E8), None first; the data of the others is the ID of the part. */
    QComboBox &patterns() const { return *m_pattern; }
    /** Whether the screw holes of a router base go about each place that is clicked. */
    bool hasPattern() const { return !holes().isEmpty(); }

    /** The places clicked, in mm on the face; one that was saved on a round edge is 0, 0. */
    QList<QPointF> positions() const;
    /** The holes, as add_hole takes them: each place, or the holes of the pattern about it. */
    QJsonArray places() const;
    /** Adds a position; its X and Y stand in the fields. With the name of a round edge it is its middle and follows it; once an edge. */
    void addPosition(const QPointF &at, const QJsonObject &edge = {});
    /** Takes all positions away. */
    void clearPositions();

    /** Puts what was typed in the fields to use; false, with the focus on it, when a field has no value. */
    bool read();
    /** The arguments of add_hole without the part, the face and the positions. */
    QJsonObject arguments() const;
    /** Puts the focus on the field of the size. */
    void enter();
    /** Gives the rows their names of SCR-MODEL-08 while the tool is on, and takes them away when it ends. */
    void nameParts(bool named);

    /** A field of the sizes (E3) by its argument: "diameter", "head" or "headDepth". */
    ValueField &sizeField(const QString &name) const;
    /** The field of the depth (E4). */
    ValueField &depthField() const { return *m_depth; }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    static constexpr QLatin1StringView CUSTOM{"custom"}; ///< The size of a hole without a screw.

    void listSizes();
    void takeStandard();
    void findTyped();
    void showSize(bool keepsDrill = false);
    void showResult();
    QString resultWords() const;
    bool isOwn(const ValueField &field) const;
    QString closeness() const;
    QString seriesOf(const QString &size) const;
    void showKind();
    void showPositions();
    void moveLast();
    void takePattern();
    QList<QPointF> holes() const;
    QJsonObject sizeOf(const QString &id) const;

    /** A place of holes. */
    struct Place {
        QPointF at;
        QJsonObject follows; ///< The round edge that it follows, as add_hole takes it: `edge`, `radius` and `angle`; empty for none.
        bool saved = false;  ///< A hole of the step that was opened again: no pattern goes about it.
    };

    QJsonArray m_sizes;
    QList<Place> m_places;
    QList<LibraryParts::Part> m_bases;
    Project &m_project;
    QButtonGroup *m_kinds, *m_closeness;
    QComboBox *m_standard, *m_size, *m_depthWay, *m_thread, *m_pattern;
    ValueField *m_diameter, *m_head, *m_headDepth, *m_depth, *m_length;
    QDoubleSpinBox *m_x, *m_y, *m_direction;
    QLabel *m_count, *m_problem, *m_warning;
    WrappedLabel *m_result, *m_own;
    SentenceButton *m_makeThrough;
    QFormLayout *m_sizesForm = nullptr;
    QPushButton *m_ok = nullptr;
    QWidget *m_fields, *m_standardRow, *m_closenessRow, *m_resultRow, *m_ownRow, *m_depthRow, *m_threadRow, *m_lengthRow, *m_directionRow, *m_xyRow, *m_patternRow;
    QList<std::pair<QWidget *, QLatin1StringView>> m_parts;
    QHash<const ValueField *, QString> m_library; ///< What each field of E3 has by the library; what differs from it is the member's own.
    bool m_filling = false; ///< While the panel fills its own fields: they say nothing.
};
