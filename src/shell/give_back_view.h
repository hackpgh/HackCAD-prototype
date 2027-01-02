/**
 * @file
 * What a mode that looked at the model from elsewhere does with the view when its panel closes.
 */
#pragma once

#include "viewport.h"

#include <functional>
#include <optional>
#include <utility>

/**
 * Takes the view back to `before`, where it was when the panel opened, and gives back the properties that the panel opened over a narrow
 * window (`openedProperties`, by `openProperties`). Both are forgotten, and the view is drawn again.
 */
inline void giveBackView(Viewport &view, std::optional<Viewport::Place> &before, bool &openedProperties, const std::function<bool(bool)> &openProperties) {
    if (before)
        view.goTo(*std::exchange(before, std::nullopt));
    if (std::exchange(openedProperties, false))
        openProperties(false);
    view.update();
}
