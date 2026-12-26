/**
 * @file
 * What came from files, and references, as the window shows them: colours, and which of them are hidden (R-XCH-006 C2, R-XCH-008 C4 to C6).
 */
#pragma once

#include "view_layer.h"

#include <QHash>
#include <QObject>
#include <QSet>
#include <QString>

#include <array>

class Project;
class Viewport;

/** A body that came from a file, or a library part inserted as a reference (UXR-LIB-002 C2); its ID is also that of its step. */
struct ImportedBody {
    QString id, part;
    QString file;   ///< Its name, without a folder; the name of the step for a library part.
    QString colour; ///< As the file gives it, such as "#1f6fd6"; empty for none.
    bool isReference = false;
    bool isMesh = false; ///< It has triangles and no exact faces.
    bool isHidden = false;
    bool isLibraryPart = false; ///< A step `library_part`, which `edit_part` moves rather than `move_reference`.
    /** Where it is: nine numbers of a rotation, row by row, then the shift in millimetres. */
    std::array<double, 12> at{};
};

/**
 * Keeps the bodies that came from files, and has the view draw a reference grey and see-through, another body in the colour of its
 * file. While somebody draws in a sketch, the corners of a mesh that is shown attract the pointer (Viewport::setSnapBodies()).
 *
 * Hiding a reference is a matter of the view: it is no step, nothing is saved of it, and another project shows all of its own.
 */
class ImportedBodies : public QObject, public ViewLayer {
    Q_OBJECT
public:
    /** Adds itself to the view; both must live longer. */
    ImportedBodies(Project &project, Viewport &viewport, QObject *parent = nullptr);

    /** All of them, by ID. */
    const QHash<QString, ImportedBody> &all() const { return m_bodies; }
    /** One of them; null when no such body came from a file. The next change of the project takes it away. */
    const ImportedBody *find(const QString &id) const;
    /** Hides a reference, or shows it again. */
    void setHidden(const QString &id, bool hidden);
    /** Draws these bodies as references too: those a member gave the process `ref`, which can be changed as any other (SCR-WOOD-09 S1). */
    void setChosenReferences(const QSet<QString> &ids);

    void draw(render::View &view, const ViewColours &colours) override;

signals:
    /** all() is different. */
    void changed();

private:
    void read();
    void tellView();

    Project &m_project;
    Viewport &m_viewport;
    QHash<QString, ImportedBody> m_bodies;
    QSet<QString> m_chosen; ///< References by their process, from a file or not.
    QSet<QString> m_hidden; ///< Also of references that undo took away, and redo may bring back.
};
