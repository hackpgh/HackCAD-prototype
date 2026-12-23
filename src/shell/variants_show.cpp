#include "variants_show.h"

#include "interface_scale.h"
#include "print_meshes.h"
#include "render_image.h"
#include "theme.h"
#include "variant_pictures.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>

namespace {

render::Colour colour(const QColor &c) { return {c.redF(), c.greenF(), c.blueF(), c.alphaF()}; }

} // namespace

VariantsShow::VariantsShow(Viewport &viewport, VariantPictures &pictures, QObject *parent)
    : QObject(parent), m_viewport(viewport), m_pictures(pictures) {
    setShown(false);
    m_viewport.addLayer(*this, Rank::Variants);
    connect(&m_pictures, &VariantPictures::shapesChanged, this, [this] {
        if (m_showing)
            build();
    });
}

VariantsShow::~VariantsShow() {
    if (m_showing)
        m_viewport.setStandIn(std::nullopt);
}

void VariantsShow::setShowing(bool shows) {
    if (shows == m_showing)
        return;
    m_showing = shows;
    setShown(shows);
    if (!shows) {
        m_viewport.setStandIn(std::nullopt);
        m_names.clear();
        m_places.clear();
        if (m_before)
            m_viewport.goTo(*std::exchange(m_before, std::nullopt));
        m_viewport.update();
        return;
    }
    m_before = m_viewport.place();
    build();
    if (const auto box = m_viewport.scene().bounds()) {
        auto camera = m_viewport.camera();
        camera.fit(cornersOf(*box), {double(m_viewport.width()), double(m_viewport.height())});
        m_viewport.goTo({.camera = camera, .untouched = false});
    }
}

/** The scene of the variants, built anew from what VariantPictures has. */
void VariantsShow::build() {
    const auto &shapes = m_pictures.shapes();
    double widest = 0;
    for (const auto &shape : shapes)
        if (const auto box = shape.bounds())
            widest = std::max(widest, box->high.x - box->low.x);
    render::Scene scene;
    m_names.clear();
    m_places.clear();
    m_failed.clear();
    double x = 0;
    for (const auto &shape : shapes) {
        const auto box = shape.bounds();
        if (!box)
            continue;
        const print_meshes::Placement at{1, 0, 0, 0, 1, 0, 0, 0, 1, x - box->low.x, 0, 0};
        for (const auto &body : shape.bodies)
            if (body.mesh) {
                const auto id = shape.id + QLatin1Char('/') + body.id;
                scene.set(id.toStdString(), print_meshes::placedBody(*body.mesh, at));
                if (body.failed)
                    m_failed.insert(id);
            }
        m_names << shape.name;
        m_places.push_back({shape.name, {x + (box->high.x - box->low.x) / 2, box->low.y, box->low.z}});
        x += box->high.x - box->low.x + GAP * widest;
    }
    m_viewport.setStandIn(std::move(scene));
    m_viewport.update();
}

void VariantsShow::draw(render::View &view, const ViewColours &colours) {
    for (const auto &id : std::as_const(m_failed))
        view.colours[id.toStdString()] = colour(colours.ghostFailed);
    const double ratio = m_viewport.devicePixelRatio();
    if (ratio != m_ratio) {
        m_ratio = ratio;
        m_labels.clear();
    }
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    const double gap = scaled(6.0);
    for (const auto &name : m_places) {
        auto &label = m_labels[name.text];
        if (!label)
            label = renderImage(valuePicture(name.text, false, ratio));
        const auto seen = view.camera.project(name.at, size);
        if (view.camera.perspective && seen.depth <= 0)
            continue;
        const double half = label->width / 2.0;
        view.labels.push_back({{std::round(seen.at.x * ratio - half), std::round((seen.at.y + gap) * ratio)}, label});
    }
}
