#include "cabinet_mode.h"

#include "library_rail.h"
#include "project.h"
#include "step_edit.h"
#include "theme.h"
#include "tool_register.h"

#include <QBoxLayout>
#include <QJsonArray>
#include <QPushButton>

#include <optional>

using namespace Qt::StringLiterals;

CabinetMode::CabinetMode(const ModeHost &host) : PreviewedMode(host, u"cabinet_preview"_s), m_panel(new CabinetPanel(host.project, host.properties.parentWidget())) {
    setUp(u"cabinet"_s, *m_panel, host);
    opens(u"cabinet"_s, u"cabinet"_s); // R-HIST-013
    listen(*m_panel);
    followProject(); // a sheet can be picked meanwhile
    connect(&m_panel->shelf(), &QPushButton::clicked, this, [&library = host.library] { library.openShelf(u"sheet_goods"_s); });
    join(host.modes);
}

void CabinetMode::begin() {
    m_kept = {};
    m_ghost = {};
    forgetAnswer();
    m_panel->reset();
    m_panel->nameParts(true);
    m_panel->show();
    show();
}

void CabinetMode::forget() {
    forgetAnswer();
    m_panel->nameParts(false);
    m_ghost = {};
}

bool CabinetMode::load(const QJsonObject &step) {
    const auto settings = step["settings"_L1].toObject(), formulas = step["formulas"_L1].toObject();
    m_panel->load(settings, formulas);
    m_kept.insert(u"at"_s, settings["at"_L1]);
    if (settings.contains("offset"_L1))
        m_kept.insert(u"offset"_s, formulas.contains("offset"_L1) ? formulas["offset"_L1] : settings["offset"_L1]);
    show();
    return true;
}

void CabinetMode::show() {
    if (!isOn())
        return;
    present(true, [this] { m_panel->enter(); });
    ask();
}

QJsonObject CabinetMode::wish() const {
    if (!m_panel->sizes().isComplete())
        return {};
    auto args = m_panel->sizes().arguments();
    if (!edited().isEmpty())
        args.insert(u"feature"_s, edited());
    return {{u"command"_s, edited().isEmpty() ? u"add_cabinet"_s : u"edit_cabinet"_s}, {u"args"_s, args}};
}

void CabinetMode::take(const QJsonObject &answer) {
    m_panel->showPreview(answer);
    m_panel->setAcceptable(answer.contains("boards"_L1));
    m_ghost = boardGhost(answer["boards"_L1].toArray());
}

void CabinetMode::draw(render::View &view, const ViewColours &colours) {
    if (isOn() && conditionIsMet())
        addGhost(view, m_ghost, colours.ghost);
}

bool CabinetMode::click(const QPointF & /*at*/) { return isOn(); }

std::optional<QString> CabinetMode::hint() const {
    if (!isOn())
        return {};
    return tr("Type the outside size · Enter makes the five panels with their joints");
}

bool CabinetMode::hintIsNeeded() const { return false; }

bool CabinetMode::readFields() { return m_panel->sizes().enter(); }

std::optional<ModelOperationMode::Command> CabinetMode::command(QString *why) const {
    // The ghost of this tool is its own: the base asks with no `why` for one of the step.
    if (!why && edited().isEmpty())
        return std::nullopt;
    if (lacks(m_panel->sizes().isComplete() ? QString() : tr("Type the width, the depth and the height"), why))
        return std::nullopt;
    auto args = m_panel->sizes().arguments();
    if (!edited().isEmpty())
        for (auto one = m_kept.begin(); one != m_kept.end(); ++one)
            args.insert(one.key(), one.value());
    return Command{.type = u"add_cabinet"_s, .args = args};
}

void CabinetMode::refuse(const QString &reason) { m_panel->refuse(reason); }

QString CabinetMode::saying(const QString &name) const { return tr("%1 added: five panels with their joints").arg(name); }
