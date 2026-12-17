#include "history_mode.h"

#include "timeline.h"

#include <QString>

#include <optional>

HistoryMode::HistoryMode(const ModeHost &host) : m_timeline(host.timeline) {
    setParent(&host.owner);
    connect(&m_timeline, &Timeline::hintChanged, this, [this] { announce(); });
    join(host.modes);
}

std::optional<QString> HistoryMode::hint() const { return m_timeline.hint(); }

bool HistoryMode::hintIsNeeded() const { return m_timeline.hintIsNeeded(); }
