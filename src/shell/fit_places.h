/**
 * @file
 * What the test fit found (R-WOOD-011): its places as the core gives them, their marks in the 3D view and a row for one of them.
 */
#pragma once

#include "joint_ghost.h"
#include "scene.h"

#include <QFrame>
#include <QJsonObject>
#include <QList>
#include <QString>

#include <memory>
#include <vector>

class QLabel;
class QPushButton;
class Viewport;
struct ViewColours;

namespace render {
struct Image;
struct View;
} // namespace render

/** A place where two parts leave a gap or share wood. */
struct FitPlace {
    bool overlaps = false;
    QString first, second;         ///< The two bodies; `second` is the one that enters the joint, if there is one.
    QString firstName, secondName;
    QString joint;                 ///< The joint that it is in; empty for two parts that no joint brings together.
    QString size, exact;           ///< The size in the units of the project, rounded and as measured.
    render::Vec3 at;               ///< Its middle.
    QJsonObject block;             ///< The box of it, as jointGhost() takes a piece.
    bool canFix = false;
    QString reason;                ///< Why it cannot be repaired here.
    std::vector<render::Vec3> surface; ///< The corners of the triangles around what is shared, when more than its box is known.
    QString label = {};            ///< What its label says instead, for a mark that is no gap or overlap of two parts.

    /** "Gap 1/16 in", as the label in the view has it. */
    QString what() const;
    /** "Gap 1/16 in · Shelf 2 in Left side", as the list has it (SCR-WOOD-04 E2). */
    QString words() const;
    /** The box around it in the model. */
    render::Bounds bounds() const;
    /** Whether it is the same fault of the same two parts, whatever its size. */
    bool isLike(const FitPlace &other) const;
    bool operator==(const FitPlace &) const;
};

/** Reads the places of the view `test_fit`, the largest first. */
QList<FitPlace> fitPlaces(const QJsonObject &answer);

/** Moves the view so that a box fills a good part of it, with enough around it to recognise the place. */
void zoomTo(Viewport &viewport, const render::Bounds &box);

/**
 * The marks of places in the view: a gap has an amber outline, an overlap a red one with hatching, so that they differ without colour
 * too, and each has a label with a triangle, what it is and its size (R-WOOD-011 C6, SCR-WOOD-04 S2).
 */
class FitMarks {
public:
    /** Only so many of the largest places get a label; all of them are outlined. */
    static constexpr int LABELS = 12;

    void show(const QList<FitPlace> &places);
    const QList<FitPlace> &places() const { return m_places; }
    void draw(render::View &view, const ViewColours &colours, const Viewport &viewport);

private:
    QList<FitPlace> m_places;
    JointGhost m_gaps, m_overlaps, m_surfaces;
    std::shared_ptr<const render::Body> m_hatching;
    double m_ratio = 0;
    std::vector<std::shared_ptr<render::Image>> m_labels; ///< At m_ratio.
};

/** One place with "Fix fit" and "Show" (SCR-WOOD-04 E2, SCR-WOOD-03 I5); its edge is amber, or red and hatched. */
class FitCard : public QFrame {
    Q_OBJECT
public:
    explicit FitCard(const FitPlace &place, QWidget *parent = nullptr);

    const FitPlace &place() const { return m_place; }
    QPushButton &fix() const { return *m_fix; }
    QPushButton &show() const { return *m_show; }

signals:
    void fixWanted(const FitPlace &place);
    void showWanted(const FitPlace &place);

protected:
    void paintEvent(QPaintEvent *event) override;
    /** A click beside the buttons shows the place too (I2). */
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    FitPlace m_place;
    QPushButton *m_fix, *m_show;
};
