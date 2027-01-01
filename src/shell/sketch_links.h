/**
 * @file
 * What the app says and does about linked sketches (R-SKT-043, R-SKT-044, SCR-SKETCH-07): their chip, their menu, and the banner over
 * the view while a sketch is open that others are linked to.
 */
#pragma once

#include <QFrame>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QStringList>

class Project;
class QColor;
class QLabel;
class QMenu;
class QPainter;
class QRectF;
class QToolButton;
class Selection;

/** The link of an instance, as the views `history` and `sketches` give it; false when a sketch is no instance. */
struct SourceLink {
    QString sketch, name, partName; ///< Its source, what that is called now and the part it is in.
    QString root;                   ///< The sketch at the end of the links, which is the one to change; empty when it is not there.
    QString problem;                ///< Why the instance keeps its last shape; empty when it follows.
    QJsonObject placement;          ///< Where it is on its face: anchor, position, rotation and mirrored.
    explicit operator bool() const { return !sketch.isEmpty(); }
    bool operator==(const SourceLink &) const = default;
};

/** Reads the field `link` of a view. */
SourceLink readLink(const QJsonObject &link);

/** The link of this sketch of a project. */
SourceLink linkOf(const Project &project, const QString &sketch);

/** What the chip of an instance says: "Linked · Hole pattern in Plate". */
QString linkWords(const SourceLink &link);

/** The same for screen readers, with the reason when the instance does not follow (A1). */
QString linkSpoken(const SourceLink &link);

/** Who is linked to a sketch, also through other instances. */
struct LinkedBy {
    QStringList sketches; ///< The IDs of the instances.
    QStringList parts;    ///< The names of the parts that hold one.
};

/** The instances of this sketch of a project; both lists are empty when it has none. The part with the ID `except` is not named. */
LinkedBy linkedBy(const Project &project, const QString &sketch, const QString &except = {});

/** Draws two links of a chain into this place. */
void drawChain(QPainter &painter, const QRectF &place, const QColor &colour);

/**
 * Asks whether a sketch is deleted that others are linked to, SCR-SKETCH-06.S4; true for "Unlink all and delete".
 * @param others the names of the steps that use the sketch in another way and will not be built without it
 */
bool askUnlinkAll(QWidget *parent, const QString &name, const LinkedBy &linked, const QStringList &others);

/**
 * Asks the same when sketches are deleted together with something else, as those of a part or of a joint; true at once when nobody is
 * linked to them.
 * @param what the name of what is deleted
 * @param sketches the IDs of the sketches that go with it
 * @param part the ID of the part that goes as well, whose own instances do not count
 */
bool mayGoWith(QWidget *parent, const Project &project, const QString &what, const QStringList &sketches, const QString &part = {});

/** The same for a part with all its sketches. */
bool mayDeletePart(QWidget *parent, const Project &project, const QString &part);

/** Says over the view how many parts change with the open sketch, SCR-SKETCH-07.E3. */
class SourceBanner : public QFrame {
    Q_OBJECT
public:
    explicit SourceBanner(QWidget *parent = nullptr);
    /** Shows it for these parts, whose names appear when the pointer rests on it; hides it for none. */
    void showParts(const QStringList &parts);

private:
    QLabel *m_text;
};

/** The chip and the menu entries of the instances in one list of steps: go to the source, place again, unlink. */
class SketchLinks : public QObject {
    Q_OBJECT
public:
    /** What it is given must live longer. */
    SketchLinks(Project &project, Selection &selection, QObject *parent);

    /** Adds the entries for a sketch to its menu; nothing for one that is no instance. */
    void addTo(QMenu &menu, const QString &sketch);
    /** Selects the source of an instance, which brings it into view in the lists (I1). */
    void goToSource(const QString &sketch);
    /** Makes an instance a sketch of its own, as one step of undo (R-SKT-043 C6). */
    void unlink(const QString &sketch);
    /** A chip for an instance, whose click goes to its source; the caller owns it. */
    QToolButton *chip(const QString &sketch, const SourceLink &link);

signals:
    /** "Place again…" was chosen for an instance. */
    void placeWanted(const QString &sketch);

private:
    Project &m_project;
    Selection &m_selection;
};
