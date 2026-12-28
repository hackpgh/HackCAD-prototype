#include "cut_list_mode.h"

#include "cut_list_page.h"
#include "library_rail.h"
#include "lumber_order_page.h"
#include "page_printing.h"
#include "project.h"
#include "scene.h"
#include "selection.h"
#include "sheet_layout_page.h"
#include "sketch_command.h"
#include "tool_register.h"
#include "viewport.h"

#include <QBoxLayout>
#include <QFileInfo>
#include <QSet>

#include <optional>
#include <utility>
#include <vector>

using namespace Qt::StringLiterals;

namespace {

constexpr int SOON = 60; ///< In ms.

} // namespace

CutListMode::Work CutListMode::systemWork() { return {.askFile = &FileSaving::askSystemForTable, .print = &printPages}; }

CutListMode::CutListMode(const ModeHost &host)
    : m_host(host), m_panel(new CutListPanel(host.project)), m_list(host.project, u"cut_list"_s, [this](const QJsonObject &list) { takeList(list); }),
      m_order(host.project, u"lumber_order"_s, [this](const QJsonObject &order) {
          m_panel->order().showOrder(order);
          m_panel->list().showOrder(order);
      }),
      m_layout(host.project, u"sheet_layout"_s, [this](const QJsonObject &layout) { takeLayout(layout); }),
      m_table(host.project, u"cut_list_csv"_s, [this](const QJsonObject &table) { takeTable(table); }) {
    setParent(&host.owner);
    host.aboveView.insertWidget(host.aboveView.indexOf(&host.viewport) + 1, m_panel);
    m_panel->hide();
    m_soon.setSingleShot(true);
    m_soon.setInterval(SOON);
    connect(&m_soon, &QTimer::timeout, this, &CutListMode::read);
    // A second click on the button closes the panel. The tool is not kept, as others are to work while the lists are open (I3).
    host.tools.build(u"cut_list"_s, [this, &tools = host.tools] {
        tools.endActive();
        if (isShown())
            close();
        else
            open();
    }, [] {}, this);

    const auto soon = [this] {
        if (isShown())
            m_soon.start();
    };
    for (const auto changed : {&Project::changed, &Project::opened, &Project::unitsChanged, &Project::rebuildMoved})
        connect(&host.project, changed, this, soon);
    connect(&host.project, &Project::bodiesChanged, this, soon);
    connect(&host.selection, &Selection::changed, this, &CutListMode::markSelected);
    connect(&host.tools, &ToolRegister::activeChanged, this, [this] { announce(); });

    connect(m_panel, &CutListPanel::closeWanted, this, &CutListMode::close);
    connect(m_panel, &CutListPanel::roughChanged, this, &CutListMode::read);
    connect(m_panel, &CutListPanel::saveWanted, this, &CutListMode::saveTable);
    connect(m_panel, &CutListPanel::printWanted, this, &CutListMode::print);
    connect(m_panel, &CutListPanel::tabOpened, this, [this](CutListPanel::Tab tab) {
        using State = SheetLayoutPage::State;
        const auto state = m_panel->layoutPage().state();
        if (tab == CutListPanel::Layout && state != State::current && state != State::running)
            readLayout();
        announce();
    });
    connect(&m_panel->list(), &CutListPage::bodiesChosen, this, &CutListMode::selectBodies);
    connect(&m_panel->list(), &CutListPage::stockWanted, this, [this, &library = host.library](const QStringList &bodies) {
        selectBodies(bodies);
        library.openShelf(u"sheet_goods"_s);
    });
    connect(&m_panel->order(), &LumberOrderPage::wasteWanted, this, [this](double percent) { change(u"waste"_s, percent); });
    connect(&m_panel->order(), &LumberOrderPage::refused, m_panel, &CutListPanel::say);
    connect(&m_panel->layoutPage(), &SheetLayoutPage::kerfWanted, this, [this](double kerf) { change(u"kerf"_s, kerf); });
    connect(&m_panel->layoutPage(), &SheetLayoutPage::keepGrainWanted, this, [this](bool keep) { change(u"keepGrain"_s, keep); });
    connect(&m_panel->layoutPage(), &SheetLayoutPage::optimiseWanted, this, &CutListMode::readLayout);
    connect(&m_panel->layoutPage(), &SheetLayoutPage::cancelWanted, this, [this] {
        m_layoutWaits = false;
        m_layout.cancel();
        showLayoutState();
    });
    join(host.modes);
}

CutListMode::~CutListMode() { delete m_panel; }

bool CutListMode::isShown() const { return m_panel && !m_panel->isHidden(); }

bool CutListMode::isReading() const { return m_soon.isActive() || m_layoutWaits || m_list.isRunning() || m_order.isRunning() || m_layout.isRunning() || m_table.isRunning(); }

void CutListMode::open() {
    m_host.showModel();
    m_panel->say({});
    m_panel->show();
    read();
    if (m_panel->tab() == CutListPanel::Layout)
        readLayout();
    markSelected();
    announce();
}

void CutListMode::close() {
    if (!isShown())
        return;
    m_panel->hide();
    m_soon.stop();
    m_layoutWaits = false;
    for (auto *reader : {&m_list, &m_order, &m_layout, &m_table})
        reader->cancel();
    m_panel->setSaving(false);
    m_key.clear();
    m_panel->layoutPage().showLayout({});
    showLayoutState();
    announce();
}

/** While the model is rebuilt the core refuses, and the project says when it is done. */
// trace: R-WOOD-016.C1, C4
void CutListMode::read() {
    if (!isShown())
        return;
    m_list.read({{u"rough"_s, m_panel->wantsRough()}});
    m_order.read({});
    if (m_layoutWaits)
        readLayout();
}

void CutListMode::takeList(const QJsonObject &list) {
    m_panel->list().showList(list);
    m_key = list["key"_L1].toString();
    const auto settings = list["settings"_L1].toObject();
    m_panel->order().showWaste(settings);
    m_panel->layoutPage().showSettings(settings);
    showLayoutState();
}

void CutListMode::readLayout() {
    m_layoutWaits = !m_layout.read({});
    showLayoutState();
}

void CutListMode::takeLayout(const QJsonObject &layout) {
    m_panel->layoutPage().showLayout(layout);
    if (layout.isEmpty())
        m_panel->layoutPage().setState(SheetLayoutPage::State::failed);
    else
        showLayoutState();
}

// trace: R-WOOD-018.C9
void CutListMode::showLayoutState() {
    using State = SheetLayoutPage::State;
    auto &page = m_panel->layoutPage();
    if (m_layoutWaits || m_layout.isRunning())
        page.setState(State::running);
    else if (page.layout().isEmpty())
        page.setState(State::none);
    else
        page.setState(m_key.isEmpty() || page.layout()["key"_L1].toString() == m_key ? State::current : State::outOfDate);
}

void CutListMode::change(const QString &setting, const QJsonValue &value) {
    m_panel->say({});
    if (!m_host.project.execute(commandText(u"set_cut_list"_s, {{setting, value}}, newId())))
        m_panel->say(m_host.project.problem());
    read(); // also after a refusal, as the field shows what was typed
}

// trace: R-WOOD-016.C7
void CutListMode::selectBodies(const QStringList &bodies) {
    std::vector<render::Item> items;
    for (const auto &body : bodies)
        items.push_back({.body = body.toStdString(), .kind = render::Kind::body});
    m_isSelecting = true;
    m_host.selection.set(std::move(items));
    m_isSelecting = false;
    announce();
}

void CutListMode::markSelected() {
    if (!isShown() || m_isSelecting)
        return;
    QSet<QString> bodies;
    for (const auto &item : m_host.selection.items())
        bodies << QString::fromStdString(item.body);
    m_panel->list().markBodies(bodies);
    announce();
}

void CutListMode::saveTable() {
    m_panel->say({});
    if (m_table.read({{u"rough"_s, m_panel->wantsRough()}}))
        m_panel->setSaving(true);
    else
        m_panel->say(tr("The parts are being computed. Save the list when they are done"));
}

void CutListMode::takeTable(const QJsonObject &table) {
    m_panel->setSaving(false);
    if (table.isEmpty()) {
        m_panel->say(tr("The cut list could not be made"));
        return;
    }
    const auto saved = FileSaving::save(*m_panel, m_host.project, m_host.settings, m_work.askFile, tr("cut list"),
                                        [&] { return table["text"_L1].toString().toUtf8(); }, u"csv"_s);
    m_panel->say(saved.path.isEmpty() ? saved.problem : tr("Saved as %1").arg(QFileInfo(saved.path).fileName()));
}

bool CutListMode::isOnLetter() const { return m_host.project.units().id.startsWith("in"_L1); }

// trace: R-WOOD-018.C8
void CutListMode::print() {
    m_panel->say({});
    const auto name = m_host.project.name();
    const auto tab = m_panel->tab();
    const auto pages = tab == CutListPanel::List    ? m_panel->list().pages(name, isOnLetter())
                       : tab == CutListPanel::Order ? m_panel->order().pages(name, isOnLetter())
                                                    : m_panel->layoutPage().pages(name, isOnLetter());
    if (pages.isEmpty() || (tab == CutListPanel::Layout && m_panel->layoutPage().state() != SheetLayoutPage::State::current)) {
        m_panel->say(tr("There is no layout to print. Click Optimise first"));
        return;
    }
    if (!m_work.print(*m_panel, pages, name))
        m_panel->say(tr("The printer did not take the pages"));
}

std::optional<QString> CutListMode::hint() const {
    if (!isShown() || !m_host.tools.active().isEmpty() || !m_host.selection.items().empty() || m_panel->tab() != CutListPanel::List)
        return {};
    return tr("Click a row to select its part in the view");
}
