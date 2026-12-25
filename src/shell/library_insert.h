/**
 * @file
 * Library parts in the model (R-LIB-004, SCR-LIB-02): Insert on the details of a part, and the mode of each inserted part in the tree.
 */
#pragma once

#include "library_details.h"

#include <QJsonObject>
#include <QObject>
#include <QString>

class LibraryRail;
class ModelTree;
class Project;

/**
 * Inserts the part that the rail's details show, as people chose, on a part of its own (R-LIB-004 C1, C5); Move… or the step's place
 * puts it where it belongs. Tells the tree the mode of each inserted part and whether it is joined, and changes the mode when the tree
 * asks (C3). Offers a newer version of a part that the library has, and updates to it only when that is chosen (R-LIB-007 C6). What the core refuses is shown beside the button that asked for it.
 */
class LibraryInsert : public QObject {
    Q_OBJECT
public:
    /** Everything given must live longer. */
    LibraryInsert(Project &project, LibraryRail &rail, ModelTree &tree, QObject *parent = nullptr);

    /** Inserts a part of the rail's library; false, with the project's problem, when the core refuses. */
    bool insert(const LibraryInsertion &insertion);
    /** What the command insert_part is given for it: the file, the size, the mode and the changed settings; empty when the library has no such part. */
    static QJsonObject arguments(const LibraryParts &parts, const LibraryInsertion &insertion);
    /** Gives an inserted part another mode; false when the core refuses. */
    bool changeMode(const QString &step, const QString &mode);
    /** Gives an inserted part the version that the library has now, when it is newer (R-LIB-007 C6); false when the core refuses. */
    bool update(const QString &step);

private:
    void showInTree();
    QString newer(const QJsonObject &inserted) const;
    void tell(QWidget &where);

    Project &m_project;
    LibraryRail &m_rail;
    ModelTree &m_tree;
};
