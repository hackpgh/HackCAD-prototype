#include "mill_work.h"

#include "bit_library.h"
#include "board_mill_box.h"
#include "board_mode.h"
#include "board_page.h"
#include "board_panel.h"
#include "board_paper.h"
#include "board_source.h"
#include "board_work.h"
#include "cam_mode.h"
#include "isolation_panel.h"
#include "job_overview.h"
#include "machine_library.h"
#include "project.h"
#include "promote_dialog.h"
#include "sketch_command.h"
#include "workspace_tabs.h"

#include <utility>

using namespace Qt::StringLiterals;

MillWork::MillWork(const ModeHost &host, BoardMode &boards, CamMode &cam)
    : QObject(&host.owner), m_host(host), m_boards(boards), m_cam(cam), m_reader(host.project, u"mill_board"_s, [this](const QJsonObject &answer) { take(answer); }) {
    setObjectName(u"millWork"_s);
    connect(&boards, &BoardMode::boardRead, this, &MillWork::read);
    connect(&cam.machines(), &MachineLibrary::changed, this, [this] {
        givePads();
        if (m_boards.isShown())
            read();
    });
    connect(&cam.machines(), &MachineLibrary::lookedUp, this, &MillWork::carryOn);
    connect(&cam.bits(), &BitLibrary::read, this, &MillWork::carryOn);
    connect(&box(), &BoardMillBox::millWanted, this, &MillWork::mill);
    connect(&box(), &BoardMillBox::finerWanted, this, [this] { m_cam.openJob(m_read["job"_L1].toString()); });
    connect(&box(), &BoardMillBox::placeWanted, &boards.page().paper(), &BoardPaper::showPlace);
    connect(&boards, &BoardMode::promoting, this, &MillWork::equip);
    givePads();
    joinSource(cam.overview().source());
    joinSource(cam.boards().isolation().source());
}

void MillWork::joinSource(const BoardSource &source) {
    connect(&source, &BoardSource::boardWanted, this, &MillWork::goToBoard);
    connect(&source, &BoardSource::otherWanted, this, &MillWork::bringUp);
    connect(&source, &BoardSource::updateWanted, this, [this, &source](const QString &job) { bringUp(job, source.layout()); });
}

/** Gives the board the pads of a jumper as the machine for circuit boards drills them; the usual ones while none or several are marked. */
// trace: R-ELEC-018.C1
void MillWork::givePads() {
    QList<QJsonObject> marked;
    for (const auto &machine : m_cam.machines().machines())
        if (machine.read["circuitBoards"_L1].toBool())
            marked << machine.read;
    QJsonObject pads;
    if (marked.size() == 1)
        for (const auto &[name, field] : {std::pair(u"drill"_s, "jumperHole"_L1), std::pair(u"size"_s, "jumperPad"_L1)})
            if (const auto value = marked.first()[field]; value.isDouble())
                pads[name] = value;
    m_boards.setJumperPads(pads);
}

/** Gives the dialog Promote the machines and the bits, now and when they have been read again. */
// trace: R-ELEC-017.C4, DLG-ELEC-02.E3
void MillWork::equip(PromoteDialog &dialog) {
    auto &machines = m_cam.machines();
    auto &bits = m_cam.bits();
    const auto giveMachines = [&machines, &dialog] { dialog.showMachines(machines.machines()); };
    const auto giveBits = [&bits, &dialog] { dialog.showBits(bits.bits()); };
    connect(&machines, &MachineLibrary::changed, &dialog, giveMachines);
    connect(&bits, &BitLibrary::read, &dialog, giveBits);
    giveMachines();
    giveBits();
    machines.readAgain();
    if (!bits.isReading())
        bits.readAgain();
}

BoardMillBox &MillWork::box() const { return m_boards.panel().milling(); }

/** Asks how the board that is shown stands to its job. */
// trace: R-ELEC-016.C7, C8
void MillWork::read() {
    if (m_boards.layout().isEmpty())
        return;
    if (m_layout != m_boards.layout()) {
        m_layout = m_boards.layout();
        m_job.clear();
        m_read = {};
        m_wish.reset();
        box().showRead({});
        m_boards.page().paper().setGaps({});
        m_cam.machines().readAgain(); // the CAM tab may not have been open yet
    }
    box().clearRefusal();
    QJsonArray machines;
    for (const auto &machine : m_cam.machines().machines())
        machines.append(machine.read);
    QJsonObject args{{u"layout"_s, m_layout}, {u"machines"_s, machines}};
    if (!m_job.isEmpty())
        args.insert(u"job"_s, m_job);
    m_reader.read(args);
}

void MillWork::take(const QJsonObject &answer) {
    if (answer.contains("stopped"_L1) || m_layout != m_boards.layout())
        return;
    m_read = answer.contains("state"_L1) ? answer : QJsonObject(); // without one it is no board to mill
    box().showRead(m_read);
    QList<BoardPaper::Gap> gaps;
    for (const auto &one : m_read["gaps"_L1].toArray())
        gaps << BoardPaper::Gap{.at = QPointF(one["at"_L1]["x"_L1].toDouble(), one["at"_L1]["y"_L1].toDouble()), .text = one["text"_L1].toString()};
    m_boards.page().paper().setGaps(gaps);
    carryOn();
}

// trace: R-ELEC-016.C4, SCR-ELEC-02.E17
void MillWork::mill(bool isOpenFine) {
    m_wish = Wish{.isOpenFine = isOpenFine};
    box().setBusy(true);
    if (!m_cam.bits().isReading() && m_cam.bits().bits().isEmpty())
        m_cam.bits().readAgain();
    carryOn();
}

/** Does what was clicked once the board, its job, the machines and the bits are read. */
void MillWork::carryOn() {
    if (!m_wish || m_boards.isReading() || m_reader.isRunning() || m_cam.machines().isReading() || m_cam.bits().isReading())
        return;
    send();
    m_wish.reset();
    box().setBusy(false);
}

// trace: R-ELEC-016.C4, C6, C9, R-CAM-038.C1, C2, C3
void MillWork::send() {
    const auto state = m_read["state"_L1].toString();
    if (state.isEmpty()) // there is no board any more
        return;
    if (state == "current"_L1)
        return m_cam.openJob(m_read["job"_L1].toString());
    const bool isNew = state == "none"_L1;
    QJsonObject args{{u"layout"_s, m_layout}};
    if (m_wish->isOpenFine)
        args.insert(u"openConnections"_s, true);
    if (!isNew) {
        args.insert(u"job"_s, m_read["job"_L1]);
        if (m_read.contains("anew"_L1)) // the panel says so
            args.insert(u"again"_s, true);
    }
    const auto machine = m_read["machine"_L1]["id"_L1].toString(); // of the job, or the one that is marked
    const bool isDone = execute(isNew ? u"mill_board"_s : u"update_board_job"_s, args, machine.isEmpty() ? box().machine() : machine);
    if (isDone) {
        m_job.clear();
        return m_cam.openJob(args["job"_L1].toString());
    }
    box().refuse(m_host.project.problem());
    if (m_read["errors"_L1].toInt() > 0)
        m_boards.check(); // lists them
}

/** From the CAM tab: what has to be asked is asked on the board. */
// trace: R-ELEC-016.C9, R-CAM-038.C4, C6
void MillWork::bringUp(const QString &job, const QString &layout) {
    const auto *known = m_cam.jobNamed(job);
    if (!known || layout.isEmpty())
        return;
    if (execute(u"update_board_job"_s, {{u"job"_s, job}, {u"layout"_s, layout}}, known->machine))
        return;
    const auto problem = m_host.project.problem();
    goToBoard(layout);
    m_job = job;
    read();
    box().refuse(problem);
}

/** Sends a command with the bits that there are and the machine, where it has to know them. Without a machine the core asks for one. */
bool MillWork::execute(const QString &type, QJsonObject args, const QString &machine) {
    QJsonObject job{{u"bits"_s, m_cam.bits().bits()}};
    const auto *known = m_cam.machines().find(machine);
    if (known)
        if (const auto travel = known->read["travel"_L1]; travel["x"_L1].isDouble() && travel["y"_L1].isDouble())
            job.insert(u"travel"_s, QJsonObject{{u"x"_s, travel["x"_L1]}, {u"y"_s, travel["y"_L1]}});
    if (type == "update_board_job"_L1) {
        for (const auto &key : job.keys())
            args.insert(key, job[key]);
    } else if (known) {
        job.insert(u"machine"_s, QJsonObject{{u"id"_s, known->id}, {u"name"_s, known->name}});
        args.insert(u"job"_s, job);
    }
    return m_host.project.execute(commandText(type, args, newId()));
}

void MillWork::goToBoard(const QString &layout) {
    m_host.workspaces.go(WorkspaceSwitch::Model);
    m_boards.open(layout);
}
