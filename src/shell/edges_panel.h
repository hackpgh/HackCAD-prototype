/**
 * @file
 * The fields of Fillet and Chamfer in the properties panel: the groups of edges and how they are rounded or bevelled (SCR-MODEL-06).
 */
#pragma once

#include "project.h"

#include <QChar>
#include <QColor>
#include <QImage>
#include <QJsonObject>
#include <QLatin1StringView>
#include <QList>
#include <QSize>
#include <QString>
#include <QWidget>

#include <cstdint>
#include <utility>
#include <vector>

class QAbstractButton;
class QButtonGroup;
class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QFormLayout;
class QLabel;
class QPushButton;
class QToolButton;
class QVBoxLayout;
class ValueField;

/** The badge of a group, its letter in white on a rounded box of its colour (E9, A1), `size` at 100 %, for a view with this `ratio`. */
QImage groupBadge(QChar letter, QSize size, double ratio);

/** An edge that was picked: its name as add_fillet takes it, and its number in the body as the view counts it. */
struct PickedEdge {
    QJsonObject name;
    std::uint32_t number = 0;
};

/**
 * The panel of SCR-MODEL-06: Fillet or Chamfer, which keeps the edges and groups when it changes (I3); a row for each group with its
 * letter in its colour, how many edges it has and its size (E1), or the group whose size it takes (E3); Add group (E2); Inside corners
 * (E5); Tangent chain, on (E4); Corners for a fillet (E6); Type and Flip side for a chamfer (E7, E8); a red line for what keeps the
 * step from being added, an amber one for what is worth a look; OK and Cancel. It changes nothing in the project; whoever has it sends
 * add_fillet or add_chamfer with arguments().
 */
class EdgesPanel : public QWidget {
    Q_OBJECT
public:
    EdgesPanel(Project &project, QWidget *parent);
    ~EdgesPanel() override;

    /** Starts again with one empty group A, which is the active one, and the sizes a new step has. */
    void reset();
    /**
     * Shows the settings of a fillet or chamfer that is opened again, with the formulas that were typed (R-HIST-013). Its edges are
     * gone from the body it made, so they keep their names and get numbers past those of any body: they have no badges.
     */
    void load(bool chamfer, const QJsonObject &settings, const QJsonObject &formulas);

    /** Whether it makes a chamfer rather than a fillet. */
    bool isChamfer() const;
    /** Makes a chamfer or a fillet; the groups, their edges and their sizes stay (I3). */
    void setChamfer(bool chamfer);

    /** How many groups there are. */
    int groupCount() const { return int(m_groups.size()); }
    /** The letter of a group. */
    QChar letter(int group) const { return m_groups[std::size_t(group)].letter; }
    /** The edges of a group, in the order in which they were picked. */
    const QList<PickedEdge> &edges(int group) const { return m_groups[std::size_t(group)].edges; }
    /** The group that picked edges go to. */
    int activeGroup() const { return m_active; }
    /** Makes a group the one that picked edges go to (E1). */
    void setActiveGroup(int group);
    /** The group an edge is in; -1 when it is in none. */
    int groupOf(std::uint32_t number) const;
    /** Every picked edge, of all groups. */
    int edgeCount() const;

    /** Adds edges to the active group, leaving out those that are in a group already. */
    void addEdges(const QList<PickedEdge> &edges);
    /** Takes an edge out of its group (I2); a group that has no edge left goes, unless it is the only one, and the others keep their letters (S4). */
    void removeEdge(std::uint32_t number);
    /** Moves an edge into another group (E9). */
    void moveEdge(std::uint32_t number, int group);
    /** Starts a group with the next letter and makes it the active one (E2); its number. */
    int addGroup();
    /** Makes a group take its sizes from another one, "= A" (E3); an empty letter gives it its own again. */
    void setSameAs(int group, const QString &letter);
    /** The letter a group takes its sizes from; empty when it has its own. */
    QString sameAs(int group) const;
    /** The field of the size of a group: the radius, or the first distance of a chamfer. */
    ValueField &sizeField(int group) const { return *m_groups[std::size_t(group)].size; }
    /** Whether the faces of the active group's chamfer are swapped (E8). */
    bool isFlipped(int group) const { return m_groups[std::size_t(group)].flip; }

    /** Whether a picked edge brings all that go on from it smoothly (E4). */
    bool chain() const;

    /** The colour of a group by its letter: they differ by letter too (A1). */
    static QColor colourOf(QChar letter);

    /** Puts what was typed in the fields to use; false, with the focus on it, when a field has no value. */
    bool read();
    /** The arguments of add_fillet or add_chamfer but the part; nothing in `groups` while no edge is picked. */
    QJsonObject arguments() const;
    /** Shows why the step cannot be added (S2, S3); an empty text takes it away. */
    void refuse(const QString &reason);
    /** The reason it shows; empty when none. */
    QString problem() const;
    /** Shows in amber what is worth a look though the step can be added; empty takes it away. */
    void warn(const QString &words);
    /** The words in amber; empty when none. */
    QString warning() const;
    /** Turns OK on or off: off while the ghost is red. */
    void setAcceptable(bool acceptable);
    /** Whether OK is on. */
    bool isAcceptable() const;
    /** Puts the focus on the size of the active group. */
    void enter();
    /** Gives the parts their names of SCR-MODEL-06 while the tool is on, and takes them away when it ends. */
    void nameParts(bool named);

signals:
    /** Inside corners was clicked (E5). */
    void insideWanted();
    /** Fillet or Chamfer was chosen. */
    void kindChanged();
    /** OK, or Enter in a field. */
    void accepted();
    /** The Cancel button. */
    void cancelled();
    /** Edges, groups, a size or a setting changed. */
    void edited();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    struct Group {
        QChar letter;
        QList<PickedEdge> edges;
        bool flip = false;
        QWidget *box = nullptr;
        QToolButton *head = nullptr;
        QLabel *count = nullptr, *same = nullptr;
        ValueField *size = nullptr, *size2 = nullptr;
        QDoubleSpinBox *angle = nullptr;
        QComboBox *sameAs = nullptr;
    };

    Group &makeGroup(QChar letter);
    void dropGroup(int group);
    void showGroups();
    void showKind();
    void changed();

    Project &m_project;
    std::vector<Group> m_groups;
    int m_active = 0;
    QButtonGroup *m_kinds, *m_heads;
    QVBoxLayout *m_groupList = nullptr;
    QComboBox *m_corners, *m_type;
    QCheckBox *m_chain;
    QPushButton *m_flip, *m_inside, *m_add, *m_ok = nullptr;
    QLabel *m_problem, *m_warning;
    QWidget *m_fields, *m_cornersRow = nullptr, *m_typeRow = nullptr;
    QList<std::pair<QWidget *, QLatin1StringView>> m_parts;
    bool m_filling = false; ///< While the panel fills its own fields: they say nothing.
};
