/**
 * @file
 * The toolbar of the Assembly workspace (SCR-ASM-01 E1).
 */
#pragma once

#include "search_index.h"

#include <QList>
#include <QString>
#include <QWidget>

class AssemblyWork;
class QAction;
class QMenu;
class ToolStrip;

/** The tools of the assembly that are built: Insert, with the parts and sub-assemblies of the project, Joint, Links, Make gears, Motion, Explode, Interference, Bill of materials, New
 *  sub-assembly, Open, Dissolve and Export assembly. */
class AssemblyBar : public QWidget {
    Q_OBJECT
public:
    /** A toolbar for an assembly, which must live longer. */
    explicit AssemblyBar(AssemblyWork &work, QWidget *parent = nullptr);
    ~AssemblyBar() override;

    /** The tools for the command search. */
    QList<SearchEntry> searchEntries(bool isShown) const;
    /** Does what one of these entries stands for; false when it is none of them. */
    bool use(const QString &entry);

signals:
    /** Export assembly was chosen. */
    void exportWanted();
    /** Joint was chosen. */
    void jointWanted();
    /** Position was chosen. */
    void positionWanted();
    /** Motion was chosen. */
    void motionWanted();
    /** Explode was chosen. */
    void explodeWanted();
    /** Interference was chosen. */
    void interferenceWanted();
    /** Print BOM was chosen. */
    void billWanted();
    /** A link of a kind was chosen, such as `belt`. */
    void linkWanted(const QString &kind);
    /** Belt drive was chosen: a belt round pulleys, with its length. */
    void beltWanted();
    /** Motor was chosen. */
    void motorWanted();
    /** Make gears was chosen. */
    void gearsWanted();

private:
    void showTools();
    void listSources();
    void listLinks();
    QList<QAction *> tools() const { return {m_insert, m_joint, m_position, m_links, m_gears, m_group, m_open, m_dissolve, m_motion, m_explode, m_interference, m_bill, m_export}; }

    AssemblyWork &m_work;
    QMenu *m_sources, *m_kinds;
    QAction *m_insert, *m_joint, *m_position, *m_links, *m_gears, *m_group, *m_open, *m_dissolve, *m_motion, *m_explode, *m_interference, *m_bill, *m_export;
    ToolStrip *m_strip;
};
