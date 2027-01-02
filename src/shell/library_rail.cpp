#include "library_rail.h"

#include "library_drag.h"

#include "interface_scale.h"
#include "library_details.h"
#include "library_review.h"
#include "library_space.h"
#include "metal_shelf.h"
#include "project.h"
#include "project_types.h"
#include "screen_part.h"
#include "sentence_button.h"
#include "settings.h"
#include "space_approval.h"
#include "steady_scroll_area.h"
#include "stock_cards.h"
#include "stock_library.h"
#include "translations.h"

#include <hackcad/hc_api.h>

#include <QDate>
#include <QDir>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QtLogging>

#include <algorithm>
#include <memory>
#include <utility>

namespace {

/** The shelf of a row of the tree: a shelf's ID, or ALL. */
constexpr int SHELF = Qt::UserRole;
/** The part of a card, and the key of its picture. */
constexpr int PART = Qt::UserRole, KEY = Qt::UserRole + 1;
const QString ALL = QStringLiteral("*");
const QString METAL = QStringLiteral("metal_stock"); ///< The shelf of the metal stock, which every project can open.

/** The colour of the parts in their pictures: a light steel, in both themes. */
const QColor STEEL(182, 190, 198);

/** A button for something that comes later: there, disabled, and saying so. */
QPushButton *laterButton(const QString &text) {
    auto *button = new QPushButton(text);
    button->setEnabled(false);
    button->setToolTip(LibraryRail::tr("Comes in a later version"));
    return button;
}

} // namespace

LibraryRail::LibraryRail(Project &project, const ProjectTypes &types, const Settings &settings, QWidget *parent)
    : QWidget(parent), m_project(project), m_types(types), m_settings(settings), m_search(new QLineEdit), m_shelves(new QTreeWidget),
      m_pages(new QStackedWidget), m_results(new QListWidget), m_note(new QLabel), m_noMatchText(new QLabel), m_problems(new QLabel),
      m_noMatch(new QWidget), m_emptyShelf(new QWidget), m_measure(new SentenceButton), m_measureDisplay(new SentenceButton),
      m_details(new LibraryDetails(project)), m_space(new LibrarySpace),
      m_stocks(new StockLibrary(settings, this)), m_stockCards(new StockCards(project)), m_metalPlace(new SteadyScrollArea), m_metalShelf(new MetalShelf(project)),
      m_metals(new SentenceButton), m_refusal(new QLabel),
      m_drawing([](const Wanted &wanted, const JobToken &) { return wanted.parts->picture(wanted.id, wanted.size, wanted.pixels, wanted.colour); },
                [](const Wanted &) { return true; }, // a picture is kept for whenever it is shown
                [this](const Wanted &wanted, QImage picture) {
                    picture.setDevicePixelRatio(devicePixelRatioF());
                    m_pictures.insert(wanted.key, picture);
                    for (int i = 0; i < m_results->count() && !picture.isNull(); ++i)
                        if (auto *card = m_results->item(i); card->data(KEY).toString() == wanted.key)
                            card->setIcon(QPixmap::fromImage(picture));
                    m_details->setPicture(wanted.id, wanted.size, picture);
                    wantPictures();
                },
                QThread::LowPriority),
      m_reading([](const LibraryParts::Reading &reading, const JobToken &) { return std::make_shared<const LibraryParts>(reading); },
                [this](const LibraryParts::Reading &reading) { return reading == this->reading(reading.trySpace); },
                [this](const LibraryParts::Reading &reading, std::shared_ptr<const LibraryParts> parts) {
                    take(std::move(parts));
                    // The local copy first, then the space folder, which may be slow (R-LIB-007 C4).
                    if (!reading.trySpace)
                        m_reading.start(this->reading(true));
                }),
      m_changing(&LibraryRail::make, [](const Change &) { return true; }, // a refusal is said even when another change follows
                 [this](const Change &change, const Changed &result) { changed(change.change, result); }) {
    nameScreenPart(*this, QLatin1StringView("SCR-SHELL-02.E6"), tr("Library rail"));
    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 0);

    nameScreenPart(*m_search, QLatin1StringView("SCR-LIB-01.E1"), tr("Search the library"));
    m_search->setPlaceholderText(tr("Search parts and sizes"));
    m_search->setClearButtonEnabled(true);
    connect(m_search, &QLineEdit::textChanged, this, &LibraryRail::showResults); // after each key (I2)
    connect(m_search, &QLineEdit::returnPressed, this, [this] {
        if (m_pages->currentIndex() == 0 && m_results->count() > 0 && m_results->isVisible())
            openPart(m_results->item(0)->data(PART).toString());
        else if (m_pages->currentIndex() == 0 && m_stockCards->isVisible()) {
            m_stockCards->setCurrentRow(0);
            m_stockCards->setFocus();
        } else if (m_metals->isVisible()) {
            m_metals->click();
        }
    });
    layout->addWidget(m_search);

    connect(m_space, &LibrarySpace::originsChanged, this, &LibraryRail::showResults);
    connect(m_space, &LibrarySpace::retryWanted, this, &LibraryRail::readLibrary);
    connect(m_space, &LibrarySpace::reviewWanted, this, &LibraryRail::openReview);
    layout->addWidget(m_space);
    m_refusal->setObjectName(QStringLiteral("spaceRefusal"));
    m_refusal->setWordWrap(true);
    m_refusal->hide();
    layout->addWidget(m_refusal);

    nameScreenPart(*m_shelves, QLatin1StringView("SCR-LIB-01.E2"), tr("Shelves"));
    m_shelves->setHeaderHidden(true);
    m_shelves->setRootIsDecorated(false);
    m_shelves->setSizeAdjustPolicy(QAbstractScrollArea::AdjustToContents);
    m_shelves->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
    connect(m_shelves, &QTreeWidget::currentItemChanged, this, [this] {
        m_opensMetal = false;
        m_pages->setCurrentIndex(0);
        showResults();
    });
    layout->addWidget(m_shelves);

    m_pages->addWidget(makeListPage());
    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidget(m_details);
    m_pages->addWidget(scroll);
    connect(m_details, &LibraryDetails::closed, this, [this] {
        m_pages->setCurrentIndex(0);
        m_results->setFocus();
    });
    auto &picture = m_details->picture(); // in the size, the settings and the mode that the details show
    new LibraryDrag(
        picture, [this](const QPoint &) { return m_project.isClosed() ? LibraryInsertion() : m_details->insertion(); },
        [&picture](const QPoint &) { return picture.pixmap(); });
    connect(m_details, &LibraryDetails::pictureWanted, this, &LibraryRail::wantPictures);
    connect(m_details, &LibraryDetails::insertWanted, this, &LibraryRail::insertWanted);
    connect(m_details, &LibraryDetails::shapeWanted, this, &LibraryRail::shapeWanted);
    connect(m_details, &LibraryDetails::suggestWanted, this, &LibraryRail::suggest);
    connect(m_details, &LibraryDetails::bringBackWanted, this, [this](const QString &id, const QString &version) {
        changeSpace({{QStringLiteral("do"), QStringLiteral("bringBack")}, {QStringLiteral("id"), id}, {QStringLiteral("version"), version}});
    });
    const auto insertable = [this, &project] {
        m_details->setInsertable(!project.isClosed());
        QList<QPair<QString, QString>> parts;
        for (const auto &part : project.parts())
            parts.append({part.id, part.name});
        m_details->setProjectParts(parts);
    };
    connect(&project, &Project::opened, this, insertable);
    connect(&project, &Project::changed, this, insertable);
    insertable();
    layout->addWidget(m_pages, 1);

    m_problems->setObjectName(QStringLiteral("libraryProblems"));
    m_problems->setWordWrap(true);
    m_problems->hide();
    layout->addWidget(m_problems);

    connect(&settings, &Settings::spaceFolderChanged, this, &LibraryRail::readLibrary);
    connect(&types.approval(), &SpaceApproval::switched, this, &LibraryRail::readLibrary);
    connect(m_stocks, &StockLibrary::read, this, [this] {
        showProblems();
        showResults();
    });
    connect(&project, &Project::unitsChanged, this, &LibraryRail::showResults); // the cards have the sizes in them
    readLibrary();
    showResults();
}

bool LibraryRail::isReading() const { return m_reading.isRunning() || m_changing.isRunning() || m_stocks->isReading(); }

QWidget *LibraryRail::makeListPage() {
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    setScaledMargins(*layout, 0);
    m_note->setObjectName(QStringLiteral("libraryNote"));
    m_note->setWordWrap(true);
    m_note->setForegroundRole(QPalette::PlaceholderText);
    layout->addWidget(m_note);

    nameScreenPart(*m_results, QLatin1StringView("SCR-LIB-01.E3"), tr("Parts"));
    showsWordsFrom(*m_results, WordsFrom::data);
    m_results->setIconSize(scaled(QSize(56, 40)));
    m_results->setWordWrap(true);
    m_results->setToolTip(tr("Click a part, or press Enter, to see its details; drag it onto a face of the model to place it, or into the open sketch to use its shape"));
    connect(m_results, &QListWidget::itemClicked, this, [this](const QListWidgetItem *card) { openPart(card->data(PART).toString()); });
    connect(m_results, &QListWidget::itemActivated, this, [this](const QListWidgetItem *card) { openPart(card->data(PART).toString()); });
    new LibraryDrag(
        *m_results->viewport(),
        [this](const QPoint &at) {
            const auto *card = m_results->itemAt(at);
            const auto *part = card && m_parts && !m_project.isClosed() ? m_parts->part(card->data(PART).toString()) : nullptr;
            if (!part)
                return LibraryInsertion();
            const auto last = m_details->shapeChoice(part->id).size; // in the open sketch (R-LIB-019 C9)
            return LibraryInsertion{.part = part->id, .size = part->sizes.contains(last) ? last : part->shownSize, .mode = part->mode, .settings = {}};
        },
        [this](const QPoint &at) { return m_results->itemAt(at)->icon().pixmap(m_results->iconSize(), devicePixelRatioF()); });
    layout->addWidget(m_results, 1);
    layout->addWidget(m_stockCards, 1);
    m_metalPlace->setWidget(m_metalShelf); // in a low window with large letters the shelf is higher than the room
    layout->addWidget(m_metalPlace, 1);
    m_metals->setObjectName(QStringLiteral("metalSizes"));
    connect(m_metals, &QPushButton::clicked, this, [this] { openShelf(METAL, m_search->text().trimmed()); });
    layout->addWidget(m_metals);

    nameScreenPart(*m_measure, QLatin1StringView("SCR-LIB-01.E7"), tr("Measure from my plate"));
    m_measure->setText(tr("Measure from my plate")); // in two lines when the letters are wide, as a wide button would widen the rail
    m_measure->setToolTip(tr("Your router is not on the shelf? Measure its base plate step by step"));
    connect(m_measure, &QPushButton::clicked, this, &LibraryRail::measureWanted);
    layout->addWidget(m_measure);
    m_measureDisplay->setObjectName(QStringLiteral("measureDisplay"));
    m_measureDisplay->setAccessibleName(tr("Measure my display"));
    m_measureDisplay->setText(tr("Measure my display"));
    m_measureDisplay->setToolTip(tr("Your display is not on the shelf? Measure it with a calliper, step by step"));
    connect(m_measureDisplay, &QPushButton::clicked, this, &LibraryRail::measureDisplayWanted);
    layout->addWidget(m_measureDisplay);

    // S1: nothing found, with the ways on.
    m_noMatch->setObjectName(QStringLiteral("libraryNoMatch"));
    auto *noMatch = new QVBoxLayout(m_noMatch);
    setScaledMargins(*noMatch, 0);
    m_noMatchText->setWordWrap(true);
    noMatch->addWidget(m_noMatchText);
    auto *all = new QPushButton(tr("Show all shelves"));
    connect(all, &QPushButton::clicked, this, [this] {
        m_search->clear();
        m_shelves->setCurrentItem(m_shelves->topLevelItem(m_shelves->topLevelItemCount() - 1));
    });
    auto *import = new QPushButton(tr("Import STEP"));
    connect(import, &QPushButton::clicked, this, &LibraryRail::importWanted);
    for (auto *button : {all, import, laterButton(tr("Reference box"))})
        noMatch->addWidget(button, 0, Qt::AlignLeft);
    layout->addWidget(m_noMatch);

    // S2: a shelf with nothing on it.
    m_emptyShelf->setObjectName(QStringLiteral("libraryEmptyShelf"));
    auto *empty = new QVBoxLayout(m_emptyShelf);
    setScaledMargins(*empty, 0);
    empty->addWidget(new QLabel(tr("Nothing here yet · Put a part file in your library folder to add one")));
    auto *publish = new QPushButton(tr("Publish a part to this shelf"));
    publish->setObjectName(QStringLiteral("publishToShelf"));
    connect(publish, &QPushButton::clicked, this, &LibraryRail::publishWanted);
    empty->addWidget(publish, 0, Qt::AlignLeft);
    layout->addWidget(m_emptyShelf);
    layout->addStretch(0);
    return page;
}

LibraryParts::Reading LibraryRail::reading(bool trySpace) const {
    const auto member = m_settings.memberFolder();
    return {.space = m_settings.spaceFolder(),
            .member = member,
            .cache = member.isEmpty() ? QString() : QDir(member).filePath(QStringLiteral("cache/space-library.json")),
            .who = LibrarySpace::who(),
            .trySpace = trySpace};
}

void LibraryRail::readLibrary() {
    m_reading.start(reading(m_parts != nullptr));
    m_stocks->readAgain();
}

void LibraryRail::changeSpace(QJsonObject change) { start(std::move(change), {}); }

void LibraryRail::start(QJsonObject change, std::shared_ptr<hc_apart> copy) {
    change.insert(QStringLiteral("space"), m_settings.spaceFolder());
    change.insert(QStringLiteral("member"), m_settings.memberFolder());
    change.insert(QStringLiteral("who"), LibrarySpace::who());
    change.insert(QStringLiteral("date"), QDate::currentDate().toString(Qt::ISODate));
    const auto member = m_settings.memberFolder();
    if (change.value(QStringLiteral("do")).toString() == QLatin1String("takeOver") && !member.isEmpty()) {
        const auto name = change.value(QStringLiteral("id")).toString() + u'-' + change.value(QStringLiteral("number")).toString();
        change.insert(QStringLiteral("project"), QDir(member).filePath(QStringLiteral("suggestions/%1.hackcad").arg(name)));
    }
    m_changing.start({.change = change, .copy = std::move(copy)});
}

LibraryRail::Changed LibraryRail::make(Change change, const JobToken &token) {
    if (change.copy) { // the changed copy, built here, as the part file it would be
        const auto read = Project::readApart(*change.copy, token.flag());
        const auto made = read ? QJsonDocument::fromJson(*read).object() : QJsonObject();
        const auto file = made.value(QStringLiteral("file")).toString();
        if (file.isEmpty()) {
            auto why = made.value(QStringLiteral("problem")).toString();
            if (why.isEmpty())
                why = made.value(QStringLiteral("fault")).toString();
            return {.refusal = why.isEmpty() ? tr("The changed copy could not be made.") : tr("The changed copy could not be made: %1").arg(why),
                    .answer = {}};
        }
        change.change.insert(QStringLiteral("copy"), file);
    }
    const auto text = QJsonDocument(change.change).toJson(QJsonDocument::Compact);
    if (hc_change_space_library(text.constData()) != HC_OK)
        return {.refusal = QString::fromUtf8(hc_last_error()), .answer = {}};
    return {.refusal = {}, .answer = QJsonDocument::fromJson(hc_space_library_answer()).object()}; // of this thread
}

void LibraryRail::suggest(const QString &id, const QString &text, const QString &copyPart) {
    const auto *part = m_parts ? m_parts->part(id) : nullptr;
    if (!part)
        return;
    QJsonObject change{{QStringLiteral("do"), QStringLiteral("suggest")}, {QStringLiteral("id"), id}, {QStringLiteral("text"), text}};
    std::shared_ptr<hc_apart> copy;
    if (!copyPart.isEmpty()) { // made as a template of the shared part's name, so that its ID is the part's (R-LIB-010 C2)
        const QJsonObject arguments{{QStringLiteral("part"), copyPart}, {QStringLiteral("name"), part->name}, {QStringLiteral("shelf"), part->shelf}};
        QString reason;
        copy = m_project.queryApart(QStringLiteral("part_template"), QJsonDocument(arguments).toJson(QJsonDocument::Compact), &reason);
        if (!copy)
            return changed(change, {.refusal = reason, .answer = {}});
    }
    start(change, std::move(copy));
}

void LibraryRail::changed(const QJsonObject &change, const Changed &result) {
    m_refusal->setText(result.refusal);
    m_refusal->setVisible(!result.refusal.isEmpty());
    if (m_review)
        m_review->showRefusal(result.refusal);
    readLibrary();
    emit spaceChanged(change, result.refusal, result.answer);
    if (const auto project = result.answer.value(QStringLiteral("project")).toString(); !project.isEmpty())
        emit projectWanted(project);
}

QList<QPair<QString, QString>> LibraryRail::shelves() const {
    QList<QPair<QString, QString>> shelves;
    for (const auto &id : shownShelves())
        shelves.append({id, shelfName(id)});
    return shelves;
}

QString LibraryRail::shelf() const {
    const auto *item = m_shelves->currentItem();
    const auto id = item ? item->data(0, SHELF).toString() : QString();
    return id == ALL ? QString() : id;
}

void LibraryRail::openReview() {
    if (!m_parts)
        return;
    if (!m_review) {
        m_review = new LibraryReview(window());
        m_review->setAttribute(Qt::WA_DeleteOnClose);
        connect(m_review, &LibraryReview::changeWanted, this, &LibraryRail::changeSpace);
    }
    m_review->showRequests(m_parts);
    m_review->show();
    m_review->raise();
    m_review->activateWindow();
}

void LibraryRail::take(std::shared_ptr<const LibraryParts> parts) {
    m_parts = std::move(parts);
    m_space->showSpace(m_parts->space(), LibrarySpace::who());
    if (m_review)
        m_review->showRequests(m_parts);
    showProblems();
    if (m_pages->currentIndex() == 1 && m_parts->part(m_details->part()))
        m_details->showPart(m_parts, m_details->part());
    else
        m_pages->setCurrentIndex(0);
    showResults();
    emit read();
}

void LibraryRail::showProblems() {
    QStringList lines;
    if (m_parts)
        for (const auto &problem : m_parts->problems())
            lines << (problem.file.isEmpty() ? problem.reason : tr("%1: %2").arg(problem.file, problem.reason));
    lines << m_stocks->problems();
    m_problems->setVisible(!lines.isEmpty());
    if (lines.isEmpty())
        return;
    for (const auto &line : std::as_const(lines))
        qWarning().noquote() << "library:" << line; // the log names each file and why (R-LIB-007 C7)
    // There are no translations, so "%n file(s)" would be shown as it stands.
    m_problems->setText(lines.size() == 1 ? tr("1 library file not read: fix or remove it in the library folder.")
                                             : tr("%1 library files not read: fix or remove them in the library folder.").arg(lines.size()));
    m_problems->setToolTip(lines.join(u'\n'));
}

void LibraryRail::openShelf(const QString &shelf, const QString &words) {
    m_search->clear();
    auto *found = m_shelves->topLevelItem(m_shelves->topLevelItemCount() - 1);
    for (int i = 0; i < m_shelves->topLevelItemCount(); ++i)
        if (m_shelves->topLevelItem(i)->data(0, SHELF).toString() == shelf)
            found = m_shelves->topLevelItem(i);
    if (found)
        m_shelves->setCurrentItem(found);
    if (shelf != METAL)
        return;
    m_opensMetal = true;
    m_pages->setCurrentIndex(0);
    showResults();
    m_metalShelf->lookFor(words);
}

void LibraryRail::showShelves(const QString &toolSet) {
    // The shelves of the chosen tool set (R-TYPE-006 C2); in Model those of the type and of each tool set that is on (R-LIB-002 C1).
    QList<ProjectTypes::Named> shelves;
    const auto add = [&shelves](const QList<ProjectTypes::Named> &more) {
        for (const auto &shelf : more)
            if (!shelves.contains(shelf))
                shelves << shelf;
    };
    if (const auto *set = m_types.toolSet(toolSet)) {
        add(set->shelves);
    } else {
        if (const auto *type = m_types.type(m_project.usedType(m_types.profiles())))
            add(type->shelves);
        for (const auto &id : m_project.toolSets())
            if (const auto *on = m_types.toolSet(id))
                add(on->shelves);
    }

    const auto *current = m_shelves->currentItem();
    const auto chosen = current ? current->data(0, SHELF).toString() : QString();
    const QSignalBlocker quiet(m_shelves);
    m_shelves->clear();
    for (const auto &shelf : shelves) {
        auto *item = new QTreeWidgetItem(m_shelves, {shelf.name});
        item->setData(0, SHELF, shelf.id);
    }
    auto *all = new QTreeWidgetItem(m_shelves, {tr("All shelves")});
    all->setData(0, SHELF, ALL);
    for (int i = 0; i < m_shelves->topLevelItemCount(); ++i)
        if (!chosen.isEmpty() && m_shelves->topLevelItem(i)->data(0, SHELF).toString() == chosen)
            m_shelves->setCurrentItem(m_shelves->topLevelItem(i));
    showResults();
}

QStringList LibraryRail::shownShelves() const {
    QStringList ids;
    for (int i = 0; i < m_shelves->topLevelItemCount(); ++i)
        if (const auto id = m_shelves->topLevelItem(i)->data(0, SHELF).toString(); id != ALL)
            ids << id;
    return ids;
}

QString LibraryRail::shelfName(const QString &id) const {
    for (const auto &type : m_types.types())
        for (const auto &shelf : type.shelves)
            if (shelf.id == id)
                return shelf.name;
    for (const auto &set : m_types.toolSets())
        for (const auto &shelf : set.shelves)
            if (shelf.id == id)
                return shelf.name;
    return id;
}

void LibraryRail::showResults() {
    const auto text = m_search->text().trimmed();
    const auto *item = m_shelves->currentItem();
    const auto shelf = m_opensMetal && text.isEmpty() ? METAL : item ? item->data(0, SHELF).toString() : QString();
    QStringList found;
    if (m_parts && !text.isEmpty())
        found = m_parts->search(text, shownShelves());
    else if (m_parts && !shelf.isEmpty())
        for (const auto &id : m_parts->search({}, {shelf}))
            if (shelf == ALL || m_parts->part(id)->shelf == shelf)
                found << id;

    found.removeIf([this](const QString &id) { return !m_space->shows(m_parts->part(id)->origin); }); // E8
    m_results->clear();
    const auto searching = !text.isEmpty();
    for (const auto &id : std::as_const(found)) {
        const auto &part = *m_parts->part(id);
        // S3: a search names the shelf of each part, as it may be on another one.
        const auto size = LibraryDetails::cardLine(m_project, part);
        const auto line = searching ? tr("%1 · %2").arg(size, shelfName(part.shelf)) : size;
        auto *card = new QListWidgetItem(part.name + u'\n' + line, m_results);
        card->setData(PART, id);
        card->setData(Qt::AccessibleTextRole, tr("%1, %2").arg(part.name, line));
        const auto key = pictureKey(id, part.shownSize, m_results->iconSize() * devicePixelRatioF());
        card->setData(KEY, key);
        const auto picture = m_pictures.value(key);
        QPixmap shown(m_results->iconSize() * devicePixelRatioF());
        shown.fill(Qt::transparent);
        card->setIcon(picture.isNull() ? shown : QPixmap::fromImage(picture));
    }
    const bool hasStocks = showStocks(text, shelf);
    const bool isEmpty = found.isEmpty() && !hasStocks;
    const bool chosen = searching || !shelf.isEmpty();
    m_note->setVisible(!m_parts || !chosen);
    m_note->setText(!m_parts ? tr("Reading the library…") : tr("Choose a shelf, or search all of them."));
    m_results->setVisible(m_parts && !found.isEmpty());
    m_measure->setVisible(m_parts && !searching && shelf == LibraryParts::ROUTER_SHELF);
    m_measureDisplay->setVisible(m_parts && !searching && shelf == LibraryParts::BOARD_SHELF);
    m_noMatch->setVisible(m_parts && searching && isEmpty);
    m_noMatchText->setText(tr("No match for '%1'").arg(text));
    m_emptyShelf->setVisible(m_parts && !searching && !shelf.isEmpty() && isEmpty);
    if (m_parts && searching && found.isEmpty() && m_pages->currentIndex() == 1)
        m_pages->setCurrentIndex(0);
    wantPictures();
}

/**
 * Shows the stock of a shelf, or that a search finds on any; false when there is none. The metal has its own shelf, as there are hundreds
 * of sizes: elsewhere a button says how many match and opens it.
 */
bool LibraryRail::showStocks(const QString &text, const QString &shelf) {
    QList<LibraryStock> shown, metals;
    for (const auto &stock : m_stocks->stocks()) {
        if (!m_space->shows(stock.owner == QLatin1StringView("mine") ? QStringLiteral("member") : stock.owner))
            continue;
        if (text.isEmpty() ? shelf == ALL || shelf == stock.shelf() : stock.hasWords(text, shelfName(stock.shelf())))
            (stock.isMetal() ? metals : shown) << stock;
    }
    m_stockCards->showStocks(shown);
    m_stockCards->setVisible(!shown.isEmpty());
    const bool isMetal = text.isEmpty() && shelf == METAL;
    if (isMetal)
        m_metalShelf->showStocks(metals);
    m_metalPlace->setVisible(isMetal);
    m_metals->setText(metals.size() == 1 ? tr("1 metal size · Show it") : tr("%n metal sizes · Show them", nullptr, int(metals.size())));
    m_metals->setVisible(!isMetal && !metals.isEmpty());
    return isMetal || !shown.isEmpty() || !metals.isEmpty();
}

void LibraryRail::openPart(const QString &id) {
    if (!m_parts || !m_parts->part(id))
        return;
    m_details->showPart(m_parts, id);
    m_pages->setCurrentIndex(1);
    m_details->setFocus();
    wantPictures();
}

QString LibraryRail::pictureKey(const QString &id, const QString &size, QSize pixels) const {
    const auto *part = m_parts ? m_parts->part(id) : nullptr;
    return part ? QStringList{part->origin, id, part->version, size, QString::number(pixels.width())}.join(u'\n') : QString();
}

void LibraryRail::wantPictures() {
    if (m_drawing.isRunning() || !m_parts)
        return;
    const auto want = [this](const QString &id, const QString &size, QSize logical) {
        const QSize pixels = logical * devicePixelRatioF();
        const auto key = pictureKey(id, size, pixels);
        if (key.isEmpty() || m_pictures.contains(key))
            return false;
        m_drawing.start({m_parts, id, size, key, pixels, STEEL});
        return true;
    };
    if (m_pages->currentIndex() == 1 && want(m_details->part(), m_details->size(), scaled(QSize(180, 116))))
        return;
    if (!m_results->isVisibleTo(this))
        return;
    for (int i = 0; i < m_results->count(); ++i)
        if (const auto id = m_results->item(i)->data(PART).toString(); want(id, m_parts->part(id)->shownSize, m_results->iconSize()))
            return;
}
