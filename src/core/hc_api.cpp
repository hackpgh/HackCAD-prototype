/**
 * @file
 * The C interface, passed on to the core's C++ code.
 */
#include "hackcad/hc_api.h"

#include "core/document.h"
#include "core/title.h"

#include <exception>
#include <memory>
#include <new>

/** What is behind the handle a shell holds. */
struct hc_context {
    core::Document document;
};

namespace {

thread_local std::string last_error;

/** Keeps the reason for hc_last_error() and returns the status. */
hc_status fail(hc_status status, const char *reason) noexcept {
    try {
        last_error = reason;
    } catch (...) {
        last_error.clear();
    }
    return status;
}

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

} // namespace

const char *hc_app_name(void) {
    static const std::string name = core::title();
    return name.c_str();
}

const char *hc_last_error(void) { return last_error.c_str(); }

hc_context *hc_create(void) { return new (std::nothrow) hc_context; }

void hc_destroy(hc_context *context) { delete context; }

hc_status hc_execute(hc_context *context, const char *command, uint64_t *revision) {
    if (!context || !command)
        return fail(HC_BAD_ARGUMENT, "hc_execute needs a context and a command.");
    return run([&] {
        const auto result = context->document.execute(command);
        if (const auto *refusal = std::get_if<core::Refusal>(&result))
            return fail(HC_BAD_COMMAND, refusal->reason.c_str());
        if (revision)
            *revision = std::get<std::uint64_t>(result);
        return HC_OK;
    });
}

hc_status hc_fetch_mesh(hc_context *context, const char *body, double chord, double angle, const hc_mesh **mesh) {
    if (mesh)
        *mesh = nullptr;
    if (!context || !body || !mesh)
        return fail(HC_BAD_ARGUMENT, "hc_fetch_mesh needs a context, a body and a place for the mesh.");
    return run([&] {
        const auto shape = context->document.shape(body);
        if (!shape)
            return fail(HC_NOT_FOUND, (std::string("There is no body `") + body + "`.").c_str());
        if (!*shape)
            return fail(HC_NO_SHAPE, shape->failure().reason.c_str());
        const auto made = kernel::tessellate(**shape, chord, angle);
        if (!made)
            return fail(made.failure().error == kernel::Error::bad_input ? HC_BAD_ARGUMENT : HC_NO_SHAPE,
                        made.failure().reason.c_str());
        *mesh = new OwnedMesh(*made);
        return HC_OK;
    });
}

void hc_free_mesh(const hc_mesh *mesh) { delete static_cast<const OwnedMesh *>(mesh); }
