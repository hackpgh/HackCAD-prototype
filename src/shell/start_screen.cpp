#include "start_screen.h"

#include "cards.h"
#include "interface_scale.h"
#include "pictures.h"
#include "project_name.h"
#include "sample_gallery.h"
#include "screen_part.h"
#include "translations.h"

#include <QAccessible>
#include <QButtonGroup>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMimeData>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollBar>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>
#include <initializer_list>

namespace {

constexpr int AROUND = 24, CARD_GAP = 18, NARROW_CARD = 250;
constexpr int FULL_WIDTH = 1280; ///< The smallest window at 100 %, where all is beside each other.

/** Empties a layout. Later, because one of its buttons may be what asked for it. */
void empty(QLayout &layout) {
    while (auto *item = layout.takeAt(0)) {
        if (auto *widget = item->widget()) {
            widget->hide();
            widget->setParent(nullptr); // so that nobody finds the old one beside the new one
            widget->deleteLater();
        }
        delete item;
    }
}

/** The project file that is dragged, if it is one; empty otherwise. */
QString projectFileIn(const QMimeData *data) {
    if (!data || data->urls().size() != 1 || !data->urls().first().isLocalFile())
        return {};
    const auto path = data->urls().first().toLocalFile();
    return path.endsWith(QLatin1String(".hackcad"), Qt::CaseInsensitive) ? path : QString();
}

/** A surface with a thin border. */
QFrame *surface() {
    auto *frame = new QFrame;
    frame->setFrameShape(QFrame::StyledPanel);
    frame->setBackgroundRole(QPalette::Base);
    frame->setAutoFillBackground(true);
    return frame;
}

QString pictureOfTemplate(const QString &id) {
    return id == QLatin1String("enclosure")     ? QStringLiteral("part-enclosure")
           : id == QLatin1String("bracket")     ? QStringLiteral("part-bracket")
           : id == QLatin1String("storage_bin") ? QStringLiteral("part-bin")
           : id == QLatin1String("bookshelf")   ? QStringLiteral("part-shelf")
                                                : QStringLiteral("part-box");
}

} // namespace

QString whenItWas(const QDateTime &time, const QDateTime &now) {
    const QLocale locale;
    const auto day = time.date();
    if (day == now.date())
        return StartScreen::tr("Today %1").arg(time.toString(QStringLiteral("HH:mm")));
    if (day.addDays(1) == now.date())
        return StartScreen::tr("Yesterday");
    return locale.toString(day, day.year() == now.date().year() ? QStringLiteral("d MMM") : QStringLiteral("d MMM yyyy"));
}

QString folderName(const QString &folder, const QString &home) {
    const auto inside = QDir(home).relativeFilePath(folder);
    const bool outside = inside == QLatin1String("..") || inside.startsWith(QLatin1String("../")) || QDir::isAbsolutePath(inside);
    return QDir::toNativeSeparators(outside || inside == QLatin1String(".") ? folder : inside);
}

StartScreen::StartScreen(ProjectTypes &types, Settings &settings, QWidget *parent)
    : SteadyScrollArea(parent), m_types(types), m_settings(settings), m_looks(settings.thumbnailFolder()) {
    setObjectName(QStringLiteral("startScreen"));
    setAcceptDrops(true); // a project file dropped on the screen opens (I4)
    viewport()->setAcceptDrops(true);
    setFocusPolicy(Qt::NoFocus); // its controls take the focus, and scroll into sight
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    setScaledMargins(*layout, AROUND);
    setScaledSpacing(*layout, 14);
    layout->addWidget(makeTypes());
    layout->addLayout(makeChoices());
    auto *line = new QFrame;
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    layout->addWidget(line);
    m_columns = new QHBoxLayout;
    setScaledSpacing(*m_columns, 24);
    m_columns->addLayout(makeRecent(), 1);
    m_columns->addLayout(makeTemplates());
    m_columns->addLayout(makeTutorial());
    m_columns->addStretch(0);
    layout->addLayout(m_columns);
    layout->addStretch();
    setWidget(page); // Tab goes through the controls in the order in which they were made, which is that of the design

    connect(&types, &ProjectTypes::changed, this, &StartScreen::showTypes);
    connect(&settings, &Settings::recentChanged, this, &StartScreen::showRecent);
    connect(&m_looks, &RecentLooks::changed, this, &StartScreen::showRows);
    showTypes();
    showRecent();
    whenScaled(*this, [this] { arrange(); });
}

/** Makes the heading with the cards. */
QWidget *StartScreen::makeTypes() {
    auto *part = new QWidget;
    nameScreenPart(*part, QLatin1StringView("SCR-SHELL-01.E1"), tr("What are you making?"));
    auto *layout = new QVBoxLayout(part);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 10);
    layout->addWidget(boldLabel(tr("What are you making?"), 9));
    m_cardGrid = new QGridLayout;
    setScaledSpacing(*m_cardGrid, CARD_GAP);
    layout->addLayout(m_cardGrid);
    return part;
}

/** Makes the line with the name, the units, the tool sets and "Create". */
QLayout *StartScreen::makeChoices() {
    auto *layout = new QVBoxLayout;
    setScaledSpacing(*layout, 4);
    auto *row = new QHBoxLayout;
    m_choiceRow = row;
    setScaledSpacing(*row, 12);
    layout->addLayout(row);

    m_name = new QLineEdit;
    m_name->setObjectName(QStringLiteral("projectName"));
    m_name->setAccessibleName(tr("Project name"));
    m_name->setPlaceholderText(nameOr({}));
    m_name->setMaxLength(100);
    setScaledMinimumWidth(*m_name, 150);
    setScaledMaximumWidth(*m_name, 240);
    auto *name = new QWidget;
    nameScreenPart(*name, QLatin1StringView("SCR-SHELL-01.E2"), tr("Project name"));
    auto *nameRow = new QHBoxLayout(name);
    nameRow->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*nameRow, 12);
    nameRow->addWidget(new QLabel(tr("Project name")));
    nameRow->addWidget(m_name, 1);
    row->addWidget(name, 2);
    connect(m_name, &QLineEdit::textChanged, this, &StartScreen::checkName);
    connect(m_name, &QLineEdit::returnPressed, this, &StartScreen::create);
    row->addStretch(1);

    auto *units = new QWidget;
    nameScreenPart(*units, QLatin1StringView("SCR-SHELL-01.E3"), tr("Units"));
    auto *unitRow = new QHBoxLayout(units);
    unitRow->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*unitRow, 10);
    unitRow->addWidget(new QLabel(tr("Units")));
    m_millimetres = new QRadioButton(tr("Millimetres"));
    m_inches = new QRadioButton(tr("Inches"));
    m_millimetres->setObjectName(QStringLiteral("unitsMillimetres"));
    m_inches->setObjectName(QStringLiteral("unitsInches"));
    for (auto *button : {m_millimetres, m_inches}) {
        unitRow->addWidget(button);
        connect(button, &QRadioButton::clicked, this, [this] { m_unitsChosen = true; });
    }
    row->addWidget(units);
    row->addStretch(1);

    auto *sets = new QWidget;
    nameScreenPart(*sets, QLatin1StringView("SCR-SHELL-01.E4"), tr("Add tool sets"));
    m_setRow = new QHBoxLayout(sets);
    m_setRow->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*m_setRow, 6);
    row->addWidget(sets);
    row->addStretch(1);

    m_create = new QPushButton(tr("Create"));
    nameScreenPart(*m_create, QLatin1StringView("SCR-SHELL-01.E5"), tr("Create"));
    setScaledMinimumWidth(*m_create, 110);
    m_create->setDefault(true);
    connect(m_create, &QPushButton::clicked, this, &StartScreen::create);
    row->addWidget(m_create);

    m_nameProblem = new QLabel;
    m_nameProblem->setObjectName(QStringLiteral("nameProblem"));
    m_nameProblem->setTextFormat(Qt::PlainText);
    m_nameProblem->hide();
    layout->addWidget(m_nameProblem);
    return layout;
}

/** Makes the list of the last projects, with "Open…" and the place for a message above it. */
QLayout *StartScreen::makeRecent() {
    auto *column = new QVBoxLayout;
    auto *part = new QWidget;
    nameScreenPart(*part, QLatin1StringView("SCR-SHELL-01.E6"), tr("Recent"));
    setScaledMaximumWidth(*part, 560);
    column->addWidget(part);
    column->addStretch();
    auto *layout = new QVBoxLayout(part);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 8);
    auto *head = new QHBoxLayout;
    head->addWidget(boldLabel(tr("Recent"), 1));
    head->addStretch();
    auto *open = new QPushButton(tr("Open…"));
    nameScreenPart(*open, QLatin1StringView("SCR-SHELL-01.E7"), tr("Open…"));
    open->setAutoDefault(true);
    connect(open, &QPushButton::clicked, this, &StartScreen::openWanted);
    head->addWidget(open);
    layout->addLayout(head);

    m_openProblem = new QLabel;
    m_openProblem->setObjectName(QStringLiteral("openProblem"));
    m_openProblem->setTextFormat(Qt::PlainText);
    m_openProblem->setWordWrap(true);
    m_openProblem->hide();
    layout->addWidget(m_openProblem);

    auto *list = surface();
    setScaledMinimumSize(*list, {380, 420});
    m_recentList = new QVBoxLayout(list);
    setScaledMargins(*m_recentList, 1);
    m_recentList->setSpacing(0);
    layout->addWidget(list);
    setTabOrder(list, open); // the rows come before "Open…"
    return column;
}

/** Makes the templates and the samples. */
QLayout *StartScreen::makeTemplates() {
    auto *layout = new QVBoxLayout;
    setScaledSpacing(*layout, 8);
    auto *templates = new QWidget;
    nameScreenPart(*templates, QLatin1StringView("SCR-SHELL-01.E8"), tr("Templates"));
    setScaledMinimumWidth(*templates, 510); // as wide as four cards, so that nothing beside them moves when the type changes
    auto *inside = new QVBoxLayout(templates);
    inside->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*inside, 8);
    inside->addWidget(boldLabel(tr("Templates"), 1));
    m_templateRow = new QHBoxLayout;
    setScaledSpacing(*m_templateRow, 10);
    inside->addLayout(m_templateRow);
    layout->addWidget(templates);
    addScaledSpace(*layout, 8);
    auto *samples = new QWidget;
    nameScreenPart(*samples, QLatin1StringView("SCR-SHELL-01.E9"), tr("Samples"));
    auto *rows = new QVBoxLayout(samples);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 8);
    rows->addWidget(boldLabel(tr("Samples"), 1));
    m_gallery = new SampleGallery(m_types, m_settings);
    setScaledMaximumWidth(*m_gallery, 510);
    connect(m_gallery, &SampleGallery::sampleWanted, this, &StartScreen::sampleWanted);
    rows->addWidget(m_gallery);
    layout->addWidget(samples);
    layout->addStretch();
    return layout;
}

/** Makes the card of the tutorial. */
QLayout *StartScreen::makeTutorial() {
    auto *layout = new QVBoxLayout;
    setScaledSpacing(*layout, 8);
    layout->addWidget(boldLabel(tr("New here?"), 1));
    auto *card = surface();
    nameScreenPart(*card, QLatin1StringView("SCR-SHELL-01.E10"), tr("10-minute tutorial"));
    setScaledFixedWidth(*card, 218);
    auto *inside = new QVBoxLayout(card);
    setScaledMargins(*inside, 10);
    setScaledSpacing(*inside, 8);
    m_tutorialPicture = new Picture(QStringLiteral("part-stand"), {196, 126});
    inside->addWidget(m_tutorialPicture);
    m_tutorialText = quietLabel({});
    m_tutorialText->setObjectName(QStringLiteral("tutorialOffer"));
    for (auto *line : {boldLabel(tr("10-minute tutorial")), m_tutorialText}) {
        line->setWordWrap(true); // the card is as wide as its picture, and some letters are wider (#219)
        inside->addWidget(line);
    }
    m_tutorialStart = new QPushButton;
    m_tutorialStart->setObjectName(QStringLiteral("startTutorial"));
    connect(m_tutorialStart, &QPushButton::clicked, this, [this] { emit tutorialWanted(m_tutorial, false); });
    m_tutorialAgain = new QPushButton(tr("Start again"));
    m_tutorialAgain->setObjectName(QStringLiteral("tutorialAgain"));
    m_tutorialAgain->setToolTip(tr("Begins the tutorial again in a new project. The other one is kept."));
    connect(m_tutorialAgain, &QPushButton::clicked, this, [this] { emit tutorialWanted(m_tutorial, true); });
    for (auto *button : {m_tutorialStart, m_tutorialAgain})
        inside->addWidget(button, 0, Qt::AlignLeft);
    connect(&m_settings, &Settings::tutorialsChanged, this, &StartScreen::showTutorial);
    layout->addWidget(card);
    layout->addStretch();
    return layout;
}

void StartScreen::setTutorials(const QList<TutorialOffer> &tutorials) {
    m_tutorials = tutorials;
    showTutorial();
}

/** The tutorial of the chosen type, or of the built-in one that it is based on; before one is chosen, that for 3D printing. */
void StartScreen::showTutorial() {
    if (m_tutorials.isEmpty())
        return;
    const auto of = [this](const QString &type) { return std::ranges::find(m_tutorials, type, &TutorialOffer::type); };
    const auto *type = m_types.type(m_type);
    auto offer = of(m_type);
    if (offer == m_tutorials.end() && type)
        offer = of(type->basedOn);
    if (offer == m_tutorials.end())
        offer = of(QStringLiteral("print3d"));
    if (offer == m_tutorials.end())
        return;
    m_tutorial = offer->id;
    m_tutorialPicture->setName(offer->picture);
    m_tutorialText->setText(offer->make);
    const auto progress = m_settings.tutorial(offer->id);
    m_tutorialStart->setText(progress.isEmpty() ? tr("Start")
                                                : tr("Continue · %1 of %2").arg(progress.value("step").toInt()).arg(progress.value("steps").toInt()));
    m_tutorialAgain->setVisible(!progress.isEmpty());
}

bool StartScreen::event(QEvent *event) {
    switch (event->type()) { // also when they are not passed on by the viewport
    case QEvent::DragEnter:
        dragEnterEvent(static_cast<QDragEnterEvent *>(event));
        return true;
    case QEvent::Drop:
        dropEvent(static_cast<QDropEvent *>(event));
        return true;
    default:
        return SteadyScrollArea::event(event);
    }
}

void StartScreen::dragEnterEvent(QDragEnterEvent *event) {
    if (projectFileIn(event->mimeData()).isEmpty())
        event->ignore();
    else
        event->acceptProposedAction();
}

void StartScreen::dropEvent(QDropEvent *event) {
    const auto path = projectFileIn(event->mimeData());
    if (path.isEmpty()) {
        event->ignore();
        return;
    }
    event->acceptProposedAction();
    emit recentWanted(path);
}

void StartScreen::resizeEvent(QResizeEvent *event) {
    arrange();
    SteadyScrollArea::resizeEvent(event);
}

/** Puts the cards and the columns beside each other, or below each other when the interface is too large for the window. */
void StartScreen::arrange() {
    // As if there were a scroll bar, which depends on how the cards are put.
    const int room = contentsRect().width() - verticalScrollBar()->sizeHint().width() - 2 * scaled(AROUND);
    const bool stacked = interfaceScale() > 1 && room < scaled(FULL_WIDTH) - 2 * scaled(AROUND);
    const auto direction = stacked ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight;
    for (auto *row : {m_choiceRow, m_columns})
        if (row->direction() != direction)
            row->setDirection(direction);
    const int gap = scaled(CARD_GAP), wide = m_cards.isEmpty() ? 0 : m_cards.first()->sizeHint().width();
    const int count = std::max(int(m_cards.size()), 1);
    const int fit = std::max((room + gap) / (wide + gap), room >= scaled(2 * NARROW_CARD) + gap ? 2 : 1); // rather two narrow ones than one
    const int across = stacked ? std::min(fit, count) : count;
    for (int column = 0; column < m_cardGrid->columnCount(); ++column)
        m_cardGrid->setColumnStretch(column, 0);
    while (auto *item = m_cardGrid->takeAt(0))
        delete item; // the card stays
    for (int i = 0; i < m_cards.size(); ++i)
        m_cardGrid->addWidget(m_cards[i], i / across, i % across);
    m_cardGrid->setColumnStretch(across, 1); // an empty one
}

/** Shows a card for each type, also after the space folder was read, and keeps the choice. */
void StartScreen::showTypes() {
    QWidget *before = m_name; // the cards come first with the Tab key as well
    const bool focused = std::any_of(m_cards.begin(), m_cards.end(), [](const auto *card) { return card->hasFocus(); });
    empty(*m_cardGrid);
    m_cards.clear();
    if (!m_types.type(m_type))
        m_type.clear();
    for (const auto &type : m_types.types()) {
        auto *card = new TypeCard(TypeCard::Large, pictureOfType(type.basedOn), type.name, type.summary);
        card->setObjectName(QStringLiteral("type-") + type.id);
        card->setChecked(type.id == m_type);
        connect(card, &TypeCard::toggled, this, [this, id = type.id](bool on) {
            if (!on)
                return;
            m_type = id;
            showType();
        });
        connect(card, &TypeCard::picked, this, [this] { m_name->setFocus(); });
        connect(card, &TypeCard::doubleClicked, this, &StartScreen::create);
        m_cards << card;
    }
    arrange();
    for (int i = 1; i < m_cards.size(); ++i)
        setTabOrder(m_cards[i - 1], m_cards[i]); // now that they are in the same window
    if (!m_cards.isEmpty()) {
        setTabOrder(m_cards.last(), before);
        if (focused)
            (*std::find_if(m_cards.begin(), m_cards.end(), [&](const auto *card) {
                return card->isChecked() || card == m_cards.last();
            }))->setFocus();
    }
    showType();
}

/** Makes the units, the tool sets and the templates those of the chosen type. */
void StartScreen::showType() {
    const auto *type = m_types.type(m_type);
    if (!m_unitsChosen)
        (type && type->units != QLatin1String("mm") ? m_inches : m_millimetres)->setChecked(true);
    showToolSets();
    showTemplates();
    showTutorial();
    checkName();
}

void StartScreen::showToolSets() {
    empty(*m_setRow);
    m_setRow->addWidget(new QLabel(tr("Add tool sets")));
    QStringList offered;
    if (const auto *type = m_types.type(m_type)) {
        offered = type->addable;
    } else {
        for (const auto &set : m_types.toolSets()) // before there is a type, all of them
            offered << set.id;
    }
    m_toolSets.removeIf([&](const QString &id) { return !offered.contains(id); });
    QWidget *last = m_inches;
    for (const auto &id : offered) {
        const auto *set = m_types.toolSet(id);
        if (!set)
            continue;
        auto *chip = new QPushButton;
        chip->setObjectName(QStringLiteral("add-") + id);
        chip->setCheckable(true);
        chip->setAccessibleName(set->name);
        const auto show = [chip, name = set->name](bool on) { chip->setText((on ? tr("✓ %1") : tr("+ %1")).arg(name)); };
        chip->setChecked(m_toolSets.contains(id));
        show(chip->isChecked());
        connect(chip, &QPushButton::toggled, this, [this, show, id](bool on) {
            show(on);
            m_toolSets.removeAll(id);
            if (on)
                m_toolSets << id;
        });
        m_setRow->addWidget(chip);
        setTabOrder(last, chip);
        last = chip;
    }
    setTabOrder(last, m_create);
}

/** Shows the templates: those that are for everything first, and then those of the type. */
void StartScreen::showTemplates() {
    empty(*m_templateRow);
    QList<ProjectTypes::Named> shown{{QStringLiteral("box"), {}}, {QStringLiteral("enclosure"), {}}, {QStringLiteral("bracket"), {}}};
    for (auto &one : shown) {
        for (const auto &type : m_types.types())
            for (const auto &other : type.templates)
                if (other.id == one.id)
                    one.name = other.name;
    }
    shown.removeIf([](const auto &one) { return one.name.isEmpty(); });
    if (const auto *type = m_types.type(m_type)) {
        for (const auto &one : type->templates)
            if (std::none_of(shown.begin(), shown.end(), [&](const auto &other) { return other.id == one.id; }))
                shown << one;
    }
    for (const auto &one : shown) {
        auto *card = pictureCard(pictureOfTemplate(one.id), one.name);
        card->setObjectName(QStringLiteral("template-") + one.id);
        card->setProperty("templateName", one.name);
        connect(card, &QPushButton::clicked, this, [this, id = one.id] {
            if (!m_type.isEmpty())
                emit templateWanted(choice(), id);
        });
        m_templateRow->addWidget(card);
    }
    m_templateRow->addStretch();
}

void StartScreen::showRecent() {
    QStringList paths;
    for (const auto &recent : m_settings.recent())
        paths << recent.path;
    m_looks.look(paths); // beside the window: a drive that is slow or gone never holds the screen up (C2)
    showRows();
}

bool StartScreen::isReading() const { return m_looks.isReading() || m_gallery->isReading(); }

/** A row for each of the last projects: blank until its file has answered, then with its picture, or grey when it is not there. */
void StartScreen::showRows() {
    empty(*m_recentList);
    const auto now = QDateTime::currentDateTime();
    if (m_settings.recent().isEmpty()) {
        auto *nothing = quietLabel(tr("No projects yet · Choose what you're making to start one"));
        nothing->setObjectName(QStringLiteral("noProjects"));
        setScaledMargins(*nothing, 10);
        nothing->setWordWrap(true);
        m_recentList->addWidget(nothing);
    }
    for (int number = 1; const auto &recent : m_settings.recent()) {
        const QFileInfo file(recent.path);
        const auto name = file.completeBaseName(), folder = folderName(file.path(), QDir::homePath());
        const auto look = m_looks.lookOf(recent.path);
        QWidget *shown = nullptr;
        if (look && !look->found) {
            QPushButton *locate = nullptr, *forget = nullptr;
            shown = missingRow(name, folder, locate, forget);
            connect(locate, &QPushButton::clicked, this, [this, path = recent.path] { emit locateWanted(path); }, Qt::QueuedConnection);
            connect(forget, &QPushButton::clicked, this, [this, path = recent.path] { m_settings.removeRecent(path); }, Qt::QueuedConnection);
        } else {
            auto *row = recentRow(look ? QStringLiteral("part-box") : QString(), name, folder, whenItWas(recent.opened, now));
            if (look && !look->thumbnail.isNull())
                row->findChild<Picture *>()->setImage(look->thumbnail);
            showsWordsFrom(*row, WordsFrom::data);
            connect(row, &QPushButton::clicked, this, [this, path = recent.path] { emit recentWanted(path); }, Qt::QueuedConnection);
            shown = row;
        }
        shown->setObjectName(QStringLiteral("recent-%1").arg(number++)); // the last one opened is recent-1
        shown->setProperty("projectName", name);
        shown->setToolTip(QDir::toNativeSeparators(recent.path));
        m_recentList->addWidget(shown);
    }
    m_recentList->addStretch();
}

void StartScreen::showProblem(const QString &message) {
    m_openProblem->setText(message);
    m_openProblem->setVisible(!message.isEmpty());
    if (!message.isEmpty()) {
        QAccessibleAnnouncementEvent event(m_openProblem, message);
        QAccessible::updateAccessibility(&event);
    }
}

/** Marks a name that cannot be used, and enables "Create" when all is right. */
void StartScreen::checkName() {
    const auto problem = nameProblem(m_name->text());
    const bool dark = palette().window().color().lightness() < 128;
    const auto red = dark ? QStringLiteral("#ff8787") : QStringLiteral("#c92a2a");
    if (problem != m_nameProblem->text()) {
        m_nameProblem->setText(problem);
        m_nameProblem->setVisible(!problem.isEmpty());
        m_nameProblem->setStyleSheet(QStringLiteral("color: %1").arg(red));
        m_name->setStyleSheet(problem.isEmpty() ? QString() : QStringLiteral("QLineEdit { border: 2px solid %1; }").arg(red));
        m_name->setAccessibleDescription(problem);
        if (!problem.isEmpty()) {
            QAccessibleAnnouncementEvent event(m_nameProblem, problem);
            QAccessible::updateAccessibility(&event);
        }
    }
    m_create->setEnabled(!m_type.isEmpty() && problem.isEmpty());
    m_create->setToolTip(m_type.isEmpty() ? tr("Choose what you're making first") : problem);
    for (int i = 0; i < m_templateRow->count(); ++i) // a template starts a project of the type, with the name and the units (C4)
        if (auto *card = m_templateRow->itemAt(i)->widget()) {
            card->setEnabled(m_create->isEnabled());
            const auto name = card->property("templateName").toString(); // the mouse does not see what is on the card
            card->setToolTip(m_create->toolTip().isEmpty() ? name : tr("%1: %2").arg(name, m_create->toolTip()));
        }
}

Project::Start StartScreen::choice() const {
    Project::Start start{m_type, nameOr(m_name->text()), {}, m_toolSets};
    const auto *type = m_types.type(m_type);
    if (m_millimetres->isChecked())
        start.units = QStringLiteral("mm");
    else
        start.units = type && type->units != QLatin1String("mm") ? type->units : QStringLiteral("in_fractions");
    return start;
}

/** Asks for the project, as "Create", Enter in the name and a double click on a card do. */
void StartScreen::create() {
    if (m_create->isEnabled())
        emit createWanted(choice());
}

void StartScreen::reset() {
    m_type.clear();
    m_toolSets.clear();
    m_unitsChosen = false;
    m_name->clear();
    showProblem({});
    showTypes(); // new cards, of which none is chosen
    showRecent(); // the dates may have changed
    if (!m_cards.isEmpty())
        m_cards.first()->setFocus();
}
