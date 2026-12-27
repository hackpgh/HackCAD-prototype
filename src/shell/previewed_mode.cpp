#include "previewed_mode.h"

#include "project.h"
#include "region_pick.h"
#include "tool_panel.h"
#include "tool_register.h"
#include "viewport.h"

#include <QKeyEvent>

#include <utility>

PreviewedMode::PreviewedMode(const ModeHost &host, const QString &view)
    : ModelOperationMode(host), m_reader(host.project, view, [this](const QJsonObject &answer) { receive(answer); }) {
    connect(&m_project, &Project::bodiesChanged, this, [this] {
        if (isOn() && std::exchange(m_retry, false))
            ask();
    });
}

void PreviewedMode::listen(ToolPanel &panel) {
    m_asked = &panel;
    connect(&panel, &ToolPanel::accepted, this, [this] {
        if (isOn() && !isCurrent()) {
            m_commits = readFields();
            return;
        }
        commit();
    });
    connect(&panel, &ToolPanel::cancelled, this, [this] { m_tools.endActive(); });
    connect(&panel, &ToolPanel::edited, this, &PreviewedMode::ask);
}

/** Queued: the project tells of the step of the tool itself before the tool knows that it waits for it. */
void PreviewedMode::followProject() {
    connect(
        &m_project, &Project::changed, this,
        [this] {
            if (mayAdd())
                ask();
        },
        Qt::QueuedConnection);
}

void PreviewedMode::ask() {
    if (!isOn())
        return;
    m_retry = false;
    const auto args = wish();
    if (args.isEmpty()) {
        m_reader.cancel();
        receive({});
        return;
    }
    m_retry = !m_reader.read(args);
}

void PreviewedMode::receive(const QJsonObject &answer) {
    if (!isOn())
        return;
    m_answer = answer;
    take(answer);
    announce();
    m_viewport.update();
    if (std::exchange(m_commits, false))
        commit();
}

void PreviewedMode::forgetAnswer() {
    m_reader.cancel();
    m_answer = {};
    m_retry = m_commits = false;
}

bool PreviewedMode::clickBody(const QPointF &at) {
    if (!isOn())
        return false;
    if (const auto hit = faceAt(m_viewport, at))
        useBody(QString::fromStdString(hit->item.body));
    show();
    return true;
}

bool PreviewedMode::key(QKeyEvent &event) {
    if (!isOn() || !m_asked || (event.key() != Qt::Key_Return && event.key() != Qt::Key_Enter) || event.modifiers() & ~Qt::KeypadModifier || wish().isEmpty())
        return ModelOperationMode::key(event);
    if (event.type() == QEvent::ShortcutOverride)
        event.accept();
    else if (event.type() == QEvent::KeyPress && !event.isAutoRepeat())
        emit m_asked->accepted();
    return true;
}
