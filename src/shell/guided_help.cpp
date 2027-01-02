#include "guided_help.h"

#include "settings.h"
#include "step_card.h"
#include "tool_register.h"
#include "tool_use_count.h"
#include "workspace_mode.h"

#include <QBoxLayout>

#include <algorithm>
#include <functional>
#include <utility>

namespace {

constexpr int USES_FULL = 3, USES_SHORT = 6; ///< The hint is full before so many uses, and short before so many (R-TYPE-014 C2).
constexpr int LONG_TOOL = 5;                 ///< A tool with so many steps keeps a line with them once it is learned (C3).

} // namespace

HintForm hintFormAfter(int uses) { return uses < USES_FULL ? HintForm::Full : uses < USES_SHORT ? HintForm::Short : HintForm::None; }

GuidedHelp::GuidedHelp(Project &project, Settings &settings, ToolRegister &tools, const WorkspaceModes &modes, QWidget &properties,
                       QBoxLayout &layout, int place, std::function<void()> changed, QObject *parent)
    : QObject(parent), m_settings(settings), m_tools(tools), m_modes(modes), m_uses(new ToolUseCounter(project, settings, tools, this)),
      m_steps(new StepTracker(tools, modes, properties, std::move(changed), this)), m_card(new StepCard(properties)) {
    layout.insertWidget(place, m_card);
}

bool GuidedHelp::isChangingStep() const {
    return std::ranges::any_of(m_modes.all(), [](const auto *mode) { return mode->isChangingStep(); });
}

void GuidedHelp::refresh() {
    m_steps->refresh();
    const auto &steps = m_steps->steps();
    auto form = StepCard::Form::None;
    if (m_settings.isGuided() && steps.size() > 1 && !isChangingStep()) {
        if (hintFormAfter(m_uses->usesAtStart()) != HintForm::None)
            form = StepCard::Form::Full;
        else if (steps.size() >= LONG_TOOL)
            form = StepCard::Form::Line;
    }
    m_card->show(m_tools.active(), steps, m_steps->guide().end, form);
}

// trace: R-TYPE-014.C2, FL-HELP-01
QString GuidedHelp::hintOf(const WorkspaceMode &mode, const QString &hint, bool isNeeded, const QString &key) const {
    const auto full = key.isEmpty() || hint.isEmpty() || hint.endsWith(QStringLiteral(" · ") + key) ? hint : tr("%1 · %2").arg(hint, key);
    if (!m_settings.isGuided())
        return isNeeded ? full : QString();
    const auto form = hintFormAfter(m_uses->usesAtStart());
    if (hint.isEmpty() || m_tools.active().isEmpty() || !mode.hintFades() || form == HintForm::Full)
        return full;
    const auto &guide = m_steps->guide();
    const bool isWaiting = guide.steps.isEmpty() ? isNeeded : m_steps->waitsForPick(); // it cannot go on without the member
    if (form == HintForm::None && !isWaiting)
        return {};
    if (guide.steps.isEmpty())
        return guide.brief;
    const int open = isChangingStep() ? -1 : m_steps->current();
    return open < 0 ? guide.end : m_steps->steps()[open].text;
}
