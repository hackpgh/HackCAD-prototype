#include "tutorial_start.h"

#include "project.h"
#include "project_files.h"
#include "settings.h"
#include "start_screen.h"
#include "tutorial_mode.h"

#include <QFileInfo>
#include <QMenu>

#include <algorithm>

using namespace Qt::StringLiterals;

TutorialStart::TutorialStart(Project &project, Settings &settings, ProjectFiles &files, StartScreen &start, WorkspaceModes &modes, QMenu &help,
                             QObject *parent)
    : QObject(parent), m_project(project), m_settings(settings), m_files(files), m_start(start), m_mode(*modes.find<TutorialMode>()),
      m_offers(tutorialOffers(project)), m_menu(help.addMenu(tr("&Tutorials"))) {
    m_menu->setObjectName(u"helpTutorials"_s);
    m_start.setTutorials(m_offers);
    connect(&m_start, &StartScreen::tutorialWanted, this, &TutorialStart::open);
    connect(&m_settings, &Settings::tutorialsChanged, this, &TutorialStart::show);
    // Later, as the panel or the menu that asked is still at work.
    connect(&m_mode, &TutorialMode::anotherWanted, this, [this](const QString &id) { open(id); }, Qt::QueuedConnection);
    connect(&m_mode, &TutorialMode::ownWanted, &m_files, &ProjectFiles::close, Qt::QueuedConnection);
    m_mode.setSave([this] {
        const bool isSaved = m_project.path().isEmpty() ? m_files.saveNew() : m_files.save();
        return isSaved ? m_project.path() : QString();
    });
    show();
}

void TutorialStart::show() {
    m_menu->clear();
    for (const auto &offer : m_offers) {
        const auto progress = m_settings.tutorial(offer.id);
        const auto text = progress.isEmpty() ? offer.name
                                             : tr("%1 · %2 of %3").arg(offer.name).arg(progress["step"_L1].toInt()).arg(progress["steps"_L1].toInt());
        auto *action = m_menu->addAction(text, this, [this, id = offer.id] { open(id); });
        action->setObjectName(u"tutorial-"_s + offer.id);
        action->setMenuRole(QAction::NoRole);
    }
}

void TutorialStart::open(const QString &id, bool fresh) {
    const auto offer = std::ranges::find(m_offers, id, &TutorialOffer::id);
    if (offer == m_offers.end())
        return;
    if (const auto progress = m_settings.tutorial(id); !fresh && !progress.isEmpty()) {
        const auto path = progress["path"_L1].toString();
        if (QFileInfo::exists(path)) {
            if ((!m_project.isClosed() && m_project.path() == path) || m_files.open(path))
                m_mode.resume(*offer, progress);
            return;
        }
        m_settings.keepTutorial(id, {}); // the file is gone, so there is nothing to go on with
    }
    if (m_files.create({.type = offer->type, .name = offer->name, .units = {}, .toolSets = offer->toolSets}))
        m_mode.begin(*offer);
}
