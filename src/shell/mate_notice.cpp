#include "mate_notice.h"

#include "project.h"

#include <QStringList>

#include <chrono>
#include <optional>

using namespace std::chrono_literals;

namespace {

/** Long enough to read two sentences; the next change of the project ends it as well. */
constexpr auto SHOWN = 12s;

} // namespace

MateNotice::MateNotice(const ModeHost &host, QObject *parent) : QObject(parent) {
    m_end.setSingleShot(true);
    m_end.setInterval(SHOWN);
    connect(&m_end, &QTimer::timeout, this, [this] { tell({}); });
    connect(&host.project, &Project::changed, this, [this] { tell({}); }); // noticed() comes after it
    connect(&host.project, &Project::noticed, this, [this](const QStringList &notices) {
        tell(notices.join(u' '));
        m_end.start();
    });
    join(host.modes);
}

std::optional<QString> MateNotice::hint() const { return m_text.isEmpty() ? std::nullopt : std::optional(m_text); }

void MateNotice::tell(const QString &text) {
    if (text == m_text)
        return;
    m_text = text;
    announce();
}
