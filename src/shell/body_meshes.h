/**
 * @file
 * The meshes of the bodies of a picture's shapes, read beside the window (R-HIST-016, R-PRM-015 C4).
 */
#pragma once

#include "latest_job.h"
#include "project.h"
#include "renderer.h"

#include <QByteArray>

#include <map>
#include <memory>

/** The meshes there are already, by the key of their shape. */
using KnownMeshes = std::map<QByteArray, std::shared_ptr<const render::Body>>;

/**
 * Gives each body (anything with `shape`, a key, and `mesh`) the mesh of its shape: the one that is known, else the one the core has
 * made. Adds what it fetched to `known`. False when the job was cancelled on the way.
 */
template <class Bodies>
bool fillMeshes(Bodies &bodies, KnownMeshes &known, const JobToken &token) {
    for (auto &body : bodies) {
        if (token.isCancelled())
            return false;
        auto &mesh = known[body.shape];
        if (!mesh)
            if (const auto fetched = Project::shapeMesh(body.shape))
                mesh = std::make_shared<render::Body>(*fetched);
        body.mesh = mesh;
    }
    return true;
}
