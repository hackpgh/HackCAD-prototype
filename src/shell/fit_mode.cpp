#include "fit_mode.h"

#include "project.h"
#include "selection.h"
#include "region_pick.h"
#include "sketch_command.h"
#include "tool_register.h"
#include "viewport.h"

#include <QBoxLayout>
#include <QDate>
#include <QJsonArray>
#include <QJsonDocument>
#include <QList>

#include <cmath>
#include <optional>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

/** How far apart the test pieces are (R-FEAT-025 C2): 0.05 mm. */
constexpr double STEP = 0.05;

} // namespace

FitMode::FitMode(const ModeHost &host) : ModelOperationMode(host), m_panel(new FitPanel(host.properties.parentWidget())) {
    setUp(u"fits"_s, *m_panel, host);
    connect(m_panel, &FitPanel::accepted, this, [this] { commit(); });
    connect(m_panel, &FitPanel::cancelled, this, [this] { m_tools.endActive(); });
    connect(m_panel, &FitPanel::edited, this, [this] {
        m_saved.clear();
        show();
    });
    connect(m_panel, &FitPanel::fitted, this, [this](double gap) { save(gap); });
    // The view `fit` reads the bodies: after a save it is read again once the rebuild has ended.
    const auto readAgain = [this] {
        if (!isOn() || m_project.rebuild().isRunning)
            return;
        if (m_savedGap) {
            const auto uses = fitView()[u"uses"_s].toInt();
            const auto places = uses == 1 ? tr("1 place updated") : tr("%1 places updated").arg(uses); // no translations: no %n
            m_saved = tr("Saved %1 mm · %2").arg(QString::number(*std::exchange(m_savedGap, std::nullopt), 'g', 6), places);
        }
        refresh();
    };
    connect(&m_project, &Project::bodiesChanged, this, readAgain);
    connect(&m_project, &Project::rebuildMoved, this, readAgain); // a save that changes no body
    join(host.modes);
}

FitMode::~FitMode() = default;

void FitMode::begin() {
    m_panel->reset();
    m_body.clear();
    m_part.clear();
    m_saved.clear();
    m_savedGap.reset();
    m_panel->nameParts(true);
    m_panel->show();
    for (const auto &item : m_selection.items()) // a body selected first, or the body of a face
        if (item.kind == render::Kind::body || item.kind == render::Kind::face)
            useBody(QString::fromStdString(item.body));
    show();
}

void FitMode::forget() {
    m_panel->nameParts(false);
    m_body.clear();
    m_part.clear();
}

void FitMode::useBody(const QString &body) {
    m_body = body;
    m_part = partOf(body);
    m_saved.clear();
}

bool FitMode::click(const QPointF &at) {
    if (!isOn())
        return false;
    if (const auto hit = faceAt(m_viewport, at))
        useBody(QString::fromStdString(hit->item.body));
    show();
    return true;
}

/** The view `fit` of the part that goes in and the fit chosen; empty while there is no part or it cannot be read. */
QJsonObject FitMode::fitView() const {
    if (m_body.isEmpty())
        return {};
    const QJsonObject args{{u"holds"_s, m_body}, {u"fit"_s, m_panel->fit()}, {u"part"_s, m_part}};
    const auto text = m_project.query(u"fit"_s, QJsonDocument(args).toJson(QJsonDocument::Compact));
    if (!text)
        return {};
    const auto view = QJsonDocument::fromJson(*text).object();
    return view[u"problem"_s].toString().isEmpty() ? view : QJsonObject{};
}

/**
 * The sizes of "Which one fitted?" (E6): the gaps of the test pieces made last for this part and fit, in the order they were made;
 * while there are none, the five around the gap in use.
 */
QList<double> FitMode::testSizes(const QJsonObject &fit) const {
    QList<double> made;
    for (const auto &part : m_project.parts()) {
        QList<double> ofPart;
        for (const auto &feature : part.features) {
            if (feature.type != u"fit_piece"_s)
                continue;
            const auto text = m_project.query(u"step_settings"_s, QJsonDocument(QJsonObject{{u"feature"_s, feature.id}}).toJson());
            const auto settings = text ? QJsonDocument::fromJson(*text).object()[u"settings"_s].toObject() : QJsonObject{};
            if (settings[u"holds"_s].toString() == m_body && settings[u"fit"_s].toString() == m_panel->fit())
                ofPart.append(settings[u"gap"_s].toDouble());
        }
        if (!ofPart.isEmpty())
            made = ofPart; // the parts come in the order they were made: the last one wins
    }
    if (!made.isEmpty())
        return made;
    const double gap = fit[u"gap"_s].toDouble();
    const bool press = fit[u"fit"_s].toString() == u"press"_s;
    QList<double> around;
    for (int i = 0; i < 5; ++i)
        around.append(std::round((press ? gap - STEP * (i - 2) : gap + STEP * (i - 2)) * 1000) / 1000);
    return around;
}

/** Keeps the gap that fitted best for this printer, dated today (R-FEAT-025 C4), and says how many places follow. */
void FitMode::save(double gap) {
    const QJsonObject args{{u"fit"_s, m_panel->fit()},
                           {u"gap"_s, gap},
                           {u"date"_s, QDate::currentDate().toString(Qt::ISODate)},
                           {u"scope"_s, u"printer"_s}};
    if (!m_project.execute(commandText(u"save_fit"_s, args, {}))) {
        m_panel->refuse(m_project.problem());
        return;
    }
    m_savedGap = gap; // said once the rebuild has ended, with the number of places
    m_saved.clear();
    refresh();
}

/** Shows the part, the fit and the test sizes as they are now. */
void FitMode::refresh() {
    const auto view = fitView();
    m_panel->showFit(view);
    m_panel->setTestSizes(view.isEmpty() ? QList<double>{} : testSizes(view));
    announce();
}

void FitMode::show() {
    if (!isOn())
        return;
    refresh();
    if (openOver(!m_body.isEmpty()))
        m_panel->enter();
    announce();
    m_viewport.update();
}

void FitMode::draw(render::View &, const ViewColours &) {}

std::optional<QString> FitMode::hint() const {
    if (!isOn())
        return {};
    if (!m_saved.isEmpty())
        return m_saved;
    if (m_body.isEmpty())
        return tr("Click the part that goes in");
    return tr("Choose the fit · Test fit makes five pieces to print · pick the one that fitted");
}

bool FitMode::hintIsNeeded() const { return isOn() && (m_body.isEmpty() || !m_saved.isEmpty()); }

bool FitMode::readFields() { return true; }

/** add_fit_test while a part is picked. No ghost: `why` is null for the preview, and the pieces are a part of their own. */
std::optional<ModelOperationMode::Command> FitMode::command(QString *why) const {
    if (!why)
        return std::nullopt;
    if (m_body.isEmpty()) {
        *why = tr("Click the part that goes in");
        return std::nullopt;
    }
    return Command{.type = u"add_fit_test"_s, .args = QJsonObject{{u"part"_s, m_part}, {u"holds"_s, m_body}, {u"fit"_s, m_panel->fit()}}};
}

void FitMode::refuse(const QString &reason) { m_panel->refuse(reason); }

/** A1: what was made, and how to go on. */
QString FitMode::saying(const QString &) const {
    return tr("Test fit added: five pieces as a part of their own · print them, then pick the one that fitted");
}
