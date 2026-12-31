#include "setup_work.h"

#include "project.h"
#include "screen_part.h"
#include "setup_panel.h"
#include "setup_sheet_dialog.h"
#include "turn_layer.h"
#include "viewport.h"

#include <QBoxLayout>
#include <QJsonArray>

using namespace Qt::StringLiterals;

SetupWork::SetupWork(const ModeHost &host, QObject *parent)
    : QObject(parent), m_host(host), m_panel(new SetupPanel(host.project)), m_layer(new TurnLayer(host.viewport, host.workspaces, this)), m_askFile(&FileSaving::askSystemForDrawing),
      m_turns(host.project, u"setup_turn"_s,
              [this](const QJsonObject &turn) {
                  if (!m_isOpen)
                      return;
                  m_panel->showTurn(turn);
                  m_layer->showTurn(TurnPicture::from(turn));
              }),
      m_exports(host.project, u"side_export"_s, [this](const QJsonObject &made) { save(made); }) {
    nameScreenPart(*m_panel, "DLG-CAM-02"_L1, tr("Add setup"));
    m_panel->hide();
    host.properties.insertWidget(host.properties.count() - 1, m_panel);
    connect(m_panel, &SetupPanel::edited, this, &SetupWork::ask);
    connect(m_panel, &SetupPanel::replayWanted, m_layer, &TurnLayer::replay);
    connect(m_panel, &SetupPanel::cancelled, this, &SetupWork::cancelled);
    connect(m_panel, &SetupPanel::accepted, this, [this] {
        if (!m_panel->isTouched())
            emit cancelled(); // nothing to save
        else
            emit wanted(m_panel->setup().isEmpty() ? u"add_setup"_s : u"change_setup"_s, m_panel->arguments());
    });
}

SetupWork::~SetupWork() { delete m_panel.data(); } // the window may be deleting it already

void SetupWork::open(const CamJob &job, const CamSetup *setup, const QJsonObject &machine) {
    QJsonObject travel;
    const auto read = machine["travel"_L1].toObject();
    if (read["x"_L1].isDouble() && read["y"_L1].isDouble())
        travel = {{u"x"_s, read["x"_L1]}, {u"y"_s, read["y"_L1]}};
    m_isOpen = true;
    m_layer->showTurn({});
    m_panel->setStill(m_layer->wantsNoMotion());
    if (setup)
        m_panel->edit(job, *setup, travel);
    else
        m_panel->begin(job, travel);
}

SetupPanel &SetupWork::panel() const { return *m_panel; }

void SetupWork::close() {
    m_isOpen = false;
    m_turns.cancel();
    m_layer->showTurn({});
}

void SetupWork::ask() {
    if (m_isOpen)
        m_turns.read(m_panel->question());
}

void SetupWork::show(bool isShown) {
    if (m_panel)
        m_panel->setVisible(isShown && m_isOpen);
}

// trace: R-CAM-019.C1
void SetupWork::exportSide(const CamJob &job, const CamSetup &setup, const QString &format) {
    m_part = tr("%1 %2").arg(job.name, setup.name);
    m_format = format;
    if (!m_exports.read({{u"job"_s, job.id}, {u"setup"_s, setup.id}, {u"format"_s, format}}))
        emit said(tr("The model is still being worked out. Export the side when it is done."));
}

// trace: R-CAM-019.C4, C5
void SetupWork::save(const QJsonObject &made) {
    const auto text = made["text"_L1].toString();
    if (made.contains("stopped"_L1))
        return;
    if (text.isEmpty()) {
        const auto why = made["refused"_L1].toString();
        emit said(why.isEmpty() ? tr("The side could not be exported") : why);
        return;
    }
    const auto saved = FileSaving::save(*m_host.viewport.window(), m_host.project, m_host.settings, m_askFile, m_part, [&text] { return text.toUtf8(); }, m_format);
    if (!saved.problem.isEmpty()) {
        emit said(saved.problem);
        return;
    }
    if (saved.path.isEmpty())
        return;
    QStringList notes;
    for (const auto &note : made["notes"_L1].toArray())
        notes << note.toString();
    emit said(notes.join(u' '));
}

// trace: SCR-CAM-04.I1
void SetupWork::showSheet(const CamJob &job) {
    delete m_sheet.data();
    m_sheet = new SetupSheetDialog(job, m_host.project.name(), m_host.viewport.window());
    m_sheet->setAttribute(Qt::WA_DeleteOnClose);
    m_sheet->open();
}
