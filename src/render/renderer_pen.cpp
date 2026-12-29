#include "renderer_inside.h"

#include "cut.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

namespace render {

Renderer::Inside::Pen::Look Renderer::Inside::Pen::look(const std::string &body) const {
    const auto own = in.own_paints.find(body);
    return own == in.own_paints.end() ? Look{} : Look{own->second, view.colours.at(body).alpha < 1};
}

/** What is marked of a body, over its faces. */
void Renderer::Inside::Pen::mark_faces(const std::string &id, std::size_t hovered, std::size_t selected) const {
    for (const auto &[item, is_selected] : marked) {
        if (item->body != id || (item->kind != Kind::face && item->kind != Kind::body))
            continue;
        const auto &body = scene.bodies().at(id);
        use(is_selected ? selected : hovered, stand(id));
        triangles(in.upload(body.body), item->kind == Kind::face ? body->faces[item->number] : all_triangles(*body));
    }
}

/** What is marked of a body, over its edges. */
void Renderer::Inside::Pen::mark_edges(const std::string &id, std::size_t hovered, std::size_t selected) const {
    for (const auto &[item, is_selected] : marked) {
        if (item->body != id)
            continue;
        const auto &body = scene.bodies().at(id);
        use(is_selected ? selected : hovered, stand(id));
        if (item->kind == Kind::edge)
            segments(in.upload(body.body), body->edges[item->number]);
        else if (item->kind == Kind::body)
            segments(in.upload(body.body), all_segments(*body));
        else if (item->kind == Kind::face)
            for (const std::uint32_t edge : body->face_edges[item->number])
                segments(in.upload(body.body), body->edges[edge]);
    }
}

/** The cut face of a body, when the section goes through it. */
void Renderer::Inside::Pen::cut_faces(const std::string &id, std::size_t paint) const {
    const Slice *const slice = scene.slice();
    if (!slice)
        return;
    if (const auto face = slice->caps.find(id); face != slice->caps.end()) {
        use(paint, stand(id));
        triangles(in.upload(face->second.body), all_triangles(*face->second));
    }
}

/** The outline of the cut face of a body, in the Paint in use. */
void Renderer::Inside::Pen::cut_edges(const std::string &id) const {
    const Slice *const slice = scene.slice();
    if (!slice)
        return;
    if (const auto face = slice->caps.find(id); face != slice->caps.end())
        segments(in.upload(face->second.body), all_segments(*face->second));
}

void Renderer::Inside::Pen::faces() const {
    pass.SetPipeline(in.surfaces);
    for (const auto &[id, body] : scene.bodies()) {
        const auto own = look(id);
        if (own.clear)
            continue; // clear_bodies()
        use(own.paints + (own.paints ? std::size_t{OWN_FACE} : std::size_t{FACE}), stand(id));
        triangles(in.upload(body.body), all_triangles(*body));
        cut_faces(id, own.paints + (own.paints ? std::size_t{OWN_CAP} : std::size_t{CAP}));
    }
    std::size_t paint = LOOKS + BODY_PAINTS * view.colours.size();
    for (const FaceColour &face : view.face_colours) { // over the face of its body, as the marks are
        const auto body = scene.bodies().find(face.body);
        if (body != scene.bodies().end() && !look(face.body).clear && face.face < body->second->faces.size()) {
            use(paint, stand(face.body));
            triangles(in.upload(body->second.body), body->second->faces[face.face]);
        }
        ++paint;
    }
    for (const auto &[id, body] : scene.bodies())
        if (!look(id).clear)
            mark_faces(id, HOVER_FACE, SELECTED_FACE);
}

void Renderer::Inside::Pen::edges() const {
    pass.SetPipeline(in.lines);
    for (const auto &[id, body] : scene.bodies()) {
        if (look(id).clear)
            continue;
        use(EDGE, stand(id));
        segments(in.upload(body.body), all_segments(*body));
        cut_edges(id);
    }
    if (view.origin_planes) {
        const auto planes = origin_planes(view.plane_half);
        use(PLANE_EDGE);
        segments(in.upload(planes), all_segments(*planes));
        pass.SetPipeline(in.glass);
        use(PLANE);
        triangles(in.upload(planes), all_triangles(*planes));
        pass.SetPipeline(in.lines);
    }
    for (const auto &[id, body] : scene.bodies())
        if (!look(id).clear)
            mark_edges(id, HOVER_EDGE, SELECTED_EDGE);
}

/**
 * The bodies that show what is behind them. First how near they are, then their colour only where they are nearest: so each lies over
 * the picture once, however many of its faces are behind one another, and its opacity is the same everywhere.
 */
void Renderer::Inside::Pen::clear_bodies() const {
    if (std::ranges::none_of(view.colours, [](const auto &entry) { return entry.second.alpha < 1; }))
        return;
    const auto each = [&](const auto &draw) {
        for (const auto &[id, body] : scene.bodies())
            if (const auto own = look(id); own.clear)
                draw(id, body, own.paints);
    };
    using Shape = Placed;
    pass.SetPipeline(in.depths);
    each([&](const std::string &id, const Shape &body, std::size_t paints) {
        use(paints + OWN_FACE, stand(id));
        triangles(in.upload(body.body), all_triangles(*body));
        cut_faces(id, paints + OWN_CAP);
    });
    pass.SetPipeline(in.glass);
    each([&](const std::string &id, const Shape &body, std::size_t paints) {
        const auto whole = std::ranges::find_if(marked.rbegin(), marked.rend(), [&](const Marked &m) {
            return m.item->body == id && m.item->kind == Kind::body; // its colour then takes the place of the body's own
        });
        use(paints + (whole == marked.rend() ? OWN_FACE : whole->selected ? OWN_SELECTED_FACE : OWN_HOVER_FACE), stand(id));
        triangles(in.upload(body.body), all_triangles(*body));
        if (whole == marked.rend())
            mark_faces(id, paints + OWN_HOVER_FACE, paints + OWN_SELECTED_FACE);
        cut_faces(id, paints + OWN_CAP);
    });
    pass.SetPipeline(in.lines);
    each([&](const std::string &id, const Shape &body, std::size_t paints) {
        use(paints + OWN_EDGE, stand(id));
        segments(in.upload(body.body), all_segments(*body));
        cut_edges(id);
        mark_edges(id, paints + OWN_HOVER_EDGE, paints + OWN_SELECTED_EDGE);
    });
}

void Renderer::Inside::Pen::layers() const {
    std::size_t under = 0; // the labels under the layers before this one are there
    for (const bool over : {false, true}) {
        if (over)
            clear_bodies(); // what lies among the bodies shows through them
        for (std::size_t i = 0; i < std::min(view.layers.size(), LAYERS); ++i) {
            const Layer &layer = view.layers[i];
            if (layer.over != over)
                continue;
            if (over) {
                labels(under, i + 1);
                under = i + 1;
            }
            const Uploaded &mine = in.upload(layer.body);
            if (layer.fill.alpha > 0) {
                pass.SetPipeline(layer.through ? in.through : in.glass);
                use(PAINTS + 2 * i);
                triangles(mine, all_triangles(*layer.body));
            }
            pass.SetPipeline(over ? in.over : in.lines);
            use(PAINTS + 2 * i + 1);
            segments(mine, all_segments(*layer.body));
        }
    }
    labels(under, ON_TOP);
    pass.SetPipeline(in.lines);
}

/** Those that say the numbers from `from` until before `to` for the layer over them. */
void Renderer::Inside::Pen::labels(std::size_t from, std::size_t to) const {
    bool ready = false;
    for (std::size_t i = 0; i < view.labels.size(); ++i) {
        const Label &label = view.labels[i];
        if (label.under < from || label.under >= to)
            continue;
        if (!ready) {
            pass.SetPipeline(in.flats);
            use(FACE);
            pass.SetVertexBuffer(0, in.flat_buffer);
            ready = true;
        }
        pass.SetBindGroup(1, in.paste(label.image));
        pass.Draw(6, 1, 0, static_cast<std::uint32_t>(view.areas.size() + i));
    }
}

void Renderer::Inside::Pen::dots(const Dots &found) const {
    if (found.corners.empty())
        return;
    pass.SetVertexBuffer(0, in.extra_buffer);
    use(HOVER_DOT);
    pass.Draw(6, found.hovered, 0, 0);
    use(SELECTED_DOT);
    pass.Draw(6, found.selected, 0, found.hovered);
}

void Renderer::Inside::Pen::flats(std::size_t count) const {
    if (count == 0)
        return;
    pass.SetPipeline(in.flats);
    use(FACE);
    pass.SetVertexBuffer(0, in.flat_buffer);
    pass.SetBindGroup(1, in.paste(in.white));
    pass.Draw(6, static_cast<std::uint32_t>(view.areas.size()));
    for (std::size_t i = 0; i < view.labels.size(); ++i) {
        if (view.labels[i].under != ON_TOP)
            continue;
        pass.SetBindGroup(1, in.paste(view.labels[i].image));
        pass.Draw(6, 1, 0, static_cast<std::uint32_t>(view.areas.size() + i));
    }
}

} // namespace render
