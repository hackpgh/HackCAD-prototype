// A project with parts of the library that stand in the model, and the tools Wiring and Pin map in its window.
#pragma once

#include "board_bench.h"
#include "circuit_parts.h"
#include "pin_map_mode.h"
#include "pin_map_panel.h"
#include "preset_row.h"
#include "status_block.h"
#include "wiring_mode.h"
#include "wiring_panel.h"

#include <QComboBox>
#include <QTableWidget>

namespace circuit_bench {

using namespace Qt::StringLiterals;

struct CircuitBench : board_bench::Bench {
    WiringMode &wiring() const { return *window.findChild<WiringMode *>(); }
    PinMapMode &pinMap() const { return *window.findChild<PinMapMode *>(); }

    /** Puts a library part into the model, this far along x and y. */
    bool insert(const QString &library, double x = 0, double y = 0) const {
        return circuit_parts::insert(project, library, x, y);
    }
    /** Waits until every reader of the circuit has the answer for the circuit as it is. */
    bool circuitReady() const {
        const bool isBuilt = project.waitForRebuild();
        const bool isRead = QTest::qWaitFor(
            [this] { return !wiring().isReading() && !pinMap().isReading() && !mode().isReading() && !window.viewport().isMoving(); }, 30000);
        settleLayout();
        return isBuilt && isRead;
    }
    bool start(const QString &tool) const {
        window.tools().start(tool);
        return circuitReady();
    }
    QString status() const {
        const auto &pill = window.findChild<StatusBlock *>()->pill();
        return pill.isVisible() ? pill.text() : QString();
    }

    static QString cell(const QTableWidget &table, int row, int column) { return table.item(row, column) ? table.item(row, column)->text() : QString(); }
    /** The first row with this text in a column; -1 without one. */
    static int rowOf(const QTableWidget &table, const QString &text, int column = 0) {
        for (int row = 0; row < table.rowCount(); ++row)
            if (cell(table, row, column) == text)
                return row;
        return -1;
    }
    /** Chooses in a list as a member does. */
    static bool choose(QComboBox &list, int index) {
        if (index < 0 || index >= list.count() || !list.isEnabled())
            return false;
        list.setCurrentIndex(index);
        emit list.activated(index);
        return true;
    }
    static bool chooseText(QComboBox &list, const QString &text) { return choose(list, list.findText(text)); }
    static bool chooseData(QComboBox &list, const QString &data) { return choose(list, list.findData(data)); }
    static bool press(const QWidget &in, const QString &name) {
        auto *button = in.findChild<QAbstractButton *>(name);
        if (!button || !button->isVisible() || !button->isEnabled())
            return false;
        button->click();
        return true;
    }
    static QString words(const QWidget &in, const QString &name) {
        const auto *label = in.findChild<QLabel *>(name);
        return label && label->isVisible() ? label->text() : QString();
    }
};

} // namespace circuit_bench
