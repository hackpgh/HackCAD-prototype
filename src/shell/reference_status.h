/**
 * @file
 * The references of the open sketch in the status block (R-VIEW-005 C4).
 */
#pragma once

#include "sketch_canvas.h"

#include <QList>
#include <QString>
#include <QWidget>

class Project;
class QVBoxLayout;
class SketchMode;
class StatusBlock;
class Viewport;
struct ModeHost;

/**
 * SCR-SHELL-08.E2 and E3: a row for every reference of the open sketch, with its name, the part that it comes from and whether it still
 * follows it, and what can be done with it. A hidden one stays, in grey. It counts them for the pill, as "2 REF".
 */
class ReferenceStatus : public QWidget {
    Q_OBJECT
public:
    /** Adds itself to the block, which owns it then. The sketch mode must live longer. */
    ReferenceStatus(const ModeHost &host, StatusBlock &block, const SketchMode &sketch);

private:
    /** What a row shows. */
    struct Row {
        QString id, sketch, name, source;
        bool isHidden, isLost;
        bool operator==(const Row &) const = default;
    };

    void read();
    void build();
    QWidget *rowFor(const Row &row);
    /** The part that a sketch belongs to; empty when it is gone. */
    QString partOf(const QString &sketch) const;

    Project &m_project;
    Viewport &m_view;
    StatusBlock &m_block;
    const SketchMode &m_sketch;
    QVBoxLayout *m_layout;
    QList<Row> m_rows;
};
