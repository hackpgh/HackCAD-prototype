#include "print_prep.h"

#include "bed_line.h"
#include "cards.h"
#include "export_mode.h"
#include "interface_scale.h"
#include "orient_panel.h"
#include "plate_strip.h"
#include "print_supports.h"
#include "project.h"
#include "screen_part.h"
#include "selection.h"
#include "sketch_command.h"
#include "theme.h"
#include "translations.h"
#include "viewport.h"
#include "workspace_tabs.h"

#include <QBoxLayout>
#include <QColor>
#include <QHBoxLayout>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QToolButton>
#include <QVariant>
#include <QVBoxLayout>

#include <algorithm>
#include <optional>
#include <utility>

using Qt::StringLiterals::operator""_s;

namespace {

constexpr int MOST_COPIES = 999;

QJsonObject viewOf(const Project &project, const QString &name, const QByteArray &args = "{}") {
    const auto view = project.query(name, args);
    return view ? QJsonDocument::fromJson(*view).object() : QJsonObject();
}

QToolButton *barButton(const QString &text, const QString &name, QWidget *bar) {
    auto *button = new QToolButton(bar);
    button->setText(text);
    button->setObjectName(name);
    button->setAccessibleName(text);
    button->setToolButtonStyle(Qt::ToolButtonTextOnly);
    bar->layout()->addWidget(button);
    return button;
}

/** Enables a button, or greys it with the reason as its tooltip. */
void allow(QToolButton &button, bool allowed, const QString &use, const QString &reason) {
    button.setEnabled(allowed);
    button.setToolTip(allowed ? use : reason);
    button.setAccessibleDescription(button.toolTip());
}

/** Where the quantity comes from, for a body of a project that has an assembly. */
QString placedText(int placed, int quantity) {
    if (placed == 0)
        return PrintPrep::tr("Not counted in Assembly");
    return quantity == placed ? PrintPrep::tr("As placed in Assembly: %1").arg(placed) : PrintPrep::tr("Assembly needs %1").arg(placed);
}

} // namespace

bool hasPrintTab(const Project &project) {
    return !project.isClosed() && viewOf(project, u"print_processes"_s)[u"printTab"].toBool();
}

PrintPrep::PrintPrep(const ModeHost &host)
    : m_project(host.project), m_selection(host.selection), m_viewport(host.viewport), m_workspaces(host.workspaces), m_showModel(host.showModel),
      m_bar(new QWidget), m_empty(new QWidget), m_panel(new QWidget), m_supportsLine(new QLabel), m_treeLine(new QLabel), m_said(new QLabel), m_placed(quietLabel({}, true)),
      m_quantity(new QSpinBox), m_orient(new OrientPanel(host.project, host.viewport)), m_supports(new PrintSupports(host.project, host.viewport, this)),
      m_plates(new PlateStrip),
      m_job([](const Asked &asked, const JobToken &token) { return Project::readApart(*asked.apart, token.flag()); },
            [this](const Asked &) { return isShown(); }, [this](const Asked &, std::optional<QByteArray> text) { packed(text); },
            QThread::LowPriority) {
    setParent(&host.owner);

    nameScreenPart(*m_bar.data(), QLatin1StringView("SCR-PRINT-01.E4"), tr("Print tools"));
    auto *row = new QHBoxLayout(m_bar);
    setScaledMargins(*row, 4, 2, 4, 2);
    setScaledSpacing(*row, 4);
    m_orientButton = barButton(tr("Orient"), u"printOrient"_s, m_bar);
    m_supportsButton = barButton(tr("Supports"), u"printSupports"_s, m_bar);
    m_supportsButton->setCheckable(true);
    m_packButton = barButton(tr("Pack"), u"printPack"_s, m_bar);
    m_packButton->setPopupMode(QToolButton::InstantPopup);
    auto *menu = new QMenu(m_packButton);
    menu->setObjectName(u"packMenu"_s);
    auto *autoPack = menu->addAction(tr("Auto"));
    autoPack->setObjectName(u"packAuto"_s);
    auto *variants = menu->addAction(tr("Pack variants"));
    variants->setObjectName(u"packVariants"_s);
    variants->setEnabled(false);
    variants->setToolTip(tr("Comes with variants in a later version"));
    menu->setToolTipsVisible(true);
    m_packButton->setMenu(menu);
    m_exportButton = barButton(tr("Export 3MF"), u"printExport"_s, m_bar);
    row->addStretch();
    m_bar->setProperty("takesToolbarPlace", true); // the tab's bar: as high as the toolbar it stands for
    m_bar->hide();
    host.addBar(m_bar);

    m_empty->setObjectName(u"printEmpty"_s);
    m_empty->setAccessibleName(tr("Nothing to print yet"));
    auto *emptyRow = new QHBoxLayout(m_empty);
    setScaledMargins(*emptyRow, 8, 4, 8, 4);
    auto *emptyText = new QLabel(tr("Nothing to print yet · Mark a body as print in the model tree"));
    emptyText->setObjectName(u"printEmptyText"_s);
    emptyText->setWordWrap(true);
    auto *toModel = new QPushButton(tr("Go to Model"));
    toModel->setObjectName(u"printToModel"_s);
    toModel->setAccessibleName(toModel->text());
    emptyRow->addWidget(emptyText, 1);
    emptyRow->addWidget(toModel);
    m_empty->hide();
    // In the bar, which has the toolbar's room: a line above the view would move it (R-TYPE-004), and one over it would be an empty box
    // where the renderer draws into the window (#250).
    row->insertWidget(row->count() - 1, m_empty, 1);
    connect(toModel, &QPushButton::clicked, this, [this] { m_showModel(); });

    host.aboveView.insertWidget(host.aboveView.indexOf(&host.viewport) + 1, m_plates);
    m_plates->hide();

    m_panel->setObjectName(u"printPanel"_s);
    m_panel->setAccessibleName(tr("Print"));
    m_supportsLine->setObjectName(u"supportsLine"_s);
    m_treeLine->setObjectName(u"treeLine"_s);
    m_said->setObjectName(u"printSaid"_s);
    for (auto *label : {m_supportsLine, m_treeLine, m_said})
        label->setWordWrap(true);
    showsWordsFrom(*m_said, WordsFrom::core);
    m_placed->setObjectName(u"printPlaced"_s);
    m_placed->setWordWrap(true);
    m_quantity->setObjectName(u"printQuantity"_s);
    m_quantity->setAccessibleName(tr("Quantity"));
    m_quantity->setRange(0, MOST_COPIES);
    auto *quantityRow = new QHBoxLayout;
    auto *quantityLabel = new QLabel(tr("Quantity"));
    quantityLabel->setBuddy(m_quantity);
    quantityRow->addWidget(quantityLabel);
    quantityRow->addWidget(m_quantity);
    quantityRow->addStretch();
    auto *column = new QVBoxLayout(m_panel);
    setScaledMargins(*column, 0);
    column->addWidget(m_supportsLine);
    column->addWidget(m_treeLine);
    column->addLayout(quantityRow);
    column->addWidget(m_placed);
    column->addWidget(m_said);
    m_panel->hide();
    host.properties.insertWidget(host.properties.count() - 1, m_orient);
    host.properties.insertWidget(host.properties.count() - 1, m_panel);

    connect(m_orientButton, &QToolButton::clicked, this, [this] {
        if (const auto body = selectedBody(); !body.isEmpty())
            m_orient->open(body);
    });
    connect(m_supportsButton, &QToolButton::toggled, this, [this](bool on) {
        if (!on)
            return m_supports->stop();
        const auto body = selectedBody();
        m_supports->look(body.isEmpty() ? QStringList() : QStringList{body});
    });
    connect(m_supports, &PrintSupports::changed, this, &PrintPrep::showPanel);
    connect(autoPack, &QAction::triggered, this, &PrintPrep::pack);
    connect(m_orient, &OrientPanel::finished, this, &PrintPrep::showPanel);
    connect(m_quantity, &QSpinBox::valueChanged, this, &PrintPrep::setQuantity);
    connect(m_plates, &PlateStrip::packWanted, this, &PrintPrep::pack);
    connect(m_plates, &PlateStrip::moved, this, [this](const QString &body, int copy, double x, double y) {
        const bool moved = m_project.execute(commandText(u"move_on_plate"_s, {{u"body"_s, body}, {u"copy"_s, copy}, {u"x"_s, x}, {u"y"_s, y}}, {}));
        m_plates->say(moved ? QString() : m_project.problem());
        if (!moved)
            showPlates(); // back where it was
    });
    if (auto *bed = host.modes.find<BedLine>())
        connect(bed, &BedLine::orientWanted, this, &PrintPrep::orient);
    if (auto *exporting = host.modes.find<ExportMode>())
        connect(m_exportButton, &QToolButton::clicked, this, [this, exporting] { exporting->open(u"3mf"_s, m_printed); });

    m_later.setSingleShot(true);
    connect(&m_later, &QTimer::timeout, this, &PrintPrep::refresh);
    const auto later = [this] { m_later.start(); };
    connect(&m_project, &Project::opened, this, later);
    connect(&m_project, &Project::changed, this, later);
    connect(&m_project, &Project::bodiesChanged, this, later);
    connect(&m_project, &Project::rebuildMoved, this, later);
    connect(&m_selection, &Selection::changed, this, [this] {
        showPanel();
        if (m_supports->isOn() && isShown()) {
            const auto body = selectedBody();
            m_supports->look(body.isEmpty() ? QStringList() : QStringList{body});
        }
    });
    connect(&m_workspaces, &WorkspaceSwitch::shown, this, [this] {
        refresh();
        announce();
    });
    join(host.modes);
}

PrintPrep::~PrintPrep() {
    m_job.cancel();
    if (m_orient)
        m_orient->disconnect(this);
    delete m_bar.data(); // the window may be deleting them already
    delete m_empty.data();
    delete m_plates.data();
    delete m_panel.data();
    delete m_orient.data();
}

OrientPanel &PrintPrep::orientPanel() const { return *m_orient; }

PlateStrip &PrintPrep::plates() const { return *m_plates; }

bool PrintPrep::isShown() const { return !m_project.isClosed() && m_workspaces.workspace() == WorkspaceSwitch::Print && m_tab; }

bool PrintPrep::isOpen() const { return isShown(); }

bool PrintPrep::wantsEscape() const { return isShown() && (m_orient->isOpen() || m_supports->isOn()); }

void PrintPrep::escape() {
    if (m_orient->isOpen())
        return m_orient->close();
    m_supportsButton->setChecked(false);
}

void PrintPrep::projectStarted() {
    m_job.cancel();
    m_orient->close();
    m_supportsButton->setChecked(false);
    m_plates->say({});
    m_said->clear();
    refresh();
}

void PrintPrep::workspaceLeft() {
    m_orient->close();
    m_supportsButton->setChecked(false);
}

QString PrintPrep::selectedBody() const {
    for (const auto &item : m_selection.items())
        if (const auto id = QString::fromStdString(item.body); m_printed.contains(id))
            return id;
    return {};
}

/** Asks the core which bodies are printed and whether there is a printer, unless a rebuild runs: its end asks again. */
void PrintPrep::refresh() {
    if (m_project.isClosed()) {
        m_tab = false;
    } else if (!m_project.rebuild().isRunning) {
        const auto processes = viewOf(m_project, u"print_processes"_s);
        m_tab = processes[u"printTab"].toBool();
        m_printed.clear();
        for (const auto &value : processes[u"bodies"].toArray())
            if (value[u"process"].toString() == u"print"_s)
                m_printed << value[u"id"].toString();
        m_printer = !viewOf(m_project, u"bed_check"_s)[u"printer"].toObject().isEmpty();
        if (m_supports->isOn() && isShown()) {
            const auto body = selectedBody();
            m_supports->look(body.isEmpty() ? QStringList() : QStringList{body});
        }
    }
    const bool shown = isShown();
    if (!shown) {
        m_orient->close();
        if (m_supportsButton->isChecked())
            m_supportsButton->setChecked(false);
    }
    m_empty->setVisible(shown && m_printed.isEmpty());
    showPanel();
    showPlates();
    announce();
}

void PrintPrep::showPanel() {
    const bool shown = isShown();
    const bool any = !m_printed.isEmpty();
    const auto body = selectedBody();
    const auto noPrinter = tr("Pick a printer first: its bed and its overhang limit decide this");
    allow(*m_orientButton, shown && !body.isEmpty(), tr("Compare the ways the selected body can lie on the bed"),
          any ? tr("Select a body to print first") : tr("Mark a body as print first"));
    allow(*m_supportsButton, shown && any && m_printer, tr("Show where the bodies need supports"), any ? noPrinter : tr("Mark a body as print first"));
    allow(*m_packButton, shown && any && m_printer, tr("Lay the bodies out on plates"), any ? noPrinter : tr("Mark a body as print first"));
    allow(*m_exportButton, shown && any, tr("Export the printed bodies as 3MF, with their plates and colours"), tr("Mark a body as print first"));
    m_supportsLine->setText(m_supports->line());
    m_supportsLine->setVisible(m_supports->isOn() && !m_supports->line().isEmpty());
    m_treeLine->setText(m_supports->treeLine());
    m_treeLine->setVisible(m_supports->isOn() && !m_supports->treeLine().isEmpty());
    int quantity = 1;
    std::optional<int> placed;
    if (!body.isEmpty())
        for (const auto &value : viewOf(m_project, u"slot_map"_s)[u"bodies"].toArray())
            if (value[u"id"].toString() == body) {
                quantity = value[u"quantity"].toInt(1);
                if (const auto often = value[u"placed"]; often.isDouble())
                    placed = often.toInt();
            }
    m_shownQuantity = quantity;
    {
        const QSignalBlocker quiet(m_quantity);
        m_quantity->setMaximum(std::max(MOST_COPIES, quantity));
        m_quantity->setValue(quantity);
    }
    m_placed->setText(placed ? placedText(*placed, quantity) : QString());
    m_placed->setVisible(placed.has_value());
    m_quantity->setAccessibleDescription(m_placed->text());
    m_quantity->setEnabled(!body.isEmpty());
    m_panel->setVisible(shown && any);
}

void PrintPrep::showPlates() {
    const auto plates = isShown() ? viewOf(m_project, u"print_plates"_s) : QJsonObject();
    if (!plates[u"packed"].toBool()) {
        m_plates->hide();
        return;
    }
    const auto volume = viewOf(m_project, u"bed_check"_s)[u"printer"][u"buildVolume"].toObject();
    QHash<QString, QColor> colours;
    for (const auto &value : viewOf(m_project, u"slot_map"_s)[u"bodies"].toArray())
        colours.insert(value[u"id"].toString(), QColor(value[u"colour"].toString()));
    m_plates->showPlates(plates, QSizeF(volume[u"x"].toDouble(), volume[u"y"].toDouble()), colours);
}

QString PrintPrep::supportsText() const { return m_supportsLine->isHidden() ? QString() : m_supportsLine->text(); } // also when a narrow window folds the panel away

void PrintPrep::orient(const QString &body) {
    m_workspaces.go(WorkspaceSwitch::Print);
    refresh();
    if (!isShown() || !m_printed.contains(body))
        return;
    m_selection.set({render::Item{.body = body.toStdString(), .kind = render::Kind::body, .number = 0}});
    m_orient->open(body);
}

void PrintPrep::pack() {
    if (!isShown())
        return;
    QString reason;
    auto apart = m_project.queryApart(u"print_pack"_s, "{}", &reason);
    if (!apart) {
        m_said->setText(reason);
        return;
    }
    m_said->setText(tr("Packing the plates…"));
    m_packButton->setEnabled(false);
    m_job.start({.apart = std::move(apart)});
}

/** Keeps what the core packed as the plates, one step of undo; or says why there is nothing. */
void PrintPrep::packed(const std::optional<QByteArray> &text) {
    const auto json = text ? QJsonDocument::fromJson(*text).object() : QJsonObject();
    m_said->clear();
    if (json.contains(u"packing"_s)) {
        if (!m_project.execute(commandText(u"set_plates"_s, {{u"packing"_s, json[u"packing"]}}, {})))
            m_said->setText(m_project.problem());
    } else {
        m_said->setText(json[u"message"].toString());
    }
    m_plates->say({});
    showPanel();
    showPlates();
}

void PrintPrep::setQuantity(int quantity) {
    const auto body = selectedBody();
    if (body.isEmpty() || quantity == m_shownQuantity)
        return;
    if (m_project.execute(commandText(u"set_quantity"_s, {{u"body"_s, body}, {u"quantity"_s, quantity}}, {}))) {
        m_said->clear();
        showPanel();
        return;
    }
    m_said->setText(m_project.problem());
    const QSignalBlocker quiet(m_quantity);
    m_quantity->setValue(m_shownQuantity);
}
