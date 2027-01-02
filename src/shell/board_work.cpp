#include "board_work.h"

#include "board_import_panel.h"
#include "drawing_drop.h"
#include "gap_layer.h"
#include "height_choice.h"
#include "isolation_panel.h"
#include "project.h"
#include "screen_part.h"

#include <QBoxLayout>

#include <algorithm>

using namespace Qt::StringLiterals;

BoardWork::BoardWork(const ModeHost &host, QObject *parent)
    : QObject(parent), m_import(new BoardImportPanel(host.project)), m_isolation(new IsolationPanel(host.project)), m_gaps(new GapLayer(host.viewport, this)), m_heights(new HeightWork(host, this)),
      m_files(host.project, u"board_import"_s,
              [this](const QJsonObject &read) {
                  if (isImporting())
                      m_import->showRead(read);
              }),
      m_isolations(host.project, u"board_milling"_s, [this](const QJsonObject &read) {
          if (m_open != Panel::Isolation || read.contains("stopped"_L1))
              return;
          QStringList drills;
          for (const auto &one : read["drills"_L1].toArray())
              drills << one["text"_L1].toString();
          const auto all = read["isolations"_L1].toArray();
          const auto found = std::ranges::find_if(all, [this](const QJsonValue &one) { return one["operation"_L1].toString() == m_isolation->operation(); });
          m_isolation->showIsolation(found == all.end() ? QJsonObject() : (*found).toObject(), drills);
          m_isolation->showLeft(read["left"_L1].toArray());
      }) {
    nameScreenPart(*m_import, "DLG-CAM-07"_L1, tr("Import copper layers"));
    m_isolation->setObjectName(u"isolationPanel"_s);
    m_isolation->setAccessibleName(tr("Isolation"));
    for (QWidget *panel : {static_cast<QWidget *>(m_import.data()), static_cast<QWidget *>(m_isolation.data())}) {
        panel->hide();
        host.properties.insertWidget(host.properties.count() - 1, panel, 1);
    }
    m_import->setAskFile([&project = host.project, &settings = host.settings, &viewport = host.viewport] { return askForDrawing(project, settings, viewport); });
    connect(m_import, &ToolPanel::edited, this, [this] { ask(m_bits); });
    connect(m_import, &ToolPanel::accepted, this, [this] { emit wanted(u"import_board"_s, m_import->arguments(m_bits)); });
    connect(m_isolation, &IsolationPanel::changeWanted, this, [this](const QJsonObject &args) { emit wanted(u"change_operation"_s, args); });
    connect(m_heights, &HeightWork::wanted, this, &BoardWork::wanted);
    connect(m_heights, &HeightWork::mapRead, m_isolation, &IsolationPanel::showHeights);
    connect(&m_isolation->heights(), &HeightChoice::switched, m_heights, &HeightWork::turn);
    connect(&m_isolation->heights(), &HeightChoice::opened, m_heights, &HeightWork::openDialog);
    connect(m_isolation, &IsolationPanel::otherBitWanted, this, &BoardWork::libraryWanted);
    connect(m_isolation, &IsolationPanel::gapsChanged, this, &BoardWork::showGaps);
    connect(m_isolation, &IsolationPanel::placeChosen, m_gaps, &GapLayer::lookAt);
    connect(m_isolation, &IsolationPanel::gapChosen, this, [this](int gap) {
        showGaps();
        if (gap >= 0 && gap < m_isolation->gaps().size())
            m_gaps->lookAt(m_isolation->gaps()[gap]);
    });
    for (auto *panel : {static_cast<ToolPanel *>(m_import.data()), static_cast<ToolPanel *>(m_isolation.data())})
        connect(panel, &ToolPanel::cancelled, this, &BoardWork::cancelled);
}

BoardWork::~BoardWork() { // the window may be deleting them already
    delete m_import.data();
    delete m_isolation.data();
}

bool BoardWork::isFor(const CamOperation &operation) { return operation.type == "isolation"_L1; }

QString BoardWork::firstIsolation(const CamJob &job) {
    for (const auto &setup : job.setups)
        for (const auto &operation : setup.operations)
            if (isFor(operation))
                return operation.id;
    return {};
}

void BoardWork::openImport(const QList<CamMachine> &machines, const QString &machine) {
    m_open = Panel::Import;
    m_import->begin(machines, machine);
}

void BoardWork::open(const QString &job, const QString &operation, const QJsonObject &machine) {
    m_open = Panel::Isolation;
    m_job = job;
    m_isolation->begin(operation);
    m_isolation->setMachine(machine);
    m_heights->begin(machine);
}

void BoardWork::close() {
    m_open = Panel::Nothing;
    m_files.cancel();
    m_isolations.cancel();
    m_gaps->show({}, -1);
    m_heights->close();
}

QString BoardWork::operation() const { return m_open == Panel::Isolation ? m_isolation->operation() : QString(); }

bool BoardWork::canStay(const CamJob *job) const {
    return m_open != Panel::Isolation || (job && job->id == m_job && operationOf(*job, m_isolation->operation()));
}

void BoardWork::ask(const QJsonArray &bits) {
    m_bits = bits;
    if (isImporting())
        m_files.read(m_import->question());
    else if (isOpen()) {
        m_isolations.read({{u"job"_s, m_job}, {u"bits"_s, bits}});
        m_heights->ask();
    }
}

void BoardWork::showJob(const CamJob &job) {
    m_isolation->showSource(job);
    if (const auto *known = m_open == Panel::Isolation ? operationOf(job, m_isolation->operation()) : nullptr) {
        m_isolation->showOperation(*known);
        for (const auto &setup : job.setups)
            if (std::ranges::any_of(setup.operations, [known](const CamOperation &one) { return one.id == known->id; }))
                m_heights->setSetup(setup.id);
    }
}

void BoardWork::show(bool isShown) {
    if (!m_import || !m_isolation)
        return;
    m_import->setVisible(isShown && isImporting());
    m_isolation->setVisible(isShown && m_open == Panel::Isolation);
}

void BoardWork::showGaps() { m_gaps->show(m_open == Panel::Isolation ? m_isolation->gaps() : QList<CopperGap>(), m_isolation->gap()); }

void BoardWork::setBit(const QJsonObject &bit) {
    if (m_open == Panel::Isolation)
        m_isolation->setBit(bit);
}

void BoardWork::refuse(const QString &reason) {
    if (isImporting())
        m_import->refuse(reason);
    else if (!m_heights->refuse(reason) && isOpen())
        m_isolation->refuse(reason);
}

QString BoardWork::hint() const {
    if (isImporting())
        return tr("Choose the files of the copper, the holes and the outline");
    return m_isolation->gaps().isEmpty() ? tr("The bit goes around all copper. Test the nets with a meter before you put power on the board")
                                         : tr("Choose a narrow gap in the list to see it, or take a finer bit");
}
