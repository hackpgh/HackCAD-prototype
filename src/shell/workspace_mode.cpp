#include "workspace_mode.h"

#include <algorithm>

WorkspaceMode::~WorkspaceMode() {
    if (m_modes) {
        auto &modes = *m_modes;
        modes.remove(*this);
        modes.changed();
    }
}

void WorkspaceMode::join(WorkspaceModes &modes) {
    if (m_modes)
        return;
    modes.add(*this);
    m_modes = &modes;
    modes.changed();
}

void WorkspaceMode::joinLast(WorkspaceModes &modes) {
    if (!m_modes)
        m_isLast = true;
    join(modes);
}

void WorkspaceMode::announce() {
    if (m_modes)
        m_modes->changed();
}

WorkspaceModes::~WorkspaceModes() {
    for (auto *mode : m_modes)
        mode->m_modes = nullptr;
}

void WorkspaceModes::add(WorkspaceMode &mode) {
    const auto before = mode.m_isLast ? m_modes.end() : std::find_if(m_modes.begin(), m_modes.end(), [](const auto *each) { return each->m_isLast; });
    m_modes.insert(before, &mode);
}

void WorkspaceModes::remove(WorkspaceMode &mode) { m_modes.erase(std::remove(m_modes.begin(), m_modes.end(), &mode), m_modes.end()); }
