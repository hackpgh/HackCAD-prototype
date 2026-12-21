#include "renderer_inside.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>

namespace render {

void Renderer::Inside::Pen::faces() const {
    pass.SetPipeline(in.surfaces);
    use(FACE);
    for (const auto &[id, body] : scene.bodies())
        triangles(in.upload(body), all_triangles(*body));
    for (const auto &[item, selected] : marked) {
        const auto &body = scene.bodies().at(item->body);
        use(selected ? SELECTED_FACE : HOVER_FACE);
        if (item->kind == Kind::face)
            triangles(in.upload(body), body->faces[item->number]);
        else if (item->kind == Kind::body)
            triangles(in.upload(body), all_triangles(*body));
    }
}

void Renderer::Inside::Pen::edges() const {
    pass.SetPipeline(in.lines);
    use(EDGE);
    for (const auto &[id, body] : scene.bodies())
        segments(in.upload(body), all_segments(*body));
    if (view.origin_planes) {
        const auto planes = origin_planes(view.plane_half);
        use(PLANE_EDGE);
        segments(in.upload(planes), all_segments(*planes));
        pass.SetPipeline(in.glass);
        use(PLANE);
        triangles(in.upload(planes), all_triangles(*planes));
        pass.SetPipeline(in.lines);
    }
    for (const auto &[item, selected] : marked) {
        const auto &body = scene.bodies().at(item->body);
        use(selected ? SELECTED_EDGE : HOVER_EDGE);
        if (item->kind == Kind::edge)
            segments(in.upload(body), body->edges[item->number]);
        else if (item->kind == Kind::body)
            segments(in.upload(body), all_segments(*body));
        else if (item->kind == Kind::face)
            for (const std::uint32_t edge : body->face_edges[item->number])
                segments(in.upload(body), body->edges[edge]);
    }
}

void Renderer::Inside::Pen::layers() const {
    std::size_t under = 0; // the labels under the layers before this one are there
    for (const bool over : {false, true}) {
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
                pass.SetPipeline(in.glass);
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
