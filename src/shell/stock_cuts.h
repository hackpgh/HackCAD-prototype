/**
 * @file
 * The parts that were cut from a stock, as the window shows them: the words for their grain, the arrow along it, and the line in the
 * properties of a selected one (R-WOOD-003 C5, R-WOOD-004 C1, C2).
 */
#pragma once

#include "camera.h"
#include "vec.h"
#include "view_layer.h"

#include <QList>
#include <QObject>
#include <QPointer>
#include <QRect>
#include <QString>

#include <memory>
#include <optional>
#include <span>

class ModelTree;
class Project;
class QLabel;
class Selection;
class ToolRegister;
class Viewport;
struct ModeHost;

namespace render {
struct Image;
struct Size;
}

/** The way the grain runs on a part, in space. */
struct GrainArrow {
    render::Vec3 at;        ///< The middle of the part, on its face.
    render::Vec3 direction; ///< Along the grain, of length 1.
    render::Vec3 across;    ///< At a right angle to it, in the face.
    double length = 0;      ///< Of the part along the grain, in mm.
};

/** A part that was cut from a stock. */
struct StockCut {
    QString body, part, stock, stockName;
    QString grain; ///< `length`, `width`, or empty for none.
    QString length, width, thickness; ///< Of the finished part, with their unit; empty while it is not built.
    QString exact; ///< The three with decimals.
    QString note;  ///< What joints added to it, as "+1 in tenon, 2 ends" (R-WOOD-007 C3); empty for nothing.
    QString boards; ///< Of a panel glued up from boards, as "4 boards, 5 1/2 in each"; else empty.
    std::optional<GrainArrow> arrow;
};

/** The parts of a project that were cut from a stock. */
QList<StockCut> readStockCuts(const Project &project);

/** "along the 20 in side", or "along the length" when the two sides are as long as each other (R-WOOD-004 C2). */
QString grainWords(bool alongLength, const QString &length, const QString &width);

/** Whether a place in the view, both in the same unit, is in it at all. */
inline bool isInside(const render::Vec2 &at, const render::Size &view) { return at.x >= 0 && at.y >= 0 && at.x <= view.width && at.y <= view.height; }

/**
 * Puts a picture of a text on the view, its middle at the first of the places (in pixels of the screen) where it covers no other text.
 * With the size of the view, in the same pixels, the text is moved so that none of it is cut off by the edge, and it keeps off what is
 * `taken`, as lyingOver() gives it: where no place is free of that, it goes beside the first one.
 */
void addLabel(render::View &view, const std::shared_ptr<render::Image> &image, std::span<const render::Vec2> places, const render::Size &within = {},
              const QList<QRect> &taken = {});

/**
 * Puts a picture of a text on the view beside a place, on the side away from `middle`: `first` heights of the picture off it, and farther
 * out where it would cover another text. Places are in pixels of the screen; `within` as for addLabel().
 */
void addLabelBeside(render::View &view, const std::shared_ptr<render::Image> &image, const render::Vec2 &at, const render::Vec2 &middle, double first = 0,
                    const render::Size &within = {});

/** Draws the arrow with the word "grain" beside it, always over the model. It keeps the picture of the word. */
class GrainMark {
public:
    void draw(render::View &view, const ViewColours &colours, const render::Size &size, double ratio, const GrainArrow &arrow);

private:
    std::shared_ptr<render::Image> m_word;
    QString m_text;
    double m_ratio = 0;
};

/**
 * What the window says of a selected part that was cut from a stock while no tool is on: its stock, its finished size and its grain
 * under its process in the properties, and the arrow along the grain on the part itself.
 */
class StockCutFacts : public QObject, public ViewLayer {
    Q_OBJECT
public:
    explicit StockCutFacts(const ModeHost &host);
    ~StockCutFacts() override;

    /** The part it shows; null for none. */
    const StockCut *shown() const;
    /** The part that starts with this step; null for none. */
    const StockCut *find(const QString &body) const;

    void draw(render::View &view, const ViewColours &colours) override;

private:
    void read();
    void show();

    Project &m_project;
    Selection &m_selection;
    ToolRegister &m_tools;
    Viewport &m_viewport;
    ModelTree &m_tree;
    QPointer<QLabel> m_line; ///< The layout of the properties owns it.
    QList<StockCut> m_cuts;
    qsizetype m_shown = -1;
    GrainMark m_mark;
};
