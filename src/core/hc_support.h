/**
 * @file
 * What the files of the C interface share: how a call fails, how no exception gets out, and meshes that own their arrays.
 */
#pragma once

#include "hackcad/hc_api.h"

#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/library/space_layer.h"

#include <cstdint>
#include <exception>
#include <optional>
#include <string>
#include <vector>

struct hc_context;

namespace hc_support {

/** Keeps the reason for hc_last_error() and returns the status. */
hc_status fail(hc_status status, const char *reason) noexcept;

/** Runs the body of an interface function; no exception gets past it. */
template <typename Function> hc_status run(Function function) noexcept {
    try {
        return function();
    } catch (const std::exception &problem) {
        return fail(HC_INTERNAL, problem.what());
    } catch (...) {
        return fail(HC_INTERNAL, "HackCAD stopped for an unknown reason.");
    }
}

/** Reads an object that a definition of the schema describes; the reason when it is something else. */
std::optional<std::string> read_object(const char *text, const char *definition, json::Value &result);

/**
 * Reads what hc_load_stock() and hc_load_bits() are asked to read, by the definition `stock_reading`; nothing, with the reason
 * kept as by fail(), when it is something else. Without a text everything is at its default.
 */
std::optional<library::LayerReading> stock_reading(const char *text);

/** The answer to a call for a document that was closed. */
inline hc_status no_document() noexcept { return fail(HC_NO_DOCUMENT, "The document is closed."); }

/** Adds the event `preview_ready` for hc_poll_events() when a preview is ready that no event told of yet. */
void preview_events(hc_context &context, json::Array &events);

/** A mesh with the arrays its pointers lead to. */
struct OwnedMesh : hc_mesh {
    std::vector<float> position_data, normal_data, line_data;
    std::vector<std::uint32_t> triangle_data, face_data, start_data, edge_data;

    /** Packs the kernel's mesh. */
    explicit OwnedMesh(const kernel::Mesh &mesh) : hc_mesh{} {
        const auto add = [](std::vector<float> &to, const kernel::Vec3 &v) {
            for (const double number : {v.x, v.y, v.z})
                to.push_back(static_cast<float>(number));
        };
        for (const auto &point : mesh.points) {
            add(position_data, point.position);
            add(normal_data, point.normal);
        }
        for (const auto &triangle : mesh.triangles) {
            triangle_data.insert(triangle_data.end(), triangle.points.begin(), triangle.points.end());
            face_data.push_back(triangle.face);
        }
        start_data.push_back(0);
        for (const auto &line : mesh.edges) {
            for (const auto &point : line.points)
                add(line_data, point);
            start_data.push_back(static_cast<std::uint32_t>(line_data.size() / 3));
            edge_data.push_back(line.edge);
        }
        point_count = mesh.points.size();
        positions = position_data.data();
        normals = normal_data.data();
        triangle_count = mesh.triangles.size();
        triangles = triangle_data.data();
        triangle_faces = face_data.data();
        line_count = mesh.edges.size();
        line_starts = start_data.data();
        line_edges = edge_data.data();
        line_positions = line_data.data();
    }
};

} // namespace hc_support
