#include "view_layer.h"

#include <QEvent>
#include <QKeyEvent>
#include <QMouseEvent>

#include <algorithm>
#include <functional>
#include <utility>

ViewLayer::~ViewLayer() {
    if (m_layers)
        m_layers->remove(*this);
}

ViewLayers::~ViewLayers() {
    for (const auto &entry : m_entries)
        entry.layer->m_layers = nullptr;
}

void ViewLayers::add(ViewLayer &layer, ViewLayer::Rank rank) {
    if (layer.m_layers)
        layer.m_layers->remove(layer);
    const auto above = std::find_if(m_entries.begin(), m_entries.end(), [rank](const Entry &entry) { return entry.rank > rank; });
    m_entries.insert(above, {&layer, rank});
    layer.m_layers = this;
}

void ViewLayers::remove(ViewLayer &layer) {
    if (!isListed(&layer))
        return;
    std::erase_if(m_entries, [&](const Entry &entry) { return entry.layer == &layer; });
    layer.m_layers = nullptr;
    if (m_press && m_press->layer == &layer)
        m_press->layer = nullptr;
}

bool ViewLayers::isListed(const ViewLayer *layer) const {
    return std::any_of(m_entries.begin(), m_entries.end(), [layer](const Entry &entry) { return entry.layer == layer; });
}

bool ViewLayers::anyOf(const std::function<bool(ViewLayer &)> &takes) const {
    const auto entries = m_entries; // a call may add or delete layers
    return std::any_of(entries.rbegin(), entries.rend(), [&](const Entry &entry) { return isListed(entry.layer) && takes(*entry.layer); });
}

bool ViewLayers::take(QEvent &event) {
    switch (event.type()) {
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonDblClick:
        return press(static_cast<QMouseEvent &>(event), event.type() == QEvent::MouseButtonDblClick);
    case QEvent::MouseMove:
        return move(static_cast<QMouseEvent &>(event));
    case QEvent::MouseButtonRelease:
        return release(static_cast<QMouseEvent &>(event));
    case QEvent::ShortcutOverride:
    case QEvent::KeyPress:
    case QEvent::KeyRelease:
        return anyOf([&](ViewLayer &layer) { return layer.key(static_cast<QKeyEvent &>(event)); });
    case QEvent::FocusOut:
    case QEvent::WindowDeactivate:
        return anyOf([](ViewLayer &layer) {
            layer.keysLost();
            return false;
        });
    default:
        return false; // the wheel, gestures and tooltips are always for the view
    }
}

bool ViewLayers::press(const QMouseEvent &event, bool twice) {
    if (m_press && m_press->button != event.button())
        return false;
    m_press.reset(); // the same button again: nobody heard that it went up
    return anyOf([&](ViewLayer &layer) {
        if (!layer.press(event, twice))
            return false;
        m_press = Press{isListed(&layer) ? &layer : nullptr, event.button()};
        return true;
    });
}

bool ViewLayers::move(const QMouseEvent &event) {
    if (m_press)
        return m_press->layer && m_press->layer->move(event);
    return anyOf([&](ViewLayer &layer) { return layer.move(event); });
}

bool ViewLayers::release(const QMouseEvent &event) {
    if (!m_press || m_press->button != event.button())
        return false;
    auto *layer = std::exchange(m_press, {})->layer;
    return layer && layer->release(event);
}

bool ViewLayers::click(const QPointF &at) {
    return anyOf([&](ViewLayer &layer) { return layer.isShown() && layer.click(at); });
}

bool ViewLayers::keepsSelection() const {
    return anyOf([](ViewLayer &layer) { return layer.isShown() && layer.keepsSelection(); });
}

bool ViewLayers::coversModel() const {
    return anyOf([](ViewLayer &layer) { return layer.isShown() && layer.coversModel(); });
}

bool ViewLayers::box(const render::Rectangle &area, bool crosses) {
    return anyOf([&](ViewLayer &layer) { return layer.isShown() && layer.box(area, crosses); });
}

void ViewLayers::hover(const std::optional<QPointF> &at) {
    anyOf([&](ViewLayer &layer) {
        if (layer.isShown())
            layer.hover(at);
        return false;
    });
}

void ViewLayers::draw(render::View &view, const ViewColours &colours) {
    const auto entries = m_entries;
    for (const auto &[layer, rank] : entries)
        if (isListed(layer) && layer->isShown())
            layer->draw(view, colours);
}
