#include "bed_line.h"

#include "click_label.h"
#include "interface_scale.h"
#include "printer_dialog.h"
#include "printer_profiles.h"
#include "project.h"
#include "project_types.h"
#include "screen_part.h"
#include "selection.h"
#include "theme.h"
#include "tool_register.h"
#include "viewport.h"
#include "workspace_tabs.h"

#include "renderer.h"
#include "translations.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QPushButton>

#include <utility>

namespace {

const QString SPLIT = QStringLiteral("split");
const QString PRINTER_ENTRY = QStringLiteral("bed-printer");

/** The excess on one side of the bed, such as "44 mm too wide". */
QString excessText(const QJsonObject &over) {
    const auto by = PrinterProfiles::number(over[QLatin1String("by")].toDouble());
    const auto axis = over[QLatin1String("axis")].toString();
    if (axis == QLatin1String("x"))
        return BedLine::tr("%1 mm too wide").arg(by);
    if (axis == QLatin1String("y"))
        return BedLine::tr("%1 mm too deep").arg(by);
    return BedLine::tr("%1 mm too tall").arg(by);
}

} // namespace

BedLine::BedLine(const ModeHost &host)
    : m_project(host.project), m_settings(host.settings), m_selection(host.selection), m_tools(host.tools), m_viewport(host.viewport),
      m_types(host.types), m_workspaces(host.workspaces), m_part(new QWidget), m_sign(new QLabel), m_line(new ClickLabel(ShortLabel::Asks)),
      m_split(new QPushButton(tr("Split for printing"))), m_orient(new QPushButton(tr("Orient"))) {
    setParent(&host.owner);
    nameScreenPart(*m_part, QLatin1StringView("SCR-SHELL-04.E5"), tr("Printer and bed check"));
    m_sign->setObjectName(QStringLiteral("bedSign"));
    m_line->setObjectName(QStringLiteral("bedCheck"));
    showsWordsFrom(*m_line, WordsFrom::core);
    m_line->setUse(tr("Choose the printer"));
    m_line->setMinimumWidth(1); // with very large letters it gives way, as the message does, before the window has to be wider
    m_split->setObjectName(QStringLiteral("bedSplit"));
    m_orient->setObjectName(QStringLiteral("bedOrient"));
    m_orient->setEnabled(false);
    m_orient->setToolTip(tr("Comes in a later version"));
    for (auto *button : {m_split, m_orient}) {
        button->setFlat(true);
        button->setAutoDefault(false);
        button->setFocusPolicy(Qt::TabFocus);
    }
    auto *line = new QFrame;
    line->setFrameShape(QFrame::VLine);
    line->setFrameShadow(QFrame::Sunken);
    auto *layout = new QHBoxLayout(m_part);
    setScaledMargins(*layout, 0);
    setScaledSpacing(*layout, 4);
    layout->addWidget(line);
    layout->addWidget(m_sign);
    layout->addWidget(m_line);
    layout->addWidget(m_split);
    layout->addWidget(m_orient);
    m_part->hide();

    connect(m_line, &ClickLabel::used, this, &BedLine::choosePrinter);
    connect(m_split, &QPushButton::clicked, this, [this] {
        if (m_unfit.isEmpty() || !m_tools.isBuilt(SPLIT))
            return;
        m_selection.set({render::Item{.body = m_unfit.first().toStdString(), .kind = render::Kind::body, .number = 0}});
        m_tools.start(SPLIT);
    });
    m_later.setSingleShot(true);
    connect(&m_later, &QTimer::timeout, this, &BedLine::check);
    const auto later = [this] { m_later.start(); };
    connect(&m_project, &Project::opened, this, later);
    connect(&m_project, &Project::changed, this, later);
    connect(&m_project, &Project::bodiesChanged, this, later);
    connect(&m_project, &Project::rebuildMoved, this, later);
    connect(&m_tools, &ToolRegister::changed, this, &BedLine::showPart);
    connect(&m_workspaces, &WorkspaceSwitch::shown, this, &BedLine::showPart);
    m_viewport.addLayer(*this, Rank::BedCheck);
    join(host.modes);
}

BedLine::~BedLine() { delete m_part.data(); } // when the status bar did not take it, or still has it while the frame goes

void BedLine::projectStarted() { check(); }

QList<SearchEntry> BedLine::searchEntries() const {
    if (m_project.isClosed() || m_project.usedType(m_types.profiles()) != QLatin1String("print3d"))
        return {};
    return {SearchEntry{.id = PRINTER_ENTRY,
                        .name = tr("Printer"),
                        .line = tr("Choose the printer and its clearances"),
                        .otherNames = {tr("Bed"), tr("Clearances"), tr("3D printer")},
                        .key = {},
                        .place = {},
                        .picture = {},
                        .reason = {}}};
}

bool BedLine::useEntry(const QString &id) {
    if (id != PRINTER_ENTRY)
        return false;
    choosePrinter();
    return true;
}

void BedLine::choosePrinter() {
    PrinterDialog dialog(m_project, m_settings, m_viewport.window());
    dialog.exec();
    check();
}

QString BedLine::text() const { return m_line->text(); }

/** Asks the core what fits, unless a rebuild runs: then the bodies are not those of the model yet, and its end asks again. */
void BedLine::check() {
    if (m_project.isClosed() || m_project.rebuild().isRunning)
        return showPart();
    const auto view = m_project.query(QStringLiteral("bed_check"));
    const auto json = view ? QJsonDocument::fromJson(*view).object() : QJsonObject();
    const auto printer = json[QLatin1String("printer")].toObject();
    QStringList unfit;
    QString said;
    for (const auto &value : json[QLatin1String("bodies")].toArray()) {
        const auto body = value.toObject();
        if (body[QLatin1String("fits")].toBool())
            continue;
        unfit << body[QLatin1String("id")].toString();
        if (unfit.size() > 1)
            continue;
        QStringList excess;
        for (const auto &over : body[QLatin1String("over")].toArray())
            excess << excessText(over.toObject());
        said = tr("%1 is %2").arg(body[QLatin1String("name")].toString(), excess.join(tr(" and ")));
        if (body[QLatin1String("fitsIfTurned")].toBool())
            said += tr(" · fits if turned");
    }
    if (unfit.size() > 1)
        said += tr(" · %n more do not fit", nullptr, int(unfit.size() - 1));

    auto colours = m_part->palette();
    if (printer.isEmpty()) {
        m_sign->clear();
        m_line->showText(json[QLatin1String("message")].toString(tr("Pick a printer to check the bed")));
    } else if (unfit.isEmpty()) {
        const auto bed = printer[QLatin1String("buildVolume")].toObject();
        m_sign->setText(QStringLiteral("✓"));
        m_line->showText(tr("fits the %1 (%2 × %3)")
                             .arg(printer[QLatin1String("name")].toString(), PrinterProfiles::number(bed[QLatin1String("x")].toDouble()),
                                  PrinterProfiles::number(bed[QLatin1String("y")].toDouble())));
        colours.setColor(QPalette::WindowText, rightColour(colours));
    } else {
        m_sign->setText(QStringLiteral("⚠"));
        m_line->showText(said);
        colours.setColor(QPalette::WindowText, wrongColour(colours));
    }
    m_sign->setPalette(colours);
    m_line->setPalette(colours);
    m_line->setAccessibleName(m_line->text());
    if (std::exchange(m_unfit, unfit) != m_unfit)
        m_viewport.update();
    showPart();
}

/** The line is there in projects based on 3D printing, on the Model and the Print tab; the actions with a body that does not fit. */
void BedLine::showPart() {
    const auto tab = m_workspaces.workspace();
    const bool shown = !m_project.isClosed() && m_project.usedType(m_types.profiles()) == QLatin1String("print3d") &&
                       (tab == WorkspaceSwitch::Model || tab == WorkspaceSwitch::Print);
    m_part->setVisible(shown);
    m_split->setVisible(!m_unfit.isEmpty());
    m_orient->setVisible(!m_unfit.isEmpty());
    m_split->setEnabled(m_tools.isBuilt(SPLIT));
    m_split->setToolTip(m_tools.isBuilt(SPLIT) ? tr("Cut the body into pieces that fit") : tr("Comes in a later version"));
    setShown(shown);
}

void BedLine::draw(render::View &view, const ViewColours &colours) {
    const auto &red = colours.ghostFailed;
    for (const auto &id : std::as_const(m_unfit))
        if (const auto found = m_viewport.scene().bodies().find(id.toStdString()); found != m_viewport.scene().bodies().end())
            view.layers.push_back({.body = found->second,
                                   .fill = {},
                                   .line = render::Colour{red.redF(), red.greenF(), red.blueF(), 1},
                                   .width = 3,
                                   .over = true});
}
