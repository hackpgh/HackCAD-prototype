#include "renderer_inside.h"

#include "cut.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <numeric>
#include <span>
#include <string>
#include <string_view>
#include <vector>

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
    if (view.display == Display::wireframe)
        return;
    pass.SetPipeline(in.surfaces);
    for (const auto &[id, body] : scene.bodies()) {
        const auto own = look(id);
        if (own.clear)
            continue; // clear_bodies()
        use(own.paints + (own.paints ? std::size_t{OWN_FACE} : std::size_t{FACE}), stand(id));
        triangles(in.upload(body.body), all_triangles(*body));
        cut_faces(id, own.paints + (own.paints ? std::size_t{OWN_CAP} : std::size_t{CAP}));
    }
    for (std::size_t i = 0; i < view.face_colours.size(); ++i) { // over the face of its body, as the marks are
        const FaceColour &face = view.face_colours[i];
        const auto body = scene.bodies().find(face.body);
        if (body != scene.bodies().end() && !look(face.body).clear && face.face < body->second->faces.size()) {
            use(face_paint(i), stand(face.body));
            triangles(in.upload(body->second.body), body->second->faces[face.face]);
        }
    }
    for (const auto &[id, body] : scene.bodies())
        if (!look(id).clear)
            mark_faces(id, HOVER_FACE, SELECTED_FACE);
}

void Renderer::Inside::Pen::edges() const {
    pass.SetPipeline(in.lines);
    for (const auto &[id, body] : scene.bodies()) {
        if (look(id).clear || view.display == Display::shaded)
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

/** How near some see-through bodies are, and no colour. */
void Renderer::Inside::Pen::clear_depths(std::span<const Clear> bodies) const {
    pass.SetPipeline(in.depths);
    for (const Clear &clear : bodies) {
        use(clear.paints + OWN_FACE, stand(clear.id));
        triangles(in.upload(clear.body.body), all_triangles(*clear.body));
        cut_faces(clear.id, clear.paints + OWN_CAP);
    }
}

/** The faces of one of them, those with a colour of their own in that: each only once, so that its opacity is that of the others. */
void Renderer::Inside::Pen::own_faces(const Clear &clear) const {
    const Uploaded &mine = in.upload(clear.body.body);
    std::uint32_t done = 0;
    if (clear.coloured)
        for (const auto &[first, number] : *clear.coloured) {
            const Range &face = clear.body->faces[view.face_colours[number].face];
            triangles(mine, {done, first - done});
            use(face_paint(number), stand(clear.id));
            triangles(mine, face);
            use(clear.paints + OWN_FACE, stand(clear.id));
            done = first + face.count;
        }
    triangles(mine, {done, all_triangles(*clear.body).count - done});
}

/** Their faces with what is marked of them. */
void Renderer::Inside::Pen::clear_faces(std::span<const Clear> bodies) const {
    pass.SetPipeline(in.glass);
    for (const Clear &clear : bodies) {
        const auto whole = std::ranges::find_if(marked.rbegin(), marked.rend(), [&](const Marked &m) {
            return m.item->body == clear.id && m.item->kind == Kind::body; // its colour then takes the place of the body's own
        });
        use(clear.paints + (whole == marked.rend() ? OWN_FACE : whole->selected ? OWN_SELECTED_FACE : OWN_HOVER_FACE), stand(clear.id));
        if (whole == marked.rend()) {
            own_faces(clear);
            mark_faces(clear.id, clear.paints + OWN_HOVER_FACE, clear.paints + OWN_SELECTED_FACE);
        } else {
            triangles(in.upload(clear.body.body), all_triangles(*clear.body));
        }
        cut_faces(clear.id, clear.paints + OWN_CAP);
    }
}

/** Their edges with what is marked of them. */
void Renderer::Inside::Pen::clear_edges(std::span<const Clear> bodies) const {
    pass.SetPipeline(in.lines);
    for (const Clear &clear : bodies) {
        if (view.display != Display::shaded || view.in_front.contains(clear.id)) {
            use(clear.paints + OWN_EDGE, stand(clear.id));
            segments(in.upload(clear.body.body), all_segments(*clear.body));
            cut_edges(clear.id);
        }
        mark_edges(clear.id, clear.paints + OWN_HOVER_EDGE, clear.paints + OWN_SELECTED_EDGE);
    }
}

/**
 * The bodies that show what is behind them. In the shaded displays first how near they are, then their colour only where they are
 * nearest: so each lies over the picture once, however many of its faces are behind one another, and its opacity is the same
 * everywhere. What is in front of the selection comes after the others and one by one from the back, so that each is seen through the
 * next. In x-ray every face counts, and nothing hides an edge.
 */
void Renderer::Inside::Pen::clear_bodies() const {
    if (std::ranges::none_of(view.colours, [](const auto &entry) { return entry.second.alpha < 1; }))
        return;
    const bool see_all = view.display == Display::xray || view.display == Display::wireframe;
    std::map<std::string_view, Coloured> coloured;
    for (std::size_t i = 0; i < view.face_colours.size(); ++i) {
        const FaceColour &face = view.face_colours[i];
        const auto body = scene.bodies().find(face.body);
        if (body != scene.bodies().end() && face.face < body->second->faces.size() && body->second->faces[face.face].count > 0)
            coloured[face.body].insert_or_assign(body->second->faces[face.face].first, i); // the last one counts
    }
    std::vector<Clear> others, from_the_back;
    for (const auto &[id, body] : scene.bodies())
        if (const auto own = look(id); own.clear) {
            const auto faces = coloured.find(id);
            (see_all || view.in_front.contains(id) ? from_the_back : others)
                .push_back({id, body, own.paints, view.camera.project(body.at.point((body->bounds.low + body->bounds.high) * 0.5), view.size).depth,
                            faces == coloured.end() ? nullptr : &faces->second});
        }
    std::vector<std::size_t> order(from_the_back.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::ranges::stable_sort(order, [&](std::size_t a, std::size_t b) { return from_the_back[a].depth > from_the_back[b].depth; });
    const auto one = [&](std::size_t i) { return std::span<const Clear>(&from_the_back[i], 1); };
    if (see_all) {
        for (const std::size_t i : order)
            if (view.display == Display::xray || from_the_back[i].body->segments.empty())
                clear_faces(one(i));
        clear_edges(from_the_back);
        return;
    }
    clear_depths(others);
    clear_faces(others);
    clear_edges(others);
    for (const std::size_t i : order) {
        clear_depths(one(i));
        clear_faces(one(i));
        clear_edges(one(i));
    }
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
