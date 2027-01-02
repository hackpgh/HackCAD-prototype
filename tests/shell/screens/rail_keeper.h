// Keeps the library rail, which lists the names that are taken, for as long as a dialog of the library is there.
#pragma once

#include "library_rail.h"

#include <QObject>

#include <memory>
#include <utility>

struct RailKeeper : QObject {
    std::unique_ptr<LibraryRail> rail;
    RailKeeper(std::unique_ptr<LibraryRail> kept, QObject *parent) : QObject(parent), rail(std::move(kept)) {}
};
