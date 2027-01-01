/**
 * @file
 * The part of BoardMode for the boards that are linked from KiCad: it asks for their file, tells how it stands, and says instead of
 * editing that the board is only looked at (SCR-ELEC-04, R-ELEC-020 to R-ELEC-022).
 */
#include "board_mode.h"

#include "add_board_dialog.h"
#include "board_paper.h"
#include "board_words.h"
#include "link_texts.h"
#include "model_tree.h"
#include "project.h"
#include "project_files.h"
#include "rebuild_state.h"
#include "sketch_part.h"
#include "tool_register.h"
#include "viewport.h"

#include <QBoxLayout>
#include <QFileDialog>
#include <QFileInfo>
#include <QPointF>

#include <algorithm>
#include <optional>

using namespace Qt::StringLiterals;

void BoardMode::joinLinks() {
    if (!m_askFile)
        m_askFile = [this] { return askKicadFile(); };
    connect(m_links, &LinkedBoards::changed, this, &BoardMode::showLinks);
    connect(&m_host.project, &Project::bodiesChanged, this, &BoardMode::showLinks); // a step that lost its hole is known then
    connect(m_links, &LinkedBoards::linked, this, [this](const QString &layout) {
        delete m_dialog; // it is also open without a tool
        m_host.tools.endActive();
        open(layout);
    });
    connect(m_links, &LinkedBoards::refused, this, [this](const QString &problem) {
        if (m_dialog)
            m_dialog->showRefusal(problem);
    });
    connect(&m_page->paper(), &BoardPaper::readOnlyTried, this, &BoardMode::tellReadOnly);

    connect(m_linkedPanel, &LinkedPanel::copyWanted, this, &BoardMode::askCopy);
    connect(m_linkedPanel, &LinkedPanel::locateWanted, this, [this] { locate(m_layout); });
    connect(m_linkedPanel, &LinkedPanel::retryWanted, this, [this] { m_links->reload(m_layout); });
    connect(m_linkedPanel, &LinkedPanel::partChosen, this, [this](const QString &part) { m_page->paper().select(part); });
    connect(m_linkedPanel, &LinkedPanel::changeChosen, this, [this](const QString &id, const std::optional<QPointF> &at) {
        auto &paper = m_page->paper();
        paper.select(id);
        if (at)
            paper.showPlace(*at);
    });

    connect(m_banner, &LinkedBanner::changesWanted, this, &BoardMode::showChanges);
    connect(m_banner, &LinkedBanner::locateWanted, this, &BoardMode::locate);
    connect(m_banner, &LinkedBanner::retryWanted, this, [this](const QString &layout) { m_links->reload(layout); });
    connect(m_banner, &LinkedBanner::dismissed, this, [this](const QString &layout) { m_links->dismiss(layout); });
}

/** An open tool and an open sketch take back their own steps when they are cancelled, which a reload in between would be part of. */
// trace: R-ELEC-021.C1
bool BoardMode::holdsReload() const {
    const auto &active = m_host.tools.active();
    const auto *sketch = m_host.modes.find<SketchPart>();
    return (!active.isEmpty() && !isBoardTool(active)) || (sketch && sketch->isOpen());
}

// The file --------------------------------------------------------------------------------------------------------------------------

QString BoardMode::askKicadFile() const {
    return QFileDialog::getOpenFileName(m_host.viewport.window(), tr("Link a KiCad file"), ProjectFiles::folderOf(m_host.project, m_host.settings),
                                        tr("KiCad boards and STEP files (%1)").arg("*.kicad_pcb *.step *.stp"_L1));
}

// trace: R-ELEC-020.C1, C2, C5, DLG-ELEC-01.E3
void BoardMode::pickLink() {
    const auto path = m_askFile();
    if (path.isEmpty() || !m_dialog)
        return;
    m_dialog->showReading(QFileInfo(path).fileName());
    m_links->link(path);
}

// trace: R-ELEC-021.C8, SCR-ELEC-04.E5
void BoardMode::locate(const QString &layout) {
    if (const auto path = m_askFile(); !path.isEmpty())
        m_links->reload(layout, path);
}

// What the window says --------------------------------------------------------------------------------------------------------------

/** Shows how the files stand: in the tree, in the panel and in the banner, which tells of one board at a time. */
void BoardMode::showLinks() {
    if (!m_page || !m_banner)
        return;
    showInTree();
    if (isLinked() && isBoardInView())
        showPanel();
    const auto &all = m_links->all();
    const auto told = std::ranges::find_if(all, [](const auto &one) { return one.notice != LinkedBoard::Notice::None; });
    if (told == all.end()) {
        m_banner->tell(nullptr, {});
        return;
    }
    if (!m_banner->parentWidget()) { // not before, as a hidden one takes a little of the height too
        m_host.aboveView.insertWidget(0, m_banner);
        announce(); // which gives it its place in the order of Tab
    }
    const auto steps = told->notice == LinkedBoard::Notice::Reloaded ? readRebuildState(m_host.project.query(u"rebuild"_s).value_or(QByteArray())).toFix : decltype(RebuildState::toFix)();
    m_banner->tell(&*told, link_texts::lostText(steps, told->file));
}

// trace: SCR-ELEC-04.E3
void BoardMode::showChanges(const QString &layout) {
    m_host.tools.endActive();
    open(layout);
    if (isLinked())
        m_linkedPanel->revealChanges();
}

// Only looked at --------------------------------------------------------------------------------------------------------------------

/** Keeps the tools that change a board from starting while a linked one is open (R-ELEC-020 C9). */
void BoardMode::holdLinked() {
    const bool isHeld = isLinked() && isBoardInView();
    for (const auto *tool : {u"place_part", u"pin_map", u"place_from_case"})
        m_host.tools.holdOne(QString::fromUtf16(tool), isHeld ? link_texts::readOnlyText() : QString());
    if (isHeld)
        m_host.tools.holdOne(u"route"_s, link_texts::readOnlyText());
}

// trace: R-ELEC-020.C7, C9, SCR-ELEC-04.I2
void BoardMode::tellReadOnly() {
    m_page->say(link_texts::readOnlyText(), {{tr("Make a copy"), [this] { askCopy(); }}});
}

// trace: R-ELEC-022.C1, SCR-ELEC-04.E4, S5
void BoardMode::askCopy() {
    if (const auto refused = m_board[u"link"][u"no_copy"].toString(); !refused.isEmpty()) {
        m_page->say(board_words::withoutCode(refused));
        return;
    }
    m_page->say(tr("The copy can be edited here and will no longer follow KiCad."), {{tr("Make a copy"), [this] { makeCopy(); }}, {tr("Cancel"), [this] { m_page->say({}); }}});
}

// trace: R-ELEC-022.C2, C3, SCR-ELEC-04.I3
void BoardMode::makeCopy() {
    if (!execute(u"copy_linked_board"_s, {}))
        return;
    const auto all = boards(true);
    if (all.isEmpty())
        return;
    const auto copy = all.last().first;
    open(copy);
    if (const auto parts = m_host.project.parts(); !parts.isEmpty())
        m_host.tree.choosePart(parts.last().id); // where a new part goes
}
