// Projects with a model, and what is in it, for tests of the app.
#pragma once

#include "left_behind.h"
#include "scene.h"

#include <QString>

#include <cmath>
#include <string>

// Adds a part with a block to a project.
inline bool addBlock(Project &project, int part, const QByteArray &size = R"("width":40,"depth":40,"distance":10)") {
    return runCommand(project, "create_part", R"({"name":"Block"})") &&
           runCommand(project, "add_extrude", R"({"part":"part-)" + QByteArray::number(part) + "\"," + size + "}");
}

// The n-th face of a block that has this area.
inline render::Item faceOf(const Project &project, const std::string &body, double area, int n = 0) {
    for (std::uint32_t i = 0; i < 20; ++i)
        if (const auto face = project.measureFace(QString::fromStdString(body), i))
            if (std::abs(face->area - area) < 0.01 && n-- == 0)
                return {body, render::Kind::face, i};
    return {};
}

// An edge of a block that has this length.
inline render::Item edgeOf(const Project &project, const std::string &body, double length) {
    for (std::uint32_t i = 0; i < 30; ++i)
        if (const auto found = project.measureEdge(QString::fromStdString(body), i); found && std::abs(*found - length) < 0.01)
            return {body, render::Kind::edge, i};
    return {};
}
