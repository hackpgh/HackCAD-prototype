/**
 * @file
 * The tool Metal bar: a part that is a length of metal from the library (SCR-MACH-01 E4, I1).
 */
#pragma once

#include "model_operation_mode.h"
#include "stock_facts.h"

#include <QString>

#include <array>
#include <memory>
#include <optional>

class LibraryRail;
class MetalBarPanel;

namespace render {
struct Image;
}

/**
 * Makes a part of a metal stock. It begins with a size that was double-clicked or dragged into the view, else with the metal that the
 * project uses, else it opens the shelf to pick one. The length is typed in the panel, at once and over the old one; the ghost shows the
 * part with its sizes. Enter or OK adds one add_stock_bar step, which also copies the stock into the project.
 */
class MetalBarMode : public ModelOperationMode {
    Q_OBJECT
public:
    explicit MetalBarMode(const ModeHost &host);
    ~MetalBarMode() override;

    MetalBarPanel &panel() const { return *m_panel; }
    /** Starts the tool with a stock, of the library or the project's own. */
    void startWith(const QString &stock);
    /** What the part is made of now; null for nothing. */
    const StockFacts *stock() const { return m_stock ? &*m_stock : nullptr; }

    MODEL_OPERATION_PUBLIC_OVERRIDES

private:
    MODEL_OPERATION_STEP_OVERRIDES
    bool load(const QJsonObject &step) override;
    bool take(const QString &id);
    void bringIntoView();

    MetalBarPanel *m_panel;
    LibraryRail &m_library;
    std::optional<StockFacts> m_stock;
    QString m_wanted; ///< The stock that the tool starts with.
    QJsonValue m_at;            ///< Where a part that is opened again lies.
    QString m_labels;           ///< What the pictures below say, and for which pixels.
    std::array<std::shared_ptr<render::Image>, 3> m_pictures;
};
