/**
 * @file
 * What the app says about itself in a problem report (R-APP-012 C1).
 */
#pragma once

#include "renderer.h"
#include "report.h"

#include <QString>

/**
 * The version and build, the system, the graphics card and its driver, and the workspace; nothing about the member, the
 * computer's name or the project. The device is null while there is none.
 */
report::Details reportDetails(const QString &workspace, const render::Device *device);
