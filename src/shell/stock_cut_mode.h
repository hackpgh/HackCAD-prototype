/**
 * @file
 * Cutting a part from a board or a sheet (SCR-WOOD-02, R-WOOD-003, R-WOOD-004).
 */
#pragma once

#include "model_operation_mode.h"
#include "saw_library.h"
#include "sketch_values.h"
#include "stock_cuts.h"
#include "stock_facts.h"

#include <QPointer>

#include <memory>
#include <optional>

class StockCutPanel;
class StockMode;
class LibraryRail;

/** The rectangle of the part on top of the sheet, whose corner lies at the origin, in mm. */
struct CutOutline {
    render::Vec2 low;            ///< Its corner next to the corner of the sheet.
    double length = 0, width = 0; ///< The two sides of the part.
    bool isTurned = false;       ///< Whether the length runs across the sheet.

    /** How long it is along the sheet, and across. */
    render::Vec2 extent() const { return isTurned ? render::Vec2{width, length} : render::Vec2{length, width}; }
    render::Vec2 high() const { return {low.x + extent().x, low.y + extent().y}; }
};

/**
 * The tool Cut from stock. The sheet or board lies at the origin while it is on; a rectangle is dragged on it, or its sizes are typed
 * beside it, and Enter or OK makes a part as thick as the stock in one step (R-WOOD-003 C6). The grain of a sheet runs along it: a part
 * that has its grain along the other side lies turned on the sheet. With no stock chosen the shelf opens (C7).
 */
class StockCutMode : public ModelOperationMode {
    Q_OBJECT
public:
    explicit StockCutMode(const ModeHost &host);
    ~StockCutMode() override;

    MODEL_OPERATION_PUBLIC_OVERRIDES
    std::optional<bool> hasOwnPick(const QString &what) const override;
    bool press(const QMouseEvent &event, bool twice) override;
    bool move(const QMouseEvent &event) override;
    bool release(const QMouseEvent &event) override;
    bool key(QKeyEvent &event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

    StockCutPanel &panel() const { return *m_panel; }
    /** The fields beside the rectangle (E1). */
    SketchValues &sizes() const { return *m_sizes; }
    /** The rectangle as it is drawn; nothing while a size is missing. */
    std::optional<CutOutline> outline() const;
    /** The arrow along the grain on the rectangle (E2); nothing without a grain. */
    std::optional<GrainArrow> grainArrow() const;
    /** How high the top of the stock is. */
    double sheetTop() const;
    /** Whether the rectangle is red: the stock is too small for it (S2). */
    bool isRefused() const;

private:
    MODEL_OPERATION_STEP_OVERRIDES
    bool load(const QJsonObject &step) override;

    /** The place on the sheet under the pointer, on its edge when that is near. */
    struct Place {
        render::Vec2 at;
        bool isOnStock = false; ///< On the sheet, or just beside it.
    };

    const ProjectStock *stock() const;
    void readStock();
    void takeStock(const QString &id);
    void offerSizes();
    bool givesWidth() const;
    QString grain() const;
    QString nextName() const;
    QString text(double millimetres) const;
    std::optional<double> typed(int field) const;
    std::optional<Place> placeAt(const QPointF &at) const;
    void drawTo(const render::Vec2 &at);
    void drawSides(render::View &view, const ViewColours &colours, const CutOutline &cut, const render::Size &size);
    void changed();
    void follow();
    void keepBeside();

    StockCutPanel *m_panel;
    QPointer<SketchValues> m_sizes; ///< The view owns it.
    SawLibrary *m_saw;
    Saw m_cutWith; ///< That of the space, or the one a step opened again was cut with.
    StockMode &m_board;
    LibraryRail &m_library;
    ProjectStocks m_stocks;
    QString m_stock;  ///< The ID of the stock that is cut.
    QString m_picked; ///< The side that somebody chose for the grain.
    std::optional<render::Vec2> m_from; ///< Where the drag began.
    render::Vec2 m_drawn, m_side{1, 1}; ///< The two sides as they were dragged, and to which side of `m_from` it goes.
    bool m_isDragging = false, m_hasMoved = false;
    QPointF m_pressed;
    CutOutline m_beside; ///< The rectangle that the sizes stand beside; they stay there while somebody types.
    QJsonObject m_kept; ///< The place of a step opened again that lies at another angle, until it is drawn again.
    std::shared_ptr<render::Image> m_lengthLabel, m_widthLabel;
    QString m_labels; ///< What the two labels say.
    GrainMark m_mark;
};
