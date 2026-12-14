/**
 * @file
 * What is selected in the project.
 */
#pragma once

#include "scene.h"

#include <QObject>

#include <vector>

/** The one selection of a project, which the viewport, the tree, the timeline and all workspaces show and change. */
class Selection : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;

    /** The selected faces, edges, vertices and bodies, in the order in which they were selected. */
    const std::vector<render::Item> &items() const { return m_items; }
    /** Whether an item is selected. */
    bool contains(const render::Item &item) const;

    /** Selects these items and nothing else. */
    void set(std::vector<render::Item> items);
    /** Adds items, or takes them out when all of them are selected already. */
    void toggle(const std::vector<render::Item> &items);
    /** Selects nothing. */
    void clear() { set({}); }

signals:
    /** items() is different. */
    void changed();

private:
    std::vector<render::Item> m_items;
};
